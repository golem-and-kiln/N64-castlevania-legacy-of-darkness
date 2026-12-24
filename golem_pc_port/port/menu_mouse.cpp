#include "port/menu_mouse.h"
#include "port/controls.h"
#include "port/cvl_quick_slots.h"
#include "port/twin_stick_camera.h"

#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>

extern "C" float cvl_get_widescreen_x_scale(void);
extern "C" float cvl_get_hud_aspect_scale(void);

namespace {

constexpr uint32_t kRdramStart = 0x80000000u;
constexpr uint32_t kRdramSize  = 0x00800000u;

/* Core engine globals (verified against decomp/config/symbol_addrs.txt & recomp) */
constexpr uint32_t kAddrBootEntryHandle = 0x800C1520u; /* CoreBootEntry* */
constexpr uint32_t kAddrArenaStartAddr  = 0x800C1530u; /* CvlBetaObjectNode* */
constexpr uint32_t kAddrArenaEndAddr    = 0x800C153Cu; /* CvlBetaObjectNode* */
constexpr uint32_t kAddrFadeFlags       = 0x801C834Eu; /* s16 */
constexpr uint32_t kAddrFadeCur         = 0x801C8354u; /* u16 */
constexpr uint32_t kAddrFadeMax         = 0x801C8356u; /* u16 */
constexpr uint32_t kAddrGameStateFlags  = 0x801CABC8u; /* u32 */
constexpr uint32_t kAddrPlayerObj       = 0x801CAC1Cu; /* u32 */
constexpr uint32_t kAddrPlayerFig       = 0x801CAC20u; /* u32 */
constexpr uint32_t kAddrStageHudInit    = 0x801CADD0u; /* u32 */
constexpr uint32_t kAddrPauseMenuMode   = 0x801CAE0Eu; /* s16 */
constexpr uint32_t kAddrPakSlotStatus   = 0x801CAE1Cu; /* s16 (-1 = no pak/save) */
constexpr uint32_t kAddrCutsceneId      = 0x801CAE88u; /* s32 */
constexpr uint32_t kAddrCutsceneFreeze  = 0x801CAE90u; /* u32 */

constexpr uint32_t kBetaObjStride = 0x74u;
constexpr int kMaxBetaObjects     = 512;

struct MenuMouseState {
    float cur_mx = 640.0f;
    float cur_my = 360.0f;
    float last_hover_mx = -99999.0f;
    float last_hover_my = -99999.0f;
    int win_w = 1280;
    int win_h = 720;
    int accept_polls = 0;
    int back_polls = 0;
    int start_polls = 0;
    float click_mx = 640.0f;
    float click_my = 360.0f;
    int click_win_w = 1280;
    int click_win_h = 720;
    int wheel_accum = 0;
    int wheel_pulse_dir = 0;
    int wheel_pulse_polls = 0;
    bool intro_skip_requested = false;
    int intro_skip_cooldown = 0;
    uint16_t prev_raw_btns = 0u;
    uint32_t last_menu_sig = 0u;
};

std::mutex g_mm_mutex;
MenuMouseState g_mm;

inline bool is_valid_va(uint32_t va, uint32_t size) {
    if (va < kRdramStart) return false;
    const uint32_t off = va - kRdramStart;
    return off <= (kRdramSize - size);
}

inline uint8_t rdram_u8(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_va(va, 1u)) return 0u;
    return rdram[(va - kRdramStart) ^ 3u];
}

inline uint16_t rdram_u16(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_va(va, 2u)) return 0u;
    uint16_t v = 0u;
    memcpy(&v, &rdram[(va - kRdramStart) ^ 2u], sizeof(v));
    return v;
}

inline int16_t rdram_s16(const uint8_t *rdram, uint32_t va) {
    return static_cast<int16_t>(rdram_u16(rdram, va));
}

inline uint32_t rdram_u32(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_va(va, 4u)) return 0u;
    uint32_t v = 0u;
    memcpy(&v, &rdram[va - kRdramStart], sizeof(v));
    return v;
}

inline int32_t rdram_s32(const uint8_t *rdram, uint32_t va) {
    return static_cast<int32_t>(rdram_u32(rdram, va));
}

inline float rdram_f32(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_va(va, 4u)) return 0.0f;
    float v = 0.0f;
    memcpy(&v, &rdram[va - kRdramStart], sizeof(v));
    return v;
}

inline void rdram_write_u8(uint8_t *rdram, uint32_t va, uint8_t val) {
    if (!rdram || !is_valid_va(va, 1u)) return;
    rdram[(va - kRdramStart) ^ 3u] = val;
}

inline void rdram_write_u16(uint8_t *rdram, uint32_t va, uint16_t val) {
    if (!rdram || !is_valid_va(va, 2u)) return;
    memcpy(&rdram[(va - kRdramStart) ^ 2u], &val, sizeof(val));
}

inline void rdram_write_s16(uint8_t *rdram, uint32_t va, int16_t val) {
    rdram_write_u16(rdram, va, static_cast<uint16_t>(val));
}

