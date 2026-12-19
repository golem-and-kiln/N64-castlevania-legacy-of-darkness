#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include "port/hud_renderer.h"

#include "rhi/rt64_render_hooks.h"
#include "plume_vulkan.h"
#if defined(_WIN32) && !defined(RT64_DISABLE_D3D12)
#include "plume_d3d12.h"
#endif

#include "imgui.h"
#include "imgui_impl_vulkan.h"
#if defined(_WIN32) && !defined(RT64_DISABLE_D3D12)
#include "imgui_impl_dx12.h"
#endif

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>

extern "C" int CvlRenderer_GetChosenApiEnum(void);

namespace {

std::mutex g_snap_mutex;
CvlHudSnapshot g_snap{};
std::mutex g_rects_mutex;
CvlHudHitRects g_hit_rects{};

std::mutex g_backend_mutex;
plume::RenderInterface *g_rhi = nullptr;
plume::RenderDevice *g_device = nullptr;
ImGuiContext *g_hud_ctx = nullptr;
ImFont *g_font_title = nullptr;
ImFont *g_font_body = nullptr;
ImFont *g_font_small = nullptr;

enum class BackendKind { None, Vulkan, D3D12 };
BackendKind g_backend = BackendKind::None;
VkRenderPass g_vk_render_pass = VK_NULL_HANDLE;
VkDevice g_vk_device = VK_NULL_HANDLE;
std::unique_ptr<plume::RenderDescriptorSet> g_d3d_desc_set;
std::atomic<bool> g_ready{false};

/* Present-thread animation state (purely visual smoothing) */
struct HudAnimState {
    bool init = false;
    std::chrono::steady_clock::time_point last_time{};
    float bar_shift_t = 0.0f;       /* 0 = bottom-center, 1 = bottom-left */
    float quick_alpha = 0.0f;
    float boss_display_alpha = 0.0f;
    float boss_trail_ratio = 1.0f;
    float boss_hp_ratio = 1.0f;
    int32_t last_boss_hp = -1;
    uint16_t last_boss_oid = 0;
    char last_boss_name[64] = {};
    int32_t dmg_popup_val = 0;
    float dmg_popup_timer = 0.0f;
    int32_t dmg_accum = 0;
    float dmg_accum_timer = 0.0f;
} g_anim;

static inline float clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : (v > hi ? hi : v);
}

static inline ImU32 rgba_a(uint8_t r, uint8_t g, uint8_t b, float a) {
    int ai = static_cast<int>(std::lround(clampf(a, 0.0f, 1.0f) * 255.0f));
    return IM_COL32(r, g, b, static_cast<uint8_t>(std::clamp(ai, 0, 255)));
}

static void check_vk_result(VkResult err) {
    if (err != VK_SUCCESS) {
        fprintf(stderr, "[HUD] Vulkan ImGui error: %d\n", static_cast<int>(err));
    }
}

static void load_hud_fonts(ImGuiIO &io) {
    static const char *kSerifCandidates[] = {
        "C:/Windows/Fonts/georgia.ttf",
        "C:/Windows/Fonts/palatino.ttf",
        "C:/Windows/Fonts/pala.ttf",
        "C:/Windows/Fonts/times.ttf",
        "C:/Windows/Fonts/GARA.TTF",
    };
    const char *chosen = nullptr;
    for (const char *path : kSerifCandidates) {
        FILE *f = fopen(path, "rb");
        if (f) {
            fclose(f);
            chosen = path;
            break;
        }
    }
    if (chosen) {
        g_font_title = io.Fonts->AddFontFromFileTTF(chosen, 26.0f);
        g_font_body  = io.Fonts->AddFontFromFileTTF(chosen, 17.0f);
        g_font_small = io.Fonts->AddFontFromFileTTF(chosen, 13.0f);
    }
    if (!g_font_title) g_font_title = io.Fonts->AddFontDefault();
    if (!g_font_body)  g_font_body  = g_font_title;
    if (!g_font_small) g_font_small = g_font_body;
    io.Fonts->Build();
}

static void shutdown_backend_locked() {
    if (!g_hud_ctx) {
        g_backend = BackendKind::None;
        g_ready.store(false, std::memory_order_release);
        return;
    }
    ImGuiContext *prev = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(g_hud_ctx);

    if (g_backend == BackendKind::Vulkan) {
        if (g_vk_device != VK_NULL_HANDLE) {
            vkDeviceWaitIdle(g_vk_device);
        }
        ImGui_ImplVulkan_Shutdown();
        g_vk_render_pass = VK_NULL_HANDLE;
        g_vk_device = VK_NULL_HANDLE;
    }
#if defined(_WIN32) && !defined(RT64_DISABLE_D3D12)
    else if (g_backend == BackendKind::D3D12) {
        ImGui_ImplDX12_Shutdown();
        g_d3d_desc_set.reset();
    }
#endif

    g_backend = BackendKind::None;
    g_ready.store(false, std::memory_order_release);

    ImGui::DestroyContext(g_hud_ctx);
    g_hud_ctx = nullptr;
    g_font_title = nullptr;
    g_font_body = nullptr;
    g_font_small = nullptr;
    ImGui::SetCurrentContext(prev);
}

