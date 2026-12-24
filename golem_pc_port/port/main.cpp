#include "port/settings.h"
#include "port/controls.h"
#include "port/overlay.h"
#include "port/savestate.h"
#include "port/menu_mouse.h"
#include "port/cursor.h"
#include "port/hotkeys.h"
#include "port/bug_media.h"
#include "port/rom_icons.h"
#include "port/twin_stick_camera.h"
#include "rt64_context.hpp"

#include "../recomp/generated/funcs.h"

#include "librecomp/game.hpp"
#include "librecomp/rsp.hpp"
#include "ultramodern/ultramodern.hpp"
#include "ultramodern/config.hpp"
#include "ultramodern/events.hpp"
#include "ultramodern/error_handling.hpp"
#include "ultramodern/threads.hpp"
#include "xxHash/xxh3.h"

#include <SDL.h>
#include <SDL_syswm.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <mmsystem.h>
#else
#include <unistd.h>
#endif

void cvl_overlays_register(void);
void cvl_overlays_ensure_main_loaded(void);
void CvlAudio_SetControls(int master_volume, bool mute);
void CvlAudio_SetPaused(bool paused);
uint32_t CvlAudio_GetSampleRate(void);
uint64_t CvlAudio_GetCallCount(void);
uint64_t CvlAudio_GetTotalFramesQueued(void);
double CvlAudio_GetRecentRms(void);
void CvlAudio_Shutdown(void);
ultramodern::audio_callbacks_t cvl_get_audio_callbacks(void);
void CvlInputBridge_SetConfig(const CvlControlConfig *cfg);
void CvlInputBridge_SetRuntimeState(uint8_t *rdram, bool widescreen, bool overlay_open);
ultramodern::input::callbacks_t cvl_get_input_callbacks(void);
RspExitReason rsp_aspmain(uint8_t *rdram, uint32_t ucode_addr);

namespace {
CvlPortSettings g_settings{};
std::string g_exe_dir = ".";
std::string g_userdata_dir = "userdata";
std::string g_settings_path = "userdata/settings.json";
std::string g_memcard_dir = "userdata/memcard";
std::string g_savestate_dir = "userdata/savestates";
std::string g_reports_dir = "userdata/reports";
std::string g_rt64_dir = "userdata/rt64";
std::string g_rom_id = "ND4E";
std::string g_rom_title = "CASTLEVANIA2";
std::mutex g_fatal_log_mutex;
char g_status_msg[512] = "";

SDL_Window *g_window = nullptr;
std::atomic<uint8_t *> g_rdram_ptr{nullptr};
std::atomic<bool> g_game_started_called{false};
std::atomic<bool> g_fast_forward{false};
std::atomic<bool> g_reset_requested{false};
std::atomic<uint64_t> g_vi_count{0};

int g_smoke_seconds = 0;
bool g_smoke_auto_input = false;
bool g_test_savestate = false;
bool g_test_bug_report = false;
bool g_ss_saved = false;
bool g_ss_loaded = false;
bool g_bug_saved = false;
std::string g_smoke_shots_dir;
std::string g_cli_rom_override;
std::chrono::steady_clock::time_point g_boot_time;

#ifdef _WIN32
static void enable_per_monitor_dpi_awareness(void) {
    typedef BOOL(WINAPI *PFN_SetProcessDpiAwarenessContext)(HANDLE);
    HMODULE user32 = GetModuleHandleA("user32.dll");
    if (user32) {
        auto fn = reinterpret_cast<PFN_SetProcessDpiAwarenessContext>(
            GetProcAddress(user32, "SetProcessDpiAwarenessContext"));
        if (fn && fn(reinterpret_cast<HANDLE>(static_cast<intptr_t>(-4)))) {
            return;
        }
    }
    SetProcessDPIAware();
}
#endif

static void get_window_client_size(SDL_Window *win, int *out_w, int *out_h) {
    int w = 1280;
    int h = 720;
    if (win) {
        SDL_GetWindowSize(win, &w, &h);
#ifdef _WIN32
        SDL_SysWMinfo wm{};
        SDL_VERSION(&wm.version);
        if (SDL_GetWindowWMInfo(win, &wm) && wm.info.win.window) {
            RECT rc{};
            if (GetClientRect(wm.info.win.window, &rc) && (rc.right - rc.left) > 0 && (rc.bottom - rc.top) > 0) {
                w = rc.right - rc.left;
                h = rc.bottom - rc.top;
            }
        }
#endif
    }
    if (out_w) *out_w = w;
    if (out_h) *out_h = h;
}

static void resolve_userdata_paths(const char *argv0) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path base = fs::current_path(ec);
    if (argv0 && argv0[0]) {
        fs::path exe = fs::weakly_canonical(fs::path(reinterpret_cast<const char8_t *>(argv0)), ec);
        if (!ec && exe.has_parent_path()) {
            fs::path p = exe.parent_path();
            if (fs::exists(p / "userdata", ec)) {
                base = p;
            } else if (p.has_parent_path() && fs::exists(p.parent_path() / "userdata", ec)) {
                base = p.parent_path();
            }
        }
    }
    auto u8str = [](const fs::path &p) -> std::string {
        auto s = p.u8string();
        return std::string(reinterpret_cast<const char *>(s.data()), s.size());
    };
    g_exe_dir = u8str(base);
    if (argv0 && argv0[0]) {
        fs::path exe_p = fs::weakly_canonical(fs::path(reinterpret_cast<const char8_t *>(argv0)), ec);
        if (!ec && exe_p.has_parent_path()) {
            g_exe_dir = u8str(exe_p.parent_path());
        }
    }
    g_userdata_dir = u8str(base / "userdata");
    g_settings_path = u8str(base / "userdata" / "settings.json");
    g_memcard_dir = u8str(base / "userdata" / "memcard");
    g_savestate_dir = u8str(base / "userdata" / "savestates");
    g_reports_dir = u8str(base / "userdata" / "reports");
    g_rt64_dir = u8str(base / "userdata" / "rt64");

    port_ensure_dir(g_userdata_dir.c_str());
    port_ensure_dir(g_memcard_dir.c_str());
    port_ensure_dir(g_savestate_dir.c_str());
    port_ensure_dir(g_reports_dir.c_str());
    port_ensure_dir(g_rt64_dir.c_str());
}

static std::filesystem::path resolve_exe_dir_path(const char *argv0) {
    namespace fs = std::filesystem;
    std::error_code ec;
#ifdef _WIN32
    wchar_t exe_buf[4096]{};
    DWORD n = GetModuleFileNameW(nullptr, exe_buf, 4095);
    if (n > 0 && n < 4095) {
        exe_buf[n] = L'\0';
        return fs::path(exe_buf).parent_path();
    }
#endif
    if (argv0 && argv0[0]) {
        fs::path exe = fs::weakly_canonical(fs::path(reinterpret_cast<const char8_t *>(argv0)), ec);
        if (ec || exe.empty()) {
            ec.clear();
            exe = fs::absolute(fs::path(argv0), ec);
        }
        if (!ec && exe.has_parent_path()) {
            return exe.parent_path();
        }
    }
    return fs::current_path(ec);
}

