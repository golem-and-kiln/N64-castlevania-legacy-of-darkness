#ifdef _WIN32
#include <windows.h>
#include <unknwn.h>
#include <objidl.h>
#endif

#include "rt64_context.hpp"
#include "port/hud_renderer.h"

#include "hle/rt64_application.h"
#include "hle/rt64_vi.h"
#include "hle/rt64_workload_queue.h"
#include "librecomp/game.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <mutex>
#include <span>
#include <string>

extern "C" void cvl_log_fatal_error(const char *tag, const char *msg);

namespace {
std::mutex g_vs_mutex;
CvlVideoSettings g_vs{};
bool g_vs_set = false;
std::string g_rt64_data_dir = "userdata/rt64";
std::atomic<uint64_t> g_dl_count{0};
std::atomic<uint64_t> g_frame_count{0};
std::atomic<uint32_t> g_screen_updates{0};
std::atomic<uint32_t> g_screen_fb{0};
std::atomic<int> g_chosen_api_enum{0}; /* 0=Vulkan, 1=D3D12, 2=Auto */
std::atomic<float> g_widescreen_cull_x_scale{1.0f};
std::atomic<float> g_hud_aspect_scale{1.0f};
std::atomic<float> g_user_fov{100.0f};
uint32_t g_last_displayed_cfb = 0x00200000u;
HWND g_active_hwnd = nullptr;

extern "C" void cvl_host_set_fov(float fov_y) {
    g_user_fov.store(std::clamp(fov_y, 45.0f, 120.0f), std::memory_order_relaxed);
}

extern "C" float cvl_host_get_fov(void) {
    return g_user_fov.load(std::memory_order_relaxed);
}

static void lod_update_widescreen_cull_scale(RT64::Application *app) {
    if (!app || !app->sharedQueueResources) return;
    constexpr float kOriginalAspect = 4.0f / 3.0f;
    constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
    float target = kOriginalAspect;
    switch (app->userConfig.aspectRatio) {
    case RT64::UserConfiguration::AspectRatio::Expand: {
        const uint32_t w = app->sharedQueueResources->swapChainWidth;
        const uint32_t h = app->sharedQueueResources->swapChainHeight;
        if (w > 0u && h > 0u) {
            target = static_cast<float>(w) / static_cast<float>(h);
        }
        break;
    }
    case RT64::UserConfiguration::AspectRatio::Manual:
        target = static_cast<float>(app->userConfig.aspectTarget);
        break;
    default:
        break;
    }
    const float aspect_scale = std::max(target / kOriginalAspect, 1.0f);
    g_hud_aspect_scale.store(aspect_scale, std::memory_order_relaxed);
    const float fov_y = g_user_fov.load(std::memory_order_relaxed);
    const float fov_scale = std::max(std::tan(fov_y * 0.5f * kDegToRad) / std::tan(30.0f * kDegToRad), 1.0f);
    g_widescreen_cull_x_scale.store(aspect_scale * fov_scale, std::memory_order_relaxed);
}
} // namespace

extern "C" uint32_t cvl_widescreen_cull_bound_hi(uint32_t hi) {
    const uint64_t in_bits = static_cast<uint64_t>(hi) << 32;
    double bound = 0.0;
    std::memcpy(&bound, &in_bits, sizeof(bound));
    bound *= static_cast<double>(g_widescreen_cull_x_scale.load(std::memory_order_relaxed));
    uint64_t out_bits = 0ull;
    std::memcpy(&out_bits, &bound, sizeof(out_bits));
    return static_cast<uint32_t>(out_bits >> 32);
}

extern "C" float cvl_get_widescreen_x_scale(void) {
    return g_widescreen_cull_x_scale.load(std::memory_order_relaxed);
}

extern "C" float cvl_get_hud_aspect_scale(void) {
    return g_hud_aspect_scale.load(std::memory_order_relaxed);
}

