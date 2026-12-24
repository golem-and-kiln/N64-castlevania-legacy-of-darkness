#include "port/controls.h"
#include "port/cvl_quick_slots.h"
#include "port/menu_mouse.h"
#include "port/twin_stick_camera.h"

#include <ultramodern/input.hpp>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>

namespace {
constexpr uint32_t kRdramStart = 0x80000000u;
constexpr uint32_t kRdramSize  = 0x00800000u;
constexpr uint32_t kAddrPlayerObjPtr    = 0x801CAC1Cu;
constexpr uint32_t kAddrCameraMgrNode   = 0x801CAE2Cu;
constexpr uint32_t kCamNodeCtrlPtr      = 0x34u;
constexpr uint32_t kCtrlShakeTimer      = 0x64u;
constexpr uint32_t kPlayerStateOff      = 0x09u;

std::atomic<bool> g_rumble_allowed{true};
std::atomic<uint8_t *> g_runtime_rdram{nullptr};
std::atomic<bool> g_runtime_widescreen{true};
std::atomic<bool> g_runtime_overlay_open{false};
std::atomic<bool> g_prev_overlay_open{false};
std::mutex g_cfg_mutex;
CvlControlConfig g_active_cfg;
bool g_cfg_initialized = false;

uint8_t g_last_player_state = 0u;
int32_t g_last_shake_timer = 0;

inline bool is_valid_va(uint32_t va, uint32_t size) {
    if (va < kRdramStart) return false;
    const uint32_t off = va - kRdramStart;
    return off <= (kRdramSize - size);
}

inline uint8_t rdram_read_u8(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_va(va, 1u)) return 0u;
    return rdram[(va - kRdramStart) ^ 3u];
}

inline uint32_t rdram_read_u32(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_va(va, 4u)) return 0u;
    uint32_t val = 0u;
    std::memcpy(&val, &rdram[va - kRdramStart], sizeof(val));
    return val;
}

inline int32_t rdram_read_s32(const uint8_t *rdram, uint32_t va) {
    return static_cast<int32_t>(rdram_read_u32(rdram, va));
}

void update_gameplay_haptics(const uint8_t *rdram, bool ovl_open) {
    if (!g_rumble_allowed.load(std::memory_order_acquire) || ovl_open || !rdram ||
        !CvlMenuMouse_IsInGameplay(rdram)) {
        if (g_last_player_state != 0u || g_last_shake_timer > 0) {
            CvlControls_SetRumble(0, 0.0f, 0.0f, 0u);
        }
        g_last_player_state = 0u;
        g_last_shake_timer = 0;
        return;
    }

    /* Read-only damage feedback: player_obj->state (offset 0x09) enters 2 (Hit/Dead) or 3 (Damage/Knockback). */
    uint8_t cur_pstate = 0u;
    const uint32_t player_obj = rdram_read_u32(rdram, kAddrPlayerObjPtr);
    if (is_valid_va(player_obj, 0x10u)) {
        cur_pstate = rdram_read_u8(rdram, player_obj + kPlayerStateOff);
    }
    const bool hit_entered = (cur_pstate == 2u || cur_pstate == 3u) &&
                             (g_last_player_state != 2u && g_last_player_state != 3u);
    g_last_player_state = cur_pstate;

    /* Read-only camera shake feedback: cam_node->ctrl->shake_timer (ctrl + 0x64) > 0. */
    int32_t shake_timer = 0;
    const uint32_t cam_node = rdram_read_u32(rdram, kAddrCameraMgrNode);
    if (is_valid_va(cam_node, 0x40u)) {
        const uint32_t ctrl = rdram_read_u32(rdram, cam_node + kCamNodeCtrlPtr);
        if (is_valid_va(ctrl, 0x70u)) {
            shake_timer = rdram_read_s32(rdram, ctrl + kCtrlShakeTimer);
        }
    }

    if (hit_entered) {
        CvlControls_SetRumble(0, 0.75f, 0.85f, 220u);
    } else if (shake_timer > 0 && g_last_shake_timer <= 0) {
        CvlControls_SetRumble(0, 0.65f, 0.55f, 200u);
    } else if (shake_timer <= 0 && g_last_shake_timer > 0) {
        CvlControls_SetRumble(0, 0.0f, 0.0f, 0u);
    }
    g_last_shake_timer = shake_timer;
}
} // namespace

