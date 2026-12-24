#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include "port/hud_renderer.h"
#include "port/rom_icons.h"
#include "golem_overlay/golem_overlay.h"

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
#include <unordered_map>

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
ImFont *g_font_glyph = nullptr;
ImFont *g_font_body = nullptr;
ImFont *g_font_small = nullptr;

enum class BackendKind { None, Vulkan, D3D12 };
BackendKind g_backend = BackendKind::None;
VkRenderPass g_vk_render_pass = VK_NULL_HANDLE;
VkDevice g_vk_device = VK_NULL_HANDLE;
std::unique_ptr<plume::RenderDescriptorSet> g_d3d_desc_set;
std::atomic<bool> g_ready{false};

struct GpuIconTex {
    ImTextureID id = 0;
    int width = 0;
    int height = 0;
    VkImage vk_image = VK_NULL_HANDLE;
    VkDeviceMemory vk_mem = VK_NULL_HANDLE;
    VkImageView vk_view = VK_NULL_HANDLE;
    VkSampler vk_sampler = VK_NULL_HANDLE;
    VkDescriptorSet vk_ds = VK_NULL_HANDLE;
};
std::unordered_map<int, GpuIconTex> g_item_tex;
std::unordered_map<int, GpuIconTex> g_sub_tex;
GpuIconTex g_font_tex{};
bool g_icons_uploaded = false;
float g_throw_alpha = 0.0f;

/* Present-thread animation state (purely visual smoothing) */
struct HudAnimState {
    bool init = false;
    std::chrono::steady_clock::time_point last_time{};
    float bar_shift_t = 0.0f;       /* 0 = bottom-center, 1 = bottom-left */
    float quick_alpha = 0.0f;
    float status_alpha = 0.0f;
    float pulse_time = 0.0f;
    float boss_display_alpha = 0.0f;
    float boss_top_y = 0.0f;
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
        g_font_title = io.Fonts->AddFontFromFileTTF(chosen, 44.0f);
        g_font_glyph = io.Fonts->AddFontFromFileTTF(chosen, 46.0f);
        g_font_body  = io.Fonts->AddFontFromFileTTF(chosen, 17.0f);
        g_font_small = io.Fonts->AddFontFromFileTTF(chosen, 13.0f);
    }
    if (!g_font_title) g_font_title = io.Fonts->AddFontDefault();
    if (!g_font_glyph) g_font_glyph = g_font_title;
    if (!g_font_body)  g_font_body  = g_font_title;
    if (!g_font_small) g_font_small = g_font_body;
    io.Fonts->Build();
}

static void destroy_gpu_icon_tex_vk(VkDevice dev, GpuIconTex &t) {
    if (t.vk_ds != VK_NULL_HANDLE) {
        if (GolemOverlay_HasBoundRendererBackend(g_hud_ctx)) {
            ImGui_ImplVulkan_RemoveTexture(t.vk_ds);
        }
        t.vk_ds = VK_NULL_HANDLE;
    }
    if (t.vk_sampler != VK_NULL_HANDLE) {
        vkDestroySampler(dev, t.vk_sampler, nullptr);
        t.vk_sampler = VK_NULL_HANDLE;
    }
    if (t.vk_view != VK_NULL_HANDLE) {
        vkDestroyImageView(dev, t.vk_view, nullptr);
        t.vk_view = VK_NULL_HANDLE;
    }
    if (t.vk_image != VK_NULL_HANDLE) {
        vkDestroyImage(dev, t.vk_image, nullptr);
        t.vk_image = VK_NULL_HANDLE;
    }
    if (t.vk_mem != VK_NULL_HANDLE) {
        vkFreeMemory(dev, t.vk_mem, nullptr);
        t.vk_mem = VK_NULL_HANDLE;
    }
    t.id = 0;
}

static void destroy_all_gpu_icons_locked() {
    if (g_backend == BackendKind::Vulkan && g_vk_device != VK_NULL_HANDLE) {
        for (auto &kv : g_item_tex) destroy_gpu_icon_tex_vk(g_vk_device, kv.second);
        for (auto &kv : g_sub_tex) destroy_gpu_icon_tex_vk(g_vk_device, kv.second);
        destroy_gpu_icon_tex_vk(g_vk_device, g_font_tex);
    }
    g_item_tex.clear();
    g_sub_tex.clear();
    g_font_tex = {};
    g_icons_uploaded = false;
}

static uint32_t find_vk_mem_type(VkPhysicalDevice phys, uint32_t type_filter, VkMemoryPropertyFlags props) {
    VkPhysicalDeviceMemoryProperties mp{};
    vkGetPhysicalDeviceMemoryProperties(phys, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i) {
        if ((type_filter & (1u << i)) && ((mp.memoryTypes[i].propertyFlags & props) == props)) {
            return i;
        }
    }
    return UINT32_MAX;
}

static bool upload_rgba_vulkan(plume::VulkanDevice *vk_dev, plume::VulkanCommandList *vk_cmd,
                               const uint8_t *rgba, int w, int h, GpuIconTex &out) {
    if (!vk_dev || !vk_cmd || !vk_cmd->queue || !vk_cmd->queue->queue || !rgba || w <= 0 || h <= 0) {
        return false;
    }
    VkDevice dev = vk_dev->vk;
    VkPhysicalDevice phys = vk_dev->physicalDevice;
    VkQueue queue = vk_cmd->queue->queue->vk;
    const uint32_t queue_family = vk_cmd->queue->familyIndex;
    const VkDeviceSize img_bytes = static_cast<VkDeviceSize>(w) * static_cast<VkDeviceSize>(h) * 4u;

    /* Staging buffer */
    VkBuffer staging_buf = VK_NULL_HANDLE;
    VkDeviceMemory staging_mem = VK_NULL_HANDLE;
    VkBufferCreateInfo bci{};
    bci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bci.size = img_bytes;
    bci.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateBuffer(dev, &bci, nullptr, &staging_buf) != VK_SUCCESS) return false;

    VkMemoryRequirements bmreq{};
    vkGetBufferMemoryRequirements(dev, staging_buf, &bmreq);
    const uint32_t sm_idx = find_vk_mem_type(phys, bmreq.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    if (sm_idx == UINT32_MAX) {
        vkDestroyBuffer(dev, staging_buf, nullptr);
        return false;
    }
    VkMemoryAllocateInfo bai{};
    bai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    bai.allocationSize = bmreq.size;
    bai.memoryTypeIndex = sm_idx;
    if (vkAllocateMemory(dev, &bai, nullptr, &staging_mem) != VK_SUCCESS) {
        vkDestroyBuffer(dev, staging_buf, nullptr);
        return false;
    }
    vkBindBufferMemory(dev, staging_buf, staging_mem, 0);
    void *mapped = nullptr;
    if (vkMapMemory(dev, staging_mem, 0, img_bytes, 0, &mapped) != VK_SUCCESS || !mapped) {
        vkFreeMemory(dev, staging_mem, nullptr);
        vkDestroyBuffer(dev, staging_buf, nullptr);
        return false;
    }
    std::memcpy(mapped, rgba, static_cast<size_t>(img_bytes));
    vkUnmapMemory(dev, staging_mem);

    /* Device-local image */
    VkImageCreateInfo ici{};
    ici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ici.imageType = VK_IMAGE_TYPE_2D;
    ici.format = VK_FORMAT_R8G8B8A8_UNORM;
    ici.extent = { static_cast<uint32_t>(w), static_cast<uint32_t>(h), 1u };
    ici.mipLevels = 1u;
    ici.arrayLayers = 1u;
    ici.samples = VK_SAMPLE_COUNT_1_BIT;
    ici.tiling = VK_IMAGE_TILING_OPTIMAL;
    ici.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    ici.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (vkCreateImage(dev, &ici, nullptr, &out.vk_image) != VK_SUCCESS) {
        vkFreeMemory(dev, staging_mem, nullptr);
        vkDestroyBuffer(dev, staging_buf, nullptr);
        return false;
    }
    VkMemoryRequirements imreq{};
    vkGetImageMemoryRequirements(dev, out.vk_image, &imreq);
    const uint32_t im_idx = find_vk_mem_type(phys, imreq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (im_idx == UINT32_MAX) {
        destroy_gpu_icon_tex_vk(dev, out);
        vkFreeMemory(dev, staging_mem, nullptr);
        vkDestroyBuffer(dev, staging_buf, nullptr);
        return false;
    }
    VkMemoryAllocateInfo iai{};
    iai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    iai.allocationSize = imreq.size;
    iai.memoryTypeIndex = im_idx;
    if (vkAllocateMemory(dev, &iai, nullptr, &out.vk_mem) != VK_SUCCESS) {
        destroy_gpu_icon_tex_vk(dev, out);
        vkFreeMemory(dev, staging_mem, nullptr);
        vkDestroyBuffer(dev, staging_buf, nullptr);
        return false;
    }
    vkBindImageMemory(dev, out.vk_image, out.vk_mem, 0);

    /* One-shot command pool + buffer + fence */
    VkCommandPool pool = VK_NULL_HANDLE;
    VkCommandPoolCreateInfo pci{};
    pci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pci.queueFamilyIndex = queue_family;
    pci.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
    bool upload_ok = false;
    if (vkCreateCommandPool(dev, &pci, nullptr, &pool) == VK_SUCCESS) {
        VkCommandBufferAllocateInfo cbi{};
        cbi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        cbi.commandPool = pool;
        cbi.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cbi.commandBufferCount = 1u;
        VkCommandBuffer cb = VK_NULL_HANDLE;
        if (vkAllocateCommandBuffers(dev, &cbi, &cb) == VK_SUCCESS) {
            VkCommandBufferBeginInfo bi{};
            bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
            bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
            vkBeginCommandBuffer(cb, &bi);

            VkImageMemoryBarrier b1{};
            b1.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
            b1.srcAccessMask = 0;
            b1.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            b1.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
            b1.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
            b1.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            b1.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            b1.image = out.vk_image;
            b1.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u };
            vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                                 0, 0, nullptr, 0, nullptr, 1, &b1);

            VkBufferImageCopy region{};
            region.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u };
            region.imageExtent = { static_cast<uint32_t>(w), static_cast<uint32_t>(h), 1u };
            vkCmdCopyBufferToImage(cb, staging_buf, out.vk_image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

            VkImageMemoryBarrier b2{};
            b2.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
            b2.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            b2.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
            b2.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
            b2.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            b2.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            b2.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            b2.image = out.vk_image;
            b2.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u };
            vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                                 0, 0, nullptr, 0, nullptr, 1, &b2);

            vkEndCommandBuffer(cb);

            VkFence fence = VK_NULL_HANDLE;
            VkFenceCreateInfo fci{};
            fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
            if (vkCreateFence(dev, &fci, nullptr, &fence) == VK_SUCCESS) {
                VkSubmitInfo si{};
                si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
                si.commandBufferCount = 1u;
                si.pCommandBuffers = &cb;
                VkResult submit_res = VK_ERROR_UNKNOWN;
                {
                    std::unique_lock<std::mutex> qlock;
                    if (vk_cmd->queue->queue->mutex) {
                        qlock = std::unique_lock<std::mutex>(*vk_cmd->queue->queue->mutex);
                    }
                    submit_res = vkQueueSubmit(queue, 1u, &si, fence);
                }
                if (submit_res == VK_SUCCESS) {
                    vkWaitForFences(dev, 1u, &fence, VK_TRUE, UINT64_MAX);
                    upload_ok = true;
                }
                vkDestroyFence(dev, fence, nullptr);
            }
        }
        vkDestroyCommandPool(dev, pool, nullptr);
    }

    vkFreeMemory(dev, staging_mem, nullptr);
    vkDestroyBuffer(dev, staging_buf, nullptr);
    if (!upload_ok) {
        destroy_gpu_icon_tex_vk(dev, out);
        return false;
    }

    VkImageViewCreateInfo ivci{};
    ivci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    ivci.image = out.vk_image;
    ivci.viewType = VK_IMAGE_VIEW_TYPE_2D;
    ivci.format = VK_FORMAT_R8G8B8A8_UNORM;
    ivci.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u };
    if (vkCreateImageView(dev, &ivci, nullptr, &out.vk_view) != VK_SUCCESS) {
        destroy_gpu_icon_tex_vk(dev, out);
        return false;
    }

    /* ImGui 1.92's Vulkan backend uses its built-in sampler directly. */
    {
        GolemImGuiContextScope scope(g_hud_ctx);
        if (GolemOverlay_HasBoundRendererBackend(g_hud_ctx)) {
            out.vk_ds = ImGui_ImplVulkan_AddTexture(out.vk_view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        }
    }
    if (out.vk_ds == VK_NULL_HANDLE) {
        destroy_gpu_icon_tex_vk(dev, out);
        return false;
    }
    out.id = reinterpret_cast<ImTextureID>(out.vk_ds);
    out.width = w;
    out.height = h;
    return true;
}