namespace {

static uint8_t s_dmem[0x1000]{};
static uint8_t s_imem[0x1000]{};
static uint8_t s_header[0x40]{};
static uint32_t s_mi_intr = 0;
static uint32_t s_dpc_regs[8]{};

static void dummy_check_interrupts(void) {}

static void apply_video_to_rt64(const CvlVideoSettings &vs, RT64::UserConfiguration &uc, bool developer_mode) {
    if (strcmp(vs.graphics_api, "d3d12") == 0) {
        uc.graphicsAPI = RT64::UserConfiguration::GraphicsAPI::D3D12;
    } else if (strcmp(vs.graphics_api, "auto") == 0) {
        uc.graphicsAPI = RT64::UserConfiguration::GraphicsAPI::Automatic;
    } else {
        uc.graphicsAPI = RT64::UserConfiguration::GraphicsAPI::Vulkan;
    }

    int scale = vs.internal_scale;
    if (scale < 1) scale = 1;
    if (scale > 4) scale = 4;

    if (vs.native_res || vs.width <= 0 || vs.height <= 0) {
        uc.resolution = RT64::UserConfiguration::Resolution::WindowIntegerScale;
        uc.resolutionMultiplier = 1.0;
    } else {
        uc.resolution = RT64::UserConfiguration::Resolution::Manual;
        uc.resolutionMultiplier = static_cast<double>(scale);
    }

    uc.downsampleMultiplier = 1;
    uc.displayBuffering = RT64::UserConfiguration::DisplayBuffering::Triple;
    uc.presentWait = RT64::UserConfiguration::PresentWait::Automatic;

    if (vs.msaa == 2) uc.antialiasing = RT64::UserConfiguration::Antialiasing::MSAA2X;
    else if (vs.msaa == 4) uc.antialiasing = RT64::UserConfiguration::Antialiasing::MSAA4X;
    else if (vs.msaa == 8) uc.antialiasing = RT64::UserConfiguration::Antialiasing::MSAA8X;
    else uc.antialiasing = RT64::UserConfiguration::Antialiasing::None;

    uc.filtering = (vs.texture_filter == 1) ? RT64::UserConfiguration::Filtering::Nearest
                                            : RT64::UserConfiguration::Filtering::AntiAliasedPixelScaling;
    uc.aspectRatio = vs.widescreen ? RT64::UserConfiguration::AspectRatio::Expand
                                   : RT64::UserConfiguration::AspectRatio::Original;
    uc.extAspectRatio = uc.aspectRatio;
    uc.threePointFiltering = true;

    if (vs.fps_cap == 0) {
        uc.refreshRate = RT64::UserConfiguration::RefreshRate::Display;
        uc.refreshRateTarget = 60;
    } else if (vs.fps_cap > 60) {
        uc.refreshRate = RT64::UserConfiguration::RefreshRate::Manual;
        uc.refreshRateTarget = std::clamp(vs.fps_cap, 60, 240);
    } else {
        uc.refreshRate = RT64::UserConfiguration::RefreshRate::Original;
        uc.refreshRateTarget = 60;
    }

    uc.internalColorFormat = vs.enhanced_visuals
        ? RT64::UserConfiguration::InternalColorFormat::High
        : RT64::UserConfiguration::InternalColorFormat::Standard;
    uc.hardwareResolve = RT64::UserConfiguration::HardwareResolve::Automatic;
    uc.developerMode = developer_mode;
    uc.validate();
}

static ultramodern::renderer::SetupResult map_setup_result(RT64::Application::SetupResult res) {
    using RS = RT64::Application::SetupResult;
    using US = ultramodern::renderer::SetupResult;
    switch (res) {
    case RS::Success:                  return US::Success;
    case RS::DynamicLibrariesNotFound: return US::DynamicLibrariesNotFound;
    case RS::InvalidGraphicsAPI:       return US::InvalidGraphicsAPI;
    case RS::GraphicsAPINotFound:      return US::GraphicsAPINotFound;
    case RS::GraphicsDeviceNotFound:
    default:                           return US::GraphicsDeviceNotFound;
    }
}

class CvlRt64Context final : public ultramodern::renderer::RendererContext {
public:
    CvlRt64Context(uint8_t *rdram, ultramodern::renderer::WindowHandle window_handle, bool developer_mode)
        : rdram_(rdram), dev_mode_(developer_mode) {
        g_active_hwnd = window_handle.window;

        std::span<const uint8_t> rom = recomp::get_rom();
        if (rom.size() >= sizeof(s_header)) {
            memcpy(s_header, rom.data(), sizeof(s_header));
        }

        ultramodern::renderer::ViRegs *vi = ultramodern::renderer::get_vi_regs();

        RT64::Application::Core core{};
        core.window = window_handle.window;
        core.HEADER = s_header;
        core.RDRAM = rdram;
        core.DMEM = s_dmem;
        core.IMEM = s_imem;
        core.MI_INTR_REG = &s_mi_intr;
        core.DPC_START_REG = &s_dpc_regs[0];
        core.DPC_END_REG = &s_dpc_regs[1];
        core.DPC_CURRENT_REG = &s_dpc_regs[2];
        core.DPC_STATUS_REG = &s_dpc_regs[3];
        core.DPC_CLOCK_REG = &s_dpc_regs[4];
        core.DPC_BUFBUSY_REG = &s_dpc_regs[5];
        core.DPC_PIPEBUSY_REG = &s_dpc_regs[6];
        core.DPC_TMEM_REG = &s_dpc_regs[7];
        core.VI_STATUS_REG = &vi->VI_STATUS_REG;
        core.VI_ORIGIN_REG = &vi->VI_ORIGIN_REG;
        core.VI_WIDTH_REG = &vi->VI_WIDTH_REG;
        core.VI_INTR_REG = &vi->VI_INTR_REG;
        core.VI_V_CURRENT_LINE_REG = &vi->VI_V_CURRENT_LINE_REG;
        core.VI_TIMING_REG = &vi->VI_TIMING_REG;
        core.VI_V_SYNC_REG = &vi->VI_V_SYNC_REG;
        core.VI_H_SYNC_REG = &vi->VI_H_SYNC_REG;
        core.VI_LEAP_REG = &vi->VI_LEAP_REG;
        core.VI_H_START_REG = &vi->VI_H_START_REG;
        core.VI_V_START_REG = &vi->VI_V_START_REG;
        core.VI_V_BURST_REG = &vi->VI_V_BURST_REG;
        core.VI_X_SCALE_REG = &vi->VI_X_SCALE_REG;
        core.VI_Y_SCALE_REG = &vi->VI_Y_SCALE_REG;
        core.checkInterrupts = dummy_check_interrupts;

        std::string data_dir;
        {
            std::lock_guard<std::mutex> lock(g_vs_mutex);
            data_dir = g_rt64_data_dir;
        }
        std::error_code ec;
        std::filesystem::create_directories(data_dir, ec);

        RT64::ApplicationConfiguration app_cfg{};
        app_cfg.appId = "cvl_port";
        app_cfg.dataPath = data_dir;
        app_cfg.detectDataPath = false;
        app_cfg.useConfigurationFile = false;

        app_ = std::make_unique<RT64::Application>(core, app_cfg);
        app_->enhancementConfig.f3dex.forceBranch = true;
        app_->enhancementConfig.textureLOD.scale = true;
        {
            std::lock_guard<std::mutex> lock(g_vs_mutex);
            if (!g_vs_set) {
                CvlPortSettings def{};
                port_settings_default(&def);
                g_vs = def.video;
                g_vs_set = true;
            }
            apply_video_to_rt64(g_vs, app_->userConfig, dev_mode_);
        }

        const uint32_t tid = (window_handle.thread_id != static_cast<DWORD>(-1))
            ? static_cast<uint32_t>(window_handle.thread_id)
            : static_cast<uint32_t>(GetCurrentThreadId());

        CvlHudRenderer_RegisterHooks();

        RT64::Application::SetupResult sr = app_->setup(tid);
        if (sr != RT64::Application::SetupResult::Success) {
            const RT64::UserConfiguration::GraphicsAPI initial_api = app_->userConfig.graphicsAPI;
            fprintf(stderr, "[RT64] Initial setup failed (code=%d, api=%d); trying fallback APIs...\n",
                    static_cast<int>(sr), static_cast<int>(initial_api));

            RT64::UserConfiguration::GraphicsAPI fallbacks[2] = {};
            if (initial_api == RT64::UserConfiguration::GraphicsAPI::Vulkan) {
                fallbacks[0] = RT64::UserConfiguration::GraphicsAPI::D3D12;
                fallbacks[1] = RT64::UserConfiguration::GraphicsAPI::Automatic;
            } else if (initial_api == RT64::UserConfiguration::GraphicsAPI::D3D12) {
                fallbacks[0] = RT64::UserConfiguration::GraphicsAPI::Vulkan;
                fallbacks[1] = RT64::UserConfiguration::GraphicsAPI::Automatic;
            } else {
                fallbacks[0] = RT64::UserConfiguration::GraphicsAPI::D3D12;
                fallbacks[1] = RT64::UserConfiguration::GraphicsAPI::Vulkan;
            }

            for (RT64::UserConfiguration::GraphicsAPI fb_api : fallbacks) {
                app_.reset();
                app_ = std::make_unique<RT64::Application>(core, app_cfg);
                app_->enhancementConfig.f3dex.forceBranch = true;
                app_->enhancementConfig.textureLOD.scale = true;
                {
                    std::lock_guard<std::mutex> lock(g_vs_mutex);
                    apply_video_to_rt64(g_vs, app_->userConfig, dev_mode_);
                }
                app_->userConfig.graphicsAPI = fb_api;
                app_->userConfig.validate();
                sr = app_->setup(tid);
                if (sr == RT64::Application::SetupResult::Success) {
                    fprintf(stderr, "[RT64] Fallback setup succeeded (api=%d)\n", static_cast<int>(fb_api));
                    break;
                }
                fprintf(stderr, "[RT64] Fallback setup failed (code=%d, api=%d)\n",
                        static_cast<int>(sr), static_cast<int>(fb_api));
            }
        }

        setup_result = map_setup_result(sr);
        valid_ = (sr == RT64::Application::SetupResult::Success);
        if (!valid_) {
            char err_buf[256]{};
            snprintf(err_buf, sizeof(err_buf),
                     "RT64 setup failed after fallbacks (code=%d, chosen_api=%d)",
                     static_cast<int>(sr), static_cast<int>(app_->chosenGraphicsAPI));
            cvl_log_fatal_error("RT64", err_buf);
        }

        if (app_->chosenGraphicsAPI == RT64::UserConfiguration::GraphicsAPI::D3D12) {
            chosen_api = ultramodern::renderer::GraphicsApi::D3D12;
            g_chosen_api_enum.store(1);
        } else {
            chosen_api = ultramodern::renderer::GraphicsApi::Vulkan;
            g_chosen_api_enum.store(0);
        }

        if (valid_) {
            /* Windowed / Borderless / Fullscreen style and bounds are owned exclusively
             * by port/main.cpp on the UI thread; calling RT64::ApplicationWindow::setFullScreen()
             * from here would race SDL2 across threads and overwrite Borderless WS_POPUP with WS_OVERLAPPEDWINDOW. */
            app_->updateUserConfig(false);
            app_->updateEnhancementConfig();
            app_->updateEmulatorConfig();
        }
    }

