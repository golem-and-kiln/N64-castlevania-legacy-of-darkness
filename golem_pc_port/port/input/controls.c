#include "port/controls.h"

#include <ctype.h>
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#ifndef CVL_CONTROLS_NO_SDL
#include <SDL.h>
#endif

static atomic_flag g_modern_lock = ATOMIC_FLAG_INIT;

static inline void lock_modern(void) {
    while (atomic_flag_test_and_set_explicit(&g_modern_lock, memory_order_acquire)) {
    }
}

static inline void unlock_modern(void) {
    atomic_flag_clear_explicit(&g_modern_lock, memory_order_release);
}

static float clampf_unit(float v) {
    if (v < -1.0f) return -1.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

static float apply_radial_or_axis_deadzone(float v, float deadzone) {
    float abs_v = fabsf(v);
    if (abs_v <= deadzone) {
        return 0.0f;
    }
    float span = 1.0f - deadzone;
    float norm = (span > 1e-5f) ? ((abs_v - deadzone) / span) : 1.0f;
    if (norm > 1.0f) norm = 1.0f;
    return (v < 0.0f) ? (-norm) : norm;
}

static int8_t scale_stick_component(float axis, float deadzone) {
    float norm = apply_radial_or_axis_deadzone(axis, deadzone);
    if (norm == 0.0f) {
        return 0;
    }
    int scaled = (int)lroundf(norm * (float)CVL_N64_STICK_MAX);
    if (scaled > CVL_N64_STICK_MAX) scaled = CVL_N64_STICK_MAX;
    if (scaled < -CVL_N64_STICK_MAX) scaled = -CVL_N64_STICK_MAX;
    return (int8_t)scaled;
}

static int stricmp_ascii(const char *a, const char *b) {
    if (!a || !b) return (a == b) ? 0 : (a ? 1 : -1);
    while (*a && *b) {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) return ca - cb;
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

CvlControlProfile CvlControls_ParseProfile(const char *profile_name) {
    if (!profile_name || !profile_name[0]) {
        return CVL_PROFILE_MODERN;
    }
    if (stricmp_ascii(profile_name, "Classic") == 0 ||
        stricmp_ascii(profile_name, "classic") == 0 ||
        stricmp_ascii(profile_name, "Retro N64") == 0 ||
        stricmp_ascii(profile_name, "retro_n64") == 0 ||
        stricmp_ascii(profile_name, "default") == 0) {
        return CVL_PROFILE_CLASSIC;
    }
    if (stricmp_ascii(profile_name, "Modern") == 0 ||
        stricmp_ascii(profile_name, "modern") == 0 ||
        stricmp_ascii(profile_name, "Modern Twin Stick") == 0 ||
        stricmp_ascii(profile_name, "modern_twin_stick") == 0 ||
        stricmp_ascii(profile_name, "twinstick") == 0 ||
        stricmp_ascii(profile_name, "Auto") == 0 ||
        stricmp_ascii(profile_name, "auto") == 0) {
        return CVL_PROFILE_MODERN;
    }
    if (stricmp_ascii(profile_name, "MKB") == 0 ||
        stricmp_ascii(profile_name, "mkb") == 0 ||
        stricmp_ascii(profile_name, "Mouse & Keyboard") == 0 ||
        stricmp_ascii(profile_name, "mouse_keyboard") == 0) {
        return CVL_PROFILE_MKB;
    }
    if (stricmp_ascii(profile_name, "Custom") == 0 ||
        stricmp_ascii(profile_name, "custom") == 0) {
        return CVL_PROFILE_CUSTOM;
    }
    return CVL_PROFILE_MODERN;
}

const char *CvlControls_ProfileDisplayName(CvlControlProfile profile) {
    switch (profile) {
    case CVL_PROFILE_CLASSIC: return "Classic";
    case CVL_PROFILE_MODERN:  return "Modern";
    case CVL_PROFILE_MKB:     return "MKB";
    case CVL_PROFILE_CUSTOM:  return "Custom";
    default:                  return "Modern";
    }
}

const char *CvlControls_GetN64ActionName(int kb_action) {
    switch (kb_action) {
    case CVL_KB_STICK_UP:    return "Analog Stick Up";
    case CVL_KB_STICK_DOWN:  return "Analog Stick Down";
    case CVL_KB_STICK_LEFT:  return "Analog Stick Left";
    case CVL_KB_STICK_RIGHT: return "Analog Stick Right";
    case CVL_KB_A:           return "A Button";
    case CVL_KB_B:           return "B Button";
    case CVL_KB_C_UP:        return "C-Up";
    case CVL_KB_C_DOWN:      return "C-Down";
    case CVL_KB_C_LEFT:      return "C-Left";
    case CVL_KB_C_RIGHT:     return "C-Right";
    case CVL_KB_Z:           return "Z Trigger";
    case CVL_KB_R:           return "R Shoulder";
    case CVL_KB_L:           return "L Shoulder";
    case CVL_KB_START:       return "Start";
    case CVL_KB_DPAD_UP:     return "D-Pad Up";
    case CVL_KB_DPAD_DOWN:   return "D-Pad Down";
    case CVL_KB_DPAD_LEFT:   return "D-Pad Left";
    case CVL_KB_DPAD_RIGHT:  return "D-Pad Right";
    default:                 return "Unknown";
    }
}

/* Note: CvlMkbAction <-> canonical string IDs shared with Golem & userdata/settings.json */
typedef struct {
    const char *id;
    const char *name;
    uint8_t default_type;
    int16_t default_code;
} CvlMkbActionMeta;

static const CvlMkbActionMeta kMkbActionMeta[CVL_MKB_ACTION_COUNT] = {
    { "move_forward",   "Move Forward",             CVL_MKB_BIND_KEY,          26 /* W */ },
    { "move_backward",  "Move Backward",            CVL_MKB_BIND_KEY,          22 /* S */ },
    { "move_left",      "Move Left",                CVL_MKB_BIND_KEY,           4 /* A */ },
    { "move_right",     "Move Right",               CVL_MKB_BIND_KEY,           7 /* D */ },
    { "jump",           "Jump / Ledge Jump",        CVL_MKB_BIND_KEY,          44 /* Space */ },
    { "primary_attack", "Primary Attack",           CVL_MKB_BIND_MOUSE_BUTTON,  1 /* Mouse Left */ },
    { "close_attack",   "Close Attack",             CVL_MKB_BIND_KEY,           9 /* F */ },
    { "sub_weapon",     "Sub-Weapon",               CVL_MKB_BIND_MOUSE_BUTTON,  3 /* Mouse Right */ },
    { "slide_sprint",   "Slide / Sprint",           CVL_MKB_BIND_KEY,         225 /* Left Shift */ },
    { "use_pickup",     "Use / Pickup",             CVL_MKB_BIND_KEY,           8 /* E */ },
    { "walk_block",     "Walk & Block / Guard",     CVL_MKB_BIND_KEY,         224 /* Left Ctrl */ },
    { "lock_on",        "Lock-On / Recenter Camera",CVL_MKB_BIND_MOUSE_BUTTON,  2 /* Mouse Middle */ },
    { "transform",      "Transform / Revert",       CVL_MKB_BIND_KEY,          20 /* Q */ },
    { "camera_mode",    "Camera Mode / 1st-Person", CVL_MKB_BIND_KEY,          43 /* Tab */ },
    { "pause",          "Pause / Menu",             CVL_MKB_BIND_KEY,          41 /* Escape */ }
};

typedef struct {
    const char *name;
    int16_t scancode;
} CvlKeyAlias;

static const CvlKeyAlias kMkbKeyAliases[] = {
    { "Space", 44 }, { "Spacebar", 44 },
    { "Left Shift", 225 }, { "LShift", 225 }, { "Shift", 225 },
    { "Right Shift", 229 }, { "RShift", 229 },
    { "Left Ctrl", 224 }, { "Left Control", 224 }, { "LCtrl", 224 }, { "Ctrl", 224 }, { "Control", 224 },
    { "Right Ctrl", 228 }, { "Right Control", 228 }, { "RCtrl", 228 },
    { "Left Alt", 226 }, { "LAlt", 226 }, { "Alt", 226 },
    { "Right Alt", 230 }, { "RAlt", 230 },
    { "Tab", 43 },
    { "Escape", 41 }, { "Esc", 41 },
    { "Enter", 40 }, { "Return", 40 },
    { "Backspace", 42 },
    { "Caps Lock", 57 }, { "CapsLock", 57 },
    { "Insert", 73 }, { "Home", 74 }, { "Page Up", 75 }, { "PageUp", 75 },
    { "Delete", 76 }, { "End", 77 }, { "Page Down", 78 }, { "PageDown", 78 },
    { "Up", 82 }, { "Arrow Up", 82 }, { "Up Arrow", 82 },
    { "Down", 81 }, { "Arrow Down", 81 }, { "Down Arrow", 81 },
    { "Left", 80 }, { "Arrow Left", 80 }, { "Left Arrow", 80 },
    { "Right", 79 }, { "Arrow Right", 79 }, { "Right Arrow", 79 },
    { "F1", 58 }, { "F2", 59 }, { "F3", 60 }, { "F4", 61 },
    { "F5", 62 }, { "F6", 63 }, { "F7", 64 }, { "F8", 65 },
    { "F9", 66 }, { "F10", 67 }, { "F11", 68 }, { "F12", 69 },
    { "-", 45 }, { "=", 46 }, { "[", 47 }, { "]", 48 }, { "\\", 49 },
    { ";", 51 }, { "'", 52 }, { "`", 53 }, { ",", 54 }, { ".", 55 }, { "/", 56 }
};

void CvlControls_InitDefaultMkbBindings(CvlMkbBinding bindings[CVL_MKB_ACTION_COUNT]) {
    if (!bindings) return;
    for (int i = 0; i < CVL_MKB_ACTION_COUNT; i++) {
        bindings[i].type = kMkbActionMeta[i].default_type;
        bindings[i].code = kMkbActionMeta[i].default_code;
    }
}

const char *CvlControls_GetMkbActionId(int action) {
    if (action < 0 || action >= CVL_MKB_ACTION_COUNT) return "";
    return kMkbActionMeta[action].id;
}

const char *CvlControls_GetMkbActionName(int action) {
    if (action < 0 || action >= CVL_MKB_ACTION_COUNT) return "Unknown";
    return kMkbActionMeta[action].name;
}

bool CvlControls_ParseMkbBindingString(const char *str, CvlMkbBinding *out) {
    if (!out) return false;
    if (!str) return false;
    while (*str == ' ' || *str == '\t') str++;
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == ' ' || str[len - 1] == '\t')) len--;
    if (len == 0 || len >= 64) return false;

    char buf[64];
    memcpy(buf, str, len);
    buf[len] = '\0';

    if (stricmp_ascii(buf, "None") == 0 || stricmp_ascii(buf, "Unbound") == 0) {
        out->type = CVL_MKB_BIND_NONE;
        out->code = 0;
        return true;
    }
    if (stricmp_ascii(buf, "Mouse Left") == 0 || stricmp_ascii(buf, "Left Mouse") == 0 ||
        stricmp_ascii(buf, "LMB") == 0 || stricmp_ascii(buf, "Mouse 1") == 0) {
        out->type = CVL_MKB_BIND_MOUSE_BUTTON;
        out->code = 1;
        return true;
    }
    if (stricmp_ascii(buf, "Mouse Middle") == 0 || stricmp_ascii(buf, "Middle Mouse") == 0 ||
        stricmp_ascii(buf, "MMB") == 0 || stricmp_ascii(buf, "Mouse 3") == 0) {
        out->type = CVL_MKB_BIND_MOUSE_BUTTON;
        out->code = 2;
        return true;
    }
    if (stricmp_ascii(buf, "Mouse Right") == 0 || stricmp_ascii(buf, "Right Mouse") == 0 ||
        stricmp_ascii(buf, "RMB") == 0 || stricmp_ascii(buf, "Mouse 2") == 0) {
        out->type = CVL_MKB_BIND_MOUSE_BUTTON;
        out->code = 3;
        return true;
    }
    if (stricmp_ascii(buf, "Mouse X1") == 0 || stricmp_ascii(buf, "Mouse 4") == 0 ||
        stricmp_ascii(buf, "X1") == 0) {
        out->type = CVL_MKB_BIND_MOUSE_BUTTON;
        out->code = 4;
        return true;
    }
    if (stricmp_ascii(buf, "Mouse X2") == 0 || stricmp_ascii(buf, "Mouse 5") == 0 ||
        stricmp_ascii(buf, "X2") == 0) {
        out->type = CVL_MKB_BIND_MOUSE_BUTTON;
        out->code = 5;
        return true;
    }
    if (len == 1) {
        unsigned char ch = (unsigned char)buf[0];
        if (ch >= 'a' && ch <= 'z') ch = (unsigned char)(ch - 'a' + 'A');
        if (ch >= 'A' && ch <= 'Z') {
            out->type = CVL_MKB_BIND_KEY;
            out->code = (int16_t)(4 + (ch - 'A'));
            return true;
        }
        if (ch >= '1' && ch <= '9') {
            out->type = CVL_MKB_BIND_KEY;
            out->code = (int16_t)(30 + (ch - '1'));
            return true;
        }
        if (ch == '0') {
            out->type = CVL_MKB_BIND_KEY;
            out->code = 39;
            return true;
        }
    }
    for (size_t i = 0; i < sizeof(kMkbKeyAliases) / sizeof(kMkbKeyAliases[0]); i++) {
        if (stricmp_ascii(buf, kMkbKeyAliases[i].name) == 0) {
            out->type = CVL_MKB_BIND_KEY;
            out->code = kMkbKeyAliases[i].scancode;
            return true;
        }
    }
#ifndef CVL_CONTROLS_NO_SDL
    {
        SDL_Scancode sc = SDL_GetScancodeFromName(buf);
        if (sc != SDL_SCANCODE_UNKNOWN) {
            out->type = CVL_MKB_BIND_KEY;
            out->code = (int16_t)sc;
            return true;
        }
    }
#endif
    return false;
}

void CvlControls_FormatMkbBinding(const CvlMkbBinding *b, char *buf, int buf_size) {
    if (!buf || buf_size <= 0) return;
    if (!b || b->type == CVL_MKB_BIND_NONE) {
        snprintf(buf, (size_t)buf_size, "%s", "Unbound");
        return;
    }
    if (b->type == CVL_MKB_BIND_MOUSE_BUTTON) {
        switch (b->code) {
        case 1: snprintf(buf, (size_t)buf_size, "%s", "Mouse Left"); break;
        case 2: snprintf(buf, (size_t)buf_size, "%s", "Mouse Middle"); break;
        case 3: snprintf(buf, (size_t)buf_size, "%s", "Mouse Right"); break;
        case 4: snprintf(buf, (size_t)buf_size, "%s", "Mouse X1"); break;
        case 5: snprintf(buf, (size_t)buf_size, "%s", "Mouse X2"); break;
        default: snprintf(buf, (size_t)buf_size, "Mouse %d", b->code); break;
        }
        return;
    }
    if (b->type == CVL_MKB_BIND_KEY) {
        if (b->code >= 4 && b->code <= 29) {
            snprintf(buf, (size_t)buf_size, "%c", (char)('A' + (b->code - 4)));
            return;
        }
        if (b->code >= 30 && b->code <= 38) {
            snprintf(buf, (size_t)buf_size, "%c", (char)('1' + (b->code - 30)));
            return;
        }
        if (b->code == 39) {
            snprintf(buf, (size_t)buf_size, "%s", "0");
            return;
        }
        for (size_t i = 0; i < sizeof(kMkbKeyAliases) / sizeof(kMkbKeyAliases[0]); i++) {
            if (kMkbKeyAliases[i].scancode == b->code) {
                snprintf(buf, (size_t)buf_size, "%s", kMkbKeyAliases[i].name);
                return;
            }
        }
#ifndef CVL_CONTROLS_NO_SDL
        {
            const char *kname = SDL_GetScancodeName((SDL_Scancode)b->code);
            if (kname && kname[0]) {
                snprintf(buf, (size_t)buf_size, "%s", kname);
                return;
            }
        }
#endif
        snprintf(buf, (size_t)buf_size, "Key #%d", b->code);
        return;
    }
    snprintf(buf, (size_t)buf_size, "%s", "Unbound");
}