static void ensure_rom_icons_uploaded_locked(plume::RenderCommandList *list) {
    if (g_icons_uploaded || !CvlRomIcons_IsLoaded() || g_backend != BackendKind::Vulkan || !g_device || !list) {
        return;
    }
    auto *vk_dev = static_cast<plume::VulkanDevice *>(g_device);
    auto *vk_cmd = static_cast<plume::VulkanCommandList *>(list);

    static const int kItemIds[] = { 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x14, 0x15 };
    for (int id : kItemIds) {
        const uint8_t *rgba = nullptr;
        int w = 0, h = 0;
        if (CvlRomIcons_GetItemRgba(id, &rgba, &w, &h)) {
            GpuIconTex tex{};
            if (upload_rgba_vulkan(vk_dev, vk_cmd, rgba, w, h, tex)) {
                g_item_tex[id] = tex;
            }
        }
    }
    for (int sub_id = 1; sub_id <= 4; ++sub_id) {
        const uint8_t *rgba = nullptr;
        int w = 0, h = 0;
        if (CvlRomIcons_GetSubweaponRgba(sub_id, &rgba, &w, &h)) {
            GpuIconTex tex{};
            if (upload_rgba_vulkan(vk_dev, vk_cmd, rgba, w, h, tex)) {
                g_sub_tex[sub_id] = tex;
            }
        }
    }
    {
        const uint8_t *rgba = nullptr;
        int w = 0, h = 0;
        if (CvlRomIcons_GetFontAtlas(&rgba, &w, &h)) {
            GpuIconTex tex{};
            if (upload_rgba_vulkan(vk_dev, vk_cmd, rgba, w, h, tex)) {
                g_font_tex = tex;
            }
        }
    }
    g_icons_uploaded = true;
}

static void shutdown_backend_locked() {
    if (!g_hud_ctx) {
        g_backend = BackendKind::None;
        g_ready.store(false, std::memory_order_release);
        return;
    }

    if (g_backend == BackendKind::Vulkan && g_vk_device != VK_NULL_HANDLE) {
        /* Wait for GPU idle BEFORE acquiring the process-wide ImGui context lock
         * so the main/UI thread is never stalled waiting on vkDeviceWaitIdle. */
        vkDeviceWaitIdle(g_vk_device);
    }

    GolemImGuiContextScope lock(nullptr, false);
    ImGuiContext *prev = GolemOverlay_SwapImGuiContext(g_hud_ctx);

    destroy_all_gpu_icons_locked();

    if (g_backend == BackendKind::Vulkan) {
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
    GolemOverlay_SwapImGuiContext((prev == g_hud_ctx) ? nullptr : prev);
    g_hud_ctx = nullptr;
    g_font_title = nullptr;
    g_font_glyph = nullptr;
    g_font_body = nullptr;
    g_font_small = nullptr;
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

        GolemImGuiContextScope lock(nullptr, false);
        ImGuiContext *prev = GolemOverlay_SwapImGuiContext(nullptr);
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
        info.DescriptorPoolSize = std::max<uint32_t>(IMGUI_IMPL_VULKAN_MINIMUM_SAMPLED_IMAGE_POOL_SIZE, 32u);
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
            g_font_title = g_font_glyph = g_font_body = g_font_small = nullptr;
        }
        GolemOverlay_SwapImGuiContext(prev);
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

    GolemImGuiContextScope lock(nullptr, false);
    ImGuiContext *prev = GolemOverlay_SwapImGuiContext(nullptr);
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
        g_font_title = g_font_glyph = g_font_body = g_font_small = nullptr;
    }
    GolemOverlay_SwapImGuiContext(prev);
    return ok;
#else
    return false;
#endif
}

/* ---- Diegetic N64 320x240 Integer-Pixel Grid Primitives & Authentic ROM CI4 Font ---- */
static inline float n64_snap(float v, float u) {
    return std::floor(v / u + 0.5f) * u;
}

static inline void n64_rect(ImDrawList *dl, float x0, float y0, float w, float h, ImU32 col, float u) {
    if (w <= 0.0f || h <= 0.0f) return;
    const float sx0 = n64_snap(x0, u);
    const float sy0 = n64_snap(y0, u);
    const float sx1 = n64_snap(x0 + w, u);
    const float sy1 = n64_snap(y0 + h, u);
    if (sx1 <= sx0 || sy1 <= sy0) return;
    dl->AddRectFilled(ImVec2(sx0, sy0), ImVec2(sx1, sy1), col);
}

/* Chunky 1999 N64 stepped-corner gothic iron/brass/stone frame (strictly integer N64 px) */
static void n64_frame(ImDrawList *dl, float x0, float y0, float w, float h,
                      ImU32 bg_col, ImU32 outer_col, ImU32 rim_col,
                      ImU32 hi_col, ImU32 sh_col, float u) {
    const float sx0 = n64_snap(x0, u);
    const float sy0 = n64_snap(y0, u);
    const float sx1 = n64_snap(x0 + w, u);
    const float sy1 = n64_snap(y0 + h, u);
    const float pw = sx1 - sx0;
    const float ph = sy1 - sy0;
    if (pw < 6.0f * u || ph < 6.0f * u) {
        dl->AddRectFilled(ImVec2(sx0, sy0), ImVec2(sx1, sy1), bg_col);
        return;
    }

    /* Outer 1px stepped black outline (missing 1x1 corners) */
    dl->AddRectFilled(ImVec2(sx0 + u, sy0), ImVec2(sx1 - u, sy1), outer_col);
    dl->AddRectFilled(ImVec2(sx0, sy0 + u), ImVec2(sx1, sy1 - u), outer_col);

    /* 1px metallic iron/brass rim inside outline */
    dl->AddRectFilled(ImVec2(sx0 + u, sy0 + u), ImVec2(sx1 - u, sy1 - u), rim_col);
    /* Top & left specular highlight strips */
    dl->AddRectFilled(ImVec2(sx0 + u, sy0 + u), ImVec2(sx1 - 2.0f * u, sy0 + 2.0f * u), hi_col);
    dl->AddRectFilled(ImVec2(sx0 + u, sy0 + u), ImVec2(sx0 + 2.0f * u, sy1 - 2.0f * u), hi_col);
    /* Bottom & right shadow bevel strips */
    dl->AddRectFilled(ImVec2(sx0 + 2.0f * u, sy1 - 2.0f * u), ImVec2(sx1 - u, sy1 - u), sh_col);
    dl->AddRectFilled(ImVec2(sx1 - 2.0f * u, sy0 + 2.0f * u), ImVec2(sx1 - u, sy1 - u), sh_col);

    /* Inner dark stone/parchment fill */
    dl->AddRectFilled(ImVec2(sx0 + 2.0f * u, sy0 + 2.0f * u), ImVec2(sx1 - 2.0f * u, sy1 - 2.0f * u), bg_col);
    /* 1px inner dark undercut along top & left */
    const ImU32 undercut = IM_COL32(0, 0, 0, static_cast<uint8_t>(((outer_col >> 24) & 0xFFu) * 45u / 100u));
    if (pw > 8.0f * u && ph > 8.0f * u) {
        dl->AddRectFilled(ImVec2(sx0 + 2.0f * u, sy0 + 2.0f * u), ImVec2(sx1 - 2.0f * u, sy0 + 3.0f * u), undercut);
        dl->AddRectFilled(ImVec2(sx0 + 2.0f * u, sy0 + 2.0f * u), ImVec2(sx0 + 3.0f * u, sy1 - 2.0f * u), undercut);
    }
}