inline void rdram_write_s32(uint8_t *rdram, uint32_t va, int32_t val) {
    if (!rdram || !is_valid_va(va, 4u)) return;
    memcpy(&rdram[va - kRdramStart], &val, sizeof(val));
}

inline void rdram_write_f32(uint8_t *rdram, uint32_t va, float val) {
    if (!rdram || !is_valid_va(va, 4u)) return;
    memcpy(&rdram[va - kRdramStart], &val, sizeof(val));
}

uint32_t find_active_obj(const uint8_t *rdram, uint16_t target_oid) {
    if (!rdram) return 0u;
    uint32_t cur = rdram_u32(rdram, kAddrArenaStartAddr);
    const uint32_t end = rdram_u32(rdram, kAddrArenaEndAddr);
    if (!is_valid_va(cur, kBetaObjStride) || !is_valid_va(end, 4u) || end <= cur) {
        return 0u;
    }
    for (int i = 0; i < kMaxBetaObjects && cur < end; i++, cur += kBetaObjStride) {
        const uint16_t kind = static_cast<uint16_t>(rdram_s16(rdram, cur + 0x00u));
        const uint16_t flags = rdram_u16(rdram, cur + 0x02u);
        if ((flags & 0xA000u) != 0u) continue;
        if ((kind & 0x7FFu) == target_oid) {
            return cur;
        }
    }
    return 0u;
}

uint32_t find_interactive_textbox(const uint8_t *rdram) {
    if (!rdram) return 0u;
    uint32_t cur = rdram_u32(rdram, kAddrArenaStartAddr);
    const uint32_t end = rdram_u32(rdram, kAddrArenaEndAddr);
    if (!is_valid_va(cur, kBetaObjStride) || !is_valid_va(end, 4u) || end <= cur) {
        return 0u;
    }
    for (int i = 0; i < kMaxBetaObjects && cur < end; i++, cur += kBetaObjStride) {
        const uint16_t kind = static_cast<uint16_t>(rdram_s16(rdram, cur + 0x00u));
        const uint16_t flags = rdram_u16(rdram, cur + 0x02u);
        if ((flags & 0xA000u) != 0u) continue;
        if ((kind & 0x7FFu) == 0x01A7u) {
            const uint32_t st = rdram_u32(rdram, cur + 0x38u);
            if (is_valid_va(st, 0x80u) && rdram_u32(rdram, st + 0x74u) != 0u) {
                return cur;
            }
        }
    }
    return 0u;
}

bool is_fade_active(const uint8_t *rdram) {
    const int16_t fade_flags = rdram_s16(rdram, kAddrFadeFlags);
    if (fade_flags == 0) return false;
    const uint16_t fade_cur = rdram_u16(rdram, kAddrFadeCur);
    const uint16_t fade_max = rdram_u16(rdram, kAddrFadeMax);
    if ((static_cast<uint16_t>(fade_flags) & 0x8000u) != 0u && fade_cur == fade_max) {
        return false;
    }
    return true;
}

bool read_module_id(const uint8_t *rdram, int32_t *out_mid) {
    if (!rdram) return false;
    const uint32_t boot = rdram_u32(rdram, kAddrBootEntryHandle);
    if (!is_valid_va(boot, 0x28u)) return false;
    const int32_t mid = rdram_s32(rdram, boot + 0x24u);
    if (out_mid) *out_mid = mid;
    return true;
}

uint8_t get_obj_top_state(const uint8_t *rdram, uint32_t obj_va) {
    if (!is_valid_va(obj_va, 0x10u)) return 0u;
    const int16_t depth = rdram_s16(rdram, obj_va + 0x0Eu);
    const int idx = (depth >= 0 && depth <= 2) ? (depth * 2 + 1) : 1;
    return rdram_u8(rdram, obj_va + static_cast<uint32_t>(idx));
}

int hit_test_textbox_rows(const uint8_t *rdram, uint32_t tb_obj, float nx, float ny, int max_rows, int first_row) {
    if (!is_valid_va(tb_obj, 0x40u)) return -1;
    const uint32_t st = rdram_u32(rdram, tb_obj + 0x38u);
    if (!is_valid_va(st, 0x80u)) return -1;
    const float sx = 160.0f + static_cast<float>(rdram_s32(rdram, st + 0x0Cu)) / 65536.0f;
    const float sy = 120.0f - static_cast<float>(rdram_s32(rdram, st + 0x10u)) / 65536.0f;
    const int lines = static_cast<int>(rdram_u8(rdram, st + 0x24u));
    const int count = (max_rows > 0) ? max_rows : lines;
    if (count <= 0 || first_row >= count) return -1;
    if (nx < (sx - 20.0f) || nx > (sx + 210.0f)) return -1;
    for (int r = first_row; r < count; r++) {
        const float y0 = sy + static_cast<float>(r) * 16.0f - 4.0f;
        const float y1 = y0 + 16.0f;
        if (ny >= y0 && ny < y1) {
            return r - first_row;
        }
    }
    return -1;
}

void write_textbox_row(uint8_t *rdram, uint32_t tb_obj, uint8_t row) {
    if (!is_valid_va(tb_obj, 0x40u)) return;
    const uint32_t st = rdram_u32(rdram, tb_obj + 0x38u);
    if (is_valid_va(st, 0x80u)) {
        rdram_write_u8(rdram, st + 0x7Au, row);
    }
}