    ~CvlRt64Context() override {
        shutdown();
    }

    bool valid() override { return valid_; }

    bool update_config(const ultramodern::renderer::GraphicsConfig &old_config,
                       const ultramodern::renderer::GraphicsConfig &new_config) override {
        (void)old_config;
        (void)new_config;
        if (!app_ || !valid_) return false;
        {
            std::lock_guard<std::mutex> lock(g_vs_mutex);
            apply_video_to_rt64(g_vs, app_->userConfig, dev_mode_);
        }
        app_->updateUserConfig(true);
        app_->updateMultisampling();
        app_->updateEnhancementConfig();
        return true;
    }

    void enable_instant_present() override {
        if (!app_ || !valid_) return;
        app_->userConfig.presentWait = RT64::UserConfiguration::PresentWait::Disabled;
        app_->updateUserConfig(false);
    }

    void send_dl(const OSTask *task) override {
        if (!app_ || !valid_ || !task || !app_->interpreter) return;
        lod_update_widescreen_cull_scale(app_.get());
        const uint32_t data_addr = static_cast<uint32_t>(task->t.data_ptr) & 0x03FFFFFFu;
        if (data_addr < 0x00800000u) {
            int cimg_count = 0;
            for (uint32_t i = 0; i < 200u && (data_addr + i * 8u + 8u) <= 0x00800000u; i++) {
                uint32_t w0 = 0u;
                uint32_t w1 = 0u;
                memcpy(&w0, rdram_ + data_addr + i * 8u, sizeof(w0));
                memcpy(&w1, rdram_ + data_addr + i * 8u + 4u, sizeof(w1));
                const uint32_t op = (w0 >> 24) & 0xFFu;
                if (op == 0xFFu) { /* G_SETCIMG */
                    cimg_count++;
                    if (cimg_count == 2) {
                        g_last_displayed_cfb = w1;
                        break;
                    }
                }
                if (op == 0xDFu) { /* G_ENDDL */
                    break;
                }
            }
        }
        app_->state->rsp->reset();
        const uint32_t ucode_addr = static_cast<uint32_t>(task->t.ucode) & 0x03FFFFFFu;
        const uint32_t ucode_data_addr = static_cast<uint32_t>(task->t.ucode_data) & 0x03FFFFFFu;
        app_->interpreter->loadUCodeGBI(ucode_addr, ucode_data_addr, true);
        if (!app_->interpreter->hleGBI) {
            return;
        }
        g_dl_count.fetch_add(1);
        app_->state->extended.extendRDRAM = true;
        app_->processDisplayLists(rdram_, data_addr, 0u, true);
    }

