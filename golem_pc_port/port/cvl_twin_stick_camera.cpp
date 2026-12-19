#include "port/twin_stick_camera.h"
#include "port/boss_bar_fade.h"
#include "port/controls.h"
#include "port/hazard_rescue.h"
#include "port/hud_renderer.h"
#include "recomp.h"

extern "C" {
bool CvlQuickSlots_ShouldSuppressGameplayDpad(void);
}

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <mutex>

extern "C" {
void func_80002560(uint8_t *rdram, recomp_context *ctx);      /* CoreObj_Step_0056: find object by OID */
void func_8003E2F0(uint8_t *rdram, recomp_context *ctx);      /* GfxRender_Math_0089: world+actor raycast */
void func_8003E5D8(uint8_t *rdram, recomp_context *ctx);      /* GfxRender_Math_0090: vertical floor probe */
void core_func_801855FC(uint8_t *rdram, recomp_context *ctx); /* Camera_Step_0085: solid cam surface filter */
void func_80021860(uint8_t *rdram, recomp_context *ctx);      /* GfxModel_Step_0023: player anim step */
void func_8008FF84(uint8_t *rdram, recomp_context *ctx);      /* UiMenu_Step_0064: HUD player damage */
}

namespace {

constexpr uint32_t kRdramStart = 0x80000000u;
constexpr uint32_t kRdramSize  = 0x00800000u;

constexpr float kPi       = 3.14159265358979323846f;
constexpr float kTwoPi    = 6.28318530717958647692f;
constexpr float kS16ToRad = kTwoPi / 65536.0f;
constexpr float kRadToS16 = 65536.0f / kTwoPi;

/* Verified gGameState & Player / Camera / Target Pool RDRAM addresses */
constexpr uint32_t kAddrPad0BtnsEnabled  = 0x800F35F4u; /* u16 */
constexpr uint32_t kAddrPad0BtnsPressed  = 0x800F35F8u; /* u16 */
constexpr uint32_t kAddrPad0ButtonsHeld  = 0x801C87F6u; /* u16 */
constexpr uint32_t kAddrStageOverlayIdx  = 0x801CAB90u; /* s16 */
constexpr uint32_t kAddrGameStateFlags   = 0x801CABC8u; /* u32 */
constexpr uint32_t kAddrPlayerObjPtr     = 0x801CAC1Cu; /* u32 */
constexpr uint32_t kAddrPlayerFigPtr     = 0x801CAC20u; /* u32 */
constexpr uint32_t kAddrPlayerDataPtr    = 0x801CAC24u; /* u32 */
constexpr uint32_t kAddrPlayerMovePtr    = 0x801CAC28u; /* u32 (== player_data + 0x08) */
constexpr uint32_t kAddrPauseMenuMode    = 0x801CAE0Eu; /* s16 */
constexpr uint32_t kAddrCameraMgrNode    = 0x801CAE2Cu; /* u32 */
constexpr uint32_t kAddrCutsceneFreeze   = 0x801CAE90u; /* u32 */

constexpr uint32_t kAddrPlayerInputAngle = 0x800F3612u; /* s16: camera-relative world stick yaw */
constexpr uint32_t kAddrPlayerInputDirX  = 0x800F361Cu; /* f32: stick_dir_x (cos) */
constexpr uint32_t kAddrPlayerInputDirZ  = 0x800F3620u; /* f32: stick_dir_z (-sin) */
constexpr uint32_t kAddrPlayerInputMag   = 0x800F3624u; /* f32: stick magnitude [0..1] */
constexpr uint32_t kAddrGroundFlags      = 0x800F3890u; /* u32: & 0x10 == grounded */
constexpr uint32_t kAddrAirborneFallFlag = 0x800B3EA4u; /* gStaticData_0084: s32 fall-damage latch */
constexpr uint32_t kAddrGroundReport     = 0x800F3890u; /* gWorkMem_0124: CvlCollisionReport (half[1] @ +0xC4) */
constexpr uint32_t kAddrGroundHitObjPtr  = 0x800F3EB0u; /* gWorkMem_0140: u32 moving platform/actor ptr */
constexpr uint32_t kAddrSavedSurfType    = 0x800F3F1Cu; /* gWorkMem_0142: s16 last floor/zone surface type */
constexpr uint32_t kAddrPlayerHp         = 0x801CAB3Au; /* gGameState + 0x287A: s16 HP (max 10000) */
constexpr uint32_t kAddrGlobalDeathFlags = 0x801CAB84u; /* gGameState + 0x28C4: u32 (bit 31 = normal 0-HP death) */
constexpr uint32_t kAddrTargetPoolCount  = 0x800F9120u; /* s32 */
constexpr uint32_t kAddrTargetPoolBase   = 0x800F9124u; /* TargetEntry[N], stride 0x1C */
constexpr uint32_t kTargetEntryStride    = 0x1Cu;

/* CameraControllerData offsets */
constexpr uint32_t kCamNodeCtrlPtr       = 0x34u;
constexpr uint32_t kCtrlMode             = 0x00u; /* s32: 0=Normal 3rd-person, 2=1st-person */
constexpr uint32_t kCtrlSubMode          = 0x04u; /* s32: 0x30=Action, 0x31=Normal */
constexpr uint32_t kCtrlOwnerLink        = 0x0Cu; /* CameraOwnerLink* (offset_vec at +0x3C) */
constexpr uint32_t kCtrlEyePos           = 0x18u; /* Vec3f work->eye_pos */
constexpr uint32_t kCtrlLookPos          = 0x24u; /* Vec3f work->look_pos */
constexpr uint32_t kCtrlVelocity         = 0x48u; /* Vec3f work->velocity */
constexpr uint32_t kCtrlRigRadius        = 0xB4u; /* f32 rig.radius */
constexpr uint32_t kCtrlRigPitch         = 0xCCu; /* f32 rad */
constexpr uint32_t kCtrlRigPitchVel      = 0xD0u; /* f32 */
constexpr uint32_t kCtrlRigPitchAccel    = 0xD4u; /* f32 */
constexpr uint32_t kCtrlRigYaw           = 0xD8u; /* f32 rad */
constexpr uint32_t kCtrlRigYawVel        = 0xDCu; /* f32 */
constexpr uint32_t kCtrlRigYawAccel      = 0xE0u; /* f32 */
constexpr uint32_t kCtrlRigFlags         = 0xECu; /* u8: 0x04=pitch out, 0x08=yaw out */
constexpr uint32_t kCtrlSavedDist        = 0xF0u; /* f32 */
constexpr uint32_t kCtrlSavedPitch       = 0xF8u; /* f32 rad */
constexpr uint32_t kCtrlRecenterTarget   = 0x568u;/* f32 (-65536.0f when idle) */
constexpr uint32_t kCtrlDistMode         = 0x56Eu;/* s8: 0=Close, 1=Med, 2=Far */
constexpr uint32_t kCtrlColFlags         = 0x56Fu;/* u8 status_flags cleared by Camera_Leaf_0087 */
constexpr uint32_t kCtrlTargetPitch      = 0x57Cu;/* f32 */
constexpr uint32_t kCtrlSnapFlag         = 0x581u;/* u8 snap_flag (1 = skip 0.55f eye/look lerp) */
constexpr uint32_t kAddrFrameRate        = 0x801C82C8u; /* f32 kFloatConst_0276 (30 or 60) */

constexpr float kPitchMinRad             = -0.78f; /* ~-44.7 deg look-up (below shoulder) */
constexpr float kPitchMaxRad             = 1.05f;  /* ~+60.2 deg look-down */

std::mutex g_cfg_mutex;
CvlControlConfig g_cfg{};
bool g_cfg_init = false;
std::atomic<bool> g_overlay_open{false};
std::atomic<bool> g_relative_mouse_active{false};

/* Camera smoothing state (accessed on the recomp CPU thread) */
uint32_t g_last_ctrl_va = 0u;
int16_t g_last_stage_id = -1;
int8_t g_last_dist_mode = -1;
bool g_was_free_3p = false;
CvlTwinStickCamState g_stick_cam_state{};
float g_smooth_yaw_vel = 0.0f;
float g_smooth_pitch_vel = 0.0f;
float g_custom_pitch = 0.25f;
bool g_custom_pitch_active = false;
float g_spring_arm_dist = 0.0f;
bool g_spring_arm_valid = false;
int g_spring_collapse_frames = 0;
float g_pivot_y = 0.0f;
bool g_pivot_y_valid = false;
float g_run_cam_zoom = 0.0f;
float g_cam_duck_offset = 0.0f;
int g_manual_cam_cooldown = 0;
int g_ledge_grab_cooldown = 0;
int g_ledge_standing_jump_frames = 0;
bool g_ledge_jump_boost_pending = false;
CvlAirControlState g_air_ctrl{};
bool g_air_ctrl_active = false;
CvlBossBarFadeState g_boss_bar_fade{};
std::mutex g_boss_hud_mutex;
CvlHudBossSnapshot g_boss_hud_snap{};
uint64_t g_boss_hud_last_frame = 0u;
std::atomic<uint64_t> g_hud_frame_counter{0u};
uint32_t g_reticle_marker_va = 0u;
bool g_slide_active = false;
int g_slide_ticks = 0;
std::chrono::steady_clock::time_point g_slide_start_time{};
float g_sprint_anim_accum = 0.0f;

constexpr uint32_t kAddrCombatTargetCopy  = 0x800F3F88u; /* gWorkMem_0160 */
constexpr uint32_t kAddrActiveReticleSlot = 0x800F41B8u; /* gWorkMem_0168 */
constexpr uint32_t kAddrMapId             = 0x801CAB2Cu; /* gGameState + 0x286C: s16 map/stage ID */

struct LockOnState {
    bool active = false;
    bool slots_pinned = false;
    bool wait_for_release = false;
    bool is_boss_target = false;
    int hitstun_grace_ticks = 0;
    uint32_t target_obj = 0u;
    int32_t target_part = 0;
    float target_x = 0.0f;
    float target_y = 0.0f;
    float target_z = 0.0f;
    int switch_cooldown = 0;
    bool switch_armed = true;
};

struct DodgeState {
    bool active = false;
    CvlDodgeDirection dir = CVL_DODGE_NONE;
    int frame = 0;
    int duration = 0;
    int cooldown = 0;
    int cooldown_after = 0;
    float dir_x = 0.0f;
    float dir_z = 0.0f;
    float base_speed = 0.0f;
    float hop_vy = 0.0f;
    int16_t face_yaw = 0;
};

LockOnState g_lockon{};
DodgeState g_dodge{};
CvlHazardRescueState g_hazard_rescue{};

inline bool is_valid_va(uint32_t va, uint32_t size) {
    if (va < kRdramStart) return false;
    const uint32_t off = va - kRdramStart;
    return off <= (kRdramSize - size);
}

inline uint8_t rdram_u8(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_va(va, 1u)) return 0u;
    return rdram[(va - kRdramStart) ^ 3u];
}

inline int8_t rdram_s8(const uint8_t *rdram, uint32_t va) {
    return static_cast<int8_t>(rdram_u8(rdram, va));
}

inline uint16_t rdram_u16(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_va(va, 2u)) return 0u;
    uint16_t val = 0u;
    std::memcpy(&val, &rdram[(va - kRdramStart) ^ 2u], sizeof(val));
    return val;
}

inline int16_t rdram_s16(const uint8_t *rdram, uint32_t va) {
    return static_cast<int16_t>(rdram_u16(rdram, va));
}

inline uint32_t rdram_u32(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_va(va, 4u)) return 0u;
    uint32_t val = 0u;
    std::memcpy(&val, &rdram[va - kRdramStart], sizeof(val));
    return val;
}

inline int32_t rdram_s32(const uint8_t *rdram, uint32_t va) {
    return static_cast<int32_t>(rdram_u32(rdram, va));
}

inline float rdram_f32(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_va(va, 4u)) return 0.0f;
    float val = 0.0f;
    std::memcpy(&val, &rdram[va - kRdramStart], sizeof(val));
    return val;
}

inline void rdram_write_u8(uint8_t *rdram, uint32_t va, uint8_t val) {
    if (!rdram || !is_valid_va(va, 1u)) return;
    rdram[(va - kRdramStart) ^ 3u] = val;
}

inline void rdram_write_u16(uint8_t *rdram, uint32_t va, uint16_t val) {
    if (!rdram || !is_valid_va(va, 2u)) return;
    std::memcpy(&rdram[(va - kRdramStart) ^ 2u], &val, sizeof(val));
}

inline void rdram_write_s16(uint8_t *rdram, uint32_t va, int16_t val) {
    if (!rdram || !is_valid_va(va, 2u)) return;
    std::memcpy(&rdram[(va - kRdramStart) ^ 2u], &val, sizeof(val));
}

inline void rdram_write_u32(uint8_t *rdram, uint32_t va, uint32_t val) {
    if (!rdram || !is_valid_va(va, 4u)) return;
    std::memcpy(&rdram[va - kRdramStart], &val, sizeof(val));
}

inline void rdram_write_f32(uint8_t *rdram, uint32_t va, float val) {
    if (!rdram || !is_valid_va(va, 4u)) return;
    std::memcpy(&rdram[va - kRdramStart], &val, sizeof(val));
}

inline float wrap_pi(float angle) {
    while (angle > kPi) angle -= kTwoPi;
    while (angle < -kPi) angle += kTwoPi;
    return angle;
}

inline int16_t rad_to_s16(float rad) {
    return static_cast<int16_t>(static_cast<int32_t>(std::lround(rad * kRadToS16)));
}

inline float s16_to_rad(int16_t angle) {
    return static_cast<float>(angle) / kRadToS16;
}

CvlControlConfig snapshot_config(void) {
    std::lock_guard<std::mutex> lock(g_cfg_mutex);
    if (!g_cfg_init) {
        CvlControls_InitDefaultConfig(&g_cfg);
        g_cfg_init = true;
    }
    return g_cfg;
}

bool is_twin_stick_profile(CvlControlProfile prof) {
    return (prof == CVL_PROFILE_MODERN_TWIN_STICK) || (prof == CVL_PROFILE_MOUSE_KEYBOARD);
}

bool is_player_gameplay_active(const uint8_t *rdram, uint32_t player_obj, uint8_t *out_action_state) {
    if (!rdram || !is_valid_va(player_obj, 0x38u)) return false;
    if ((rdram_u16(rdram, player_obj + 0x02u) & 0x1000u) == 0u) return false;
    const uint8_t act = rdram_u8(rdram, player_obj + 0x09u);
    if (out_action_state) *out_action_state = act;
    return (act != 0u && act != 2u);
}

bool is_boss_cam_submode(int32_t sub_mode) {
    return (sub_mode >= 0x08 && sub_mode <= 0x21);
}

bool is_free_third_person_ctrl(const uint8_t *rdram, uint32_t cam_node, uint32_t *out_ctrl) {
    if (!rdram || !is_valid_va(cam_node, 0x38u)) return false;
    const uint32_t ctrl = rdram_u32(rdram, cam_node + kCamNodeCtrlPtr);
    if (!is_valid_va(ctrl, 0x588u)) return false;

    const uint32_t gs_flags = rdram_u32(rdram, kAddrGameStateFlags);
    const int16_t pause_mode = rdram_s16(rdram, kAddrPauseMenuMode);
    const uint32_t cs_freeze = rdram_u32(rdram, kAddrCutsceneFreeze);
    if ((gs_flags & 0x04000240u) != 0u || pause_mode != 0 || (cs_freeze & 0x31u) != 0u) {
        return false;
    }
    const int32_t mode = rdram_s32(rdram, ctrl + kCtrlMode);
    const int32_t sub_mode = rdram_s32(rdram, ctrl + kCtrlSubMode);
    const bool free_sub = (sub_mode == 0x30 || sub_mode == 0x31);
    const bool boss_sub = is_boss_cam_submode(sub_mode) &&
                          is_player_gameplay_active(rdram, rdram_u32(rdram, kAddrPlayerObjPtr), nullptr);
    if (mode != 0 || (!free_sub && !boss_sub)) {
        return false;
    }
    if (out_ctrl) *out_ctrl = ctrl;
    return true;
}

bool is_env_cam_override_allowed(const uint8_t *rdram) {
    if (!rdram) return false;
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg))) {
        return false;
    }
    const uint32_t gs_flags = rdram_u32(rdram, kAddrGameStateFlags);
    const int16_t pause_mode = rdram_s16(rdram, kAddrPauseMenuMode);
    const uint32_t cs_freeze = rdram_u32(rdram, kAddrCutsceneFreeze);
    if ((gs_flags & 0x04000240u) != 0u || pause_mode != 0 || (cs_freeze & 0x31u) != 0u) {
        return false;
    }
    const uint32_t cam_node = rdram_u32(rdram, kAddrCameraMgrNode);
    if (!is_valid_va(cam_node, 0x38u)) return false;
    const uint32_t ctrl = rdram_u32(rdram, cam_node + kCamNodeCtrlPtr);
    return is_valid_va(ctrl, 0x588u);
}

void reset_camera_smoother(uint32_t ctrl_va, int16_t stage_id, int8_t dist_mode) {
    g_last_ctrl_va = ctrl_va;
    g_last_stage_id = stage_id;
    g_last_dist_mode = dist_mode;
    g_was_free_3p = false;
    g_stick_cam_state = {};
    g_smooth_yaw_vel = 0.0f;
    g_smooth_pitch_vel = 0.0f;
    g_custom_pitch_active = false;
    g_spring_arm_dist = 0.0f;
    g_spring_arm_valid = false;
    g_spring_collapse_frames = 0;
    g_pivot_y = 0.0f;
    g_pivot_y_valid = false;
    g_run_cam_zoom = 0.0f;
    g_cam_duck_offset = 0.0f;
    g_manual_cam_cooldown = 0;
    g_ledge_grab_cooldown = 0;
    g_ledge_standing_jump_frames = 0;
    g_ledge_jump_boost_pending = false;
    g_air_ctrl = {};
    g_air_ctrl_active = false;
    g_slide_active = false;
    g_slide_ticks = 0;
    g_slide_start_time = {};
    g_sprint_anim_accum = 0.0f;
}

bool cam_surface_is_solid(uint8_t *rdram, const recomp_context &saved_ctx, int32_t sub_sp,
                          uint32_t surf_a, uint32_t surf_b) {
    if (surf_a == 0u) return false;
    recomp_context sub = saved_ctx;
    sub.r29 = sub_sp;
    sub.r4 = static_cast<int32_t>(surf_a);
    sub.r5 = static_cast<int32_t>(surf_b);
    core_func_801855FC(rdram, &sub);
    return sub.r2 != 0;
}

