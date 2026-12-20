#ifndef CVL_PORT_CONTROLS_H
#define CVL_PORT_CONTROLS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CVL_MAX_PADS 4
#define CVL_N64_STICK_MAX 85
#define CVL_SLIDE_SPRINT_HOLD_MS 150u

/* N64 controller button bitmasks (OSContPad.button) */
#define CVL_N64_C_RIGHT    0x0001u
#define CVL_N64_C_LEFT     0x0002u
#define CVL_N64_C_DOWN     0x0004u
#define CVL_N64_C_UP       0x0008u
#define CVL_N64_R          0x0010u
#define CVL_N64_L          0x0020u
#define CVL_N64_DPAD_RIGHT 0x0100u
#define CVL_N64_DPAD_LEFT  0x0200u
#define CVL_N64_DPAD_DOWN  0x0400u
#define CVL_N64_DPAD_UP    0x0800u
#define CVL_N64_START      0x1000u
#define CVL_N64_Z          0x2000u
#define CVL_N64_B          0x4000u
#define CVL_N64_A          0x8000u

typedef enum {
    CVL_PROFILE_CLASSIC = 0,
    CVL_PROFILE_RETRO_N64 = 0,
    CVL_PROFILE_MODERN = 1,
    CVL_PROFILE_MODERN_TWIN_STICK = 1,
    CVL_PROFILE_MKB = 2,
    CVL_PROFILE_MOUSE_KEYBOARD = 2,
    CVL_PROFILE_CUSTOM = 3,
    CVL_PROFILE_COUNT = 4
} CvlControlProfile;

typedef enum {
    CVL_INPUT_DEVICE_CONTROLLER = 0,
    CVL_INPUT_DEVICE_MKB = 1
} CvlInputDevice;

typedef enum {
    CVL_KB_STICK_UP = 0,
    CVL_KB_STICK_DOWN = 1,
    CVL_KB_STICK_LEFT = 2,
    CVL_KB_STICK_RIGHT = 3,
    CVL_KB_A = 4,
    CVL_KB_B = 5,
    CVL_KB_C_UP = 6,
    CVL_KB_C_DOWN = 7,
    CVL_KB_C_LEFT = 8,
    CVL_KB_C_RIGHT = 9,
    CVL_KB_Z = 10,
    CVL_KB_R = 11,
    CVL_KB_L = 12,
    CVL_KB_START = 13,
    CVL_KB_DPAD_UP = 14,
    CVL_KB_DPAD_DOWN = 15,
    CVL_KB_DPAD_LEFT = 16,
    CVL_KB_DPAD_RIGHT = 17,
    CVL_KB_COUNT = 18
} CvlKbAction;

typedef enum {
    CVL_BIND_NONE = 0,
    CVL_BIND_GC_BUTTON = 1,
    CVL_BIND_GC_AXIS = 2,
    CVL_BIND_JOY_BUTTON = 3,
    CVL_BIND_JOY_AXIS = 4,
    CVL_BIND_JOY_HAT = 5,
    CVL_BIND_KEY = 6
} CvlBindSourceType;

typedef enum {
    CVL_DODGE_NONE = 0,
    CVL_DODGE_FORWARD = 1,
    CVL_DODGE_BACK = 2,
    CVL_DODGE_LEFT = 3,
    CVL_DODGE_RIGHT = 4
} CvlDodgeDirection;

typedef struct {
    uint8_t source_type;
    int16_t index;
    int8_t direction;
} CvlCustomBinding;

typedef enum {
    CVL_MKB_MOVE_FORWARD = 0,
    CVL_MKB_MOVE_BACKWARD = 1,
    CVL_MKB_MOVE_LEFT = 2,
    CVL_MKB_MOVE_RIGHT = 3,
    CVL_MKB_JUMP = 4,
    CVL_MKB_PRIMARY_ATTACK = 5,
    CVL_MKB_CLOSE_ATTACK = 6,
    CVL_MKB_SUB_WEAPON = 7,
    CVL_MKB_SLIDE_SPRINT = 8,
    CVL_MKB_USE_PICKUP = 9,
    CVL_MKB_WALK_BLOCK = 10,
    CVL_MKB_LOCK_ON = 11,
    CVL_MKB_TRANSFORM = 12,
    CVL_MKB_CAMERA_MODE = 13,
    CVL_MKB_PAUSE = 14,
    CVL_MKB_ACTION_COUNT = 15
} CvlMkbAction;

typedef enum {
    CVL_MKB_BIND_NONE = 0,
    CVL_MKB_BIND_KEY = 1,
    CVL_MKB_BIND_MOUSE_BUTTON = 2
} CvlMkbBindType;

typedef struct {
    uint8_t type;   /* CvlMkbBindType */
    int16_t code;   /* SDL_Scancode when KEY, SDL_BUTTON_* when MOUSE_BUTTON */
} CvlMkbBinding;