/* Chunky 7x7 N64-pixel D-pad cross (0=Up, 1=Right, 2=Down, 3=Left) */
static void n64_dpad_glyph(ImDrawList *dl, float x0, float y0, int dir, float u, float alpha) {
    const float bx = n64_snap(x0, u);
    const float by = n64_snap(y0, u);
    const ImU32 outline = rgba_a(6, 4, 6, 0.96f * alpha);
    const ImU32 dim_arm = rgba_a(96, 86, 78, 0.94f * alpha);
    const ImU32 lit_arm = rgba_a(248, 206, 98, alpha);
    const ImU32 center_c = rgba_a(54, 46, 40, 0.98f * alpha);

    /* 7x7 stepped cross outline */
    dl->AddRectFilled(ImVec2(bx + 2.0f * u, by), ImVec2(bx + 5.0f * u, by + 7.0f * u), outline);
    dl->AddRectFilled(ImVec2(bx, by + 2.0f * u), ImVec2(bx + 7.0f * u, by + 5.0f * u), outline);

    /* 4 directional arms (1x1..1x2 N64 px) */
    dl->AddRectFilled(ImVec2(bx + 3.0f * u, by + 1.0f * u), ImVec2(bx + 4.0f * u, by + 3.0f * u), (dir == 0) ? lit_arm : dim_arm); /* Up */
    dl->AddRectFilled(ImVec2(bx + 4.0f * u, by + 3.0f * u), ImVec2(bx + 6.0f * u, by + 4.0f * u), (dir == 1) ? lit_arm : dim_arm); /* Right */
    dl->AddRectFilled(ImVec2(bx + 3.0f * u, by + 4.0f * u), ImVec2(bx + 4.0f * u, by + 6.0f * u), (dir == 2) ? lit_arm : dim_arm); /* Down */
    dl->AddRectFilled(ImVec2(bx + 1.0f * u, by + 3.0f * u), ImVec2(bx + 3.0f * u, by + 4.0f * u), (dir == 3) ? lit_arm : dim_arm); /* Left */
    dl->AddRectFilled(ImVec2(bx + 3.0f * u, by + 3.0f * u), ImVec2(bx + 4.0f * u, by + 4.0f * u), center_c);
}

/* Chunky 5x7 N64-pixel right-pointing Castlevania selector triangle with 1px black outline */
static void n64_cursor_tri(ImDrawList *dl, float x0, float cy, float u, ImU32 col) {
    const float bx = n64_snap(x0, u);
    const float by = n64_snap(cy - 3.5f * u, u);
    const uint8_t a_u8 = static_cast<uint8_t>((col >> 24) & 0xFFu);
    const ImU32 blk = IM_COL32(0, 0, 0, a_u8);
    /* Black outline columns */
    dl->AddRectFilled(ImVec2(bx, by), ImVec2(bx + u, by + 7.0f * u), blk);
    dl->AddRectFilled(ImVec2(bx + u, by + u), ImVec2(bx + 2.0f * u, by + 6.0f * u), blk);
    dl->AddRectFilled(ImVec2(bx + 2.0f * u, by + 2.0f * u), ImVec2(bx + 3.0f * u, by + 5.0f * u), blk);
    dl->AddRectFilled(ImVec2(bx + 3.0f * u, by + 3.0f * u), ImVec2(bx + 4.0f * u, by + 4.0f * u), blk);
    /* Inner gold/bright triangle columns */
    dl->AddRectFilled(ImVec2(bx + u, by + u), ImVec2(bx + 2.0f * u, by + 6.0f * u), col);
    dl->AddRectFilled(ImVec2(bx + 2.0f * u, by + 2.0f * u), ImVec2(bx + 3.0f * u, by + 5.0f * u), col);
    dl->AddRectFilled(ImVec2(bx + 3.0f * u, by + 3.0f * u), ImVec2(bx + 4.0f * u, by + 4.0f * u), col);
    /* Re-ink outer border edges cleanly */
    dl->AddRectFilled(ImVec2(bx, by), ImVec2(bx + u, by + 7.0f * u), blk);
    dl->AddRectFilled(ImVec2(bx + 4.0f * u, by + 3.0f * u), ImVec2(bx + 5.0f * u, by + 4.0f * u), blk);
    dl->AddRectFilled(ImVec2(bx + 1.0f * u, by + 0.0f * u), ImVec2(bx + 2.0f * u, by + 1.0f * u), blk);
    dl->AddRectFilled(ImVec2(bx + 1.0f * u, by + 6.0f * u), ImVec2(bx + 2.0f * u, by + 7.0f * u), blk);
}

static float measure_n64_text(const char *text, float scale, float u) {
    if (!text || !text[0]) return 0.0f;
    if (g_font_tex.id == 0) {
        return g_font_body ? g_font_body->CalcTextSizeA(16.0f * scale * u, FLT_MAX, 0.0f, text).x : 0.0f;
    }
    float total_n64 = 0.0f;
    for (const unsigned char *p = reinterpret_cast<const unsigned char *>(text); *p; ++p) {
        unsigned char ch = *p;
        if (ch < 0x20 || ch > 0x7F) ch = ' ';
        CvlRomFontGlyph g{};
        if (CvlRomIcons_GetFontGlyph(ch, &g)) {
            total_n64 += static_cast<float>(g.advance) * scale;
        } else {
            total_n64 += 6.0f * scale;
        }
    }
    return total_n64 * u;
}

static void draw_n64_text(ImDrawList *dl, ImVec2 pos, const char *text, float scale, float u, ImU32 tint_col) {
    if (!text || !text[0]) return;
    if (g_font_tex.id == 0) {
        const float sz = 16.0f * scale * u;
        const ImU32 sh = IM_COL32(0, 0, 0, static_cast<uint8_t>((tint_col >> 24) & 0xFFu));
        dl->AddText(g_font_body, sz, ImVec2(pos.x + u, pos.y + u), sh, text);
        dl->AddText(g_font_body, sz, pos, tint_col, text);
        return;
    }
    float cx = std::floor(pos.x + 0.5f);
    const float cy = std::floor(pos.y + 0.5f);
    const float gh = 16.0f * scale * u;
    for (const unsigned char *p = reinterpret_cast<const unsigned char *>(text); *p; ++p) {
        unsigned char ch = *p;
        if (ch < 0x20 || ch > 0x7F) ch = ' ';
        CvlRomFontGlyph g{};
        if (!CvlRomIcons_GetFontGlyph(ch, &g)) {
            cx += 6.0f * scale * u;
            continue;
        }
        if (ch != ' ') {
            const float gw = static_cast<float>(g.width) * scale * u;
            dl->AddImage(g_font_tex.id,
                         ImVec2(cx, cy),
                         ImVec2(cx + gw, cy + gh),
                         ImVec2(g.u0, g.v0),
                         ImVec2(g.u1, g.v1),
                         tint_col);
        }
        cx += static_cast<float>(g.advance) * scale * u;
    }
}

static void draw_n64_text_centered(ImDrawList *dl, float center_x, float center_y,
                                   const char *text, float scale, float u, ImU32 tint_col) {
    const float tw = measure_n64_text(text, scale, u);
    const float th = 16.0f * scale * u;
    draw_n64_text(dl, ImVec2(center_x - tw * 0.5f, center_y - th * 0.5f), text, scale, u, tint_col);
}

static void draw_n64_text_wrapped(ImDrawList *dl, float x0, float y0, float max_w,
                                  const char *text, float scale, float u, ImU32 tint_col, float line_h_n64) {
    if (!text || !text[0] || max_w <= 4.0f) return;
    char line[160]{};
    size_t line_len = 0;
    float cur_y = y0;
    const float step_y = line_h_n64 * u;
    const char *s = text;
    while (*s) {
        while (*s == ' ') s++;
        if (!*s) break;
        const char *wstart = s;
        while (*s && *s != ' ') s++;
        const size_t wlen = static_cast<size_t>(s - wstart);

        char cand[160]{};
        if (line_len > 0) {
            if (line_len + 1 + wlen >= sizeof(cand)) {
                draw_n64_text(dl, ImVec2(x0, cur_y), line, scale, u, tint_col);
                cur_y += step_y;
                line_len = 0;
                line[0] = '\0';
            } else {
                std::memcpy(cand, line, line_len);
                cand[line_len] = ' ';
                std::memcpy(cand + line_len + 1, wstart, wlen);
                cand[line_len + 1 + wlen] = '\0';
            }
        }
        if (line_len == 0) {
            const size_t copy_n = std::min(wlen, sizeof(cand) - 1);
            std::memcpy(cand, wstart, copy_n);
            cand[copy_n] = '\0';
        }
        if (line_len > 0 && measure_n64_text(cand, scale, u) > max_w) {
            draw_n64_text(dl, ImVec2(x0, cur_y), line, scale, u, tint_col);
            cur_y += step_y;
            const size_t copy_n = std::min(wlen, sizeof(line) - 1);
            std::memcpy(line, wstart, copy_n);
            line[copy_n] = '\0';
            line_len = copy_n;
        } else {
            std::strncpy(line, cand, sizeof(line) - 1);
            line[sizeof(line) - 1] = '\0';
            line_len = std::strlen(line);
        }
    }
    if (line_len > 0) {
        draw_n64_text(dl, ImVec2(x0, cur_y), line, scale, u, tint_col);
    }
}