bool cam_probe_floor_y(uint8_t *rdram, const recomp_context &saved_ctx, int32_t sub_sp,
                       uint32_t buf_va, uint32_t vec_va,
                       float x, float probe_y, float z, float *out_floor_y) {
    rdram_write_f32(rdram, vec_va + 0x00u, x);
    rdram_write_f32(rdram, vec_va + 0x04u, probe_y);
    rdram_write_f32(rdram, vec_va + 0x08u, z);

    recomp_context sub = saved_ctx;
    sub.r29 = sub_sp;
    sub.r4 = static_cast<int32_t>(vec_va);
    sub.r5 = static_cast<int32_t>(buf_va);
    func_8003E5D8(rdram, &sub);

    const uint32_t flags = rdram_u32(rdram, buf_va + 0x00u);
    bool found = false;
    float best_y = -1e9f;

    if ((flags & 0x8000u) != 0u) {
        const uint32_t surf_a = rdram_u32(rdram, buf_va + 0x04u);
        const uint32_t surf_b = rdram_u32(rdram, buf_va + 0x10u);
        const float hit_y = rdram_f32(rdram, buf_va + 0x44u);
        if (std::isfinite(hit_y) && hit_y <= probe_y + 2.0f &&
            cam_surface_is_solid(rdram, saved_ctx, sub_sp, surf_a, surf_b)) {
            best_y = hit_y;
            found = true;
        }
    }
    if ((flags & 0x0800u) != 0u) {
        const uint32_t surf_a = rdram_u32(rdram, buf_va + 0x64u);
        const uint32_t surf_b = rdram_u32(rdram, buf_va + 0x70u);
        const float hit_y = rdram_f32(rdram, buf_va + 0xA4u);
        if (std::isfinite(hit_y) && hit_y <= probe_y + 2.0f &&
            cam_surface_is_solid(rdram, saved_ctx, sub_sp, surf_a, surf_b)) {
            if (!found || hit_y > best_y) {
                best_y = hit_y;
                found = true;
            }
        }
    }

    if (found && out_floor_y) {
        *out_floor_y = best_y;
    }
    return found;
}

bool cam_raycast_closest_solid(uint8_t *rdram, const recomp_context &saved_ctx, int32_t sub_sp,
                               uint32_t buf_va, uint32_t start_va, uint32_t delta_va,
                               float sx, float sy, float sz,
                               float ex, float ey, float ez, float *out_hit_dist,
                               float min_hit_dist = 0.05f) {
    const float dx = ex - sx;
    const float dy = ey - sy;
    const float dz = ez - sz;
    const float ray_len = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (ray_len < 0.05f) return false;

    rdram_write_f32(rdram, start_va + 0x00u, sx);
    rdram_write_f32(rdram, start_va + 0x04u, sy);
    rdram_write_f32(rdram, start_va + 0x08u, sz);
    rdram_write_f32(rdram, delta_va + 0x00u, dx);
    rdram_write_f32(rdram, delta_va + 0x04u, dy);
    rdram_write_f32(rdram, delta_va + 0x08u, dz);

    recomp_context sub = saved_ctx;
    sub.r29 = sub_sp;
    sub.r4 = static_cast<int32_t>(start_va);
    sub.r5 = static_cast<int32_t>(delta_va);
    sub.r6 = static_cast<int32_t>(buf_va);
    sub.r7 = 7; /* floors + walls + ceilings + dynamic actor meshes (crates/pillars/doors) */
    func_8003E2F0(rdram, &sub);

    bool found = false;
    float best_dist = ray_len;
    for (uint32_t i = 0; i < 3u; i++) {
        const uint32_t pflags = rdram_u32(rdram, buf_va + i * 4u);
        if ((pflags & 0x20000000u) == 0u) continue;

        const uint32_t entry = buf_va + i * 0x60u;
        const uint32_t obj_a = rdram_u32(rdram, entry + 0x0Cu);
        const uint32_t obj_b = rdram_u32(rdram, entry + 0x18u);
        if (!cam_surface_is_solid(rdram, saved_ctx, sub_sp, obj_a, obj_b)) continue;

        const float hx = rdram_f32(rdram, entry + 0x48u);
        const float hy = rdram_f32(rdram, entry + 0x4Cu);
        const float hz = rdram_f32(rdram, entry + 0x50u);
        if (!std::isfinite(hx) || !std::isfinite(hy) || !std::isfinite(hz)) continue;

        const float vx = hx - sx;
        const float vy = hy - sy;
        const float vz = hz - sz;
        if (vx * dx + vy * dy + vz * dz <= 0.0f) continue;

        const float d = std::sqrt(vx * vx + vy * vy + vz * vz);
        if (d >= min_hit_dist && d < best_dist) {
            best_dist = d;
            found = true;
        }
    }

    if (found && out_hit_dist) {
        *out_hit_dist = best_dist;
    }
    return found;
}

bool resolve_enemy_torso(const uint8_t *rdram, uint32_t actor_obj, int32_t part_idx,
                         float *ox, float *oy, float *oz) {
    if (!rdram || !is_valid_va(actor_obj, 0x38u)) return false;
    if ((rdram_u16(rdram, actor_obj + 0x02u) & 0x1000u) == 0u) return false;

    const uint32_t actor_data = rdram_u32(rdram, actor_obj + 0x34u);
    if (!is_valid_va(actor_data, 0x08u)) return false;

    const uint32_t hurtbox = rdram_u32(rdram, actor_data + 0x04u);
    if (!is_valid_va(hurtbox, 0x88u)) return false;

    const int16_t hflags = rdram_s16(rdram, hurtbox + 0x00u);
    if ((hflags & 0x3000) == 0) return false;

    float x = 0.0f, y = 0.0f, z = 0.0f;
    if ((hflags & 0x1000) != 0) {
        if ((hflags & 0x0060) == 0) return false;
        const float x0 = rdram_f32(rdram, hurtbox + 0x70u);
        const float y0 = rdram_f32(rdram, hurtbox + 0x74u);
        const float z0 = rdram_f32(rdram, hurtbox + 0x78u);
        if ((hflags & 0x7) == 1) {
            const float x1 = rdram_f32(rdram, hurtbox + 0x7Cu);
            const float y1 = rdram_f32(rdram, hurtbox + 0x80u);
            const float z1 = rdram_f32(rdram, hurtbox + 0x84u);
            x = 0.5f * (x0 + x1);
            y = 0.5f * (y0 + y1);
            z = 0.5f * (z0 + z1);
        } else {
            x = x0; y = y0; z = z0;
        }
    } else {
        if (part_idx < 0 || part_idx >= 32) return false;
        uint32_t col = rdram_u32(rdram, hurtbox + 0x64u);
        for (int32_t i = 0; i < part_idx; i++) {
            if (!is_valid_va(col, 0x58u)) return false;
            col = rdram_u32(rdram, col + 0x34u);
        }
        if (!is_valid_va(col, 0x58u)) return false;
        const int16_t cflags = rdram_s16(rdram, col + 0x00u);
        if ((cflags & 0x0060) == 0) return false;
        const float x0 = rdram_f32(rdram, col + 0x40u);
        const float y0 = rdram_f32(rdram, col + 0x44u);
        const float z0 = rdram_f32(rdram, col + 0x48u);
        if ((cflags & 0x7) == 1) {
            const float x1 = rdram_f32(rdram, col + 0x4Cu);
            const float y1 = rdram_f32(rdram, col + 0x50u);
            const float z1 = rdram_f32(rdram, col + 0x54u);
            x = 0.5f * (x0 + x1);
            y = 0.5f * (y0 + y1);
            z = 0.5f * (z0 + z1);
        } else {
            x = x0; y = y0; z = z0;
        }
    }

    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) return false;
    if (ox) *ox = x;
    if (oy) *oy = y;
    if (oz) *oz = z;
    return true;
}

bool find_target_in_pool(const uint8_t *rdram, uint32_t actor_obj, uint32_t *out_bitmask) {
    if (!rdram || actor_obj == 0u) return false;
    const int32_t count = std::clamp(rdram_s32(rdram, kAddrTargetPoolCount), 0, 128);
    for (int32_t i = 0; i < count; i++) {
        const uint32_t entry = kAddrTargetPoolBase + static_cast<uint32_t>(i) * kTargetEntryStride;
        const uint32_t eflags = rdram_u32(rdram, entry + 0x00u);
        if ((eflags & 0x1u) == 0u) continue;
        if (rdram_u32(rdram, entry + 0x18u) == actor_obj) {
            if (out_bitmask) *out_bitmask = rdram_u32(rdram, entry + 0x04u);
            return true;
        }
    }
    return false;
}

void sync_lockon_sensor_slots(uint8_t *rdram, bool pin) {
    if (!rdram) return;
    const uint32_t player_move = rdram_u32(rdram, kAddrPlayerMovePtr);
    if (!is_valid_va(player_move, 0x280u)) {
        if (!pin) g_lockon.slots_pinned = false;
        return;
    }

    static constexpr uint32_t kSlotOffsets[4] = { 0x134u, 0x184u, 0x1D4u, 0x224u };
    if (pin && g_lockon.active && g_lockon.target_obj != 0u) {
        for (uint32_t off : kSlotOffsets) {
            const uint32_t slot = player_move + off;
            const uint32_t sflags = rdram_u32(rdram, slot + 0x00u);
            const uint32_t tflags = rdram_u32(rdram, slot + 0x20u);
            rdram_write_u32(rdram, slot + 0x00u, sflags | 0x60000000u);
            rdram_write_u32(rdram, slot + 0x20u, (tflags & ~0xE0000000u) | 0x40000000u);
            rdram_write_u32(rdram, slot + 0x28u, g_lockon.target_obj);
            rdram_write_u32(rdram, slot + 0x2Cu, static_cast<uint32_t>(g_lockon.target_part));
            rdram_write_f32(rdram, slot + 0x30u, g_lockon.target_x);
            rdram_write_f32(rdram, slot + 0x34u, g_lockon.target_y);
            rdram_write_f32(rdram, slot + 0x38u, g_lockon.target_z);
        }
        g_lockon.slots_pinned = true;
    } else if (g_lockon.slots_pinned) {
        for (uint32_t off : kSlotOffsets) {
            const uint32_t slot = player_move + off;
            const uint32_t sflags = rdram_u32(rdram, slot + 0x00u);
            rdram_write_u32(rdram, slot + 0x00u, sflags & ~0x60000000u);
        }
        g_lockon.slots_pinned = false;
    }
}

void suppress_native_auto_targets(uint8_t *rdram) {
    if (!rdram) return;
    const uint32_t player_move = rdram_u32(rdram, kAddrPlayerMovePtr);
    if (is_valid_va(player_move, 0x280u)) {
        static constexpr uint32_t kSlotOffsets[4] = { 0x134u, 0x184u, 0x1D4u, 0x224u };
        for (uint32_t off : kSlotOffsets) {
            const uint32_t slot = player_move + off;
            const uint32_t sflags = rdram_u32(rdram, slot + 0x00u);
            const uint32_t tflags = rdram_u32(rdram, slot + 0x20u);
            rdram_write_u32(rdram, slot + 0x00u, sflags & ~0x60000000u);
            rdram_write_u32(rdram, slot + 0x20u, tflags & ~0xE0000000u);
            rdram_write_u32(rdram, slot + 0x28u, 0u);
            rdram_write_u32(rdram, slot + 0x2Cu, 0u);
        }
    }
    /* Clear native combat attack-target mirror (gWorkMem_0160) so character attack scripts
     * never auto-snap onto a stale boss/enemy target when unlocked. */
    if (is_valid_va(kAddrCombatTargetCopy, 0x10u)) {
        const uint32_t cflags = rdram_u32(rdram, kAddrCombatTargetCopy + 0x00u);
        rdram_write_u32(rdram, kAddrCombatTargetCopy + 0x00u, cflags & ~0xE0000000u);
        rdram_write_u32(rdram, kAddrCombatTargetCopy + 0x04u, 0u);
        rdram_write_u32(rdram, kAddrCombatTargetCopy + 0x08u, 0u);
        rdram_write_u32(rdram, kAddrCombatTargetCopy + 0x0Cu, 0u);
    }
    /* Clear native targeting reticle slot (gWorkMem_0168) and hide marker alpha */
    if (is_valid_va(kAddrActiveReticleSlot, 0x28u)) {
        rdram_write_u32(rdram, kAddrActiveReticleSlot + 0x00u, 0u);
        rdram_write_u32(rdram, kAddrActiveReticleSlot + 0x08u, 0u);
        rdram_write_u32(rdram, kAddrActiveReticleSlot + 0x0Cu, 0u);
        rdram_write_f32(rdram, kAddrActiveReticleSlot + 0x24u, 0.0f);
    }
    if (g_reticle_marker_va != 0u && is_valid_va(g_reticle_marker_va, 0x20u)) {
        rdram_write_u8(rdram, g_reticle_marker_va + 0x1Bu, 0u);
    }
}

void clear_lockon(uint8_t *rdram) {
    g_lockon.active = false;
    g_lockon.is_boss_target = false;
    g_lockon.hitstun_grace_ticks = 0;
    g_lockon.target_obj = 0u;
    g_lockon.target_part = 0;
    g_lockon.switch_cooldown = 0;
    g_lockon.switch_armed = true;
    sync_lockon_sensor_slots(rdram, false);
    suppress_native_auto_targets(rdram);
}

bool read_actor_world_pos(const uint8_t *rdram, uint32_t actor_obj, float *ox, float *oy, float *oz) {
    if (!rdram || !is_valid_va(actor_obj, 0x38u)) return false;
    const uint32_t fig = rdram_u32(rdram, actor_obj + 0x24u);
    if (!is_valid_va(fig, 0x60u)) return false;
    const float x = rdram_f32(rdram, fig + 0x50u);
    const float y = rdram_f32(rdram, fig + 0x54u);
    const float z = rdram_f32(rdram, fig + 0x58u);
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) return false;
    if (ox) *ox = x;
    if (oy) *oy = y;
    if (oz) *oz = z;
    return true;
}

bool is_active_boss_lockon_state(uint32_t *out_boss_obj, uint32_t *out_boss_atari, bool *out_invuln_confirmed, int32_t *out_boss_hp) {
    std::lock_guard<std::mutex> lock(g_boss_hud_mutex);
    const bool active = g_boss_hud_snap.active;
    if (out_boss_obj) *out_boss_obj = g_boss_bar_fade.resolved_boss_obj_va;
    if (out_boss_atari) *out_boss_atari = g_boss_bar_fade.resolved_boss_atari_va;
    if (out_invuln_confirmed) {
        *out_invuln_confirmed = active &&
            !g_boss_bar_fade.last_vulnerable &&
            (g_boss_bar_fade.invuln_hold_sec >= CVL_BOSS_BAR_INVULN_DEBOUNCE_SEC);
    }
    if (out_boss_hp) *out_boss_hp = g_boss_hud_snap.cur_hp;
    return active;
}

bool is_target_boss_actor(const uint8_t *rdram, uint32_t actor_obj) {
    if (!rdram || !is_valid_va(actor_obj, 0x38u)) return false;
    uint32_t boss_obj = 0u, boss_atari = 0u;
    const bool boss_active = is_active_boss_lockon_state(&boss_obj, &boss_atari, nullptr, nullptr);
    if (boss_active) {
        if (boss_obj != 0u && actor_obj == boss_obj) return true;
        const uint32_t adata = rdram_u32(rdram, actor_obj + 0x34u);
        if (boss_atari != 0u && is_valid_va(adata, 8u) && rdram_u32(rdram, adata + 0x04u) == boss_atari) {
            return true;
        }
    }
    const uint16_t raw_oid = rdram_u16(rdram, actor_obj + 0x00u);
    const uint16_t oid = static_cast<uint16_t>(raw_oid & 0x0FFFu);
    if (CvlBossBarFade_IsBossOid(oid)) return true;
    /* Fallback: object type ID may live at +0x00/+0x02 depending on header packing */
    const uint16_t oid2 = static_cast<uint16_t>(rdram_u16(rdram, actor_obj + 0x02u) & 0x0FFFu);
    if (CvlBossBarFade_IsBossOid(oid2)) return true;
    return false;
}

void compute_lockon_ranges(const uint8_t *rdram, uint32_t player_move, bool boss_arena,
                           float *out_acquire, float *out_break, float *out_max_dy) {
    float ph = rdram_f32(rdram, player_move + 0x274u);
    if (!std::isfinite(ph) || ph < 5.0f || ph > 80.0f) {
        ph = 18.0f;
    }
    float acq = std::clamp(ph * 16.0f, 200.0f, 400.0f);
    float brk = std::max(acq * 2.0f, 520.0f);
    float mdy = std::clamp(ph * 6.0f, 90.0f, 220.0f);
    if (boss_arena) {
        acq = std::max(acq, 480.0f);
        brk = std::max(brk, 760.0f);
        mdy = std::max(mdy, 240.0f);
    }
    if (out_acquire) *out_acquire = acq;
    if (out_break)   *out_break = brk;
    if (out_max_dy)  *out_max_dy = mdy;
}

bool pick_first_valid_part(const uint8_t *rdram, uint32_t actor_obj, uint32_t bitmask,
                           int32_t *out_part, float *ox, float *oy, float *oz) {
    if (bitmask == 0u) {
        if (resolve_enemy_torso(rdram, actor_obj, 0, ox, oy, oz)) {
            if (out_part) *out_part = 0;
            return true;
        }
        return false;
    }
    for (int32_t p = 0; p < 32; p++) {
        if ((bitmask & (1u << p)) == 0u) continue;
        if (resolve_enemy_torso(rdram, actor_obj, p, ox, oy, oz)) {
            if (out_part) *out_part = p;
            return true;
        }
    }
    return false;
}

bool try_read_native_reticle_target(const uint8_t *rdram, uint32_t player_move, uint32_t player_obj,
                                    uint32_t *out_obj, int32_t *out_part,
                                    float *ox, float *oy, float *oz) {
    if (!rdram || !is_valid_va(player_move, 0x280u)) return false;
    static constexpr uint32_t kCandSlots[4] = { 0x134u, 0x184u, 0x1D4u, 0x224u };
    for (uint32_t off : kCandSlots) {
        const uint32_t slot = player_move + off;
        const uint32_t tflags = rdram_u32(rdram, slot + 0x20u);
        if ((tflags & 0x40000000u) == 0u) continue;
        const uint32_t cand_obj = rdram_u32(rdram, slot + 0x28u);
        const int32_t cand_part = rdram_s32(rdram, slot + 0x2Cu);
        if (cand_obj == 0u || cand_obj == player_obj) continue;
        uint32_t bitmask = 0u;
        if (!find_target_in_pool(rdram, cand_obj, &bitmask)) continue;
        float tx = 0.0f, ty = 0.0f, tz = 0.0f;
        int32_t part = cand_part;
        if (!resolve_enemy_torso(rdram, cand_obj, part, &tx, &ty, &tz)) {
            if (!pick_first_valid_part(rdram, cand_obj, bitmask, &part, &tx, &ty, &tz)) continue;
        }
        if (out_obj) *out_obj = cand_obj;
        if (out_part) *out_part = part;
        if (ox) *ox = tx;
        if (oy) *oy = ty;
        if (oz) *oz = tz;
        return true;
    }
    return false;
}