static bool ensure_backend_locked(plume::RenderCommandList *list, plume::RenderFramebuffer *fb) {
    if (!g_device || !list || !fb) return false;

    const int api_enum = CvlRenderer_GetChosenApiEnum();
    const bool want_d3d12 = (api_enum == 1);

    if (!want_d3d12) {
        auto *vk_fb = static_cast<plume::VulkanFramebuffer *>(fb);
        if (g_backend == BackendKind::Vulkan && g_vk_render_pass == vk_fb->renderPass && g_hud_ctx) {
            return true;
        }
        if (g_backend != BackendKind::None) {
            shutdown_backend_locked();
        }
        auto *vk_dev = static_cast<plume::VulkanDevice *>(g_device);
        auto *vk_cmd = static_cast<plume::VulkanCommandList *>(list);
        if (!vk_dev->renderInterface || !vk_cmd->queue || !vk_cmd->queue->queue) {
            return false;
        }

        ImGuiContext *prev = ImGui::GetCurrentContext();
        g_hud_ctx = ImGui::CreateContext();
        ImGui::SetCurrentContext(g_hud_ctx);
        ImGuiIO &io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
        load_hud_fonts(io);

        ImGui_ImplVulkan_LoadFunctions(
            VK_API_VERSION_1_2,
            [](const char *fn, void *inst) {
                return vkGetInstanceProcAddr(*reinterpret_cast<VkInstance *>(inst), fn);
            },
            &vk_dev->renderInterface->instance);

        ImGui_ImplVulkan_InitInfo info{};
        info.Instance = vk_dev->renderInterface->instance;
        info.PhysicalDevice = vk_dev->physicalDevice;
        info.Device = vk_dev->vk;
        info.QueueFamily = vk_cmd->queue->familyIndex;
        info.Queue = vk_cmd->queue->queue->vk;
        info.DescriptorPoolSize = IMGUI_IMPL_VULKAN_MINIMUM_SAMPLED_IMAGE_POOL_SIZE;
        info.MinImageCount = 2;
        info.ImageCount = 2;
        info.CheckVkResultFn = &check_vk_result;
        info.PipelineInfoMain.RenderPass = vk_fb->renderPass;

        bool ok = ImGui_ImplVulkan_Init(&info);
        if (ok) {
            g_backend = BackendKind::Vulkan;
            g_vk_render_pass = vk_fb->renderPass;
            g_vk_device = vk_dev->vk;
            g_ready.store(true, std::memory_order_release);
        } else {
            ImGui::DestroyContext(g_hud_ctx);
            g_hud_ctx = nullptr;
            g_font_title = g_font_body = g_font_small = nullptr;
        }
        ImGui::SetCurrentContext(prev);
        return ok;
    }

#if defined(_WIN32) && !defined(RT64_DISABLE_D3D12)
    if (g_backend == BackendKind::D3D12 && g_hud_ctx) {
        return true;
    }
    if (g_backend != BackendKind::None) {
        shutdown_backend_locked();
    }
    auto *d3d_dev = static_cast<plume::D3D12Device *>(g_device);
    auto *d3d_fb  = static_cast<plume::D3D12Framebuffer *>(fb);
    auto *d3d_cmd = static_cast<plume::D3D12CommandList *>(list);
    if (!d3d_dev->d3d || !d3d_cmd->queue || !d3d_cmd->queue->d3d || d3d_fb->colorTargets.empty() || !d3d_fb->colorTargets[0]->d3d) {
        return false;
    }

    ImGuiContext *prev = ImGui::GetCurrentContext();
    g_hud_ctx = ImGui::CreateContext();
    ImGui::SetCurrentContext(g_hud_ctx);
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    load_hud_fonts(io);

    plume::RenderDescriptorRange range(plume::RenderDescriptorRangeType::TEXTURE, 0, 1);
    g_d3d_desc_set = d3d_dev->createDescriptorSet(plume::RenderDescriptorSetDesc(&range, 1));
    auto *native_ds = static_cast<plume::D3D12DescriptorSet *>(g_d3d_desc_set.get());
    D3D12_CPU_DESCRIPTOR_HANDLE cpu_h = d3d_dev->viewHeapAllocator->getCPUHandleAt(native_ds->viewAllocation.offset);
    D3D12_GPU_DESCRIPTOR_HANDLE gpu_h = d3d_dev->viewHeapAllocator->getGPUHandleAt(native_ds->viewAllocation.offset);

    ImGui_ImplDX12_InitInfo info{};
    info.Device = d3d_dev->d3d;
    info.CommandQueue = d3d_cmd->queue->d3d;
    info.NumFramesInFlight = 2;
    info.RTVFormat = d3d_fb->colorTargets[0]->d3d->GetDesc().Format;
    info.SrvDescriptorHeap = d3d_dev->viewHeapAllocator->heap;
    info.LegacySingleSrvCpuDescriptor = cpu_h;
    info.LegacySingleSrvGpuDescriptor = gpu_h;

    bool ok = ImGui_ImplDX12_Init(&info);
    if (ok) {
        g_backend = BackendKind::D3D12;
        g_ready.store(true, std::memory_order_release);
    } else {
        g_d3d_desc_set.reset();
        ImGui::DestroyContext(g_hud_ctx);
        g_hud_ctx = nullptr;
        g_font_title = g_font_body = g_font_small = nullptr;
    }
    ImGui::SetCurrentContext(prev);
    return ok;
#else
    return false;
#endif
}