static void append_drop_rom_here_candidates(const std::filesystem::path &exe_dir,
                                            const std::filesystem::path &port_root,
                                            std::vector<std::filesystem::path> &candidates) {
    namespace fs = std::filesystem;
    std::vector<fs::path> search_dirs;
    auto add_dir = [&](const fs::path &base) {
        if (base.empty()) return;
        std::error_code ec;
        fs::path dir = base / "drop rom here";
        fs::path norm = fs::weakly_canonical(dir, ec);
        if (ec || norm.empty()) {
            norm = dir.lexically_normal();
        }
        for (const fs::path &existing : search_dirs) {
            if (existing == norm) return;
        }
        search_dirs.push_back(std::move(norm));
    };
    add_dir(exe_dir);
    add_dir(port_root);

    for (const fs::path &dir : search_dirs) {
        std::error_code ec;
        if (!fs::exists(dir, ec) || ec || !fs::is_directory(dir, ec) || ec) {
            continue;
        }
        std::vector<fs::path> found;
        for (fs::directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec);
             !ec && it != fs::directory_iterator();
             it.increment(ec)) {
            std::error_code file_ec;
            const fs::path p = it->path();
            if (!fs::is_regular_file(p, file_ec) || file_ec) {
                continue;
            }
            const auto fname_u8 = p.filename().u8string();
            if (fname_u8.empty() || fname_u8[0] == u8'.') {
                continue;
            }
            const auto ext_u8 = p.extension().u8string();
            std::string ext(reinterpret_cast<const char *>(ext_u8.data()), ext_u8.size());
            for (char &c : ext) {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            if (ext == ".z64" || ext == ".v64" || ext == ".n64") {
                found.push_back(p);
            }
        }
        std::sort(found.begin(), found.end(), [](const fs::path &a, const fs::path &b) {
            const auto au8 = a.filename().u8string();
            const auto bu8 = b.filename().u8string();
            std::string sa(reinterpret_cast<const char *>(au8.data()), au8.size());
            std::string sb(reinterpret_cast<const char *>(bu8.data()), bu8.size());
            for (char &c : sa) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            for (char &c : sb) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            if (sa != sb) return sa < sb;
            return au8 < bu8;
        });
        candidates.insert(candidates.end(), found.begin(), found.end());
    }
}

static bool load_and_byteswap_rom_readonly(const char *path, std::vector<uint8_t> &out_z64, uint64_t &out_hash) {
    if (!path || !path[0]) return false;
    FILE *f = nullptr;
#ifdef _WIN32
    f = _wfopen(std::filesystem::path(reinterpret_cast<const char8_t *>(path)).c_str(), L"rb");
    if (!f) {
        f = _wfopen(std::filesystem::path(path).c_str(), L"rb");
    }
#else
    f = fopen(path, "rb");
#endif
    if (!f) {
        fprintf(stderr, "[ROM] Cannot open read-only ROM '%s'\n", path);
        return false;
    }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    if (sz < 0x100000L || sz > 64L * 1024L * 1024L) {
        fclose(f);
        fprintf(stderr, "[ROM] Invalid ROM size %ld for '%s'\n", sz, path);
        return false;
    }
    out_z64.resize(static_cast<size_t>(sz));
    size_t got = fread(out_z64.data(), 1, static_cast<size_t>(sz), f);
    fclose(f);
    if (got != static_cast<size_t>(sz)) {
        out_z64.clear();
        return false;
    }

    if (out_z64[0] == 0x80 && out_z64[1] == 0x37 && out_z64[2] == 0x12 && out_z64[3] == 0x40) {
        /* already .z64 big-endian */
    } else if (out_z64[0] == 0x37 && out_z64[1] == 0x80 && out_z64[2] == 0x40 && out_z64[3] == 0x12) {
        /* .v64 byte-swapped pairs */
        for (size_t i = 0; i + 1 < out_z64.size(); i += 2) {
            std::swap(out_z64[i], out_z64[i + 1]);
        }
    } else if (out_z64[0] == 0x40 && out_z64[1] == 0x12 && out_z64[2] == 0x37 && out_z64[3] == 0x80) {
        /* .n64 little-endian 32-bit words */
        for (size_t i = 0; i + 3 < out_z64.size(); i += 4) {
            std::swap(out_z64[i + 0], out_z64[i + 3]);
            std::swap(out_z64[i + 1], out_z64[i + 2]);
        }
    } else {
        fprintf(stderr, "[ROM] Unrecognized N64 ROM magic: %02X %02X %02X %02X\n",
                out_z64[0], out_z64[1], out_z64[2], out_z64[3]);
        return false;
    }

    char code[5] = {
        static_cast<char>(out_z64[0x3B]),
        static_cast<char>(out_z64[0x3C]),
        static_cast<char>(out_z64[0x3D]),
        static_cast<char>(out_z64[0x3E]),
        '\0'
    };
    g_rom_id = code;

    char title[21]{};
    memcpy(title, out_z64.data() + 0x20, 20);
    for (int i = 19; i >= 0 && (title[i] == ' ' || title[i] == '\0'); i--) {
        title[i] = '\0';
    }
    if (title[0]) g_rom_title = title;

    out_hash = XXH3_64bits(out_z64.data(), out_z64.size());
    fprintf(stderr, "[ROM] Loaded read-only '%s' in-memory as .z64 (%zu MB, ID=%s, Title=%s, XXH3=0x%016llX)\n",
            path, out_z64.size() / (1024u * 1024u), g_rom_id.c_str(), g_rom_title.c_str(),
            static_cast<unsigned long long>(out_hash));
    return true;
}

static void sync_ultramodern_gfx_config(void) {
    ultramodern::renderer::GraphicsConfig gc{};
    gc.developer_mode = false;
    gc.res_option = ultramodern::renderer::Resolution::Auto;
    gc.wm_option = (g_settings.video.display_mode == 2)
        ? ultramodern::renderer::WindowMode::Fullscreen
        : ultramodern::renderer::WindowMode::Windowed;
    gc.hr_option = g_settings.video.widescreen
        ? ultramodern::renderer::HUDRatioMode::Clamp16x9
        : ultramodern::renderer::HUDRatioMode::Original;
    gc.api_option = (strcmp(g_settings.video.graphics_api, "d3d12") == 0)
        ? ultramodern::renderer::GraphicsApi::D3D12
        : (strcmp(g_settings.video.graphics_api, "auto") == 0
            ? ultramodern::renderer::GraphicsApi::Auto
            : ultramodern::renderer::GraphicsApi::Vulkan);
    gc.ar_option = g_settings.video.widescreen
        ? ultramodern::renderer::AspectRatio::Expand
        : ultramodern::renderer::AspectRatio::Original;
    gc.msaa_option = (g_settings.video.msaa == 2) ? ultramodern::renderer::Antialiasing::MSAA2X
                   : (g_settings.video.msaa == 4) ? ultramodern::renderer::Antialiasing::MSAA4X
                   : (g_settings.video.msaa == 8) ? ultramodern::renderer::Antialiasing::MSAA8X
                   : ultramodern::renderer::Antialiasing::None;
    gc.rr_option = ultramodern::renderer::RefreshRate::Original;
    gc.rr_manual_value = 0;
    gc.hpfb_option = g_settings.video.enhanced_visuals
        ? ultramodern::renderer::HighPrecisionFramebuffer::On
        : ultramodern::renderer::HighPrecisionFramebuffer::Off;
    gc.ds_option = 1;
    ultramodern::renderer::set_graphics_config(gc);
}

static void get_active_monitor_rects(SDL_Window *win, RECT *out_monitor, RECT *out_work) {
    RECT mon{0, 0, 1280, 720};
    RECT work{0, 0, 1280, 720};
    bool resolved = false;
    if (!win) {
        if (const char *dw = std::getenv("GOLEM_DISPLAY_WIDTH")) {
            if (const char *dh = std::getenv("GOLEM_DISPLAY_HEIGHT")) {
                const int ew = std::atoi(dw);
                const int eh = std::atoi(dh);
                if (ew >= 320 && eh >= 240) {
                    mon = {0, 0, ew, eh};
                    work = mon;
                    resolved = true;
                }
            }
        }
    }
#ifdef _WIN32
    HMONITOR hmon = nullptr;
    if (!resolved) {
        if (win) {
            SDL_SysWMinfo wm{};
            SDL_VERSION(&wm.version);
            if (SDL_GetWindowWMInfo(win, &wm) && wm.info.win.window) {
                hmon = MonitorFromWindow(wm.info.win.window, MONITOR_DEFAULTTONEAREST);
            }
        }
        if (!hmon) {
            POINT pt{0, 0};
            hmon = MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY);
        }
        if (hmon) {
            MONITORINFO mi{};
            mi.cbSize = sizeof(mi);
            if (GetMonitorInfoW(hmon, &mi)) {
                mon = mi.rcMonitor;
                work = mi.rcWork;
                resolved = true;
            }
        }
    }