void clear_click_latches_locked(void) {
    g_mm.accept_polls = 0;
    g_mm.back_polls = 0;
    g_mm.start_polls = 0;
    g_mm.wheel_accum = 0;
    g_mm.wheel_pulse_dir = 0;
    g_mm.wheel_pulse_polls = 0;
    g_mm.intro_skip_requested = false;
}

/* Widen the centered 4:3 backdrop quads for Data/File Select (0x194), Options (0x192),
 * and the in-game Pause parchment (0x18A / 0x060060D8) so they span widescreen viewports cleanly
 * without touching the character portrait or centered 4:3 UI elements.
 * Note: CoreObj_Math_0131 does NOT set SCENE_FLAG_HAS_LOCAL_MTX, so port_fig (obj_18A + 0x30)
 * does NOT inherit bg_fig's scale_x and must stay untouched at its authentic N64 position/scale. */
void widen_menu_bg_gradient(uint8_t *rdram, bool widescreen) {
    if (!rdram) return;
    static const uint16_t kMenuOids[2] = { 0x0194u, 0x0192u };
    const float hud_ws = widescreen ? std::max(cvl_get_hud_aspect_scale(), 1.0f) : 1.0f;
    const float sx = (hud_ws > 1.001f) ? (hud_ws * 1.04f) : 1.0f;
    for (uint16_t oid : kMenuOids) {
        const uint32_t obj = find_active_obj(rdram, oid);
        if (obj == 0u) continue;
        const uint32_t w = rdram_u32(rdram, obj + 0x38u);
        if (!is_valid_va(w, 0x04u)) continue;
        const uint32_t fig = rdram_u32(rdram, w + 0x00u);
        if (is_valid_va(fig, 0x74u) && rdram_u32(rdram, fig + 0x3Cu) == 0x06005AC0u) {
            rdram_write_f32(rdram, fig + 0x68u, sx);
        }
    }

    /* Pause screen parchment background ONLY (0x018A, fig @ +0x24, gfx 0x060060D8) */
    static uint32_t s_last_pause_bg_fig = 0u;
    static float s_last_pause_bg_sx = -1.0f;
    static int s_pause_bg_refresh_frames = 0;
    if (const uint32_t obj_18a = find_active_obj(rdram, 0x018Au); obj_18a != 0u) {
        const uint32_t bg_fig = rdram_u32(rdram, obj_18a + 0x24u);
        if (is_valid_va(bg_fig, 0x74u) && rdram_u32(rdram, bg_fig + 0x3Cu) == 0x060060D8u) {
            const float base_s = rdram_f32(rdram, bg_fig + 0x6Cu); /* untouched scale_y */
            if (std::isfinite(base_s) && base_s > 0.01f) {
                const float target_sx = base_s * sx;
                const float cur_sx = rdram_f32(rdram, bg_fig + 0x68u);
                if (bg_fig != s_last_pause_bg_fig ||
                    std::fabs(target_sx - s_last_pause_bg_sx) > 0.005f ||
                    std::fabs(cur_sx - target_sx) > 0.005f) {
                    s_last_pause_bg_fig = bg_fig;
                    s_last_pause_bg_sx = target_sx;
                    s_pause_bg_refresh_frames = 2; /* Rebuild both double-buffered matrices */
                }
                if (s_pause_bg_refresh_frames > 0) {
                    rdram_write_f32(rdram, bg_fig + 0x68u, target_sx);
                    rdram_write_u16(rdram, bg_fig + 0x02u,
                                    static_cast<uint16_t>(rdram_u16(rdram, bg_fig + 0x02u) & ~(0x2000u | 0x4000u)));
                    s_pause_bg_refresh_frames--;
                }
            }
        }
    } else {
        s_last_pause_bg_fig = 0u;
        s_last_pause_bg_sx = -1.0f;
        s_pause_bg_refresh_frames = 0;
    }
}

} // namespace

void CvlMenuMouse_Init(void) {
    CvlMenuMouse_ClearInput();
}

void CvlMenuMouse_ClearInput(void) {
    std::lock_guard<std::mutex> lock(g_mm_mutex);
    clear_click_latches_locked();
    g_mm.intro_skip_cooldown = 0;
    g_mm.prev_raw_btns = 0u;
    g_mm.last_hover_mx = -99999.0f;
    g_mm.last_hover_my = -99999.0f;
}

void CvlMenuMouse_ResetHoverBaseline(void) {
    std::lock_guard<std::mutex> lock(g_mm_mutex);
    g_mm.last_hover_mx = g_mm.cur_mx;
    g_mm.last_hover_my = g_mm.cur_my;
}

void CvlMenuMouse_OnMotion(float mx, float my, int win_w, int win_h) {
    std::lock_guard<std::mutex> lock(g_mm_mutex);
    g_mm.cur_mx = mx;
    g_mm.cur_my = my;
    if (win_w > 0) g_mm.win_w = win_w;
    if (win_h > 0) g_mm.win_h = win_h;
}