/* ---- Diegetic Vector Item Artwork ---- */
static void draw_item_icon(ImDrawList *dl, int32_t item_id, ImVec2 center, float size, float alpha) {
    if (alpha <= 0.01f) return;
    const float r = size * 0.42f;
    switch (item_id) {
    case 0x07: { /* Roast Chicken: golden drumstick + bone tip */
        ImVec2 bone0(center.x + r * 0.15f, center.y + r * 0.10f);
        ImVec2 bone1(center.x + r * 0.72f, center.y + r * 0.52f);
        dl->AddLine(bone0, bone1, rgba_a(235, 224, 200, alpha), size * 0.11f);
        dl->AddCircleFilled(ImVec2(bone1.x + r * 0.06f, bone1.y - r * 0.10f), r * 0.16f, rgba_a(240, 232, 210, alpha));
        dl->AddCircleFilled(ImVec2(bone1.x - r * 0.12f, bone1.y + r * 0.12f), r * 0.16f, rgba_a(240, 232, 210, alpha));
        dl->AddCircleFilled(ImVec2(center.x - r * 0.15f, center.y - r * 0.12f), r * 0.54f, rgba_a(178, 98, 38, alpha));
        dl->AddCircleFilled(ImVec2(center.x - r * 0.05f, center.y + r * 0.02f), r * 0.40f, rgba_a(196, 114, 48, alpha));
        dl->AddCircleFilled(ImVec2(center.x - r * 0.28f, center.y - r * 0.26f), r * 0.24f, rgba_a(228, 162, 82, alpha * 0.75f));
        dl->AddCircle(ImVec2(center.x - r * 0.14f, center.y - r * 0.10f), r * 0.54f, rgba_a(78, 36, 16, alpha * 0.9f), 16, 1.5f);
        break;
    }
    case 0x08: { /* Roast Beef: rich seared steak cut */
        ImVec2 a(center.x - r * 0.74f, center.y - r * 0.05f);
        ImVec2 b(center.x - r * 0.15f, center.y - r * 0.58f);
        ImVec2 c(center.x + r * 0.68f, center.y - r * 0.22f);
        ImVec2 d(center.x + r * 0.60f, center.y + r * 0.46f);
        ImVec2 e(center.x - r * 0.35f, center.y + r * 0.55f);
        ImVec2 poly[5] = {a, b, c, d, e};
        dl->AddConvexPolyFilled(poly, 5, rgba_a(128, 34, 28, alpha));
        ImVec2 inner[5] = {
            ImVec2(center.x - r * 0.56f, center.y - r * 0.02f),
            ImVec2(center.x - r * 0.12f, center.y - r * 0.42f),
            ImVec2(center.x + r * 0.48f, center.y - r * 0.16f),
            ImVec2(center.x + r * 0.42f, center.y + r * 0.30f),
            ImVec2(center.x - r * 0.26f, center.y + r * 0.36f),
        };
        dl->AddConvexPolyFilled(inner, 5, rgba_a(178, 52, 42, alpha));
        dl->AddLine(ImVec2(center.x - r * 0.35f, center.y - r * 0.15f), ImVec2(center.x + r * 0.25f, center.y + r * 0.08f), rgba_a(236, 200, 178, alpha * 0.85f), 2.0f);
        dl->AddCircleFilled(ImVec2(center.x - r * 0.10f, center.y + r * 0.08f), r * 0.16f, rgba_a(238, 228, 208, alpha));
        dl->AddPolyline(poly, 5, rgba_a(68, 24, 18, alpha), ImDrawFlags_Closed, 1.8f);
        break;
    }
    case 0x09: { /* Healing Kit: leather pouch with crimson/white cross */
        ImVec2 p0(center.x - r * 0.68f, center.y - r * 0.42f);
        ImVec2 p1(center.x + r * 0.68f, center.y + r * 0.58f);
        dl->AddRectFilled(ImVec2(center.x - r * 0.28f, center.y - r * 0.68f), ImVec2(center.x + r * 0.28f, center.y - r * 0.38f), rgba_a(120, 96, 62, alpha), 3.0f);
        dl->AddRectFilled(p0, p1, rgba_a(214, 202, 178, alpha), 4.0f);
        dl->AddRect(p0, p1, rgba_a(98, 72, 48, alpha), 4.0f, 0, 2.0f);
        const float cw = r * 0.20f, cl = r * 0.40f;
        const ImVec2 cc(center.x, center.y + r * 0.08f);
        dl->AddRectFilled(ImVec2(cc.x - cw, cc.y - cl), ImVec2(cc.x + cw, cc.y + cl), rgba_a(184, 28, 36, alpha), 1.5f);
        dl->AddRectFilled(ImVec2(cc.x - cl, cc.y - cw), ImVec2(cc.x + cl, cc.y + cw), rgba_a(184, 28, 36, alpha), 1.5f);
        break;
    }
    case 0x0A: { /* Purifying: glowing pale-blue crystalline vial */
        dl->AddRectFilled(ImVec2(center.x - r * 0.22f, center.y - r * 0.72f), ImVec2(center.x + r * 0.22f, center.y - r * 0.46f), rgba_a(178, 178, 192, alpha), 2.0f);
        dl->AddRectFilled(ImVec2(center.x - r * 0.16f, center.y - r * 0.48f), ImVec2(center.x + r * 0.16f, center.y - r * 0.18f), rgba_a(196, 224, 248, alpha * 0.85f));
        dl->AddCircleFilled(ImVec2(center.x, center.y + r * 0.20f), r * 0.48f, rgba_a(118, 196, 248, alpha * 0.90f));
        dl->AddCircleFilled(ImVec2(center.x - r * 0.15f, center.y + r * 0.08f), r * 0.16f, rgba_a(230, 248, 255, alpha * 0.90f));
        dl->AddCircle(ImVec2(center.x, center.y + r * 0.20f), r * 0.50f, rgba_a(210, 232, 250, alpha), 16, 1.6f);
        break;
    }
    case 0x0B: { /* Cure Ampoule: sleek emerald glass ampoule */
        dl->AddRectFilled(ImVec2(center.x - r * 0.18f, center.y - r * 0.72f), ImVec2(center.x + r * 0.18f, center.y - r * 0.48f), rgba_a(206, 200, 176, alpha), 2.0f);
        ImVec2 neck0(center.x - r * 0.14f, center.y - r * 0.48f);
        ImVec2 neck1(center.x + r * 0.14f, center.y - r * 0.24f);
        dl->AddRectFilled(neck0, neck1, rgba_a(178, 238, 196, alpha * 0.85f));
        ImVec2 b0(center.x - r * 0.36f, center.y - r * 0.24f);
        ImVec2 b1(center.x + r * 0.36f, center.y + r * 0.62f);
        dl->AddRectFilled(b0, b1, rgba_a(44, 176, 98, alpha), r * 0.28f);
        dl->AddRectFilled(ImVec2(b0.x + r * 0.10f, b0.y + r * 0.16f), ImVec2(b0.x + r * 0.24f, b1.y - r * 0.16f), rgba_a(172, 248, 192, alpha * 0.72f), 2.0f);
        dl->AddRect(b0, b1, rgba_a(200, 242, 214, alpha), r * 0.28f, 0, 1.5f);
        break;
    }
    case 0x14: { /* Sun Card: gilded ivory tarot card with amber sun */
        ImVec2 c0(center.x - r * 0.50f, center.y - r * 0.68f);
        ImVec2 c1(center.x + r * 0.50f, center.y + r * 0.68f);
        dl->AddRectFilled(c0, c1, rgba_a(232, 214, 172, alpha), 3.0f);
        dl->AddRect(c0, c1, rgba_a(188, 134, 42, alpha), 3.0f, 0, 2.0f);
        dl->AddCircleFilled(center, r * 0.24f, rgba_a(228, 148, 28, alpha));
        for (int i = 0; i < 8; ++i) {
            float ang = i * (3.14159265f * 0.25f);
            ImVec2 r0(center.x + std::cos(ang) * r * 0.29f, center.y + std::sin(ang) * r * 0.29f);
            ImVec2 r1(center.x + std::cos(ang) * r * 0.42f, center.y + std::sin(ang) * r * 0.42f);
            dl->AddLine(r0, r1, rgba_a(224, 136, 20, alpha), 1.6f);
        }
        break;
    }
    case 0x15: { /* Moon Card: indigo tarot card with silver crescent */
        ImVec2 c0(center.x - r * 0.50f, center.y - r * 0.68f);
        ImVec2 c1(center.x + r * 0.50f, center.y + r * 0.68f);
        dl->AddRectFilled(c0, c1, rgba_a(36, 38, 86, alpha), 3.0f);
        dl->AddRect(c0, c1, rgba_a(168, 178, 214, alpha), 3.0f, 0, 2.0f);
        dl->AddCircleFilled(center, r * 0.30f, rgba_a(216, 224, 246, alpha));
        dl->AddCircleFilled(ImVec2(center.x + r * 0.14f, center.y - r * 0.08f), r * 0.26f, rgba_a(36, 38, 86, alpha));
        break;
    }
    default:
        break;
    }
}