#endif
    if (!resolved) {
        int disp_idx = win ? SDL_GetWindowDisplayIndex(win) : 0;
        if (disp_idx < 0) disp_idx = 0;
        SDL_Rect b{};
        if (SDL_GetDisplayBounds(disp_idx, &b) == 0 && b.w > 0 && b.h > 0) {
            mon = {b.x, b.y, b.x + b.w, b.y + b.h};
            work = mon;
            resolved = true;
        } else {
            SDL_DisplayMode dm{};
            if (SDL_GetDesktopDisplayMode(disp_idx, &dm) == 0 && dm.w > 0 && dm.h > 0) {
                mon = {0, 0, dm.w, dm.h};
                work = mon;
                resolved = true;
            }
        }
        SDL_Rect ub{};
        if (SDL_GetDisplayUsableBounds(disp_idx, &ub) == 0 && ub.w > 0 && ub.h > 0) {
            work = {ub.x, ub.y, ub.x + ub.w, ub.y + ub.h};
        }
    }
    if (out_monitor) *out_monitor = mon;
    if (out_work) *out_work = work;
}

#ifdef _WIN32
static void apply_win32_borderless(SDL_Window *win, const RECT &r) {
    if (!win) return;
    SDL_SysWMinfo wm{};
    SDL_VERSION(&wm.version);
    if (!SDL_GetWindowWMInfo(win, &wm) || !wm.info.win.window) return;
    HWND hwnd = wm.info.win.window;
    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    style &= ~static_cast<LONG_PTR>(WS_OVERLAPPEDWINDOW);
    style |= static_cast<LONG_PTR>(WS_POPUP | WS_VISIBLE);
    SetWindowLongPtrW(hwnd, GWL_STYLE, style);

    LONG_PTR ex_style = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    ex_style &= ~static_cast<LONG_PTR>(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE | WS_EX_WINDOWEDGE);
    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex_style);

    SetWindowPos(hwnd, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top,
                 SWP_FRAMECHANGED | SWP_SHOWWINDOW | SWP_NOOWNERZORDER);
}

static void apply_win32_windowed_style(SDL_Window *win) {
    if (!win) return;
    SDL_SysWMinfo wm{};
    SDL_VERSION(&wm.version);
    if (!SDL_GetWindowWMInfo(win, &wm) || !wm.info.win.window) return;
    HWND hwnd = wm.info.win.window;
    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    style &= ~static_cast<LONG_PTR>(WS_POPUP);
    style |= static_cast<LONG_PTR>(WS_OVERLAPPEDWINDOW | WS_VISIBLE);
    SetWindowLongPtrW(hwnd, GWL_STYLE, style);
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER);
}
#endif

static void log_window_geometry(const char *tag) {
    if (!g_window) return;
    RECT mon{};
    get_active_monitor_rects(g_window, &mon, nullptr);
    int sdl_w = 0, sdl_h = 0;
    SDL_GetWindowSize(g_window, &sdl_w, &sdl_h);
    int cli_w = sdl_w, cli_h = sdl_h;
    get_window_client_size(g_window, &cli_w, &cli_h);
    RECT wr{};
    unsigned long style = 0;
#ifdef _WIN32
    SDL_SysWMinfo wm{};
    SDL_VERSION(&wm.version);
    if (SDL_GetWindowWMInfo(g_window, &wm) && wm.info.win.window) {
        GetWindowRect(wm.info.win.window, &wr);
        style = static_cast<unsigned long>(GetWindowLongPtrW(wm.info.win.window, GWL_STYLE));
    }
#endif
    fprintf(stderr,
            "[Window:%s] mode=%d mon=(%ld,%ld)-(%ld,%ld) [%ldx%ld] win=(%ld,%ld)-(%ld,%ld) [%ldx%ld] cli=[%dx%d] sdl=[%dx%d] style=0x%08lX\n",
            tag ? tag : "?",
            g_settings.video.display_mode,
            mon.left, mon.top, mon.right, mon.bottom, mon.right - mon.left, mon.bottom - mon.top,
            wr.left, wr.top, wr.right, wr.bottom, wr.right - wr.left, wr.bottom - wr.top,
            cli_w, cli_h, sdl_w, sdl_h, style);
}

static void apply_window_mode(void) {
    if (!g_window) return;
    RECT mon_rc{}, work_rc{};
    get_active_monitor_rects(g_window, &mon_rc, &work_rc);
    int disp_idx = SDL_GetWindowDisplayIndex(g_window);
    if (disp_idx < 0) disp_idx = 0;
    const int mon_w = std::max<int>(1, static_cast<int>(mon_rc.right - mon_rc.left));
    const int mon_h = std::max<int>(1, static_cast<int>(mon_rc.bottom - mon_rc.top));
    const int work_w = std::max<int>(320, static_cast<int>(work_rc.right - work_rc.left));
    const int work_h = std::max<int>(240, static_cast<int>(work_rc.bottom - work_rc.top));

    if (g_settings.video.display_mode == 2) {
        SDL_SetWindowFullscreen(g_window, SDL_WINDOW_FULLSCREEN);
    } else if (g_settings.video.display_mode == 1) {
        SDL_SetWindowFullscreen(g_window, 0);
        SDL_RestoreWindow(g_window);
        SDL_SetWindowResizable(g_window, SDL_FALSE);
        SDL_SetWindowBordered(g_window, SDL_FALSE);
        SDL_SetWindowPosition(g_window, static_cast<int>(mon_rc.left), static_cast<int>(mon_rc.top));
        SDL_SetWindowSize(g_window, mon_w, mon_h);
#ifdef _WIN32
        apply_win32_borderless(g_window, mon_rc);
#endif
    } else {
        SDL_SetWindowFullscreen(g_window, 0);
        SDL_RestoreWindow(g_window);
#ifdef _WIN32
        apply_win32_windowed_style(g_window);
#endif
        SDL_SetWindowBordered(g_window, SDL_TRUE);
        SDL_SetWindowResizable(g_window, SDL_TRUE);
        int w = (!g_settings.video.native_res && g_settings.video.width > 0) ? g_settings.video.width : 1280;
        int h = (!g_settings.video.native_res && g_settings.video.height > 0) ? g_settings.video.height : 720;
        if (w > work_w) w = work_w;
        if (h > work_h) h = work_h;
        SDL_SetWindowSize(g_window, w, h);
        SDL_SetWindowPosition(g_window,
                              SDL_WINDOWPOS_CENTERED_DISPLAY(disp_idx),
                              SDL_WINDOWPOS_CENTERED_DISPLAY(disp_idx));
    }
    log_window_geometry("apply");
}

static RspUcodeFunc *cvl_get_rsp_microcode(const OSTask *task) {
    if (!task) return nullptr;
    if (task->t.type == M_AUDTASK || (static_cast<uint32_t>(task->t.ucode) & 0x00FFFFFFu) == 0x000ACE00u) {
        return rsp_aspmain;
    }
    fprintf(stderr, "[RSP] Unhandled non-audio RSP task type=%u ucode=0x%08X\n",
            task->t.type, static_cast<unsigned>(task->t.ucode));
    return nullptr;
}

static void cvl_on_thread_create(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    (void)ctx;
    /* Castlevania: Legacy of Darkness uses paired 32-bit O32 floats (FR=0) */
}

static void cvl_on_game_init(uint8_t *rdram, recomp_context *ctx) {
    (void)ctx;
    g_rdram_ptr.store(rdram);
    /* Keep the full 8 MB host RDRAM mirror mapped while reporting 4 MB osMemSize
     * so CVLoD stays on its centered 320x240 base path (avoiding the top-left
     * 496x368-in-640x480 N64 High-Res framebuffer and NI/TLB instability) while RT64
     * renders natively at desktop resolution. */
    if (rdram) {
        const uint32_t reported_mem = 0x00400000u;
        memcpy(rdram + 0x318u, &reported_mem, sizeof(reported_mem));
    }
    cvl_overlays_ensure_main_loaded();
}

static bool g_pending_bug_capture = false;
static uint64_t g_pending_bug_start_frame = 0;
static uint32_t g_pending_bug_start_ms = 0;