typedef struct {
    char profile_name[32];
    bool classic_controls;
    bool custom_controls;
    char input_api[16];
    bool swap_z_and_l;
    bool swap_left_stick_and_dpad;
    float stick_deadzone;
    float c_stick_threshold;
    float trigger_threshold;
    float dpad_axis_threshold;
    float twin_stick_sensitivity;
    float mouse_sensitivity;
    bool invert_look_x;
    bool invert_look_y;
    bool rumble_enabled;
    CvlCustomBinding custom_bindings[CVL_KB_COUNT];
    /* Action-adventure MKB rebinds loaded from settings.json controls.action_bindings[]. */
    CvlMkbBinding mkb_bindings[CVL_MKB_ACTION_COUNT];
} CvlControlConfig;

typedef struct {
    float lx;
    float ly;
    float rx;
    float ry;
    float lt;
    float rt;
    bool a;
    bool b;
    bool x;
    bool y;
    bool lb;
    bool rb;
    bool start;
    bool back_select;
    bool dpad_up;
    bool dpad_down;
    bool dpad_left;
    bool dpad_right;
    bool l3;
    bool r3;
} CvlXboxInput;

typedef struct {
    uint16_t buttons;
    int8_t stick_x;
    int8_t stick_y;
    uint8_t errnum;
} CvlN64Pad;

typedef struct {
    uint8_t gc_buttons[24];
    float gc_axes[8];
    uint8_t joy_buttons[32];
    float joy_axes[16];
    uint8_t joy_hats[4];
    uint8_t key_down[512];
} CvlRawControllerSnapshot;

typedef struct {
    bool prev_down;
    bool holding;
    bool sprint_active;
    bool suppress_until_release;
    uint64_t press_time_ms;
} CvlSlideSprintState;

typedef struct {
    float move_x;
    float move_y;
    float right_stick_x;
    float right_stick_y;
    float mouse_dx;
    float mouse_dy;
    float mouse_norm_x;
    float mouse_norm_y;
    bool fire_held;
    bool aim_held;
    bool jump_held;
    bool crouch_held;
    bool use_held;
    bool reload_held;
    bool pause_held;
    bool switch_weapon_gadget_edge;
    bool objectives_edge;
    bool menu_accept_edge;
    bool menu_back_edge;
    bool mouse_lmb_held;
    bool mouse_rmb_held;
    bool block_held;
    bool dodge_edge;
    bool lockon_toggle_edge;
    bool lockon_held;
    bool lockon_press_edge;
    bool recenter_edge;
    bool slide_edge;
    bool sprint_held;
    int weapon_cycle_delta;
    int gadget_cycle_delta;
    int target_cycle_delta;
} CvlModernInputState;

typedef struct {
    float yaw_vel;
    float pitch_vel;
    float accel_ramp;
    float last_dir_x;
    float last_dir_y;
} CvlTwinStickCamState;

typedef struct {
    float air_cap;
    float takeoff_speed;
    float launch_yaw_rad;
    bool has_launch_momentum;
    bool is_running_jump;
    bool is_fall;
} CvlAirControlState;

typedef struct {
    float stick_dir_x;
    float stick_dir_z;
    float stick_mag;
    int16_t stick_angle;
    float walk_max;
    float max_run;
    float fps;
    bool preserve_yaw;
} CvlAirControlInput;

void CvlControls_Init(void);
void CvlControls_Shutdown(void);
void CvlControls_InitDefaultConfig(CvlControlConfig *cfg);
void CvlControls_InitDefaultCustomBindings(CvlCustomBinding bindings[CVL_KB_COUNT]);
void CvlControls_InitDefaultMkbBindings(CvlMkbBinding bindings[CVL_MKB_ACTION_COUNT]);
const char *CvlControls_GetMkbActionId(int action);
const char *CvlControls_GetMkbActionName(int action);
bool CvlControls_ParseMkbBindingString(const char *str, CvlMkbBinding *out);
void CvlControls_FormatMkbBinding(const CvlMkbBinding *b, char *buf, int buf_size);

CvlControlProfile CvlControls_ParseProfile(const char *profile_name);
const char *CvlControls_ProfileDisplayName(CvlControlProfile profile);
void CvlControls_SetOverlayOpen(bool open);
void CvlControls_SetActiveInputDevice(CvlInputDevice device);
CvlInputDevice CvlControls_GetActiveInputDevice(void);
void CvlControls_NoteControllerActivity(void);
void CvlControls_NoteMkbActivity(void);
CvlControlProfile CvlControls_GetEffectiveProfile(const CvlControlConfig *cfg);
const char *CvlControls_ActiveModeDisplayName(const CvlControlConfig *cfg);
const char *CvlControls_GetN64ActionName(int kb_action);
const char *CvlControls_BindSourceTypeToStr(uint8_t source_type);
uint8_t CvlControls_ParseBindSourceType(const char *str);
void CvlControls_FormatBinding(const CvlCustomBinding *b, char *buf, int buf_size);