static void draw_text_shadow(ImDrawList *dl, ImFont *font, float font_size, ImVec2 pos, ImU32 color, ImU32 shadow_color, const char *text) {
    dl->AddText(font, font_size, ImVec2(pos.x + 1.5f, pos.y + 1.5f), shadow_color, text);
    dl->AddText(font, font_size, pos, color, text);
}

static void draw_diamond(ImDrawList *dl, ImVec2 c, float r, ImU32 fill, ImU32 border) {
    ImVec2 pts[4] = {
        ImVec2(c.x, c.y - r),
        ImVec2(c.x + r, c.y),
        ImVec2(c.x, c.y + r),
        ImVec2(c.x - r, c.y),
    };
    dl->AddConvexPolyFilled(pts, 4, fill);
    dl->AddPolyline(pts, 4, border, ImDrawFlags_Closed, 1.3f);
}

static void draw_dark_souls_boss_bar(ImDrawList *dl, float W, float H, const CvlHudBossSnapshot &boss, float dt) {
    /* Update boss identity & HP animation */
    if (boss.active && boss.max_hp > 0) {
        const float new_ratio = clampf(static_cast<float>(boss.cur_hp) / static_cast<float>(boss.max_hp), 0.0f, 1.0f);
        const float engine_trail = clampf(boss.trail_hp / static_cast<float>(boss.max_hp), new_ratio, 1.0f);

        if (boss.boss_oid != g_anim.last_boss_oid || std::strncmp(boss.name, g_anim.last_boss_name, sizeof(g_anim.last_boss_name)) != 0 ||
            g_anim.last_boss_hp < 0) {
            g_anim.boss_hp_ratio = new_ratio;
            g_anim.boss_trail_ratio = engine_trail;
            g_anim.last_boss_hp = boss.cur_hp;
            g_anim.last_boss_oid = boss.boss_oid;
            std::strncpy(g_anim.last_boss_name, boss.name, sizeof(g_anim.last_boss_name) - 1);
            g_anim.last_boss_name[sizeof(g_anim.last_boss_name) - 1] = '\0';
            g_anim.dmg_accum = 0;
            g_anim.dmg_popup_timer = 0.0f;
            g_anim.dmg_accum_timer = 0.0f;
        } else {
            if (boss.cur_hp < g_anim.last_boss_hp) {
                const int32_t delta = g_anim.last_boss_hp - boss.cur_hp;
                g_anim.dmg_accum = (g_anim.dmg_accum_timer > 0.0f) ? (g_anim.dmg_accum + delta) : delta;
                g_anim.dmg_popup_val = g_anim.dmg_accum;
                g_anim.dmg_accum_timer = 1.35f;
                g_anim.dmg_popup_timer = 1.35f;
            }
            g_anim.last_boss_hp = boss.cur_hp;
            g_anim.boss_hp_ratio = new_ratio;
            if (engine_trail > g_anim.boss_trail_ratio) {
                g_anim.boss_trail_ratio = engine_trail;
            }
            g_anim.boss_trail_ratio = std::max(new_ratio, g_anim.boss_trail_ratio - dt * 0.32f);
        }
        const float target_a = clampf(boss.vis_alpha, 0.0f, 1.0f);
        const float rate = (target_a > g_anim.boss_display_alpha) ? 10.0f : 7.5f;
        g_anim.boss_display_alpha += (target_a - g_anim.boss_display_alpha) * clampf(dt * rate, 0.0f, 1.0f);
        if (std::fabs(target_a - g_anim.boss_display_alpha) < 0.005f) {
            g_anim.boss_display_alpha = target_a;
        }
    } else {
        g_anim.boss_display_alpha = std::max(0.0f, g_anim.boss_display_alpha - dt * 2.2f);
        if (g_anim.boss_display_alpha <= 0.002f) {
            g_anim.last_boss_hp = -1;
            g_anim.dmg_popup_timer = 0.0f;
            g_anim.dmg_accum = 0;
        }
    }

    if (g_anim.dmg_popup_timer > 0.0f) g_anim.dmg_popup_timer = std::max(0.0f, g_anim.dmg_popup_timer - dt);
    if (g_anim.dmg_accum_timer > 0.0f) g_anim.dmg_accum_timer = std::max(0.0f, g_anim.dmg_accum_timer - dt);

    const float a = g_anim.boss_display_alpha;
    if (a <= 0.004f) return;

    const float bar_w = clampf(W * 0.56f, 420.0f, 920.0f);
    const float bar_h = clampf(H * 0.018f, 13.0f, 20.0f);
    const float bar_x = (W - bar_w) * 0.5f;
    const float bar_y = H - clampf(H * 0.088f, 54.0f, 92.0f);

    /* Soft dark backing vignette */
    dl->AddRectFilled(
        ImVec2(bar_x - 18.0f, bar_y - 38.0f),
        ImVec2(bar_x + bar_w + 18.0f, bar_y + bar_h + 14.0f),
        rgba_a(6, 4, 7, 0.36f * a), 8.0f);

    /* Boss name above the left edge (classic Dark Souls) */
    const char *title = g_anim.last_boss_name[0] ? g_anim.last_boss_name : (boss.name[0] ? boss.name : "Boss");
    const float title_size = clampf(H * 0.032f, 20.0f, 28.0f);
    ImVec2 title_pos(bar_x + 4.0f, bar_y - title_size - 6.0f);
    draw_text_shadow(dl, g_font_title, title_size, title_pos,
                     rgba_a(236, 230, 216, a),
                     rgba_a(8, 5, 8, 0.90f * a),
                     title);

    /* Subtle cumulative damage number above right edge on hit */
    if (g_anim.dmg_popup_timer > 0.0f && g_anim.dmg_popup_val > 0) {
        const float pa = a * clampf(g_anim.dmg_popup_timer / 0.45f, 0.0f, 1.0f);
        char dbuf[32];
        snprintf(dbuf, sizeof(dbuf), "%d", g_anim.dmg_popup_val);
        const float dsz = title_size * 0.80f;
        ImVec2 dsize = g_font_body->CalcTextSizeA(dsz, FLT_MAX, 0.0f, dbuf);
        draw_text_shadow(dl, g_font_body, dsz,
                         ImVec2(bar_x + bar_w - dsize.x - 4.0f, bar_y - dsz - 6.0f),
                         rgba_a(240, 214, 162, pa),
                         rgba_a(8, 5, 8, 0.90f * pa),
                         dbuf);
    }

    /* Outer tarnished bronze/iron frame */
    dl->AddRectFilled(ImVec2(bar_x - 3.0f, bar_y - 3.0f), ImVec2(bar_x + bar_w + 3.0f, bar_y + bar_h + 3.0f),
                      rgba_a(18, 12, 14, 0.94f * a), 1.5f);
    dl->AddLine(ImVec2(bar_x - 3.0f, bar_y - 3.0f), ImVec2(bar_x + bar_w + 3.0f, bar_y - 3.0f),
                rgba_a(128, 106, 70, 0.95f * a), 1.6f);
    dl->AddLine(ImVec2(bar_x - 3.0f, bar_y + bar_h + 3.0f), ImVec2(bar_x + bar_w + 3.0f, bar_y + bar_h + 3.0f),
                rgba_a(54, 42, 28, 0.95f * a), 1.6f);
    dl->AddRect(ImVec2(bar_x - 3.0f, bar_y - 3.0f), ImVec2(bar_x + bar_w + 3.0f, bar_y + bar_h + 3.0f),
                rgba_a(92, 74, 48, 0.85f * a), 1.5f, 0, 1.0f);

    /* Inner dark trough */
    dl->AddRectFilled(ImVec2(bar_x, bar_y), ImVec2(bar_x + bar_w, bar_y + bar_h),
                      rgba_a(22, 11, 14, 0.96f * a));

    /* Delayed amber/gold damage trail */
    if (g_anim.boss_trail_ratio > g_anim.boss_hp_ratio + 0.001f) {
        const float tx1 = bar_x + bar_w * clampf(g_anim.boss_trail_ratio, 0.0f, 1.0f);
        dl->AddRectFilledMultiColor(
            ImVec2(bar_x, bar_y), ImVec2(tx1, bar_y + bar_h),
            rgba_a(214, 156, 62, a), rgba_a(214, 156, 62, a),
            rgba_a(132, 84, 24, a), rgba_a(132, 84, 24, a));
    }

    /* Deep crimson HP fill */
    if (g_anim.boss_hp_ratio > 0.001f) {
        const float fx1 = bar_x + bar_w * clampf(g_anim.boss_hp_ratio, 0.0f, 1.0f);
        dl->AddRectFilledMultiColor(
            ImVec2(bar_x, bar_y), ImVec2(fx1, bar_y + bar_h),
            rgba_a(168, 28, 36, a), rgba_a(168, 28, 36, a),
            rgba_a(92, 10, 15, a), rgba_a(92, 10, 15, a));
        dl->AddLine(ImVec2(bar_x, bar_y + 1.0f), ImVec2(fx1, bar_y + 1.0f),
                    rgba_a(218, 88, 88, 0.65f * a), 1.4f);
    }

    /* Gothic diamond end-caps */
    const float cap_r = bar_h * 0.56f;
    draw_diamond(dl, ImVec2(bar_x - 3.0f, bar_y + bar_h * 0.5f), cap_r,
                 rgba_a(66, 52, 34, 0.96f * a), rgba_a(148, 122, 80, 0.96f * a));
    draw_diamond(dl, ImVec2(bar_x + bar_w + 3.0f, bar_y + bar_h * 0.5f), cap_r,
                 rgba_a(66, 52, 34, 0.96f * a), rgba_a(148, 122, 80, 0.96f * a));
}