bool validate_or_update_lockon_target(uint8_t *rdram, float px, float py, float pz,
                                      float break_dist, float max_dy) {
    if (!g_lockon.active || g_lockon.target_obj == 0u) {
        clear_lockon(rdram);
        return false;
    }

    uint32_t boss_obj = 0u, boss_atari = 0u;
    bool boss_invuln_confirmed = false;
    int32_t boss_hp = 0;
    const bool boss_bar_active = is_active_boss_lockon_state(&boss_obj, &boss_atari, &boss_invuln_confirmed, &boss_hp);

    /* Boss target rules (user spec):
     *   - NEVER drop lock-on after 1 strike, brief hitstun flashes, or jump distance.
     *   - ONLY drop when the boss dies, disappears/exits, OR enters its confirmed invincible window.
     *   - On drop, clear ALL lock-on cleanly (never auto-switch to another enemy). */
    if (g_lockon.is_boss_target) {
        if (!is_valid_va(g_lockon.target_obj, 0x38u)) {
            clear_lockon(rdram);
            return false;
        }
        if (boss_bar_active && boss_hp <= 0) {
            clear_lockon(rdram);
            return false;
        }
        if (boss_bar_active && boss_invuln_confirmed) {
            clear_lockon(rdram);
            return false;
        }
        const uint16_t obj_flags = rdram_u16(rdram, g_lockon.target_obj + 0x02u);
        if ((obj_flags & 0x1000u) == 0u && !boss_bar_active) {
            clear_lockon(rdram);
            return false;
        }

        uint32_t bitmask = 0u;
        const bool in_pool = find_target_in_pool(rdram, g_lockon.target_obj, &bitmask);
        float tx = g_lockon.target_x, ty = g_lockon.target_y, tz = g_lockon.target_z;
        if (in_pool) {
            if (!resolve_enemy_torso(rdram, g_lockon.target_obj, g_lockon.target_part, &tx, &ty, &tz)) {
                int32_t new_part = g_lockon.target_part;
                if (pick_first_valid_part(rdram, g_lockon.target_obj, bitmask, &new_part, &tx, &ty, &tz)) {
                    g_lockon.target_part = new_part;
                } else {
                    read_actor_world_pos(rdram, g_lockon.target_obj, &tx, &ty, &tz);
                }
            }
        } else {
            read_actor_world_pos(rdram, g_lockon.target_obj, &tx, &ty, &tz);
        }
        g_lockon.target_x = tx;
        g_lockon.target_y = ty;
        g_lockon.target_z = tz;
        g_lockon.hitstun_grace_ticks = 0;
        return true;
    }

    /* Regular enemy target rules: tolerate brief hitstun collider blink after a strike
     * (up to ~20 ticks using live figure position), never auto-switch to another enemy. */
    uint32_t bitmask = 0u;
    const bool in_pool = find_target_in_pool(rdram, g_lockon.target_obj, &bitmask);
    float tx = g_lockon.target_x, ty = g_lockon.target_y, tz = g_lockon.target_z;
    bool got_pos = false;

    if (in_pool) {
        if (resolve_enemy_torso(rdram, g_lockon.target_obj, g_lockon.target_part, &tx, &ty, &tz)) {
            got_pos = true;
            g_lockon.hitstun_grace_ticks = 0;
        } else {
            int32_t new_part = 0;
            if (pick_first_valid_part(rdram, g_lockon.target_obj, bitmask, &new_part, &tx, &ty, &tz)) {
                g_lockon.target_part = new_part;
                got_pos = true;
                g_lockon.hitstun_grace_ticks = 0;
            }
        }
    }

    if (!got_pos) {
        const bool alive_obj = is_valid_va(g_lockon.target_obj, 0x38u) &&
                               ((rdram_u16(rdram, g_lockon.target_obj + 0x02u) & 0x1000u) != 0u);
        if (alive_obj && g_lockon.hitstun_grace_ticks < 20) {
            g_lockon.hitstun_grace_ticks++;
            read_actor_world_pos(rdram, g_lockon.target_obj, &tx, &ty, &tz);
        } else {
            clear_lockon(rdram);
            return false;
        }
    }

    const float dist_xz = std::hypot(tx - px, tz - pz);
    if (dist_xz > break_dist || std::fabs(ty - py) > max_dy * 1.4f) {
        clear_lockon(rdram);
        return false;
    }
    g_lockon.target_x = tx;
    g_lockon.target_y = ty;
    g_lockon.target_z = tz;
    return true;
}

bool acquire_lockon_target(const uint8_t *rdram, uint32_t player_obj,
                           float px, float py, float pz, float rig_yaw,
                           float acquire_dist, float max_dy,
                           int switch_side, uint32_t exclude_obj,
                           uint32_t *out_obj, int32_t *out_part,
                           float *ox, float *oy, float *oz) {
    const int32_t count = std::clamp(rdram_s32(rdram, kAddrTargetPoolCount), 0, 128);
    const float cam_fwd_x = -std::cos(rig_yaw);
    const float cam_fwd_z =  std::sin(rig_yaw);
    const float cam_right_x = -std::sin(rig_yaw);
    const float cam_right_z = -std::cos(rig_yaw);

    float cur_proj = 0.0f;
    if (switch_side != 0 && exclude_obj != 0u) {
        const float dx_c = g_lockon.target_x - px;
        const float dz_c = g_lockon.target_z - pz;
        const float len_c = std::max(1.0f, std::hypot(dx_c, dz_c));
        cur_proj = (dx_c * cam_right_x + dz_c * cam_right_z) / len_c;
    }

    bool found = false;
    float best_score = 1e9f;
    uint32_t best_obj = 0u;
    int32_t best_part = 0;
    float best_x = 0.0f, best_y = 0.0f, best_z = 0.0f;

    for (int32_t i = 0; i < count; i++) {
        const uint32_t entry = kAddrTargetPoolBase + static_cast<uint32_t>(i) * kTargetEntryStride;
        const uint32_t eflags = rdram_u32(rdram, entry + 0x00u);
        if ((eflags & 0x1u) == 0u) continue;
        const uint32_t actor_obj = rdram_u32(rdram, entry + 0x18u);
        if (actor_obj == 0u || actor_obj == player_obj || actor_obj == exclude_obj) continue;

        /* Do not allow locking onto a boss while it is in its confirmed invincible window */
        uint32_t active_boss_obj = 0u, active_boss_atari = 0u;
        bool boss_invuln = false;
        if (is_active_boss_lockon_state(&active_boss_obj, &active_boss_atari, &boss_invuln, nullptr) && boss_invuln) {
            if (is_target_boss_actor(rdram, actor_obj)) continue;
        }

        const uint32_t bitmask = rdram_u32(rdram, entry + 0x04u);
        int32_t part = 0;
        float tx = 0.0f, ty = 0.0f, tz = 0.0f;
        if (!pick_first_valid_part(rdram, actor_obj, bitmask, &part, &tx, &ty, &tz)) continue;

        const float dx = tx - px;
        const float dy = ty - py;
        const float dz = tz - pz;
        const float dist_xz = std::hypot(dx, dz);
        if (dist_xz > acquire_dist || std::fabs(dy) > max_dy) continue;

        const float inv_dist = 1.0f / std::max(dist_xz, 1.0f);
        const float dir_x = dx * inv_dist;
        const float dir_z = dz * inv_dist;
        const float dot_fwd = dir_x * cam_fwd_x + dir_z * cam_fwd_z;

        float score = 0.0f;
        if (switch_side != 0) {
            const float cand_proj = dir_x * cam_right_x + dir_z * cam_right_z;
            const float delta_side = (cand_proj - cur_proj) * static_cast<float>(switch_side);
            if (delta_side <= 0.02f || dot_fwd < -0.35f) continue;
            score = delta_side * 120.0f + dist_xz * 0.35f;
        } else {
            if (dot_fwd < 0.15f && dist_xz > acquire_dist * 0.35f) continue;
            score = dist_xz * (1.45f - 0.85f * std::max(dot_fwd, -0.5f));
        }

        if (score < best_score) {
            best_score = score;
            best_obj = actor_obj;
            best_part = part;
            best_x = tx; best_y = ty; best_z = tz;
            found = true;
        }
    }

    if (found) {
        if (out_obj) *out_obj = best_obj;
        if (out_part) *out_part = best_part;
        if (ox) *ox = best_x;
        if (oy) *oy = best_y;
        if (oz) *oz = best_z;
    }
    return found;
}

bool apply_guided_air_control(uint8_t *rdram, uint32_t actor_obj, bool is_running_jump, bool is_fall) {
    if (!rdram) return false;
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg))) {
        g_air_ctrl_active = false;
        return false;
    }
    if (g_overlay_open.load(std::memory_order_acquire) ||
        CvlControls_IsMenuMode() ||
        rdram_s16(rdram, kAddrPauseMenuMode) != 0 ||
        (rdram_u32(rdram, kAddrCutsceneFreeze) & 0x31u) != 0u) {
        return false;
    }

    const uint32_t player_obj = rdram_u32(rdram, kAddrPlayerObjPtr);
    if (player_obj == 0u || player_obj != actor_obj) {
        return false;
    }

    uint8_t action_state = 0u;
    const uint32_t player_fig  = rdram_u32(rdram, kAddrPlayerFigPtr);
    const uint32_t player_data = rdram_u32(rdram, kAddrPlayerDataPtr);
    const uint32_t player_move = rdram_u32(rdram, kAddrPlayerMovePtr);
    if (!is_player_gameplay_active(rdram, player_obj, &action_state) ||
        !is_valid_va(player_fig, 0xB8u) ||
        !is_valid_va(player_data, 0x100u) ||
        !is_valid_va(player_move, 0x2A0u)) {
        return false;
    }

    const uint8_t sub_cnt = rdram_u8(rdram, player_obj + 0x0Au);
    const uint8_t sub     = rdram_u8(rdram, player_obj + 0x0Bu);

    float fps = rdram_f32(rdram, kAddrFrameRate);
    if (!std::isfinite(fps) || fps < 15.0f || fps > 120.0f) {
        fps = 30.0f;
    }
    float walk_max = rdram_f32(rdram, player_move + 0x28Cu);
    if (!std::isfinite(walk_max) || walk_max < 0.25f || walk_max > 6.0f) {
        walk_max = 20.0f / fps;
    }
    float jog_speed = rdram_f32(rdram, player_move + 0x294u);
    if (!std::isfinite(jog_speed) || jog_speed < 0.4f || jog_speed > 10.0f) {
        jog_speed = walk_max * 2.0f;
    }
    float max_run = rdram_f32(rdram, player_move + 0x29Cu);
    if (!std::isfinite(max_run) || max_run < 0.5f || max_run > 15.0f) {
        max_run = walk_max * 2.75f;
    }

    float vx = rdram_f32(rdram, player_data + 0x34u);
    float vz = rdram_f32(rdram, player_data + 0x3Cu);
    int16_t yaw = rdram_s16(rdram, player_fig + 0x5Eu);

    const bool is_jump_entry = (action_state == 7u) && (sub_cnt <= 1u) &&
        (sub == 2u || sub == 6u || sub == 10u || sub == 14u);
    if (!g_air_ctrl_active || is_jump_entry) {
        CvlControls_InitAirJump(
            &g_air_ctrl, vx, vz, yaw, walk_max, jog_speed, max_run, is_running_jump, is_fall);
        g_air_ctrl_active = true;
    }

    CvlAirControlInput air_in{};
    air_in.stick_dir_x  = rdram_f32(rdram, kAddrPlayerInputDirX);
    air_in.stick_dir_z  = rdram_f32(rdram, kAddrPlayerInputDirZ);
    air_in.stick_mag    = rdram_f32(rdram, kAddrPlayerInputMag);
    air_in.stick_angle  = rdram_s16(rdram, kAddrPlayerInputAngle);
    air_in.walk_max     = walk_max;
    air_in.max_run      = max_run;
    air_in.fps          = fps;
    air_in.preserve_yaw = g_lockon.active || (action_state == 7u && (sub == 10u || sub == 14u));

    CvlControls_StepAirControl(&g_air_ctrl, &air_in, &vx, &vz, &yaw);

    rdram_write_f32(rdram, player_data + 0x34u, vx);
    rdram_write_f32(rdram, player_data + 0x3Cu, vz);
    rdram_write_f32(rdram, player_data + 0x40u, std::hypot(vx, vz));
    if (!air_in.preserve_yaw) {
        rdram_write_s16(rdram, player_fig + 0x5Eu, yaw);
    }
    return true;
}

struct HazardProbeCtx {
    uint8_t *rdram;
    const recomp_context *saved_ctx;
    int32_t sub_sp;
    uint32_t buf_va;
    uint32_t vec_va;
    float max_dy_up;
    float max_dy_down;
};

bool hazard_probe_safe_floor(float x, float y, float z, float *out_floor_y, void *user_ctx) {
    HazardProbeCtx *pctx = static_cast<HazardProbeCtx *>(user_ctx);
    if (!pctx || !pctx->rdram || !pctx->saved_ctx) {
        return false;
    }
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) {
        return false;
    }

    uint8_t *rdram = pctx->rdram;
    rdram_write_f32(rdram, pctx->vec_va + 0x00u, x);
    rdram_write_f32(rdram, pctx->vec_va + 0x04u, y + 12.0f);
    rdram_write_f32(rdram, pctx->vec_va + 0x08u, z);

    recomp_context sub = *pctx->saved_ctx;
    sub.r29 = pctx->sub_sp;
    sub.r4 = static_cast<int32_t>(pctx->vec_va);
    sub.r5 = static_cast<int32_t>(pctx->buf_va);
    func_8003E5D8(rdram, &sub);

    /* Reject if inside water/lava/void zone plane (half[1]) */
    const uint32_t flags1 = rdram_u32(rdram, pctx->buf_va + 0xC4u);
    if ((flags1 & 0x8000u) != 0u) {
        const uint32_t s1 = rdram_u32(rdram, pctx->buf_va + 0xC8u);
        if (is_valid_va(s1, 2u)) {
            const uint8_t ztype = static_cast<uint8_t>(rdram_u16(rdram, s1) & 0xFFu);
            if (!CvlHazardRescue_IsZoneSurfaceSafe(ztype)) {
                return false;
            }
        }
    }
    if ((flags1 & 0x0800u) != 0u) {
        const uint32_t s2 = rdram_u32(rdram, pctx->buf_va + 0x128u);
        if (is_valid_va(s2, 2u) && (rdram_u16(rdram, s2) & 0xFFu) == 0x07u) {
            return false;
        }
    }

    const uint32_t flags0 = rdram_u32(rdram, pctx->buf_va + 0x00u);
    bool found = false;
    float best_y = -1e9f;

    if ((flags0 & 0x8000u) != 0u) {
        const uint32_t surf_ptr = rdram_u32(rdram, pctx->buf_va + 0x04u);
        const float hit_y = rdram_f32(rdram, pctx->buf_va + 0x44u);
        if (is_valid_va(surf_ptr, 2u) &&
            std::isfinite(hit_y) &&
            hit_y <= y + pctx->max_dy_up &&
            hit_y >= y - pctx->max_dy_down) {
            const uint8_t stype = static_cast<uint8_t>(rdram_u16(rdram, surf_ptr) & 0xFFu);
            if (CvlHazardRescue_IsFloorSurfaceSafe(stype)) {
                best_y = hit_y;
                found = true;
            }
        }
    }
    if ((flags0 & 0x0800u) != 0u) {
        const uint32_t surf_ptr = rdram_u32(rdram, pctx->buf_va + 0x64u);
        const float sec_dist = rdram_f32(rdram, pctx->buf_va + 0x6Cu);
        const float hit_y = rdram_f32(rdram, pctx->buf_va + 0xA4u);
        if (is_valid_va(surf_ptr, 2u)) {
            const uint8_t stype = static_cast<uint8_t>(rdram_u16(rdram, surf_ptr) & 0xFFu);
            if (stype == 0x07u && sec_dist > -100.0f && !found) {
                return false;
            }
            if (std::isfinite(hit_y) &&
                hit_y <= y + pctx->max_dy_up &&
                hit_y >= y - pctx->max_dy_down &&
                CvlHazardRescue_IsFloorSurfaceSafe(stype)) {
                if (!found || hit_y > best_y) {
                    best_y = hit_y;
                    found = true;
                }
            }
        }
    }

    if (found && out_floor_y) {
        *out_floor_y = best_y;
    }
    return found;
}

void update_hazard_safe_ground(const uint8_t *rdram, uint32_t actor_obj) {
    if (!rdram) return;
    const uint32_t player_obj = rdram_u32(rdram, kAddrPlayerObjPtr);
    if (player_obj == 0u || player_obj != actor_obj || !is_valid_va(player_obj, 0x38u)) {
        return;
    }

    const int16_t stage_id = rdram_s16(rdram, kAddrStageOverlayIdx);
    const uint32_t player_fig = rdram_u32(rdram, kAddrPlayerFigPtr);
    const uint32_t player_data = rdram_u32(rdram, kAddrPlayerDataPtr);
    const uint32_t player_move = rdram_u32(rdram, kAddrPlayerMovePtr);
    if (!is_valid_va(player_fig, 0xB8u) || !is_valid_va(player_data, 0x100u) || !is_valid_va(player_move, 0x2A0u)) {
        return;
    }

    uint8_t act = 0u;
    bool eligible = is_player_gameplay_active(rdram, player_obj, &act) &&
                    (act == 1u || act == 10u) &&
                    !g_overlay_open.load(std::memory_order_acquire) &&
                    !CvlControls_IsMenuMode() &&
                    rdram_s16(rdram, kAddrPauseMenuMode) == 0 &&
                    (rdram_u32(rdram, kAddrCutsceneFreeze) & 0x31u) == 0u &&
                    (rdram_u32(rdram, player_data + 0x00u) & 0x80000000u) == 0u &&
                    (rdram_u32(rdram, kAddrGroundFlags) & 0x10u) != 0u;

    if (eligible) {
        const uint8_t floor_surf = static_cast<uint8_t>(rdram_u16(rdram, kAddrSavedSurfType) & 0xFFu);
        if (!CvlHazardRescue_IsFloorSurfaceSafe(floor_surf)) {
            eligible = false;
        }
    }
    if (eligible) {
        const uint32_t flags0 = rdram_u32(rdram, kAddrGroundReport + 0x00u);
        if ((flags0 & 0x0800u) != 0u) {
            const uint32_t s0_sec = rdram_u32(rdram, kAddrGroundReport + 0x64u);
            const float d0_sec = rdram_f32(rdram, kAddrGroundReport + 0x6Cu);
            if (is_valid_va(s0_sec, 2u) &&
                (rdram_u16(rdram, s0_sec) & 0xFFu) == 0x07u &&
                d0_sec > -100.0f) {
                eligible = false;
            }
        }
        const uint32_t flags1 = rdram_u32(rdram, kAddrGroundReport + 0xC4u);
        if (eligible && (flags1 & 0x8000u) != 0u) {
            const uint32_t s1_pri = rdram_u32(rdram, kAddrGroundReport + 0xC8u);
            if (is_valid_va(s1_pri, 2u)) {
                const uint8_t zone_surf = static_cast<uint8_t>(rdram_u16(rdram, s1_pri) & 0xFFu);
                if (!CvlHazardRescue_IsZoneSurfaceSafe(zone_surf)) {
                    eligible = false;
                }
            }
        }
        if (eligible && (flags1 & 0x0800u) != 0u) {
            const uint32_t s1_sec = rdram_u32(rdram, kAddrGroundReport + 0x128u);
            const float d1_sec = rdram_f32(rdram, kAddrGroundReport + 0x130u);
            if (is_valid_va(s1_sec, 2u) &&
                (rdram_u16(rdram, s1_sec) & 0xFFu) == 0x07u &&
                d1_sec > -100.0f) {
                eligible = false;
            }
        }
    }

    const bool is_static_floor = (rdram_u32(rdram, kAddrGroundHitObjPtr) == 0u);
    const float px = rdram_f32(rdram, player_fig + 0x50u);
    const float py = rdram_f32(rdram, player_fig + 0x54u);
    const float pz = rdram_f32(rdram, player_fig + 0x58u);
    const int16_t pyaw = rdram_s16(rdram, player_fig + 0x5Eu);

    CvlHazardRescue_TickSafePosition(
        &g_hazard_rescue, stage_id, player_obj, eligible, is_static_floor, px, py, pz, pyaw);
}