const char *CvlControls_BindSourceTypeToStr(uint8_t source_type) {
    switch (source_type) {
    case CVL_BIND_GC_BUTTON:  return "gc_button";
    case CVL_BIND_GC_AXIS:    return "gc_axis";
    case CVL_BIND_JOY_BUTTON: return "joy_button";
    case CVL_BIND_JOY_AXIS:   return "joy_axis";
    case CVL_BIND_JOY_HAT:    return "joy_hat";
    case CVL_BIND_KEY:        return "key";
    case CVL_BIND_NONE:
    default:                  return "none";
    }
}

uint8_t CvlControls_ParseBindSourceType(const char *str) {
    if (!str) return CVL_BIND_NONE;
    if (strcmp(str, "gc_button") == 0)  return CVL_BIND_GC_BUTTON;
    if (strcmp(str, "gc_axis") == 0)    return CVL_BIND_GC_AXIS;
    if (strcmp(str, "joy_button") == 0) return CVL_BIND_JOY_BUTTON;
    if (strcmp(str, "joy_axis") == 0)   return CVL_BIND_JOY_AXIS;
    if (strcmp(str, "joy_hat") == 0)    return CVL_BIND_JOY_HAT;
    if (strcmp(str, "key") == 0)        return CVL_BIND_KEY;
    return CVL_BIND_NONE;
}

static const char *gc_button_name(int btn) {
    switch (btn) {
    case 0:  return "Pad A";
    case 1:  return "Pad B";
    case 2:  return "Pad X";
    case 3:  return "Pad Y";
    case 4:  return "Pad Back";
    case 5:  return "Pad Guide";
    case 6:  return "Pad Start";
    case 7:  return "Pad L3";
    case 8:  return "Pad R3";
    case 9:  return "Pad LB";
    case 10: return "Pad RB";
    case 11: return "Pad D-Up";
    case 12: return "Pad D-Down";
    case 13: return "Pad D-Left";
    case 14: return "Pad D-Right";
    default: return "Pad Btn";
    }
}

static const char *gc_axis_name(int axis, int dir) {
    switch (axis) {
    case 0: return (dir < 0) ? "Left Stick Left"  : "Left Stick Right";
    case 1: return (dir < 0) ? "Left Stick Up"    : "Left Stick Down";
    case 2: return (dir < 0) ? "Right Stick Left" : "Right Stick Right";
    case 3: return (dir < 0) ? "Right Stick Up"   : "Right Stick Down";
    case 4: return "Left Trigger";
    case 5: return "Right Trigger";
    default: return (dir < 0) ? "Axis -" : "Axis +";
    }
}

void CvlControls_FormatBinding(const CvlCustomBinding *b, char *buf, int buf_size) {
    if (!buf || buf_size <= 0) return;
    if (!b || b->source_type == CVL_BIND_NONE) {
        snprintf(buf, (size_t)buf_size, "%s", "Unbound");
        return;
    }
    switch (b->source_type) {
    case CVL_BIND_GC_BUTTON:
        snprintf(buf, (size_t)buf_size, "%s", gc_button_name(b->index));
        break;
    case CVL_BIND_GC_AXIS:
        snprintf(buf, (size_t)buf_size, "%s", gc_axis_name(b->index, b->direction));
        break;
    case CVL_BIND_JOY_BUTTON:
        snprintf(buf, (size_t)buf_size, "Joy Btn %d", b->index + 1);
        break;
    case CVL_BIND_JOY_AXIS:
        snprintf(buf, (size_t)buf_size, "Joy Axis %d %c", b->index, (b->direction < 0) ? '-' : '+');
        break;
    case CVL_BIND_JOY_HAT: {
        const char *h = (b->direction == 1) ? "Up" :
                        (b->direction == 2) ? "Right" :
                        (b->direction == 4) ? "Down" :
                        (b->direction == 8) ? "Left" : "?";
        snprintf(buf, (size_t)buf_size, "Joy Hat %d %s", b->index, h);
        break;
    }
    case CVL_BIND_KEY:
#ifndef CVL_CONTROLS_NO_SDL
    {
        const char *kname = SDL_GetScancodeName((SDL_Scancode)b->index);
        if (kname && kname[0]) {
            snprintf(buf, (size_t)buf_size, "Key %s", kname);
            break;
        }
    }
#endif
        snprintf(buf, (size_t)buf_size, "Key #%d", b->index);
        break;
    default:
        snprintf(buf, (size_t)buf_size, "%s", "Unbound");
        break;
    }
}

void CvlControls_InitDefaultCustomBindings(CvlCustomBinding bindings[CVL_KB_COUNT]) {
    if (!bindings) return;
    memset(bindings, 0, sizeof(CvlCustomBinding) * CVL_KB_COUNT);

    bindings[CVL_KB_STICK_UP]    = (CvlCustomBinding){ CVL_BIND_GC_AXIS,   1, -1 };
    bindings[CVL_KB_STICK_DOWN]  = (CvlCustomBinding){ CVL_BIND_GC_AXIS,   1, +1 };
    bindings[CVL_KB_STICK_LEFT]  = (CvlCustomBinding){ CVL_BIND_GC_AXIS,   0, -1 };
    bindings[CVL_KB_STICK_RIGHT] = (CvlCustomBinding){ CVL_BIND_GC_AXIS,   0, +1 };
    bindings[CVL_KB_A]           = (CvlCustomBinding){ CVL_BIND_GC_BUTTON, 0,  0 };
    bindings[CVL_KB_B]           = (CvlCustomBinding){ CVL_BIND_GC_BUTTON, 2,  0 };
    bindings[CVL_KB_C_UP]        = (CvlCustomBinding){ CVL_BIND_GC_AXIS,   3, -1 };
    bindings[CVL_KB_C_DOWN]      = (CvlCustomBinding){ CVL_BIND_GC_AXIS,   3, +1 };
    bindings[CVL_KB_C_LEFT]      = (CvlCustomBinding){ CVL_BIND_GC_AXIS,   2, -1 };
    bindings[CVL_KB_C_RIGHT]     = (CvlCustomBinding){ CVL_BIND_GC_AXIS,   2, +1 };
    bindings[CVL_KB_Z]           = (CvlCustomBinding){ CVL_BIND_GC_AXIS,   4, +1 };
    bindings[CVL_KB_R]           = (CvlCustomBinding){ CVL_BIND_GC_AXIS,   5, +1 };
    bindings[CVL_KB_L]           = (CvlCustomBinding){ CVL_BIND_GC_BUTTON, 9,  0 };
    bindings[CVL_KB_START]       = (CvlCustomBinding){ CVL_BIND_GC_BUTTON, 6,  0 };
    bindings[CVL_KB_DPAD_UP]     = (CvlCustomBinding){ CVL_BIND_GC_BUTTON, 11, 0 };
    bindings[CVL_KB_DPAD_DOWN]   = (CvlCustomBinding){ CVL_BIND_GC_BUTTON, 12, 0 };
    bindings[CVL_KB_DPAD_LEFT]   = (CvlCustomBinding){ CVL_BIND_GC_BUTTON, 13, 0 };
    bindings[CVL_KB_DPAD_RIGHT]  = (CvlCustomBinding){ CVL_BIND_GC_BUTTON, 14, 0 };
}

void CvlControls_InitDefaultConfig(CvlControlConfig *cfg) {
    if (!cfg) return;
    memset(cfg, 0, sizeof(*cfg));
    snprintf(cfg->profile_name, sizeof(cfg->profile_name), "%s", "Auto");
    cfg->classic_controls = false;
    cfg->custom_controls = false;
    snprintf(cfg->input_api, sizeof(cfg->input_api), "%s", "auto");
    cfg->swap_z_and_l = false;
    cfg->swap_left_stick_and_dpad = false;
    cfg->stick_deadzone = 0.15f;
    cfg->c_stick_threshold = 0.45f;
    cfg->trigger_threshold = 0.25f;
    cfg->dpad_axis_threshold = 0.45f;
    cfg->twin_stick_sensitivity = 1.00f;
    cfg->mouse_sensitivity = 1.0f;
    cfg->invert_look_x = false;
    cfg->invert_look_y = false;
    cfg->rumble_enabled = true;
    CvlControls_InitDefaultCustomBindings(cfg->custom_bindings);
    CvlControls_InitDefaultMkbBindings(cfg->mkb_bindings);
}

float CvlControls_ComputeEffectiveMouseSens(float base_sensitivity, bool aiming) {
    float s = base_sensitivity;
    if (s < 0.05f) s = 0.05f;
    if (s > 5.0f) s = 5.0f;
    return aiming ? (s * 0.80f) : s;
}

void CvlControls_ApplyRadialDeadzone(float x, float y, float deadzone, float *out_x, float *out_y) {
    float cx = clampf_unit(x);
    float cy = clampf_unit(y);
    float dz = (deadzone >= 0.0f && deadzone < 0.95f) ? deadzone : 0.15f;
    float mag = hypotf(cx, cy);
    if (mag <= dz || mag <= 1e-6f) {
        if (out_x) *out_x = 0.0f;
        if (out_y) *out_y = 0.0f;
        return;
    }
    float span = 1.0f - dz;
    float norm = (span > 1e-5f) ? ((mag - dz) / span) : 1.0f;
    if (norm > 1.0f) norm = 1.0f;
    float scale = norm / mag;
    if (out_x) *out_x = cx * scale;
    if (out_y) *out_y = cy * scale;
}

void CvlControls_StepTwinStickCameraVel(float rx,
                                        float ry,
                                        float sensitivity,
                                        bool invert_x,
                                        bool invert_y,
                                        CvlTwinStickCamState *state,
                                        float *out_yaw_vel,
                                        float *out_pitch_vel) {
    if (!state) {
        if (out_yaw_vel) *out_yaw_vel = 0.0f;
        if (out_pitch_vel) *out_pitch_vel = 0.0f;
        return;
    }

    const float kBaseYawRadPerTick   = 0.095f; /* ~163 deg/s at 1.0x before rim boost (30 Hz) */
    const float kBasePitchRadPerTick = 0.062f; /* ~107 deg/s at 1.0x before rim boost (30 Hz) */
    const float kMaxYawRadPerTick    = 0.240f;
    const float kMaxPitchRadPerTick  = 0.160f;
    const float kAccelThreshold      = 0.72f;
    const float kAccelRampPerTick    = 0.085f;
    const float kAccelDecay          = 0.70f;
    const float kAccelMaxBoost       = 0.70f;

    float sens = sensitivity;
    if (sens < 0.20f) sens = 0.20f;
    if (sens > 3.00f) sens = 3.00f;

    float mag = hypotf(rx, ry);
    if (mag > 1.0f) mag = 1.0f;

    if (mag > 0.001f) {
        const float dir_x = rx / mag;
        const float dir_y = ry / mag;
        const float curved = 0.25f * mag + 0.75f * mag * mag * mag;
        const float dot = dir_x * state->last_dir_x + dir_y * state->last_dir_y;

        if (mag >= kAccelThreshold && (dot > 0.5f || state->accel_ramp <= 0.0001f)) {
            const float rim = (mag - kAccelThreshold) / (1.0f - kAccelThreshold);
            state->accel_ramp += kAccelRampPerTick * (0.4f + 0.6f * rim);
            if (state->accel_ramp > 1.0f) state->accel_ramp = 1.0f;
        } else if (dot < 0.0f) {
            state->accel_ramp = 0.0f;
        } else {
            state->accel_ramp *= kAccelDecay;
            if (state->accel_ramp < 0.01f) state->accel_ramp = 0.0f;
        }

        const float t = state->accel_ramp;
        const float boost = 1.0f + kAccelMaxBoost * (t * t * (3.0f - 2.0f * t));
        const float x_sign = invert_x ? 1.0f : -1.0f;
        const float y_sign = invert_y ? 1.0f : -1.0f;

        float target_yaw = x_sign * dir_x * curved * boost * sens * kBaseYawRadPerTick;
        if (target_yaw > kMaxYawRadPerTick) target_yaw = kMaxYawRadPerTick;
        if (target_yaw < -kMaxYawRadPerTick) target_yaw = -kMaxYawRadPerTick;

        float target_pitch = y_sign * dir_y * curved * boost * sens * kBasePitchRadPerTick;
        if (target_pitch > kMaxPitchRadPerTick) target_pitch = kMaxPitchRadPerTick;
        if (target_pitch < -kMaxPitchRadPerTick) target_pitch = -kMaxPitchRadPerTick;

        const float yaw_alpha = (state->yaw_vel * target_yaw < 0.0f) ? 0.72f : 0.52f;
        const float pitch_alpha = (state->pitch_vel * target_pitch < 0.0f) ? 0.72f : 0.52f;

        state->yaw_vel += (target_yaw - state->yaw_vel) * yaw_alpha;
        state->pitch_vel += (target_pitch - state->pitch_vel) * pitch_alpha;
        state->last_dir_x = dir_x;
        state->last_dir_y = dir_y;
    } else {
        state->accel_ramp = 0.0f;
        state->last_dir_x = 0.0f;
        state->last_dir_y = 0.0f;
        state->yaw_vel *= 0.50f;
        if (fabsf(state->yaw_vel) < 0.0008f) state->yaw_vel = 0.0f;
        state->pitch_vel *= 0.50f;
        if (fabsf(state->pitch_vel) < 0.0008f) state->pitch_vel = 0.0f;
    }

    if (out_yaw_vel) *out_yaw_vel = state->yaw_vel;
    if (out_pitch_vel) *out_pitch_vel = state->pitch_vel;
}

CvlDodgeDirection CvlControls_ClassifyDodgeDirection(float stick_x, float stick_y, bool locked_on) {
    const float mag = hypotf(stick_x, stick_y);
    if (mag < 0.20f) {
        return locked_on ? CVL_DODGE_BACK : CVL_DODGE_FORWARD;
    }
    if (fabsf(stick_x) > fabsf(stick_y) * 0.90f) {
        return (stick_x > 0.0f) ? CVL_DODGE_RIGHT : CVL_DODGE_LEFT;
    }
    return (stick_y >= 0.0f) ? CVL_DODGE_FORWARD : CVL_DODGE_BACK;
}

int16_t CvlControls_ComputeBlockedDamage(int16_t raw_dmg, bool is_man_beast) {
    if (raw_dmg <= 0) return 0;
    int32_t dmg = (int32_t)raw_dmg;
    if (is_man_beast) {
        dmg >>= 1;
    }
    if (dmg <= 0) return 0;
    int32_t reduced = dmg / 5;
    if (reduced < 1) reduced = 1;
    return (int16_t)reduced;
}

int16_t CvlControls_DegToS16Angle(float deg) {
    return (int16_t)(int32_t)lroundf(deg * (65536.0f / 360.0f));
}

int16_t CvlControls_LerpS16Angle(int16_t from, int16_t to, float t) {
    if (t <= 0.0f) return from;
    if (t >= 1.0f) return to;
    const int16_t diff = (int16_t)((uint16_t)to - (uint16_t)from);
    return (int16_t)((int32_t)from + (int32_t)lroundf((float)diff * t));
}

bool CvlControls_ShouldCaptureRelativeMouse(CvlControlProfile profile,
                                            bool overlay_open,
                                            bool window_focused,
                                            bool in_gameplay,
                                            bool in_any_menu) {
    return (profile == CVL_PROFILE_MOUSE_KEYBOARD)
        && !overlay_open
        && window_focused
        && in_gameplay
        && !in_any_menu;
}

bool CvlControls_UpdateCrouchToggle(bool button_down,
                                    bool menu_mode,
                                    bool *inout_toggled,
                                    bool *inout_prev_down) {
    if (!inout_toggled || !inout_prev_down) {
        return false;
    }
    if (menu_mode) {
        *inout_toggled = false;
        *inout_prev_down = button_down;
        return false;
    }
    if (button_down && !(*inout_prev_down)) {
        *inout_toggled = !(*inout_toggled);
    }
    *inout_prev_down = button_down;
    return *inout_toggled;
}