static void draw_dpad_badge(ImDrawList *dl, ImVec2 origin, float sz, int dir, float alpha) {
    /* Miniature 4-way D-Pad glyph highlighting the slot's direction (0=Up, 1=Right, 2=Down, 3=Left) */
    const float arm = sz * 0.34f;
    const float cx = origin.x + sz * 0.5f;
    const float cy = origin.y + sz * 0.5f;
    const ImU32 dim = rgba_a(128, 118, 108, alpha * 0.65f);
    const ImU32 lit = rgba_a(244, 212, 134, alpha);
    /* Up */
    dl->AddRectFilled(ImVec2(cx - arm * 0.45f, cy - arm * 1.15f), ImVec2(cx + arm * 0.45f, cy - arm * 0.25f), dir == 0 ? lit : dim, 1.0f);
    /* Right */
    dl->AddRectFilled(ImVec2(cx + arm * 0.25f, cy - arm * 0.45f), ImVec2(cx + arm * 1.15f, cy + arm * 0.45f), dir == 1 ? lit : dim, 1.0f);
    /* Down */
    dl->AddRectFilled(ImVec2(cx - arm * 0.45f, cy + arm * 0.25f), ImVec2(cx + arm * 0.45f, cy + arm * 1.15f), dir == 2 ? lit : dim, 1.0f);
    /* Left */
    dl->AddRectFilled(ImVec2(cx - arm * 1.15f, cy - arm * 0.45f), ImVec2(cx - arm * 0.25f, cy + arm * 0.45f), dir == 3 ? lit : dim, 1.0f);
}