    void send_dummy_workload(uint32_t fb_address) override {
        (void)fb_address;
    }

    void update_screen() override {
        if (!app_ || !valid_) return;
        ultramodern::renderer::ViRegs *vi = ultramodern::renderer::get_vi_regs();
        const uint32_t game_origin = vi->VI_ORIGIN_REG & 0xFFFFFFu;
        if (vi->VI_STATUS_REG == 0u) {
            vi->VI_STATUS_REG = 0x0000030Au;
        }
        uint32_t width = vi->VI_WIDTH_REG;
        if (width == 0u || width == 320u) {
            width = (g_last_displayed_cfb >= 0x400000u) ? 640u : 320u;
            vi->VI_WIDTH_REG = width;
        }
        if (vi->VI_V_SYNC_REG == 0u) {
            vi->VI_INTR_REG = 2u;
            vi->VI_TIMING_REG = 0x03E52239u;
            vi->VI_V_SYNC_REG = 0x020Du;
            vi->VI_H_SYNC_REG = 0x00000C15u;
            vi->VI_LEAP_REG = 0x0C150C15u;
            vi->VI_H_START_REG = 0x006C02ECu;
            vi->VI_V_START_REG = 0x00250239u;
            vi->VI_V_BURST_REG = 0x000E0204u;
            vi->VI_X_SCALE_REG = 0x00000200u;
            vi->VI_Y_SCALE_REG = 0x00000400u;
        }
        const uint32_t row_offset = width * 2u;
        if (g_last_displayed_cfb != 0u) {
            vi->VI_ORIGIN_REG = g_last_displayed_cfb + row_offset;
        } else if (game_origin > 0u) {
            vi->VI_ORIGIN_REG = game_origin;
        } else {
            vi->VI_ORIGIN_REG = 0x1DA800u + row_offset;
        }
        g_frame_count.fetch_add(1);
        app_->updateScreen();
        g_screen_fb.store(app_->core.decodeVI().fbAddress() & 0x1FFFFFFFu, std::memory_order_release);
        g_screen_updates.fetch_add(1, std::memory_order_release);
    }