bool CvlControls_UpdateSlideSprint(bool button_down,
                                   bool menu_mode,
                                   bool blocked,
                                   uint64_t now_ms,
                                   uint64_t hold_ms,
                                   CvlSlideSprintState *state,
                                   bool *out_slide_triggered) {
    if (out_slide_triggered) {
        *out_slide_triggered = false;
    }
    if (!state) {
        return false;
    }
    if (menu_mode || blocked) {
        state->holding = false;
        state->sprint_active = false;
        state->suppress_until_release = button_down;
        state->prev_down = button_down;
        return false;
    }
    if (button_down) {
        if (!state->prev_down) {
            state->holding = true;
            state->sprint_active = false;
            state->suppress_until_release = false;
            state->press_time_ms = now_ms;
        } else if (state->holding && !state->suppress_until_release &&
                   (now_ms >= state->press_time_ms) &&
                   ((now_ms - state->press_time_ms) >= hold_ms)) {
            state->sprint_active = true;
        }
    } else {
        if (state->holding && !state->sprint_active && !state->suppress_until_release) {
            if (out_slide_triggered) {
                *out_slide_triggered = true;
            }
        }
        state->holding = false;
        state->sprint_active = false;
        state->suppress_until_release = false;
    }
    state->prev_down = button_down;
    return state->sprint_active;
}

bool CvlControls_MapXboxToN64WithMenu(const CvlXboxInput *in,
                                      const CvlControlConfig *cfg,
                                      bool menu_mode,
                                      CvlN64Pad *out) {
    if (!out) return false;
    memset(out, 0, sizeof(*out));
    if (!in) return false;

    CvlControlConfig local_cfg;
    if (!cfg) {
        CvlControls_InitDefaultConfig(&local_cfg);
        cfg = &local_cfg;
    }

    CvlControlProfile prof = CvlControls_ParseProfile(cfg->profile_name);
    if (cfg->classic_controls) {
        prof = CVL_PROFILE_CLASSIC;
    }
    float dz = (cfg->stick_deadzone >= 0.0f && cfg->stick_deadzone < 0.95f) ? cfg->stick_deadzone : 0.15f;

    if (prof == CVL_PROFILE_MODERN) {
        /*
         * Castlevania: Legacy of Darkness x Dark Souls / Zelda Twin-Stick profile:
         * - Left Stick drives camera-relative movement (snap-face on ground; orbit enemy while Z-Targeting).
         * - Right Stick drives 3rd-person camera Yaw/Pitch (flick L/R while locked on switches target).
         * - A = Jump / Ledge Jump / Confirm, B = Tap: Slide / Hold: Sprint (gameplay) / Cancel (menus),
         *   X = Use / Pickup (C-Right), RT = Primary Attack (B), RB = Close Attack (C-Left),
         *   LT = Sub-Weapon / Pickup Weapon (C-Down), LB (Hold) = Walk & Block,
         *   L3 = Cornell Transform / Revert (L), R3 = Lock-On Toggle / Camera Recenter (gameplay) / Menu R (menus),
         *   Back = Camera Mode / 1st-Person (C-Up), Start = Pause.
         */
        float tt = (cfg->trigger_threshold >= 0.0f && cfg->trigger_threshold < 0.95f) ? cfg->trigger_threshold : 0.25f;
        uint16_t btns = 0;
        if (in->a)                        btns |= CVL_N64_A;       /* Jump / Ledge Jump / Menu Confirm */
        if (in->rt >= tt)                 btns |= CVL_N64_B;       /* Primary Attack (Whip/Claw/Orb/Gun) */
        if (in->rb)                       btns |= CVL_N64_C_LEFT;  /* Secondary / Close Attack */
        if (in->lt >= tt)                 btns |= CVL_N64_C_DOWN;  /* Sub-Weapon / Pickup Weapon */
        if (in->x)                        btns |= CVL_N64_C_RIGHT; /* Use / Pickup / Interact / Open Door */
        if (in->l3)                       btns |= CVL_N64_L;       /* Cornell Transform / Revert Toggle */
        if (in->b && menu_mode)           btns |= CVL_N64_B;       /* Menu Cancel (gameplay B: Tap Slide / Hold Sprint) */
        if (in->r3 && menu_mode)          btns |= CVL_N64_R;       /* Menu R (gameplay R3: Lock-On Toggle / Recenter) */
        if (in->back_select)              btns |= CVL_N64_C_UP;    /* Tap: Camera Mode / Hold: 1st-Person */
        if (in->start)                    btns |= CVL_N64_START;   /* Pause / Sub-Screen */
        if (in->dpad_up)                  btns |= CVL_N64_DPAD_UP;
        if (in->dpad_down)                btns |= CVL_N64_DPAD_DOWN;
        if (in->dpad_left)                btns |= CVL_N64_DPAD_LEFT;
        if (in->dpad_right)               btns |= CVL_N64_DPAD_RIGHT;
        out->stick_x = scale_stick_component(clampf_unit(in->lx), dz);
        out->stick_y = scale_stick_component(clampf_unit(in->ly), dz);
        if (!menu_mode && in->lb) {
            /* Allow walking (clamped below run threshold) while blocking; keep R3 Lock-On, L3 Transform, Back, and Start. */
            CvlControls_ClampBlockWalkStick(&out->stick_x, &out->stick_y);
            btns &= (uint16_t)~(CVL_N64_A | CVL_N64_B | CVL_N64_C_LEFT | CVL_N64_C_DOWN | CVL_N64_C_RIGHT);
        }
        out->buttons = btns;
        out->errnum = 0;
        return true;
    }

    uint16_t btns = 0;

    if (in->a)     btns |= CVL_N64_A;
    if (in->x)     btns |= CVL_N64_B;
    if (in->start) btns |= CVL_N64_START;
    if (in->rt >= cfg->trigger_threshold) btns |= CVL_N64_R;

    float c_thresh = (cfg->c_stick_threshold > 0.0f) ? cfg->c_stick_threshold : 0.45f;
    if (in->rx >= c_thresh || in->b)   btns |= CVL_N64_C_RIGHT;
    if (in->rx <= -c_thresh || in->y)  btns |= CVL_N64_C_LEFT;
    if (in->ry >= c_thresh || in->lb)  btns |= CVL_N64_C_UP;
    if (in->ry <= -c_thresh || in->rb) btns |= CVL_N64_C_DOWN;

    bool z_src = (in->lt >= cfg->trigger_threshold);
    bool l_src = in->back_select;
    if (cfg->swap_z_and_l) {
        if (z_src) btns |= CVL_N64_L;
        if (l_src) btns |= CVL_N64_Z;
    } else {
        if (z_src) btns |= CVL_N64_Z;
        if (l_src) btns |= CVL_N64_L;
    }

    float d_thresh = (cfg->dpad_axis_threshold > 0.0f) ? cfg->dpad_axis_threshold : 0.45f;
    if (!cfg->swap_left_stick_and_dpad) {
        out->stick_x = scale_stick_component(clampf_unit(in->lx), dz);
        out->stick_y = scale_stick_component(clampf_unit(in->ly), dz);
        if (in->dpad_up)    btns |= CVL_N64_DPAD_UP;
        if (in->dpad_down)  btns |= CVL_N64_DPAD_DOWN;
        if (in->dpad_left)  btns |= CVL_N64_DPAD_LEFT;
        if (in->dpad_right) btns |= CVL_N64_DPAD_RIGHT;
    } else {
        int dx = (in->dpad_right ? 1 : 0) - (in->dpad_left ? 1 : 0);
        int dy = (in->dpad_up ? 1 : 0) - (in->dpad_down ? 1 : 0);
        if (dx != 0 && dy != 0) {
            const int8_t diag = (int8_t)lroundf((float)CVL_N64_STICK_MAX * 0.70710678f);
            out->stick_x = (dx > 0) ? diag : (int8_t)(-diag);
            out->stick_y = (dy > 0) ? diag : (int8_t)(-diag);
        } else {
            out->stick_x = (int8_t)(dx * CVL_N64_STICK_MAX);
            out->stick_y = (int8_t)(dy * CVL_N64_STICK_MAX);
        }
        if (in->ly >= d_thresh)  btns |= CVL_N64_DPAD_UP;
        if (in->ly <= -d_thresh) btns |= CVL_N64_DPAD_DOWN;
        if (in->lx <= -d_thresh) btns |= CVL_N64_DPAD_LEFT;
        if (in->lx >= d_thresh)  btns |= CVL_N64_DPAD_RIGHT;
    }

    out->buttons = btns;
    out->errnum = 0;
    return true;
}

void CvlControls_MapXboxToN64(const CvlXboxInput *in,
                              const CvlControlConfig *cfg,
                              CvlN64Pad *out) {
    (void)CvlControls_MapXboxToN64WithMenu(in, cfg, false, out);
}

static float eval_binding_analog(const CvlRawControllerSnapshot *raw,
                                 const CvlCustomBinding *b,
                                 float deadzone,
                                 float trigger_thresh) {
    if (!raw || !b || b->source_type == CVL_BIND_NONE) return 0.0f;
    switch (b->source_type) {
    case CVL_BIND_GC_BUTTON:
        if (b->index >= 0 && b->index < 24) {
            return raw->gc_buttons[b->index] ? 1.0f : 0.0f;
        }
        return 0.0f;
    case CVL_BIND_GC_AXIS:
        if (b->index >= 0 && b->index < 8) {
            float v = raw->gc_axes[b->index];
            bool is_trig = (b->index == 4 || b->index == 5);
            float th = is_trig ? trigger_thresh : deadzone;
            if (b->direction < 0) {
                return (v < -th) ? clampf_unit(-apply_radial_or_axis_deadzone(v, th)) : 0.0f;
            }
            return (v > th) ? clampf_unit(apply_radial_or_axis_deadzone(v, th)) : 0.0f;
        }
        return 0.0f;
    case CVL_BIND_JOY_BUTTON:
        if (b->index >= 0 && b->index < 32) {
            return raw->joy_buttons[b->index] ? 1.0f : 0.0f;
        }
        return 0.0f;
    case CVL_BIND_JOY_AXIS:
        if (b->index >= 0 && b->index < 16) {
            float v = raw->joy_axes[b->index];
            if (b->direction < 0) {
                return (v < -deadzone) ? clampf_unit(-apply_radial_or_axis_deadzone(v, deadzone)) : 0.0f;
            }
            return (v > deadzone) ? clampf_unit(apply_radial_or_axis_deadzone(v, deadzone)) : 0.0f;
        }
        return 0.0f;
    case CVL_BIND_JOY_HAT:
        if (b->index >= 0 && b->index < 4) {
            return (raw->joy_hats[b->index] & (uint8_t)b->direction) ? 1.0f : 0.0f;
        }
        return 0.0f;
    case CVL_BIND_KEY:
        if (b->index >= 0 && b->index < 512) {
            return raw->key_down[b->index] ? 1.0f : 0.0f;
        }
        return 0.0f;
    default:
        return 0.0f;
    }
}

void CvlControls_MapCustomToN64(const CvlRawControllerSnapshot *raw,
                                const CvlControlConfig *cfg,
                                CvlN64Pad *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!raw) return;

    CvlControlConfig local_cfg;
    if (!cfg) {
        CvlControls_InitDefaultConfig(&local_cfg);
        cfg = &local_cfg;
    }

    float dz = (cfg->stick_deadzone >= 0.0f && cfg->stick_deadzone < 0.95f) ? cfg->stick_deadzone : 0.15f;
    float tt = (cfg->trigger_threshold >= 0.0f && cfg->trigger_threshold < 0.95f) ? cfg->trigger_threshold : 0.25f;

    float up    = eval_binding_analog(raw, &cfg->custom_bindings[CVL_KB_STICK_UP], dz, tt);
    float down  = eval_binding_analog(raw, &cfg->custom_bindings[CVL_KB_STICK_DOWN], dz, tt);
    float left  = eval_binding_analog(raw, &cfg->custom_bindings[CVL_KB_STICK_LEFT], dz, tt);
    float right = eval_binding_analog(raw, &cfg->custom_bindings[CVL_KB_STICK_RIGHT], dz, tt);

    float sx = clampf_unit(right - left);
    float sy = clampf_unit(up - down);
    int isx = (int)lroundf(sx * (float)CVL_N64_STICK_MAX);
    int isy = (int)lroundf(sy * (float)CVL_N64_STICK_MAX);
    if (isx > CVL_N64_STICK_MAX) isx = CVL_N64_STICK_MAX;
    if (isx < -CVL_N64_STICK_MAX) isx = -CVL_N64_STICK_MAX;
    if (isy > CVL_N64_STICK_MAX) isy = CVL_N64_STICK_MAX;
    if (isy < -CVL_N64_STICK_MAX) isy = -CVL_N64_STICK_MAX;
    out->stick_x = (int8_t)isx;
    out->stick_y = (int8_t)isy;

    float btn_thresh = (cfg->c_stick_threshold > 0.0f) ? cfg->c_stick_threshold : 0.45f;
    uint16_t btns = 0;
    static const uint16_t bit_map[CVL_KB_COUNT] = {
        0, 0, 0, 0,
        CVL_N64_A, CVL_N64_B,
        CVL_N64_C_UP, CVL_N64_C_DOWN, CVL_N64_C_LEFT, CVL_N64_C_RIGHT,
        CVL_N64_Z, CVL_N64_R, CVL_N64_L, CVL_N64_START,
        CVL_N64_DPAD_UP, CVL_N64_DPAD_DOWN, CVL_N64_DPAD_LEFT, CVL_N64_DPAD_RIGHT
    };

    for (int i = CVL_KB_A; i < CVL_KB_COUNT; i++) {
        const CvlCustomBinding *b = &cfg->custom_bindings[i];
        float th = btn_thresh;
        if (b->source_type == CVL_BIND_GC_AXIS && (b->index == 4 || b->index == 5)) {
            th = 0.05f;
        } else if (b->source_type == CVL_BIND_GC_AXIS || b->source_type == CVL_BIND_JOY_AXIS) {
            th = btn_thresh;
        } else {
            th = 0.5f;
        }
        if (eval_binding_analog(raw, b, dz, tt) >= th) {
            btns |= bit_map[i];
        }
    }

    out->buttons = btns;
    out->errnum = 0;
}

#ifndef CVL_CONTROLS_NO_SDL
static SDL_GameController *g_controllers[CVL_MAX_PADS] = {0};
static SDL_Joystick *g_raw_joysticks[CVL_MAX_PADS] = {0};
#endif

static CvlN64Pad g_pad_state[CVL_MAX_PADS];
static CvlXboxInput g_last_xbox[CVL_MAX_PADS];
static CvlModernInputState g_modern_state;
static bool g_kb_state[CVL_KB_COUNT];
static uint8_t g_raw_key_down[512];

static bool g_twin_crouch_toggled[CVL_MAX_PADS] = {0};
static bool g_prev_xb_b_crouch[CVL_MAX_PADS] = {0};
static CvlSlideSprintState g_slide_sprint_state[CVL_MAX_PADS] = {0};
static bool g_prev_xb_r3 = false;
static bool g_prev_xb_y = false;
static bool g_prev_xb_select = false;
static bool g_prev_xb_dpad_up = false;
static bool g_prev_xb_dpad_down = false;
static bool g_prev_xb_dpad_left = false;
static bool g_prev_xb_dpad_right = false;
static bool g_prev_key_e = false;
static bool g_prev_key_tab = false;
static bool g_prev_key_z = false;
static bool g_prev_key_x = false;
static bool g_prev_lmb = false;
static bool g_prev_rmb = false;
static uint8_t g_mouse_buttons_down[6] = {0};
static bool g_suppress_mouse_until_release[6] = {0};
static bool g_prev_mkb_lockon = false;
static atomic_bool g_menu_mode = false;

static int g_capture_action = -1;
static float g_capture_gc_baseline[8] = {0};
static float g_capture_joy_baseline[16] = {0};