void CvlMenuMouse_OnButton(int sdl_button, bool down, float mx, float my, int win_w, int win_h) {
    std::lock_guard<std::mutex> lock(g_mm_mutex);
    g_mm.cur_mx = mx;
    g_mm.cur_my = my;
    if (win_w > 0) g_mm.win_w = win_w;
    if (win_h > 0) g_mm.win_h = win_h;
    if (!down) return;

    g_mm.click_mx = mx;
    g_mm.click_my = my;
    if (win_w > 0) g_mm.click_win_w = win_w;
    if (win_h > 0) g_mm.click_win_h = win_h;

    if (sdl_button == SDL_BUTTON_LEFT) {
        g_mm.accept_polls = 3;
    } else if (sdl_button == SDL_BUTTON_RIGHT) {
        g_mm.back_polls = 3;
    }
}

void CvlMenuMouse_OnWheel(int wheel_y) {
    if (wheel_y == 0) return;
    std::lock_guard<std::mutex> lock(g_mm_mutex);
    g_mm.wheel_accum += wheel_y;
}

void CvlMenuMouse_OnKey(int sdl_scancode, bool shift_down) {
    (void)sdl_scancode;
    (void)shift_down;
}

void CvlMenuMouse_FeedIntroKey(int sdl_scancode) {
    if (!CvlMenuMouse_IsIntroSkipScancode(sdl_scancode)) return;
    std::lock_guard<std::mutex> lock(g_mm_mutex);
    g_mm.intro_skip_requested = true;
}

bool CvlMenuMouse_IsMenuOrPauseCameraActive(const uint8_t *rdram) {
    int32_t mid = 0;
    if (!read_module_id(rdram, &mid) || mid != 3) return true;
    if (rdram_s16(rdram, kAddrPauseMenuMode) != 0) return true;
    if (find_active_obj(rdram, 0x018Au) != 0u || /* Pause / Inventory */
        find_active_obj(rdram, 0x018Bu) != 0u ||
        find_active_obj(rdram, 0x0192u) != 0u || /* Options */
        find_active_obj(rdram, 0x01A9u) != 0u || /* Submenu / Map */
        find_active_obj(rdram, 0x0015u) != 0u || /* Game Over / Continue / Save */
        find_active_obj(rdram, 0x0190u) != 0u || /* Title */
        find_active_obj(rdram, 0x0194u) != 0u || /* File Select */
        find_active_obj(rdram, 0x0196u) != 0u || /* Character Select */
        find_active_obj(rdram, 0x0189u) != 0u || /* Confirm Dialog */
        find_active_obj(rdram, 0x000Bu) != 0u) { /* Pak Manager */
        return true;
    }
    return false;
}

bool CvlMenuMouse_IsInMenu(const uint8_t *rdram) {
    int32_t mid = 0;
    if (!read_module_id(rdram, &mid) || mid <= 0) return false;
    if (mid == 6 || mid == 8 || mid == 9 || mid == 11 || mid == 12) return true;
    if (mid == 5 && find_active_obj(rdram, 0x0190u) != 0u) return true;
    if (mid == 4 && find_active_obj(rdram, 0x000Bu) != 0u) return true;
    if (mid == 3) {
        if (rdram_s16(rdram, kAddrPauseMenuMode) != 0) return true;
        if (find_active_obj(rdram, 0x018Au) != 0u ||
            find_active_obj(rdram, 0x018Bu) != 0u ||
            find_active_obj(rdram, 0x0192u) != 0u ||
            find_active_obj(rdram, 0x01A9u) != 0u ||
            find_active_obj(rdram, 0x0015u) != 0u ||
            find_interactive_textbox(rdram) != 0u) {
            return true;
        }
    }
    return false;
}

bool CvlMenuMouse_IsInIntroSkippable(const uint8_t *rdram) {
    int32_t mid = 0;
    if (!read_module_id(rdram, &mid) || mid <= 0) return false;
    if (is_fade_active(rdram)) return false;

    /* Never inject START during Boot Check (mid=4 -> Pak Manager) or mid-gameplay (mid=3). */
    if (mid == 1 || mid == 7 || mid == 10) return true;
    if (mid == 5) {
        const uint32_t title = find_active_obj(rdram, 0x0190u);
        if (title == 0u && rdram_u32(rdram, kAddrStageHudInit) != 0u) return true;
        if (title != 0u && get_obj_top_state(rdram, title) == 1u) return true;
    }
    if (mid == 6) {
        const uint32_t title = find_active_obj(rdram, 0x0190u);
        if (title != 0u && get_obj_top_state(rdram, title) == 1u) return true;
    }
    return false;
}