    void shutdown() override {
        CvlHudRenderer_UnregisterHooks();
        if (app_) {
            app_->end();
            app_.reset();
        }
        valid_ = false;
    }

    uint32_t get_display_framerate() const override {
        std::lock_guard<std::mutex> lock(g_vs_mutex);
        return (g_vs.fps_cap > 0) ? static_cast<uint32_t>(g_vs.fps_cap) : 60u;
    }

    float get_resolution_scale() const override {
        if (!app_) return 1.0f;
        return static_cast<float>(app_->userConfig.resolutionMultiplier);
    }

private:
    uint8_t *rdram_ = nullptr;
    bool dev_mode_ = false;
    bool valid_ = false;
    std::unique_ptr<RT64::Application> app_;
};
} // namespace

void CvlRenderer_SetVideoSettings(const CvlVideoSettings *vs) {
    if (!vs) return;
    {
        std::lock_guard<std::mutex> lock(g_vs_mutex);
        g_vs = *vs;
        g_vs_set = true;
    }
    cvl_host_set_fov((vs->fov >= 45.0f && vs->fov <= 120.0f) ? vs->fov : 100.0f);
}

void CvlRenderer_SetDataDir(const char *dir) {
    if (!dir || !dir[0]) return;
    std::lock_guard<std::mutex> lock(g_vs_mutex);
    g_rt64_data_dir = dir;
}