static atomic_int g_active_device = CVL_INPUT_DEVICE_CONTROLLER;
static atomic_bool g_overlay_open = false;
static float g_mouse_move_accum = 0.0f;
static uint32_t g_mouse_accum_start_ms = 0;
enum {
    CVL_QM_CHORD_IDLE = 0,
    CVL_QM_CHORD_PENDING_BACK = 1,
    CVL_QM_CHORD_PENDING_START = 2,
    CVL_QM_CHORD_LATCHED = 3,
    CVL_QM_CHORD_PASSTHROUGH = 4
};
#ifndef CVL_CONTROLS_NO_SDL
static atomic_flag g_chord_lock = ATOMIC_FLAG_INIT;
static inline void lock_chord(void) {
    while (atomic_flag_test_and_set_explicit(&g_chord_lock, memory_order_acquire)) {
    }
}
static inline void unlock_chord(void) {
    atomic_flag_clear_explicit(&g_chord_lock, memory_order_release);
}
static int g_chord_state = CVL_QM_CHORD_IDLE;
static uint32_t g_chord_since_ms = 0u;
static int g_chord_tap_btn = 0;
static uint32_t g_chord_tap_until_ms = 0u;
static uint32_t g_quick_menu_last_trigger_ms = 0u;
static atomic_uint g_last_poll_ms = 0u;
#endif
static atomic_bool g_quick_menu_chord_pending = false;
static atomic_bool g_ff_chord_pending = false;
static atomic_bool g_save_chord_pending = false;
static atomic_bool g_load_chord_pending = false;
#ifndef CVL_CONTROLS_NO_SDL
static bool g_chord_prev_r3 = false;
static bool g_chord_prev_rb = false;
static bool g_chord_prev_lb = false;
static bool g_chord_suppress_r3 = false;
static bool g_chord_suppress_rb = false;
static bool g_chord_suppress_lb = false;
static uint32_t g_ff_chord_last_ms = 0u;
static uint32_t g_save_chord_last_ms = 0u;
static uint32_t g_load_chord_last_ms = 0u;
#endif

static uint32_t cvl_controls_ticks_ms(void) {
#ifndef CVL_CONTROLS_NO_SDL
    return SDL_GetTicks();
#else
    return 0u;
#endif
}

static bool cvl_is_hotkey_scancode(int scancode) {
    if (scancode >= 58 && scancode <= 72) return true;
    if (scancode >= 104 && scancode <= 115) return true;
    if (scancode == 226 || scancode == 227 || scancode == 230 || scancode == 231) return true;
    return false;
}

#ifdef CVL_CONTROLS_NO_SDL
enum {
    CVL_SC_A = 4, CVL_SC_C = 6, CVL_SC_D = 7, CVL_SC_E = 8,
    CVL_SC_F = 9, CVL_SC_Q = 20, CVL_SC_R = 21, CVL_SC_S = 22,
    CVL_SC_W = 26, CVL_SC_X = 27, CVL_SC_Z = 29,
    CVL_SC_RETURN = 40, CVL_SC_ESCAPE = 41, CVL_SC_TAB = 43, CVL_SC_SPACE = 44,
    CVL_SC_RIGHT = 79, CVL_SC_LEFT = 80, CVL_SC_DOWN = 81, CVL_SC_UP = 82
};
#else
#define CVL_SC_A SDL_SCANCODE_A
#define CVL_SC_C SDL_SCANCODE_C
#define CVL_SC_D SDL_SCANCODE_D
#define CVL_SC_E SDL_SCANCODE_E
#define CVL_SC_F SDL_SCANCODE_F
#define CVL_SC_Q SDL_SCANCODE_Q
#define CVL_SC_R SDL_SCANCODE_R
#define CVL_SC_S SDL_SCANCODE_S
#define CVL_SC_W SDL_SCANCODE_W
#define CVL_SC_X SDL_SCANCODE_X
#define CVL_SC_Z SDL_SCANCODE_Z
#define CVL_SC_RETURN SDL_SCANCODE_RETURN
#define CVL_SC_ESCAPE SDL_SCANCODE_ESCAPE
#define CVL_SC_TAB SDL_SCANCODE_TAB
#define CVL_SC_SPACE SDL_SCANCODE_SPACE
#define CVL_SC_RIGHT SDL_SCANCODE_RIGHT
#define CVL_SC_LEFT SDL_SCANCODE_LEFT
#define CVL_SC_DOWN SDL_SCANCODE_DOWN
#define CVL_SC_UP SDL_SCANCODE_UP
#endif

static void sample_raw_controller(int port, CvlRawControllerSnapshot *snap) {
    memset(snap, 0, sizeof(*snap));
    if (port == 0) {
        memcpy(snap->key_down, g_raw_key_down, sizeof(snap->key_down));
    }
#ifndef CVL_CONTROLS_NO_SDL
    SDL_Joystick *joy = NULL;
    SDL_GameController *gc = (port >= 0 && port < CVL_MAX_PADS) ? g_controllers[port] : NULL;
    if (gc && SDL_GameControllerGetAttached(gc)) {
        for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX && b < 24; b++) {
            snap->gc_buttons[b] = SDL_GameControllerGetButton(gc, (SDL_GameControllerButton)b) ? 1 : 0;
        }
        for (int a = 0; a < SDL_CONTROLLER_AXIS_MAX && a < 8; a++) {
            float val = (float)SDL_GameControllerGetAxis(gc, (SDL_GameControllerAxis)a) / 32767.0f;
            snap->gc_axes[a] = clampf_unit(val);
        }
        joy = SDL_GameControllerGetJoystick(gc);
    } else if (port >= 0 && port < CVL_MAX_PADS && g_raw_joysticks[port] && SDL_JoystickGetAttached(g_raw_joysticks[port])) {
        joy = g_raw_joysticks[port];
    }

    if (joy && SDL_JoystickGetAttached(joy)) {
        int nb = SDL_JoystickNumButtons(joy);
        for (int b = 0; b < nb && b < 32; b++) {
            snap->joy_buttons[b] = SDL_JoystickGetButton(joy, b) ? 1 : 0;
        }
        int na = SDL_JoystickNumAxes(joy);
        for (int a = 0; a < na && a < 16; a++) {
            float val = (float)SDL_JoystickGetAxis(joy, a) / 32767.0f;
            snap->joy_axes[a] = clampf_unit(val);
        }
        int nh = SDL_JoystickNumHats(joy);
        for (int h = 0; h < nh && h < 4; h++) {
            snap->joy_hats[h] = SDL_JoystickGetHat(joy, h);
        }
    }
    if (port == 0 && (g_chord_state == CVL_QM_CHORD_PENDING_BACK ||
                      g_chord_state == CVL_QM_CHORD_PENDING_START ||
                      g_chord_state == CVL_QM_CHORD_LATCHED)) {
        snap->gc_buttons[SDL_CONTROLLER_BUTTON_BACK] = 0;
        snap->gc_buttons[SDL_CONTROLLER_BUTTON_START] = 0;
        snap->joy_buttons[6] = 0;
        snap->joy_buttons[7] = 0;
    }
    if (port == 0 && g_chord_suppress_r3) {
        snap->gc_buttons[SDL_CONTROLLER_BUTTON_RIGHTSTICK] = 0;
        snap->joy_buttons[9] = 0;
    }
    if (port == 0 && g_chord_suppress_rb) {
        snap->gc_buttons[SDL_CONTROLLER_BUTTON_RIGHTSHOULDER] = 0;
        snap->joy_buttons[5] = 0;
    }
    if (port == 0 && g_chord_suppress_lb) {
        snap->gc_buttons[SDL_CONTROLLER_BUTTON_LEFTSHOULDER] = 0;
        snap->joy_buttons[4] = 0;
    }
#else
    (void)port;
#endif
}

#ifndef CVL_CONTROLS_NO_SDL
static void cvl_swap_pad_slots(int a, int b) {
    if (a == b || a < 0 || b < 0 || a >= CVL_MAX_PADS || b >= CVL_MAX_PADS) return;
    SDL_GameController *tmp_gc = g_controllers[a];
    g_controllers[a] = g_controllers[b];
    g_controllers[b] = tmp_gc;
    SDL_Joystick *tmp_joy = g_raw_joysticks[a];
    g_raw_joysticks[a] = g_raw_joysticks[b];
    g_raw_joysticks[b] = tmp_joy;
}

static bool cvl_joystick_looks_like_gamepad_open(int device_index, SDL_Joystick **out_joy) {
    if (out_joy) *out_joy = NULL;
    SDL_Joystick *joy = SDL_JoystickOpen(device_index);
    if (!joy) return false;
    if (SDL_JoystickNumButtons(joy) < 6) {
        SDL_JoystickClose(joy);
        return false;
    }
    if (out_joy) *out_joy = joy;
    return true;
}

static bool cvl_slot_has_activity(int slot, float trig_act, float stick_act) {
    if (slot < 0 || slot >= CVL_MAX_PADS) return false;
    SDL_GameController *gc = g_controllers[slot];
    if (gc && SDL_GameControllerGetAttached(gc)) {
        for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX; b++) {
            if (SDL_GameControllerGetButton(gc, (SDL_GameControllerButton)b) != 0) return true;
        }
        float lt = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERLEFT) / 32767.0f;
        float rt = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) / 32767.0f;
        float lx = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
        float ly = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
        float rx = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_RIGHTX) / 32767.0f;
        float ry = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_RIGHTY) / 32767.0f;
        if (lt >= trig_act || rt >= trig_act ||
            hypotf(lx, ly) >= stick_act || hypotf(rx, ry) >= stick_act) {
            return true;
        }
        return false;
    }
    SDL_Joystick *joy = g_raw_joysticks[slot];
    if (joy && SDL_JoystickGetAttached(joy)) {
        int nb = SDL_JoystickNumButtons(joy);
        for (int b = 0; b < nb && b < 32; b++) {
            if (SDL_JoystickGetButton(joy, b) != 0) return true;
        }
        int nh = SDL_JoystickNumHats(joy);
        for (int h = 0; h < nh && h < 4; h++) {
            if (SDL_JoystickGetHat(joy, h) != SDL_HAT_CENTERED) return true;
        }
        int na = SDL_JoystickNumAxes(joy);
        for (int a = 0; a + 1 < na && a < 4; a += 2) {
            float ax = (float)SDL_JoystickGetAxis(joy, a) / 32767.0f;
            float ay = (float)SDL_JoystickGetAxis(joy, a + 1) / 32767.0f;
            if (hypotf(ax, ay) >= stick_act) return true;
        }
    }
    return false;
}

static void cvl_read_raw_joystick_to_xbox(SDL_Joystick *joy, CvlXboxInput *out) {
    if (!joy || !SDL_JoystickGetAttached(joy) || !out) return;
    int nb = SDL_JoystickNumButtons(joy);
    out->a           = (nb > 0) && SDL_JoystickGetButton(joy, 0) != 0;
    out->b           = (nb > 1) && SDL_JoystickGetButton(joy, 1) != 0;
    out->x           = (nb > 2) && SDL_JoystickGetButton(joy, 2) != 0;
    out->y           = (nb > 3) && SDL_JoystickGetButton(joy, 3) != 0;
    out->lb          = (nb > 4) && SDL_JoystickGetButton(joy, 4) != 0;
    out->rb          = (nb > 5) && SDL_JoystickGetButton(joy, 5) != 0;
    out->back_select = (nb > 6) && SDL_JoystickGetButton(joy, 6) != 0;
    out->start       = (nb > 7) && SDL_JoystickGetButton(joy, 7) != 0;
    out->l3          = (nb > 8) && SDL_JoystickGetButton(joy, 8) != 0;
    out->r3          = (nb > 9) && SDL_JoystickGetButton(joy, 9) != 0;

    if (SDL_JoystickNumHats(joy) > 0) {
        Uint8 hat = SDL_JoystickGetHat(joy, 0);
        out->dpad_up    = (hat & SDL_HAT_UP) != 0;
        out->dpad_down  = (hat & SDL_HAT_DOWN) != 0;
        out->dpad_left  = (hat & SDL_HAT_LEFT) != 0;
        out->dpad_right = (hat & SDL_HAT_RIGHT) != 0;
    }

    int na = SDL_JoystickNumAxes(joy);
    if (na > 0) out->lx = clampf_unit((float)SDL_JoystickGetAxis(joy, 0) / 32767.0f);
    if (na > 1) out->ly = clampf_unit(-(float)SDL_JoystickGetAxis(joy, 1) / 32767.0f);
    if (na >= 6) {
        out->lt = clampf_unit(((float)SDL_JoystickGetAxis(joy, 2) / 32767.0f + 1.0f) * 0.5f);
        out->rx = clampf_unit((float)SDL_JoystickGetAxis(joy, 3) / 32767.0f);
        out->ry = clampf_unit(-(float)SDL_JoystickGetAxis(joy, 4) / 32767.0f);
        out->rt = clampf_unit(((float)SDL_JoystickGetAxis(joy, 5) / 32767.0f + 1.0f) * 0.5f);
    } else {
        if (na > 2) out->rx = clampf_unit((float)SDL_JoystickGetAxis(joy, 2) / 32767.0f);
        if (na > 3) out->ry = clampf_unit(-(float)SDL_JoystickGetAxis(joy, 3) / 32767.0f);
    }
}
#endif

void CvlControls_PromoteControllerByInstanceId(int instance_id) {
#ifndef CVL_CONTROLS_NO_SDL
    int found = -1;
    for (int i = 0; i < CVL_MAX_PADS; i++) {
        SDL_Joystick *joy = NULL;
        if (g_controllers[i] && SDL_GameControllerGetAttached(g_controllers[i])) {
            joy = SDL_GameControllerGetJoystick(g_controllers[i]);
        } else if (g_raw_joysticks[i] && SDL_JoystickGetAttached(g_raw_joysticks[i])) {
            joy = g_raw_joysticks[i];
        }
        if (joy && SDL_JoystickInstanceID(joy) == (SDL_JoystickID)instance_id) {
            found = i;
            break;
        }
    }
    if (found > 0 && (!g_controllers[0] || !cvl_slot_has_activity(0, 0.30f, 0.30f))) {
        cvl_swap_pad_slots(0, found);
    }
#else
    (void)instance_id;
#endif
}

#ifndef CVL_CONTROLS_NO_SDL
static void cvl_step_quick_menu_chord(bool raw_back, bool raw_start, uint32_t now_ms, bool *out_back, bool *out_start) {
    const bool any_down = raw_back || raw_start;
    const bool both_down = raw_back && raw_start;
    bool eff_back = false;
    bool eff_start = false;

    if (g_chord_state == CVL_QM_CHORD_LATCHED) {
        if (!any_down) {
            g_chord_state = CVL_QM_CHORD_IDLE;
        }
    } else if (both_down) {
        g_chord_state = CVL_QM_CHORD_LATCHED;
        g_chord_tap_btn = 0;
        g_chord_tap_until_ms = 0u;
        if ((now_ms - g_quick_menu_last_trigger_ms) >= 400u) {
            g_quick_menu_last_trigger_ms = now_ms;
            atomic_store(&g_quick_menu_chord_pending, true);
            fprintf(stderr, "[QuickMenu] Select+Start chord triggered\n");
        }
    } else if (g_chord_state == CVL_QM_CHORD_IDLE) {
        if (raw_back) {
            g_chord_state = CVL_QM_CHORD_PENDING_BACK;
            g_chord_since_ms = now_ms;
        } else if (raw_start) {
            g_chord_state = CVL_QM_CHORD_PENDING_START;
            g_chord_since_ms = now_ms;
        }
    } else if (g_chord_state == CVL_QM_CHORD_PENDING_BACK) {
        if (!raw_back) {
            g_chord_state = CVL_QM_CHORD_IDLE;
            g_chord_tap_btn = 1;
            g_chord_tap_until_ms = now_ms + 75u;
        } else if ((now_ms - g_chord_since_ms) >= 110u) {
            g_chord_state = CVL_QM_CHORD_PASSTHROUGH;
            eff_back = true;
        }
    } else if (g_chord_state == CVL_QM_CHORD_PENDING_START) {
        if (!raw_start) {
            g_chord_state = CVL_QM_CHORD_IDLE;
            g_chord_tap_btn = 2;
            g_chord_tap_until_ms = now_ms + 75u;
        } else if ((now_ms - g_chord_since_ms) >= 110u) {
            g_chord_state = CVL_QM_CHORD_PASSTHROUGH;
            eff_start = true;
        }
    } else if (g_chord_state == CVL_QM_CHORD_PASSTHROUGH) {
        if (!any_down) {
            g_chord_state = CVL_QM_CHORD_IDLE;
        } else {
            eff_back = raw_back;
            eff_start = raw_start;
        }
    }

    if (g_chord_tap_btn != 0) {
        if ((int32_t)(g_chord_tap_until_ms - now_ms) > 0 && g_chord_state != CVL_QM_CHORD_LATCHED) {
            if (g_chord_tap_btn == 1) eff_back = true;
            if (g_chord_tap_btn == 2) eff_start = true;
        } else {
            g_chord_tap_btn = 0;
            g_chord_tap_until_ms = 0u;
        }
    }

    if (out_back) *out_back = eff_back;
    if (out_start) *out_start = eff_start;
}
#endif