/* ---- Authentic In-Game Item Artwork (32x32 4x nearest-neighbor pixel density) ---- */
static void draw_item_icon(ImDrawList *dl, int32_t item_id, ImVec2 center, float size, float alpha) {
    if (alpha <= 0.01f) return;
    auto it = g_item_tex.find(item_id);
    if (it != g_item_tex.end() && it->second.id != 0) {
        const float half = std::floor(size * 0.50f + 0.5f);
        const ImVec2 p0(std::floor(center.x - half + 0.5f), std::floor(center.y - half + 0.5f));
        const ImVec2 p1(p0.x + half * 2.0f, p0.y + half * 2.0f);
        dl->AddImage(it->second.id, p0, p1, ImVec2(0, 0), ImVec2(1, 1), rgba_a(255, 255, 255, alpha));
        return;
    }
    const float r = size * 0.42f;
    const float ss = std::max(1.0f, size / 42.0f);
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
        dl->AddCircle(ImVec2(center.x - r * 0.14f, center.y - r * 0.10f), r * 0.54f, rgba_a(78, 36, 16, alpha * 0.9f), 20, 1.5f * ss);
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
        dl->AddLine(ImVec2(center.x - r * 0.35f, center.y - r * 0.15f), ImVec2(center.x + r * 0.25f, center.y + r * 0.08f), rgba_a(236, 200, 178, alpha * 0.85f), 2.0f * ss);
        dl->AddCircleFilled(ImVec2(center.x - r * 0.10f, center.y + r * 0.08f), r * 0.16f, rgba_a(238, 228, 208, alpha));
        dl->AddPolyline(poly, 5, rgba_a(68, 24, 18, alpha), ImDrawFlags_Closed, 1.8f * ss);
        break;
    }
    case 0x09: { /* Healing Kit: leather pouch with crimson/white cross */
        ImVec2 p0(center.x - r * 0.68f, center.y - r * 0.42f);
        ImVec2 p1(center.x + r * 0.68f, center.y + r * 0.58f);
        dl->AddRectFilled(ImVec2(center.x - r * 0.28f, center.y - r * 0.68f), ImVec2(center.x + r * 0.28f, center.y - r * 0.38f), rgba_a(120, 96, 62, alpha), 3.0f * ss);
        dl->AddRectFilled(p0, p1, rgba_a(214, 202, 178, alpha), 4.0f * ss);
        dl->AddRect(p0, p1, rgba_a(98, 72, 48, alpha), 4.0f * ss, 0, 2.0f * ss);
        const float cw = r * 0.20f, cl = r * 0.40f;
        const ImVec2 cc(center.x, center.y + r * 0.08f);
        dl->AddRectFilled(ImVec2(cc.x - cw, cc.y - cl), ImVec2(cc.x + cw, cc.y + cl), rgba_a(184, 28, 36, alpha), 1.5f * ss);
        dl->AddRectFilled(ImVec2(cc.x - cl, cc.y - cw), ImVec2(cc.x + cl, cc.y + cw), rgba_a(184, 28, 36, alpha), 1.5f * ss);
        break;
    }
    case 0x0A: { /* Purifying: glowing pale-blue crystalline vial */
        dl->AddRectFilled(ImVec2(center.x - r * 0.22f, center.y - r * 0.72f), ImVec2(center.x + r * 0.22f, center.y - r * 0.46f), rgba_a(178, 178, 192, alpha), 2.0f * ss);
        dl->AddRectFilled(ImVec2(center.x - r * 0.16f, center.y - r * 0.48f), ImVec2(center.x + r * 0.16f, center.y - r * 0.18f), rgba_a(196, 224, 248, alpha * 0.85f));
        dl->AddCircleFilled(ImVec2(center.x, center.y + r * 0.20f), r * 0.48f, rgba_a(118, 196, 248, alpha * 0.90f));
        dl->AddCircleFilled(ImVec2(center.x - r * 0.15f, center.y + r * 0.08f), r * 0.16f, rgba_a(230, 248, 255, alpha * 0.90f));
        dl->AddCircle(ImVec2(center.x, center.y + r * 0.20f), r * 0.50f, rgba_a(210, 232, 250, alpha), 20, 1.6f * ss);
        break;
    }
    case 0x0B: { /* Cure Ampoule: sleek emerald glass ampoule */
        dl->AddRectFilled(ImVec2(center.x - r * 0.18f, center.y - r * 0.72f), ImVec2(center.x + r * 0.18f, center.y - r * 0.48f), rgba_a(206, 200, 176, alpha), 2.0f * ss);
        ImVec2 neck0(center.x - r * 0.14f, center.y - r * 0.48f);
        ImVec2 neck1(center.x + r * 0.14f, center.y - r * 0.24f);
        dl->AddRectFilled(neck0, neck1, rgba_a(178, 238, 196, alpha * 0.85f));
        ImVec2 b0(center.x - r * 0.36f, center.y - r * 0.24f);
        ImVec2 b1(center.x + r * 0.36f, center.y + r * 0.62f);
        dl->AddRectFilled(b0, b1, rgba_a(44, 176, 98, alpha), r * 0.28f);
        dl->AddRectFilled(ImVec2(b0.x + r * 0.10f, b0.y + r * 0.16f), ImVec2(b0.x + r * 0.24f, b1.y - r * 0.16f), rgba_a(172, 248, 192, alpha * 0.72f), 2.0f * ss);
        dl->AddRect(b0, b1, rgba_a(200, 242, 214, alpha), r * 0.28f, 0, 1.5f * ss);
        break;
    }
    case 0x14: { /* Sun Card: gilded ivory tarot card with amber sun */
        ImVec2 c0(center.x - r * 0.50f, center.y - r * 0.68f);
        ImVec2 c1(center.x + r * 0.50f, center.y + r * 0.68f);
        dl->AddRectFilled(c0, c1, rgba_a(232, 214, 172, alpha), 3.0f * ss);
        dl->AddRect(c0, c1, rgba_a(188, 134, 42, alpha), 3.0f * ss, 0, 2.0f * ss);
        dl->AddCircleFilled(center, r * 0.24f, rgba_a(228, 148, 28, alpha));
        for (int i = 0; i < 8; ++i) {
            float ang = i * (3.14159265f * 0.25f);
            ImVec2 r0(center.x + std::cos(ang) * r * 0.29f, center.y + std::sin(ang) * r * 0.29f);
            ImVec2 r1(center.x + std::cos(ang) * r * 0.42f, center.y + std::sin(ang) * r * 0.42f);
            dl->AddLine(r0, r1, rgba_a(224, 136, 20, alpha), 1.6f * ss);
        }
        break;
    }
    case 0x15: { /* Moon Card: indigo tarot card with silver crescent */
        ImVec2 c0(center.x - r * 0.50f, center.y - r * 0.68f);
        ImVec2 c1(center.x + r * 0.50f, center.y + r * 0.68f);
        dl->AddRectFilled(c0, c1, rgba_a(36, 38, 86, alpha), 3.0f * ss);
        dl->AddRect(c0, c1, rgba_a(168, 178, 214, alpha), 3.0f * ss, 0, 2.0f * ss);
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

static void draw_diamond(ImDrawList *dl, ImVec2 c, float r, ImU32 fill, ImU32 border, float thickness = 1.3f) {
    ImVec2 pts[4] = {
        ImVec2(c.x, c.y - r),
        ImVec2(c.x + r, c.y),
        ImVec2(c.x, c.y + r),
        ImVec2(c.x - r, c.y),
    };
    dl->AddConvexPolyFilled(pts, 4, fill);
    dl->AddPolyline(pts, 4, border, ImDrawFlags_Closed, thickness);
}

/* Diegetic gothic stepped iron-and-tarnished-brass frame helpers */
static void draw_chamfer_poly(ImDrawList *dl, ImVec2 p0, ImVec2 p1, float c, ImU32 fill_top, ImU32 fill_bot,
                              bool use_grad, ImU32 border_outer, float thick) {
    ImVec2 pts[8] = {
        ImVec2(p0.x + c, p0.y), ImVec2(p1.x - c, p0.y),
        ImVec2(p1.x, p0.y + c), ImVec2(p1.x, p1.y - c),
        ImVec2(p1.x - c, p1.y), ImVec2(p0.x + c, p1.y),
        ImVec2(p0.x, p1.y - c), ImVec2(p0.x, p0.y + c),
    };
    if (use_grad) {
        dl->AddConvexPolyFilled(pts, 8, fill_top);
        dl->AddRectFilledMultiColor(ImVec2(p0.x + c * 0.5f, p0.y + c * 0.5f),
                                    ImVec2(p1.x - c * 0.5f, p1.y - c * 0.5f),
                                    fill_top, fill_top, fill_bot, fill_bot);
    } else {
        dl->AddConvexPolyFilled(pts, 8, fill_top);
    }
    if (thick > 0.0f) {
        dl->AddPolyline(pts, 8, border_outer, ImDrawFlags_Closed, thick);
    }
}

static void draw_brass_rivet(ImDrawList *dl, ImVec2 pos, float r, float a) {
    dl->AddCircleFilled(ImVec2(pos.x + 0.6f, pos.y + 0.6f), r, rgba_a(8, 5, 7, 0.90f * a), 8);
    dl->AddCircleFilled(pos, r, rgba_a(166, 134, 80, 0.96f * a), 8);
    dl->AddCircleFilled(ImVec2(pos.x - r * 0.25f, pos.y - r * 0.25f), std::max(0.7f, r * 0.42f),
                        rgba_a(236, 206, 146, 0.85f * a), 8);
}

static void draw_gothic_finial(ImDrawList *dl, ImVec2 tip_anchor, float h, int dir, float a) {
    /* Multi-part wrought-iron & tarnished-brass spearpoint cap (dir: -1 left, +1 right) */
    const float sx = static_cast<float>(dir);
    const float outer_r = h * 0.95f;
    const float spear_len = h * 1.95f;
    const float barb_w = h * 0.68f;
    const ImVec2 base = tip_anchor;

    /* Spear blade */
    ImVec2 blade[4] = {
        ImVec2(base.x + sx * spear_len, base.y),
        ImVec2(base.x + sx * outer_r * 0.35f, base.y - barb_w),
        ImVec2(base.x - sx * outer_r * 0.45f, base.y),
        ImVec2(base.x + sx * outer_r * 0.35f, base.y + barb_w),
    };
    dl->AddConvexPolyFilled(blade, 4, rgba_a(34, 25, 22, 0.97f * a));
    dl->AddPolyline(blade, 4, rgba_a(162, 130, 80, 0.96f * a), ImDrawFlags_Closed, 1.3f);

    /* Center ornate diamond + recessed iron core + rivet */
    draw_diamond(dl, base, outer_r * 0.72f, rgba_a(66, 50, 34, 0.98f * a), rgba_a(194, 160, 102, 0.98f * a), 1.4f);
    draw_diamond(dl, base, outer_r * 0.38f, rgba_a(22, 14, 16, 0.98f * a), rgba_a(118, 92, 58, 0.90f * a), 1.0f);
    draw_brass_rivet(dl, base, std::max(1.6f, h * 0.16f), a);
    /* Top warm bevel line */
    dl->AddLine(ImVec2(base.x, base.y - barb_w * 0.85f),
                ImVec2(base.x + sx * spear_len * 0.90f, base.y),
                rgba_a(228, 196, 134, 0.65f * a), 1.0f);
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
    if (a <= 0.004f) {
        g_anim.boss_top_y = 0.0f;
        return;
    }

    /* Diegetic N64 pixel-grid gothic boss gauge */
    const float u = H / 240.0f;
    const float bar_w = n64_snap(clampf(W * 0.56f, 160.0f * u, W * 0.68f), u);
    const float bar_h = n64_snap(5.0f * u, u);
    const float bar_x = n64_snap((W - bar_w) * 0.5f, u);
    const float bar_y = n64_snap(H - 18.0f * u, u);
    const float title_scale = 0.85f;
    const float title_h = 16.0f * title_scale * u;
    g_anim.boss_top_y = bar_y - title_h - 6.0f * u;

    /* Subtle dark shadow band */
    dl->AddRectFilledMultiColor(
        ImVec2(0.0f, bar_y - title_h - 8.0f * u), ImVec2(W, H),
        rgba_a(6, 3, 5, 0.0f), rgba_a(6, 3, 5, 0.0f),
        rgba_a(6, 3, 5, 0.42f * a), rgba_a(6, 3, 5, 0.42f * a));

    /* Boss title in authentic Castlevania N64 CI4 bitmap font */
    const char *title = g_anim.last_boss_name[0] ? g_anim.last_boss_name : (boss.name[0] ? boss.name : "Boss");
    draw_n64_text(dl, ImVec2(bar_x, bar_y - title_h - 2.0f * u), title, title_scale, u,
                  rgba_a(240, 232, 212, a));

    /* Cumulative damage popup on right edge */
    if (g_anim.dmg_popup_timer > 0.0f && g_anim.dmg_popup_val > 0) {
        const float pa = a * clampf(g_anim.dmg_popup_timer / 0.45f, 0.0f, 1.0f);
        char dbuf[32];
        snprintf(dbuf, sizeof(dbuf), "%d", g_anim.dmg_popup_val);
        const float dscale = 0.78f;
        const float dw = measure_n64_text(dbuf, dscale, u);
        draw_n64_text(dl, ImVec2(bar_x + bar_w - dw, bar_y - 16.0f * dscale * u - 2.0f * u),
                      dbuf, dscale, u, rgba_a(246, 214, 138, pa));
    }

    /* Stepped N64 iron housing (2px outer frame around trough) */
    n64_frame(dl, bar_x - 2.0f * u, bar_y - 2.0f * u, bar_w + 4.0f * u, bar_h + 4.0f * u,
              rgba_a(18, 10, 12, 0.96f * a),
              rgba_a(0, 0, 0, 0.96f * a),
              rgba_a(118, 94, 60, 0.96f * a),
              rgba_a(194, 162, 104, 0.92f * a),
              rgba_a(54, 40, 26, 0.96f * a), u);

    /* Delayed amber damage trail snapped to N64 pixels */
    if (g_anim.boss_trail_ratio > g_anim.boss_hp_ratio + 0.001f) {
        const float tw = n64_snap(bar_w * clampf(g_anim.boss_trail_ratio, 0.0f, 1.0f), u);
        n64_rect(dl, bar_x, bar_y, tw, bar_h, rgba_a(214, 152, 58, a), u);
    }

    /* Pixel-snapped crimson HP fill */
    if (g_anim.boss_hp_ratio > 0.001f) {
        const float hw = n64_snap(bar_w * clampf(g_anim.boss_hp_ratio, 0.0f, 1.0f), u);
        n64_rect(dl, bar_x, bar_y, hw, bar_h, rgba_a(158, 26, 34, a), u);
        n64_rect(dl, bar_x, bar_y, hw, u, rgba_a(228, 96, 86, 0.90f * a), u);
        n64_rect(dl, bar_x, bar_y + bar_h - u, hw, u, rgba_a(76, 10, 14, 0.95f * a), u);
        if (g_anim.boss_hp_ratio < 0.996f) {
            n64_rect(dl, bar_x + hw - u, bar_y, u, bar_h, rgba_a(252, 204, 128, a), u);
        }
    }

    /* Quarter-point pixel notches */
    for (int q = 1; q <= 3; ++q) {
        const float nx = n64_snap(bar_x + bar_w * (static_cast<float>(q) * 0.25f), u);
        n64_rect(dl, nx, bar_y - 2.0f * u, u, 2.0f * u, rgba_a(168, 134, 80, 0.90f * a), u);
        n64_rect(dl, nx, bar_y + bar_h, u, 2.0f * u, rgba_a(168, 134, 80, 0.90f * a), u);
    }
}

static void draw_dpad_badge(ImDrawList *dl, ImVec2 origin, float sz, int dir, float alpha) {
    /* Embossed antique-bronze/iron D-pad medallion (0=Up, 1=Right, 2=Down, 3=Left) */
    const float cx = origin.x + sz * 0.5f;
    const float cy = origin.y + sz * 0.5f;
    const float bg_r = sz * 0.50f;
    const float arm = sz * 0.34f;
    const float arm_round = std::max(1.0f, sz * 0.05f);

    /* Drop shadow + dark wrought-iron disc + hammered brass outer & inner rings */
    dl->AddCircleFilled(ImVec2(cx + 1.0f, cy + 1.2f), bg_r, rgba_a(4, 2, 4, alpha * 0.85f), 20);
    dl->AddCircleFilled(ImVec2(cx, cy), bg_r, rgba_a(20, 14, 16, alpha * 0.94f), 20);
    dl->AddCircle(ImVec2(cx, cy), bg_r, rgba_a(166, 134, 82, alpha * 0.92f), 20, std::max(1.2f, sz * 0.06f));
    dl->AddCircle(ImVec2(cx, cy), bg_r * 0.84f, rgba_a(86, 66, 42, alpha * 0.65f), 20, std::max(1.0f, sz * 0.03f));

    const ImU32 dim_fill = rgba_a(76, 66, 58, alpha * 0.82f);
    const ImU32 lit_fill = rgba_a(244, 198, 102, alpha);
    const ImU32 lit_core = rgba_a(255, 240, 196, alpha * 0.92f);

    ImVec2 r0[4] = {
        ImVec2(cx - arm * 0.44f, cy - arm * 1.12f),
        ImVec2(cx + arm * 0.24f, cy - arm * 0.44f),
        ImVec2(cx - arm * 0.44f, cy + arm * 0.24f),
        ImVec2(cx - arm * 1.12f, cy - arm * 0.44f),
    };
    ImVec2 r1[4] = {
        ImVec2(cx + arm * 0.44f, cy - arm * 0.24f),
        ImVec2(cx + arm * 1.12f, cy + arm * 0.44f),
        ImVec2(cx + arm * 0.44f, cy + arm * 1.12f),
        ImVec2(cx - arm * 0.24f, cy + arm * 0.44f),
    };
    for (int d = 0; d < 4; ++d) {
        const bool active = (d == dir);
        dl->AddRectFilled(r0[d], r1[d], active ? lit_fill : dim_fill, arm_round);
        if (active) {
            dl->AddRectFilled(ImVec2(r0[d].x + arm * 0.14f, r0[d].y + arm * 0.14f),
                              ImVec2(r1[d].x - arm * 0.14f, r1[d].y - arm * 0.14f),
                              lit_core, arm_round * 0.6f);
        }
    }
    /* Tiny iron center pivot */
    dl->AddCircleFilled(ImVec2(cx, cy), std::max(1.2f, sz * 0.06f), rgba_a(140, 114, 72, alpha * 0.85f), 10);
}

static void draw_quick_slots_bar(ImDrawList *dl, float W, float H, const CvlHudQuickBarSnapshot &qb, float dt) {
    const float target_a = qb.visible ? clampf(qb.master_alpha, 0.0f, 1.0f) : 0.0f;
    g_anim.quick_alpha += (target_a - g_anim.quick_alpha) * clampf(dt * 12.0f, 0.0f, 1.0f);
    if (std::fabs(target_a - g_anim.quick_alpha) < 0.005f) g_anim.quick_alpha = target_a;
    const float a = g_anim.quick_alpha;
    if (a <= 0.004f) return;

    /* Slide Quick 4 Slots all the way to the top-right, taking the throwable card's old spot.
     * Strictly snapped to the N64 320x240 pixel grid (u = H / 240.0f). */
    const float u = H / 240.0f;
    const float slot_n64 = 24.0f;
    const float gap_n64 = 3.0f;
    const float slot_sz = slot_n64 * u;
    const float gap = gap_n64 * u;
    const float total_w = (slot_n64 * 4.0f + gap_n64 * 3.0f) * u;

    const float anchor_sx = qb.has_anchor ? (W * 0.5f + (qb.anchor_ortho_x + 14.0f) * u) : (W - 8.0f * u);
    const float anchor_sy = qb.has_anchor ? ((120.0f - (qb.anchor_ortho_y + 12.0f)) * u) : (10.0f * u);
    const float bar_right_x = n64_snap(clampf(anchor_sx, total_w + 8.0f * u, W - 8.0f * u), u);
    const float start_x = bar_right_x - total_w;
    const float start_y = n64_snap(clampf(anchor_sy, 6.0f * u, H * 0.14f), u);

    for (int i = 0; i < 4; ++i) {
        const auto &slot = qb.slots[i];
        const float x0 = start_x + static_cast<float>(i) * (slot_sz + gap);
        const float y0 = start_y;
        const bool occupied = (slot.item_id >= 0 && slot.count > 0);

        ImU32 bg_col  = occupied ? rgba_a(20, 14, 18, 0.92f * a) : rgba_a(12, 10, 14, 0.62f * a);
        ImU32 rim_col = occupied ? rgba_a(134, 106, 66, 0.96f * a) : rgba_a(78, 66, 52, 0.72f * a);
        ImU32 hi_col  = occupied ? rgba_a(204, 170, 108, 0.94f * a) : rgba_a(116, 98, 76, 0.65f * a);
        ImU32 sh_col  = occupied ? rgba_a(58, 44, 28, 0.96f * a) : rgba_a(34, 28, 22, 0.80f * a);

        if (slot.pickup_flash > 0.0f) {
            const float p = clampf(slot.pickup_flash / 0.45f, 0.0f, 1.0f);
            bg_col = rgba_a(48, 62, 74, (0.92f * p + 0.86f * (1.0f - p)) * a);
            rim_col = hi_col = rgba_a(216, 238, 250, a);
        } else if (slot.use_flash > 0.0f) {
            const float uf = clampf(slot.use_flash / 0.22f, 0.0f, 1.0f);
            bg_col = rgba_a(86, 62, 24, (0.94f * uf + 0.90f * (1.0f - uf)) * a);
            rim_col = hi_col = rgba_a(250, 218, 128, a);
        } else if (slot.reject_flash > 0.0f) {
            const float rj = clampf(slot.reject_flash / 0.20f, 0.0f, 1.0f);
            bg_col = rgba_a(82, 20, 22, (0.94f * rj + 0.90f * (1.0f - rj)) * a);
            rim_col = hi_col = rgba_a(228, 86, 78, a);
        }

        /* 1px stepped N64 drop shadow */
        n64_rect(dl, x0 + u, y0 + 2.0f * u, slot_sz - u, slot_sz - u, rgba_a(0, 0, 0, 0.50f * a), u);

        /* Chunky N64 gothic pixel-grid frame */
        n64_frame(dl, x0, y0, slot_sz, slot_sz, bg_col, rgba_a(0, 0, 0, 0.95f * a), rim_col, hi_col, sh_col, u);

        /* Crisp 32x32 nearest-neighbor ROM item icon */
        if (occupied) {
            draw_item_icon(dl, slot.item_id,
                           ImVec2(x0 + slot_sz * 0.5f + u, y0 + slot_sz * 0.5f + u),
                           18.0f * u, a);
            char cbuf[16];
            snprintf(cbuf, sizeof(cbuf), "%d", slot.count);
            const float cscale = 0.625f;
            const float cw = measure_n64_text(cbuf, cscale, u);
            draw_n64_text(dl, ImVec2(x0 + slot_sz - cw - 2.0f * u, y0 + slot_sz - 16.0f * cscale * u - u),
                          cbuf, cscale, u, rgba_a(250, 240, 214, a));
        }

        /* Corner badge: chunky 7x7 N64-px D-pad cross OR tiny pixel '1'..'4' box */
        if (qb.use_gamepad_ui) {
            n64_dpad_glyph(dl, x0 + 2.0f * u, y0 + 2.0f * u, i, u, a * (occupied ? 1.0f : 0.78f));
        } else {
            n64_rect(dl, x0 + 2.0f * u, y0 + 2.0f * u, 7.0f * u, 9.0f * u, rgba_a(8, 6, 8, 0.92f * a), u);
            char key_ch[2] = { static_cast<char>('1' + i), '\0' };
            draw_n64_text_centered(dl, x0 + 5.5f * u, y0 + 6.5f * u, key_ch, 0.56f, u,
                                   rgba_a(246, 224, 166, a * (occupied ? 1.0f : 0.72f)));
        }
    }
}

static void draw_status_callout(ImDrawList *dl, float W, float H, const CvlHudStatusSnapshot &status, float dt) {
    const float target_a = (status.visible && status.label[0] != '\0') ? 1.0f : 0.0f;
    g_anim.status_alpha += (target_a - g_anim.status_alpha) * clampf(dt * 8.0f, 0.0f, 1.0f);
    if (std::fabs(target_a - g_anim.status_alpha) < 0.005f) g_anim.status_alpha = target_a;
    const float a = g_anim.status_alpha;
    if (a <= 0.004f || status.label[0] == '\0') return;

    /* Diegetic N64 pixel-grid status callout anchored bottom-right */
    const float u = H / 240.0f;
    const float tscale = 0.75f;
    const float pulse = 0.85f + 0.15f * std::sin(g_anim.pulse_time * 3.4f);

    uint8_t cr = 136, cg = 222, cb = 114; /* POISON: venomous green */
    if (status.is_vampire && status.is_poison) {
        cr = 216; cg = 118; cb = 232;     /* Both: cursed violet */
    } else if (status.is_vampire) {
        cr = 234; cg = 82; cb = 104;      /* VAMPIRE: crimson rose */
    }

    const float tw = measure_n64_text(status.label, tscale, u);
    const float th = 16.0f * tscale * u;
    const float bw = n64_snap(tw + 10.0f * u, u);
    const float bh = n64_snap(th + 6.0f * u, u);
    const float bx = n64_snap(W - 8.0f * u - bw, u);
    const float by = n64_snap(H - 10.0f * u - bh, u);

    n64_frame(dl, bx, by, bw, bh,
              rgba_a(18, 12, 14, 0.88f * a),
              rgba_a(0, 0, 0, 0.94f * a),
              rgba_a(cr / 2 + 24, cg / 2 + 20, cb / 2 + 20, 0.92f * a),
              rgba_a(cr, cg, cb, 0.82f * a),
              rgba_a(36, 26, 28, 0.96f * a), u);
    draw_n64_text_centered(dl, bx + bw * 0.5f, by + bh * 0.5f, status.label, tscale, u,
                           rgba_a(cr, cg, cb, a * pulse));
}

static void draw_subweapon_icon(ImDrawList *dl, int32_t sub_id, ImVec2 center, float size, float alpha, bool darkened) {
    if (alpha <= 0.01f || sub_id <= 0) return;
    const ImU32 tint = darkened ? rgba_a(96, 86, 98, alpha * 0.90f) : rgba_a(255, 255, 255, alpha);
    auto it = g_sub_tex.find(sub_id);
    if (it != g_sub_tex.end() && it->second.id != 0) {
        const float half = std::floor(size * 0.50f + 0.5f);
        const ImVec2 p0(std::floor(center.x - half + 0.5f), std::floor(center.y - half + 0.5f));
        const ImVec2 p1(p0.x + half * 2.0f, p0.y + half * 2.0f);
        dl->AddImage(it->second.id, p0, p1, ImVec2(0, 0), ImVec2(1, 1), tint);
        return;
    }
    static const char *kLabels[5] = { "", "K", "W", "C", "A" };
    const char *lbl = (sub_id >= 1 && sub_id <= 4) ? kLabels[sub_id] : "?";
    const float sz = size * 0.62f;
    ImVec2 ts = g_font_title->CalcTextSizeA(sz, FLT_MAX, 0.0f, lbl);
    dl->AddText(g_font_title, sz, ImVec2(center.x - ts.x * 0.5f, center.y - ts.y * 0.5f),
                darkened ? rgba_a(110, 100, 110, alpha) : rgba_a(236, 214, 166, alpha), lbl);
}

static void draw_throwable_cooldown_card(ImDrawList *dl, float W, float H, const CvlHudThrowableSnapshot &tw, float dt) {
    const float target_a = tw.visible ? 1.0f : 0.0f;
    g_throw_alpha += (target_a - g_throw_alpha) * clampf(dt * 12.0f, 0.0f, 1.0f);
    if (std::fabs(target_a - g_throw_alpha) < 0.005f) g_throw_alpha = target_a;
    const float a = g_throw_alpha;
    if (a <= 0.004f) return;

    /* Placed top-left UNDER and slightly LEFT of the player HP bar.
     * Strictly snapped to the N64 320x240 pixel grid (u = H / 240.0f). */
    const float u = H / 240.0f;
    const float card_n64 = 24.0f;
    const float card_sz = card_n64 * u;

    const float card_nx0 = tw.has_hp_anchor ? (tw.hp_anchor_x - 6.0f) : -146.0f;
    const float card_ny_top = tw.has_hp_anchor ? (tw.hp_anchor_y - 12.0f) : 88.0f;
    const float x0 = n64_snap(std::max(6.0f * u, W * 0.5f + card_nx0 * u), u);
    const float y0 = n64_snap(clampf((120.0f - card_ny_top) * u, 18.0f * u, H * 0.30f), u);
    const float ix0 = x0 + 2.0f * u;
    const float iy0 = y0 + 2.0f * u;
    const float iw = card_sz - 4.0f * u;
    const float ih = card_sz - 4.0f * u;

    const bool has_sub = (tw.subweapon_id >= 1 && tw.subweapon_id <= 4);
    const bool on_cd = has_sub && (tw.cooldown_rem > 0.001f) && (tw.cooldown_total > 0.001f);
    const float fill_frac = on_cd ? clampf(1.0f - (tw.cooldown_rem / tw.cooldown_total), 0.0f, 1.0f) : 1.0f;

    /* 1px stepped N64 drop shadow */
    n64_rect(dl, x0 + u, y0 + 2.0f * u, card_sz - u, card_sz - u, rgba_a(0, 0, 0, 0.55f * a), u);

    const ImU32 rim_col = (tw.ready_flash > 0.0f)
        ? rgba_a(252, 218, 128, a)
        : (on_cd ? rgba_a(98, 78, 56, 0.94f * a) : (has_sub ? rgba_a(184, 144, 82, 0.98f * a) : rgba_a(78, 66, 52, 0.72f * a)));
    const ImU32 hi_col = (tw.ready_flash > 0.0f)
        ? rgba_a(255, 240, 188, a)
        : (has_sub ? rgba_a(228, 194, 128, 0.95f * a) : rgba_a(116, 98, 76, 0.65f * a));

    n64_frame(dl, x0, y0, card_sz, card_sz,
              rgba_a(16, 10, 12, 0.92f * a),
              rgba_a(0, 0, 0, 0.96f * a),
              rim_col, hi_col, rgba_a(54, 40, 26, 0.96f * a), u);

    /* Pixel-stepped bottom-up crimson cooldown fill (quantized to integer N64 rows) */
    if (has_sub && fill_frac > 0.002f) {
        const float fill_rows = std::floor(fill_frac * (card_n64 - 4.0f) + 0.5f);
        const float fill_h = fill_rows * u;
        if (fill_h > 0.0f) {
            const float y_fill = iy0 + ih - fill_h;
            const ImU32 fill_col = on_cd ? rgba_a(110, 32, 36, 0.94f * a) : rgba_a(128, 38, 32, 0.96f * a);
            n64_rect(dl, ix0, y_fill, iw, fill_h, fill_col, u);
            if (on_cd && fill_frac < 0.996f) {
                n64_rect(dl, ix0, y_fill, iw, u, rgba_a(248, 206, 120, 0.98f * a), u);
            }
        }
    }

    if (tw.ready_flash > 0.0f) {
        const float rf = clampf(tw.ready_flash / 0.35f, 0.0f, 1.0f);
        n64_rect(dl, ix0, iy0, iw, ih, rgba_a(252, 212, 116, 0.32f * rf * a), u);
    }

    if (has_sub) {
        draw_subweapon_icon(dl, tw.subweapon_id,
                            ImVec2(x0 + card_sz * 0.5f, y0 + card_sz * 0.5f),
                            18.0f * u, a, on_cd);
        if (tw.level > 0) {
            char lbuf[12];
            snprintf(lbuf, sizeof(lbuf), "Lv%d", tw.level + 1);
            const float lscale = 0.56f;
            const float lw = measure_n64_text(lbuf, lscale, u);
            draw_n64_text(dl, ImVec2(ix0 + iw - lw - u, iy0 + u),
                          lbuf, lscale, u, rgba_a(248, 222, 148, a * (on_cd ? 0.72f : 1.0f)));
        }
        if (on_cd) {
            char tbuf[16];
            snprintf(tbuf, sizeof(tbuf), "%.1f", tw.cooldown_rem);
            draw_n64_text_centered(dl, x0 + card_sz * 0.5f, iy0 + ih - 5.0f * u,
                                   tbuf, 0.625f, u, rgba_a(248, 236, 206, a));
        }
    }
}

static void draw_inv_ui_and_picker(ImDrawList *dl, float W, float H,
                                   const CvlHudInvUiSnapshot &inv,
                                   const CvlHudPickerSnapshot &picker,
                                   bool use_gamepad_ui,
                                   CvlHudHitRects &out_rects) {
    (void)inv;
    out_rects.valid = true;
    out_rects.viewport_w = W;
    out_rects.viewport_h = H;
    out_rects.star_btn = {};
    out_rects.picker_modal = {};
    out_rects.picker_clear_btn = {};
    out_rects.picker_cancel_btn = {};
    for (int i = 0; i < 4; ++i) out_rects.picker_slots[i] = {};

    if (!picker.open) return;

    /* Diegetic N64 pixel-grid Quick Slot Assignment panel (zero HD rounded cards) */
    const float u = H / 240.0f;
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(W, H), rgba_a(4, 2, 6, 0.64f));

    const float mw = 166.0f * u;
    const float mh = 94.0f * u;
    const float mx0 = n64_snap((W - mw) * 0.5f, u);
    const float my0 = n64_snap((H - mh) * 0.5f, u);
    const float mx1 = mx0 + mw;
    const float my1 = my0 + mh;
    out_rects.picker_modal = { mx0, my0, mx1, my1 };

    n64_frame(dl, mx0, my0, mw, mh,
              rgba_a(36, 26, 22, 0.96f),
              rgba_a(0, 0, 0, 0.98f),
              rgba_a(164, 132, 78, 0.98f),
              rgba_a(228, 194, 128, 0.96f),
              rgba_a(66, 48, 30, 0.98f), u);

    /* Header row: item icon + ROM CI4 title + used count */
    draw_item_icon(dl, picker.item_id, ImVec2(mx0 + 14.0f * u, my0 + 13.0f * u), 16.0f * u, 1.0f);
    char tbuf[64];
    snprintf(tbuf, sizeof(tbuf), "Quick: %s", picker.item_name[0] ? picker.item_name : "Item");
    draw_n64_text(dl, ImVec2(mx0 + 25.0f * u, my0 + 7.0f * u), tbuf, 0.72f, u, rgba_a(246, 236, 210, 1.0f));

    int used_cnt = 0;
    for (int i = 0; i < 4; ++i) {
        if (picker.occupant_id[i] >= 0 && picker.occupant_count[i] > 0) used_cnt++;
    }
    char ubuf[16];
    snprintf(ubuf, sizeof(ubuf), "%d/4", used_cnt);
    const float uw = measure_n64_text(ubuf, 0.68f, u);
    draw_n64_text(dl, ImVec2(mx1 - uw - 7.0f * u, my0 + 7.5f * u), ubuf, 0.68f, u, rgba_a(234, 198, 120, 1.0f));

    /* 1px divider line */
    n64_rect(dl, mx0 + 6.0f * u, my0 + 22.0f * u, mw - 12.0f * u, u, rgba_a(158, 126, 76, 0.92f), u);

    /* 4 chunky 28x28 (plus label area) N64-pixel slot boxes */
    const float slot_w = 36.0f * u;
    const float slot_h = 44.0f * u;
    const float sgap = 3.0f * u;
    const float row_w = slot_w * 4.0f + sgap * 3.0f;
    const float sx0 = n64_snap(mx0 + (mw - row_w) * 0.5f, u);
    const float sy0 = my0 + 26.0f * u;

    for (int i = 0; i < 4; ++i) {
        const float cx0 = sx0 + static_cast<float>(i) * (slot_w + sgap);
        const float cy0 = sy0;
        const bool focused = (picker.focused_slot == i);
        const bool occ = (picker.occupant_id[i] >= 0 && picker.occupant_count[i] > 0);
        const bool same = (picker.occupant_id[i] == picker.item_id);

        n64_frame(dl, cx0, cy0, slot_w, slot_h,
                  focused ? rgba_a(62, 42, 24, 0.98f) : rgba_a(22, 16, 18, 0.95f),
                  rgba_a(0, 0, 0, 0.98f),
                  focused ? rgba_a(246, 206, 108, 1.0f) : (same ? rgba_a(184, 150, 84, 0.95f) : rgba_a(106, 84, 54, 0.90f)),
                  focused ? rgba_a(255, 236, 172, 1.0f) : rgba_a(164, 134, 86, 0.85f),
                  rgba_a(44, 32, 22, 0.98f), u);

        if (use_gamepad_ui) {
            n64_dpad_glyph(dl, cx0 + 3.0f * u, cy0 + 3.0f * u, i, u, focused ? 1.0f : 0.82f);
        } else {
            n64_rect(dl, cx0 + 3.0f * u, cy0 + 3.0f * u, 7.0f * u, 9.0f * u, rgba_a(8, 6, 8, 0.94f), u);
            char key_ch[2] = { static_cast<char>('1' + i), '\0' };
            draw_n64_text_centered(dl, cx0 + 6.5f * u, cy0 + 7.5f * u, key_ch, 0.56f, u,
                                   focused ? rgba_a(254, 228, 150, 1.0f) : rgba_a(228, 212, 180, 0.95f));
        }

        if (occ) {
            draw_item_icon(dl, picker.occupant_id[i], ImVec2(cx0 + slot_w * 0.5f, cy0 + 21.0f * u), 20.0f * u, 1.0f);
            char cbuf[16];
            snprintf(cbuf, sizeof(cbuf), "x%d", picker.occupant_count[i]);
            const float cw = measure_n64_text(cbuf, 0.56f, u);
            draw_n64_text(dl, ImVec2(cx0 + slot_w - cw - 3.0f * u, cy0 + 3.0f * u),
                          cbuf, 0.56f, u, rgba_a(240, 216, 156, 1.0f));
            const char *oname = picker.occupant_name[i][0] ? picker.occupant_name[i] : "Item";
            draw_n64_text_centered(dl, cx0 + slot_w * 0.5f, cy0 + slot_h - 7.5f * u,
                                   oname, 0.50f, u, rgba_a(238, 228, 206, 0.98f));
        } else {
            draw_n64_text_centered(dl, cx0 + slot_w * 0.5f, cy0 + 24.0f * u,
                                   "Empty", 0.56f, u, rgba_a(158, 144, 128, 0.88f));
        }
        out_rects.picker_slots[i] = { cx0, cy0, cx0 + slot_w, cy0 + slot_h };
    }

    /* Footer buttons (pixel-grid) */
    const float btn_y0 = my1 - 19.0f * u;
    const float btn_h = 13.0f * u;
    const char *clr_lbl = use_gamepad_ui ? "X:CLEAR" : "DEL:CLEAR";
    const float clr_w = std::max(44.0f * u, measure_n64_text(clr_lbl, 0.625f, u) + 8.0f * u);
    const float clr_x0 = mx0 + 7.0f * u;
    n64_frame(dl, clr_x0, btn_y0, clr_w, btn_h,
              rgba_a(62, 22, 24, 0.96f), rgba_a(0, 0, 0, 0.96f),
              rgba_a(168, 86, 78, 0.95f), rgba_a(216, 124, 114, 0.90f), rgba_a(42, 14, 16, 0.96f), u);
    draw_n64_text_centered(dl, clr_x0 + clr_w * 0.5f, btn_y0 + btn_h * 0.5f,
                           clr_lbl, 0.625f, u, rgba_a(244, 218, 208, 1.0f));
    out_rects.picker_clear_btn = { clr_x0, btn_y0, clr_x0 + clr_w, btn_y0 + btn_h };

    const char *can_lbl = use_gamepad_ui ? "B:BACK" : "ESC:BACK";
    const float can_w = std::max(40.0f * u, measure_n64_text(can_lbl, 0.625f, u) + 8.0f * u);
    const float can_x0 = mx1 - 7.0f * u - can_w;
    n64_frame(dl, can_x0, btn_y0, can_w, btn_h,
              rgba_a(40, 30, 24, 0.96f), rgba_a(0, 0, 0, 0.96f),
              rgba_a(152, 122, 76, 0.95f), rgba_a(212, 178, 118, 0.90f), rgba_a(48, 34, 20, 0.96f), u);
    draw_n64_text_centered(dl, can_x0 + can_w * 0.5f, btn_y0 + btn_h * 0.5f,
                           can_lbl, 0.625f, u, rgba_a(240, 228, 200, 1.0f));
    out_rects.picker_cancel_btn = { can_x0, btn_y0, can_x0 + can_w, btn_y0 + btn_h };

    const char *mid_hint = use_gamepad_ui ? "A:SET" : "CLICK:SET";
    draw_n64_text_centered(dl, (clr_x0 + clr_w + can_x0) * 0.5f, btn_y0 + btn_h * 0.5f,
                           mid_hint, 0.56f, u, rgba_a(214, 194, 154, 0.94f));
}