bool CvlMenuMouse_IsInGameplay(const uint8_t *rdram) {
    int32_t mid = 0;
    if (!read_module_id(rdram, &mid) || mid != 3) return false;
    if (CvlMenuMouse_IsInMenu(rdram)) return false;

    const uint32_t gs_flags = rdram_u32(rdram, kAddrGameStateFlags);
    if ((gs_flags & 0x10000000u) == 0u) return false;
    if ((gs_flags & 0x04000240u) != 0u) return false;
    if (rdram_s16(rdram, kAddrPauseMenuMode) != 0) return false;
    if ((rdram_u32(rdram, kAddrCutsceneFreeze) & 0x31u) != 0u) return false;
    if (rdram_s32(rdram, kAddrCutsceneId) != 0) return false;
    if (rdram_u32(rdram, kAddrStageHudInit) == 0u) return false;

    const uint32_t player_obj = rdram_u32(rdram, kAddrPlayerObj);
    const uint32_t player_fig = rdram_u32(rdram, kAddrPlayerFig);
    if (!is_valid_va(player_obj, 0x38u) || !is_valid_va(player_fig, 0x74u)) return false;
    if ((rdram_u16(rdram, player_obj + 0x02u) & 0x1000u) == 0u) return false;
    return true;
}

bool CvlMenuMouse_IsTypingMode(const uint8_t *rdram) {
    (void)rdram;
    return false;
}