#ifndef CVL_CONTROLS_NO_SDL
static void cvl_step_emu_chords(bool raw_back, bool raw_r3, bool raw_rb, bool raw_lb,
                                    uint32_t now_ms,
                                    bool *io_back, bool *io_r3, bool *io_rb, bool *io_lb) {
    if (!raw_r3) g_chord_suppress_r3 = false;
    if (!raw_rb) g_chord_suppress_rb = false;
    if (!raw_lb) g_chord_suppress_lb = false;

    const bool allow_chords = !atomic_load(&g_overlay_open) && (g_capture_action < 0);
    if (allow_chords && raw_back) {
        if (raw_r3 && !g_chord_prev_r3) {
            g_chord_state = CVL_QM_CHORD_LATCHED;
            g_chord_tap_btn = 0;
            g_chord_tap_until_ms = 0u;
            g_chord_suppress_r3 = true;
            if ((now_ms - g_ff_chord_last_ms) >= 250u) {
                g_ff_chord_last_ms = now_ms;
                atomic_store(&g_ff_chord_pending, true);
                fprintf(stderr, "[Hotkeys] Select+R3 chord triggered (Fast Forward)\n");
            }
        }
        if (raw_rb && !g_chord_prev_rb) {
            g_chord_state = CVL_QM_CHORD_LATCHED;
            g_chord_tap_btn = 0;
            g_chord_tap_until_ms = 0u;
            g_chord_suppress_rb = true;
            if ((now_ms - g_save_chord_last_ms) >= 350u) {
                g_save_chord_last_ms = now_ms;
                atomic_store(&g_save_chord_pending, true);
                fprintf(stderr, "[Hotkeys] Select+R1 chord triggered (Save State)\n");
            }
        }
        if (raw_lb && !g_chord_prev_lb) {
            g_chord_state = CVL_QM_CHORD_LATCHED;
            g_chord_tap_btn = 0;
            g_chord_tap_until_ms = 0u;
            g_chord_suppress_lb = true;
            if ((now_ms - g_load_chord_last_ms) >= 350u) {
                g_load_chord_last_ms = now_ms;
                atomic_store(&g_load_chord_pending, true);
                fprintf(stderr, "[Hotkeys] Select+L1 chord triggered (Load State)\n");
            }
        }
    }
    g_chord_prev_r3 = raw_r3;
    g_chord_prev_rb = raw_rb;
    g_chord_prev_lb = raw_lb;

    if (g_chord_state == CVL_QM_CHORD_LATCHED && io_back) *io_back = false;
    if (g_chord_suppress_r3 && io_r3) *io_r3 = false;
    if (g_chord_suppress_rb && io_rb) *io_rb = false;
    if (g_chord_suppress_lb && io_lb) *io_lb = false;
}