static void trigger_bug_report_capture(bool auto_save_for_smoke) {
    std::vector<uint8_t> rgba;
    int sw = 0, sh = 0, pitch = 0;
    CvlRenderer_CaptureScreenshot(rgba, sw, sh, pitch);

    CvlOverlayStats stats{};
    CvlControls_GetN64Pad(0, &stats.pad0);
    stats.rom_id = g_rom_id.c_str();
    stats.rom_title = g_rom_title.c_str();
    stats.graphics_api = CvlRenderer_GetChosenApiName();
    stats.dl_count = CvlRenderer_GetDlCount();
    stats.frame_count = CvlRenderer_GetFrameCount();
    stats.sample_rate = CvlAudio_GetSampleRate();
    stats.audio_calls = CvlAudio_GetCallCount();

    const uint8_t *shot_ptr = rgba.empty() ? nullptr : rgba.data();
    CvlBugReport_Begin(shot_ptr, sw, sh, pitch, &g_settings, &stats);
    if (auto_save_for_smoke) {
        char zip_out[512]{};
        if (CvlBugReport_Save("Automated CVL 30-second smoke test diagnostic capture",
                              true, true, zip_out, sizeof(zip_out))) {
            std::error_code ec;
            const auto sz = std::filesystem::file_size(zip_out, ec);
            if (!ec && sz > 0) {
                g_bug_saved = true;
                std::filesystem::remove(zip_out, ec);
                fprintf(stderr, "[Smoke] BugReport Save OK (%llu bytes, auto-cleaned)\n",
                        static_cast<unsigned long long>(sz));
            } else {
                fprintf(stderr, "[Smoke] BugReport Save FAIL (missing/empty ZIP: %s)\n", zip_out);
            }
        }
    } else {
        CvlOverlay_OpenBugReportModal();
        if (!rgba.empty() && sw > 0 && sh > 0 && pitch > 0) {
            CvlOverlay_SetBugReportThumbRgba(rgba.data(), sw, sh, pitch);
        } else {
            CvlOverlay_SetBugReportThumbRgba(nullptr, 0, 0, 0);
        }
    }
}

static void request_deferred_bug_capture(void) {
    if (CvlOverlay_IsOpen()) {
        CvlOverlay_SetOpen(false);
    }
    ultramodern::set_paused(false);
    CvlAudio_SetPaused(false);
    g_pending_bug_capture = true;
    g_pending_bug_start_frame = CvlRenderer_GetFrameCount();
    g_pending_bug_start_ms = SDL_GetTicks();
}

static bool capture_smoke_shot(const char *tag) {
    if (g_smoke_shots_dir.empty()) return false;
    port_ensure_dir(g_smoke_shots_dir.c_str());
    std::vector<uint8_t> rgba;
    int w = 0, h = 0, pitch = 0;
    if (!CvlRenderer_CaptureScreenshot(rgba, w, h, pitch) || rgba.empty() || w <= 0 || h <= 0) {
        fprintf(stderr, "[SmokeShot] CaptureScreenshot failed for %s\n", tag);
        return false;
    }
    char out_path[512]{};
    snprintf(out_path, sizeof(out_path), "%s/shot_%s.jpg", g_smoke_shots_dir.c_str(), tag);
    int rc = port_bug_write_jpeg(
        out_path,
        reinterpret_cast<const uint32_t *>(rgba.data()),
        static_cast<uint32_t>(w),
        static_cast<uint32_t>(h),
        1280u,
        720u,
        92,
        1536u * 1024u);
    fprintf(stderr, "[SmokeShot] %s -> %s (rc=%d, %dx%d)\n", tag, out_path, rc, w, h);
    return rc != 0;
}

static void *cvl_create_gfx(void) {
    SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "0");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0");
    SDL_SetHint("SDL_GAMECONTROLLER_ALLOW_STEAM_VIRTUAL_GAMEPAD", "1");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
    const Uint32 base_sdl = SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK;
    if (SDL_Init(base_sdl | SDL_INIT_HAPTIC) != 0) {
        fprintf(stderr, "[SDL] SDL_Init with haptic failed (%s); retrying without haptic...\n", SDL_GetError());
        if (SDL_Init(base_sdl) != 0) {
            const char *sdl_err = SDL_GetError();
            fprintf(stderr, "[SDL] SDL_Init failed: %s\n", sdl_err ? sdl_err : "(unknown)");
            return nullptr;
        }
    }
    CvlControls_Init();
    CvlMenuMouse_Init();
    CvlOverlay_Init();
    return nullptr;
}

static ultramodern::renderer::WindowHandle cvl_create_window(void *gfx_data) {
    (void)gfx_data;
    RECT mon_rc{}, work_rc{};
    get_active_monitor_rects(nullptr, &mon_rc, &work_rc);
    const int mon_w = std::max<int>(1, static_cast<int>(mon_rc.right - mon_rc.left));
    const int mon_h = std::max<int>(1, static_cast<int>(mon_rc.bottom - mon_rc.top));
    const int work_w = std::max<int>(320, static_cast<int>(work_rc.right - work_rc.left));
    const int work_h = std::max<int>(240, static_cast<int>(work_rc.bottom - work_rc.top));

    Uint32 flags = SDL_WINDOW_VULKAN | SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_SHOWN;
    int pos_x = SDL_WINDOWPOS_CENTERED_DISPLAY(0);
    int pos_y = SDL_WINDOWPOS_CENTERED_DISPLAY(0);
    int init_w = mon_w;
    int init_h = mon_h;
    if (g_settings.video.display_mode == 2) {
        flags |= SDL_WINDOW_FULLSCREEN;
    } else if (g_settings.video.display_mode == 1) {
        flags |= SDL_WINDOW_BORDERLESS;
        pos_x = static_cast<int>(mon_rc.left);
        pos_y = static_cast<int>(mon_rc.top);
    } else {
        flags |= SDL_WINDOW_RESIZABLE;
        if (!g_settings.video.native_res && g_settings.video.width > 0 && g_settings.video.height > 0) {
            init_w = g_settings.video.width;
            init_h = g_settings.video.height;
        } else {
            init_w = 1280;
            init_h = 720;
        }
        if (init_w > work_w) init_w = work_w;
        if (init_h > work_h) init_h = work_h;
    }

    g_window = SDL_CreateWindow(
        "Castlevania: Legacy of Darkness — Golem PC Port",
        pos_x,
        pos_y,
        init_w,
        init_h,
        flags);
    if (!g_window) {
        fprintf(stderr, "[SDL] Vulkan window failed (%s), trying fallback\n", SDL_GetError());
        Uint32 fb_flags = (g_settings.video.display_mode == 1)
            ? (SDL_WINDOW_BORDERLESS | SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_SHOWN)
            : (SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_SHOWN);
        g_window = SDL_CreateWindow(
            "Castlevania: Legacy of Darkness — Golem PC Port",
            pos_x,
            pos_y,
            init_w,
            init_h,
            fb_flags);
    }

    if (g_window && g_settings.video.display_mode == 1) {
        SDL_SetWindowBordered(g_window, SDL_FALSE);
        SDL_SetWindowResizable(g_window, SDL_FALSE);
#ifdef _WIN32
        apply_win32_borderless(g_window, mon_rc);
#endif
    }
    log_window_geometry("create");

    CvlOverlay_SetMainWindow(g_window);
    CvlCursor_Init(mon_h);

    ultramodern::renderer::WindowHandle handle{};
#ifdef _WIN32
    SDL_SysWMinfo wm{};
    SDL_VERSION(&wm.version);
    if (g_window && SDL_GetWindowWMInfo(g_window, &wm)) {
        handle.window = wm.info.win.window;
    }
    handle.thread_id = GetCurrentThreadId();
#endif
    g_boot_time = std::chrono::steady_clock::now();
    return handle;
}