void CvlMenuMouse_ApplyToPad(uint8_t *rdram,
                             bool widescreen,
                             bool overlay_open,
                             uint16_t *inout_buttons,
                             float *inout_x,
                             float *inout_y) {
    (void)inout_x;
    (void)inout_y;
    if (!rdram || overlay_open) {
        std::lock_guard<std::mutex> lock(g_mm_mutex);
        clear_click_latches_locked();
        return;
    }

    int32_t mid = 0;
    if (!read_module_id(rdram, &mid) || mid <= 0) {
        return;
    }
    if (mid != 3) {
        CvlTwinStickCamera_ClearEnemyPersistence();
    }

    widen_menu_bg_gradient(rdram, widescreen);

    const bool fade_busy = is_fade_active(rdram);
    const bool in_menu = CvlMenuMouse_IsInMenu(rdram);
    const bool in_intro = CvlMenuMouse_IsInIntroSkippable(rdram);

    float mx = 0.0f, my = 0.0f;
    float click_mx = 0.0f, click_my = 0.0f;
    int ww = 1280, wh = 720, cww = 1280, cwh = 720;
    bool moved = false;
    bool do_accept = false;
    bool do_back = false;
    bool do_start = false;
    int wheel_step = 0;

    const uint16_t raw_btns = inout_buttons ? *inout_buttons : 0u;
    const uint32_t sig = static_cast<uint32_t>(mid) ^
                         (static_cast<uint32_t>(rdram_s16(rdram, kAddrPauseMenuMode)) << 8) ^
                         (in_menu ? 0x10000u : 0u) ^
                         (in_intro ? 0x20000u : 0u);

    {
        std::lock_guard<std::mutex> lock(g_mm_mutex);

        if (sig != g_mm.last_menu_sig) {
            g_mm.last_menu_sig = sig;
            g_mm.accept_polls = 0;
            g_mm.back_polls = 0;
            g_mm.start_polls = 0;
            g_mm.wheel_accum = 0;
            g_mm.wheel_pulse_polls = 0;
        }

        if (g_mm.intro_skip_cooldown > 0) {
            g_mm.intro_skip_cooldown--;
        }

        const uint16_t rising_btns = static_cast<uint16_t>(raw_btns & static_cast<uint16_t>(~g_mm.prev_raw_btns));
        g_mm.prev_raw_btns = raw_btns;

        /* Intro / Splash / Opening Cutscene / Press Start / Attract Demo Advance */
        if (in_intro && !fade_busy) {
            const bool want_skip = (g_mm.accept_polls > 0) ||
                                   g_mm.intro_skip_requested ||
                                   (rising_btns != 0u);
            g_mm.intro_skip_requested = false;
            if (want_skip && g_mm.intro_skip_cooldown == 0) {
                g_mm.start_polls = 3;
                g_mm.intro_skip_cooldown = 18;
                g_mm.accept_polls = 0;
            }
        } else {
            g_mm.intro_skip_requested = false;
            g_mm.start_polls = 0;
        }

        if (g_mm.start_polls > 0) {
            do_start = true;
            g_mm.start_polls--;
        }

        mx = g_mm.cur_mx;
        my = g_mm.cur_my;
        ww = g_mm.win_w;
        wh = g_mm.win_h;
        click_mx = g_mm.click_mx;
        click_my = g_mm.click_my;
        cww = g_mm.click_win_w;
        cwh = g_mm.click_win_h;

        moved = (std::fabs(mx - g_mm.last_hover_mx) >= 1.0f || std::fabs(my - g_mm.last_hover_my) >= 1.0f);
        if (moved) {
            g_mm.last_hover_mx = mx;
            g_mm.last_hover_my = my;
        }

        if (in_menu && !fade_busy) {
            if (g_mm.accept_polls > 0) {
                do_accept = true;
                g_mm.accept_polls--;
            }
            if (g_mm.back_polls > 0) {
                do_back = true;
                g_mm.back_polls--;
            }
            if (g_mm.wheel_pulse_polls == 0 && g_mm.wheel_accum != 0) {
                g_mm.wheel_pulse_dir = (g_mm.wheel_accum > 0) ? 1 : -1;
                g_mm.wheel_accum -= g_mm.wheel_pulse_dir;
                g_mm.wheel_pulse_polls = 3;
            }
            if (g_mm.wheel_pulse_polls > 0) {
                wheel_step = g_mm.wheel_pulse_dir;
                g_mm.wheel_pulse_polls--;
            }
        } else if (!in_intro) {
            g_mm.accept_polls = 0;
            g_mm.back_polls = 0;
            g_mm.wheel_accum = 0;
            g_mm.wheel_pulse_polls = 0;
        }
    }

    if (do_start && inout_buttons) {
        if (mid == 1) {
            const uint32_t obj_00D = find_active_obj(rdram, 0x000Du);
            if (obj_00D != 0u) {
                const int16_t depth = rdram_s16(rdram, obj_00D + 0x0Eu);
                if (depth >= 0 && depth <= 2) {
                    const uint32_t timer_va = obj_00D + 0x08u + static_cast<uint32_t>(depth * 2);
                    if (rdram_u8(rdram, timer_va) < 0x15u) {
                        rdram_write_u8(rdram, timer_va, 0x15u);
                    }
                }
            }
        }
        *inout_buttons |= CVL_N64_START;
    }

    if (!in_menu || fade_busy || !inout_buttons) {
        return;
    }

    float nx = 160.0f, ny = 120.0f;
    CvlMenuMouse_WindowToN64(
        do_accept ? click_mx : mx,
        do_accept ? click_my : my,
        do_accept ? cww : ww,
        do_accept ? cwh : wh,
        widescreen,
        &nx,
        &ny);

    const bool check_hover = moved || do_accept;
    bool hit_valid = false;
    bool allow_blank_accept = false;

    /* 1. Title Main Menu (mid=5 or 6, oid=0x190, state=3) */
    const uint32_t obj_190 = ((mid == 5 || mid == 6)) ? find_active_obj(rdram, 0x0190u) : 0u;
    if (obj_190 != 0u && get_obj_top_state(rdram, obj_190) == 3u && rdram_s32(rdram, obj_190 + 0x60u) == 0) {
        if (check_hover && nx >= 70.0f && nx <= 250.0f) {
            int hit = -1;
            if (ny >= 126.0f && ny <= 156.0f) hit = 0;      /* GAME START */
            else if (ny >= 157.0f && ny <= 190.0f) hit = 1; /* OPTION */
            if (hit >= 0) {
                rdram_write_s32(rdram, obj_190 + 0x4Cu, hit);
                hit_valid = true;
            }
        }
    }
    /* 2. Expansion Pak Prompt (mid=12, oid=0x013) */
    else if (mid == 12) {
        const uint32_t obj_013 = find_active_obj(rdram, 0x0013u);
        if (obj_013 != 0u && get_obj_top_state(rdram, obj_013) == 3u) {
            const uint32_t tb = rdram_u32(rdram, obj_013 + 0x38u);
            const uint32_t tb_st = is_valid_va(tb, 0x40u) ? rdram_u32(rdram, tb + 0x38u) : 0u;
            const int tb_lines = is_valid_va(tb_st, 0x80u) ? static_cast<int>(rdram_u8(rdram, tb_st + 0x24u)) : 0;
            if (tb != 0u && tb_lines >= 2) {
                if (check_hover) {
                    const int hit = hit_test_textbox_rows(rdram, tb, nx, ny, 2, 0);
                    if (hit >= 0 && hit <= 1) {
                        rdram_write_s32(rdram, obj_013 + 0x3Cu, hit);
                        write_textbox_row(rdram, tb, static_cast<uint8_t>(hit));
                        hit_valid = true;
                    }
                }
            } else {
                allow_blank_accept = true;
            }
        } else {
            allow_blank_accept = true;
        }
    }
    /* 3. Options Screen (oid=0x192, shared by mid=9 and Pause -> Option) */
    else if (const uint32_t obj_192 = find_active_obj(rdram, 0x0192u); obj_192 != 0u) {
        const uint32_t w = rdram_u32(rdram, obj_192 + 0x38u);
        if (is_valid_va(w, 0x40u)) {
            const int32_t sub = rdram_s32(rdram, obj_192 + 0x3Cu);
            if (sub == 2 || sub == 3) {
                if (check_hover && nx >= 45.0f && nx <= 275.0f) {
                    int hit = -1;
                    if (ny >= 52.0f && ny <= 84.0f) hit = 0;       /* CONTROL */
                    else if (ny >= 85.0f && ny <= 116.0f) hit = 1; /* SOUND */
                    else if (ny >= 117.0f && ny <= 148.0f) hit = 2;/* DEFAULT */
                    else if (ny >= 149.0f && ny <= 185.0f) hit = 3;/* EXIT */
                    if (hit >= 0) {
                        const int16_t cur_sel = rdram_s16(rdram, w + 0x36u);
                        if (hit != cur_sel) {
                            rdram_write_s16(rdram, w + 0x36u, static_cast<int16_t>(hit));
                            if (!do_accept && sub == 2) {
                                rdram_write_s32(rdram, obj_192 + 0x3Cu, 3);
                            }
                        }
                        if (do_accept && sub == 3) {
                            rdram_write_s32(rdram, obj_192 + 0x3Cu, 2);
                        }
                        hit_valid = true;
                    }
                }
            } else if (sub == 6) {
                const uint32_t c = rdram_u32(rdram, w + 0x20u);
                if (is_valid_va(c, 0x50u) && rdram_s32(rdram, c + 0x48u) == 3) {
                    if (check_hover && nx >= 45.0f && nx <= 275.0f) {
                        int hit = -1;
                        if (ny >= 70.0f && ny <= 104.0f) hit = 0;
                        else if (ny >= 105.0f && ny <= 138.0f) hit = 1;
                        else if (ny >= 139.0f && ny <= 174.0f) hit = 2;
                        if (hit >= 0) {
                            rdram_write_s32(rdram, c + 0x40u, hit);
                            hit_valid = true;
                        }
                    }
                }
            } else if (sub == 9) {
                const uint32_t c = rdram_u32(rdram, w + 0x24u);
                if (is_valid_va(c, 0x50u)) {
                    if (check_hover && nx >= 45.0f && nx <= 275.0f) {
                        int hit = -1;
                        if (ny >= 80.0f && ny <= 122.0f) hit = 0;
                        else if (ny >= 123.0f && ny <= 165.0f) hit = 1;
                        if (hit >= 0) {
                            rdram_write_s32(rdram, c + 0x4Cu, hit);
                            hit_valid = true;
                        }
                    }
                }
            } else {
                allow_blank_accept = true;
            }
        }
    }
    /* 4. File Select / New Game / Character Select (mid=8, oid=0x194) */
    else if (mid == 8) {
        const uint32_t obj_194 = find_active_obj(rdram, 0x0194u);
        const int32_t sub_194 = (obj_194 != 0u) ? rdram_s32(rdram, obj_194 + 0x3Cu) : -1;
        if (obj_194 != 0u && (sub_194 == 2 || sub_194 == 3)) {
            const uint32_t w = rdram_u32(rdram, obj_194 + 0x38u);
            if (is_valid_va(w, 0x30u) && check_hover && nx >= 65.0f && nx <= 265.0f) {
                int hit = -1;
                if (ny >= 72.0f && ny < 106.0f) hit = 0;       /* GAME START */
                else if (ny >= 106.0f && ny < 140.0f) hit = 1; /* COPY */
                else if (ny >= 140.0f && ny < 174.0f) hit = 2; /* DELETE */
                else if (ny >= 174.0f && ny <= 208.0f) hit = 3;/* EXIT */
                if (hit >= 0) {
                    const int16_t cur_sel = rdram_s16(rdram, w + 0x2Au);
                    if (hit != cur_sel) {
                        rdram_write_s16(rdram, w + 0x2Au, static_cast<int16_t>(hit));
                        if (!do_accept && sub_194 == 2) {
                            rdram_write_s32(rdram, obj_194 + 0x3Cu, 3);
                        }
                    }
                    if (do_accept) {
                        const uint32_t hl = rdram_u32(rdram, w + 0x10u);
                        const uint32_t hl_fig = is_valid_va(hl, 0x28u) ? rdram_u32(rdram, hl + 0x24u) : 0u;
                        if (is_valid_va(hl_fig, 0x58u)) {
                            rdram_write_f32(rdram, hl_fig + 0x54u, 31.0f - static_cast<float>(hit) * 34.0f);
                        }
                        if (sub_194 == 3) {
                            rdram_write_s32(rdram, obj_194 + 0x3Cu, 2);
                        }
                    }
                    hit_valid = true;
                }
            }
        } else {
            const uint32_t obj_196 = find_active_obj(rdram, 0x0196u);
            const uint32_t obj_189 = find_active_obj(rdram, 0x0189u);
            const uint32_t tb = find_interactive_textbox(rdram);
            if (tb != 0u && obj_189 == 0u) {
                if (check_hover) {
                    const int hit = hit_test_textbox_rows(rdram, tb, nx, ny, 0, 0);
                    if (hit >= 1) {
                        write_textbox_row(rdram, tb, static_cast<uint8_t>(hit));
                        hit_valid = true;
                    }
                }
            } else if (obj_196 != 0u) {
                if (do_accept) {
                    if (nx < 75.0f) {
                        *inout_buttons |= CVL_N64_DPAD_LEFT;
                        return;
                    }
                    if (nx > 245.0f) {
                        *inout_buttons |= CVL_N64_DPAD_RIGHT;
                        return;
                    }
                    hit_valid = true;
                }
                if (wheel_step > 0) *inout_buttons |= CVL_N64_DPAD_RIGHT;
                else if (wheel_step < 0) *inout_buttons |= CVL_N64_DPAD_LEFT;
            } else if (obj_189 != 0u) {
                const uint32_t sw = rdram_u32(rdram, obj_189 + 0x38u);
                const uint32_t ctb = is_valid_va(sw, 0x80u) ? rdram_u32(rdram, sw + 0x54u) : 0u;
                if (ctb != 0u) {
                    if (check_hover) {
                        const int hit = hit_test_textbox_rows(rdram, ctb, nx, ny, 2, 0);
                        if (hit >= 0 && hit <= 1) {
                            rdram_write_u16(rdram, sw + 0x7Eu, static_cast<uint16_t>(hit));
                            write_textbox_row(rdram, ctb, static_cast<uint8_t>(hit));
                            hit_valid = true;
                        }
                    }
                } else {
                    allow_blank_accept = true;
                }
            } else {
                allow_blank_accept = true;
            }
        }
    }
    /* 5. In-Game Pause & Inventory (mid=3, oid=0x18A) */
    else if (const uint32_t obj_18A = find_active_obj(rdram, 0x018Au); obj_18A != 0u) {
        if (CvlQuickSlots_IsPickerOpen() || CvlQuickSlots_IsEquipMenuOpen()) {
            return;
        }
        const uint32_t w = rdram_u32(rdram, obj_18A + 0x34u);
        const uint8_t st = get_obj_top_state(rdram, obj_18A);
        if (is_valid_va(w, 0x64u)) {
            if (st == 4u) {
                const uint32_t tb = rdram_u32(rdram, w + 0x10u);
                if (check_hover) {
                    const int hit = hit_test_textbox_rows(rdram, tb, nx, ny, 3, 0);
                    if (hit >= 0 && hit <= 2) {
                        rdram_write_s16(rdram, w + 0x1Cu, static_cast<int16_t>(hit));
                        write_textbox_row(rdram, tb, static_cast<uint8_t>(hit));
                        hit_valid = true;
                    }
                }
            } else if (st == 10u) {
                const uint32_t tb = rdram_u32(rdram, w + 0x2Cu);
                if (check_hover) {
                    const int hit = hit_test_textbox_rows(rdram, tb, nx, ny, 2, 0);
                    if (hit >= 0 && hit <= 1) {
                        rdram_write_s16(rdram, w + 0x42u, static_cast<int16_t>(hit));
                        write_textbox_row(rdram, tb, static_cast<uint8_t>(hit));
                        hit_valid = true;
                    }
                }
            } else if (st == 14u) {
                const uint32_t tb = rdram_u32(rdram, w + 0x5Cu);
                if (check_hover) {
                    const int hit = hit_test_textbox_rows(rdram, tb, nx, ny, 3, 1);
                    if (hit >= 0 && hit <= 1) {
                        rdram_write_u16(rdram, w + 0x56u, static_cast<uint16_t>(hit));
                        write_textbox_row(rdram, tb, static_cast<uint8_t>(hit + 1));
                        hit_valid = true;
                    }
                }
            } else {
                allow_blank_accept = true;
            }
        }
    }
    /* 6. Game Over / Continue / White Jewel Save (oid=0x015) */
    else if (const uint32_t obj_015 = find_active_obj(rdram, 0x0015u); obj_015 != 0u) {
        const uint8_t st = get_obj_top_state(rdram, obj_015);
        const uint32_t tb = (st == 2u) ? rdram_u32(rdram, obj_015 + 0x34u) : find_interactive_textbox(rdram);
        if (tb != 0u && (st == 2u || st == 3u)) {
            if (check_hover) {
                const int hit = hit_test_textbox_rows(rdram, tb, nx, ny, 2, 0);
                if (hit >= 0 && hit <= 1) {
                    rdram_write_u16(rdram, obj_015 + (st == 2u ? 0x70u : 0x72u), static_cast<uint16_t>(hit));
                    write_textbox_row(rdram, tb, static_cast<uint8_t>(hit));
                    hit_valid = true;
                }
            }
        } else {
            allow_blank_accept = true;
        }
    }
    /* 7. Renon's Shop (oid=0x1A9) or any interactive 0x1A7 Dialogue Prompt */
    else if (const uint32_t tb = find_interactive_textbox(rdram); tb != 0u) {
        if (check_hover) {
            const int hit = hit_test_textbox_rows(rdram, tb, nx, ny, 0, 0);
            if (hit >= 0) {
                write_textbox_row(rdram, tb, static_cast<uint8_t>(hit));
                const uint32_t obj_1A9 = find_active_obj(rdram, 0x01A9u);
                if (obj_1A9 != 0u) {
                    const uint32_t w = rdram_u32(rdram, obj_1A9 + 0x34u);
                    if (is_valid_va(w, 0x68u)) {
                        if (rdram_u32(rdram, w + 0x20u) == tb) rdram_write_u8(rdram, w + 0x58u, static_cast<uint8_t>(hit & 1));
                        else if (rdram_u32(rdram, w + 0x38u) == tb) rdram_write_u8(rdram, w + 0x64u, static_cast<uint8_t>(hit & 1));
                    }
                }
                hit_valid = true;
            }
        }
    }
    /* 8. Universal Fallback (Pak Manager 0x00B, unmapped sub-screens) */
    else {
        allow_blank_accept = true;
    }

    if (do_accept && (hit_valid || allow_blank_accept)) {
        *inout_buttons |= CVL_N64_A;
    }
    if (do_back) {
        *inout_buttons |= CVL_N64_B;
    }
    if (wheel_step > 0) {
        *inout_buttons |= CVL_N64_DPAD_UP;
    } else if (wheel_step < 0) {
        *inout_buttons |= CVL_N64_DPAD_DOWN;
    }
}