static void cvl_fallback_poll_emu_chords(void) {
    const uint32_t now_ms = cvl_controls_ticks_ms();
    const uint32_t last_poll = (uint32_t)atomic_load_explicit(&g_last_poll_ms, memory_order_acquire);
    if ((now_ms - last_poll) <= 100u) return;
    bool any_back = false, any_r3 = false, any_rb = false, any_lb = false;
    for (int i = 0; i < CVL_MAX_PADS; i++) {
        if (g_controllers[i] && SDL_GameControllerGetAttached(g_controllers[i])) {
            if (SDL_GameControllerGetButton(g_controllers[i], SDL_CONTROLLER_BUTTON_BACK)) any_back = true;
            if (SDL_GameControllerGetButton(g_controllers[i], SDL_CONTROLLER_BUTTON_RIGHTSTICK)) any_r3 = true;
            if (SDL_GameControllerGetButton(g_controllers[i], SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) any_rb = true;
            if (SDL_GameControllerGetButton(g_controllers[i], SDL_CONTROLLER_BUTTON_LEFTSHOULDER)) any_lb = true;
        } else if (g_raw_joysticks[i] && SDL_JoystickGetAttached(g_raw_joysticks[i])) {
            int nb = SDL_JoystickNumButtons(g_raw_joysticks[i]);
            if (nb > 4 && SDL_JoystickGetButton(g_raw_joysticks[i], 4)) any_lb = true;
            if (nb > 5 && SDL_JoystickGetButton(g_raw_joysticks[i], 5)) any_rb = true;
            if (nb > 6 && SDL_JoystickGetButton(g_raw_joysticks[i], 6)) any_back = true;
            if (nb > 9 && SDL_JoystickGetButton(g_raw_joysticks[i], 9)) any_r3 = true;
        }
    }
    bool eb = false, er3 = false, erb = false, elb = false;
    lock_chord();
    cvl_step_emu_chords(any_back, any_r3, any_rb, any_lb, now_ms, &eb, &er3, &erb, &elb);
    unlock_chord();
}
#endif

bool CvlControls_CheckFastForwardChord(void) {
    if (atomic_exchange(&g_ff_chord_pending, false)) return true;
#ifndef CVL_CONTROLS_NO_SDL
    if (!atomic_load(&g_overlay_open)) {
        cvl_fallback_poll_emu_chords();
        return atomic_exchange(&g_ff_chord_pending, false);
    }
#endif
    return false;
}

bool CvlControls_CheckSaveStateChord(void) {
    if (atomic_exchange(&g_save_chord_pending, false)) return true;
#ifndef CVL_CONTROLS_NO_SDL
    if (!atomic_load(&g_overlay_open)) {
        cvl_fallback_poll_emu_chords();
        return atomic_exchange(&g_save_chord_pending, false);
    }
#endif
    return false;
}

bool CvlControls_CheckLoadStateChord(void) {
    if (atomic_exchange(&g_load_chord_pending, false)) return true;
#ifndef CVL_CONTROLS_NO_SDL
    if (!atomic_load(&g_overlay_open)) {
        cvl_fallback_poll_emu_chords();
        return atomic_exchange(&g_load_chord_pending, false);
    }
#endif
    return false;
}

bool CvlControls_CheckQuickMenuChord(void) {
    if (atomic_exchange(&g_quick_menu_chord_pending, false)) {
        return true;
    }
#ifndef CVL_CONTROLS_NO_SDL
    const uint32_t now_ms = cvl_controls_ticks_ms();
    const uint32_t last_poll = (uint32_t)atomic_load_explicit(&g_last_poll_ms, memory_order_acquire);
    if (atomic_load(&g_overlay_open) || (now_ms - last_poll) > 100u) {
        bool any_back = false;
        bool any_start = false;
        for (int i = 0; i < CVL_MAX_PADS; i++) {
            if (g_controllers[i] && SDL_GameControllerGetAttached(g_controllers[i])) {
                if (SDL_GameControllerGetButton(g_controllers[i], SDL_CONTROLLER_BUTTON_BACK)) any_back = true;
                if (SDL_GameControllerGetButton(g_controllers[i], SDL_CONTROLLER_BUTTON_START)) any_start = true;
            } else if (g_raw_joysticks[i] && SDL_JoystickGetAttached(g_raw_joysticks[i])) {
                int nb = SDL_JoystickNumButtons(g_raw_joysticks[i]);
                if (nb >= 8) {
                    if (SDL_JoystickGetButton(g_raw_joysticks[i], 6)) any_back = true;
                    if (SDL_JoystickGetButton(g_raw_joysticks[i], 7)) any_start = true;
                }
            }
        }
        bool eb = false, es = false;
        lock_chord();
        cvl_step_quick_menu_chord(any_back, any_start, now_ms, &eb, &es);
        unlock_chord();
        return atomic_exchange(&g_quick_menu_chord_pending, false);
    }
#endif
    return false;
}

void CvlControls_Init(void) {
    memset(g_pad_state, 0, sizeof(g_pad_state));
    memset(g_last_xbox, 0, sizeof(g_last_xbox));
    memset(g_kb_state, 0, sizeof(g_kb_state));
    memset(g_raw_key_down, 0, sizeof(g_raw_key_down));
    memset(g_twin_crouch_toggled, 0, sizeof(g_twin_crouch_toggled));
    memset(g_prev_xb_b_crouch, 0, sizeof(g_prev_xb_b_crouch));
    memset(g_slide_sprint_state, 0, sizeof(g_slide_sprint_state));
    g_prev_xb_r3 = false;
    lock_modern();
    memset(&g_modern_state, 0, sizeof(g_modern_state));
    g_modern_state.mouse_norm_x = 0.5f;
    g_modern_state.mouse_norm_y = 0.5f;
    memset(g_mouse_buttons_down, 0, sizeof(g_mouse_buttons_down));
    memset(g_suppress_mouse_until_release, 0, sizeof(g_suppress_mouse_until_release));
    g_prev_mkb_lockon = false;
    unlock_modern();
    atomic_store_explicit(&g_menu_mode, false, memory_order_release);
    g_capture_action = -1;
#ifndef CVL_CONTROLS_NO_SDL
    g_chord_state = CVL_QM_CHORD_IDLE;
    g_chord_tap_btn = 0;
    g_chord_tap_until_ms = 0u;
#endif
    atomic_store(&g_quick_menu_chord_pending, false);
    atomic_store(&g_ff_chord_pending, false);
    atomic_store(&g_save_chord_pending, false);
    atomic_store(&g_load_chord_pending, false);
#ifndef CVL_CONTROLS_NO_SDL
    g_chord_prev_r3 = false;
    g_chord_prev_rb = false;
    g_chord_prev_lb = false;
    g_chord_suppress_r3 = false;
    g_chord_suppress_rb = false;
    g_chord_suppress_lb = false;
    g_ff_chord_last_ms = 0u;
    g_save_chord_last_ms = 0u;
    g_load_chord_last_ms = 0u;
#endif

#ifndef CVL_CONTROLS_NO_SDL
    for (int i = 0; i < CVL_MAX_PADS; i++) {
        g_controllers[i] = NULL;
        g_raw_joysticks[i] = NULL;
        g_pad_state[i].errnum = (i == 0) ? 0 : 1;
    }
    int n = SDL_NumJoysticks();
    int slot = 0;
    for (int i = 0; i < n && slot < CVL_MAX_PADS; i++) {
        if (SDL_IsGameController(i)) {
            g_controllers[slot] = SDL_GameControllerOpen(i);
            if (g_controllers[slot]) {
                g_pad_state[slot].errnum = 0;
                slot++;
            }
        }
    }
    for (int i = 0; i < n && slot < CVL_MAX_PADS; i++) {
        if (!SDL_IsGameController(i)) {
            SDL_Joystick *raw = NULL;
            if (cvl_joystick_looks_like_gamepad_open(i, &raw) && raw) {
                g_raw_joysticks[slot] = raw;
                g_pad_state[slot].errnum = 0;
                slot++;
            }
        }
    }
#endif
    atomic_store(&g_overlay_open, false);
    g_mouse_move_accum = 0.0f;
    g_mouse_accum_start_ms = 0u;
    atomic_store(&g_active_device,
                 CvlControls_HasAnyConnectedController() ? CVL_INPUT_DEVICE_CONTROLLER : CVL_INPUT_DEVICE_MKB);
}

void CvlControls_SetOverlayOpen(bool open) {
    atomic_store(&g_overlay_open, open);
    if (open) {
        g_mouse_move_accum = 0.0f;
    }
}

void CvlControls_SetActiveInputDevice(CvlInputDevice device) {
    int prev = atomic_exchange(&g_active_device, (int)device);
    if (prev != (int)device) {
        g_mouse_move_accum = 0.0f;
        CvlControls_FlushMouseDelta();
    }
}

CvlInputDevice CvlControls_GetActiveInputDevice(void) {
    return (CvlInputDevice)atomic_load(&g_active_device);
}

void CvlControls_NoteControllerActivity(void) {
    if (atomic_load(&g_overlay_open)) return;
    CvlControls_SetActiveInputDevice(CVL_INPUT_DEVICE_CONTROLLER);
}

void CvlControls_NoteMkbActivity(void) {
    if (atomic_load(&g_overlay_open)) return;
    CvlControls_SetActiveInputDevice(CVL_INPUT_DEVICE_MKB);
}

CvlControlProfile CvlControls_GetEffectiveProfile(const CvlControlConfig *cfg) {
    if (!cfg) {
        return (CvlControls_GetActiveInputDevice() == CVL_INPUT_DEVICE_MKB)
            ? CVL_PROFILE_MKB
            : CVL_PROFILE_MODERN;
    }
    if (cfg->custom_controls || stricmp_ascii(cfg->profile_name, "Custom") == 0) {
        return CVL_PROFILE_CUSTOM;
    }
    if (CvlControls_GetActiveInputDevice() == CVL_INPUT_DEVICE_MKB) {
        return CVL_PROFILE_MKB;
    }
    return cfg->classic_controls ? CVL_PROFILE_CLASSIC : CVL_PROFILE_MODERN;
}

const char *CvlControls_ActiveModeDisplayName(const CvlControlConfig *cfg) {
    CvlControlProfile eff = CvlControls_GetEffectiveProfile(cfg);
    switch (eff) {
    case CVL_PROFILE_CUSTOM:  return "Custom";
    case CVL_PROFILE_MKB:     return "MKB (Mouse & Keyboard)";
    case CVL_PROFILE_CLASSIC: return "Classic (Controller)";
    case CVL_PROFILE_MODERN:
    default:                  return "Modern (Controller)";
    }
}

void CvlControls_Shutdown(void) {
    CvlControls_StopAllRumble();
#ifndef CVL_CONTROLS_NO_SDL
    for (int i = 0; i < CVL_MAX_PADS; i++) {
        if (g_controllers[i]) {
            SDL_GameControllerClose(g_controllers[i]);
            g_controllers[i] = NULL;
        }
        if (g_raw_joysticks[i]) {
            SDL_JoystickClose(g_raw_joysticks[i]);
            g_raw_joysticks[i] = NULL;
        }
    }
#endif
}

void CvlControls_SetKeyboardBit(int key_action, bool pressed) {
    if (key_action >= 0 && key_action < CVL_KB_COUNT) {
        g_kb_state[key_action] = pressed;
    }
}

void CvlControls_SetKeyScancode(int scancode, bool pressed) {
    if (scancode >= 0 && scancode < 512) {
        g_raw_key_down[scancode] = pressed ? 1 : 0;
        if (pressed && scancode > 0 && !cvl_is_hotkey_scancode(scancode)) {
            CvlControls_NoteMkbActivity();
        }
    }
}

bool CvlControls_IsKeyScancodeDown(int scancode) {
    if (scancode >= 0 && scancode < 512) {
        return g_raw_key_down[scancode] != 0;
    }
    return false;
}

void CvlControls_GetMouseSnapshot(float *out_norm_x, float *out_norm_y, bool *out_lmb, bool *out_rmb) {
    lock_modern();
    if (out_norm_x) *out_norm_x = g_modern_state.mouse_norm_x;
    if (out_norm_y) *out_norm_y = g_modern_state.mouse_norm_y;
    if (out_lmb) *out_lmb = g_mouse_buttons_down[1] != 0;
    if (out_rmb) *out_rmb = g_mouse_buttons_down[3] != 0;
    unlock_modern();
}

void CvlControls_FlushMouseDelta(void) {
    lock_modern();
    g_modern_state.mouse_dx = 0.0f;
    g_modern_state.mouse_dy = 0.0f;
    unlock_modern();
}

void CvlControls_OnGameplayResume(void) {
    lock_modern();
    for (int b = 1; b <= 5; b++) {
        g_suppress_mouse_until_release[b] = (g_mouse_buttons_down[b] != 0);
    }
    g_modern_state.dodge_edge = false;
    g_modern_state.lockon_toggle_edge = false;
    g_modern_state.lockon_held = false;
    g_modern_state.lockon_press_edge = false;
    g_modern_state.recenter_edge = false;
    g_modern_state.slide_edge = false;
    g_modern_state.sprint_held = false;
    g_modern_state.target_cycle_delta = 0;
    unlock_modern();
    g_twin_crouch_toggled[0] = false;
    g_prev_xb_b_crouch[0] = g_last_xbox[0].b;
    g_slide_sprint_state[0].prev_down = g_last_xbox[0].b;
    g_slide_sprint_state[0].holding = false;
    g_slide_sprint_state[0].sprint_active = false;
    g_slide_sprint_state[0].suppress_until_release = g_last_xbox[0].b;
    g_slide_sprint_state[0].press_time_ms = 0;
    g_prev_xb_r3 = g_last_xbox[0].r3;
    g_prev_mkb_lockon = false;
}

void CvlControls_FeedMouseMotion(float dx, float dy, float norm_x, float norm_y) {
    float abs_delta = fabsf(dx) + fabsf(dy);
    if (!atomic_load(&g_overlay_open) && abs_delta > 0.0f) {
        if (abs_delta >= 3.0f) {
            g_mouse_move_accum = 0.0f;
            CvlControls_NoteMkbActivity();
        } else {
            uint32_t now = cvl_controls_ticks_ms();
            if (g_mouse_move_accum <= 0.0f || (now - g_mouse_accum_start_ms) > 250u) {
                g_mouse_move_accum = 0.0f;
                g_mouse_accum_start_ms = now;
            }
            g_mouse_move_accum += abs_delta;
            if (g_mouse_move_accum >= 6.0f) {
                g_mouse_move_accum = 0.0f;
                CvlControls_NoteMkbActivity();
            }
        }
    }
    lock_modern();
    g_modern_state.mouse_dx += dx;
    g_modern_state.mouse_dy += dy;
    if (norm_x >= 0.0f && norm_x <= 1.0f) g_modern_state.mouse_norm_x = norm_x;
    if (norm_y >= 0.0f && norm_y <= 1.0f) g_modern_state.mouse_norm_y = norm_y;
    unlock_modern();
}

void CvlControls_FeedMouseButton(int button, bool pressed) {
    if (pressed) {
        CvlControls_NoteMkbActivity();
    }
    lock_modern();
    if (button >= 1 && button <= 5) {
        g_mouse_buttons_down[button] = pressed ? 1 : 0;
        if (!pressed) {
            g_suppress_mouse_until_release[button] = false;
        }
    }
    if (button == 1) {
        g_modern_state.mouse_lmb_held = pressed;
        if (pressed && !g_prev_lmb) {
            g_modern_state.menu_accept_edge = true;
        }
        g_prev_lmb = pressed;
    } else if (button == 3) {
        g_modern_state.mouse_rmb_held = pressed;
        if (pressed && !g_prev_rmb) {
            g_modern_state.menu_back_edge = true;
        }
        g_prev_rmb = pressed;
    }
    unlock_modern();
}

void CvlControls_FeedMouseWheel(int wheel_y) {
    if (wheel_y == 0) return;
    CvlControls_NoteMkbActivity();
    int dir = (wheel_y > 0) ? 1 : -1;
    bool q_held = (g_raw_key_down[CVL_SC_Q] != 0);
    lock_modern();
    g_modern_state.target_cycle_delta += dir;
    if (q_held) {
        g_modern_state.gadget_cycle_delta += dir;
    } else {
        g_modern_state.weapon_cycle_delta += dir;
    }
    unlock_modern();
}

void CvlControls_SetMenuMode(bool in_menu) {
    atomic_store_explicit(&g_menu_mode, in_menu, memory_order_release);
}

bool CvlControls_IsMenuMode(void) {
    return atomic_load_explicit(&g_menu_mode, memory_order_acquire);
}

void CvlControls_BeginCapture(int kb_action) {
    if (kb_action < 0 || kb_action >= CVL_KB_COUNT) return;
    g_capture_action = kb_action;
    CvlRawControllerSnapshot snap;
    sample_raw_controller(0, &snap);
    memcpy(g_capture_gc_baseline, snap.gc_axes, sizeof(g_capture_gc_baseline));
    memcpy(g_capture_joy_baseline, snap.joy_axes, sizeof(g_capture_joy_baseline));
}

void CvlControls_CancelCapture(void) {
    g_capture_action = -1;
}

bool CvlControls_IsCapturing(int *out_kb_action) {
    if (out_kb_action) *out_kb_action = g_capture_action;
    return g_capture_action >= 0;
}

bool CvlControls_PollCapture(CvlControlConfig *cfg) {
    if (!cfg || g_capture_action < 0 || g_capture_action >= CVL_KB_COUNT) {
        return false;
    }

    CvlRawControllerSnapshot snap;
    sample_raw_controller(0, &snap);

    if (snap.key_down[CVL_SC_ESCAPE]) {
        g_capture_action = -1;
        return false;
    }

    CvlCustomBinding found = { CVL_BIND_NONE, 0, 0 };
    bool matched = false;

    for (int b = 0; b < 24 && !matched; b++) {
        if (snap.gc_buttons[b]) {
            found = (CvlCustomBinding){ CVL_BIND_GC_BUTTON, (int16_t)b, 0 };
            matched = true;
        }
    }
    for (int a = 0; a < 8 && !matched; a++) {
        float v = snap.gc_axes[a];
        float base = g_capture_gc_baseline[a];
        if (fabsf(v) >= 0.65f && fabsf(v - base) >= 0.40f) {
            found = (CvlCustomBinding){ CVL_BIND_GC_AXIS, (int16_t)a, (v < 0.0f) ? (int8_t)-1 : (int8_t)+1 };
            matched = true;
        }
    }
    for (int h = 0; h < 4 && !matched; h++) {
        if (snap.joy_hats[h] != 0) {
            int8_t dir = (int8_t)(snap.joy_hats[h] & 0x0Fu);
            if (dir & 1) dir = 1;
            else if (dir & 2) dir = 2;
            else if (dir & 4) dir = 4;
            else if (dir & 8) dir = 8;
            if (dir != 0) {
                found = (CvlCustomBinding){ CVL_BIND_JOY_HAT, (int16_t)h, dir };
                matched = true;
            }
        }
    }
    for (int b = 0; b < 32 && !matched; b++) {
        if (snap.joy_buttons[b]) {
            found = (CvlCustomBinding){ CVL_BIND_JOY_BUTTON, (int16_t)b, 0 };
            matched = true;
        }
    }
    for (int a = 0; a < 16 && !matched; a++) {
        float v = snap.joy_axes[a];
        float base = g_capture_joy_baseline[a];
        if (fabsf(v) >= 0.65f && fabsf(v - base) >= 0.40f) {
            found = (CvlCustomBinding){ CVL_BIND_JOY_AXIS, (int16_t)a, (v < 0.0f) ? (int8_t)-1 : (int8_t)+1 };
            matched = true;
        }
    }
    for (int k = 4; k < 512 && !matched; k++) {
        if (k == CVL_SC_ESCAPE) continue;
        if (snap.key_down[k]) {
            found = (CvlCustomBinding){ CVL_BIND_KEY, (int16_t)k, 0 };
            matched = true;
        }
    }

    if (matched) {
        cfg->custom_bindings[g_capture_action] = found;
        g_capture_action = -1;
        return true;
    }
    return false;
}

static bool is_mkb_binding_down_locked(const CvlMkbBinding *b, bool menu_mode) {
    if (!b) return false;
    if (b->type == CVL_MKB_BIND_KEY) {
        return (b->code >= 0 && b->code < 512 && g_raw_key_down[b->code] != 0);
    }
    if (b->type == CVL_MKB_BIND_MOUSE_BUTTON) {
        if (menu_mode) return false;
        if (b->code >= 1 && b->code <= 5) {
            return (g_mouse_buttons_down[b->code] != 0) && !g_suppress_mouse_until_release[b->code];
        }
    }
    return false;
}

static bool is_scancode_bound_in_mkb(const CvlMkbBinding mkb[CVL_MKB_ACTION_COUNT], int16_t scancode) {
    for (int i = 0; i < CVL_MKB_ACTION_COUNT; i++) {
        if (mkb[i].type == CVL_MKB_BIND_KEY && mkb[i].code == scancode) {
            return true;
        }
    }
    return false;
}

void CvlControls_Poll(const CvlControlConfig *cfg) {
#ifndef CVL_CONTROLS_NO_SDL
    atomic_store_explicit(&g_last_poll_ms, (unsigned int)cvl_controls_ticks_ms(), memory_order_release);
    int n = SDL_NumJoysticks();
    for (int i = 0; i < CVL_MAX_PADS; i++) {
        if (g_controllers[i] && !SDL_GameControllerGetAttached(g_controllers[i])) {
            SDL_GameControllerClose(g_controllers[i]);
            g_controllers[i] = NULL;
        }
        if (g_raw_joysticks[i] && !SDL_JoystickGetAttached(g_raw_joysticks[i])) {
            SDL_JoystickClose(g_raw_joysticks[i]);
            g_raw_joysticks[i] = NULL;
        }
    }
    for (int pass = 0; pass < 2; pass++) {
        for (int j = 0; j < n; j++) {
            const bool is_gc = (SDL_IsGameController(j) == SDL_TRUE);
            if ((pass == 0 && !is_gc) || (pass == 1 && is_gc)) {
                continue;
            }
            bool already = false;
            SDL_JoystickID jid = SDL_JoystickGetDeviceInstanceID(j);
            for (int i = 0; i < CVL_MAX_PADS; i++) {
                SDL_Joystick *joy = NULL;
                if (g_controllers[i]) joy = SDL_GameControllerGetJoystick(g_controllers[i]);
                else if (g_raw_joysticks[i]) joy = g_raw_joysticks[i];
                if (joy && SDL_JoystickInstanceID(joy) == jid) {
                    already = true;
                    break;
                }
            }
            if (!already) {
                if (is_gc && !g_controllers[0] && g_raw_joysticks[0]) {
                    for (int k = 1; k < CVL_MAX_PADS; k++) {
                        if (!g_controllers[k] && !g_raw_joysticks[k]) {
                            cvl_swap_pad_slots(0, k);
                            break;
                        }
                    }
                }
                for (int i = 0; i < CVL_MAX_PADS; i++) {
                    if (!g_controllers[i] && !g_raw_joysticks[i]) {
                        if (is_gc) {
                            g_controllers[i] = SDL_GameControllerOpen(j);
                        } else {
                            SDL_Joystick *raw = NULL;
                            if (cvl_joystick_looks_like_gamepad_open(j, &raw) && raw) {
                                g_raw_joysticks[i] = raw;
                            }
                        }
                        break;
                    }
                }
            }
        }
    }
#endif

    CvlControlConfig local_cfg;
    if (!cfg) {
        CvlControls_InitDefaultConfig(&local_cfg);
        cfg = &local_cfg;
    }

#ifndef CVL_CONTROLS_NO_SDL
    {
        const float trig_act = fmaxf(cfg->trigger_threshold, 0.30f);
        const float stick_act = fmaxf(cfg->stick_deadzone + 0.12f, 0.30f);
        const bool slot0_active = cvl_slot_has_activity(0, trig_act, stick_act);
        bool any_pad_active = slot0_active;
        for (int i = 1; i < CVL_MAX_PADS; i++) {
            if (cvl_slot_has_activity(i, trig_act, stick_act)) {
                any_pad_active = true;
                if (!slot0_active && !g_controllers[0]) {
                    cvl_swap_pad_slots(0, i);
                } else if (!slot0_active) {
                    cvl_swap_pad_slots(0, i);
                }
                break;
            }
        }
        if (!atomic_load(&g_overlay_open) && any_pad_active) {
            CvlControls_NoteControllerActivity();
        }
    }
#endif

    CvlControlProfile prof = CvlControls_GetEffectiveProfile(cfg);
    float dz = (cfg->stick_deadzone >= 0.0f && cfg->stick_deadzone < 0.95f) ? cfg->stick_deadzone : 0.15f;
    float tt = (cfg->trigger_threshold >= 0.0f && cfg->trigger_threshold < 0.95f) ? cfg->trigger_threshold : 0.25f;

    for (int p = 0; p < CVL_MAX_PADS; p++) {
        CvlXboxInput xb;
        memset(&xb, 0, sizeof(xb));

#ifndef CVL_CONTROLS_NO_SDL
        SDL_GameController *gc = g_controllers[p];
        if (gc && SDL_GameControllerGetAttached(gc)) {
            xb.a           = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_A) != 0;
            xb.b           = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_B) != 0;
            xb.x           = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_X) != 0;
            xb.y           = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_Y) != 0;
            xb.lb          = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_LEFTSHOULDER) != 0;
            xb.rb          = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) != 0;
            xb.back_select = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_BACK) != 0;
            xb.start       = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_START) != 0;
            xb.dpad_up     = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_UP) != 0;
            xb.dpad_down   = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_DOWN) != 0;
            xb.dpad_left   = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_LEFT) != 0;
            xb.dpad_right  = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) != 0;
            xb.l3          = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_LEFTSTICK) != 0;
            xb.r3          = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_RIGHTSTICK) != 0;

            xb.lt = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERLEFT) / 32767.0f;
            xb.rt = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) / 32767.0f;
            xb.lx = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
            xb.ly = -(float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
            xb.rx = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_RIGHTX) / 32767.0f;
            xb.ry = -(float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_RIGHTY) / 32767.0f;
        } else if (g_raw_joysticks[p] && SDL_JoystickGetAttached(g_raw_joysticks[p])) {
            cvl_read_raw_joystick_to_xbox(g_raw_joysticks[p], &xb);
        }
        if (p == 0) {
            bool eb = false, es = false;
            bool er3 = xb.r3, erb = xb.rb, elb = xb.lb;
            const uint32_t now_ms = cvl_controls_ticks_ms();
            lock_chord();
            cvl_step_quick_menu_chord(xb.back_select, xb.start, now_ms, &eb, &es);
            cvl_step_emu_chords(xb.back_select, xb.r3, xb.rb, xb.lb, now_ms, &eb, &er3, &erb, &elb);
            unlock_chord();
            xb.back_select = eb;
            xb.start = es;
            xb.r3 = er3;
            xb.rb = erb;
            xb.lb = elb;
        } else if (xb.back_select && (xb.start || xb.r3 || xb.rb || xb.lb)) {
            const uint32_t now_ms = cvl_controls_ticks_ms();
            const bool trig_start = xb.start;
            const bool trig_r3 = xb.r3;
            const bool trig_rb = xb.rb;
            const bool trig_lb = xb.lb;
            xb.back_select = false;
            lock_chord();
            g_chord_state = CVL_QM_CHORD_LATCHED;
            if (trig_start) {
                xb.start = false;
                if ((now_ms - g_quick_menu_last_trigger_ms) >= 400u) {
                    g_quick_menu_last_trigger_ms = now_ms;
                    atomic_store(&g_quick_menu_chord_pending, true);
                    fprintf(stderr, "[QuickMenu] Select+Start chord triggered (pad %d)\n", p);
                }
            } else if (!atomic_load(&g_overlay_open) && (g_capture_action < 0)) {
                if (trig_r3) {
                    xb.r3 = false;
                    if ((now_ms - g_ff_chord_last_ms) >= 250u) {
                        g_ff_chord_last_ms = now_ms;
                        atomic_store(&g_ff_chord_pending, true);
                        fprintf(stderr, "[Hotkeys] Select+R3 chord triggered (pad %d)\n", p);
                    }
                }
                if (trig_rb) {
                    xb.rb = false;
                    if ((now_ms - g_save_chord_last_ms) >= 350u) {
                        g_save_chord_last_ms = now_ms;
                        atomic_store(&g_save_chord_pending, true);
                        fprintf(stderr, "[Hotkeys] Select+R1 chord triggered (pad %d)\n", p);
                    }
                }
                if (trig_lb) {
                    xb.lb = false;
                    if ((now_ms - g_load_chord_last_ms) >= 350u) {
                        g_load_chord_last_ms = now_ms;
                        atomic_store(&g_load_chord_pending, true);
                        fprintf(stderr, "[Hotkeys] Select+L1 chord triggered (pad %d)\n", p);
                    }
                }
            }
            unlock_chord();
        }