static void draw_throwable_equip_menu(ImDrawList *dl, float W, float H,
                                      const CvlHudEquipMenuSnapshot &eq,
                                      bool use_gamepad_ui,
                                      CvlHudHitRects &out_rects) {
    out_rects.equip_modal = {};
    out_rects.equip_unequip_btn = {};
    out_rects.equip_back_btn = {};
    for (int i = 0; i < 4; ++i) out_rects.equip_rows[i] = {};
    if (!eq.open || !eq.panels_ready) return;

    /* 100% diegetic Pause -> Equip overlay drawn directly onto the game's 3 native
     * unrolled 0x218D parchment scrolls using the authentic Castlevania N64 CI4 bitmap font
     * and crisp 32x32 nearest-neighbor ROM subweapon icons (zero opaque backing boxes). */
    const float u = H / 240.0f;
    auto sx = [&](float nx) { return W * 0.5f + nx * u; };
    auto sy = [&](float ny) { return (120.0f - ny) * u; };

    /* Union bounds of the 3 native scroll panels for outside-click close */
    out_rects.equip_modal = { sx(-148.0f), sy(86.0f), sx(136.0f), sy(-74.0f) };

    const ImU32 col_white = rgba_a(250, 246, 236, 1.0f);
    const ImU32 col_red   = rgba_a(244, 72, 62, 1.0f);
    const ImU32 col_gold  = rgba_a(248, 212, 108, 1.0f);
    const ImU32 col_muted = rgba_a(188, 182, 170, 0.96f);

    const float flash_t = clampf(eq.already_flash / 0.25f, 0.0f, 1.0f);
    const ImU32 col_eq_pulse = rgba_a(
        static_cast<uint8_t>(248.0f + 7.0f * flash_t),
        static_cast<uint8_t>(212.0f - 110.0f * flash_t),
        static_cast<uint8_t>(108.0f - 48.0f * flash_t),
        1.0f);

    /* ---- Left Scroll (center X=-85, Y=+49, scale 0.77x0.42): Throwable List ---- */
    const float lx0 = sx(-132.0f);
    const float lx1 = sx(-38.0f);
    const float hdr_y = sy(80.0f);
    draw_n64_text(dl, ImVec2(lx0 + 2.0f * u, hdr_y), "EQUIP", 0.75f, u, col_gold);
    n64_rect(dl, lx0 + 2.0f * u, hdr_y + 12.0f * u, (lx1 - lx0) - 4.0f * u, u, rgba_a(64, 48, 32, 0.85f), u);

    const float ly0 = sy(64.0f);
    const float row_h = 12.5f * u;
    const float list_scale = 0.70f;

    if (eq.entry_count <= 0) {
        draw_n64_text_centered(dl, (lx0 + lx1) * 0.5f, sy(42.0f), "None found", 0.68f, u, col_muted);
    } else {
        for (int i = 0; i < eq.entry_count && i < 4; ++i) {
            const auto &e = eq.entries[i];
            const float ry0 = ly0 + static_cast<float>(i) * row_h;
            const float cy = ry0 + row_h * 0.5f;
            const bool focused = (eq.focused_idx == i);

            if (focused) {
                n64_cursor_tri(dl, lx0 + u, cy, u, col_gold);
            }

            const ImU32 text_col = focused ? col_red : col_white;
            const float th = 16.0f * list_scale * u;
            draw_n64_text(dl, ImVec2(lx0 + 8.0f * u, cy - th * 0.5f), e.name, list_scale, u, text_col);

            if (e.equipped) {
                const float mw = measure_n64_text("E", 0.68f, u);
                const float mh = 16.0f * 0.68f * u;
                draw_n64_text(dl, ImVec2(lx1 - mw - 2.0f * u, cy - mh * 0.5f), "E", 0.68f, u,
                              (flash_t > 0.01f) ? col_eq_pulse : col_gold);
            }

            out_rects.equip_rows[i] = { lx0, ry0, lx1, ry0 + row_h };
        }
    }

    /* ---- Right Scroll (center X=+61, Y=+49, scale 1.12x0.42): Preview & Status ---- */
    const float rx0 = sx(-4.0f);
    const float rx1 = sx(126.0f);

    if (eq.entry_count > 0) {
        const int fidx = std::clamp(eq.focused_idx, 0, eq.entry_count - 1);
        const auto &fe = eq.entries[fidx];

        /* 1:1 native 32x32 N64 subweapon icon (4x nearest-neighbor) */
        draw_subweapon_icon(dl, fe.subweapon_id, ImVec2(rx0 + 22.0f * u, sy(50.0f)), 32.0f * u, 1.0f, false);

        const float info_x = rx0 + 44.0f * u;
        draw_n64_text(dl, ImVec2(info_x, sy(74.0f)), fe.name, 0.78f, u, col_white);

        const char *st_lbl = fe.equipped ? "EQUIPPED" : "READY";
        draw_n64_text(dl, ImVec2(info_x, sy(58.0f)), st_lbl, 0.68f, u,
                      fe.equipped ? col_eq_pulse : col_muted);

        char cdbuf[24];
        snprintf(cdbuf, sizeof(cdbuf), "CD: %.1fs", fe.cooldown_sec);
        draw_n64_text(dl, ImVec2(info_x, sy(44.0f)), cdbuf, 0.68f, u, col_white);
    }

    const float btn_y = sy(28.0f);
    if (eq.equipped_id > 0) {
        const char *ulbl = "UNEQUIP";
        const float uw = measure_n64_text(ulbl, 0.625f, u);
        const float ux = rx0 + 44.0f * u;
        draw_n64_text(dl, ImVec2(ux, btn_y), ulbl, 0.625f, u, col_gold);
        out_rects.equip_unequip_btn = { ux - 3.0f * u, btn_y - 2.0f * u, ux + uw + 3.0f * u, btn_y + 12.0f * u };
    }

    {
        const char *blbl = "BACK";
        const float bw = measure_n64_text(blbl, 0.625f, u);
        const float bx = rx1 - bw - 4.0f * u;
        draw_n64_text(dl, ImVec2(bx, btn_y), blbl, 0.625f, u, col_white);
        out_rects.equip_back_btn = { bx - 3.0f * u, btn_y - 2.0f * u, bx + bw + 3.0f * u, btn_y + 12.0f * u };
    }

    /* ---- Bottom Scroll (center X=+1, Y=-31, scale 1.92x0.46): Description & Hint ---- */
    const float bx0 = sx(-114.0f);
    const float bx1 = sx(116.0f);
    const char *desc_txt = (eq.entry_count > 0)
        ? eq.entries[std::clamp(eq.focused_idx, 0, eq.entry_count - 1)].desc
        : "Acquire throwing subweapons during gameplay to equip them here.";
    draw_n64_text_wrapped(dl, bx0, sy(-8.0f), bx1 - bx0, desc_txt, 0.72f, u, col_white, 13.0f);

    const char *hint_txt = use_gamepad_ui
        ? "A:Equip  X:Unequip  B:Back"
        : "Enter:Equip  Del:Unequip  Esc:Back";
    draw_n64_text_centered(dl, (bx0 + bx1) * 0.5f, sy(-52.0f), hint_txt, 0.625f, u, col_gold);
}