static void cvl_update_gfx(void *gfx_data) {
    (void)gfx_data;
    if (!g_game_started_called.exchange(true)) {
        recomp::start_game(u8"cvl", "");
    }
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            ultramodern::set_paused(false);
            CvlAudio_SetPaused(false);
            ultramodern::quit();
            return;
        }
        const bool from_ovl = (ev.type == SDL_WINDOWEVENT && CvlOverlay_IsOverlayWindowId(ev.window.windowID)) ||
                              (ev.type == SDL_KEYDOWN && CvlOverlay_IsOverlayWindowId(ev.key.windowID)) ||
                              (ev.type == SDL_KEYUP && CvlOverlay_IsOverlayWindowId(ev.key.windowID)) ||
                              (ev.type == SDL_TEXTINPUT && CvlOverlay_IsOverlayWindowId(ev.text.windowID)) ||
                              (ev.type == SDL_MOUSEBUTTONDOWN && CvlOverlay_IsOverlayWindowId(ev.button.windowID)) ||
                              (ev.type == SDL_MOUSEBUTTONUP && CvlOverlay_IsOverlayWindowId(ev.button.windowID)) ||
                              (ev.type == SDL_MOUSEMOTION && CvlOverlay_IsOverlayWindowId(ev.motion.windowID)) ||
                              (ev.type == SDL_MOUSEWHEEL && CvlOverlay_IsOverlayWindowId(ev.wheel.windowID)) ||
                              (ev.type == SDL_CONTROLLERDEVICEADDED || ev.type == SDL_CONTROLLERDEVICEREMOVED);
        if (ev.type == SDL_CONTROLLERDEVICEADDED || ev.type == SDL_CONTROLLERDEVICEREMOVED) {
            CvlOverlay_ProcessSdlEvent(&ev);
        }
        if (CvlOverlay_IsOpen() && from_ovl && CvlOverlay_ProcessSdlEvent(&ev)) {
            if (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_CLOSE &&
                CvlOverlay_IsOverlayWindowId(ev.window.windowID)) {
                CvlOverlay_SetOpen(false);
            }
            continue;
        }
        if (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_CLOSE &&
            g_window && ev.window.windowID == SDL_GetWindowID(g_window)) {
            ultramodern::set_paused(false);
            CvlAudio_SetPaused(false);
            ultramodern::quit();
            return;
        }
        if (ev.type == SDL_WINDOWEVENT &&
            (ev.window.event == SDL_WINDOWEVENT_ENTER || ev.window.event == SDL_WINDOWEVENT_FOCUS_GAINED ||
             ev.window.event == SDL_WINDOWEVENT_SHOWN || ev.window.event == SDL_WINDOWEVENT_RESIZED)) {
            CvlCursor_Reapply();
        }
        if (ev.type == SDL_KEYDOWN || ev.type == SDL_KEYUP) {
            const bool down = (ev.type == SDL_KEYDOWN);
            CvlControls_SetKeyScancode(ev.key.keysym.scancode, down);
            const SDL_Scancode sc = ev.key.keysym.scancode;
            if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER || sc == SDL_SCANCODE_ESCAPE) {
                CvlControls_SetKeyboardBit(CVL_KB_START, down);
            } else if (sc == SDL_SCANCODE_SPACE) {
                CvlControls_SetKeyboardBit(CVL_KB_A, down);
            }
            if (down && ev.key.repeat == 0 && !CvlOverlay_IsOpen() && !CvlControls_IsCapturing(nullptr)) {
                CvlMenuMouse_FeedIntroKey(static_cast<int>(sc));
                if (CvlMenuMouse_IsIntroSkipScancode(static_cast<int>(sc))) {
                    CvlCursor_HideImmediate();
                }
            }
        } else if (ev.type == SDL_CONTROLLERBUTTONDOWN || ev.type == SDL_JOYBUTTONDOWN ||
                   (ev.type == SDL_CONTROLLERAXISMOTION && std::abs(ev.caxis.value) > 12000) ||
                   (ev.type == SDL_JOYAXISMOTION && std::abs(ev.jaxis.value) > 16000)) {
            int inst_id = -1;
            if (ev.type == SDL_CONTROLLERBUTTONDOWN) inst_id = ev.cbutton.which;
            else if (ev.type == SDL_JOYBUTTONDOWN) inst_id = ev.jbutton.which;
            else if (ev.type == SDL_CONTROLLERAXISMOTION) inst_id = ev.caxis.which;
            else if (ev.type == SDL_JOYAXISMOTION) inst_id = ev.jaxis.which;
            if (inst_id >= 0) {
                CvlControls_PromoteControllerByInstanceId(inst_id);
            }
            if (!CvlOverlay_IsOpen() && !CvlControls_IsCapturing(nullptr)) {
                CvlControls_NoteControllerActivity();
                CvlCursor_HideImmediate();
            }
        } else if (ev.type == SDL_MOUSEMOTION) {
            int ww = 1280, wh = 720;
            get_window_client_size(g_window, &ww, &wh);
            if (std::abs(ev.motion.xrel) > 1 || std::abs(ev.motion.yrel) > 1) {
                CvlCursor_NoteActivity();
            }
            CvlControls_FeedMouseMotion(static_cast<float>(ev.motion.xrel),
                                        static_cast<float>(ev.motion.yrel),
                                        (ww > 0) ? static_cast<float>(ev.motion.x) / ww : 0.5f,
                                        (wh > 0) ? static_cast<float>(ev.motion.y) / wh : 0.5f);
            if (!CvlOverlay_IsOpen()) {
                CvlMenuMouse_OnMotion(static_cast<float>(ev.motion.x),
                                      static_cast<float>(ev.motion.y), ww, wh);
            }
        } else if (ev.type == SDL_MOUSEBUTTONDOWN || ev.type == SDL_MOUSEBUTTONUP) {
            const bool down = (ev.type == SDL_MOUSEBUTTONDOWN);
            int ww = 1280, wh = 720;
            get_window_client_size(g_window, &ww, &wh);
            CvlCursor_NoteActivity();
            CvlControls_FeedMouseButton(ev.button.button, down);
            if (!CvlOverlay_IsOpen()) {
                CvlMenuMouse_OnButton(ev.button.button, down,
                                      static_cast<float>(ev.button.x),
                                      static_cast<float>(ev.button.y), ww, wh);
            }
        } else if (ev.type == SDL_MOUSEWHEEL) {
            CvlCursor_NoteActivity();
            CvlControls_FeedMouseWheel(ev.wheel.y);
            if (!CvlOverlay_IsOpen()) {
                CvlMenuMouse_OnWheel(ev.wheel.y);
            }
        }
    }

    bool toggle_ovl = false, toggle_ff = false, toggle_fs = false, open_bug = false;
    CvlHotkeys_Process(CvlOverlay_IsOpen(), &toggle_ovl, &toggle_ff, &toggle_fs, &open_bug);
    if (!CvlControls_IsCapturing(nullptr) && CvlControls_CheckQuickMenuChord()) {
        toggle_ovl = true;
    }
    if (!CvlControls_IsCapturing(nullptr) && !CvlOverlay_IsOpen()) {
        if (CvlControls_CheckFastForwardChord()) {
            toggle_ff = true;
        }
        if (CvlControls_CheckSaveStateChord()) {
            CvlSaveState_RequestSave();
            snprintf(g_status_msg, sizeof(g_status_msg), "%s", "Quicksave requested (Select+R1)...");
        }
        if (CvlControls_CheckLoadStateChord()) {
            CvlSaveState_RequestLoad();
            snprintf(g_status_msg, sizeof(g_status_msg), "%s", "Quickload requested (Select+L1)...");
        }
    }

    if (toggle_ovl) {
        CvlOverlay_SetOpen(!CvlOverlay_IsOpen());
    }
    if (toggle_ff) {
        const bool ff = !g_fast_forward.load();
        g_fast_forward.store(ff);
        const uint32_t mult = ff ? static_cast<uint32_t>(std::max(2.0f, g_settings.fast_forward_speed)) : 1u;
        ultramodern::set_speed_multiplier(mult);
    }
    if (toggle_fs) {
        g_settings.video.display_mode = (g_settings.video.display_mode == 0) ? 1 : 0;
        CvlRenderer_SetVideoSettings(&g_settings.video);
        sync_ultramodern_gfx_config();
        apply_window_mode();
        ultramodern::trigger_config_action();
        port_settings_save(g_settings_path.c_str(), &g_settings);
    }
    if (open_bug) {
        if (CvlOverlay_IsBugReportOpen()) {
            CvlOverlay_SetOpen(false);
        } else if (CvlOverlay_IsOpen()) {
            request_deferred_bug_capture();
        } else {
            trigger_bug_report_capture(false);
        }
    }

    uint8_t *const runtime_rdram = g_rdram_ptr.load();
    static bool s_prev_ovl_open = false;
    static uint32_t s_pad_absorb_until_ms = 0;
    const bool ovl_open = CvlOverlay_IsOpen();
    if (s_prev_ovl_open && !ovl_open) {
        s_pad_absorb_until_ms = SDL_GetTicks() + 240u;
    }
    s_prev_ovl_open = ovl_open;
    const bool absorb_pad = ovl_open || (s_pad_absorb_until_ms != 0u && (int32_t)(s_pad_absorb_until_ms - SDL_GetTicks()) > 0);
    CvlControls_SetOverlayOpen(absorb_pad);
    if (ovl_open) {
        CvlMenuMouse_ClearInput();
    }
    const bool in_menu = CvlMenuMouse_IsInMenu(runtime_rdram);
    const bool in_gameplay = CvlMenuMouse_IsInGameplay(runtime_rdram);
    CvlControls_SetMenuMode(in_menu);
    CvlInputBridge_SetRuntimeState(runtime_rdram, g_settings.video.widescreen, absorb_pad);

    const CvlControlProfile cur_prof = CvlControls_GetEffectiveProfile(&g_settings.controls);
    const Uint32 win_flags = g_window ? SDL_GetWindowFlags(g_window) : 0u;
    const bool window_focused = ((win_flags & SDL_WINDOW_INPUT_FOCUS) != 0u) && ((win_flags & SDL_WINDOW_MINIMIZED) == 0u);
    const bool want_relative = CvlControls_ShouldCaptureRelativeMouse(cur_prof, ovl_open, window_focused, in_gameplay, in_menu);

    static bool s_prev_want_relative = false;
    if (want_relative != s_prev_want_relative) {
        s_prev_want_relative = want_relative;
        if (want_relative) {
            CvlControls_FlushMouseDelta();
            CvlControls_OnGameplayResume();
        } else if (g_window) {
            int mx = 0, my = 0, ww = 1280, wh = 720;
            SDL_GetMouseState(&mx, &my);
            get_window_client_size(g_window, &ww, &wh);
            CvlMenuMouse_OnMotion(static_cast<float>(mx), static_cast<float>(my), ww, wh);
            CvlMenuMouse_ResetHoverBaseline();
        }
    }

    CvlTwinStickCamera_SetRuntimeState(ovl_open, want_relative);
    CvlCursor_Update(g_window, want_relative, in_menu || ovl_open);

    if (CvlOverlay_IsOpen()) {
        CvlOverlayStats stats{};
        CvlControls_GetN64Pad(0, &stats.pad0);
        stats.rom_id = g_rom_id.c_str();
        stats.rom_title = g_rom_title.c_str();
        stats.graphics_api = CvlRenderer_GetChosenApiName();
        stats.dl_count = CvlRenderer_GetDlCount();
        stats.frame_count = CvlRenderer_GetFrameCount();
        stats.sample_rate = CvlAudio_GetSampleRate();
        stats.audio_calls = CvlAudio_GetCallCount();
        stats.fast_forward = g_fast_forward.load();

        unsigned rflags = CvlOverlay_Render(&g_settings, &stats, g_settings_path.c_str(),
                                            g_reports_dir.c_str(), g_status_msg, sizeof(g_status_msg));
        if (rflags & 1u) {
            CvlAudio_SetControls(g_settings.audio.master_volume, g_settings.audio.mute);
            CvlInputBridge_SetConfig(&g_settings.controls);
            CvlTwinStickCamera_SetFirstPerson(g_settings.video.first_person);
            port_settings_save(g_settings_path.c_str(), &g_settings);
        }
        if (rflags & 2u) {
            CvlTwinStickCamera_SetFirstPerson(g_settings.video.first_person);
            CvlRenderer_SetVideoSettings(&g_settings.video);
            CvlRenderer_SetDataDir(g_rt64_dir.c_str());
            sync_ultramodern_gfx_config();
            apply_window_mode();
            ultramodern::trigger_config_action();
        }
        if (rflags & 8u) CvlSaveState_RequestSave();
        if (rflags & 16u) CvlSaveState_RequestLoad();
        if (rflags & 32u) request_deferred_bug_capture();
        if (rflags & 64u) {
            g_reset_requested.store(true);
            CvlOverlay_SetOpen(false);
            ultramodern::set_paused(false);
            CvlAudio_SetPaused(false);
            ultramodern::quit();
        }
        if (rflags & 128u) {
            g_reset_requested.store(false);
            CvlOverlay_SetOpen(false);
            ultramodern::set_paused(false);
            CvlAudio_SetPaused(false);
            ultramodern::quit();
        }
    }

    {
        static bool s_game_paused = false;
        const bool want_paused = CvlOverlay_IsOpen() && g_settings.pause_while_open && (g_smoke_seconds <= 0);
        if (want_paused != s_game_paused) {
            s_game_paused = want_paused;
            ultramodern::set_paused(want_paused);
            CvlAudio_SetPaused(want_paused);
        }
    }

    if (g_pending_bug_capture) {
        const uint64_t cur_frame = CvlRenderer_GetFrameCount();
        const uint32_t cur_ms = SDL_GetTicks();
        if (cur_frame > g_pending_bug_start_frame || (cur_ms - g_pending_bug_start_ms) >= 350u) {
            g_pending_bug_capture = false;
            trigger_bug_report_capture(false);
        }
    }

    if (g_smoke_seconds > 0) {
        const auto now = std::chrono::steady_clock::now();
        const double elapsed = std::chrono::duration<double>(now - g_boot_time).count();

        static bool s_shot_2 = false, s_shot_5 = false, s_shot_10 = false;
        static bool s_shot_15 = false, s_shot_22 = false, s_shot_26_ovl = false, s_shot_30 = false, s_shot_42 = false;
        static bool s_ovl_toggled_on = false, s_ovl_toggled_off = false;
        static double s_next_log = 2.0;

        if (elapsed >= s_next_log) {
            s_next_log += 4.0;
            fprintf(stderr,
                    "[SmokeTick] t=%.1fs frames=%llu dls=%llu vis=%llu audio_calls=%llu rms=%.1f\n",
                    elapsed,
                    static_cast<unsigned long long>(CvlRenderer_GetFrameCount()),
                    static_cast<unsigned long long>(CvlRenderer_GetDlCount()),
                    static_cast<unsigned long long>(g_vi_count.load()),
                    static_cast<unsigned long long>(CvlAudio_GetCallCount()),
                    CvlAudio_GetRecentRms());
        }

        if (g_smoke_auto_input) {
            /* Pulse Start / A cleanly across logo, title, and menu windows */
            auto in_win = [&](double t0, double dur) { return elapsed >= t0 && elapsed < (t0 + dur); };
            const bool press_start = in_win(4.0, 0.15) || in_win(8.5, 0.15) || in_win(12.5, 0.15) || in_win(18.0, 0.15);
            const bool press_a     = in_win(6.0, 0.15) || in_win(14.0, 0.15) || in_win(19.5, 0.15) || in_win(23.5, 0.15) ||
                                     in_win(28.0, 0.15) || in_win(31.5, 0.15) || in_win(35.0, 0.15);
            CvlControls_SetKeyboardBit(CVL_KB_START, press_start);
            CvlControls_SetKeyboardBit(CVL_KB_A, press_a);
        }

        if (!s_shot_2 && elapsed >= 2.0)  { s_shot_2  = true; capture_smoke_shot("01_t02s"); }
        if (!s_shot_5 && elapsed >= 5.0)  { s_shot_5  = true; capture_smoke_shot("02_t05s"); }
        if (!s_shot_10 && elapsed >= 10.0){ s_shot_10 = true; capture_smoke_shot("03_t10s"); }
        if (!s_shot_15 && elapsed >= 15.0){ s_shot_15 = true; capture_smoke_shot("04_t15s"); }
        if (!s_shot_22 && elapsed >= 22.0){ s_shot_22 = true; capture_smoke_shot("05_t22s"); }

        if (g_smoke_seconds >= 28) {
            if (!s_ovl_toggled_on && elapsed >= 25.0) {
                s_ovl_toggled_on = true;
                CvlOverlay_SetOpen(true);
            }
            if (!s_shot_26_ovl && elapsed >= 26.2) {
                s_shot_26_ovl = true;
                /* Close back after one rendered overlay tick */
                CvlOverlay_SetOpen(false);
                s_ovl_toggled_off = true;
            }
            if (s_ovl_toggled_off && !s_shot_30 && elapsed >= 30.0) {
                s_shot_30 = true;
                capture_smoke_shot("06_t30s");
            }
            if (g_smoke_seconds >= 42 && !s_shot_42 && elapsed >= 42.0) {
                s_shot_42 = true;
                capture_smoke_shot("07_t42s");
            }
        }

        if (g_test_savestate) {
            static bool s_ss_save_req = false;
            static bool s_ss_load_req = false;
            static double s_ss_ts = 0.0;
            if (!s_ss_save_req && elapsed >= 18.0) {
                s_ss_save_req = true;
                CvlSaveState_RequestSave();
            }
            if (s_ss_save_req && !g_ss_saved && CvlSaveState_HasSaved()) {
                g_ss_saved = true;
                s_ss_ts = elapsed;
                fprintf(stderr, "[SmokeSS] Save ok=1\n");
            }
            if (g_ss_saved && !s_ss_load_req && elapsed >= s_ss_ts + 1.5) {
                s_ss_load_req = true;
                CvlSaveState_RequestLoad();
            }
            if (CvlSaveState_HasLoaded()) g_ss_loaded = true;
        }

        const double bug_at = (g_smoke_seconds > 6) ? (static_cast<double>(g_smoke_seconds) - 1.5) : 3.0;
        if (g_test_bug_report && !g_bug_saved && elapsed >= bug_at) {
            trigger_bug_report_capture(true);
        }

        if (elapsed >= static_cast<double>(g_smoke_seconds)) {
            const uint64_t ac = CvlAudio_GetCallCount();
            const uint64_t af = CvlAudio_GetTotalFramesQueued();
            const uint32_t sr = CvlAudio_GetSampleRate();
            const double rms = CvlAudio_GetRecentRms();
            fprintf(stderr,
                    "[Smoke] Exiting cleanly after %.1fs (frames=%llu, dls=%llu, vis=%llu, audio_calls=%llu, audio_frames=%llu, sample_rate=%u, rms=%.1f, avg_hz=%.1f, api=%s)\n",
                    elapsed,
                    static_cast<unsigned long long>(CvlRenderer_GetFrameCount()),
                    static_cast<unsigned long long>(CvlRenderer_GetDlCount()),
                    static_cast<unsigned long long>(g_vi_count.load()),
                    static_cast<unsigned long long>(ac),
                    static_cast<unsigned long long>(af),
                    static_cast<unsigned>(sr),
                    rms,
                    elapsed > 0.0 ? (static_cast<double>(af) / elapsed) : 0.0,
                    CvlRenderer_GetChosenApiName());
            ultramodern::quit();
        }
    }
}