#endif

        if (p == 0 && prof == CVL_PROFILE_CUSTOM) {
            if (g_kb_state[CVL_KB_A])       xb.a = true;
            if (g_kb_state[CVL_KB_B])       xb.x = true;
            if (g_kb_state[CVL_KB_C_RIGHT]) xb.b = true;
            if (g_kb_state[CVL_KB_C_LEFT])  xb.y = true;
            if (g_kb_state[CVL_KB_C_UP])    xb.lb = true;
            if (g_kb_state[CVL_KB_C_DOWN])  xb.rb = true;
            if (g_kb_state[CVL_KB_Z])       xb.lt = 1.0f;
            if (g_kb_state[CVL_KB_R])       xb.rt = 1.0f;
            if (g_kb_state[CVL_KB_L])       xb.back_select = true;
            if (g_kb_state[CVL_KB_START])   xb.start = true;
            if (g_kb_state[CVL_KB_DPAD_UP])    xb.dpad_up = true;
            if (g_kb_state[CVL_KB_DPAD_DOWN])  xb.dpad_down = true;
            if (g_kb_state[CVL_KB_DPAD_LEFT])  xb.dpad_left = true;
            if (g_kb_state[CVL_KB_DPAD_RIGHT]) xb.dpad_right = true;
            if (g_kb_state[CVL_KB_STICK_LEFT])  xb.lx -= 1.0f;
            if (g_kb_state[CVL_KB_STICK_RIGHT]) xb.lx += 1.0f;
            if (g_kb_state[CVL_KB_STICK_UP])    xb.ly += 1.0f;
            if (g_kb_state[CVL_KB_STICK_DOWN])  xb.ly -= 1.0f;
        }

        g_last_xbox[p] = xb;

        if (prof == CVL_PROFILE_CUSTOM) {
            CvlRawControllerSnapshot snap;
            sample_raw_controller(p, &snap);
            CvlControls_MapCustomToN64(&snap, cfg, &g_pad_state[p]);
            if (p == 0) {
                CvlXboxInput kb_only;
                memset(&kb_only, 0, sizeof(kb_only));
                kb_only.a = g_kb_state[CVL_KB_A];
                kb_only.x = g_kb_state[CVL_KB_B];
                kb_only.b = g_kb_state[CVL_KB_C_RIGHT];
                kb_only.y = g_kb_state[CVL_KB_C_LEFT];
                kb_only.lb = g_kb_state[CVL_KB_C_UP];
                kb_only.rb = g_kb_state[CVL_KB_C_DOWN];
                kb_only.lt = g_kb_state[CVL_KB_Z] ? 1.0f : 0.0f;
                kb_only.rt = g_kb_state[CVL_KB_R] ? 1.0f : 0.0f;
                kb_only.back_select = g_kb_state[CVL_KB_L];
                kb_only.start = g_kb_state[CVL_KB_START];
                kb_only.dpad_up = g_kb_state[CVL_KB_DPAD_UP];
                kb_only.dpad_down = g_kb_state[CVL_KB_DPAD_DOWN];
                kb_only.dpad_left = g_kb_state[CVL_KB_DPAD_LEFT];
                kb_only.dpad_right = g_kb_state[CVL_KB_DPAD_RIGHT];
                if (g_kb_state[CVL_KB_STICK_LEFT])  kb_only.lx -= 1.0f;
                if (g_kb_state[CVL_KB_STICK_RIGHT]) kb_only.lx += 1.0f;
                if (g_kb_state[CVL_KB_STICK_UP])    kb_only.ly += 1.0f;
                if (g_kb_state[CVL_KB_STICK_DOWN])  kb_only.ly -= 1.0f;
                CvlN64Pad kb_pad;
                CvlControls_MapXboxToN64(&kb_only, cfg, &kb_pad);
                g_pad_state[0].buttons |= kb_pad.buttons;
                if (g_pad_state[0].stick_x == 0) g_pad_state[0].stick_x = kb_pad.stick_x;
                if (g_pad_state[0].stick_y == 0) g_pad_state[0].stick_y = kb_pad.stick_y;
            }
        } else if (prof == CVL_PROFILE_MOUSE_KEYBOARD && p == 0) {
            const bool menu_mode = atomic_load_explicit(&g_menu_mode, memory_order_acquire);
            CvlMkbBinding mkb_default[CVL_MKB_ACTION_COUNT];
            const CvlMkbBinding *mkb = cfg->mkb_bindings;
            bool any_mkb_bound = false;
            for (int i = 0; i < CVL_MKB_ACTION_COUNT; i++) {
                if (mkb[i].type != CVL_MKB_BIND_NONE) {
                    any_mkb_bound = true;
                    break;
                }
            }
            if (!any_mkb_bound) {
                CvlControls_InitDefaultMkbBindings(mkb_default);
                mkb = mkb_default;
            }

            lock_modern();
            const bool fwd_down        = is_mkb_binding_down_locked(&mkb[CVL_MKB_MOVE_FORWARD], menu_mode);
            const bool back_down       = is_mkb_binding_down_locked(&mkb[CVL_MKB_MOVE_BACKWARD], menu_mode);
            const bool left_down       = is_mkb_binding_down_locked(&mkb[CVL_MKB_MOVE_LEFT], menu_mode);
            const bool right_down      = is_mkb_binding_down_locked(&mkb[CVL_MKB_MOVE_RIGHT], menu_mode);
            const bool jump_down       = is_mkb_binding_down_locked(&mkb[CVL_MKB_JUMP], menu_mode);
            const bool primary_down    = is_mkb_binding_down_locked(&mkb[CVL_MKB_PRIMARY_ATTACK], menu_mode);
            const bool close_down      = is_mkb_binding_down_locked(&mkb[CVL_MKB_CLOSE_ATTACK], menu_mode);
            const bool sub_down        = is_mkb_binding_down_locked(&mkb[CVL_MKB_SUB_WEAPON], menu_mode);
            const bool slide_btn_down  = is_mkb_binding_down_locked(&mkb[CVL_MKB_SLIDE_SPRINT], menu_mode);
            const bool use_down        = is_mkb_binding_down_locked(&mkb[CVL_MKB_USE_PICKUP], menu_mode);
            const bool walk_block_down = is_mkb_binding_down_locked(&mkb[CVL_MKB_WALK_BLOCK], menu_mode);
            const bool lockon_down     = is_mkb_binding_down_locked(&mkb[CVL_MKB_LOCK_ON], menu_mode);
            const bool transform_down  = is_mkb_binding_down_locked(&mkb[CVL_MKB_TRANSFORM], menu_mode);
            const bool cam_mode_down   = is_mkb_binding_down_locked(&mkb[CVL_MKB_CAMERA_MODE], menu_mode);
            const bool pause_down      = is_mkb_binding_down_locked(&mkb[CVL_MKB_PAUSE], menu_mode);

            float mx = (right_down ? 1.0f : 0.0f) - (left_down ? 1.0f : 0.0f);
            float my = (fwd_down ? 1.0f : 0.0f) - (back_down ? 1.0f : 0.0f);
            float len = sqrtf(mx * mx + my * my);
            if (len > 1.0f) {
                mx /= len;
                my /= len;
            }
            CvlN64Pad mkb_pad;
            memset(&mkb_pad, 0, sizeof(mkb_pad));
            mkb_pad.stick_x = (int8_t)lroundf(mx * (float)CVL_N64_STICK_MAX);
            mkb_pad.stick_y = (int8_t)lroundf(my * (float)CVL_N64_STICK_MAX);

            if (jump_down)                    mkb_pad.buttons |= CVL_N64_A;
            if (primary_down)                 mkb_pad.buttons |= CVL_N64_B;
            if (close_down)                   mkb_pad.buttons |= CVL_N64_C_LEFT;
            if (sub_down)                     mkb_pad.buttons |= CVL_N64_C_DOWN;
            if (use_down)                     mkb_pad.buttons |= CVL_N64_C_RIGHT;
            if (transform_down)               mkb_pad.buttons |= CVL_N64_L;
            if (slide_btn_down && menu_mode)  mkb_pad.buttons |= CVL_N64_B;
            if (lockon_down && menu_mode)     mkb_pad.buttons |= CVL_N64_R;
            if (cam_mode_down)                mkb_pad.buttons |= CVL_N64_C_UP;
            if (pause_down)                   mkb_pad.buttons |= CVL_N64_START;
            if (g_raw_key_down[CVL_SC_UP])    mkb_pad.buttons |= CVL_N64_DPAD_UP;
            if (g_raw_key_down[CVL_SC_DOWN])  mkb_pad.buttons |= CVL_N64_DPAD_DOWN;
            if (g_raw_key_down[CVL_SC_LEFT])  mkb_pad.buttons |= CVL_N64_DPAD_LEFT;
            if (g_raw_key_down[CVL_SC_RIGHT]) mkb_pad.buttons |= CVL_N64_DPAD_RIGHT;
            if ((menu_mode || !is_scancode_bound_in_mkb(mkb, CVL_SC_RETURN)) &&
                g_raw_key_down[CVL_SC_RETURN]) {
                mkb_pad.buttons |= menu_mode ? (CVL_N64_A | CVL_N64_START) : CVL_N64_START;
            }
            if (!menu_mode && walk_block_down) {
                /* Hold Walk & Block (Left Ctrl): clamp to walk tier and shield-guard matching Modern LB. */
                CvlControls_ClampBlockWalkStick(&mkb_pad.stick_x, &mkb_pad.stick_y);
                mkb_pad.buttons &= (uint16_t)~(CVL_N64_A | CVL_N64_B | CVL_N64_C_LEFT | CVL_N64_C_DOWN | CVL_N64_C_RIGHT);
            }

            uint64_t now_ms = 0u;
#ifndef CVL_CONTROLS_NO_SDL
            now_ms = (uint64_t)SDL_GetTicks64();
#endif
            bool slide_trig = false;
            const bool sprint_active = CvlControls_UpdateSlideSprint(
                slide_btn_down, menu_mode, (!menu_mode && walk_block_down), now_ms, CVL_SLIDE_SPRINT_HOLD_MS,
                &g_slide_sprint_state[0], &slide_trig);
            g_twin_crouch_toggled[0] = false;
            g_prev_xb_b_crouch[0] = false;

            g_pad_state[0] = mkb_pad;
            g_modern_state.move_x = mx;
            g_modern_state.move_y = my;
            g_modern_state.right_stick_x = 0.0f;
            g_modern_state.right_stick_y = 0.0f;
            g_modern_state.fire_held = primary_down;
            g_modern_state.aim_held = sub_down;
            g_modern_state.jump_held = jump_down;
            g_modern_state.crouch_held = false;
            g_modern_state.use_held = use_down;
            g_modern_state.reload_held = close_down;
            g_modern_state.pause_held = pause_down;
            g_modern_state.block_held = (!menu_mode && walk_block_down);
            g_modern_state.dodge_edge = false;
            g_modern_state.lockon_held = false;
            if (slide_trig) {
                g_modern_state.slide_edge = true;
            }
            g_modern_state.sprint_held = sprint_active;
            if (menu_mode) {
                g_modern_state.lockon_toggle_edge = false;
                g_modern_state.lockon_press_edge = false;
                g_modern_state.recenter_edge = false;
            } else {
                if (lockon_down && !g_prev_mkb_lockon) {
                    g_modern_state.lockon_toggle_edge = true;
                }
            }
            g_prev_mkb_lockon = lockon_down;

            bool key_e = (g_raw_key_down[CVL_SC_E] != 0);
            bool key_tab = (g_raw_key_down[CVL_SC_TAB] != 0);
            bool key_z = (g_raw_key_down[CVL_SC_Z] != 0);
            bool key_x = (g_raw_key_down[CVL_SC_X] != 0);
            if (key_e && !g_prev_key_e)     g_modern_state.switch_weapon_gadget_edge = true;
            if (key_tab && !g_prev_key_tab) g_modern_state.objectives_edge = true;
            if (key_z && !g_prev_key_z) {
                if (g_raw_key_down[CVL_SC_Q]) g_modern_state.gadget_cycle_delta -= 1;
                else                          g_modern_state.weapon_cycle_delta -= 1;
            }
            if (key_x && !g_prev_key_x) {
                if (g_raw_key_down[CVL_SC_Q]) g_modern_state.gadget_cycle_delta += 1;
                else                          g_modern_state.weapon_cycle_delta += 1;
            }
            unlock_modern();
            g_prev_key_e = key_e;
            g_prev_key_tab = key_tab;
            g_prev_key_z = key_z;
            g_prev_key_x = key_x;
        } else {
            const bool menu_mode = atomic_load_explicit(&g_menu_mode, memory_order_acquire);
            CvlControlConfig map_cfg = *cfg;
            map_cfg.classic_controls = (prof == CVL_PROFILE_CLASSIC);
            snprintf(map_cfg.profile_name, sizeof(map_cfg.profile_name), "%s",
                     (prof == CVL_PROFILE_CLASSIC) ? "Classic" : "Modern");
            CvlControls_MapXboxToN64WithMenu(&xb, &map_cfg, menu_mode, &g_pad_state[p]);

            if (prof == CVL_PROFILE_MODERN) {
                uint64_t now_ms = 0u;
#ifndef CVL_CONTROLS_NO_SDL
                now_ms = (uint64_t)SDL_GetTicks64();
#endif
                bool slide_trig = false;
                const bool sprint_active = CvlControls_UpdateSlideSprint(
                    xb.b, menu_mode, xb.lb, now_ms, CVL_SLIDE_SPRINT_HOLD_MS,
                    &g_slide_sprint_state[p], &slide_trig);
                g_twin_crouch_toggled[p] = false;
                g_prev_xb_b_crouch[p] = xb.b;

                if (p == 0) {
                    if (g_kb_state[CVL_KB_START]) g_pad_state[0].buttons |= CVL_N64_START;
                    if (g_kb_state[CVL_KB_A] && (menu_mode || !xb.lb)) g_pad_state[0].buttons |= CVL_N64_A;
                    lock_modern();
                    g_modern_state.move_x = apply_radial_or_axis_deadzone(clampf_unit(xb.lx), dz);
                    g_modern_state.move_y = apply_radial_or_axis_deadzone(clampf_unit(xb.ly), dz);
                    CvlControls_ApplyRadialDeadzone(xb.rx, xb.ry, dz,
                                                    &g_modern_state.right_stick_x,
                                                    &g_modern_state.right_stick_y);
                    g_modern_state.fire_held = (xb.rt >= tt);
                    g_modern_state.aim_held = false;
                    g_modern_state.jump_held = xb.a;
                    g_modern_state.crouch_held = false;
                    g_modern_state.use_held = xb.x;
                    g_modern_state.reload_held = xb.rb;
                    g_modern_state.pause_held = xb.start;
                    g_modern_state.block_held = (!menu_mode && xb.lb);
                    g_modern_state.dodge_edge = false;
                    g_modern_state.lockon_held = false;
                    if (slide_trig) {
                        g_modern_state.slide_edge = true;
                    }
                    g_modern_state.sprint_held = sprint_active;
                    if (menu_mode) {
                        g_modern_state.lockon_toggle_edge = false;
                        g_modern_state.lockon_press_edge = false;
                        g_modern_state.recenter_edge = false;
                    } else {
                        if (xb.r3 && !g_prev_xb_r3) g_modern_state.lockon_toggle_edge = true;
                    }

                    if (xb.y && !g_prev_xb_y)                g_modern_state.switch_weapon_gadget_edge = true;
                    if (xb.back_select && !g_prev_xb_select) g_modern_state.objectives_edge = true;
                    if (xb.dpad_up && !g_prev_xb_dpad_up)       g_modern_state.weapon_cycle_delta += 1;
                    if (xb.dpad_down && !g_prev_xb_dpad_down)   g_modern_state.weapon_cycle_delta -= 1;
                    if (xb.dpad_right && !g_prev_xb_dpad_right) g_modern_state.gadget_cycle_delta += 1;
                    if (xb.dpad_left && !g_prev_xb_dpad_left)   g_modern_state.gadget_cycle_delta -= 1;
                    unlock_modern();
                    g_prev_xb_r3 = xb.r3;
                    g_prev_xb_y = xb.y;
                    g_prev_xb_select = xb.back_select;
                    g_prev_xb_dpad_up = xb.dpad_up;
                    g_prev_xb_dpad_down = xb.dpad_down;
                    g_prev_xb_dpad_left = xb.dpad_left;
                    g_prev_xb_dpad_right = xb.dpad_right;
                }
            } else {
                g_twin_crouch_toggled[p] = false;
                g_prev_xb_b_crouch[p] = xb.b;
                memset(&g_slide_sprint_state[p], 0, sizeof(g_slide_sprint_state[p]));
                if (p == 0) {
                    lock_modern();
                    g_modern_state.block_held = false;
                    g_modern_state.dodge_edge = false;
                    g_modern_state.lockon_toggle_edge = false;
                    g_modern_state.lockon_held = false;
                    g_modern_state.lockon_press_edge = false;
                    g_modern_state.recenter_edge = false;
                    g_modern_state.slide_edge = false;
                    g_modern_state.sprint_held = false;
                    unlock_modern();
                    g_prev_xb_r3 = xb.r3;
                }
            }
        }
    }
}