void clear_hazard_flags(uint8_t *rdram, uint32_t player_data, uint32_t player_move) {
    const uint32_t pflags = rdram_u32(rdram, player_data + 0x00u);
    rdram_write_u32(rdram, player_data + 0x00u, pflags & ~(0x80020000u | 0x3C000u));
    const uint32_t mflags = rdram_u32(rdram, player_move + 0x00u);
    rdram_write_u32(rdram, player_move + 0x00u,
                    mflags & ~(0x80000000u | 0x20000000u | 0x10000000u | 0x04000000u));
    rdram_write_u32(rdram, player_move + 0x04u, rdram_u32(rdram, player_move + 0x04u) & ~0xC0000000u);
    rdram_write_u16(rdram, player_move + 0x0Au,
                    static_cast<uint16_t>(rdram_u16(rdram, player_move + 0x0Au) & ~0x10u));
    rdram_write_u16(rdram, player_move + 0x0Cu, 0u);
    rdram_write_s16(rdram, player_move + 0xF8u, 0);
    rdram_write_u32(rdram, player_move + 0x110u, 0u);
    rdram_write_u32(rdram, kAddrAirborneFallFlag, 0u);
    rdram_write_u32(rdram, kAddrGroundReport + 0xC4u, 0u);
    rdram_write_s16(rdram, kAddrSavedSurfType, 0);
}

bool try_execute_hazard_rescue(uint8_t *rdram, recomp_context *ctx, uint32_t player_obj, bool force_intercept) {
    if (!rdram || !ctx) return false;
    const uint32_t cur_player = rdram_u32(rdram, kAddrPlayerObjPtr);
    if (cur_player == 0u || player_obj != cur_player || !is_valid_va(player_obj, 0x38u)) {
        return false;
    }
    if (rdram_s16(rdram, kAddrPauseMenuMode) != 0 ||
        (rdram_u32(rdram, kAddrCutsceneFreeze) & 0x31u) != 0u) {
        return false;
    }

    const uint32_t player_fig = rdram_u32(rdram, kAddrPlayerFigPtr);
    const uint32_t player_data = rdram_u32(rdram, kAddrPlayerDataPtr);
    const uint32_t player_move = rdram_u32(rdram, kAddrPlayerMovePtr);
    if (!is_valid_va(player_fig, 0xB8u) || !is_valid_va(player_data, 0x100u) || !is_valid_va(player_move, 0x2A0u)) {
        return false;
    }

    const uint32_t pflags = rdram_u32(rdram, player_data + 0x00u);
    const uint32_t gflags_28c4 = rdram_u32(rdram, kAddrGlobalDeathFlags);
    const int16_t cur_hp = rdram_s16(rdram, kAddrPlayerHp);
    const int16_t death_type = rdram_s16(rdram, player_move + 0xF8u);

    if (!force_intercept) {
        if (!CvlHazardRescue_ShouldInterceptDeath(pflags, gflags_28c4, cur_hp, death_type)) {
            return false;
        }
    } else {
        if ((gflags_28c4 & 0x80000000u) != 0u || cur_hp <= 0) {
            return false;
        }
    }

    if (g_hazard_rescue.rescue_cooldown > 0) {
        clear_hazard_flags(rdram, player_data, player_move);
        return true;
    }

    bool survives = false;
    const int16_t penalty = CvlHazardRescue_ComputePenaltyDamage(cur_hp, &survives);

    const recomp_context saved_ctx = *ctx;
    const uint32_t orig_sp = static_cast<uint32_t>(saved_ctx.r29);
    {
        recomp_context dmg_ctx = saved_ctx;
        if (is_valid_va(orig_sp - 0x80u, 0x80u)) {
            dmg_ctx.r29 = static_cast<int32_t>((orig_sp - 0x40u) & ~0xFu);
        }
        dmg_ctx.r4 = static_cast<gpr>(penalty);
        dmg_ctx.r5 = 0;
        func_8008FF84(rdram, &dmg_ctx);
    }
    *ctx = saved_ctx;

    if (!survives) {
        return false;
    }

    const float px = rdram_f32(rdram, player_fig + 0x50u);
    const float py = rdram_f32(rdram, player_fig + 0x54u);
    const float pz = rdram_f32(rdram, player_fig + 0x58u);
    const int16_t cur_yaw = rdram_s16(rdram, player_fig + 0x5Eu);

    CvlSafeSpot spot{};
    bool has_spot = false;
    if (is_valid_va(orig_sp - 0x340u, 0x340u)) {
        const uint32_t buf_va = (orig_sp - 0x2E0u) & ~0xFu;
        const uint32_t vec_va = buf_va + 0x260u;
        const int32_t sub_sp = static_cast<int32_t>((orig_sp - 0x320u) & ~0xFu);
        HazardProbeCtx pctx{ rdram, &saved_ctx, sub_sp, buf_va, vec_va, 14.0f, 60.0f };
        has_spot = CvlHazardRescue_SelectRespawnSpot(
            &g_hazard_rescue, px, py, pz, hazard_probe_safe_floor, &pctx, &spot);
    } else {
        has_spot = CvlHazardRescue_SelectRespawnSpot(
            &g_hazard_rescue, px, py, pz, nullptr, nullptr, &spot);
    }

    if (!has_spot || !spot.valid) {
        spot.x = px;
        spot.y = py + 12.0f;
        spot.z = pz;
        spot.yaw = cur_yaw;
        spot.valid = true;
    }

    const float ry = spot.y + 0.5f;
    rdram_write_f32(rdram, player_fig + 0x50u, spot.x);
    rdram_write_f32(rdram, player_fig + 0x54u, ry);
    rdram_write_f32(rdram, player_fig + 0x58u, spot.z);
    rdram_write_f32(rdram, player_move + 0x14u, spot.x);
    rdram_write_f32(rdram, player_move + 0x18u, ry);
    rdram_write_f32(rdram, player_move + 0x1Cu, spot.z);
    rdram_write_f32(rdram, player_move + 0x20u, spot.x);
    rdram_write_f32(rdram, player_move + 0x24u, ry);
    rdram_write_f32(rdram, player_move + 0x28u, spot.z);
    rdram_write_s16(rdram, player_fig + 0x5Eu, spot.yaw);
    rdram_write_s16(rdram, player_move + 0xDCu, spot.yaw);

    rdram_write_f32(rdram, player_data + 0x34u, 0.0f);
    rdram_write_f32(rdram, player_data + 0x38u, 0.0f);
    rdram_write_f32(rdram, player_data + 0x3Cu, 0.0f);
    rdram_write_f32(rdram, player_data + 0x40u, 0.0f);
    rdram_write_f32(rdram, player_move + 0x40u, 0.0f);
    rdram_write_f32(rdram, player_move + 0x44u, 0.0f);
    rdram_write_f32(rdram, player_move + 0x48u, 0.0f);

    clear_hazard_flags(rdram, player_data, player_move);
    rdram_write_u32(rdram, player_data + 0x00u, (rdram_u32(rdram, player_data + 0x00u) & ~0x80020000u) | 0x20000000u);
    rdram_write_s16(rdram, player_data + 0xF6u, 45);

    /* Reset player object state stack to Idle (depth=-1 before PushAndDispatchState) */
    uint8_t idle_stack[6]{};
    int16_t idle_depth = CVL_HAZARD_IDLE_STATE_DEPTH;
    CvlHazardRescue_BuildIdleStateStack(idle_stack, &idle_depth);
    rdram_write_u8(rdram, player_obj + 0x08u, idle_stack[0]);
    rdram_write_u8(rdram, player_obj + 0x09u, idle_stack[1]);
    rdram_write_u8(rdram, player_obj + 0x0Au, idle_stack[2]);
    rdram_write_u8(rdram, player_obj + 0x0Bu, idle_stack[3]);
    rdram_write_u8(rdram, player_obj + 0x0Cu, idle_stack[4]);
    rdram_write_u8(rdram, player_obj + 0x0Du, idle_stack[5]);
    rdram_write_s16(rdram, player_obj + 0x0Eu, idle_depth);

    g_pivot_y_valid = false;
    g_spring_arm_valid = false;
    g_air_ctrl_active = false;
    g_slide_active = false;
    g_slide_ticks = 0;
    g_ledge_grab_cooldown = 15;

    const uint32_t cam_node = rdram_u32(rdram, kAddrCameraMgrNode);
    if (is_valid_va(cam_node, 0x38u)) {
        const uint32_t ctrl = rdram_u32(rdram, cam_node + kCamNodeCtrlPtr);
        if (is_valid_va(ctrl, 0x588u)) {
            rdram_write_u8(rdram, ctrl + kCtrlSnapFlag, 1u);
        }
    }

    CvlControls_SetRumble(0, 0.75f, 0.85f, 220u);
    g_hazard_rescue.rescue_cooldown = CVL_HAZARD_RESCUE_COOLDOWN_TICKS;
    *ctx = saved_ctx;
    return true;
}

} // namespace

void CvlTwinStickCamera_SetConfig(const CvlControlConfig *cfg) {
    if (!cfg) return;
    std::lock_guard<std::mutex> lock(g_cfg_mutex);
    g_cfg = *cfg;
    g_cfg_init = true;
}

void CvlTwinStickCamera_SetRuntimeState(bool overlay_open, bool relative_mouse_active) {
    g_overlay_open.store(overlay_open, std::memory_order_release);
    g_relative_mouse_active.store(relative_mouse_active, std::memory_order_release);
}

bool CvlTwinStickCamera_IsFirstPersonLook(const uint8_t *rdram) {
    if (!rdram) return false;
    const uint32_t cam_node = rdram_u32(rdram, kAddrCameraMgrNode);
    if (!is_valid_va(cam_node, 0x38u)) return false;
    const uint32_t ctrl = rdram_u32(rdram, cam_node + kCamNodeCtrlPtr);
    if (!is_valid_va(ctrl, 0x588u)) return false;
    return rdram_s32(rdram, ctrl + kCtrlMode) == 2;
}

bool CvlTwinStickCamera_IsOverlayOpen(void) {
    return g_overlay_open.load(std::memory_order_acquire);
}

bool CvlTwinStickCamera_GetDodgeVisual(int *out_dir, float *out_phase) {
    if (!g_dodge.active || g_dodge.duration <= 0) return false;
    const float u = (static_cast<float>(g_dodge.frame) + 0.5f) / static_cast<float>(g_dodge.duration);
    if (out_dir) *out_dir = static_cast<int>(g_dodge.dir);
    if (out_phase) *out_phase = std::sin(std::clamp(u, 0.0f, 1.0f) * kPi);
    return true;
}

bool CvlTwinStickCamera_IsSlideInvincible(void) {
    if (!g_slide_active) return false;
    const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - g_slide_start_time).count();
    return elapsed_ms >= 0 && elapsed_ms < 100;
}

bool CvlTwinStickCamera_TryHazardRescueFromHitbox(uint8_t *rdram, void *ctx_ptr, uint32_t player_obj) {
    if (!rdram || !ctx_ptr) return false;
    return try_execute_hazard_rescue(rdram, static_cast<recomp_context *>(ctx_ptr), player_obj, true);
}