const char *CvlRenderer_GetChosenApiName(void) {
    int e = g_chosen_api_enum.load();
    return (e == 1) ? "Direct3D 12" : "Vulkan";
}

extern "C" int CvlRenderer_GetChosenApiEnum(void) {
    return g_chosen_api_enum.load();
}

uint64_t CvlRenderer_GetDlCount(void) {
    return g_dl_count.load();
}

uint64_t CvlRenderer_GetFrameCount(void) {
    return g_frame_count.load();
}

uint32_t CvlRenderer_GetScreenUpdates(void) {
    return g_screen_updates.load(std::memory_order_acquire);
}

uint32_t CvlRenderer_GetScreenFb(void) {
    return g_screen_fb.load(std::memory_order_acquire);
}

bool CvlRenderer_CaptureScreenshot(std::vector<uint8_t> &out_rgba, int &out_w, int &out_h, int &out_pitch) {
#ifdef _WIN32
    HWND hwnd = g_active_hwnd;
    if (!hwnd || !IsWindow(hwnd)) return false;

    RECT rc{};
    if (!GetClientRect(hwnd, &rc)) return false;
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return false;

    HDC hdc_win = GetDC(hwnd);
    if (!hdc_win) return false;
    HDC hdc_mem = CreateCompatibleDC(hdc_win);
    HBITMAP hbm = CreateCompatibleBitmap(hdc_win, w, h);
    if (!hdc_mem || !hbm) {
        if (hbm) DeleteObject(hbm);
        if (hdc_mem) DeleteDC(hdc_mem);
        ReleaseDC(hwnd, hdc_win);
        return false;
    }

    HGDIOBJ old_obj = SelectObject(hdc_mem, hbm);
#ifndef PW_RENDERFULLCONTENT
#define PW_RENDERFULLCONTENT 0x00000002u
#endif
    BOOL ok = PrintWindow(hwnd, hdc_mem, PW_CLIENTONLY | PW_RENDERFULLCONTENT);
    if (!ok) {
        ok = BitBlt(hdc_mem, 0, 0, w, h, hdc_win, 0, 0, SRCCOPY);
    }

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h; /* top-down */
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    out_w = w;
    out_h = h;
    out_pitch = w * 4;
    out_rgba.resize(static_cast<size_t>(w) * static_cast<size_t>(h) * 4u);

    int got = ok ? GetDIBits(hdc_mem, hbm, 0, static_cast<UINT>(h), out_rgba.data(), &bmi, DIB_RGB_COLORS) : 0;

    SelectObject(hdc_mem, old_obj);
    DeleteObject(hbm);
    DeleteDC(hdc_mem);
    ReleaseDC(hwnd, hdc_win);

    if (got <= 0) {
        out_rgba.clear();
        return false;
    }

    for (size_t i = 0; i < out_rgba.size(); i += 4) {
        uint8_t b = out_rgba[i + 0];
        uint8_t r = out_rgba[i + 2];
        out_rgba[i + 0] = r;
        out_rgba[i + 2] = b;
        out_rgba[i + 3] = 255u;
    }
    return true;
#else
    (void)out_rgba; (void)out_w; (void)out_h; (void)out_pitch;
    return false;
#endif
}

static std::unique_ptr<ultramodern::renderer::RendererContext> create_cvl_render_context(
    uint8_t *rdram, ultramodern::renderer::WindowHandle window_handle, bool developer_mode) {
    return std::make_unique<CvlRt64Context>(rdram, window_handle, developer_mode);
}

static std::string cvl_get_graphics_api_name(ultramodern::renderer::GraphicsApi api) {
    switch (api) {
    case ultramodern::renderer::GraphicsApi::D3D12:  return "Direct3D 12";
    case ultramodern::renderer::GraphicsApi::Vulkan: return "Vulkan";
    case ultramodern::renderer::GraphicsApi::Metal:  return "Metal";
    case ultramodern::renderer::GraphicsApi::Auto:
    default:                                         return "Auto";
    }
}

ultramodern::renderer::callbacks_t cvl_get_renderer_callbacks(void) {
    ultramodern::renderer::callbacks_t cb{};
    cb.create_render_context = create_cvl_render_context;
    cb.get_graphics_api_name = cvl_get_graphics_api_name;
    return cb;
}