static void draw_toast(ImDrawList *dl, float W, float H, const CvlHudToastSnapshot &toast) {
    if (!toast.visible || toast.alpha <= 0.01f || toast.text[0] == '\0') return;
    const float a = clampf(toast.alpha, 0.0f, 1.0f);
    const float u = H / 240.0f;
    const float tscale = 0.70f;
    const float tw = measure_n64_text(toast.text, tscale, u);
    const float th = 16.0f * tscale * u;
    const float icon_sz = (toast.subweapon_id > 0) ? (16.0f * u) : 0.0f;
    const float gap = (toast.subweapon_id > 0) ? (4.0f * u) : 0.0f;
    const float pad_x = 6.0f * u;
    const float bw = n64_snap(pad_x * 2.0f + icon_sz + gap + tw, u);
    const float bh = n64_snap(std::max(th, icon_sz) + 6.0f * u, u);
    const float x0 = n64_snap((W - bw) * 0.5f, u);
    const float y0 = n64_snap(14.0f * u, u);

    n64_frame(dl, x0, y0, bw, bh,
              rgba_a(28, 20, 16, 0.90f * a),
              rgba_a(0, 0, 0, 0.96f * a),
              rgba_a(168, 134, 78, 0.96f * a),
              rgba_a(228, 194, 128, 0.92f * a),
              rgba_a(58, 42, 24, 0.96f * a), u);
    if (toast.subweapon_id > 0) {
        draw_subweapon_icon(dl, toast.subweapon_id,
                            ImVec2(x0 + pad_x + icon_sz * 0.5f, y0 + bh * 0.5f),
                            icon_sz, a, false);
    }
    draw_n64_text(dl, ImVec2(x0 + pad_x + icon_sz + gap, y0 + (bh - th) * 0.5f),
                  toast.text, tscale, u, rgba_a(248, 236, 204, a));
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
        snap.throwable.visible ||
        (g_throw_alpha > 0.004f) ||
        snap.status.visible ||
        (g_anim.status_alpha > 0.004f) ||
        snap.inv_ui.visible ||
        snap.picker.open ||
        snap.equip_menu.open ||
        (snap.toast.visible && snap.toast.alpha > 0.01f) ||
        (snap.hazard_fade_alpha > 0.002f);

    if (!any_needed) {
        std::lock_guard<std::mutex> rlock(g_rects_mutex);
        g_hit_rects.valid = false;
        return;
    }

    std::lock_guard<std::mutex> lock(g_backend_mutex);
    if (!ensure_backend_locked(list, fb) || !g_hud_ctx) return;
    ensure_rom_icons_uploaded_locked(list);

    const auto now = std::chrono::steady_clock::now();
    float dt = 1.0f / 60.0f;
    if (g_anim.init) {
        dt = std::chrono::duration<float>(now - g_anim.last_time).count();
        dt = clampf(dt, 0.001f, 0.1f);
    } else {
        g_anim.init = true;
    }
    g_anim.last_time = now;
    g_anim.pulse_time += dt;

    const float W = static_cast<float>(fb->getWidth());
    const float H = static_cast<float>(fb->getHeight());
    if (W < 32.0f || H < 32.0f) return;

    CvlHudHitRects new_rects{};
    {
        GolemImGuiContextScope scope(g_hud_ctx);
        if (!GolemOverlay_HasBoundRendererBackend(g_hud_ctx)) {
            return;
        }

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

        draw_dark_souls_boss_bar(dl, W, H, snap.boss, dt);
        draw_quick_slots_bar(dl, W, H, snap.quick_bar, dt);
        draw_throwable_cooldown_card(dl, W, H, snap.throwable, dt);
        draw_status_callout(dl, W, H, snap.status, dt);
        draw_inv_ui_and_picker(dl, W, H, snap.inv_ui, snap.picker, snap.quick_bar.use_gamepad_ui, new_rects);
        draw_throwable_equip_menu(dl, W, H, snap.equip_menu, snap.quick_bar.use_gamepad_ui, new_rects);
        draw_toast(dl, W, H, snap.toast);

        if (snap.hazard_fade_alpha > 0.002f) {
            const float fa = clampf(snap.hazard_fade_alpha, 0.0f, 1.0f);
            dl->AddRectFilled(ImVec2(0.0f, 0.0f), ImVec2(W, H), rgba_a(0, 0, 0, fa));
        }

        ImGui::Render();
        ImDrawData *dd = ImGui::GetDrawData();
        if (dd && dd->CmdListsCount > 0) {
            if (g_backend == BackendKind::Vulkan) {
                auto *vk_cmd = static_cast<plume::VulkanCommandList *>(list);
                vk_cmd->checkActiveRenderPass();
                bool has_dirty_tex = false;
                if (dd->Textures) {
                    for (ImTextureData *tex : *dd->Textures) {
                        if (tex && tex->Status != ImTextureStatus_OK) {
                            has_dirty_tex = true;
                            break;
                        }
                    }
                }
                if (has_dirty_tex && vk_cmd->queue && vk_cmd->queue->queue && vk_cmd->queue->queue->mutex) {
                    std::lock_guard<std::mutex> qlock(*vk_cmd->queue->queue->mutex);
                    ImGui_ImplVulkan_RenderDrawData(dd, vk_cmd->vk);
                } else {
                    ImGui_ImplVulkan_RenderDrawData(dd, vk_cmd->vk);
                }
            }
#if defined(_WIN32) && !defined(RT64_DISABLE_D3D12)
            else if (g_backend == BackendKind::D3D12) {
                auto *d3d_cmd = static_cast<plume::D3D12CommandList *>(list);
                d3d_cmd->checkDescriptorHeaps();
                ImGui_ImplDX12_RenderDrawData(dd, d3d_cmd->d3d);
            }
#endif
        }
    }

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