extern "C" {

int cvl_hook_camera_manual_orbit(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return 0;
    const CvlControlConfig cfg = snapshot_config();
    const CvlControlProfile prof = CvlControls_GetEffectiveProfile(&cfg);
    if (!is_twin_stick_profile(prof)) {
        clear_lockon(rdram);
        return 0;
    }

    uint32_t ctrl = 0u;
    const uint32_t cam_node = static_cast<uint32_t>(ctx->r4);
    if (!is_free_third_person_ctrl(rdram, cam_node, &ctrl)) {
        g_was_free_3p = false;
        g_stick_cam_state = {};
        g_smooth_yaw_vel = 0.0f;
        g_smooth_pitch_vel = 0.0f;
        g_spring_arm_dist = 0.0f;
        g_spring_arm_valid = false;
        g_spring_collapse_frames = 0;
        g_pivot_y = 0.0f;
        g_pivot_y_valid = false;
        g_run_cam_zoom = 0.0f;
        g_cam_duck_offset = 0.0f;
        g_manual_cam_cooldown = 0;
        clear_lockon(rdram);
        g_lockon.wait_for_release = false;
        return 0;
    }

    const int16_t stage_id = rdram_s16(rdram, kAddrStageOverlayIdx);
    const int8_t dist_mode = rdram_s8(rdram, ctrl + kCtrlDistMode);
    if (ctrl != g_last_ctrl_va || stage_id != g_last_stage_id) {
        reset_camera_smoother(ctrl, stage_id, dist_mode);
        clear_lockon(rdram);
        g_lockon.wait_for_release = false;
    }
    g_was_free_3p = true;

    const bool overlay_open = g_overlay_open.load(std::memory_order_acquire);
    const bool menu_mode = CvlControls_IsMenuMode();

    if (is_twin_stick_profile(prof)) {
        const uint32_t player_obj  = rdram_u32(rdram, kAddrPlayerObjPtr);
        const uint32_t player_fig  = rdram_u32(rdram, kAddrPlayerFigPtr);
        const uint32_t player_move = rdram_u32(rdram, kAddrPlayerMovePtr);
        uint8_t action_state = 0u;
        const bool player_ok = is_player_gameplay_active(rdram, player_obj, &action_state) &&
                               is_valid_va(player_fig, 0xB8u) &&
                               is_valid_va(player_move, 0x2A0u);

        if (!player_ok || overlay_open || menu_mode) {
            if (!player_ok) {
                clear_lockon(rdram);
                g_lockon.wait_for_release = false;
            }
        } else {
            const float px = rdram_f32(rdram, player_fig + 0x50u);
            const float py = rdram_f32(rdram, player_fig + 0x54u);
            const float pz = rdram_f32(rdram, player_fig + 0x58u);
            const float cur_rig_yaw = rdram_f32(rdram, ctrl + kCtrlRigYaw);
            const bool boss_arena = is_boss_cam_submode(rdram_s32(rdram, ctrl + kCtrlSubMode));
            float acq_dist = 240.0f, break_dist = 520.0f, max_dy = 110.0f;
            compute_lockon_ranges(rdram, player_move, boss_arena, &acq_dist, &break_dist, &max_dy);

            if (g_lockon.switch_cooldown > 0) {
                g_lockon.switch_cooldown--;
            }

            (void)CvlControls_ConsumeLockOnPressEdge();
            (void)CvlControls_ConsumeRecenterEdge();
            const bool lockon_toggle = CvlControls_ConsumeLockOnToggleEdge();

            if (lockon_toggle) {
                if (g_lockon.active) {
                    clear_lockon(rdram);
                } else {
                    uint32_t tgt_obj = 0u;
                    int32_t tgt_part = 0;
                    float tx = 0.0f, ty = 0.0f, tz = 0.0f;
                    const bool acquired = acquire_lockon_target(
                        rdram, player_obj, px, py, pz, cur_rig_yaw,
                        acq_dist, max_dy, 0, 0u,
                        &tgt_obj, &tgt_part, &tx, &ty, &tz);
                    if (acquired) {
                        g_lockon.active = true;
                        g_lockon.wait_for_release = false;
                        g_lockon.is_boss_target = is_target_boss_actor(rdram, tgt_obj);
                        g_lockon.hitstun_grace_ticks = 0;
                        g_lockon.target_obj = tgt_obj;
                        g_lockon.target_part = tgt_part;
                        g_lockon.target_x = tx;
                        g_lockon.target_y = ty;
                        g_lockon.target_z = tz;
                        g_lockon.switch_cooldown = 6;
                        g_lockon.switch_armed = false;
                        sync_lockon_sensor_slots(rdram, true);
                        CvlControls_SetRumble(0, 0.12f, 0.25f, 45u);
                    } else {
                        const int16_t p_yaw = rdram_s16(rdram, player_fig + 0x5Eu);
                        const float behind_rad = static_cast<float>(static_cast<int32_t>(p_yaw) + 32768) * kS16ToRad;
                        rdram_write_f32(rdram, ctrl + kCtrlRecenterTarget, behind_rad);
                        g_custom_pitch_active = false;
                    }
                }
            } else if (g_lockon.active) {
                validate_or_update_lockon_target(rdram, px, py, pz, break_dist, max_dy);
            }

            if (g_lockon.active) {
                sync_lockon_sensor_slots(rdram, true);
            }
        }

        if (prof == CVL_PROFILE_MOUSE_KEYBOARD) {
            g_stick_cam_state = {};
            const float x_sign = cfg.invert_look_x ? +1.0f : -1.0f;
            const float y_sign = cfg.invert_look_y ? +1.0f : -1.0f;
            CvlModernInputState mi{};
            CvlControls_ConsumeModernInput(&mi);
            if (g_lockon.active && mi.target_cycle_delta != 0 &&
                !overlay_open && !menu_mode &&
                is_player_gameplay_active(rdram, player_obj, &action_state) &&
                is_valid_va(player_fig, 0xB8u) && is_valid_va(player_move, 0x2A0u)) {
                const float px = rdram_f32(rdram, player_fig + 0x50u);
                const float py = rdram_f32(rdram, player_fig + 0x54u);
                const float pz = rdram_f32(rdram, player_fig + 0x58u);
                const float cur_rig_yaw = rdram_f32(rdram, ctrl + kCtrlRigYaw);
                const bool boss_arena = is_boss_cam_submode(rdram_s32(rdram, ctrl + kCtrlSubMode));
                float acq_dist = 240.0f, break_dist = 520.0f, max_dy = 110.0f;
                compute_lockon_ranges(rdram, player_move, boss_arena, &acq_dist, &break_dist, &max_dy);
                const int switch_side = (mi.target_cycle_delta > 0) ? +1 : -1;
                uint32_t new_obj = 0u;
                int32_t new_part = 0;
                float nx = 0.0f, ny = 0.0f, nz = 0.0f;
                if (acquire_lockon_target(rdram, player_obj, px, py, pz, cur_rig_yaw,
                                          acq_dist, max_dy, switch_side, g_lockon.target_obj,
                                          &new_obj, &new_part, &nx, &ny, &nz)) {
                    g_lockon.target_obj = new_obj;
                    g_lockon.is_boss_target = is_target_boss_actor(rdram, new_obj);
                    g_lockon.hitstun_grace_ticks = 0;
                    g_lockon.target_part = new_part;
                    g_lockon.target_x = nx;
                    g_lockon.target_y = ny;
                    g_lockon.target_z = nz;
                    g_lockon.switch_cooldown = 14;
                    sync_lockon_sensor_slots(rdram, true);
                    CvlControls_SetRumble(0, 0.08f, 0.18f, 35u);
                }
            }
            if (!overlay_open && g_relative_mouse_active.load(std::memory_order_acquire)) {
                const float sens = std::clamp(cfg.mouse_sensitivity, 0.20f, 3.00f);
                g_smooth_yaw_vel = std::clamp(x_sign * mi.mouse_dx * 0.0042f * sens, -0.65f, 0.65f);
                g_smooth_pitch_vel = std::clamp(y_sign * (-mi.mouse_dy) * 0.0032f * sens, -0.48f, 0.48f);
            } else {
                g_smooth_yaw_vel = 0.0f;
                g_smooth_pitch_vel = 0.0f;
            }
        } else {
            CvlModernInputState mi{};
            CvlControls_PeekModernInput(&mi);
            const float rx = overlay_open ? 0.0f : mi.right_stick_x;
            const float ry = overlay_open ? 0.0f : mi.right_stick_y;
            CvlControls_StepTwinStickCameraVel(
                rx, ry, cfg.twin_stick_sensitivity,
                cfg.invert_look_x, cfg.invert_look_y,
                &g_stick_cam_state,
                &g_smooth_yaw_vel, &g_smooth_pitch_vel);
        }
    }

    const bool manual_yaw = (std::fabs(g_smooth_yaw_vel) > 0.0f);
    const bool manual_pitch = (std::fabs(g_smooth_pitch_vel) > 0.0f);

    if (manual_yaw || manual_pitch) {
        g_manual_cam_cooldown = (prof == CVL_PROFILE_MOUSE_KEYBOARD) ? 90 : 24;
    } else if (g_manual_cam_cooldown > 0) {
        g_manual_cam_cooldown--;
    }

    /* Allow D-Pad Left/Right fine orbit fallback only when Quick Slots isn't owning D-Pad */
    if (!manual_yaw && !manual_pitch && !CvlQuickSlots_ShouldSuppressGameplayDpad()) {
        const uint16_t btns = rdram_u16(rdram, kAddrPad0ButtonsHeld);
        if ((btns & 0x0300u) != 0u) {
            return 0;
        }
    }

    bool auto_following_yaw = false;
    if (manual_yaw) {
        rdram_write_f32(rdram, ctrl + kCtrlRigYawVel, g_smooth_yaw_vel);
        rdram_write_f32(rdram, ctrl + kCtrlRigYawAccel, 0.0f);
        rdram_write_f32(rdram, ctrl + kCtrlRecenterTarget, -65536.0f);
        const uint8_t rf = rdram_u8(rdram, ctrl + kCtrlRigFlags);
        rdram_write_u8(rdram, ctrl + kCtrlRigFlags, static_cast<uint8_t>(rf | 0x08u));
    } else {
        rdram_write_f32(rdram, ctrl + kCtrlRigYawAccel, 0.0f);
        /* Leave rig.yaw_vel untouched while R-recenter is actively interpolating */
        const float recenter = rdram_f32(rdram, ctrl + kCtrlRecenterTarget);
        if (recenter < -1000.0f) {
            float auto_yaw_vel = 0.0f;
            if (g_manual_cam_cooldown == 0 && !g_lockon.active && !overlay_open && !menu_mode) {
                const uint32_t player_obj = rdram_u32(rdram, kAddrPlayerObjPtr);
                const uint32_t player_fig = rdram_u32(rdram, kAddrPlayerFigPtr);
                uint8_t act = 0u;
                if (is_player_gameplay_active(rdram, player_obj, &act) &&
                    is_valid_va(player_fig, 0xB8u) &&
                    (act == 10u || act == 7u || act == 5u)) {
                    CvlModernInputState mi{};
                    CvlControls_PeekModernInput(&mi);
                    const float stick_mag = std::hypot(mi.move_x, mi.move_y);
                    const int16_t p_yaw = rdram_s16(rdram, player_fig + 0x5Eu);
                    const float behind_rad = static_cast<float>(static_cast<int32_t>(p_yaw) + 32768) * kS16ToRad;
                    const float cur_rig_yaw = rdram_f32(rdram, ctrl + kCtrlRigYaw);
                    const float yaw_err = wrap_pi(behind_rad - cur_rig_yaw);
                    const float abs_err = std::fabs(yaw_err);

                    /* Follow behind the player's back unless turning/walking back toward the camera */
                    if (stick_mag >= 0.25f && mi.move_y >= -0.25f && abs_err > 0.025f && abs_err < 2.15f) {
                        if (prof == CVL_PROFILE_MOUSE_KEYBOARD) {
                            auto_yaw_vel = std::clamp(yaw_err * 0.06f, -0.045f, 0.045f);
                        } else if (mi.move_y > 0.35f) {
                            auto_yaw_vel = std::clamp(yaw_err * 0.14f, -0.085f, 0.085f);
                        } else {
                            auto_yaw_vel = std::clamp(yaw_err * 0.055f, -0.048f, 0.048f);
                        }
                    }
                }
            }
            if (std::fabs(auto_yaw_vel) > 0.0005f) {
                rdram_write_f32(rdram, ctrl + kCtrlRigYawVel, auto_yaw_vel);
                const uint8_t rf = rdram_u8(rdram, ctrl + kCtrlRigFlags);
                rdram_write_u8(rdram, ctrl + kCtrlRigFlags, static_cast<uint8_t>(rf | 0x08u));
                auto_following_yaw = true;
            } else {
                rdram_write_f32(rdram, ctrl + kCtrlRigYawVel, 0.0f);
            }
        }
    }

    if (!g_custom_pitch_active) {
        g_custom_pitch = rdram_f32(rdram, ctrl + kCtrlRigPitch);
    }
    if (manual_pitch) {
        g_custom_pitch = std::clamp(g_custom_pitch + g_smooth_pitch_vel, kPitchMinRad, kPitchMaxRad);
        g_custom_pitch_active = true;
        rdram_write_f32(rdram, ctrl + kCtrlRigPitch, g_custom_pitch);
        rdram_write_f32(rdram, ctrl + kCtrlRigPitchVel, 0.0f);
        rdram_write_f32(rdram, ctrl + kCtrlRigPitchAccel, 0.0f);
        rdram_write_f32(rdram, ctrl + kCtrlSavedPitch, g_custom_pitch);
        rdram_write_f32(rdram, ctrl + kCtrlTargetPitch, 0.0f);
        const uint8_t rf = rdram_u8(rdram, ctrl + kCtrlRigFlags);
        rdram_write_u8(rdram, ctrl + kCtrlRigFlags, static_cast<uint8_t>(rf | 0x04u));
    } else if (g_custom_pitch_active) {
        rdram_write_f32(rdram, ctrl + kCtrlSavedPitch, g_custom_pitch);
    }

    ctx->r2 = (manual_yaw || auto_following_yaw) ? 1 : 0;
    return 1;
}

int cvl_hook_camera_modern_spring_arm(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return 0;
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg))) {
        g_spring_arm_valid = false;
        g_spring_collapse_frames = 0;
        g_pivot_y_valid = false;
        g_run_cam_zoom = 0.0f;
        g_cam_duck_offset = 0.0f;
        return 0;
    }

    const uint32_t cam_node = static_cast<uint32_t>(ctx->r4);
    uint32_t ctrl = 0u;
    if (!is_free_third_person_ctrl(rdram, cam_node, &ctrl)) {
        g_spring_arm_valid = false;
        g_spring_collapse_frames = 0;
        g_pivot_y_valid = false;
        g_run_cam_zoom = 0.0f;
        g_cam_duck_offset = 0.0f;
        return 0;
    }

    const uint32_t player_fig = rdram_u32(rdram, kAddrPlayerFigPtr);
    if (!is_valid_va(player_fig, 0xB8u)) {
        g_spring_arm_valid = false;
        g_spring_collapse_frames = 0;
        g_pivot_y_valid = false;
        g_run_cam_zoom = 0.0f;
        g_cam_duck_offset = 0.0f;
        return 0;
    }

    const recomp_context saved_ctx = *ctx;
    const uint32_t orig_sp = static_cast<uint32_t>(saved_ctx.r29);
    if (!is_valid_va(orig_sp - 0x340u, 0x340u)) {
        g_spring_arm_valid = false;
        g_spring_collapse_frames = 0;
        g_pivot_y_valid = false;
        g_run_cam_zoom = 0.0f;
        g_cam_duck_offset = 0.0f;
        return 0;
    }

    const float px = rdram_f32(rdram, player_fig + 0x50u);
    const float py = rdram_f32(rdram, player_fig + 0x54u);
    const float pz = rdram_f32(rdram, player_fig + 0x58u);
    if (!std::isfinite(px) || !std::isfinite(py) || !std::isfinite(pz)) {
        g_spring_arm_valid = false;
        g_spring_collapse_frames = 0;
        g_pivot_y_valid = false;
        g_run_cam_zoom = 0.0f;
        g_cam_duck_offset = 0.0f;
        return 0;
    }

    const uint32_t player_obj  = rdram_u32(rdram, kAddrPlayerObjPtr);
    const uint32_t player_data = rdram_u32(rdram, kAddrPlayerDataPtr);
    const uint32_t player_move = rdram_u32(rdram, kAddrPlayerMovePtr);

    uint8_t act = 0u;
    uint8_t sub = 0u;
    if (is_valid_va(player_obj, 0x10u)) {
        act = rdram_u8(rdram, player_obj + 0x09u);
        sub = rdram_u8(rdram, player_obj + 0x0Bu);
    }
    const bool crouched = (act == 10u && sub == 1u) || (act == 1u && sub >= 4u && sub <= 6u);
    const float target_pivot_y = py + (crouched ? 7.5f : 11.0f);
    if (!g_pivot_y_valid || std::fabs(target_pivot_y - g_pivot_y) > 40.0f) {
        g_pivot_y = target_pivot_y;
        g_pivot_y_valid = true;
    } else {
        g_pivot_y += (target_pivot_y - g_pivot_y) * 0.32f;
    }

    /* Keep player rigidly centered horizontally; eliminate left/right deadzone drift */
    const float pivot_x = px;
    const float pivot_y = g_pivot_y;
    const float pivot_z = pz;

    /* Read camera near plane dynamically when available; otherwise safe fallback 2.0f */
    float znear = 2.0f;
    const uint32_t owner_link = rdram_u32(rdram, ctrl + kCtrlOwnerLink);
    if (is_valid_va(owner_link, 0x40u)) {
        const uint32_t offset_vec = rdram_u32(rdram, owner_link + 0x3Cu);
        if (is_valid_va(offset_vec, 0x0Cu)) {
            const float zn = rdram_f32(rdram, offset_vec + 0x08u);
            if (std::isfinite(zn) && zn >= 0.5f && zn <= 15.0f) {
                znear = zn;
            }
        }
    }

    const float base_floor_clearance = std::clamp(znear * 1.6f + 3.8f, 7.0f, 9.0f);
    const float ceil_clearance   = std::clamp(znear * 1.15f + 1.0f, 2.6f, 4.5f);
    const float wall_pullback    = std::clamp(znear * 1.15f + 0.8f, 2.5f, 5.0f);
    const float whisker_r        = std::clamp(znear * 0.65f + 0.4f, 1.4f, 2.4f);
    const float whisker_pullback = wall_pullback * 0.65f;
    const float kBodyMinDist     = std::clamp(znear * 2.4f + 4.0f, 8.5f, 11.0f);
    constexpr float kAbsMinDist  = 7.0f;

    float raw_radius = rdram_f32(rdram, ctrl + kCtrlRigRadius);
    if (!std::isfinite(raw_radius) || raw_radius < 12.0f || raw_radius > 160.0f) {
        raw_radius = rdram_f32(rdram, ctrl + kCtrlSavedDist);
        if (!std::isfinite(raw_radius) || raw_radius < 12.0f || raw_radius > 160.0f) {
            raw_radius = 50.0f;
        }
    }

    const float rest_dist = std::clamp(raw_radius * 0.80f, 24.0f, 64.0f);

    float target_run_t = 0.0f;
    if (act == 10u && !crouched &&
        is_valid_va(player_data, 0x44u) && is_valid_va(player_move, 0x2A0u)) {
        const float vx = rdram_f32(rdram, player_data + 0x34u);
        const float vz = rdram_f32(rdram, player_data + 0x3Cu);
        const float hspd = std::hypot(vx, vz);
        float walk_max = rdram_f32(rdram, player_move + 0x28Cu);
        if (!std::isfinite(walk_max) || walk_max < 0.4f || walk_max > 6.0f) walk_max = 1.25f;
        float max_run = rdram_f32(rdram, player_move + 0x29Cu);
        if (!std::isfinite(max_run) || max_run < 0.5f || max_run > 15.0f) max_run = 3.2f;
        if (sub >= 4u && sub <= 6u) {
            const float lo = walk_max * 0.85f;
            const float hi = std::max(lo + 0.35f, max_run);
            target_run_t = std::clamp((hspd - lo) / (hi - lo), 0.0f, 1.0f);
        }
    }
    const float zoom_rate = (target_run_t > g_run_cam_zoom) ? 0.08f : 0.06f;
    g_run_cam_zoom += (target_run_t - g_run_cam_zoom) * zoom_rate;

    const float base_dist = rest_dist * (1.0f + 0.22f * g_run_cam_zoom);

    const float yaw = rdram_f32(rdram, ctrl + kCtrlRigYaw);
    const float raw_pitch = g_custom_pitch_active
        ? g_custom_pitch
        : rdram_f32(rdram, ctrl + kCtrlRigPitch);
    const float pitch = std::clamp(std::isfinite(raw_pitch) ? raw_pitch : 0.25f, kPitchMinRad, kPitchMaxRad);

    /* Pull smoothly closer to the player when tilting upward toward the sky/ceilings */
    const float up_t = (pitch < 0.0f) ? std::clamp(-pitch / (-kPitchMinRad), 0.0f, 1.0f) : 0.0f;
    const float floor_clearance = base_floor_clearance + 1.2f * up_t;
    const float desired_dist = std::max(16.0f, base_dist * (1.0f - 0.35f * up_t));

    const float cos_p = std::cos(pitch);
    const float sin_p = std::sin(pitch);
    const float cos_y = std::cos(yaw);
    const float sin_y = std::sin(yaw);

    /* Spherical offset direction matching PlayerCore_Math_0206 */
    const float dir_x =  cos_p * cos_y;
    const float dir_y =  sin_p;
    const float dir_z = -cos_p * sin_y;

    const float right_x = -sin_y;
    const float right_z = -cos_y;

    const float up_x = -sin_p * cos_y;
    const float up_y =  cos_p;
    const float up_z =  sin_p * sin_y;

    const float raw_eye_x = pivot_x + dir_x * desired_dist;
    const float raw_eye_y = pivot_y + dir_y * desired_dist;
    const float raw_eye_z = pivot_z + dir_z * desired_dist;

    const uint32_t buf_va   = (orig_sp - 0x2E0u) & ~0xFu;
    const uint32_t vec_a_va = buf_va + 0x260u;
    const uint32_t vec_b_va = buf_va + 0x270u;
    const int32_t  sub_sp   = static_cast<int32_t>((orig_sp - 0x320u) & ~0xFu);

    /* Pre-raycast floor probe so looking up skims cleanly above the deck/floor */
    float eye_floor_y = 0.0f;
    const bool eye_floor_hit = cam_probe_floor_y(
        rdram, saved_ctx, sub_sp, buf_va, vec_a_va,
        raw_eye_x, pivot_y + 4.0f, raw_eye_z, &eye_floor_y);
    float mid_floor_y = 0.0f;
    const bool mid_floor_hit = cam_probe_floor_y(
        rdram, saved_ctx, sub_sp, buf_va, vec_a_va,
        0.5f * (pivot_x + raw_eye_x), pivot_y + 4.0f, 0.5f * (pivot_z + raw_eye_z), &mid_floor_y);

    float target_eye_x = raw_eye_x;
    float target_eye_y = raw_eye_y;
    float target_eye_z = raw_eye_z;
    if (eye_floor_hit) {
        target_eye_y = std::max(target_eye_y, eye_floor_y + floor_clearance);
    }
    if (mid_floor_hit &&
        mid_floor_y <= py + 6.0f &&
        (!eye_floor_hit || std::fabs(mid_floor_y - eye_floor_y) <= 8.0f)) {
        target_eye_y = std::max(target_eye_y, mid_floor_y + floor_clearance);
    }
    if (!eye_floor_hit && (rdram_u32(rdram, kAddrGroundFlags) & 0x10u) != 0u) {
        const float fallback_min_y = (pitch < 0.0f) ? (py + floor_clearance * 0.65f) : (py - 12.0f);
        target_eye_y = std::max(target_eye_y, fallback_min_y);
    }

    /* 5-ray spring-arm occlusion cast strictly from player center with ceiling/overhang ducking */
    const float ray_ox = pivot_x;
    const float ray_oy = std::max(pivot_y, py + (crouched ? 7.5f : 10.5f));
    const float ray_oz = pivot_z;

    const float base_target_eye_y = target_eye_y;
    const float safe_floor_y = eye_floor_hit ? (eye_floor_y + floor_clearance) : (py + floor_clearance);

    /* Stage 1: Overhead ceiling / doorway / beam probe so camera ducks underneath instead of crushing into torso */
    float desired_duck = 0.0f;
    bool ceil_found = false;
    if (base_target_eye_y > ray_oy + 0.25f) {
        float lowest_ceil_y = base_target_eye_y + ceil_clearance + 1.0f;
        static constexpr float kCeilFracs[4] = { 0.0f, 0.35f, 0.70f, 1.0f };
        for (float f : kCeilFracs) {
            const float cx = ray_ox + (target_eye_x - ray_ox) * f;
            const float cz = ray_oz + (target_eye_z - ray_oz) * f;
            float hit_up = 0.0f;
            if (cam_raycast_closest_solid(rdram, saved_ctx, sub_sp, buf_va, vec_a_va, vec_b_va,
                                          cx, ray_oy, cz,
                                          cx, base_target_eye_y + ceil_clearance, cz, &hit_up)) {
                const float cy = ray_oy + hit_up;
                if (cy < lowest_ceil_y) {
                    lowest_ceil_y = cy;
                    ceil_found = true;
                }
            }
        }
        if (ceil_found) {
            const float max_eye_y = std::max(safe_floor_y, lowest_ceil_y - ceil_clearance);
            if (max_eye_y < base_target_eye_y) {
                desired_duck = max_eye_y - base_target_eye_y;
            }
        }
    }

    auto eval_spring_arm = [&](float ex, float ey, float ez) -> float {
        const float dx = ex - ray_ox;
        const float dy = ey - ray_oy;
        const float dz = ez - ray_oz;
        const float len = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (len <= kAbsMinDist) {
            return kAbsMinDist;
        }
        const float down_end_min_y = eye_floor_hit ? (eye_floor_y + 0.8f) : -1e6f;
        struct RaySpec {
            float sx, sy, sz;
            float ex, ey, ez;
        } const rays[5] = {
            { ray_ox, ray_oy, ray_oz, ex, ey, ez },
            { ray_ox, ray_oy, ray_oz, ex + right_x * whisker_r, ey, ez + right_z * whisker_r },
            { ray_ox, ray_oy, ray_oz, ex - right_x * whisker_r, ey, ez - right_z * whisker_r },
            { ray_ox, ray_oy, ray_oz, ex + up_x * whisker_r, ey + up_y * whisker_r, ez + up_z * whisker_r },
            { ray_ox, ray_oy, ray_oz,
              ex - up_x * (whisker_r * 0.65f),
              std::max(ey - up_y * (whisker_r * 0.65f), down_end_min_y),
              ez - up_z * (whisker_r * 0.65f) }
        };

        float center_allow = len;
        {
            float hit_d = 0.0f;
            if (cam_raycast_closest_solid(rdram, saved_ctx, sub_sp, buf_va, vec_a_va, vec_b_va,
                                          rays[0].sx, rays[0].sy, rays[0].sz,
                                          rays[0].ex, rays[0].ey, rays[0].ez, &hit_d, 2.0f)) {
                const float allowed = (hit_d > wall_pullback + kBodyMinDist)
                    ? (hit_d - wall_pullback)
                    : std::max(kAbsMinDist, hit_d - znear * 1.15f);
                if (allowed < center_allow) {
                    center_allow = allowed;
                }
            }
        }

        int whisker_close_hits = 0;
        float whisker_min = len;
        float whisker_second_min = len;
        for (int idx = 1; idx < 5; idx++) {
            float hit_d = 0.0f;
            if (cam_raycast_closest_solid(rdram, saved_ctx, sub_sp, buf_va, vec_a_va, vec_b_va,
                                          rays[idx].sx, rays[idx].sy, rays[idx].sz,
                                          rays[idx].ex, rays[idx].ey, rays[idx].ez, &hit_d, 2.0f)) {
                const float allowed = (hit_d > whisker_pullback + kBodyMinDist)
                    ? (hit_d - whisker_pullback)
                    : std::max(kAbsMinDist, hit_d - znear * 1.15f);
                if (allowed < center_allow * 0.72f) {
                    whisker_close_hits++;
                }
                if (allowed < whisker_min) {
                    whisker_second_min = whisker_min;
                    whisker_min = allowed;
                } else if (allowed < whisker_second_min) {
                    whisker_second_min = allowed;
                }
            }
        }

        float min_allow = center_allow;
        if (whisker_close_hits == 1 && whisker_min < center_allow * 0.72f && whisker_min < 18.0f) {
            const float clamped_whisker = std::max(whisker_min, center_allow * 0.72f);
            min_allow = std::min(min_allow, std::min(clamped_whisker, whisker_second_min));
        } else {
            min_allow = std::min(center_allow, whisker_min);
        }
        return std::max(kAbsMinDist, min_allow);
    };

    /* Stage 2: Check whether diagonal spring-arm is crushed by an overhang we can duck underneath */
    const float stage1_eye_y = (desired_duck < -0.01f)
        ? std::max(safe_floor_y, base_target_eye_y + desired_duck)
        : base_target_eye_y;
    const float diag_allowed = eval_spring_arm(target_eye_x, stage1_eye_y, target_eye_z);
    if (diag_allowed < desired_dist * 0.65f && stage1_eye_y > ray_oy + 0.5f) {
        const float duck_y = std::max(safe_floor_y, ray_oy - 1.0f);
        const float duck_allowed = eval_spring_arm(target_eye_x, duck_y, target_eye_z);
        if (duck_allowed > diag_allowed + 4.5f) {
            const float ref_y = std::max(raw_eye_y, safe_floor_y);
            desired_duck = std::min(desired_duck, duck_y - ref_y);
        }
    }

    if (desired_duck < g_cam_duck_offset) {
        const float rate = ceil_found ? 0.65f : 0.38f;
        g_cam_duck_offset += (desired_duck - g_cam_duck_offset) * rate;
    } else {
        g_cam_duck_offset += (desired_duck - g_cam_duck_offset) * 0.12f;
    }

    const float eval_eye_y = (desired_duck < -0.01f || g_cam_duck_offset < -0.01f)
        ? std::max(safe_floor_y, base_target_eye_y + g_cam_duck_offset)
        : base_target_eye_y;

    const float arm_dx = target_eye_x - ray_ox;
    const float arm_dy = eval_eye_y - ray_oy;
    const float arm_dz = target_eye_z - ray_oz;
    const float arm_len = std::sqrt(arm_dx * arm_dx + arm_dy * arm_dy + arm_dz * arm_dz);
    const float inv_arm = (arm_len > 1e-4f) ? (1.0f / arm_len) : 0.0f;
    const float arm_ux = arm_dx * inv_arm;
    const float arm_uy = arm_dy * inv_arm;
    const float arm_uz = arm_dz * inv_arm;

    const float min_allowed = eval_spring_arm(target_eye_x, eval_eye_y, target_eye_z);

    const float target_arm_dist = std::max(kAbsMinDist, std::min(arm_len, min_allowed));
    if (!g_spring_arm_valid) {
        g_spring_arm_dist = target_arm_dist;
        g_spring_collapse_frames = 0;
    } else if (target_arm_dist < g_spring_arm_dist) {
        const float drop = g_spring_arm_dist - target_arm_dist;
        if (drop > 12.0f && target_arm_dist < 18.0f && g_spring_collapse_frames < 2) {
            g_spring_collapse_frames++;
            g_spring_arm_dist += (target_arm_dist - g_spring_arm_dist) * 0.15f;
        } else if (g_spring_collapse_frames >= 2) {
            g_spring_arm_dist = target_arm_dist;
        } else {
            g_spring_arm_dist += (target_arm_dist - g_spring_arm_dist) * 0.65f;
        }
    } else {
        g_spring_collapse_frames = 0;
        g_spring_arm_dist += (target_arm_dist - g_spring_arm_dist) * 0.18f;
    }
    g_spring_arm_dist = std::max(kAbsMinDist, g_spring_arm_dist);
    g_spring_arm_valid = true;

    const float final_eye_x = ray_ox + arm_ux * g_spring_arm_dist;
    float       final_eye_y = ray_oy + arm_uy * g_spring_arm_dist;
    const float final_eye_z = ray_oz + arm_uz * g_spring_arm_dist;

    /* Post-pull-in floor clearance check (eye + near-plane forward footprint) */
    const float post_probe_y = std::max(ray_oy, final_eye_y) + 4.0f;
    float final_floor_y = 0.0f;
    const bool has_final_floor = cam_probe_floor_y(
        rdram, saved_ctx, sub_sp, buf_va, vec_a_va,
        final_eye_x, post_probe_y, final_eye_z, &final_floor_y);
    if (has_final_floor && final_floor_y <= ray_oy + 4.0f) {
        final_eye_y = std::max(final_eye_y, final_floor_y + floor_clearance);
    }
    const float near_step = std::min(4.5f, g_spring_arm_dist * 0.45f);
    float near_floor_y = 0.0f;
    if (cam_probe_floor_y(rdram, saved_ctx, sub_sp, buf_va, vec_a_va,
                          final_eye_x - arm_ux * near_step, post_probe_y,
                          final_eye_z - arm_uz * near_step, &near_floor_y) &&
        near_floor_y <= ray_oy + 2.0f &&
        (!has_final_floor || std::fabs(near_floor_y - final_floor_y) <= 6.0f)) {
        final_eye_y = std::max(final_eye_y, near_floor_y + floor_clearance);
    }

    float final_look_x = pivot_x;
    float final_look_y = pivot_y;
    float final_look_z = pivot_z;
    if (pitch < 0.0f && final_eye_y > raw_eye_y + 0.01f) {
        const float actual_horiz = std::hypot(final_eye_x - pivot_x, final_eye_z - pivot_z);
        const float desired_look_y = final_eye_y + actual_horiz * std::tan(-pitch);
        final_look_y = std::clamp(desired_look_y, pivot_y, pivot_y + 38.0f);
    } else if (g_spring_arm_dist < 14.0f) {
        const float close_t = std::clamp((14.0f - g_spring_arm_dist) / 7.0f, 0.0f, 1.0f);
        const float flat_look_y = final_eye_y - 0.8f;
        final_look_y += (std::max(final_look_y, flat_look_y) - final_look_y) * close_t;
    }

    *ctx = saved_ctx;
    rdram_write_f32(rdram, ctrl + kCtrlEyePos + 0x00u, final_eye_x);
    rdram_write_f32(rdram, ctrl + kCtrlEyePos + 0x04u, final_eye_y);
    rdram_write_f32(rdram, ctrl + kCtrlEyePos + 0x08u, final_eye_z);
    rdram_write_f32(rdram, ctrl + kCtrlLookPos + 0x00u, final_look_x);
    rdram_write_f32(rdram, ctrl + kCtrlLookPos + 0x04u, final_look_y);
    rdram_write_f32(rdram, ctrl + kCtrlLookPos + 0x08u, final_look_z);
    rdram_write_f32(rdram, ctrl + kCtrlVelocity + 0x00u, 0.0f);
    rdram_write_f32(rdram, ctrl + kCtrlVelocity + 0x04u, 0.0f);
    rdram_write_f32(rdram, ctrl + kCtrlVelocity + 0x08u, 0.0f);
    rdram_write_u8(rdram, ctrl + kCtrlColFlags, 0u);
    rdram_write_u8(rdram, ctrl + kCtrlSnapFlag, 1u);
    return 1;
}