void CvlInputBridge_SetConfig(const CvlControlConfig *cfg) {
    if (cfg) {
        {
            std::lock_guard<std::mutex> lock(g_cfg_mutex);
            g_active_cfg = *cfg;
            g_cfg_initialized = true;
        }
        g_rumble_allowed.store(cfg->rumble_enabled, std::memory_order_release);
        if (!cfg->rumble_enabled) {
            CvlControls_StopAllRumble();
        }
        CvlTwinStickCamera_SetConfig(cfg);
    }
}

void CvlInputBridge_SetRuntimeState(uint8_t *rdram, bool widescreen, bool overlay_open) {
    g_runtime_rdram.store(rdram, std::memory_order_release);
    g_runtime_widescreen.store(widescreen, std::memory_order_release);
    g_runtime_overlay_open.store(overlay_open, std::memory_order_release);
    const bool prev_open = g_prev_overlay_open.exchange(overlay_open, std::memory_order_acq_rel);
    if (overlay_open && !prev_open) {
        CvlControls_StopAllRumble();
    }
}

static void bridge_poll_input(void) {
    CvlControlConfig cfg_copy{};
    {
        std::lock_guard<std::mutex> lock(g_cfg_mutex);
        if (!g_cfg_initialized) {
            CvlControls_InitDefaultConfig(&g_active_cfg);
            g_cfg_initialized = true;
        }
        cfg_copy = g_active_cfg;
    }
    CvlControls_Poll(&cfg_copy);
}