static void draw_quick_slots_bar(ImDrawList *dl, float W, float H, const CvlHudQuickBarSnapshot &qb, float dt) {
    const float target_a = qb.visible ? clampf(qb.master_alpha, 0.0f, 1.0f) : 0.0f;
    g_anim.quick_alpha += (target_a - g_anim.quick_alpha) * clampf(dt * 12.0f, 0.0f, 1.0f);
    if (std::fabs(target_a - g_anim.quick_alpha) < 0.005f) g_anim.quick_alpha = target_a;
    const float a = g_anim.quick_alpha;
    if (a <= 0.004f) return;

    /* Smoothly glide to bottom-left whenever Dark Souls boss bar occupies bottom-center */
    const float target_shift = (g_anim.boss_display_alpha > 0.04f) ? 1.0f : 0.0f;
    g_anim.bar_shift_t += (target_shift - g_anim.bar_shift_t) * clampf(dt * 10.0f, 0.0f, 1.0f);

    const float slot_sz = clampf(H * 0.068f, 44.0f, 64.0f);
    const float gap = 8.0f;
    const float total_w = slot_sz * 4.0f + gap * 3.0f;
    const float margin = clampf(H * 0.028f, 16.0f, 28.0f);
    const float center_x = (W - total_w) * 0.5f;
    const float left_x = margin + 8.0f;
    const float start_x = center_x + (left_x - center_x) * g_anim.bar_shift_t;
    const float start_y = H - slot_sz - margin;

    for (int i = 0; i < 4; ++i) {
        const auto &slot = qb.slots[i];
        const float x0 = start_x + i * (slot_sz + gap);
        const float y0 = start_y;
        const float x1 = x0 + slot_sz;
        const float y1 = y0 + slot_sz;
        const bool occupied = (slot.item_id >= 0 && slot.count > 0);

        /* Backing socket */
        dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1),
                          occupied ? rgba_a(20, 14, 18, 0.84f * a) : rgba_a(14, 12, 16, 0.54f * a), 4.0f);

        /* Outer gothic frame */
        ImU32 border = occupied ? rgba_a(118, 96, 62, 0.92f * a) : rgba_a(66, 56, 44, 0.62f * a);
        if (slot.pickup_flash > 0.0f) {
            const float p = clampf(slot.pickup_flash / 0.45f, 0.0f, 1.0f);
            dl->AddRectFilled(ImVec2(x0 + 2, y0 + 2), ImVec2(x1 - 2, y1 - 2), rgba_a(140, 224, 248, 0.34f * p * a), 3.0f);
            border = rgba_a(196, 240, 255, a);
        }
        if (slot.use_flash > 0.0f) {
            const float u = clampf(slot.use_flash / 0.22f, 0.0f, 1.0f);
            dl->AddRectFilled(ImVec2(x0 + 2, y0 + 2), ImVec2(x1 - 2, y1 - 2), rgba_a(244, 184, 72, 0.42f * u * a), 3.0f);
            border = rgba_a(255, 222, 136, a);
        }
        if (slot.reject_flash > 0.0f) {
            const float rj = clampf(slot.reject_flash / 0.20f, 0.0f, 1.0f);
            dl->AddRectFilled(ImVec2(x0 + 2, y0 + 2), ImVec2(x1 - 2, y1 - 2), rgba_a(200, 46, 46, 0.34f * rj * a), 3.0f);
            border = rgba_a(236, 92, 86, a);
        }
        dl->AddRect(ImVec2(x0, y0), ImVec2(x1, y1), border, 4.0f, 0, occupied ? 1.8f : 1.2f);
        /* Inner top bevel */
        dl->AddLine(ImVec2(x0 + 3, y0 + 2), ImVec2(x1 - 3, y0 + 2),
                    rgba_a(200, 178, 132, (occupied ? 0.28f : 0.10f) * a), 1.0f);

        /* Input badge (top-left) */
        if (qb.use_gamepad_ui) {
            draw_dpad_badge(dl, ImVec2(x0 + 3.0f, y0 + 3.0f), 14.0f, i, a * (occupied ? 0.95f : 0.55f));
        } else {
            char key_ch[2] = { static_cast<char>('1' + i), '\0' };
            draw_text_shadow(dl, g_font_small, 12.5f, ImVec2(x0 + 5.0f, y0 + 3.0f),
                             rgba_a(232, 222, 198, a * (occupied ? 0.92f : 0.48f)),
                             rgba_a(8, 6, 8, 0.85f * a), key_ch);
        }

        if (occupied) {
            draw_item_icon(dl, slot.item_id, ImVec2((x0 + x1) * 0.5f, (y0 + y1) * 0.5f + 1.0f), slot_sz * 0.72f, a);
            char cbuf[16];
            snprintf(cbuf, sizeof(cbuf), "%d", slot.count);
            ImVec2 csz = g_font_small->CalcTextSizeA(13.5f, FLT_MAX, 0.0f, cbuf);
            draw_text_shadow(dl, g_font_small, 13.5f,
                             ImVec2(x1 - csz.x - 5.0f, y1 - csz.y - 3.0f),
                             rgba_a(244, 240, 228, a),
                             rgba_a(8, 6, 8, 0.95f * a), cbuf);
        }
    }
}