void cvl_hook_crouch_walk_speed(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    if (!ctx) return;
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg))) {
        return;
    }

    const uint32_t speed_bits = static_cast<uint32_t>(ctx->r5);
    const uint32_t blend_bits = static_cast<uint32_t>(ctx->r6);
    float speed = 0.0f;
    float blend = 0.0f;
    std::memcpy(&speed, &speed_bits, sizeof(speed));
    std::memcpy(&blend, &blend_bits, sizeof(blend));

    if (std::isfinite(speed)) {
        speed *= 2.0f;
        uint32_t out_bits = 0u;
        std::memcpy(&out_bits, &speed, sizeof(out_bits));
        ctx->r5 = static_cast<int32_t>(out_bits);
    }
    if (std::isfinite(blend)) {
        blend = std::min(blend * 2.0f, 0.5f);
        uint32_t out_bits = 0u;
        std::memcpy(&out_bits, &blend, sizeof(out_bits));
        ctx->r6 = static_cast<int32_t>(out_bits);
    }
}

void cvl_hook_crouch_anim_double(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg))) {
        return;
    }
    if (static_cast<int32_t>(ctx->r2) == -1) {
        return;
    }

    const recomp_context saved = *ctx;
    recomp_context sub = saved;
    sub.r4 = saved.r16;
    func_80021860(rdram, &sub);
    *ctx = saved;
    ctx->r2 = sub.r2;
}

void cvl_hook_run_sprint_speed(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg))) {
        return;
    }
    if (g_overlay_open.load(std::memory_order_acquire) || CvlControls_IsMenuMode() ||
        CvlControls_IsBlockHeld() || !CvlControls_IsSprintHeld()) {
        return;
    }

    const uint32_t speed_bits = static_cast<uint32_t>(ctx->r5);
    const uint32_t blend_bits = static_cast<uint32_t>(ctx->r6);
    float speed = 0.0f;
    float blend = 0.0f;
    std::memcpy(&speed, &speed_bits, sizeof(speed));
    std::memcpy(&blend, &blend_bits, sizeof(blend));

    if (std::isfinite(speed)) {
        if (speed <= 0.0f) {
            const float stick_mag = rdram_f32(rdram, kAddrPlayerInputMag);
            if (std::isfinite(stick_mag) && stick_mag >= 0.15f) {
                const uint32_t player_move = rdram_u32(rdram, kAddrPlayerMovePtr);
                float walk_max = is_valid_va(player_move, 0x2A0u)
                                     ? rdram_f32(rdram, player_move + 0x28Cu)
                                     : 1.25f;
                if (!std::isfinite(walk_max) || walk_max < 0.4f || walk_max > 6.0f) {
                    walk_max = 1.25f;
                }
                speed = walk_max;
            }
        }
        speed *= 1.5f;
        uint32_t out_bits = 0u;
        std::memcpy(&out_bits, &speed, sizeof(out_bits));
        ctx->r5 = static_cast<int32_t>(out_bits);
    }
    if (std::isfinite(blend) && blend > 0.0f) {
        blend = std::min(blend * 1.25f, 0.5f);
        uint32_t out_bits = 0u;
        std::memcpy(&out_bits, &blend, sizeof(out_bits));
        ctx->r6 = static_cast<int32_t>(out_bits);
    }
}

void cvl_hook_run_sprint_anim(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg)) ||
        g_overlay_open.load(std::memory_order_acquire) ||
        CvlControls_IsMenuMode() ||
        CvlControls_IsBlockHeld() ||
        !CvlControls_IsSprintHeld()) {
        g_sprint_anim_accum = 0.0f;
        return;
    }
    const float stick_mag = rdram_f32(rdram, kAddrPlayerInputMag);
    if (!std::isfinite(stick_mag) || stick_mag < 0.15f || static_cast<int32_t>(ctx->r2) == -1) {
        g_sprint_anim_accum = 0.0f;
        return;
    }

    g_sprint_anim_accum += 0.5f;
    if (g_sprint_anim_accum < 1.0f) {
        return;
    }
    g_sprint_anim_accum -= 1.0f;

    const recomp_context saved = *ctx;
    const int32_t first_ret = static_cast<int32_t>(saved.r2);
    recomp_context sub = saved;
    sub.r4 = saved.r16;
    func_80021860(rdram, &sub);
    *ctx = saved;
    ctx->r2 = (first_ret == 0xFE || static_cast<int32_t>(sub.r2) == 0xFE) ? 0xFE : sub.r2;
}

int cvl_hook_camera_suppress_autofollow(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return 0;
    const CvlControlConfig cfg = snapshot_config();
    const CvlControlProfile prof = CvlControls_GetEffectiveProfile(&cfg);
    if (!is_twin_stick_profile(prof)) {
        return 0;
    }

    uint32_t ctrl = 0u;
    const uint32_t cam_node = static_cast<uint32_t>(ctx->r4);
    if (!is_free_third_person_ctrl(rdram, cam_node, &ctrl)) {
        return 0;
    }
    return 1;
}

int cvl_hook_camera_hold_pitch(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return 0;
    const CvlControlConfig cfg = snapshot_config();
    const CvlControlProfile prof = CvlControls_GetEffectiveProfile(&cfg);
    if (!is_twin_stick_profile(prof) || !g_custom_pitch_active) {
        return 0;
    }

    uint32_t ctrl = 0u;
    const uint32_t cam_node = static_cast<uint32_t>(ctx->r4);
    if (!is_free_third_person_ctrl(rdram, cam_node, &ctrl)) {
        return 0;
    }

    const int8_t dist_mode = rdram_s8(rdram, ctrl + kCtrlDistMode);
    if (dist_mode != g_last_dist_mode) {
        g_last_dist_mode = dist_mode;
        g_custom_pitch_active = false;
        return 0;
    }

    rdram_write_f32(rdram, ctrl + kCtrlSavedPitch, g_custom_pitch);
    rdram_write_f32(rdram, ctrl + kCtrlTargetPitch, 0.0f);
    return 0;
}

void cvl_hook_camera_on_recenter(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    (void)ctx;
    if (g_lockon.active) {
        return;
    }
    g_stick_cam_state = {};
    g_smooth_yaw_vel = 0.0f;
    g_smooth_pitch_vel = 0.0f;
    g_custom_pitch_active = false;
    g_manual_cam_cooldown = 0;
}

int cvl_hook_camera_suppress_env_zones(uint8_t *rdram, recomp_context *ctx) {
    (void)ctx;
    if (!is_env_cam_override_allowed(rdram)) return 0;
    const uint32_t cam_node = rdram_u32(rdram, kAddrCameraMgrNode);
    const uint32_t ctrl = rdram_u32(rdram, cam_node + kCamNodeCtrlPtr);
    const int32_t mode = rdram_s32(rdram, ctrl + kCtrlMode);
    const int32_t sub_mode = rdram_s32(rdram, ctrl + kCtrlSubMode);
    if ((mode != 0 && mode != 8) || sub_mode < 0x30 || sub_mode > 0x33) {
        return 0;
    }
    if (mode == 8) {
        rdram_write_u32(rdram, ctrl + kCtrlMode, 0u);
        rdram_write_u32(rdram, ctrl + kCtrlSubMode, 0x31u);
        rdram_write_u32(rdram, ctrl + 0x100u, 0u);
    }
    return 1;
}

int cvl_hook_camera_suppress_env_steer(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return 0;
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg))) {
        return 0;
    }
    const uint32_t cam_node = static_cast<uint32_t>(ctx->r4);
    return is_free_third_person_ctrl(rdram, cam_node, nullptr) ? 1 : 0;
}

int cvl_hook_camera_suppress_env_dropoff(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return 0;
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg))) {
        return 0;
    }
    const uint32_t cam_node = rdram_u32(rdram, kAddrCameraMgrNode);
    if (!is_free_third_person_ctrl(rdram, cam_node, nullptr)) {
        return 0;
    }
    ctx->r2 = 0;
    return 1;
}

int cvl_hook_camera_suppress_env_slope(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return 0;
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg))) {
        return 0;
    }
    const uint32_t cam_node = static_cast<uint32_t>(ctx->r4);
    if (!is_free_third_person_ctrl(rdram, cam_node, nullptr)) {
        return 0;
    }
    ctx->r2 = 0;
    return 1;
}

int cvl_hook_camera_suppress_yaw_drift(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return 0;
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg))) {
        return 0;
    }
    if (!g_was_free_3p) return 0;
    const uint32_t cam_node = static_cast<uint32_t>(ctx->r4);
    uint32_t ctrl = 0u;
    if (!is_free_third_person_ctrl(rdram, cam_node, &ctrl)) {
        return 0;
    }
    const int16_t stage_id = rdram_s16(rdram, kAddrStageOverlayIdx);
    return (ctrl == g_last_ctrl_va && stage_id == g_last_stage_id) ? 1 : 0;
}

void cvl_hook_camera_override_boss_submode(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg))) {
        return;
    }
    const int32_t sub_mode = static_cast<int32_t>(ctx->r5);
    if (!is_boss_cam_submode(sub_mode)) {
        return;
    }
    const uint32_t cam_node = static_cast<uint32_t>(ctx->r4);
    if (is_free_third_person_ctrl(rdram, cam_node, nullptr)) {
        ctx->r5 = 0x31;
    }
}

int cvl_hook_camera_suppress_auto_closeup(uint8_t *rdram, recomp_context *ctx) {
    (void)ctx;
    if (!is_env_cam_override_allowed(rdram)) {
        return 0;
    }
    const uint32_t cam_node = rdram_u32(rdram, kAddrCameraMgrNode);
    const uint32_t ctrl = rdram_u32(rdram, cam_node + kCamNodeCtrlPtr);
    const int32_t mode = rdram_s32(rdram, ctrl + kCtrlMode);
    if (mode != 0 && mode != 0xA) {
        return 0;
    }
    rdram_write_u8(rdram, ctrl + 0x575u, 0u);
    if (mode == 0xA) {
        rdram_write_u32(rdram, ctrl + kCtrlMode, 0u);
    }
    return 1;
}

int cvl_hook_ledge_grab_check(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    (void)ctx;
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg))) {
        return 0;
    }
    if (g_ledge_grab_cooldown > 0) {
        return -1;
    }
    return 1;
}

int cvl_hook_ledge_hang_check(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return 0;
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg))) {
        return 0;
    }
    const int32_t mode = static_cast<int32_t>(ctx->r5);
    const float stick_mag = rdram_f32(rdram, kAddrPlayerInputMag);
    if (mode == 0 && std::isfinite(stick_mag) && stick_mag > 0.5f) {
        const uint32_t player_fig = rdram_u32(rdram, kAddrPlayerFigPtr);
        if (is_valid_va(player_fig, 0xB8u)) {
            const int16_t world_stick_angle = rdram_s16(rdram, kAddrPlayerInputAngle);
            const int16_t fig_yaw = rdram_s16(rdram, player_fig + 0x5Eu);
            const int16_t diff = static_cast<int16_t>(
                static_cast<uint16_t>(world_stick_angle) - static_cast<uint16_t>(fig_yaw));
            if (std::abs(static_cast<int>(diff)) > 21845) {
                g_ledge_grab_cooldown = 16;
                return -1;
            }
        }
    }
    return 1;
}