static void cvl_vi_callback(void) {
    g_vi_count.fetch_add(1);
}

static void cvl_gfx_init_callback(void) {}

static void cvl_error_message_box(const char *msg);

static std::string cvl_get_game_thread_name(const OSThread *t) {
    if (!t) return "N64Thread";
    char buf[16]{};
    snprintf(buf, sizeof(buf), "N64_%d", t->id);
    return std::string(buf);
}
} // namespace

extern "C" void cvl_log_fatal_error(const char *tag, const char *msg) {
    std::lock_guard<std::mutex> lock(g_fatal_log_mutex);
    const char *safe_tag = (tag && tag[0]) ? tag : "Error";
    const char *safe_msg = (msg && msg[0]) ? msg : "(null)";
    fprintf(stderr, "[%s] %s\n", safe_tag, safe_msg);
    fflush(stderr);

    const std::string candidates[2] = {
        g_exe_dir + "/error.log",
        g_userdata_dir + "/error.log"
    };
    for (int i = 0; i < 2; i++) {
        if (i == 1 && candidates[1] == candidates[0]) continue;
        FILE *f = fopen(candidates[i].c_str(), "ab");
        if (f) {
            fprintf(f, "[%s] %s\n", safe_tag, safe_msg);
            fclose(f);
        }
    }
}