static void draw_inv_ui_and_picker(ImDrawList *dl, float W, float H,
                                   const CvlHudInvUiSnapshot &inv,
                                   const CvlHudPickerSnapshot &picker,
                                   bool use_gamepad_ui,
                                   CvlHudHitRects &out_rects) {
    out_rects.valid = true;
    out_rects.viewport_w = W;
    out_rects.viewport_h = H;
    out_rects.star_btn = {};
    out_rects.picker_modal = {};
    out_rects.picker_clear_btn = {};
    out_rects.picker_cancel_btn = {};
    for (int i = 0; i < 4; ++i) out_rects.picker_slots[i] = {};

    if (inv.visible) {
        /* Header pill top-right: "Quick Slots N/4" */
        char hbuf[64];
        snprintf(hbuf, sizeof(hbuf), "Quick Slots  %d / 4", inv.used_count);
        const float hsz = clampf(H * 0.024f, 15.0f, 20.0f);
        ImVec2 hdim = g_font_body->CalcTextSizeA(hsz, FLT_MAX, 0.0f, hbuf);
        const float pad_x = 14.0f, pad_y = 7.0f;
        ImVec2 p1(W - 24.0f, 24.0f + hdim.y + pad_y * 2.0f);
        ImVec2 p0(p1.x - hdim.x - pad_x * 2.0f, 24.0f);
        dl->AddRectFilled(p0, p1, rgba_a(18, 12, 16, 0.86f), 5.0f);
        dl->AddRect(p0, p1, rgba_a(138, 112, 72, 0.90f), 5.0f, 0, 1.5f);
        draw_text_shadow(dl, g_font_body, hsz, ImVec2(p0.x + pad_x, p0.y + pad_y),
                         rgba_a(236, 224, 198, 1.0f), rgba_a(6, 4, 8, 0.9f), hbuf);

        /* Interactive pin/star pill for currently highlighted eligible item */
        if (inv.item_eligible && inv.selected_item_id >= 0) {
            char bbuf[96];
            if (inv.assigned_slot >= 0) {
                snprintf(bbuf, sizeof(bbuf), "* Slot %d  %s  [%s]",
                         inv.assigned_slot + 1,
                         inv.selected_name[0] ? inv.selected_name : "Item",
                         use_gamepad_ui ? "Y: Change" : "F / Click: Change");
            } else {
                snprintf(bbuf, sizeof(bbuf), "+ Quick Slot  %s  [%s]",
                         inv.selected_name[0] ? inv.selected_name : "Item",
                         use_gamepad_ui ? "Y: Assign" : "F / Click: Assign");
            }
            const float bsz = clampf(H * 0.022f, 14.0f, 18.0f);
            ImVec2 bdim = g_font_body->CalcTextSizeA(bsz, FLT_MAX, 0.0f, bbuf);
            ImVec2 s1(W - 24.0f, p1.y + 10.0f + bdim.y + pad_y * 2.0f);
            ImVec2 s0(s1.x - bdim.x - pad_x * 2.0f, p1.y + 10.0f);
            dl->AddRectFilled(s0, s1,
                              inv.assigned_slot >= 0 ? rgba_a(46, 34, 20, 0.90f) : rgba_a(20, 16, 22, 0.88f), 5.0f);
            dl->AddRect(s0, s1,
                        inv.assigned_slot >= 0 ? rgba_a(224, 184, 88, 0.95f) : rgba_a(140, 118, 84, 0.88f), 5.0f, 0, 1.6f);
            draw_text_shadow(dl, g_font_body, bsz, ImVec2(s0.x + pad_x, s0.y + pad_y),
                             inv.assigned_slot >= 0 ? rgba_a(250, 222, 142, 1.0f) : rgba_a(232, 224, 206, 1.0f),
                             rgba_a(6, 4, 8, 0.9f), bbuf);
            out_rects.star_btn = { s0.x, s0.y, s1.x, s1.y };
        }
    }

    if (!picker.open) return;

    /* Centered 4-slot assignment picker modal */
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(W, H), rgba_a(4, 2, 6, 0.62f));

    const float mw = clampf(W * 0.44f, 440.0f, 620.0f);
    const float mh = clampf(H * 0.36f, 240.0f, 320.0f);
    const float mx0 = (W - mw) * 0.5f;
    const float my0 = (H - mh) * 0.5f;
    const float mx1 = mx0 + mw;
    const float my1 = my0 + mh;
    out_rects.picker_modal = { mx0, my0, mx1, my1 };

    dl->AddRectFilled(ImVec2(mx0, my0), ImVec2(mx1, my1), rgba_a(20, 14, 20, 0.96f), 8.0f);
    dl->AddRect(ImVec2(mx0, my0), ImVec2(mx1, my1), rgba_a(158, 128, 78, 0.96f), 8.0f, 0, 2.0f);
    dl->AddLine(ImVec2(mx0 + 16, my0 + 46), ImVec2(mx1 - 16, my0 + 46), rgba_a(98, 78, 48, 0.72f), 1.0f);

    /* Title row with item icon */
    draw_item_icon(dl, picker.item_id, ImVec2(mx0 + 34, my0 + 25), 32.0f, 1.0f);
    char tbuf[96];
    snprintf(tbuf, sizeof(tbuf), "Assign %s to Quick Slot", picker.item_name[0] ? picker.item_name : "Item");
    draw_text_shadow(dl, g_font_body, 19.0f, ImVec2(mx0 + 58, my0 + 15),
                     rgba_a(240, 232, 212, 1.0f), rgba_a(6, 4, 8, 0.95f), tbuf);

    /* 4 slot cards */
    const float card_gap = 12.0f;
    const float card_w = (mw - 36.0f - card_gap * 3.0f) * 0.25f;
    const float card_h = mh - 122.0f;
    const float cy0 = my0 + 62.0f;
    for (int i = 0; i < 4; ++i) {
        const float cx0 = mx0 + 18.0f + i * (card_w + card_gap);
        const float cx1 = cx0 + card_w;
        const float cy1 = cy0 + card_h;
        const bool focused = (picker.focused_slot == i);
        const bool occ = (picker.occupant_id[i] >= 0 && picker.occupant_count[i] > 0);
        const bool same = (picker.occupant_id[i] == picker.item_id);

        dl->AddRectFilled(ImVec2(cx0, cy0), ImVec2(cx1, cy1),
                          focused ? rgba_a(48, 34, 22, 0.96f) : rgba_a(28, 22, 28, 0.92f), 6.0f);
        dl->AddRect(ImVec2(cx0, cy0), ImVec2(cx1, cy1),
                    focused ? rgba_a(244, 206, 112, 1.0f) : (same ? rgba_a(184, 154, 86, 0.92f) : rgba_a(84, 68, 48, 0.85f)),
                    6.0f, 0, focused ? 2.4f : 1.4f);

        char klabel[16];
        if (use_gamepad_ui) {
            static const char *kDirs[4] = { "Up", "Right", "Down", "Left" };
            snprintf(klabel, sizeof(klabel), "%s", kDirs[i]);
        } else {
            snprintf(klabel, sizeof(klabel), "Slot %d", i + 1);
        }
        draw_text_shadow(dl, g_font_small, 13.5f, ImVec2(cx0 + 8, cy0 + 7),
                         focused ? rgba_a(252, 224, 146, 1.0f) : rgba_a(196, 184, 162, 0.9f),
                         rgba_a(6, 4, 8, 0.9f), klabel);

        if (occ) {
            draw_item_icon(dl, picker.occupant_id[i], ImVec2((cx0 + cx1) * 0.5f, cy0 + card_h * 0.48f), std::min(card_w, card_h) * 0.50f, 1.0f);
            const char *oname = picker.occupant_name[i][0] ? picker.occupant_name[i] : "Item";
            ImVec2 osz = g_font_small->CalcTextSizeA(12.5f, FLT_MAX, 0.0f, oname);
            draw_text_shadow(dl, g_font_small, 12.5f, ImVec2((cx0 + cx1 - osz.x) * 0.5f, cy1 - 24),
                             rgba_a(232, 226, 210, 0.95f), rgba_a(6, 4, 8, 0.9f), oname);
        } else {
            const char *es = "Empty";
            ImVec2 esz = g_font_small->CalcTextSizeA(13.5f, FLT_MAX, 0.0f, es);
            draw_text_shadow(dl, g_font_small, 13.5f, ImVec2((cx0 + cx1 - esz.x) * 0.5f, (cy0 + cy1 - esz.y) * 0.5f + 4.0f),
                             rgba_a(132, 122, 114, 0.85f), rgba_a(6, 4, 8, 0.8f), es);
        }
        out_rects.picker_slots[i] = { cx0, cy0, cx1, cy1 };
    }

    /* Footer buttons */
    const float btn_y0 = my1 - 44.0f;
    const float btn_y1 = my1 - 14.0f;
    ImVec2 clr0(mx0 + 18.0f, btn_y0), clr1(mx0 + 150.0f, btn_y1);
    ImVec2 can0(mx1 - 140.0f, btn_y0), can1(mx1 - 18.0f, btn_y1);
    dl->AddRectFilled(clr0, clr1, rgba_a(54, 24, 26, 0.92f), 4.0f);
    dl->AddRect(clr0, clr1, rgba_a(158, 86, 82, 0.90f), 4.0f, 0, 1.3f);
    draw_text_shadow(dl, g_font_small, 13.5f, ImVec2(clr0.x + 14.0f, clr0.y + 8.0f),
                     rgba_a(240, 214, 206, 1.0f), rgba_a(6, 4, 8, 0.9f),
                     use_gamepad_ui ? "X: Clear Slot" : "Del: Clear Slot");
    out_rects.picker_clear_btn = { clr0.x, clr0.y, clr1.x, clr1.y };

    dl->AddRectFilled(can0, can1, rgba_a(34, 28, 34, 0.92f), 4.0f);
    dl->AddRect(can0, can1, rgba_a(128, 112, 86, 0.90f), 4.0f, 0, 1.3f);
    draw_text_shadow(dl, g_font_small, 13.5f, ImVec2(can0.x + 22.0f, can0.y + 8.0f),
                     rgba_a(232, 224, 208, 1.0f), rgba_a(6, 4, 8, 0.9f),
                     use_gamepad_ui ? "B: Cancel" : "Esc: Cancel");
    out_rects.picker_cancel_btn = { can0.x, can0.y, can1.x, can1.y };

    const char *hint = use_gamepad_ui ? "D-Pad/Stick: Select   A: Assign" : "1-4 / Click: Assign   Right-Click: Clear";
    ImVec2 hsz = g_font_small->CalcTextSizeA(12.5f, FLT_MAX, 0.0f, hint);
    draw_text_shadow(dl, g_font_small, 12.5f, ImVec2((mx0 + mx1 - hsz.x) * 0.5f, btn_y0 + 9.0f),
                     rgba_a(184, 174, 152, 0.90f), rgba_a(6, 4, 8, 0.9f), hint);
}