float CvlControls_ComputeEffectiveMouseSens(float base_sensitivity, bool aiming);
void CvlControls_ApplyRadialDeadzone(float x, float y, float deadzone, float *out_x, float *out_y);
void CvlControls_StepTwinStickCameraVel(float rx,
                                        float ry,
                                        float sensitivity,
                                        bool invert_x,
                                        bool invert_y,
                                        CvlTwinStickCamState *state,
                                        float *out_yaw_vel,
                                        float *out_pitch_vel);
bool CvlControls_IsBlockHeld(void);
bool CvlControls_ConsumeDodgeEdge(void);
bool CvlControls_ConsumeLockOnToggleEdge(void);
bool CvlControls_IsLockOnHeld(void);
bool CvlControls_ConsumeLockOnPressEdge(void);
bool CvlControls_ConsumeRecenterEdge(void);
void CvlControls_ClampBlockWalkStick(int8_t *inout_x, int8_t *inout_y);
CvlDodgeDirection CvlControls_ClassifyDodgeDirection(float stick_x, float stick_y, bool locked_on);
int16_t CvlControls_ComputeBlockedDamage(int16_t raw_dmg, bool is_man_beast);
int16_t CvlControls_DegToS16Angle(float deg);
int16_t CvlControls_LerpS16Angle(int16_t from, int16_t to, float t);
bool CvlControls_ShouldCaptureRelativeMouse(CvlControlProfile profile,
                                            bool overlay_open,
                                            bool window_focused,
                                            bool in_gameplay,
                                            bool in_any_menu);
void CvlControls_FlushMouseDelta(void);
void CvlControls_OnGameplayResume(void);
bool CvlControls_MapXboxToN64WithMenu(const CvlXboxInput *in,
                                      const CvlControlConfig *cfg,
                                      bool menu_mode,
                                      CvlN64Pad *out);
bool CvlControls_UpdateCrouchToggle(bool button_down,
                                    bool menu_mode,
                                    bool *inout_toggled,
                                    bool *inout_prev_down);
bool CvlControls_UpdateSlideSprint(bool button_down,
                                   bool menu_mode,
                                   bool blocked,
                                   uint64_t now_ms,
                                   uint64_t hold_ms,
                                   CvlSlideSprintState *state,
                                   bool *out_slide_triggered);
bool CvlControls_ConsumeSlideEdge(void);
bool CvlControls_IsSprintHeld(void);
void CvlControls_MapXboxToN64(const CvlXboxInput *in, const CvlControlConfig *cfg, CvlN64Pad *out);
void CvlControls_MapCustomToN64(const CvlRawControllerSnapshot *raw, const CvlControlConfig *cfg, CvlN64Pad *out);

void CvlControls_SetKeyboardBit(int key_action, bool pressed);
void CvlControls_SetKeyScancode(int scancode, bool pressed);
bool CvlControls_IsKeyScancodeDown(int scancode);
void CvlControls_GetMouseSnapshot(float *out_norm_x, float *out_norm_y, bool *out_lmb, bool *out_rmb);
void CvlControls_FeedMouseMotion(float dx, float dy, float norm_x, float norm_y);
void CvlControls_FeedMouseButton(int button, bool pressed);
void CvlControls_FeedMouseWheel(int wheel_y);
void CvlControls_SetMenuMode(bool in_menu);
bool CvlControls_IsMenuMode(void);

void CvlControls_BeginCapture(int kb_action);
void CvlControls_CancelCapture(void);
bool CvlControls_IsCapturing(int *out_kb_action);
bool CvlControls_PollCapture(CvlControlConfig *cfg);

void CvlControls_Poll(const CvlControlConfig *cfg);
void CvlControls_GetN64Pad(int port, CvlN64Pad *out);
void CvlControls_GetLastXboxInput(int port, CvlXboxInput *out);
void CvlControls_PeekModernInput(CvlModernInputState *out);
void CvlControls_ConsumeModernInput(CvlModernInputState *out);
bool CvlControls_HasAnyConnectedController(void);
bool CvlControls_CheckQuickMenuChord(void);
bool CvlControls_CheckFastForwardChord(void);
bool CvlControls_CheckSaveStateChord(void);
bool CvlControls_CheckLoadStateChord(void);
void CvlControls_PromoteControllerByInstanceId(int instance_id);
void CvlControls_GetControllerName(int port, char *buf, int buf_size);
void CvlControls_SetRumble(int port, float low_freq, float high_freq, uint32_t duration_ms);
void CvlControls_StopAllRumble(void);

void CvlControls_InitAirJump(CvlAirControlState *state,
                             float takeoff_vx,
                             float takeoff_vz,
                             int16_t facing_yaw,
                             float walk_max,
                             float jog_speed,
                             float max_run,
                             bool is_running_jump,
                             bool is_fall);
void CvlControls_StepAirControl(const CvlAirControlState *state,
                                const CvlAirControlInput *in,
                                float *inout_vx,
                                float *inout_vz,
                                int16_t *inout_yaw);

static inline bool CvlControls_IsSaveProbePfsAddr(uint32_t vaddr) {
    return vaddr >= 0x800F1F20u && vaddr < 0x800F20C0u;
}

#ifdef __cplusplus
}
#endif

#endif /* CVL_PORT_CONTROLS_H */