void CvlControls_GetN64Pad(int port, CvlN64Pad *out) {
    if (!out) return;
    if (port < 0 || port >= CVL_MAX_PADS) {
        memset(out, 0, sizeof(*out));
        out->errnum = 1;
        return;
    }
    *out = g_pad_state[port];
}

void CvlControls_GetLastXboxInput(int port, CvlXboxInput *out) {
    if (!out) return;
    if (port < 0 || port >= CVL_MAX_PADS) {
        memset(out, 0, sizeof(*out));
        return;
    }
    *out = g_last_xbox[port];
}

void CvlControls_PeekModernInput(CvlModernInputState *out) {
    if (!out) return;
    lock_modern();
    *out = g_modern_state;
    unlock_modern();
}

bool CvlControls_IsBlockHeld(void) {
    lock_modern();
    bool held = g_modern_state.block_held;
    unlock_modern();
    return held;
}

bool CvlControls_ConsumeDodgeEdge(void) {
    lock_modern();
    bool edge = g_modern_state.dodge_edge;
    g_modern_state.dodge_edge = false;
    unlock_modern();
    return edge;
}

bool CvlControls_ConsumeLockOnToggleEdge(void) {
    lock_modern();
    bool edge = g_modern_state.lockon_toggle_edge;
    g_modern_state.lockon_toggle_edge = false;
    unlock_modern();
    return edge;
}

bool CvlControls_IsLockOnHeld(void) {
    lock_modern();
    bool held = g_modern_state.lockon_held;
    unlock_modern();
    return held;
}

bool CvlControls_ConsumeLockOnPressEdge(void) {
    lock_modern();
    bool edge = g_modern_state.lockon_press_edge;
    g_modern_state.lockon_press_edge = false;
    unlock_modern();
    return edge;
}

bool CvlControls_ConsumeRecenterEdge(void) {
    lock_modern();
    bool edge = g_modern_state.recenter_edge;
    g_modern_state.recenter_edge = false;
    unlock_modern();
    return edge;
}

bool CvlControls_ConsumeSlideEdge(void) {
    lock_modern();
    bool edge = g_modern_state.slide_edge;
    g_modern_state.slide_edge = false;
    unlock_modern();
    return edge;
}

bool CvlControls_IsSprintHeld(void) {
    lock_modern();
    bool held = g_modern_state.sprint_held;
    unlock_modern();
    return held;
}

void CvlControls_ClampBlockWalkStick(int8_t *inout_x, int8_t *inout_y) {
    if (!inout_x || !inout_y) return;
    const float fx = (float)*inout_x;
    const float fy = (float)*inout_y;
    const float mag = hypotf(fx, fy);
    if (mag <= 0.0f) return;

    /* Clamp inside CVLoD's walk tier [0.35, 0.70) of 85 -> [30, 59], targeting <= 46 and >= 34. */
    const float kMinWalkStick = 34.0f;
    const float kMaxWalkStick = 46.0f;
    float target_mag = mag;
    if (mag > kMaxWalkStick) {
        target_mag = kMaxWalkStick;
    } else if (mag < kMinWalkStick) {
        target_mag = kMinWalkStick;
    } else {
        return;
    }
    const float scale = target_mag / mag;
    int sx = (int)lroundf(fx * scale);
    int sy = (int)lroundf(fy * scale);
    if (sx > CVL_N64_STICK_MAX) sx = CVL_N64_STICK_MAX;
    if (sx < -CVL_N64_STICK_MAX) sx = -CVL_N64_STICK_MAX;
    if (sy > CVL_N64_STICK_MAX) sy = CVL_N64_STICK_MAX;
    if (sy < -CVL_N64_STICK_MAX) sy = -CVL_N64_STICK_MAX;
    *inout_x = (int8_t)sx;
    *inout_y = (int8_t)sy;
}

void CvlControls_ConsumeModernInput(CvlModernInputState *out) {
    if (!out) return;
    lock_modern();
    *out = g_modern_state;
    g_modern_state.mouse_dx = 0.0f;
    g_modern_state.mouse_dy = 0.0f;
    g_modern_state.switch_weapon_gadget_edge = false;
    g_modern_state.objectives_edge = false;
    g_modern_state.menu_accept_edge = false;
    g_modern_state.menu_back_edge = false;
    g_modern_state.weapon_cycle_delta = 0;
    g_modern_state.gadget_cycle_delta = 0;
    g_modern_state.target_cycle_delta = 0;
    unlock_modern();
}

bool CvlControls_HasAnyConnectedController(void) {
#ifndef CVL_CONTROLS_NO_SDL
    for (int i = 0; i < CVL_MAX_PADS; i++) {
        if ((g_controllers[i] && SDL_GameControllerGetAttached(g_controllers[i])) ||
            (g_raw_joysticks[i] && SDL_JoystickGetAttached(g_raw_joysticks[i]))) {
            return true;
        }
    }
#endif
    return false;
}

void CvlControls_GetControllerName(int port, char *buf, int buf_size) {
    if (!buf || buf_size <= 0) return;
    buf[0] = '\0';
#ifndef CVL_CONTROLS_NO_SDL
    if (port >= 0 && port < CVL_MAX_PADS) {
        if (g_controllers[port] && SDL_GameControllerGetAttached(g_controllers[port])) {
            const char *name = SDL_GameControllerName(g_controllers[port]);
            snprintf(buf, (size_t)buf_size, "%s", (name && name[0]) ? name : "Gamepad");
            return;
        }
        if (g_raw_joysticks[port] && SDL_JoystickGetAttached(g_raw_joysticks[port])) {
            const char *name = SDL_JoystickName(g_raw_joysticks[port]);
            snprintf(buf, (size_t)buf_size, "%s (Generic HID/USB)", (name && name[0]) ? name : "Joystick");
            return;
        }
    }
#else
    (void)port;
#endif
    snprintf(buf, (size_t)buf_size, "%s", "None");
}

void CvlControls_SetRumble(int port, float low_freq, float high_freq, uint32_t duration_ms) {
#ifndef CVL_CONTROLS_NO_SDL
    if (port < 0 || port >= CVL_MAX_PADS || !g_controllers[port]) return;
    uint16_t lo = (uint16_t)(clampf_unit(low_freq < 0.0f ? 0.0f : low_freq) * 65535.0f);
    uint16_t hi = (uint16_t)(clampf_unit(high_freq < 0.0f ? 0.0f : high_freq) * 65535.0f);
    SDL_GameControllerRumble(g_controllers[port], lo, hi, duration_ms);
#else
    (void)port; (void)low_freq; (void)high_freq; (void)duration_ms;
#endif
}

void CvlControls_StopAllRumble(void) {
    for (int i = 0; i < CVL_MAX_PADS; i++) {
        CvlControls_SetRumble(i, 0.0f, 0.0f, 0u);
    }
}

static float clampf_range(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static float cvl_s16_to_rad(int16_t angle) {
    const float kTwoPi = 6.28318530717958647692f;
    return (float)angle * (kTwoPi / 65536.0f);
}

void CvlControls_InitAirJump(CvlAirControlState *state,
                             float takeoff_vx,
                             float takeoff_vz,
                             int16_t facing_yaw,
                             float walk_max,
                             float jog_speed,
                             float max_run,
                             bool is_running_jump,
                             bool is_fall) {
    if (!state) return;

    if (!isfinite(walk_max) || walk_max < 0.25f || walk_max > 6.0f) {
        walk_max = 20.0f / 30.0f;
    }
    if (!isfinite(jog_speed) || jog_speed < 0.4f || jog_speed > 10.0f) {
        jog_speed = walk_max * 2.0f;
    }
    if (!isfinite(max_run) || max_run < 0.5f || max_run > 15.0f) {
        max_run = walk_max * 2.75f;
    }
    if (!isfinite(takeoff_vx)) takeoff_vx = 0.0f;
    if (!isfinite(takeoff_vz)) takeoff_vz = 0.0f;

    const float takeoff_speed = hypotf(takeoff_vx, takeoff_vz);
    const bool has_mom = (takeoff_speed >= walk_max * 0.50f);

    state->takeoff_speed = takeoff_speed;
    state->has_launch_momentum = has_mom;
    state->is_running_jump = is_running_jump;
    state->is_fall = is_fall;
    state->launch_yaw_rad = has_mom ? atan2f(-takeoff_vz, takeoff_vx) : cvl_s16_to_rad(facing_yaw);

    if (is_running_jump) {
        float cap = clampf_range(takeoff_speed * 1.32f, walk_max * 1.50f, max_run * 1.36f);
        if (takeoff_speed > max_run * 1.05f) {
            const float sprint_cap = fminf(takeoff_speed * 1.06f, max_run * 1.55f);
            if (sprint_cap > cap) cap = sprint_cap;
        }
        state->air_cap = cap;
    } else if (is_fall) {
        const float base = fmaxf(takeoff_speed, walk_max * 1.25f);
        state->air_cap = clampf_range(base, walk_max * 1.25f, max_run * 1.12f);
    } else {
        if (takeoff_speed < walk_max * 0.38f) {
            state->air_cap = jog_speed * 0.90f;
        } else {
            const float base = fmaxf(takeoff_speed * 1.10f, jog_speed);
            state->air_cap = clampf_range(base, walk_max * 1.45f, max_run * 1.15f);
        }
    }
}

void CvlControls_StepAirControl(const CvlAirControlState *state,
                                const CvlAirControlInput *in,
                                float *inout_vx,
                                float *inout_vz,
                                int16_t *inout_yaw) {
    /* Tunable midair feel constants (normalized to a 30 FPS step) */
    const float kAccelRun      = 0.058f;
    const float kAccelStand    = 0.050f;
    const float kFeatherDecel  = 0.030f;
    const float kLateralCarve  = 0.054f;
    const float kActiveBrake   = 0.092f;
    const float kMaxTurnDeg30  = 10.0f;
    const float kTurnGain30    = 0.18f;
    const float kStickDeadzone = 0.06f;

    if (!state || !in || !inout_vx || !inout_vz) return;

    float fps = in->fps;
    if (!isfinite(fps) || fps < 15.0f || fps > 120.0f) {
        fps = 30.0f;
    }
    const float dt = 30.0f / fps;

    float walk_max = in->walk_max;
    if (!isfinite(walk_max) || walk_max < 0.25f || walk_max > 6.0f) {
        walk_max = 20.0f / 30.0f;
    }
    float max_run = in->max_run;
    if (!isfinite(max_run) || max_run < 0.5f || max_run > 15.0f) {
        max_run = walk_max * 2.75f;
    }
    (void)walk_max;

    float vx = isfinite(*inout_vx) ? *inout_vx : 0.0f;
    float vz = isfinite(*inout_vz) ? *inout_vz : 0.0f;

    float sdx = isfinite(in->stick_dir_x) ? in->stick_dir_x : 0.0f;
    float sdz = isfinite(in->stick_dir_z) ? in->stick_dir_z : 0.0f;
    float sdir_len = hypotf(sdx, sdz);
    if (sdir_len < 0.1f) {
        const float srad = cvl_s16_to_rad(in->stick_angle);
        sdx = cosf(srad);
        sdz = -sinf(srad);
    } else {
        sdx /= sdir_len;
        sdz /= sdir_len;
    }

    float smag = isfinite(in->stick_mag) ? clampf_range(in->stick_mag, 0.0f, 1.0f) : 0.0f;
    if (smag < kStickDeadzone) {
        smag = 0.0f;
    }

    const float cur_yaw_rad = inout_yaw ? cvl_s16_to_rad(*inout_yaw) : state->launch_yaw_rad;
    const float ref_yaw = state->has_launch_momentum ? state->launch_yaw_rad : cur_yaw_rad;
    const float rx = cosf(ref_yaw);
    const float rz = -sinf(ref_yaw);

    float tvx = 0.0f;
    float tvz = 0.0f;
    float align_ref = 0.0f;
    if (smag > 0.0f) {
        align_ref = sdx * rx + sdz * rz;
        const float dir_scale = state->has_launch_momentum
            ? (0.68f + 0.32f * align_ref)
            : (0.90f + 0.10f * align_ref);
        const float tgt_spd = state->air_cap * smag * dir_scale;
        tvx = sdx * tgt_spd;
        tvz = sdz * tgt_spd;
    }

    const float dvx = tvx - vx;
    const float dvz = tvz - vz;
    const float dv_len = hypotf(dvx, dvz);
    if (dv_len > 1e-5f) {
        const float cur_spd = hypotf(vx, vz);
        float dv_dot_v = 1.0f;
        float stick_back = 0.0f;
        if (cur_spd > 1e-4f) {
            const float vel_ux = vx / cur_spd;
            const float vel_uz = vz / cur_spd;
            dv_dot_v = (vel_ux * dvx + vel_uz * dvz) / dv_len;
            if (smag > 0.0f) {
                stick_back = fmaxf(0.0f, -(vel_ux * sdx + vel_uz * sdz)) * smag;
            }
        }

        float coeff;
        if (dv_dot_v >= 0.0f) {
            const float k_fwd = state->is_running_jump ? kAccelRun : kAccelStand;
            coeff = kLateralCarve + (k_fwd - kLateralCarve) * dv_dot_v;
        } else {
            const float decel_base = kFeatherDecel + (kActiveBrake - kFeatherDecel) * stick_back;
            coeff = kLateralCarve + (decel_base - kLateralCarve) * (-dv_dot_v);
        }

        const float max_dv = coeff * max_run * dt;
        const float step = fminf(dv_len, max_dv);
        vx += (dvx / dv_len) * step;
        vz += (dvz / dv_len) * step;
    }

    *inout_vx = vx;
    *inout_vz = vz;

    if (!in->preserve_yaw && inout_yaw && smag >= 0.15f) {
        const bool is_braking = state->has_launch_momentum && (align_ref < -0.55f);
        if (!is_braking) {
            const int16_t cur_yaw = *inout_yaw;
            const int16_t err = (int16_t)((uint16_t)in->stick_angle - (uint16_t)cur_yaw);
            const float max_turn_s16 = (kMaxTurnDeg30 / 360.0f) * 65536.0f * dt;
            const float delta = clampf_range((float)err * (kTurnGain30 * dt), -max_turn_s16, max_turn_s16);
            *inout_yaw = (int16_t)((int32_t)cur_yaw + (int32_t)lroundf(delta));
        }
    }
}