namespace {
static void cvl_error_message_box(const char *msg) {
    cvl_log_fatal_error("Fatal/Error", msg);
}

#ifdef _WIN32
static LONG CALLBACK cvl_vectored_crash_handler(EXCEPTION_POINTERS *info) {
    if (!info || !info->ExceptionRecord) return EXCEPTION_CONTINUE_SEARCH;
    const DWORD code = info->ExceptionRecord->ExceptionCode;
    if (code != EXCEPTION_ACCESS_VIOLATION &&
        code != EXCEPTION_ILLEGAL_INSTRUCTION &&
        code != EXCEPTION_STACK_OVERFLOW &&
        code != EXCEPTION_INT_DIVIDE_BY_ZERO &&
        code != EXCEPTION_IN_PAGE_ERROR) {
        return EXCEPTION_CONTINUE_SEARCH;
    }

    char mod_name[MAX_PATH] = "<unknown>";
    uintptr_t offset = 0;
    void *addr = info->ExceptionRecord->ExceptionAddress;
    HMODULE mod = nullptr;
    if (addr && GetModuleHandleExA(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCSTR>(addr),
            &mod) && mod) {
        GetModuleFileNameA(mod, mod_name, MAX_PATH);
        offset = reinterpret_cast<uintptr_t>(addr) - reinterpret_cast<uintptr_t>(mod);
    }

    char buf[512]{};
    snprintf(buf, sizeof(buf),
             "Unhandled Windows exception 0x%08lX at %p (%s + 0x%llX)",
             static_cast<unsigned long>(code),
             addr,
             mod_name,
             static_cast<unsigned long long>(offset));
    cvl_log_fatal_error("VEH/Crash", buf);
    return EXCEPTION_CONTINUE_SEARCH;
}
#endif
} // namespace