static bool bridge_get_input(int controller_num, uint16_t *buttons, float *x, float *y) {
    if (controller_num < 0 || controller_num >= CVL_MAX_PADS) {
        return false;
    }
    CvlN64Pad pad{};
    CvlControls_GetN64Pad(controller_num, &pad);
    if (pad.errnum != 0) {
        return false;
    }
    uint16_t out_btns = pad.buttons;
    float out_x = static_cast<float>(pad.stick_x) / static_cast<float>(CVL_N64_STICK_MAX);
    float out_y = static_cast<float>(pad.stick_y) / static_cast<float>(CVL_N64_STICK_MAX);

    if (controller_num == 0) {
        uint8_t *rdram = g_runtime_rdram.load(std::memory_order_acquire);
        const bool ovl_open = g_runtime_overlay_open.load(std::memory_order_acquire);
        if (ovl_open || CvlQuickSlots_IsPickerOpen() || CvlQuickSlots_IsEquipMenuOpen()) {
            update_gameplay_haptics(rdram, true);
            if (buttons) *buttons = 0;
            if (x) *x = 0.0f;
            if (y) *y = 0.0f;
            return true;
        }

        if (CvlQuickSlots_ShouldSuppressGameplayDpad()) {
            /* Strip D-Pad bits during active gameplay so D-Pad cleanly triggers
             * Quick Slots 1-4 without camera/movement side effects. */
            out_btns &= ~0x0F00u;
        }

        CvlControlConfig cfg_copy{};
        {
            std::lock_guard<std::mutex> lock(g_cfg_mutex);
            if (!g_cfg_initialized) {
                CvlControls_InitDefaultConfig(&g_active_cfg);
                g_cfg_initialized = true;
            }
            cfg_copy = g_active_cfg;
        }

        /* In 1st-person look (ctrl->mode == 2), allow Right Stick (Modern) or Mouse (MKB) to look around. */
        {
            const CvlControlProfile eff_prof = CvlControls_GetEffectiveProfile(&cfg_copy);
            if (!ovl_open &&
                (eff_prof == CVL_PROFILE_MODERN || eff_prof == CVL_PROFILE_MOUSE_KEYBOARD) &&
                CvlTwinStickCamera_IsFirstPersonLook(rdram)) {
                CvlModernInputState mi{};
                if (eff_prof == CVL_PROFILE_MOUSE_KEYBOARD) {
                    CvlControls_ConsumeModernInput(&mi);
                    if (!CvlControls_IsMenuMode() &&
                        (std::fabs(mi.mouse_dx) > 0.001f || std::fabs(mi.mouse_dy) > 0.001f)) {
                        const float sens = std::clamp(cfg_copy.mouse_sensitivity, 0.20f, 3.00f);
                        const float xs = cfg_copy.invert_look_x ? -1.0f : 1.0f;
                        const float ys = cfg_copy.invert_look_y ? -1.0f : 1.0f;
                        if (std::fabs(out_x) < 0.05f) out_x = std::clamp(xs * mi.mouse_dx * 0.045f * sens, -1.0f, 1.0f);
                        if (std::fabs(out_y) < 0.05f) out_y = std::clamp(ys * (-mi.mouse_dy) * 0.045f * sens, -1.0f, 1.0f);
                    }
                } else {
                    CvlControls_PeekModernInput(&mi);
                    if (std::fabs(mi.right_stick_x) > 0.001f || std::fabs(mi.right_stick_y) > 0.001f) {
                        const float sens = std::clamp(cfg_copy.twin_stick_sensitivity, 0.20f, 3.00f);
                        const float xs = cfg_copy.invert_look_x ? -1.0f : 1.0f;
                        const float ys = cfg_copy.invert_look_y ? -1.0f : 1.0f;
                        if (std::fabs(out_x) < 0.05f) out_x = std::clamp(xs * mi.right_stick_x * sens, -1.0f, 1.0f);
                        if (std::fabs(out_y) < 0.05f) out_y = std::clamp(ys * mi.right_stick_y * sens, -1.0f, 1.0f);
                    }
                }
            }
        }

        CvlMenuMouse_ApplyToPad(
            rdram,
            g_runtime_widescreen.load(std::memory_order_acquire),
            ovl_open,
            &out_btns,
            &out_x,
            &out_y);

        update_gameplay_haptics(rdram, ovl_open);
    }

    if (buttons) *buttons = out_btns;
    if (x) *x = out_x;
    if (y) *y = out_y;
    return true;
}

static void bridge_set_rumble(int controller_num, bool rumble) {
    if (!g_rumble_allowed.load(std::memory_order_acquire) ||
        g_runtime_overlay_open.load(std::memory_order_acquire)) {
        CvlControls_SetRumble(controller_num, 0.0f, 0.0f, 0u);
        return;
    }
    if (rumble) {
        CvlControls_SetRumble(controller_num, 0.75f, 0.75f, 500u);
    } else {
        CvlControls_SetRumble(controller_num, 0.0f, 0.0f, 0u);
    }
}

static ultramodern::input::connected_device_info_t bridge_get_connected_device_info(int controller_num) {
    ultramodern::input::connected_device_info_t info{};
    if (controller_num == 0) {
        info.connected_device = ultramodern::input::Device::Controller;
        info.connected_pak = ultramodern::input::Pak::ControllerAndRumblePak;
    } else {
        CvlN64Pad pad{};
        CvlControls_GetN64Pad(controller_num, &pad);
        if (pad.errnum == 0) {
            info.connected_device = ultramodern::input::Device::Controller;
            info.connected_pak = ultramodern::input::Pak::ControllerAndRumblePak;
        } else {
            info.connected_device = ultramodern::input::Device::None;
            info.connected_pak = ultramodern::input::Pak::None;
        }
    }
    return info;
}

ultramodern::input::callbacks_t cvl_get_input_callbacks(void) {
    ultramodern::input::callbacks_t cb{};
    cb.poll_input = bridge_poll_input;
    cb.get_input = bridge_get_input;
    cb.set_rumble = bridge_set_rumble;
    cb.get_connected_device_info = bridge_get_connected_device_info;
    return cb;
}