void cvl_hook_ledge_state_tick(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg))) {
        return;
    }
    if (g_overlay_open.load(std::memory_order_acquire) || CvlControls_IsMenuMode()) {
        return;
    }
    if (rdram_s16(rdram, kAddrPauseMenuMode) != 0 || (rdram_u32(rdram, kAddrCutsceneFreeze) & 0x31u) != 0u) {
        return;
    }
    const uint32_t player_obj = rdram_u32(rdram, kAddrPlayerObjPtr);
    if (player_obj == 0u || player_obj != static_cast<uint32_t>(ctx->r16) || !is_valid_va(player_obj, 0x38u)) {
        return;
    }
    if ((rdram_u16(rdram, player_obj + 0x02u) & 0x1000u) == 0u) return;
    if (rdram_u8(rdram, player_obj + 0x09u) != 8u) return;

    const uint8_t sub_cnt = rdram_u8(rdram, player_obj + 0x0Au);
    const uint8_t sub = rdram_u8(rdram, player_obj + 0x0Bu);
    const bool hang_ready = (sub == 2u && sub_cnt >= 3u) || (sub == 3u) || (sub == 4u);
    if (!hang_ready) return;

    const uint16_t pad_enabled = rdram_u16(rdram, kAddrPad0BtnsEnabled);
    const uint16_t pad_pressed = rdram_u16(rdram, kAddrPad0BtnsPressed);
    if (pad_enabled == 0u || (pad_pressed & CVL_N64_A) == 0u) {
        return;
    }

    const uint32_t player_data = rdram_u32(rdram, kAddrPlayerDataPtr);
    const uint32_t player_move = rdram_u32(rdram, kAddrPlayerMovePtr);
    if (!is_valid_va(player_data, 0x50u) || !is_valid_va(player_move, 0x20u)) {
        return;
    }

    g_ledge_jump_boost_pending = true;

    rdram_write_f32(rdram, player_data + 0x34u, 0.0f);
    rdram_write_f32(rdram, player_data + 0x38u, 0.0f);
    rdram_write_f32(rdram, player_data + 0x3Cu, 0.0f);
    rdram_write_f32(rdram, player_data + 0x40u, 0.0f);
    rdram_write_u32(rdram, player_move + 0x10u, 7u);
    const uint32_t attr_flags = rdram_u32(rdram, player_move + 0x04u);
    rdram_write_u32(rdram, player_move + 0x04u, (attr_flags & ~0x40000000u) | 0x80000000u);
    g_ledge_grab_cooldown = 20;
    g_ledge_standing_jump_frames = 3;
}

void cvl_hook_player_pre_locomotion(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg))) {
        return;
    }
    if (g_overlay_open.load(std::memory_order_acquire) || CvlControls_IsMenuMode()) {
        return;
    }

    const uint32_t player_obj = rdram_u32(rdram, kAddrPlayerObjPtr);
    uint8_t action_state = 0u;
    if (player_obj == 0u || player_obj != static_cast<uint32_t>(ctx->r4) ||
        !is_player_gameplay_active(rdram, player_obj, &action_state) || action_state != 10u) {
        return;
    }
    if (rdram_s16(rdram, kAddrPauseMenuMode) != 0 || (rdram_u32(rdram, kAddrCutsceneFreeze) & 0x31u) != 0u) {
        return;
    }
    if ((rdram_u32(rdram, kAddrGroundFlags) & 0x10u) == 0u) return;

    const uint32_t player_fig  = rdram_u32(rdram, kAddrPlayerFigPtr);
    const uint32_t player_data = rdram_u32(rdram, kAddrPlayerDataPtr);
    const uint32_t player_move = rdram_u32(rdram, kAddrPlayerMovePtr);
    if (!is_valid_va(player_fig, 0xB8u) || !is_valid_va(player_data, 0x100u) || !is_valid_va(player_move, 0x2A0u)) {
        return;
    }

    uint8_t sub = rdram_u8(rdram, player_obj + 0x0Bu);
    if (sub == 11u || sub == 12u) {
        if (!g_slide_active) {
            g_slide_active = true;
            g_slide_ticks = 0;
            g_slide_start_time = std::chrono::steady_clock::now();
        }
        g_slide_ticks++;

        float fps = rdram_f32(rdram, kAddrFrameRate);
        if (!std::isfinite(fps) || fps < 15.0f || fps > 120.0f) {
            fps = 30.0f;
        }
        const int slide_cutoff_ticks = std::max(6, static_cast<int>(std::lround(12.0f * (fps / 30.0f))));
        if (sub == 12u && g_slide_ticks >= slide_cutoff_ticks) {
            g_slide_active = false;
            g_slide_ticks = 0;

            rdram_write_u32(rdram, player_data + 0x00u,
                            rdram_u32(rdram, player_data + 0x00u) & ~0x8u);
            rdram_write_u32(rdram, player_move + 0x00u,
                            rdram_u32(rdram, player_move + 0x00u) & ~0x80000000u);
            rdram_write_u16(rdram, player_move + 0x08u,
                            static_cast<uint16_t>(rdram_u16(rdram, player_move + 0x08u) & ~0x0800u));

            const float post_mag = rdram_f32(rdram, kAddrPlayerInputMag);
            if (std::isfinite(post_mag) && post_mag >= 0.15f) {
                rdram_write_u32(rdram, player_move + 0x00u,
                                rdram_u32(rdram, player_move + 0x00u) & ~0x20000000u);
                float walk_max_p = rdram_f32(rdram, player_move + 0x28Cu);
                if (!std::isfinite(walk_max_p) || walk_max_p < 0.4f || walk_max_p > 6.0f) {
                    walk_max_p = 1.25f;
                }
                float max_run_p = rdram_f32(rdram, player_move + 0x29Cu);
                if (!std::isfinite(max_run_p) || max_run_p < 0.5f || max_run_p > 15.0f) {
                    max_run_p = 3.2f;
                }
                const bool sprinting_p = !CvlControls_IsBlockHeld() && CvlControls_IsSprintHeld();
                const uint8_t next_sub = (sprinting_p || post_mag >= 0.65f) ? 6u : 3u;
                rdram_write_u8(rdram, player_obj + 0x0Au, 0u);
                rdram_write_u8(rdram, player_obj + 0x0Bu, next_sub);
                sub = next_sub;

                const float vx_p = rdram_f32(rdram, player_data + 0x34u);
                const float vz_p = rdram_f32(rdram, player_data + 0x3Cu);
                const float spd_p = std::hypot(vx_p, vz_p);
                const float cap_p = sprinting_p ? (max_run_p * 1.5f) : ((post_mag >= 0.65f) ? max_run_p : walk_max_p);
                if (spd_p > cap_p && spd_p > 1e-4f) {
                    const float s_p = cap_p / spd_p;
                    rdram_write_f32(rdram, player_data + 0x34u, vx_p * s_p);
                    rdram_write_f32(rdram, player_data + 0x3Cu, vz_p * s_p);
                    rdram_write_f32(rdram, player_data + 0x40u, cap_p);
                }
            } else {
                rdram_write_f32(rdram, player_data + 0x34u, 0.0f);
                rdram_write_f32(rdram, player_data + 0x3Cu, 0.0f);
                rdram_write_f32(rdram, player_data + 0x40u, 0.0f);
                rdram_write_u32(rdram, player_move + 0x00u,
                                (rdram_u32(rdram, player_move + 0x00u) & ~0x80000000u) | 0x20000000u);
                return;
            }
        } else {
            return; /* Running slide within first 50% duration */
        }
    }

    /* Always suppress 180-degree skid/turn-around detection in func_800321D0 */
    const uint32_t mflags = rdram_u32(rdram, player_move + 0x00u);
    rdram_write_u32(rdram, player_move + 0x00u, mflags & ~0x08000000u);
    rdram_write_s16(rdram, player_move + 0xD8u, 0);
    rdram_write_s16(rdram, player_move + 0xDAu, 0);

    const bool blocking = CvlControls_IsBlockHeld();
    float walk_max = rdram_f32(rdram, player_move + 0x28Cu);
    if (!std::isfinite(walk_max) || walk_max < 0.4f || walk_max > 6.0f) {
        walk_max = 1.25f;
    }

    if (blocking && (sub >= 4u && sub <= 10u)) {
        rdram_write_u8(rdram, player_obj + 0x0Au, 0u);
        rdram_write_u8(rdram, player_obj + 0x0Bu, 3u);
    }

    const float stick_mag = rdram_f32(rdram, kAddrPlayerInputMag);
    if (!std::isfinite(stick_mag) || stick_mag < 0.15f) {
        if (blocking) {
            const float vx = rdram_f32(rdram, player_data + 0x34u);
            const float vz = rdram_f32(rdram, player_data + 0x3Cu);
            const float spd = std::hypot(vx, vz);
            const float cap = walk_max * 0.90f;
            if (spd > cap && spd > 1e-4f) {
                const float s = cap / spd;
                rdram_write_f32(rdram, player_data + 0x34u, vx * s);
                rdram_write_f32(rdram, player_data + 0x3Cu, vz * s);
                rdram_write_f32(rdram, player_data + 0x40u, cap);
            }
        }
        return;
    }

    const int16_t world_stick_angle = rdram_s16(rdram, kAddrPlayerInputAngle);

    const bool sprinting = !blocking && CvlControls_IsSprintHeld();
    if (sprinting && sub != 6u) {
        rdram_write_u8(rdram, player_obj + 0x0Au, 0u);
        rdram_write_u8(rdram, player_obj + 0x0Bu, 6u);
    } else if (!blocking && (sub == 7u || sub == 8u || sub == 9u || sub == 10u)) {
        rdram_write_u8(rdram, player_obj + 0x0Au, 0u);
        rdram_write_u8(rdram, player_obj + 0x0Bu, (stick_mag >= 0.65f) ? 6u : 3u);
    }

    /* Rotate existing ground velocity cleanly to the stick's world direction */
    const float vx = rdram_f32(rdram, player_data + 0x34u);
    const float vz = rdram_f32(rdram, player_data + 0x3Cu);
    float spd = std::hypot(vx, vz);
    if (blocking) {
        spd = std::min(spd, walk_max * 0.90f);
    }
    const float angle_rad = static_cast<float>(world_stick_angle) * kS16ToRad;
    rdram_write_f32(rdram, player_data + 0x34u, std::cos(angle_rad) * spd);
    rdram_write_f32(rdram, player_data + 0x3Cu, -std::sin(angle_rad) * spd);
    rdram_write_f32(rdram, player_data + 0x40u, spd);
    rdram_write_s16(rdram, player_move + 0xDCu, world_stick_angle);

    if (!g_lockon.active) {
        rdram_write_s16(rdram, player_fig + 0x5Eu, world_stick_angle);
    }
}

void cvl_hook_player_pre_physics(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    update_hazard_safe_ground(rdram, static_cast<uint32_t>(ctx->r4));
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg))) {
        g_dodge = {};
        g_ledge_grab_cooldown = 0;
        g_ledge_standing_jump_frames = 0;
        g_ledge_jump_boost_pending = false;
        g_air_ctrl_active = false;
        g_slide_active = false;
        g_slide_ticks = 0;
        g_sprint_anim_accum = 0.0f;
        return;
    }

    if (g_ledge_grab_cooldown > 0) {
        g_ledge_grab_cooldown--;
    }

    const uint32_t player_obj = rdram_u32(rdram, kAddrPlayerObjPtr);
    if (player_obj == 0u || player_obj != static_cast<uint32_t>(ctx->r4) || !is_valid_va(player_obj, 0x38u)) {
        return;
    }

    const uint32_t player_fig  = rdram_u32(rdram, kAddrPlayerFigPtr);
    const uint32_t player_data = rdram_u32(rdram, kAddrPlayerDataPtr);
    const uint32_t player_move = rdram_u32(rdram, kAddrPlayerMovePtr);
    if (!is_valid_va(player_fig, 0xB8u) || !is_valid_va(player_data, 0x100u) || !is_valid_va(player_move, 0x2A0u)) {
        g_dodge = {};
        g_air_ctrl_active = false;
        g_slide_active = false;
        g_slide_ticks = 0;
        g_sprint_anim_accum = 0.0f;
        return;
    }

    uint8_t action_state = 0u;
    const bool active_player = is_player_gameplay_active(rdram, player_obj, &action_state);
    if (g_overlay_open.load(std::memory_order_acquire) ||
        CvlControls_IsMenuMode() ||
        rdram_s16(rdram, kAddrPauseMenuMode) != 0 ||
        (rdram_u32(rdram, kAddrCutsceneFreeze) & 0x31u) != 0u ||
        !active_player) {
        g_dodge.active = false;
        g_dodge.frame = 0;
        g_dodge.cooldown = 0;
        g_ledge_grab_cooldown = 0;
        g_ledge_standing_jump_frames = 0;
        g_ledge_jump_boost_pending = false;
        g_air_ctrl_active = false;
        g_slide_active = false;
        g_slide_ticks = 0;
        g_sprint_anim_accum = 0.0f;
        return;
    }

    uint8_t sub = rdram_u8(rdram, player_obj + 0x0Bu);
    if (g_ledge_standing_jump_frames > 0) {
        g_ledge_standing_jump_frames--;
        if (action_state == 7u && sub == 0u) {
            rdram_write_u8(rdram, player_obj + 0x0Au, 0u);
            rdram_write_u8(rdram, player_obj + 0x0Bu, 1u);
            rdram_write_f32(rdram, player_data + 0x34u, 0.0f);
            rdram_write_f32(rdram, player_data + 0x3Cu, 0.0f);
            rdram_write_f32(rdram, player_data + 0x40u, 0.0f);
            g_ledge_standing_jump_frames = 0;
        }
    }

    if (g_ledge_jump_boost_pending) {
        if (action_state == 7u && sub == 2u) {
            const float cur_vy = rdram_f32(rdram, player_data + 0x38u);
            if (std::isfinite(cur_vy) && cur_vy > 0.0f) {
                rdram_write_f32(rdram, player_data + 0x38u, cur_vy * 1.18f);
            }
            g_ledge_jump_boost_pending = false;
        } else if (action_state != 7u && action_state != 8u) {
            g_ledge_jump_boost_pending = false;
        }
    }

    const bool grounded = (rdram_u32(rdram, kAddrGroundFlags) & 0x10u) != 0u;
    const bool blocking = CvlControls_IsBlockHeld();

    float walk_max = rdram_f32(rdram, player_move + 0x28Cu);
    if (!std::isfinite(walk_max) || walk_max < 0.25f || walk_max > 6.0f) {
        walk_max = 20.0f / 30.0f;
    }
    float max_run = rdram_f32(rdram, player_move + 0x29Cu);
    if (!std::isfinite(max_run) || max_run < 0.5f || max_run > 15.0f) {
        max_run = walk_max * 2.75f;
    }

    const bool airborne_jump_sub = (action_state == 7u) &&
        (sub == 2u || sub == 3u || sub == 6u || sub == 7u ||
         sub == 10u || sub == 11u || sub == 14u || sub == 15u);
    const bool airborne_fall_sub = (action_state == 5u) && (sub == 1u || sub == 2u);
    if (grounded || (!airborne_jump_sub && !airborne_fall_sub)) {
        g_air_ctrl_active = false;
    } else if (airborne_fall_sub) {
        (void)apply_guided_air_control(rdram, player_obj, false, true);
    }

    const float px = rdram_f32(rdram, player_fig + 0x50u);
    const float py = rdram_f32(rdram, player_fig + 0x54u);
    const float pz = rdram_f32(rdram, player_fig + 0x58u);

    if (g_lockon.active) {
        bool boss_arena = false;
        const uint32_t cam_node = rdram_u32(rdram, kAddrCameraMgrNode);
        if (is_valid_va(cam_node, 0x38u)) {
            const uint32_t ctrl = rdram_u32(rdram, cam_node + kCamNodeCtrlPtr);
            if (is_valid_va(ctrl, 0x588u)) {
                boss_arena = is_boss_cam_submode(rdram_s32(rdram, ctrl + kCtrlSubMode));
            }
        }
        float acq_dist = 240.0f, break_dist = 520.0f, max_dy = 110.0f;
        compute_lockon_ranges(rdram, player_move, boss_arena, &acq_dist, &break_dist, &max_dy);
        if (validate_or_update_lockon_target(rdram, px, py, pz, break_dist, max_dy)) {
            sync_lockon_sensor_slots(rdram, true);
        } else {
            g_lockon.wait_for_release = true;
        }
    }

    g_dodge.active = false;
    (void)CvlControls_ConsumeDodgeEdge();

    const bool slide_pressed = CvlControls_ConsumeSlideEdge();
    const bool sprinting = !blocking && CvlControls_IsSprintHeld();
    const bool in_slide = (action_state == 10u) && (sub == 11u || sub == 12u);
    bool just_started_slide = false;

    if (slide_pressed && grounded && !blocking && !in_slide &&
        (action_state == 1u || action_state == 10u)) {
        const float smag = rdram_f32(rdram, kAddrPlayerInputMag);
        const int16_t slide_angle = (std::isfinite(smag) && smag >= 0.15f)
                                        ? rdram_s16(rdram, kAddrPlayerInputAngle)
                                        : rdram_s16(rdram, player_fig + 0x5Eu);
        const float cur_vx = rdram_f32(rdram, player_data + 0x34u);
        const float cur_vz = rdram_f32(rdram, player_data + 0x3Cu);
        const float cur_spd = std::hypot(cur_vx, cur_vz);
        const float launch_spd = std::clamp(std::max(cur_spd, max_run), max_run, max_run * 1.15f);
        const float slide_rad = s16_to_rad(slide_angle);

        rdram_write_f32(rdram, player_data + 0x34u, std::cos(slide_rad) * launch_spd);
        rdram_write_f32(rdram, player_data + 0x3Cu, -std::sin(slide_rad) * launch_spd);
        rdram_write_f32(rdram, player_data + 0x40u, launch_spd);
        rdram_write_s16(rdram, player_fig + 0x5Eu, slide_angle);
        rdram_write_s16(rdram, player_move + 0xDCu, slide_angle);
        rdram_write_u32(rdram, player_move + 0x00u,
                        rdram_u32(rdram, player_move + 0x00u) & ~0x20000000u);
        rdram_write_u32(rdram, player_move + 0x04u,
                        rdram_u32(rdram, player_move + 0x04u) & ~0xC0000000u);
        rdram_write_u8(rdram, player_obj + 0x08u, 0u);
        rdram_write_u8(rdram, player_obj + 0x09u, 10u);
        rdram_write_u8(rdram, player_obj + 0x0Au, 0u);
        rdram_write_u8(rdram, player_obj + 0x0Bu, 11u);

        g_slide_active = true;
        g_slide_ticks = 0;
        g_slide_start_time = std::chrono::steady_clock::now();
        just_started_slide = true;
    } else if (!in_slide) {
        g_slide_active = false;
        g_slide_ticks = 0;
    }

    if (g_lockon.active) {
        const float target_yaw_rad = std::atan2(-(g_lockon.target_z - pz), g_lockon.target_x - px);
        const int16_t target_yaw_s16 = rad_to_s16(target_yaw_rad);

        if ((action_state == 1u || action_state == 7u || action_state == 9u || action_state == 10u) &&
            !in_slide && !just_started_slide) {
            rdram_write_s16(rdram, player_fig + 0x5Eu, target_yaw_s16);
        }

        if (grounded && action_state == 10u && !in_slide && !just_started_slide) {
            if (blocking && (sub >= 4u && sub <= 6u)) {
                rdram_write_u8(rdram, player_obj + 0x0Au, 0u);
                rdram_write_u8(rdram, player_obj + 0x0Bu, 3u);
            }

            const float stick_mag = rdram_f32(rdram, kAddrPlayerInputMag);
            if (std::isfinite(stick_mag) && stick_mag >= 0.15f) {
                if (sprinting && sub != 6u) {
                    rdram_write_u8(rdram, player_obj + 0x0Au, 0u);
                    rdram_write_u8(rdram, player_obj + 0x0Bu, 6u);
                    sub = 6u;
                }
                const int16_t world_stick_angle = rdram_s16(rdram, kAddrPlayerInputAngle);
                rdram_write_s16(rdram, player_move + 0xDCu, world_stick_angle);

                const float vx = rdram_f32(rdram, player_data + 0x34u);
                const float vz = rdram_f32(rdram, player_data + 0x3Cu);
                float spd = std::hypot(vx, vz);
                if (blocking) {
                    spd = std::min(spd, walk_max * 0.90f);
                }
                const float angle_rad = static_cast<float>(world_stick_angle) * kS16ToRad;
                rdram_write_f32(rdram, player_data + 0x34u, std::cos(angle_rad) * spd);
                rdram_write_f32(rdram, player_data + 0x3Cu, -std::sin(angle_rad) * spd);
                rdram_write_f32(rdram, player_data + 0x40u, spd);
            } else if (blocking) {
                const float vx = rdram_f32(rdram, player_data + 0x34u);
                const float vz = rdram_f32(rdram, player_data + 0x3Cu);
                const float spd = std::hypot(vx, vz);
                const float cap = walk_max * 0.90f;
                if (spd > cap && spd > 1e-4f) {
                    const float s = cap / spd;
                    rdram_write_f32(rdram, player_data + 0x34u, vx * s);
                    rdram_write_f32(rdram, player_data + 0x3Cu, vz * s);
                    rdram_write_f32(rdram, player_data + 0x40u, cap);
                }
            }
            rdram_write_s16(rdram, player_fig + 0x5Eu, target_yaw_s16);
        }
    } else if (grounded && !in_slide && !just_started_slide && (action_state == 1u || action_state == 10u)) {
        if (blocking && action_state == 10u && (sub >= 4u && sub <= 6u)) {
            rdram_write_u8(rdram, player_obj + 0x0Au, 0u);
            rdram_write_u8(rdram, player_obj + 0x0Bu, 3u);
        }

        const float stick_mag = rdram_f32(rdram, kAddrPlayerInputMag);
        if (std::isfinite(stick_mag) && stick_mag >= 0.15f) {
            if (sprinting && action_state == 10u && sub != 6u) {
                rdram_write_u8(rdram, player_obj + 0x0Au, 0u);
                rdram_write_u8(rdram, player_obj + 0x0Bu, 6u);
                sub = 6u;
            }
            const int16_t world_stick_angle = rdram_s16(rdram, kAddrPlayerInputAngle);
            rdram_write_s16(rdram, player_fig + 0x5Eu, world_stick_angle);
            rdram_write_s16(rdram, player_move + 0xDCu, world_stick_angle);

            if (action_state == 10u) {
                const float vx = rdram_f32(rdram, player_data + 0x34u);
                const float vz = rdram_f32(rdram, player_data + 0x3Cu);
                float spd = std::hypot(vx, vz);
                if (blocking) {
                    spd = std::min(spd, walk_max * 0.90f);
                }
                const float angle_rad = static_cast<float>(world_stick_angle) * kS16ToRad;
                rdram_write_f32(rdram, player_data + 0x34u, std::cos(angle_rad) * spd);
                rdram_write_f32(rdram, player_data + 0x3Cu, -std::sin(angle_rad) * spd);
                rdram_write_f32(rdram, player_data + 0x40u, spd);
            }
        } else if (blocking && action_state == 10u) {
            const float vx = rdram_f32(rdram, player_data + 0x34u);
            const float vz = rdram_f32(rdram, player_data + 0x3Cu);
            const float spd = std::hypot(vx, vz);
            const float cap = walk_max * 0.90f;
            if (spd > cap && spd > 1e-4f) {
                const float s = cap / spd;
                rdram_write_f32(rdram, player_data + 0x34u, vx * s);
                rdram_write_f32(rdram, player_data + 0x3Cu, vz * s);
                rdram_write_f32(rdram, player_data + 0x40u, cap);
            }
        }
    }
}