int main(int argc, char **argv) {
#ifdef _WIN32
    enable_per_monitor_dpi_awareness();
    timeBeginPeriod(1);
    AddVectoredExceptionHandler(1, cvl_vectored_crash_handler);
#endif
    setvbuf(stdout, nullptr, _IONBF, 0);
    setvbuf(stderr, nullptr, _IONBF, 0);
    resolve_userdata_paths(argc > 0 ? argv[0] : nullptr);

    port_settings_default(&g_settings);
    if (!port_settings_load(g_settings_path.c_str(), &g_settings)) {
        port_settings_save(g_settings_path.c_str(), &g_settings);
    }

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--smoke-seconds") == 0 && i + 1 < argc) {
            g_smoke_seconds = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--smoke-shots-dir") == 0 && i + 1 < argc) {
            g_smoke_shots_dir = argv[++i];
        } else if (strcmp(argv[i], "--smoke-auto-input") == 0) {
            g_smoke_auto_input = true;
        } else if (strcmp(argv[i], "--test-savestate") == 0) {
            g_test_savestate = true;
            if (g_smoke_seconds <= 0) g_smoke_seconds = 12;
        } else if (strcmp(argv[i], "--test-bug-report") == 0) {
            g_test_bug_report = true;
            if (g_smoke_seconds <= 0) g_smoke_seconds = 8;
        } else if (strcmp(argv[i], "--rom") == 0 && i + 1 < argc) {
            g_cli_rom_override = argv[++i];
        }
    }

    const char *rom_path = g_cli_rom_override.empty() ? g_settings.rom_path : g_cli_rom_override.c_str();
    std::vector<uint8_t> rom_bytes;
    uint64_t rom_hash = 0;
    bool rom_loaded = (rom_path && rom_path[0]) && load_and_byteswap_rom_readonly(rom_path, rom_bytes, rom_hash);
    if (!rom_loaded && g_cli_rom_override.empty()) {
        namespace fs = std::filesystem;
        std::vector<fs::path> candidates;
        const fs::path exe_dir = resolve_exe_dir_path(argc > 0 ? argv[0] : nullptr);
        fs::path port_root = fs::path(reinterpret_cast<const char8_t *>(g_userdata_dir.c_str())).parent_path();
        if (exe_dir.filename() == "out" || exe_dir.filename() == "OUT") {
            port_root = exe_dir.parent_path();
        }
        append_drop_rom_here_candidates(exe_dir, port_root, candidates);
        const char *default_rom = port_default_rom_path();
        if (default_rom && default_rom[0] && (!rom_path || strcmp(default_rom, rom_path) != 0)) {
            candidates.emplace_back(reinterpret_cast<const char8_t *>(default_rom));
        }
        const fs::path rel_n64 = port_root / ".." / ".." / "roms" / "n64";
        static const char *const kNames[] = {
            "Castlevania - Legacy of Darkness (U) [!].v64",
            "Castlevania - Legacy of Darkness (U) [!].z64",
            "Castlevania - Legacy of Darkness (U) [!].n64",
        };
        for (const char *name : kNames) {
            candidates.push_back(rel_n64 / name);
        }
        for (const fs::path &raw_cand : candidates) {
            std::error_code ec;
            fs::path cand = fs::weakly_canonical(raw_cand, ec);
            if (ec || cand.empty()) {
                cand = raw_cand.lexically_normal();
            }
            ec.clear();
            if (!fs::exists(cand, ec) || ec) continue;
            auto u8 = cand.u8string();
            std::string s(reinterpret_cast<const char *>(u8.data()), u8.size());
            if (rom_path && s == rom_path) continue;
            if (load_and_byteswap_rom_readonly(s.c_str(), rom_bytes, rom_hash)) {
                snprintf(g_settings.rom_path, sizeof(g_settings.rom_path), "%s", s.c_str());
                port_settings_save(g_settings_path.c_str(), &g_settings);
                rom_loaded = true;
                break;
            }
        }
    }
    if (!rom_loaded) {
        fprintf(stderr,
                "[FATAL] Failed to open read-only N64 ROM (%s). Drop your retail N64 ROM (.z64/.v64/.n64) into 'drop rom here', pass --rom <path>, or launch via Golem.\n",
                (rom_path && rom_path[0]) ? rom_path : "<none>");
        return 2;
    }
    if (CvlRomIcons_LoadFromZ64Memory(rom_bytes.data(), static_cast<uint32_t>(rom_bytes.size()))) {
        fprintf(stderr, "[Port] Decoded authentic in-game item & subweapon icons from ROM.\n");
    } else {
        fprintf(stderr, "[Port] Warning: failed to decode in-game ROM icons; using fallback art.\n");
    }
    recomp::set_rom_contents(std::move(rom_bytes));

    CvlRenderer_SetVideoSettings(&g_settings.video);
    CvlRenderer_SetDataDir(g_rt64_dir.c_str());
    sync_ultramodern_gfx_config();
    CvlAudio_SetControls(g_settings.audio.master_volume, g_settings.audio.mute);
    CvlInputBridge_SetConfig(&g_settings.controls);
    CvlTwinStickCamera_SetFirstPerson(g_settings.video.first_person);
    CvlSaveState_Init(g_savestate_dir.c_str());
    CvlBugReport_Init(g_reports_dir.c_str(), g_settings_path.c_str());

    recomp::register_config_path(std::filesystem::path(reinterpret_cast<const char8_t *>(g_memcard_dir.c_str())));
    cvl_overlays_register();

    recomp::GameEntry entry{};
    entry.rom_hash = rom_hash;
    entry.internal_name = "CASTLEVANIA2";
    entry.display_name = "Castlevania - Legacy of Darkness (U) [!]";
    entry.game_id = u8"cvl";
    entry.save_type = recomp::SaveType::None;
    entry.is_enabled = true;
    entry.entrypoint_address = static_cast<gpr>(static_cast<int32_t>(0x80000400u));
    entry.entrypoint = recomp_entrypoint;
    entry.thread_create_callback = cvl_on_thread_create;
    entry.on_init_callback = cvl_on_game_init;
    recomp::register_game(entry);

    recomp::Configuration cfg{};
    cfg.argc = argc;
    cfg.argv = argv;
    cfg.project_version = recomp::Version{ 1, 0, 0, "" };
    cfg.rsp_callbacks.get_rsp_microcode = cvl_get_rsp_microcode;
    cfg.renderer_callbacks = cvl_get_renderer_callbacks();
    cfg.audio_callbacks = cvl_get_audio_callbacks();
    cfg.input_callbacks = cvl_get_input_callbacks();
    cfg.gfx_callbacks.create_gfx = cvl_create_gfx;
    cfg.gfx_callbacks.create_window = cvl_create_window;
    cfg.gfx_callbacks.update_gfx = cvl_update_gfx;
    cfg.events_callbacks.vi_callback = cvl_vi_callback;
    cfg.events_callbacks.gfx_init_callback = cvl_gfx_init_callback;
    cfg.error_handling_callbacks.message_box = cvl_error_message_box;
    cfg.threads_callbacks.get_game_thread_name = cvl_get_game_thread_name;
    cfg.message_queue_control.requeue_timer = true;
    cfg.message_queue_control.requeue_sp = true;
    cfg.message_queue_control.requeue_si = true;
    cfg.message_queue_control.requeue_dp = true;

    fprintf(stderr, "[Port] Starting Castlevania: Legacy of Darkness PC Port (Graphics=%s, Profile=%s)\n",
            g_settings.video.graphics_api, g_settings.controls.profile_name);

    try {
        recomp::start(cfg);
    } catch (const std::exception &ex) {
        cvl_log_fatal_error("Exception", ex.what());
        CvlOverlay_Shutdown();
        CvlCursor_Shutdown();
        CvlControls_Shutdown();
        CvlAudio_Shutdown();
        if (g_window) {
            SDL_DestroyWindow(g_window);
            g_window = nullptr;
        }
        SDL_Quit();
#ifdef _WIN32
        timeEndPeriod(1);
#endif
        return 1;
    } catch (...) {
        cvl_log_fatal_error("Exception", "Unknown C++ exception inside recomp::start");
        CvlOverlay_Shutdown();
        CvlCursor_Shutdown();
        CvlControls_Shutdown();
        CvlAudio_Shutdown();
        if (g_window) {
            SDL_DestroyWindow(g_window);
            g_window = nullptr;
        }
        SDL_Quit();
#ifdef _WIN32
        timeEndPeriod(1);
#endif
        return 1;
    }

    CvlOverlay_Shutdown();
    CvlCursor_Shutdown();
    CvlControls_Shutdown();
    CvlAudio_Shutdown();
    if (g_window) {
        SDL_DestroyWindow(g_window);
        g_window = nullptr;
    }
    SDL_Quit();
#ifdef _WIN32
    timeEndPeriod(1);
#endif

    if (g_reset_requested.load() && g_smoke_seconds <= 0) {
#ifdef _WIN32
        wchar_t exe_path[MAX_PATH] = {};
        if (GetModuleFileNameW(nullptr, exe_path, MAX_PATH) > 0) {
            STARTUPINFOW si{};
            PROCESS_INFORMATION pi{};
            si.cb = sizeof(si);
            std::wstring cmd_copy = GetCommandLineW();
            if (CreateProcessW(exe_path, cmd_copy.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
                WaitForSingleObject(pi.hProcess, INFINITE);
                DWORD exit_code = 0;
                GetExitCodeProcess(pi.hProcess, &exit_code);
                CloseHandle(pi.hThread);
                CloseHandle(pi.hProcess);
                return static_cast<int>(exit_code);
            }
        }
#else
        execvp(argv[0], argv);
#endif
    }

    if (g_smoke_seconds > 0) {
        const bool ok_frames = CvlRenderer_GetFrameCount() > 0;
        const bool ok_dls = CvlRenderer_GetDlCount() > 0;
        const bool ok_audio = CvlAudio_GetCallCount() > 0 && CvlAudio_GetRecentRms() > 1.0;
        const bool ok_ss = !g_test_savestate || (g_ss_saved && g_ss_loaded);
        const bool ok_bug = !g_test_bug_report || g_bug_saved;
        if (!ok_frames || !ok_dls || !ok_audio || !ok_ss || !ok_bug) {
            fprintf(stderr,
                    "[Smoke] CHECK SUMMARY: frames=%llu dls=%llu audio_calls=%llu rms=%.1f ss=%d/%d bug=%d\n",
                    static_cast<unsigned long long>(CvlRenderer_GetFrameCount()),
                    static_cast<unsigned long long>(CvlRenderer_GetDlCount()),
                    static_cast<unsigned long long>(CvlAudio_GetCallCount()),
                    CvlAudio_GetRecentRms(),
                    g_ss_saved ? 1 : 0, g_ss_loaded ? 1 : 0, g_bug_saved ? 1 : 0);
            return 3;
        }
        fprintf(stderr, "[Smoke] ALL CHECKS PASSED\n");
    }
    return 0;
}