static void hud_on_init(plume::RenderInterface *rhi, plume::RenderDevice *device) {
    std::lock_guard<std::mutex> lock(g_backend_mutex);
    g_rhi = rhi;
    g_device = device;
}

static void hud_on_deinit() {
    std::lock_guard<std::mutex> lock(g_backend_mutex);
    shutdown_backend_locked();
    g_device = nullptr;
    g_rhi = nullptr;
}

static void hud_on_draw(plume::RenderCommandList *list, plume::RenderFramebuffer *fb) {
    if (!list || !fb) return;

    CvlHudSnapshot snap{};
    {
        std::lock_guard<std::mutex> lock(g_snap_mutex);
        snap = g_snap;
    }

    const bool any_needed =
        snap.boss.active ||
        (g_anim.boss_display_alpha > 0.004f) ||
        (snap.quick_bar.visible && snap.quick_bar.master_alpha > 0.004f) ||
        (g_anim.quick_alpha > 0.004f) ||
        snap.inv_ui.visible ||
        snap.picker.open;

    if (!any_needed) {
        std::lock_guard<std::mutex> rlock(g_rects_mutex);
        g_hit_rects.valid = false;
        return;
    }

    std::lock_guard<std::mutex> lock(g_backend_mutex);
    if (!ensure_backend_locked(list, fb) || !g_hud_ctx) return;

    const auto now = std::chrono::steady_clock::now();
    float dt = 1.0f / 60.0f;
    if (g_anim.init) {
        dt = std::chrono::duration<float>(now - g_anim.last_time).count();
        dt = clampf(dt, 0.001f, 0.1f);
    } else {
        g_anim.init = true;
    }
    g_anim.last_time = now;

    const float W = static_cast<float>(fb->getWidth());
    const float H = static_cast<float>(fb->getHeight());
    if (W < 32.0f || H < 32.0f) return;

    ImGuiContext *prev = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(g_hud_ctx);

    ImGuiIO &io = ImGui::GetIO();
    io.DisplaySize = ImVec2(W, H);
    io.DeltaTime = dt;

    if (g_backend == BackendKind::Vulkan) {
        ImGui_ImplVulkan_NewFrame();
    }
#if defined(_WIN32) && !defined(RT64_DISABLE_D3D12)
    else if (g_backend == BackendKind::D3D12) {
        ImGui_ImplDX12_NewFrame();
    }
#endif

    ImGui::NewFrame();
    ImDrawList *dl = ImGui::GetForegroundDrawList();

    CvlHudHitRects new_rects{};
    draw_dark_souls_boss_bar(dl, W, H, snap.boss, dt);
    draw_quick_slots_bar(dl, W, H, snap.quick_bar, dt);
    draw_inv_ui_and_picker(dl, W, H, snap.inv_ui, snap.picker, snap.quick_bar.use_gamepad_ui, new_rects);

    ImGui::Render();
    ImDrawData *dd = ImGui::GetDrawData();
    if (dd && dd->CmdListsCount > 0) {
        if (g_backend == BackendKind::Vulkan) {
            auto *vk_cmd = static_cast<plume::VulkanCommandList *>(list);
            vk_cmd->checkActiveRenderPass();
            ImGui_ImplVulkan_RenderDrawData(dd, vk_cmd->vk);
        }
#if defined(_WIN32) && !defined(RT64_DISABLE_D3D12)
        else if (g_backend == BackendKind::D3D12) {
            auto *d3d_cmd = static_cast<plume::D3D12CommandList *>(list);
            d3d_cmd->checkDescriptorHeaps();
            ImGui_ImplDX12_RenderDrawData(dd, d3d_cmd->d3d);
        }
#endif
    }

    ImGui::SetCurrentContext(prev);

    {
        std::lock_guard<std::mutex> rlock(g_rects_mutex);
        g_hit_rects = new_rects;
    }
}

} // namespace

extern "C" {

void CvlHudRenderer_RegisterHooks(void) {
    RT64::SetRenderHooks(&hud_on_init, &hud_on_draw, &hud_on_deinit);
}

void CvlHudRenderer_UnregisterHooks(void) {
    RT64::SetRenderHooks(nullptr, nullptr, nullptr);
    std::lock_guard<std::mutex> lock(g_backend_mutex);
    shutdown_backend_locked();
    g_device = nullptr;
    g_rhi = nullptr;
}

bool CvlHudRenderer_IsReady(void) {
    return g_ready.load(std::memory_order_acquire);
}

void CvlHudRenderer_Publish(const CvlHudSnapshot *snap) {
    if (!snap) return;
    std::lock_guard<std::mutex> lock(g_snap_mutex);
    g_snap = *snap;
}

void CvlHudRenderer_GetHitRects(CvlHudHitRects *out_rects) {
    if (!out_rects) return;
    std::lock_guard<std::mutex> lock(g_rects_mutex);
    *out_rects = g_hit_rects;
}

} // extern "C"