int cvl_hook_air_control_standing(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return 0;
    return apply_guided_air_control(rdram, static_cast<uint32_t>(ctx->r4), false, false) ? 1 : 0;
}

int cvl_hook_air_control_running(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return 0;
    return apply_guided_air_control(rdram, static_cast<uint32_t>(ctx->r4), true, false) ? 1 : 0;
}

static void resolve_active_boss_identity(uint8_t *rdram, recomp_context *ctx, uint32_t target_hp_ptr) {
    if (!rdram || !ctx) return;

    static constexpr uint16_t kBossOids[] = {
        0x002Cu, 0x00AEu, 0x00AFu, 0x00B2u, 0x00B3u, 0x00B6u, 0x00B7u, 0x00B9u,
        0x00BBu, 0x00C0u, 0x00C6u, 0x00C7u, 0x00C9u, 0x00CAu, 0x00CBu, 0x00CCu,
        0x00CFu, 0x00D2u, 0x00D4u, 0x00D5u, 0x00D6u, 0x00D7u, 0x00D8u, 0x00D9u,
        0x00DAu, 0x00DBu, 0x00DCu, 0x00E9u
    };

    const int16_t map_id = rdram_s16(rdram, kAddrMapId);
    uint32_t exact_obj = 0u, exact_atari = 0u;
    uint16_t exact_oid = 0u;
    uint32_t first_obj = 0u, first_atari = 0u;
    uint16_t first_oid = 0u;

    for (uint16_t oid : kBossOids) {
        recomp_context call_ctx{};
        call_ctx.r28 = ctx->r28;
        call_ctx.r29 = ctx->r29;
        call_ctx.r4  = static_cast<gpr>(0x2000u | oid);
        func_80002560(rdram, &call_ctx);
        uint32_t obj = static_cast<uint32_t>(call_ctx.r2);
        if (!is_valid_va(obj, 0x38u)) {
            call_ctx.r28 = ctx->r28;
            call_ctx.r29 = ctx->r29;
            call_ctx.r4  = static_cast<gpr>(oid);
            func_80002560(rdram, &call_ctx);
            obj = static_cast<uint32_t>(call_ctx.r2);
        }
        if (!is_valid_va(obj, 0x38u)) continue;

        const uint32_t data = rdram_u32(rdram, obj + 0x34u);
        const uint32_t atari = is_valid_va(data, 8u) ? rdram_u32(rdram, data + 0x04u) : 0u;
        const uint32_t valid_atari = is_valid_va(atari, CVL_ATARI_ENTRY_STRIDE) ? atari : 0u;

        if (first_obj == 0u) {
            first_obj = obj;
            first_atari = valid_atari;
            first_oid = oid;
        }
        if (target_hp_ptr != 0u) {
            if (valid_atari != 0u && (valid_atari + 0x08u) == target_hp_ptr) {
                exact_obj = obj;
                exact_atari = valid_atari;
                exact_oid = oid;
                break;
            }
            if (is_valid_va(data, 0x200u) && target_hp_ptr >= data && target_hp_ptr < (data + 0x200u)) {
                exact_obj = obj;
                exact_atari = valid_atari;
                exact_oid = oid;
                break;
            }
        }
    }

    if (exact_obj != 0u) {
        CvlBossBarFade_SetBossTarget(&g_boss_bar_fade, exact_obj, exact_atari, exact_oid, map_id);
    } else if (first_obj != 0u) {
        CvlBossBarFade_SetBossTarget(&g_boss_bar_fade, first_obj, first_atari, first_oid, map_id);
    } else {
        CvlBossBarFade_SetBossTarget(&g_boss_bar_fade, 0u, 0u, 0u, map_id);
    }
}

void cvl_hook_boss_bar_activate(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const uint32_t target_hp_ptr = static_cast<uint32_t>(ctx->r5);
    CvlBossBarFade_Reset(&g_boss_bar_fade);
    g_boss_bar_fade.last_target_hp_ptr = target_hp_ptr;
    resolve_active_boss_identity(rdram, ctx, target_hp_ptr);
}

void cvl_hook_boss_report_ai_invuln_228(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const uint32_t boss_data = static_cast<uint32_t>(ctx->r6);
    if (!is_valid_va(boss_data, 8u)) return;
    const uint32_t flags = rdram_u32(rdram, boss_data + 0x0u);
    const uint32_t atari = rdram_u32(rdram, boss_data + 0x4u);
    CvlBossBarFade_ReportAiInvulnLive(
        &g_boss_bar_fade, atari, boss_data + 0x0u, 0x60040000u,
        CVL_AI_INVULN_U32_MASK_NONZERO, (flags & 0x60040000u) != 0u);
}

void cvl_hook_boss_report_ai_invuln_232(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const uint32_t boss_data = static_cast<uint32_t>(ctx->r6);
    if (!is_valid_va(boss_data, 8u)) return;
    const uint32_t flags = rdram_u32(rdram, boss_data + 0x0u);
    const uint32_t atari = rdram_u32(rdram, boss_data + 0x4u);
    CvlBossBarFade_ReportAiInvulnLive(
        &g_boss_bar_fade, atari, boss_data + 0x0u, 0x80000000u,
        CVL_AI_INVULN_U32_MASK_NONZERO, (flags & 0x80000000u) != 0u);
}

void cvl_hook_boss_report_ai_invuln_235(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const uint32_t atari = static_cast<uint32_t>(ctx->r16);
    const uint32_t boss_data = static_cast<uint32_t>(ctx->r18);
    if (!is_valid_va(atari, CVL_ATARI_ENTRY_STRIDE) || !is_valid_va(boss_data, 4u)) return;
    const uint32_t flags = rdram_u32(rdram, boss_data + 0x0u);
    CvlBossBarFade_ReportAiInvulnLive(
        &g_boss_bar_fade, atari, boss_data + 0x0u, 0x00200000u,
        CVL_AI_INVULN_U32_MASK_NONZERO, (flags & 0x00200000u) != 0u);
}

void cvl_hook_boss_report_ai_invuln_253(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const uint32_t boss_data = static_cast<uint32_t>(ctx->r8);
    const uint32_t atari = static_cast<uint32_t>(ctx->r2);
    if (!is_valid_va(boss_data, 8u)) return;
    const uint32_t flags = rdram_u32(rdram, boss_data + 0x0u);
    CvlBossBarFade_ReportAiInvulnLive(
        &g_boss_bar_fade, is_valid_va(atari, CVL_ATARI_ENTRY_STRIDE) ? atari : 0u,
        boss_data + 0x0u, 0xA0004000u,
        CVL_AI_INVULN_U32_MASK_NONZERO, (flags & 0xA0004000u) != 0u);
}

void cvl_hook_boss_report_ai_invuln_268(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const uint32_t state_ptr = static_cast<uint32_t>(ctx->r3);
    const uint32_t boss_data = static_cast<uint32_t>(ctx->r8);
    if (!is_valid_va(state_ptr, 8u) || !is_valid_va(boss_data, 8u)) return;
    const uint32_t atari = rdram_u32(rdram, boss_data + 0x4u);
    const uint16_t phase = rdram_u16(rdram, state_ptr + 0x4u);
    CvlBossBarFade_ReportAiInvulnLive(
        &g_boss_bar_fade, is_valid_va(atari, CVL_ATARI_ENTRY_STRIDE) ? atari : 0u,
        state_ptr + 0x4u, 3u,
        CVL_AI_INVULN_U16_LT_VAL, phase < 3u);
}

void cvl_hook_boss_report_ai_invuln_298(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const uint32_t work = static_cast<uint32_t>(ctx->r16);
    const uint32_t atari = static_cast<uint32_t>(ctx->r4);
    if (!is_valid_va(work, 0x84u)) return;
    const int16_t invuln = rdram_s16(rdram, work + 0x80u);
    CvlBossBarFade_ReportAiInvulnLive(
        &g_boss_bar_fade, is_valid_va(atari, CVL_ATARI_ENTRY_STRIDE) ? atari : 0u,
        work + 0x80u, 0u,
        CVL_AI_INVULN_S16_NONZERO, invuln != 0);
}

void cvl_hook_boss_report_ai_invuln_299(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const uint32_t work = static_cast<uint32_t>(ctx->r16);
    const uint32_t atari = static_cast<uint32_t>(ctx->r6);
    if (!is_valid_va(work, 0x90u)) return;
    const int8_t invuln = rdram_s8(rdram, work + 0x8Du);
    CvlBossBarFade_ReportAiInvulnLive(
        &g_boss_bar_fade, is_valid_va(atari, CVL_ATARI_ENTRY_STRIDE) ? atari : 0u,
        work + 0x8Du, 0u,
        CVL_AI_INVULN_S8_NONZERO, invuln != 0);
}

void cvl_hook_target_lock_pre(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const uint32_t cb_node = static_cast<uint32_t>(ctx->r4);
    if (is_valid_va(cb_node, 0x28u)) {
        g_reticle_marker_va = rdram_u32(rdram, cb_node + 0x24u);
    }
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg))) return;
    if (g_lockon.active && g_lockon.target_obj != 0u) {
        sync_lockon_sensor_slots(rdram, true);
    }
}

void cvl_hook_target_lock_post(uint8_t *rdram, recomp_context *ctx) {
    (void)ctx;
    if (!rdram) return;
    const CvlControlConfig cfg = snapshot_config();
    if (!is_twin_stick_profile(CvlControls_GetEffectiveProfile(&cfg))) return;
    if (!g_lockon.active) {
        suppress_native_auto_targets(rdram);
    } else {
        sync_lockon_sensor_slots(rdram, true);
    }
}

static void publish_boss_hud_inactive() {
    std::lock_guard<std::mutex> lock(g_boss_hud_mutex);
    g_boss_hud_snap.active = false;
    g_boss_hud_snap.vis_alpha = 0.0f;
}

void cvl_hook_boss_bar_invincible_fade(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const uint32_t node = static_cast<uint32_t>(ctx->r17);
    if (!is_valid_va(node, 0x74u)) {
        CvlBossBarFade_Reset(&g_boss_bar_fade);
        publish_boss_hud_inactive();
        return;
    }

    const uint32_t shared    = rdram_u32(rdram, node + 0x70u);
    const uint32_t frame     = rdram_u32(rdram, node + 0x28u);
    const uint32_t bar_main  = rdram_u32(rdram, node + 0x4Cu);
    const uint32_t bar_trail = rdram_u32(rdram, node + 0x50u);
    const int8_t bar_fade_state = rdram_s8(rdram, node + 0x6Du);

    if (!is_valid_va(shared, 0x28u) || !is_valid_va(frame, 0x20u) ||
        !is_valid_va(bar_main, 0x20u) || !is_valid_va(bar_trail, 0x20u)) {
        CvlBossBarFade_Reset(&g_boss_bar_fade);
        publish_boss_hud_inactive();
        return;
    }

    const uint8_t shared_flags = rdram_u8(rdram, shared + 0x00u);
    const uint32_t pause_flags = rdram_u32(rdram, kAddrCutsceneFreeze);
    /* Gate on shared_flags active (0x04) instead of frame_flags < 0 so hiding the
     * vanilla N64 boss bar (setting 0x8000) never stops our update loop! */
    if ((shared_flags & 0x04u) == 0u || (shared_flags & 0x41u) != 0u) {
        publish_boss_hud_inactive();
        return;
    }
    if ((pause_flags & 1u) != 0u || CvlTwinStickCamera_IsOverlayOpen()) {
        return;
    }

    const uint32_t target_hp_ptr = rdram_u32(rdram, shared + 0x18u);
    if (target_hp_ptr == 0u || !is_valid_va(target_hp_ptr, 2u)) {
        CvlBossBarFade_Reset(&g_boss_bar_fade);
        publish_boss_hud_inactive();
        return;
    }

    const int16_t cur_hp = rdram_s16(rdram, target_hp_ptr);
    if (cur_hp <= 0 || bar_fade_state != 0) {
        CvlBossBarFade_Reset(&g_boss_bar_fade);
        g_boss_bar_fade.last_target_hp_ptr = target_hp_ptr;
        publish_boss_hud_inactive();
        return;
    }

    if (target_hp_ptr != g_boss_bar_fade.last_target_hp_ptr) {
        CvlBossBarFade_Reset(&g_boss_bar_fade);
        g_boss_bar_fade.last_target_hp_ptr = target_hp_ptr;
        resolve_active_boss_identity(rdram, ctx, target_hp_ptr);
    } else if (g_boss_bar_fade.boss_name[0] == '\0') {
        resolve_active_boss_identity(rdram, ctx, target_hp_ptr);
    }

    float frame_rate = rdram_f32(rdram, kAddrFrameRate);
    if (!std::isfinite(frame_rate) || frame_rate <= 0.0f) {
        frame_rate = 30.0f;
    } else {
        frame_rate = std::clamp(frame_rate, 15.0f, 120.0f);
    }
    const float dt_sec = 1.0f / frame_rate;

    const bool vulnerable = CvlBossBarFade_IsBossVulnerable(&g_boss_bar_fade, rdram, target_hp_ptr);
    const uint8_t alpha   = CvlBossBarFade_Step(&g_boss_bar_fade, vulnerable, dt_sec);
    CvlBossBarFade_TickAiInvulnAge(&g_boss_bar_fade);

    const int16_t max_hp = std::max<int16_t>(1, rdram_s16(rdram, shared + 0x1Cu));
    const float trail_hp = rdram_f32(rdram, shared + 0x24u);

    {
        std::lock_guard<std::mutex> lock(g_boss_hud_mutex);
        g_boss_hud_snap.active = true;
        g_boss_hud_snap.vulnerable = vulnerable;
        g_boss_hud_snap.cur_hp = cur_hp;
        g_boss_hud_snap.max_hp = max_hp;
        g_boss_hud_snap.trail_hp = std::isfinite(trail_hp) ? trail_hp : static_cast<float>(cur_hp);
        g_boss_hud_snap.vis_alpha = g_boss_bar_fade.vis_alpha;
        g_boss_hud_snap.boss_oid = g_boss_bar_fade.boss_oid;
        g_boss_hud_last_frame = g_hud_frame_counter.load(std::memory_order_relaxed);
        std::strncpy(g_boss_hud_snap.name, g_boss_bar_fade.boss_name, sizeof(g_boss_hud_snap.name) - 1);
        g_boss_hud_snap.name[sizeof(g_boss_hud_snap.name) - 1] = '\0';
    }

    if (CvlHudRenderer_IsReady()) {
        /* Hide vanilla tiny N64 boss bar cleanly so only the Dark Souls bar renders */
        rdram_write_u16(rdram, frame + 0x00u, static_cast<uint16_t>(rdram_u16(rdram, frame + 0x00u) | 0x8000u));
        rdram_write_u16(rdram, bar_main + 0x00u, static_cast<uint16_t>(rdram_u16(rdram, bar_main + 0x00u) | 0x8000u));
        rdram_write_u16(rdram, bar_trail + 0x00u, static_cast<uint16_t>(rdram_u16(rdram, bar_trail + 0x00u) | 0x8000u));
        rdram_write_u8(rdram, frame + 0x1Bu, 0u);
        rdram_write_u8(rdram, bar_main + 0x1Bu, 0u);
        rdram_write_u8(rdram, bar_trail + 0x1Bu, 0u);
    } else {
        rdram_write_u8(rdram, frame + 0x1Bu, alpha);
        rdram_write_u8(rdram, bar_main + 0x1Bu, alpha);
        rdram_write_u8(rdram, bar_trail + 0x1Bu, alpha);
    }
}

void CvlTwinStickCamera_GetBossHudSnapshot(CvlHudBossSnapshot *out_snap) {
    if (!out_snap) return;
    const uint64_t cur_frame = g_hud_frame_counter.fetch_add(1u, std::memory_order_relaxed) + 1u;
    std::lock_guard<std::mutex> lock(g_boss_hud_mutex);
    if (g_boss_hud_snap.active && cur_frame > g_boss_hud_last_frame + 12u) {
        g_boss_hud_snap.active = false;
        g_boss_hud_snap.vis_alpha = 0.0f;
    }
    *out_snap = g_boss_hud_snap;
}

void cvl_hook_player_death_guard(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx || ctx->r2 == 0) {
        return;
    }
    const uint32_t player_obj = rdram_u32(rdram, kAddrPlayerObjPtr);
    if (try_execute_hazard_rescue(rdram, ctx, player_obj, false)) {
        ctx->r2 = 0;
    }
}

} // extern "C"
