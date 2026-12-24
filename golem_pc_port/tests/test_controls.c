#include "port/controls.h"
#include "port/menu_mouse.h"
#include "port/boss_bar_fade.h"
#include "port/enemy_persistence.h"
#include "port/hazard_rescue.h"
#include "port/quick_slots.h"
#include "port/throwables.h"
#include "port/settings.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CVL_CHECK(cond)                                                          \
    do {                                                                         \
        if (!(cond)) {                                                           \
            fprintf(stderr, "CHECK FAILED (%s:%d): %s\n", __FILE__, __LINE__, #cond); \
            exit(1);                                                             \
        }                                                                        \
    } while (0)

static void test_profile_parsing(void) {
    CVL_CHECK(CvlControls_ParseProfile(NULL) == CVL_PROFILE_MODERN);
    CVL_CHECK(CvlControls_ParseProfile("") == CVL_PROFILE_MODERN);
    CVL_CHECK(CvlControls_ParseProfile("Auto") == CVL_PROFILE_MODERN);
    CVL_CHECK(CvlControls_ParseProfile("Retro N64") == CVL_PROFILE_CLASSIC);
    CVL_CHECK(CvlControls_ParseProfile("Classic") == CVL_PROFILE_CLASSIC);
    CVL_CHECK(CvlControls_ParseProfile("Modern Twin Stick") == CVL_PROFILE_MODERN);
    CVL_CHECK(CvlControls_ParseProfile("modern_twin_stick") == CVL_PROFILE_MODERN);
    CVL_CHECK(CvlControls_ParseProfile("Modern") == CVL_PROFILE_MODERN);
    CVL_CHECK(CvlControls_ParseProfile("Mouse & Keyboard") == CVL_PROFILE_MKB);
    CVL_CHECK(CvlControls_ParseProfile("mkb") == CVL_PROFILE_MKB);
    CVL_CHECK(CvlControls_ParseProfile("Custom") == CVL_PROFILE_CUSTOM);
    CVL_CHECK(strcmp(CvlControls_ProfileDisplayName(CVL_PROFILE_MKB), "MKB") == 0);
}

static void test_retro_mapping_and_swaps(void) {
    CvlControlConfig cfg;
    CvlControls_InitDefaultConfig(&cfg);
    cfg.classic_controls = true;

    CvlXboxInput in;
    memset(&in, 0, sizeof(in));
    in.a = true;
    in.x = true;
    in.start = true;
    in.lt = 1.0f;         /* Default Z */
    in.back_select = true;/* Default L */
    in.rt = 1.0f;         /* R */
    in.rx = 1.0f;         /* C-Right */
    in.lx = 1.0f;
    in.dpad_up = true;

    CvlN64Pad pad;
    CvlControls_MapXboxToN64(&in, &cfg, &pad);
    CVL_CHECK((pad.buttons & CVL_N64_A) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_B) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_START) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_Z) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_L) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_R) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_C_RIGHT) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_DPAD_UP) != 0);
    CVL_CHECK(pad.stick_x == CVL_N64_STICK_MAX);
    CVL_CHECK(pad.stick_y == 0);

    /* swap_z_and_l flips LT->L and Select->Z */
    memset(&in, 0, sizeof(in));
    in.lt = 1.0f;
    cfg.swap_z_and_l = true;
    CvlControls_MapXboxToN64(&in, &cfg, &pad);
    CVL_CHECK((pad.buttons & CVL_N64_L) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_Z) == 0);

    memset(&in, 0, sizeof(in));
    in.back_select = true;
    CvlControls_MapXboxToN64(&in, &cfg, &pad);
    CVL_CHECK((pad.buttons & CVL_N64_Z) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_L) == 0);

    /* swap_left_stick_and_dpad swaps Left Stick <-> N64 D-Pad and D-Pad <-> N64 Analog Stick */
    cfg.swap_z_and_l = false;
    cfg.swap_left_stick_and_dpad = true;
    memset(&in, 0, sizeof(in));
    in.dpad_right = true;
    in.dpad_up = true;
    in.ly = -1.0f;
    CvlControls_MapXboxToN64(&in, &cfg, &pad);
    CVL_CHECK((pad.buttons & CVL_N64_DPAD_DOWN) != 0);
    CVL_CHECK(pad.stick_x > 50 && pad.stick_y > 50);
}

static void test_deadzone_and_sensitivity(void) {
    CvlControlConfig cfg;
    CvlControls_InitDefaultConfig(&cfg);
    cfg.stick_deadzone = 0.20f;

    CvlXboxInput in;
    memset(&in, 0, sizeof(in));
    in.lx = 0.10f;
    in.ly = -0.19f;
    CvlN64Pad pad;
    CvlControls_MapXboxToN64(&in, &cfg, &pad);
    CVL_CHECK(pad.stick_x == 0 && pad.stick_y == 0);

    in.lx = 0.60f;
    CvlControls_MapXboxToN64(&in, &cfg, &pad);
    CVL_CHECK(pad.stick_x > 35 && pad.stick_x < 50);

    float hip = CvlControls_ComputeEffectiveMouseSens(2.0f, false);
    float ads = CvlControls_ComputeEffectiveMouseSens(2.0f, true);
    CVL_CHECK(fabsf(hip - 2.0f) < 1e-4f);
    CVL_CHECK(fabsf(ads - 1.6f) < 1e-4f);
}

static void test_custom_bindings(void) {
    CvlControlConfig cfg;
    CvlControls_InitDefaultConfig(&cfg);
    snprintf(cfg.profile_name, sizeof(cfg.profile_name), "%s", "Custom");
    cfg.custom_bindings[CVL_KB_A] = (CvlCustomBinding){ CVL_BIND_KEY, 44, 0 }; /* Space */
    cfg.custom_bindings[CVL_KB_Z] = (CvlCustomBinding){ CVL_BIND_JOY_BUTTON, 7, 0 };

    CvlRawControllerSnapshot raw;
    memset(&raw, 0, sizeof(raw));
    raw.key_down[44] = 1;
    raw.joy_buttons[7] = 1;
    raw.gc_axes[1] = -1.0f; /* Up */

    CvlN64Pad pad;
    CvlControls_MapCustomToN64(&raw, &cfg, &pad);
    CVL_CHECK((pad.buttons & CVL_N64_A) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_Z) != 0);
    CVL_CHECK(pad.stick_y == CVL_N64_STICK_MAX);
}

static void test_menu_mouse_projection_and_suppression(void) {
    float nx = 0.0f, ny = 0.0f;

    /* 4:3 (1280x960) full-frame mapping */
    CvlMenuMouse_WindowToN64(640.0f, 480.0f, 1280, 960, true, &nx, &ny);
    CVL_CHECK(fabsf(nx - 160.0f) < 1e-3f && fabsf(ny - 120.0f) < 1e-3f);

    /* 16:9 (1920x1080) centered 4:3 box spans x=[240..1680] */
    CvlMenuMouse_WindowToN64(960.0f, 540.0f, 1920, 1080, true, &nx, &ny);
    CVL_CHECK(fabsf(nx - 160.0f) < 1e-3f && fabsf(ny - 120.0f) < 1e-3f);
    CvlMenuMouse_WindowToN64(240.0f, 0.0f, 1920, 1080, true, &nx, &ny);
    CVL_CHECK(fabsf(nx - 0.0f) < 1e-3f && fabsf(ny - 0.0f) < 1e-3f);
    CvlMenuMouse_WindowToN64(1680.0f, 1080.0f, 1920, 1080, true, &nx, &ny);
    CVL_CHECK(fabsf(nx - 320.0f) < 1e-3f && fabsf(ny - 240.0f) < 1e-3f);

    /* Virtual 4:3 UI point (232, 172) in 1280x720 (box x=[160..1120]) */
    const float opts_mx = 160.0f + (232.0f / 320.0f) * 960.0f;
    const float opts_my = (172.0f / 240.0f) * 720.0f;
    CvlMenuMouse_WindowToN64(opts_mx, opts_my, 1280, 720, true, &nx, &ny);
    CVL_CHECK(fabsf(nx - 232.0f) < 1e-3f && fabsf(ny - 172.0f) < 1e-3f);

    /* 21:9 (2560x1080) centered 4:3 box spans x=[560..2000] */
    CvlMenuMouse_WindowToN64(560.0f, 540.0f, 2560, 1080, true, &nx, &ny);
    CVL_CHECK(fabsf(nx - 0.0f) < 1e-3f && fabsf(ny - 120.0f) < 1e-3f);
    CvlMenuMouse_WindowToN64(2000.0f, 540.0f, 2560, 1080, true, &nx, &ny);
    CVL_CHECK(fabsf(nx - 320.0f) < 1e-3f && fabsf(ny - 120.0f) < 1e-3f);

    /* Non-widescreen (Original 4:3 pillarboxed inside 16:9 / 21:9) uses the same centered 4:3 box */
    CvlMenuMouse_WindowToN64(240.0f, 0.0f, 1920, 1080, false, &nx, &ny);
    CVL_CHECK(fabsf(nx - 0.0f) < 1e-3f && fabsf(ny - 0.0f) < 1e-3f);
    CvlMenuMouse_WindowToN64(1680.0f, 1080.0f, 1920, 1080, false, &nx, &ny);
    CVL_CHECK(fabsf(nx - 320.0f) < 1e-3f && fabsf(ny - 240.0f) < 1e-3f);
    CvlMenuMouse_WindowToN64(560.0f, 540.0f, 2560, 1080, false, &nx, &ny);
    CVL_CHECK(fabsf(nx - 0.0f) < 1e-3f && fabsf(ny - 120.0f) < 1e-3f);
    CvlMenuMouse_WindowToN64(2000.0f, 540.0f, 2560, 1080, false, &nx, &ny);
    CVL_CHECK(fabsf(nx - 320.0f) < 1e-3f && fabsf(ny - 120.0f) < 1e-3f);

    /* Tall / portrait window (1080x1920, aspect < 4/3) letterboxes 4:3 box into y=[555..1365] */
    CvlMenuMouse_WindowToN64(540.0f, 555.0f, 1080, 1920, true, &nx, &ny);
    CVL_CHECK(fabsf(nx - 160.0f) < 1e-3f && fabsf(ny - 0.0f) < 1e-3f);
    CvlMenuMouse_WindowToN64(540.0f, 1365.0f, 1080, 1920, true, &nx, &ny);
    CVL_CHECK(fabsf(nx - 160.0f) < 1e-3f && fabsf(ny - 240.0f) < 1e-3f);

    /* Menu mode suppresses LMB->B (Primary Attack) and RMB->C_DOWN (Sub-Weapon) in Mouse & Keyboard profile */
    CvlControlConfig cfg;
    CvlControls_InitDefaultConfig(&cfg);
    snprintf(cfg.profile_name, sizeof(cfg.profile_name), "%s", "Mouse & Keyboard");
    CvlControls_Init();
    CvlControls_FeedMouseButton(1, true);
    CvlControls_FeedMouseButton(3, true);

    CvlControls_SetMenuMode(true);
    CVL_CHECK(CvlControls_IsMenuMode() == true);
    CvlControls_Poll(&cfg);
    CvlN64Pad pad;
    CvlControls_GetN64Pad(0, &pad);
    CVL_CHECK((pad.buttons & (CVL_N64_B | CVL_N64_C_DOWN)) == 0);

    CvlControls_SetMenuMode(false);
    CVL_CHECK(CvlControls_IsMenuMode() == false);
    CvlControls_Poll(&cfg);
    CvlControls_GetN64Pad(0, &pad);
    CVL_CHECK((pad.buttons & CVL_N64_B) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_C_DOWN) != 0);
    CvlControls_Shutdown();

    /* Scancode-to-keyboard-key table mapping ('1'..'9','0','A'..'Z','-',' ','.',BS,Enter,Esc) */
    CVL_CHECK(CvlMenuMouse_ScancodeToKbKey(30) == 0);   /* '1' */
    CVL_CHECK(CvlMenuMouse_ScancodeToKbKey(38) == 8);   /* '9' */
    CVL_CHECK(CvlMenuMouse_ScancodeToKbKey(39) == 9);   /* '0' */
    CVL_CHECK(CvlMenuMouse_ScancodeToKbKey(4) == 10);   /* 'A' */
    CVL_CHECK(CvlMenuMouse_ScancodeToKbKey(29) == 35);  /* 'Z' */
    CVL_CHECK(CvlMenuMouse_ScancodeToKbKey(45) == 36);  /* '-' */
    CVL_CHECK(CvlMenuMouse_ScancodeToKbKey(44) == 37);  /* ' ' */
    CVL_CHECK(CvlMenuMouse_ScancodeToKbKey(55) == 38);  /* '.' */
    CVL_CHECK(CvlMenuMouse_ScancodeToKbKey(42) == 39);  /* Backspace */
    CVL_CHECK(CvlMenuMouse_ScancodeToKbKey(40) == 40);  /* Return -> END */
    CVL_CHECK(CvlMenuMouse_ScancodeToKbKey(88) == 40);  /* KP_Enter -> END */
    CVL_CHECK(CvlMenuMouse_ScancodeToKbKey(41) == -2);  /* Escape -> Back */
    CVL_CHECK(CvlMenuMouse_ScancodeToKbKey(89) == 0);   /* KP_1 */
    CVL_CHECK(CvlMenuMouse_ScancodeToKbKey(97) == 8);   /* KP_9 */
    CVL_CHECK(CvlMenuMouse_ScancodeToKbKey(98) == 9);   /* KP_0 */
    CVL_CHECK(CvlMenuMouse_ScancodeToKbKey(58) == -1);  /* F1 -> unmapped */
}

static void test_modern_twin_stick_cvl_mapping(void) {
    CvlControlConfig cfg;
    CvlControls_InitDefaultConfig(&cfg);
    CVL_CHECK(fabsf(cfg.twin_stick_sensitivity - 1.00f) < 1e-4f);
    CVL_CHECK(cfg.invert_look_x == false);
    CVL_CHECK(cfg.invert_look_y == false);

    snprintf(cfg.profile_name, sizeof(cfg.profile_name), "%s", "Modern Twin Stick");

    CvlXboxInput in;
    memset(&in, 0, sizeof(in));
    /* Left stick = movement (Up/Down = forward/back, Left/Right = strafe), Right stick = camera only */
    in.lx = 0.80f;
    in.ly = -0.60f;
    in.rx = 1.0f;
    in.ry = -1.0f;
    in.a = true;
    in.rt = 1.0f;
    in.rb = true;
    in.lt = 1.0f;
    in.x = true;
    in.y = true;
    in.r3 = true;
    in.back_select = true;
    in.l3 = true;
    in.start = true;
    in.b = true;

    CvlN64Pad pad;
    /* Gameplay mode: RT->B, RB->C-Left, LT->C-Down (Sub-Weapon), X->C-Right, L3->L (Transform); B/Y/R3/LB/Right Stick emit ZERO N64 buttons in MapXboxToN64WithMenu */
    CVL_CHECK(CvlControls_MapXboxToN64WithMenu(&in, &cfg, false, &pad));
    CVL_CHECK((pad.buttons & CVL_N64_A) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_B) != 0);       /* RT -> Primary Attack (B) */
    CVL_CHECK((pad.buttons & CVL_N64_C_LEFT) != 0);  /* RB -> Close Attack (C-Left) */
    CVL_CHECK((pad.buttons & CVL_N64_C_DOWN) != 0);  /* LT -> Sub-Weapon (C-Down) */
    CVL_CHECK((pad.buttons & CVL_N64_C_RIGHT) != 0); /* X -> Use / Pickup / Interact (C-Right) */
    CVL_CHECK((pad.buttons & CVL_N64_L) != 0);       /* L3 -> Cornell Transform / Revert (L) */
    CVL_CHECK((pad.buttons & CVL_N64_Z) == 0);       /* Gameplay B (Tap Slide / Hold Sprint) emits no N64 Z */
    CVL_CHECK((pad.buttons & CVL_N64_R) == 0);       /* Gameplay R3 triggers Lock-On Toggle / Recenter */
    CVL_CHECK((pad.buttons & CVL_N64_C_UP) != 0);    /* Back -> Cam Mode / 1st Person (C-Up) */
    CVL_CHECK((pad.buttons & CVL_N64_START) != 0);
    CVL_CHECK(pad.stick_x > 40 && pad.stick_y < -30);

    /* Gameplay B (Tap Slide / Hold Sprint), R3 (Lock-On Toggle / Recenter), Y, LB (Walk & Block), and Right Stick alone must emit ZERO N64 buttons */
    memset(&in, 0, sizeof(in));
    in.b = true;
    in.r3 = true;
    in.y = true;
    in.lb = true;
    in.rx = 1.0f;
    in.ry = 1.0f;
    CVL_CHECK(CvlControls_MapXboxToN64WithMenu(&in, &cfg, false, &pad));
    CVL_CHECK(pad.buttons == 0u);
    CVL_CHECK(pad.stick_x == 0 && pad.stick_y == 0);

    /* Menu mode: Xbox B -> N64 B (Cancel/Back) and Xbox R3 -> N64 R, not C-Right or Z */
    memset(&in, 0, sizeof(in));
    in.b = true;
    in.r3 = true;
    CVL_CHECK(CvlControls_MapXboxToN64WithMenu(&in, &cfg, true, &pad));
    CVL_CHECK((pad.buttons & CVL_N64_B) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_R) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_C_RIGHT) == 0);
    CVL_CHECK((pad.buttons & CVL_N64_Z) == 0);

    /* L3 maps to CVL_N64_L and LT maps to CVL_N64_C_DOWN (Sub-Weapon); Y emits nothing */
    memset(&in, 0, sizeof(in));
    in.l3 = true;
    in.lt = 1.0f;
    CVL_CHECK(CvlControls_MapXboxToN64WithMenu(&in, &cfg, false, &pad));
    CVL_CHECK((pad.buttons & CVL_N64_L) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_C_DOWN) != 0);
    memset(&in, 0, sizeof(in));
    in.y = true;
    CVL_CHECK(CvlControls_MapXboxToN64WithMenu(&in, &cfg, false, &pad));
    CVL_CHECK((pad.buttons & CVL_N64_C_DOWN) == 0);

    /* Blocking damage reduction (1/5th damage, halved for Man-Beast, min 1 on positive dmg) */
    CVL_CHECK(CvlControls_ComputeBlockedDamage(1000, false) == 200);
    CVL_CHECK(CvlControls_ComputeBlockedDamage(1000, true) == 100);
    CVL_CHECK(CvlControls_ComputeBlockedDamage(3, false) == 1);
    CVL_CHECK(CvlControls_ComputeBlockedDamage(0, false) == 0);
    CVL_CHECK(CvlControls_ComputeBlockedDamage(-10, false) == 0);

    /* 4-way directional Dodge / Dash classification */
    CVL_CHECK(CvlControls_ClassifyDodgeDirection(0.0f, 0.0f, true) == CVL_DODGE_BACK);
    CVL_CHECK(CvlControls_ClassifyDodgeDirection(0.0f, 0.0f, false) == CVL_DODGE_FORWARD);
    CVL_CHECK(CvlControls_ClassifyDodgeDirection(0.0f, 1.0f, true) == CVL_DODGE_FORWARD);
    CVL_CHECK(CvlControls_ClassifyDodgeDirection(0.0f, -1.0f, true) == CVL_DODGE_BACK);
    CVL_CHECK(CvlControls_ClassifyDodgeDirection(-1.0f, 0.0f, true) == CVL_DODGE_LEFT);
    CVL_CHECK(CvlControls_ClassifyDodgeDirection(1.0f, 0.0f, true) == CVL_DODGE_RIGHT);
    CVL_CHECK(CvlControls_ClassifyDodgeDirection(0.7f, 0.7f, true) == CVL_DODGE_RIGHT);

    /* Edge latches default clear after init / gameplay resume */
    CvlControls_Init();
    CvlControls_OnGameplayResume();
    CVL_CHECK(CvlControls_ConsumeDodgeEdge() == false);
    CVL_CHECK(CvlControls_ConsumeLockOnToggleEdge() == false);
    CVL_CHECK(CvlControls_IsLockOnHeld() == false);
    CVL_CHECK(CvlControls_ConsumeLockOnPressEdge() == false);
    CVL_CHECK(CvlControls_ConsumeRecenterEdge() == false);
    CVL_CHECK(CvlControls_ConsumeSlideEdge() == false);
    CVL_CHECK(CvlControls_IsSprintHeld() == false);
    CvlControls_Shutdown();

    /* CvlControls_ClampBlockWalkStick caps full diagonal stick into walk tier and preserves zero */
    {
        int8_t bx = 85, by = 85;
        CvlControls_ClampBlockWalkStick(&bx, &by);
        float bmag = hypotf((float)bx, (float)by);
        CVL_CHECK(bmag >= 44.0f && bmag <= 47.0f);
        bx = 0; by = 0;
        CvlControls_ClampBlockWalkStick(&bx, &by);
        CVL_CHECK(bx == 0 && by == 0);
    }

    /* Holding LB in gameplay allows walking (stick clamped <= 46) and suppresses attacks/sub-weapon/jump/use while allowing Back/Start/L3 */
    memset(&in, 0, sizeof(in));
    in.lx = 1.0f;
    in.ly = 1.0f;
    in.lb = true;
    in.a = true;
    in.rt = 1.0f;
    in.rb = true;
    in.lt = 1.0f;
    in.x = true;
    in.l3 = true;
    in.back_select = true;
    in.start = true;
    CVL_CHECK(CvlControls_MapXboxToN64WithMenu(&in, &cfg, false, &pad));
    CVL_CHECK(pad.stick_x > 0 && pad.stick_y > 0);
    CVL_CHECK(hypotf((float)pad.stick_x, (float)pad.stick_y) <= 47.0f);
    CVL_CHECK((pad.buttons & (CVL_N64_A | CVL_N64_B | CVL_N64_C_LEFT | CVL_N64_C_DOWN | CVL_N64_C_RIGHT)) == 0);
    CVL_CHECK((pad.buttons & CVL_N64_L) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_C_UP) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_START) != 0);

    /* Skeletal s16 angle conversion & shortest-arc wraparound lerp */
    CVL_CHECK(CvlControls_DegToS16Angle(0.0f) == 0);
    CVL_CHECK(CvlControls_DegToS16Angle(90.0f) == 16384);
    CVL_CHECK(CvlControls_DegToS16Angle(-90.0f) == -16384);
    CVL_CHECK(CvlControls_DegToS16Angle(180.0f) == -32768);
    CVL_CHECK(CvlControls_DegToS16Angle(194.0f) == (int16_t)(int32_t)lroundf(194.0f * (65536.0f / 360.0f)));
    {
        const int16_t a170 = CvlControls_DegToS16Angle(170.0f);
        const int16_t am170 = CvlControls_DegToS16Angle(-170.0f);
        const int16_t mid = CvlControls_LerpS16Angle(a170, am170, 0.5f);
        CVL_CHECK(mid == (int16_t)-32768);
    }

    /* Stateful Crouch toggle (B in gameplay) */
    bool crouched = false;
    bool prev_b = false;
    CVL_CHECK(CvlControls_UpdateCrouchToggle(false, false, &crouched, &prev_b) == false);
    CVL_CHECK(CvlControls_UpdateCrouchToggle(true, false, &crouched, &prev_b) == true);   /* Press B -> crouch ON */
    CVL_CHECK(CvlControls_UpdateCrouchToggle(true, false, &crouched, &prev_b) == true);   /* Hold B -> stays ON */
    CVL_CHECK(CvlControls_UpdateCrouchToggle(false, false, &crouched, &prev_b) == true);  /* Release B -> stays crouched */
    CVL_CHECK(CvlControls_UpdateCrouchToggle(true, false, &crouched, &prev_b) == false);  /* Press B again -> crouch OFF */
    CVL_CHECK(CvlControls_UpdateCrouchToggle(true, false, &crouched, &prev_b) == false);  /* Hold B -> stays OFF */
    CVL_CHECK(CvlControls_UpdateCrouchToggle(false, false, &crouched, &prev_b) == false);
    CVL_CHECK(CvlControls_UpdateCrouchToggle(true, false, &crouched, &prev_b) == true);   /* Press B -> crouch ON */
    CVL_CHECK(CvlControls_UpdateCrouchToggle(false, true, &crouched, &prev_b) == false);  /* Enter menu -> clears crouch */
    CVL_CHECK(CvlControls_UpdateCrouchToggle(true, true, &crouched, &prev_b) == false);   /* Hold B in menu -> no toggle */
    CVL_CHECK(CvlControls_UpdateCrouchToggle(true, false, &crouched, &prev_b) == false);  /* Exit menu still holding B -> stays OFF */
    CVL_CHECK(CvlControls_UpdateCrouchToggle(false, false, &crouched, &prev_b) == false);
    CVL_CHECK(CvlControls_UpdateCrouchToggle(true, false, &crouched, &prev_b) == true);   /* Fresh press in gameplay -> toggles ON */
}

static void test_twin_stick_camera_curve_and_acceleration(void) {
    float ox = 0.0f, oy = 0.0f;

    /* Radial deadzone: diagonal inside deadzone zeros cleanly */
    CvlControls_ApplyRadialDeadzone(0.10f, 0.10f, 0.15f, &ox, &oy);
    CVL_CHECK(ox == 0.0f && oy == 0.0f);

    /* Diagonal outside deadzone preserves equal magnitude and stays bounded by 1.0 */
    CvlControls_ApplyRadialDeadzone(0.70710678f, 0.70710678f, 0.15f, &ox, &oy);
    CVL_CHECK(fabsf(ox - oy) < 1e-4f);
    CVL_CHECK(fabsf(hypotf(ox, oy) - 1.0f) < 1e-3f);

    /* Progressive curve: light nudge stays gentle, half-tilt is clearly larger */
    CvlTwinStickCamState st_low, st_mid;
    memset(&st_low, 0, sizeof(st_low));
    memset(&st_mid, 0, sizeof(st_mid));
    float y_low = 0.0f, p_low = 0.0f;
    float y_mid = 0.0f, p_mid = 0.0f;
    CvlControls_StepTwinStickCameraVel(0.25f, 0.0f, 1.0f, false, false, &st_low, &y_low, &p_low);
    CvlControls_StepTwinStickCameraVel(0.50f, 0.0f, 1.0f, false, false, &st_mid, &y_mid, &p_mid);
    CVL_CHECK(fabsf(y_low) > 0.0f && fabsf(y_low) < 0.015f);
    CVL_CHECK(fabsf(y_mid) > fabsf(y_low) * 2.5f);

    /* Full tilt starts briskly on tick 1 and noticeably accelerates over 15 ticks */
    CvlTwinStickCamState st;
    memset(&st, 0, sizeof(st));
    float yaw = 0.0f, pitch = 0.0f;
    CvlControls_StepTwinStickCameraVel(1.0f, 0.0f, 1.0f, false, false, &st, &yaw, &pitch);
    CVL_CHECK(fabsf(yaw) >= 0.045f);
    CVL_CHECK(yaw < 0.0f); /* default invert_x=false uses x_sign=-1 */
    for (int i = 1; i < 15; i++) {
        CvlControls_StepTwinStickCameraVel(1.0f, 0.0f, 1.0f, false, false, &st, &yaw, &pitch);
    }
    CVL_CHECK(fabsf(yaw) > 1.45f * 0.095f);
    CVL_CHECK(st.accel_ramp > 0.85f);

    /* Direction reversal resets accel_ramp immediately and flips yaw sign promptly */
    CvlControls_StepTwinStickCameraVel(-1.0f, 0.0f, 1.0f, false, false, &st, &yaw, &pitch);
    CVL_CHECK(st.accel_ramp == 0.0f);
    CVL_CHECK(yaw > 0.0f);

    /* Releasing stick decays smoothly back to exact 0.0f within ~12 ticks */
    for (int i = 0; i < 12; i++) {
        CvlControls_StepTwinStickCameraVel(0.0f, 0.0f, 1.0f, false, false, &st, &yaw, &pitch);
    }
    CVL_CHECK(yaw == 0.0f && pitch == 0.0f);

    /* Sensitivity scaling & hard cap + invert_x / invert_y polarity */
    CvlTwinStickCamState st_fast;
    memset(&st_fast, 0, sizeof(st_fast));
    float y_fast = 0.0f, p_fast = 0.0f;
    for (int i = 0; i < 15; i++) {
        CvlControls_StepTwinStickCameraVel(1.0f, 1.0f, 2.5f, true, true, &st_fast, &y_fast, &p_fast);
    }
    CVL_CHECK(y_fast > 0.0f && p_fast > 0.0f); /* invert_x=true, invert_y=true */
    CVL_CHECK(y_fast > 0.17f && y_fast <= 0.240f + 1e-5f);
    CVL_CHECK(p_fast <= 0.160f + 1e-5f);
}

static void test_capture_gate_and_intro_key_filter(void) {
    CVL_CHECK(CvlControls_ShouldCaptureRelativeMouse(CVL_PROFILE_MOUSE_KEYBOARD, false, true, true, false) == true);
    CVL_CHECK(CvlControls_ShouldCaptureRelativeMouse(CVL_PROFILE_MODERN_TWIN_STICK, false, true, true, false) == false);
    CVL_CHECK(CvlControls_ShouldCaptureRelativeMouse(CVL_PROFILE_RETRO_N64, false, true, true, false) == false);
    CVL_CHECK(CvlControls_ShouldCaptureRelativeMouse(CVL_PROFILE_MOUSE_KEYBOARD, true, true, true, false) == false);
    CVL_CHECK(CvlControls_ShouldCaptureRelativeMouse(CVL_PROFILE_MOUSE_KEYBOARD, false, false, true, false) == false);
    CVL_CHECK(CvlControls_ShouldCaptureRelativeMouse(CVL_PROFILE_MOUSE_KEYBOARD, false, true, false, false) == false);
    CVL_CHECK(CvlControls_ShouldCaptureRelativeMouse(CVL_PROFILE_MOUSE_KEYBOARD, false, true, true, true) == false);

    /* Click-through suppression on resume from menu */
    CvlControlConfig cfg;
    CvlControls_InitDefaultConfig(&cfg);
    snprintf(cfg.profile_name, sizeof(cfg.profile_name), "%s", "Mouse & Keyboard");
    CvlControls_Init();
    CvlControls_SetMenuMode(false);
    CvlControls_FeedMouseButton(1, true);
    CvlControls_FeedMouseButton(3, true);
    CvlControls_OnGameplayResume();
    CvlControls_Poll(&cfg);
    CvlN64Pad pad;
    CvlControls_GetN64Pad(0, &pad);
    CVL_CHECK((pad.buttons & (CVL_N64_B | CVL_N64_C_DOWN)) == 0);

    CvlControls_FeedMouseButton(1, false);
    CvlControls_FeedMouseButton(1, true);
    CvlControls_Poll(&cfg);
    CvlControls_GetN64Pad(0, &pad);
    CVL_CHECK((pad.buttons & CVL_N64_B) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_C_DOWN) == 0);
    CvlControls_Shutdown();

    /* Intro key filter rejects F1..F24 and modifiers, accepts normal keys */
    CVL_CHECK(CvlMenuMouse_IsIntroSkipScancode(0) == false);
    CVL_CHECK(CvlMenuMouse_IsIntroSkipScancode(58) == false);   /* F1 */
    CVL_CHECK(CvlMenuMouse_IsIntroSkipScancode(69) == false);   /* F12 */
    CVL_CHECK(CvlMenuMouse_IsIntroSkipScancode(104) == false);  /* F13 */
    CVL_CHECK(CvlMenuMouse_IsIntroSkipScancode(224) == false);  /* LCTRL */
    CVL_CHECK(CvlMenuMouse_IsIntroSkipScancode(231) == false);  /* RGUI */
    CVL_CHECK(CvlMenuMouse_IsIntroSkipScancode(44) == true);    /* Space */
    CVL_CHECK(CvlMenuMouse_IsIntroSkipScancode(40) == true);    /* Return */
    CVL_CHECK(CvlMenuMouse_IsIntroSkipScancode(4) == true);     /* A */
}

static void test_combo_pak_probe_and_rumble_stop(void) {
    /* CVLoD Save Manager probes gControllerPakFiles[0..3] (0x800F1F20..0x800F20C0). */
    CVL_CHECK(CvlControls_IsSaveProbePfsAddr(0x800F1F20u) == true);
    CVL_CHECK(CvlControls_IsSaveProbePfsAddr(0x800F1F20u + 0x68u) == true);
    CVL_CHECK(CvlControls_IsSaveProbePfsAddr(0x800F1F20u + 3u * 0x68u) == true);
    CVL_CHECK(CvlControls_IsSaveProbePfsAddr(0x800F20C0u) == false);

    /* Gameplay standalone rumble handle (gWorkMem_0083) must NOT be blocked as a save probe. */
    CVL_CHECK(CvlControls_IsSaveProbePfsAddr(0x800F14A0u) == false);
    CVL_CHECK(CvlControls_IsSaveProbePfsAddr(0u) == false);

    /* No-SDL unit build exercises StopAllRumble safely without a live controller. */
    CvlControls_StopAllRumble();
}

static void test_click_through_suppression_latch(void) {
    CvlControlConfig cfg;
    CvlControls_InitDefaultConfig(&cfg);
    snprintf(cfg.profile_name, sizeof(cfg.profile_name), "%s", "Mouse & Keyboard");

    CvlControls_Init();
    CvlControls_SetMenuMode(false);
    CvlControls_FeedMouseButton(1, true);
    CvlControls_FeedMouseButton(3, true);
    CvlControls_OnGameplayResume();
    CvlControls_Poll(&cfg);

    CvlN64Pad pad;
    CvlModernInputState mi;
    CvlControls_GetN64Pad(0, &pad);
    CvlControls_PeekModernInput(&mi);
    CVL_CHECK((pad.buttons & (CVL_N64_B | CVL_N64_C_DOWN)) == 0);
    CVL_CHECK(mi.fire_held == false);
    CVL_CHECK(mi.aim_held == false);

    CvlControls_FeedMouseButton(1, false);
    CvlControls_FeedMouseButton(1, true);
    CvlControls_Poll(&cfg);
    CvlControls_GetN64Pad(0, &pad);
    CvlControls_PeekModernInput(&mi);
    CVL_CHECK((pad.buttons & CVL_N64_B) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_C_DOWN) == 0);
    CVL_CHECK(mi.fire_held == true);
    CVL_CHECK(mi.aim_held == false);

    CvlControls_FeedMouseButton(1, false);
    CvlControls_FeedMouseButton(3, false);
    CvlControls_Shutdown();
}

static void test_mkb_action_adventure_layout_and_rebinds(void) {
    CvlControlConfig cfg;
    CvlControls_InitDefaultConfig(&cfg);
    snprintf(cfg.profile_name, sizeof(cfg.profile_name), "%s", "MKB");

    CvlControls_Init();
    CvlControls_SetOverlayOpen(false);
    CvlControls_SetMenuMode(false);

    /* Action buttons: Space=A, LMB=B, F=C_LEFT, RMB=C_DOWN, E=C_RIGHT, Q=L, Tab=C_UP, Esc=START */
    CvlControls_SetKeyScancode(44, true); /* Space */
    CvlControls_SetKeyScancode(9, true);  /* F */
    CvlControls_SetKeyScancode(8, true);  /* E */
    CvlControls_SetKeyScancode(20, true); /* Q */
    CvlControls_SetKeyScancode(43, true); /* Tab */
    CvlControls_SetKeyScancode(41, true); /* Escape */
    CvlControls_FeedMouseButton(1, true); /* LMB */
    CvlControls_FeedMouseButton(3, true); /* RMB */
    CvlControls_Poll(&cfg);

    CvlN64Pad pad;
    CvlControls_GetN64Pad(0, &pad);
    CVL_CHECK((pad.buttons & CVL_N64_A) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_B) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_C_LEFT) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_C_DOWN) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_C_RIGHT) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_L) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_C_UP) != 0);
    CVL_CHECK((pad.buttons & CVL_N64_START) != 0);

    /* Hold Walk & Block (Left Ctrl = 224) + W (26): clamps stick to walk speed tier and guards attacks */
    CvlControls_SetKeyScancode(26, true);  /* W */
    CvlControls_SetKeyScancode(224, true); /* Left Ctrl */
    CvlControls_Poll(&cfg);
    CvlControls_GetN64Pad(0, &pad);
    CVL_CHECK(CvlControls_IsBlockHeld() == true);
    CVL_CHECK(pad.stick_y >= 34 && pad.stick_y <= 46);
    CVL_CHECK((pad.buttons & (CVL_N64_A | CVL_N64_B | CVL_N64_C_LEFT | CVL_N64_C_DOWN | CVL_N64_C_RIGHT)) == 0);
    CVL_CHECK((pad.buttons & (CVL_N64_L | CVL_N64_C_UP | CVL_N64_START)) == (CVL_N64_L | CVL_N64_C_UP | CVL_N64_START));

    /* Release Held keys and check Mouse Middle (button 2) lock-on toggle + wheel target cycle */
    CvlControls_SetKeyScancode(44, false);
    CvlControls_SetKeyScancode(9, false);
    CvlControls_SetKeyScancode(8, false);
    CvlControls_SetKeyScancode(20, false);
    CvlControls_SetKeyScancode(43, false);
    CvlControls_SetKeyScancode(41, false);
    CvlControls_SetKeyScancode(26, false);
    CvlControls_SetKeyScancode(224, false);
    CvlControls_FeedMouseButton(1, false);
    CvlControls_FeedMouseButton(3, false);
    CvlControls_FeedMouseButton(2, true);
    CvlControls_FeedMouseWheel(1);
    CvlControls_Poll(&cfg);
    CVL_CHECK(CvlControls_ConsumeLockOnToggleEdge() == true);
    CVL_CHECK(CvlControls_ConsumeLockOnToggleEdge() == false);
    CvlModernInputState mi;
    CvlControls_ConsumeModernInput(&mi);
    CVL_CHECK(mi.target_cycle_delta == 1);
    CvlControls_ConsumeModernInput(&mi);
    CVL_CHECK(mi.target_cycle_delta == 0);
    CvlControls_FeedMouseButton(2, false);

    /* Quick tap of Left Shift (225) triggers Slide */
    CvlControls_SetKeyScancode(225, true);
    CvlControls_Poll(&cfg);
    CVL_CHECK(CvlControls_ConsumeSlideEdge() == false);
    CvlControls_SetKeyScancode(225, false);
    CvlControls_Poll(&cfg);
    CVL_CHECK(CvlControls_ConsumeSlideEdge() == true);

    /* String parsing & formatting + rebinding Primary Attack to Key R (21) */
    CvlMkbBinding rebound;
    CVL_CHECK(CvlControls_ParseMkbBindingString("R", &rebound) == true);
    CVL_CHECK(rebound.type == CVL_MKB_BIND_KEY && rebound.code == 21);
    char fmt[32];
    CvlControls_FormatMkbBinding(&rebound, fmt, sizeof(fmt));
    CVL_CHECK(strcmp(fmt, "R") == 0);
    cfg.mkb_bindings[CVL_MKB_PRIMARY_ATTACK] = rebound;

    CvlControls_FeedMouseButton(1, true); /* old LMB no longer attacks */
    CvlControls_SetKeyScancode(21, true); /* new Key R attacks */
    CvlControls_Poll(&cfg);
    CvlControls_GetN64Pad(0, &pad);
    CVL_CHECK((pad.buttons & CVL_N64_B) != 0);
    CvlControls_SetKeyScancode(21, false);
    CvlControls_FeedMouseButton(1, false);

    CvlControls_Shutdown();
}

static void test_dark_souls_slide_sprint_state_machine(void) {
    CvlSlideSprintState st;
    memset(&st, 0, sizeof(st));
    bool slide_trig = false;

    /* Quick tap (< 150ms): release triggers slide, never activates sprint */
    CVL_CHECK(CvlControls_UpdateSlideSprint(true, false, false, 1000u, CVL_SLIDE_SPRINT_HOLD_MS, &st, &slide_trig) == false);
    CVL_CHECK(slide_trig == false);
    CVL_CHECK(CvlControls_UpdateSlideSprint(true, false, false, 1080u, CVL_SLIDE_SPRINT_HOLD_MS, &st, &slide_trig) == false);
    CVL_CHECK(slide_trig == false);
    CVL_CHECK(CvlControls_UpdateSlideSprint(false, false, false, 1110u, CVL_SLIDE_SPRINT_HOLD_MS, &st, &slide_trig) == false);
    CVL_CHECK(slide_trig == true);

    /* Hold past threshold (>= 150ms): activates sprint seamlessly; releasing does NOT trigger slide */
    CVL_CHECK(CvlControls_UpdateSlideSprint(true, false, false, 2000u, CVL_SLIDE_SPRINT_HOLD_MS, &st, &slide_trig) == false);
    CVL_CHECK(slide_trig == false);
    CVL_CHECK(CvlControls_UpdateSlideSprint(true, false, false, 2149u, CVL_SLIDE_SPRINT_HOLD_MS, &st, &slide_trig) == false);
    CVL_CHECK(slide_trig == false);
    CVL_CHECK(CvlControls_UpdateSlideSprint(true, false, false, 2150u, CVL_SLIDE_SPRINT_HOLD_MS, &st, &slide_trig) == true);
    CVL_CHECK(slide_trig == false);
    CVL_CHECK(CvlControls_UpdateSlideSprint(false, false, false, 2400u, CVL_SLIDE_SPRINT_HOLD_MS, &st, &slide_trig) == false);
    CVL_CHECK(slide_trig == false);

    /* Holding LB (blocked) or entering menu cancels sprint and suppresses slide until released */
    CVL_CHECK(CvlControls_UpdateSlideSprint(true, false, false, 3000u, CVL_SLIDE_SPRINT_HOLD_MS, &st, &slide_trig) == false);
    CVL_CHECK(CvlControls_UpdateSlideSprint(true, false, false, 3200u, CVL_SLIDE_SPRINT_HOLD_MS, &st, &slide_trig) == true);
    CVL_CHECK(CvlControls_UpdateSlideSprint(true, false, true, 3220u, CVL_SLIDE_SPRINT_HOLD_MS, &st, &slide_trig) == false);
    CVL_CHECK(CvlControls_UpdateSlideSprint(false, false, false, 3250u, CVL_SLIDE_SPRINT_HOLD_MS, &st, &slide_trig) == false);
    CVL_CHECK(slide_trig == false);

    /* Entering menu while B is held clears state; exiting menu while B is still held stays suppressed */
    CVL_CHECK(CvlControls_UpdateSlideSprint(true, false, false, 4000u, CVL_SLIDE_SPRINT_HOLD_MS, &st, &slide_trig) == false);
    CVL_CHECK(CvlControls_UpdateSlideSprint(true, true, false, 4040u, CVL_SLIDE_SPRINT_HOLD_MS, &st, &slide_trig) == false);
    CVL_CHECK(CvlControls_UpdateSlideSprint(true, false, false, 4250u, CVL_SLIDE_SPRINT_HOLD_MS, &st, &slide_trig) == false);
    CVL_CHECK(CvlControls_UpdateSlideSprint(false, false, false, 4300u, CVL_SLIDE_SPRINT_HOLD_MS, &st, &slide_trig) == false);
    CVL_CHECK(slide_trig == false);
}

static void test_smart_control_filter(void) {
    CvlControlConfig cfg;
    CvlControls_InitDefaultConfig(&cfg);
    CvlControls_Init();
    CvlControls_SetOverlayOpen(false);
    CvlControls_SetActiveInputDevice(CVL_INPUT_DEVICE_CONTROLLER);

    CVL_CHECK(CvlControls_GetEffectiveProfile(&cfg) == CVL_PROFILE_MODERN);
    cfg.classic_controls = true;
    CVL_CHECK(CvlControls_GetEffectiveProfile(&cfg) == CVL_PROFILE_CLASSIC);
    cfg.classic_controls = false;

    /* Hotkeys F1..F12 and Alt must not switch controller to MKB */
    CvlControls_SetKeyScancode(58, true); /* F1 */
    CvlControls_SetKeyScancode(62, true); /* F5 */
    CvlControls_SetKeyScancode(65, true); /* F8 */
    CvlControls_SetKeyScancode(69, true); /* F12 */
    CvlControls_SetKeyScancode(226, true); /* LAlt */
    CVL_CHECK(CvlControls_GetActiveInputDevice() == CVL_INPUT_DEVICE_CONTROLLER);

    /* MKB inputs while overlay is open must not switch */
    CvlControls_SetOverlayOpen(true);
    CvlControls_SetKeyScancode(26, true);
    CvlControls_FeedMouseButton(1, true);
    CvlControls_SetOverlayOpen(false);
    CVL_CHECK(CvlControls_GetActiveInputDevice() == CVL_INPUT_DEVICE_CONTROLLER);
    CvlControls_SetKeyScancode(26, false);
    CvlControls_FeedMouseButton(1, false);

    /* Deliberate gameplay key switches to MKB; controller activity switches back to Modern */
    CvlControls_SetKeyScancode(26, true); /* W */
    CVL_CHECK(CvlControls_GetEffectiveProfile(&cfg) == CVL_PROFILE_MKB);
    CvlControls_SetKeyScancode(26, false);
    CvlControls_NoteControllerActivity();
    CVL_CHECK(CvlControls_GetEffectiveProfile(&cfg) == CVL_PROFILE_MODERN);

    cfg.custom_controls = true;
    CVL_CHECK(CvlControls_GetEffectiveProfile(&cfg) == CVL_PROFILE_CUSTOM);
    CvlControls_Shutdown();
}

typedef struct {
    float x;
    float z;
    float end_speed;
    float max_speed;
    int16_t end_yaw;
} AirSimResult;

static AirSimResult run_air_sim(float v0,
                                float walk_max,
                                float jog_speed,
                                float max_run,
                                bool is_running,
                                bool is_fall,
                                float stick_mag,
                                float stick_deg,
                                float fps,
                                int frames,
                                bool preserve_yaw) {
    CvlAirControlState st;
    CvlControls_InitAirJump(&st, v0, 0.0f, 0, walk_max, jog_speed, max_run, is_running, is_fall);

    const float rad = stick_deg * (3.14159265358979323846f / 180.0f);
    CvlAirControlInput in;
    memset(&in, 0, sizeof(in));
    in.stick_dir_x  = cosf(rad);
    in.stick_dir_z  = -sinf(rad);
    in.stick_mag    = stick_mag;
    in.stick_angle  = CvlControls_DegToS16Angle(stick_deg);
    in.walk_max     = walk_max;
    in.max_run      = max_run;
    in.fps          = fps;
    in.preserve_yaw = preserve_yaw;

    float vx = v0;
    float vz = 0.0f;
    float x = 0.0f;
    float z = 0.0f;
    float max_spd = hypotf(vx, vz);
    int16_t yaw = 0;

    for (int i = 0; i < frames; i++) {
        CvlControls_StepAirControl(&st, &in, &vx, &vz, &yaw);
        x += vx;
        z += vz;
        const float spd = hypotf(vx, vz);
        if (spd > max_spd) max_spd = spd;
    }

    AirSimResult res;
    res.x = x;
    res.z = z;
    res.end_speed = hypotf(vx, vz);
    res.max_speed = max_spd;
    res.end_yaw = yaw;
    return res;
}

static void test_guided_air_control(void) {
    const float walk_max  = 20.0f / 30.0f;
    const float jog_speed = 40.0f / 30.0f;
    const float max_run   = 55.0f / 30.0f;
    const int frames_30   = 26;

    /* 1. Monotonicity & feathering on a running jump (no exponential overshoot). */
    const AirSimResult back    = run_air_sim(max_run, walk_max, jog_speed, max_run, true, false, 1.00f, 180.0f, 30.0f, frames_30, false);
    const AirSimResult neutral = run_air_sim(max_run, walk_max, jog_speed, max_run, true, false, 0.00f,   0.0f, 30.0f, frames_30, false);
    const AirSimResult f25     = run_air_sim(max_run, walk_max, jog_speed, max_run, true, false, 0.25f,   0.0f, 30.0f, frames_30, false);
    const AirSimResult f50     = run_air_sim(max_run, walk_max, jog_speed, max_run, true, false, 0.50f,   0.0f, 30.0f, frames_30, false);
    const AirSimResult f75     = run_air_sim(max_run, walk_max, jog_speed, max_run, true, false, 0.75f,   0.0f, 30.0f, frames_30, false);
    const AirSimResult full    = run_air_sim(max_run, walk_max, jog_speed, max_run, true, false, 1.00f,   0.0f, 30.0f, frames_30, false);

    CVL_CHECK(back.x < neutral.x);
    CVL_CHECK(neutral.x <= f25.x + 1e-3f);
    CVL_CHECK(f25.x < f50.x);
    CVL_CHECK(f50.x < f75.x);
    CVL_CHECK(f75.x < full.x);
    CVL_CHECK(f50.end_speed < max_run);          /* feathering slows below takeoff speed */
    CVL_CHECK(full.max_speed <= max_run * 1.37f); /* capped cleanly; no runaway acceleration */

    /* 2. Takeoff momentum matters: standing < running < sprint jump. */
    const AirSimResult stand  = run_air_sim(0.0f,          walk_max, jog_speed, max_run, false, false, 1.0f, 0.0f, 30.0f, frames_30, false);
    const AirSimResult sprint = run_air_sim(max_run * 1.5f, walk_max, jog_speed, max_run, true,  false, 1.0f, 0.0f, 30.0f, frames_30, false);
    CVL_CHECK(stand.x > 15.0f);
    CVL_CHECK(stand.x < full.x);
    CVL_CHECK(full.x < sprint.x);

    /* 3. Lateral 90-deg carve retains forward momentum while turning; backward braking preserves forward facing. */
    const AirSimResult carve90 = run_air_sim(max_run, walk_max, jog_speed, max_run, true, false, 1.0f, 90.0f, 30.0f, frames_30, false);
    CVL_CHECK(carve90.x > 15.0f);
    CVL_CHECK(carve90.z < -10.0f); /* +90 deg in CV64 is -Z */
    CVL_CHECK(back.end_yaw == 0);   /* air-braking does not spin character 180 deg backward */

    /* 4. preserve_yaw leaves yaw untouched. */
    const AirSimResult locked = run_air_sim(max_run, walk_max, jog_speed, max_run, true, false, 1.0f, 90.0f, 30.0f, frames_30, true);
    CVL_CHECK(locked.end_yaw == 0);

    /* 5. 30 FPS vs 60 FPS invariance. */
    const AirSimResult full_60 = run_air_sim(max_run * 0.5f, walk_max * 0.5f, jog_speed * 0.5f, max_run * 0.5f,
                                             true, false, 1.0f, 0.0f, 60.0f, frames_30 * 2, false);
    CVL_CHECK(fabsf(full_60.x - full.x) <= full.x * 0.05f);
}

static void mock_write_u16(uint8_t *rdram, uint32_t va, uint16_t val) {
    uint32_t off = (va - 0x80000000u) ^ 2u;
    memcpy(&rdram[off], &val, sizeof(val));
}

static void mock_write_u32(uint8_t *rdram, uint32_t va, uint32_t val) {
    uint32_t off = va - 0x80000000u;
    memcpy(&rdram[off], &val, sizeof(val));
}

static void test_boss_bar_invincible_fade(void) {
    uint8_t *rdram = (uint8_t *)calloc(1u, 0x00200000u);
    CVL_CHECK(rdram != NULL);

    const uint32_t atari_va = CVL_ATARI_TABLE_START + (5u * CVL_ATARI_ENTRY_STRIDE);
    const uint32_t hp_va    = atari_va + 0x08u;
    const uint32_t sub0_va  = 0x800FA000u;
    const uint32_t sub1_va  = 0x800FA080u;

    /* Helper lambda-style setup via statements for composite boss collider */
    mock_write_u16(rdram, atari_va + 0x00u, 0x2200u); /* ACTIVE | TEAM_A (composite) */
    mock_write_u16(rdram, atari_va + 0x0Au, 0x0200u); /* enemy subteam */
    mock_write_u32(rdram, atari_va + 0x64u, sub0_va);
    mock_write_u16(rdram, sub0_va + 0x00u, 0x0260u);  /* TEAM_A | SHAPE_ACTIVE */
    mock_write_u32(rdram, sub0_va + 0x34u, sub1_va);
    mock_write_u16(rdram, sub1_va + 0x00u, 0x0200u);  /* TEAM_A only */
    mock_write_u32(rdram, sub1_va + 0x34u, atari_va); /* circular sentinel */

    CvlBossBarFadeState st;
    CvlBossBarFade_Reset(&st);
    st.last_target_hp_ptr = hp_va;

    /* 1. Vulnerable composite boss -> alpha stays 255 */
    CVL_CHECK(CvlBossBarFade_IsBossVulnerable(&st, rdram, hp_va));
    CVL_CHECK(CvlBossBarFade_Step(&st, true, 1.0f / 30.0f) == 255u);

    /* 2. Brief 3-frame (0.10s < 0.18s debounce) invincible blip -> no fade/flicker */
    mock_write_u16(rdram, atari_va + 0x00u, 0x2000u); /* clear TEAM_A */
    CVL_CHECK(!CvlBossBarFade_IsBossVulnerable(&st, rdram, hp_va));
    for (int i = 0; i < 3; i++) {
        CVL_CHECK(CvlBossBarFade_Step(&st, false, 1.0f / 30.0f) == 255u);
    }
    mock_write_u16(rdram, atari_va + 0x00u, 0x2200u);
    CVL_CHECK(CvlBossBarFade_Step(&st, true, 1.0f / 30.0f) == 255u);

    /* 3. Sustained TEAM_A clear -> debounce holds, then smoothly fades to 0, then ramps back to 255 */
    mock_write_u16(rdram, atari_va + 0x00u, 0x2000u);
    uint8_t mid_out = 255u;
    for (int i = 0; i < 10; i++) { /* ~0.33s at 30fps: passed 0.18s debounce, mid fade-out */
        mid_out = CvlBossBarFade_Step(&st, false, 1.0f / 30.0f);
    }
    CVL_CHECK(mid_out > 0u && mid_out < 255u);
    uint8_t end_out = mid_out;
    for (int i = 0; i < 15; i++) {
        end_out = CvlBossBarFade_Step(&st, false, 1.0f / 30.0f);
    }
    CVL_CHECK(end_out == 0u);

    mock_write_u16(rdram, atari_va + 0x00u, 0x2200u);
    CVL_CHECK(CvlBossBarFade_IsBossVulnerable(&st, rdram, hp_va));
    uint8_t mid_in = CvlBossBarFade_Step(&st, true, 0.10f); /* 50% of 0.20s fade-in */
    CVL_CHECK(mid_in > 0u && mid_in < 255u);
    uint8_t end_in = CvlBossBarFade_Step(&st, true, 0.12f);
    CVL_CHECK(end_in == 255u);

    /* 4. Composite def_list_0 missing SHAPE_ACTIVE or TEAM_A -> invincible */
    mock_write_u16(rdram, sub0_va + 0x00u, 0x0200u);
    CVL_CHECK(!CvlBossBarFade_IsBossVulnerable(&st, rdram, hp_va));
    mock_write_u16(rdram, sub0_va + 0x00u, 0x0060u);
    CVL_CHECK(!CvlBossBarFade_IsBossVulnerable(&st, rdram, hp_va));
    mock_write_u16(rdram, sub0_va + 0x00u, 0x0260u);
    CVL_CHECK(CvlBossBarFade_IsBossVulnerable(&st, rdram, hp_va));

    /* 5. Guard-only (TEAM_B 0x0400, TEAM_A cleared) -> invincible */
    mock_write_u16(rdram, atari_va + 0x00u, 0x2400u);
    CVL_CHECK(!CvlBossBarFade_IsBossVulnerable(&st, rdram, hp_va));
    mock_write_u16(rdram, atari_va + 0x00u, 0x2200u);

    /* 6. category_flags subteam 0x0000 or 0x0600 -> invincible; 0x0400 -> vulnerable */
    mock_write_u16(rdram, atari_va + 0x0Au, 0x0000u);
    CVL_CHECK(!CvlBossBarFade_IsBossVulnerable(&st, rdram, hp_va));
    mock_write_u16(rdram, atari_va + 0x0Au, 0x0600u);
    CVL_CHECK(!CvlBossBarFade_IsBossVulnerable(&st, rdram, hp_va));
    mock_write_u16(rdram, atari_va + 0x0Au, 0x0400u);
    CVL_CHECK(CvlBossBarFade_IsBossVulnerable(&st, rdram, hp_va));
    mock_write_u16(rdram, atari_va + 0x0Au, 0x0200u);

    /* 7. Inline collider (0x1000) with/without SHAPE_ACTIVE (0x0060) */
    const uint32_t inline_va    = CVL_ATARI_TABLE_START + (8u * CVL_ATARI_ENTRY_STRIDE);
    const uint32_t inline_hp_va = inline_va + 0x08u;
    mock_write_u16(rdram, inline_va + 0x00u, 0x3260u); /* ACTIVE | INLINE | TEAM_A | SHAPE_ACTIVE */
    mock_write_u16(rdram, inline_va + 0x0Au, 0x0200u);
    CVL_CHECK(CvlBossBarFade_IsBossVulnerable(&st, rdram, inline_hp_va));
    mock_write_u16(rdram, inline_va + 0x00u, 0x3200u); /* clear SHAPE_ACTIVE */
    CVL_CHECK(!CvlBossBarFade_IsBossVulnerable(&st, rdram, inline_hp_va));

    /* 8. Global cutscene invulnerability (0x801CAB84 bit 31 and 0x801CAC24 negative deref) */
    mock_write_u32(rdram, 0x801CAB84u, 0x80000000u);
    CVL_CHECK(!CvlBossBarFade_IsBossVulnerable(&st, rdram, hp_va));
    mock_write_u32(rdram, 0x801CAB84u, 0x00000000u);
    CVL_CHECK(CvlBossBarFade_IsBossVulnerable(&st, rdram, hp_va));

    mock_write_u32(rdram, 0x801CAC24u, 0x800FB000u);
    mock_write_u32(rdram, 0x800FB000u, 0x80000001u);
    CVL_CHECK(!CvlBossBarFade_IsBossVulnerable(&st, rdram, hp_va));
    mock_write_u32(rdram, 0x800FB000u, 0x00000001u);
    CVL_CHECK(CvlBossBarFade_IsBossVulnerable(&st, rdram, hp_va));

    /* 9. AI-level invincibility report overrides active collider, expires after 3 ticks */
    CvlBossBarFade_ReportAiInvuln(&st, atari_va, true);
    CVL_CHECK(!CvlBossBarFade_IsBossVulnerable(&st, rdram, hp_va));
    CvlBossBarFade_TickAiInvulnAge(&st);
    CvlBossBarFade_TickAiInvulnAge(&st);
    CVL_CHECK(!CvlBossBarFade_IsBossVulnerable(&st, rdram, hp_va));
    CvlBossBarFade_TickAiInvulnAge(&st); /* age == 3 -> expires */
    CVL_CHECK(CvlBossBarFade_IsBossVulnerable(&st, rdram, hp_va));

    /* 10. Non-atari_work+0x08 boss fallback */
    const uint32_t ext_hp_va = 0x800FC124u;
    CVL_CHECK(CvlBossBarFade_IsBossVulnerable(&st, rdram, ext_hp_va)); /* atari_va is still hittable */
    mock_write_u16(rdram, atari_va + 0x00u, 0x0000u);
    CVL_CHECK(!CvlBossBarFade_IsBossVulnerable(&st, rdram, ext_hp_va)); /* zero hittable colliders in pool */

    free(rdram);
}

typedef struct {
    bool reject_near_spot;
    float reject_x;
    float reject_z;
    bool radial_only;
    float radial_x;
    float radial_y;
    float radial_z;
} MockHazardProbe;

static bool mock_hazard_probe(float x, float y, float z, float *out_floor_y, void *user_ctx) {
    const MockHazardProbe *m = (const MockHazardProbe *)user_ctx;
    if (!m) {
        if (out_floor_y) *out_floor_y = y;
        return true;
    }
    if (m->radial_only) {
        if (hypotf(x - m->radial_x, z - m->radial_z) <= 20.0f) {
            if (out_floor_y) *out_floor_y = m->radial_y;
            return true;
        }
        return false;
    }
    if (m->reject_near_spot && hypotf(x - m->reject_x, z - m->reject_z) < 2.0f) {
        return false;
    }
    if (out_floor_y) *out_floor_y = y;
    return true;
}

static void test_hazard_surface_safety(void) {
    CVL_CHECK(!CvlHazardRescue_IsFloorSurfaceSafe(0x07u));
    CVL_CHECK(!CvlHazardRescue_IsFloorSurfaceSafe(0x0Au));
    CVL_CHECK(!CvlHazardRescue_IsFloorSurfaceSafe(0x0Du));
    CVL_CHECK(!CvlHazardRescue_IsFloorSurfaceSafe(0x0Eu));
    CVL_CHECK(!CvlHazardRescue_IsFloorSurfaceSafe(0x16u));
    CVL_CHECK(!CvlHazardRescue_IsFloorSurfaceSafe(0x17u));
    CVL_CHECK(CvlHazardRescue_IsFloorSurfaceSafe(0x00u));
    CVL_CHECK(CvlHazardRescue_IsFloorSurfaceSafe(0x01u));
    CVL_CHECK(CvlHazardRescue_IsFloorSurfaceSafe(0x15u));

    CVL_CHECK(!CvlHazardRescue_IsZoneSurfaceSafe(0x07u));
    CVL_CHECK(!CvlHazardRescue_IsZoneSurfaceSafe(0x16u));
    CVL_CHECK(!CvlHazardRescue_IsZoneSurfaceSafe(0x17u));
    CVL_CHECK(CvlHazardRescue_IsZoneSurfaceSafe(0x00u));
    CVL_CHECK(CvlHazardRescue_IsZoneSurfaceSafe(0x15u));
}

static void test_hazard_death_classification_and_penalty(void) {
    static const int16_t kHazardDeathTypes[7] = { 0, 3, 6, 7, 8, 9, 10 };
    for (int i = 0; i < 7; i++) {
        CVL_CHECK(CvlHazardRescue_ShouldInterceptDeath(0x80000000u, 0u, 10000, kHazardDeathTypes[i]));
        CVL_CHECK(CvlHazardRescue_ShouldInterceptDeath(0x80000000u, 0u, 1501, kHazardDeathTypes[i]));
        CVL_CHECK(!CvlHazardRescue_ShouldInterceptDeath(0x80000000u, 0x80000000u, 5000, kHazardDeathTypes[i]));
        CVL_CHECK(!CvlHazardRescue_ShouldInterceptDeath(0x80000000u, 0u, 0, kHazardDeathTypes[i]));
        CVL_CHECK(!CvlHazardRescue_ShouldInterceptDeath(0x00000000u, 0u, 10000, kHazardDeathTypes[i]));
    }
    CVL_CHECK(!CvlHazardRescue_ShouldInterceptDeath(0x80000000u, 0u, 10000, 0x0B));

    bool survives = false;
    CVL_CHECK(CvlHazardRescue_ComputePenaltyDamage(10000, &survives) == CVL_HAZARD_PENALTY_DMG);
    CVL_CHECK(survives);
    CVL_CHECK(CvlHazardRescue_ComputePenaltyDamage(1501, &survives) == CVL_HAZARD_PENALTY_DMG);
    CVL_CHECK(survives);
    CVL_CHECK(CvlHazardRescue_ComputePenaltyDamage(1500, &survives) == CVL_HAZARD_PENALTY_DMG);
    CVL_CHECK(!survives);
    CVL_CHECK(CvlHazardRescue_ComputePenaltyDamage(100, &survives) == CVL_HAZARD_PENALTY_DMG);
    CVL_CHECK(!survives);
}

static void test_hazard_safe_spot_tracking_and_selection(void) {
    CvlHazardRescueState st;
    CvlHazardRescue_Reset(&st);

    /* Requires 3 consecutive eligible frames before recording first spot */
    CvlHazardRescue_TickSafePosition(&st, 1, 0x80100000u, true, true, 10.0f, 5.0f, 20.0f, 100);
    CVL_CHECK(st.count == 0);
    CvlHazardRescue_TickSafePosition(&st, 1, 0x80100000u, true, true, 10.0f, 5.0f, 20.0f, 100);
    CVL_CHECK(st.count == 0);
    CvlHazardRescue_TickSafePosition(&st, 1, 0x80100000u, true, true, 10.0f, 5.0f, 20.0f, 100);
    CVL_CHECK(st.count == 1);

    /* Record a second spot >= MIN_STEP_XZ away */
    CvlHazardRescue_TickSafePosition(&st, 1, 0x80100000u, true, true, 20.0f, 5.0f, 20.0f, 200);
    CVL_CHECK(st.count == 2);

    /* Record a third spot even further */
    CvlHazardRescue_TickSafePosition(&st, 1, 0x80100000u, true, true, 40.0f, 5.0f, 20.0f, 300);
    CVL_CHECK(st.count == 3);

    /* Selecting near (22, 5, 20) picks spot (20, 5, 20) and insets 3 units toward (10, 5, 20) -> x = 17 */
    CvlSafeSpot chosen;
    MockHazardProbe probe;
    memset(&probe, 0, sizeof(probe));
    CVL_CHECK(CvlHazardRescue_SelectRespawnSpot(&st, 22.0f, 5.0f, 20.0f, mock_hazard_probe, &probe, &chosen));
    CVL_CHECK(fabsf(chosen.x - 17.0f) < 0.05f);
    CVL_CHECK(fabsf(chosen.y - 5.0f) < 0.05f);
    CVL_CHECK(fabsf(chosen.z - 20.0f) < 0.05f);

    /* Rejecting (20, 20) (crumbled/moved platform) falls back to nearest remaining valid spot (10, 20) */
    probe.reject_near_spot = true;
    probe.reject_x = 20.0f;
    probe.reject_z = 20.0f;
    CVL_CHECK(CvlHazardRescue_SelectRespawnSpot(&st, 22.0f, 5.0f, 20.0f, mock_hazard_probe, &probe, &chosen));
    CVL_CHECK(fabsf(chosen.x - 10.0f) < 0.05f);

    /* Stage change resets history */
    CvlHazardRescue_TickSafePosition(&st, 2, 0x80100000u, true, true, 0.0f, 0.0f, 0.0f, 0);
    CVL_CHECK(st.count == 0);
    CVL_CHECK(st.last_stage_id == 2);

    /* Radial fallback when history is empty */
    memset(&probe, 0, sizeof(probe));
    probe.radial_only = true;
    probe.radial_x = 30.0f;
    probe.radial_y = 10.0f;
    probe.radial_z = 0.0f;
    CVL_CHECK(CvlHazardRescue_SelectRespawnSpot(&st, 0.0f, 0.0f, 0.0f, mock_hazard_probe, &probe, &chosen));
    CVL_CHECK(chosen.valid);
    CVL_CHECK(fabsf(chosen.y - 10.0f) < 0.05f);
    CVL_CHECK(hypotf(chosen.x - 30.0f, chosen.z - 0.0f) <= 20.0f);
}

static void test_hazard_idle_state_stack_reset(void) {
    uint8_t stack[6] = { 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu };
    int16_t depth = 123;
    CvlHazardRescue_BuildIdleStateStack(stack, &depth);
    CVL_CHECK(depth == CVL_HAZARD_IDLE_STATE_DEPTH);
    CVL_CHECK(depth == -1);
    CVL_CHECK(stack[0] == 0u);
    CVL_CHECK(stack[1] == 1u);
    CVL_CHECK(stack[2] == 0u);
    CVL_CHECK(stack[3] == 0u);
    CVL_CHECK(stack[4] == 0u);
    CVL_CHECK(stack[5] == 0u);

    /* Simulate PushAndDispatchState: next_depth = depth + 1, dispatch MainTable[stack[next_depth * 2 + 1]] */
    int16_t next_depth = (int16_t)(depth + 1);
    CVL_CHECK(next_depth == 0);
    CVL_CHECK(stack[next_depth * 2 + 1] == 1u);
}

static void test_hazard_staged_sequence(void) {
    CvlHazardRescueState st;
    CvlHazardRescue_Reset(&st);
    CVL_CHECK(st.seq_phase == CVL_HAZARD_SEQ_IDLE);
    CVL_CHECK(!CvlHazardRescue_IsSequenceActive(&st));
    CVL_CHECK(!CvlHazardRescue_IsInDeathOrBlackPhase(&st));
    CVL_CHECK(fabsf(CvlHazardRescue_GetFadeAlpha(&st)) < 1e-6f);

    /* Prime stage/player and one safe breadcrumb */
    CvlHazardRescue_TickSafePosition(&st, 1, 0x80100000u, true, true, 10.0f, 5.0f, 20.0f, 100);
    CvlHazardRescue_TickSafePosition(&st, 1, 0x80100000u, true, true, 10.0f, 5.0f, 20.0f, 100);
    CvlHazardRescue_TickSafePosition(&st, 1, 0x80100000u, true, true, 10.0f, 5.0f, 20.0f, 100);
    CVL_CHECK(st.count == 1);

    CvlSafeSpot spot = { 10.0f, 5.0f, 20.0f, 100, true, true };
    CVL_CHECK(CvlHazardRescue_BeginSequence(&st, 6, &spot));
    CVL_CHECK(st.seq_phase == CVL_HAZARD_SEQ_DEATH_ANIM);
    CVL_CHECK(CvlHazardRescue_IsSequenceActive(&st));
    CVL_CHECK(CvlHazardRescue_IsInDeathOrBlackPhase(&st));
    CVL_CHECK(fabsf(CvlHazardRescue_GetFadeAlpha(&st)) < 1e-6f);
    CVL_CHECK(!CvlHazardRescue_BeginSequence(&st, 6, &spot));

    /* Breadcrumbs must not record while a hazard rescue sequence is active */
    CvlHazardRescue_TickSafePosition(&st, 1, 0x80100000u, true, true, 99.0f, 5.0f, 99.0f, 0);
    CvlHazardRescue_TickSafePosition(&st, 1, 0x80100000u, true, true, 99.0f, 5.0f, 99.0f, 0);
    CvlHazardRescue_TickSafePosition(&st, 1, 0x80100000u, true, true, 99.0f, 5.0f, 99.0f, 0);
    CVL_CHECK(st.count == 1);

    const float dt = 1.0f / 30.0f;
    int reset_count = 0;
    float prev_alpha = 0.0f;
    bool saw_death = false;
    bool saw_fade_out = false;
    bool saw_black_hold = false;
    bool saw_fade_in = false;
    bool seen_reset_at_full_black = false;

    for (int i = 0; i < 120 && CvlHazardRescue_IsSequenceActive(&st); ++i) {
        const CvlHazardSeqPhase before_phase = st.seq_phase;
        bool should_reset = false;
        (void)CvlHazardRescue_TickSequence(&st, dt, &should_reset);
        const float alpha = CvlHazardRescue_GetFadeAlpha(&st);

        if (before_phase == CVL_HAZARD_SEQ_DEATH_ANIM) {
            saw_death = true;
            CVL_CHECK(!should_reset);
            CVL_CHECK(fabsf(alpha) < 1e-6f);
            CVL_CHECK(CvlHazardRescue_IsInDeathOrBlackPhase(&st));
        } else if (before_phase == CVL_HAZARD_SEQ_FADE_OUT) {
            saw_fade_out = true;
            CVL_CHECK(!should_reset);
            CVL_CHECK(alpha >= prev_alpha - 1e-5f);
            CVL_CHECK(alpha <= 1.0f + 1e-5f);
        } else if (before_phase == CVL_HAZARD_SEQ_BLACK_HOLD) {
            saw_black_hold = true;
            CVL_CHECK(fabsf(alpha - 1.0f) < 1e-5f);
            if (should_reset) {
                reset_count++;
                seen_reset_at_full_black = (fabsf(alpha - 1.0f) < 1e-5f);
            }
        } else if (before_phase == CVL_HAZARD_SEQ_FADE_IN) {
            saw_fade_in = true;
            CVL_CHECK(!should_reset);
            CVL_CHECK(!CvlHazardRescue_IsInDeathOrBlackPhase(&st));
            CVL_CHECK(alpha <= prev_alpha + 1e-5f);
            CVL_CHECK(alpha >= -1e-5f);
        }
        prev_alpha = alpha;
    }

    CVL_CHECK(saw_death && saw_fade_out && saw_black_hold && saw_fade_in);
    CVL_CHECK(reset_count == 1);
    CVL_CHECK(seen_reset_at_full_black);
    CVL_CHECK(st.seq_phase == CVL_HAZARD_SEQ_IDLE);
    CVL_CHECK(!CvlHazardRescue_IsSequenceActive(&st));
    CVL_CHECK(fabsf(CvlHazardRescue_GetFadeAlpha(&st)) < 1e-6f);

    /* Stage change mid-sequence aborts cleanly and clears fade alpha */
    CVL_CHECK(CvlHazardRescue_BeginSequence(&st, 9, &spot));
    bool dummy_reset = false;
    for (int i = 0; i < 30; ++i) {
        (void)CvlHazardRescue_TickSequence(&st, dt, &dummy_reset);
    }
    CVL_CHECK(CvlHazardRescue_IsSequenceActive(&st));
    CVL_CHECK(CvlHazardRescue_GetFadeAlpha(&st) > 0.0f);
    CvlHazardRescue_TickSafePosition(&st, 2, 0x80100000u, true, true, 0.0f, 0.0f, 0.0f, 0);
    CVL_CHECK(!CvlHazardRescue_IsSequenceActive(&st));
    CVL_CHECK(fabsf(CvlHazardRescue_GetFadeAlpha(&st)) < 1e-6f);
}

static bool mock_owned_cb(int item_id, void *ud) {
    const bool *owned = (const bool *)ud;
    if (item_id < 0 || item_id >= 64) return false;
    return owned[item_id];
}

static void test_quick_slots_state_machine(void) {
    CvlQuickSlots qs;
    cvl_quick_slots_init(&qs);
    CVL_CHECK(cvl_quick_slots_count(&qs) == 0);
    CVL_CHECK(cvl_quick_slots_find(&qs, 0x07) == -1);

    /* Eligibility: all 7 consumables accepted, others rejected */
    static const int kEligible[7] = { 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x14, 0x15 };
    for (int i = 0; i < 7; ++i) {
        CVL_CHECK(cvl_quick_slots_is_eligible(kEligible[i]));
        CVL_CHECK(cvl_quick_slots_item_info(kEligible[i]) != NULL);
    }
    CVL_CHECK(!cvl_quick_slots_is_eligible(-1));
    CVL_CHECK(!cvl_quick_slots_is_eligible(0));
    CVL_CHECK(!cvl_quick_slots_is_eligible(0x01));
    CVL_CHECK(!cvl_quick_slots_is_eligible(0x16));
    CVL_CHECK(!cvl_quick_slots_is_eligible(99));

    /* add fills first empty slot, returns existing if already assigned, rejects when full */
    CVL_CHECK(cvl_quick_slots_add(&qs, 0x07) == 0);
    CVL_CHECK(cvl_quick_slots_add(&qs, 0x07) == 0);
    CVL_CHECK(cvl_quick_slots_add(&qs, 0x08) == 1);
    CVL_CHECK(cvl_quick_slots_add(&qs, 0x09) == 2);
    CVL_CHECK(cvl_quick_slots_add(&qs, 0x0A) == 3);
    CVL_CHECK(cvl_quick_slots_count(&qs) == 4);
    CVL_CHECK(cvl_quick_slots_add(&qs, 0x0B) == -1);

    /* set deduplicates across slots and rejects ineligible IDs */
    cvl_quick_slots_set(&qs, 2, 0x07);
    CVL_CHECK(qs.item_id[0] == CVL_QUICK_SLOT_EMPTY);
    CVL_CHECK(qs.item_id[2] == 0x07);
    cvl_quick_slots_set(&qs, 1, 99);
    CVL_CHECK(qs.item_id[1] == CVL_QUICK_SLOT_EMPTY);

    /* remove clears matching slot */
    CVL_CHECK(cvl_quick_slots_remove(&qs, 0x07) == true);
    CVL_CHECK(cvl_quick_slots_remove(&qs, 0x07) == false);
    CVL_CHECK(cvl_quick_slots_find(&qs, 0x07) == -1);

    /* on_pickup auto-populates first empty slot, ignores already-slotted and full */
    cvl_quick_slots_init(&qs);
    CVL_CHECK(cvl_quick_slots_on_pickup(&qs, 0x07) == 0);
    CVL_CHECK(cvl_quick_slots_on_pickup(&qs, 0x07) == -1);
    CVL_CHECK(cvl_quick_slots_on_pickup(&qs, 0x08) == 1);
    CVL_CHECK(cvl_quick_slots_on_pickup(&qs, 0x14) == 2);
    CVL_CHECK(cvl_quick_slots_on_pickup(&qs, 0x15) == 3);
    CVL_CHECK(cvl_quick_slots_on_pickup(&qs, 0x0B) == -1);

    /* reconcile clears depleted items while preserving owned slots */
    bool owned[64];
    memset(owned, 0, sizeof(owned));
    owned[0x08] = true;
    owned[0x15] = true;
    CVL_CHECK(cvl_quick_slots_reconcile(&qs, mock_owned_cb, owned) == true);
    CVL_CHECK(qs.item_id[0] == CVL_QUICK_SLOT_EMPTY);
    CVL_CHECK(qs.item_id[1] == 0x08);
    CVL_CHECK(qs.item_id[2] == CVL_QUICK_SLOT_EMPTY);
    CVL_CHECK(qs.item_id[3] == 0x15);
    CVL_CHECK(cvl_quick_slots_reconcile(&qs, mock_owned_cb, owned) == false);

    /* serialize / parse round-trip + malformed/duplicate defense */
    char buf[128];
    cvl_quick_slots_serialize(&qs, buf, sizeof(buf));
    CvlQuickSlots parsed;
    cvl_quick_slots_parse(&parsed, buf);
    for (int i = 0; i < CVL_QUICK_SLOT_COUNT; ++i) {
        CVL_CHECK(parsed.item_id[i] == qs.item_id[i]);
    }
    cvl_quick_slots_parse(&parsed, "quick_slots=7, 7, 99, 21\n");
    CVL_CHECK(parsed.item_id[0] == 0x07);
    CVL_CHECK(parsed.item_id[1] == CVL_QUICK_SLOT_EMPTY);
    CVL_CHECK(parsed.item_id[2] == CVL_QUICK_SLOT_EMPTY);
    CVL_CHECK(parsed.item_id[3] == 0x15);
    cvl_quick_slots_parse(&parsed, "garbage");
    CVL_CHECK(cvl_quick_slots_count(&parsed) == 0);
}

static void write_test_u16(uint8_t *rdram, uint32_t va, uint16_t val) {
    memcpy(&rdram[(va - 0x80000000u) ^ 2u], &val, sizeof(val));
}

static void write_test_u32(uint8_t *rdram, uint32_t va, uint32_t val) {
    memcpy(&rdram[va - 0x80000000u], &val, sizeof(val));
}

static void test_boss_bar_live_ai_invuln_and_names(void) {
    static uint8_t fake_rdram[0x00800000u];
    memset(fake_rdram, 0, sizeof(fake_rdram));

    const uint32_t boss_atari = CVL_ATARI_TABLE_START;
    const uint32_t boss_hp_ptr = boss_atari + 0x08u;
    const uint32_t minion_atari = CVL_ATARI_TABLE_START + CVL_ATARI_ENTRY_STRIDE;
    const uint32_t poll_va = 0x80100100u;

    /* Make boss collider active & vulnerable */
    write_test_u16(fake_rdram, boss_atari + 0x00u, 0x3260u);
    write_test_u16(fake_rdram, boss_atari + 0x0Au, 0x0200u);
    /* Make minion collider active & vulnerable */
    write_test_u16(fake_rdram, minion_atari + 0x00u, 0x3260u);
    write_test_u16(fake_rdram, minion_atari + 0x0Au, 0x0200u);

    /* 1. Live U32 mask invuln stays invincible even after 10 TickAiInvulnAge ticks */
    CvlBossBarFadeState st;
    CvlBossBarFade_Reset(&st);
    write_test_u32(fake_rdram, poll_va, 0x60000000u);
    CvlBossBarFade_ReportAiInvulnLive(&st, boss_atari, poll_va, 0x60040000u, CVL_AI_INVULN_U32_MASK_NONZERO, true);
    for (int i = 0; i < 10; ++i) {
        CvlBossBarFade_TickAiInvulnAge(&st);
    }
    CVL_CHECK(!CvlBossBarFade_IsBossVulnerable(&st, fake_rdram, boss_hp_ptr));
    write_test_u32(fake_rdram, poll_va, 0x00000000u);
    CVL_CHECK(CvlBossBarFade_IsBossVulnerable(&st, fake_rdram, boss_hp_ptr));

    /* 1b. Live U16 < val (big-endian tlb_268 phase < 3) */
    CvlBossBarFade_Reset(&st);
    write_test_u16(fake_rdram, poll_va + 0x4u, 2u);
    CvlBossBarFade_ReportAiInvulnLive(&st, boss_atari, poll_va + 0x4u, 3u, CVL_AI_INVULN_U16_LT_VAL, true);
    for (int i = 0; i < 6; ++i) {
        CvlBossBarFade_TickAiInvulnAge(&st);
    }
    CVL_CHECK(!CvlBossBarFade_IsBossVulnerable(&st, fake_rdram, boss_hp_ptr));
    write_test_u16(fake_rdram, poll_va + 0x4u, 3u);
    CVL_CHECK(CvlBossBarFade_IsBossVulnerable(&st, fake_rdram, boss_hp_ptr));

    /* 2. Non-atari boss isolation: when resolved_boss_atari_va is disabled while minion is active,
     *    boss MUST report invincible (not fooled by minion!) */
    CvlBossBarFade_Reset(&st);
    CvlBossBarFade_SetBossTarget(&st, 0u, boss_atari, 0xD8u, 0);
    write_test_u16(fake_rdram, boss_atari + 0x00u, 0x0000u);
    CVL_CHECK(!CvlBossBarFade_IsBossVulnerable(&st, fake_rdram, 0x800F9758u));
    write_test_u16(fake_rdram, boss_atari + 0x00u, 0x3260u);
    CVL_CHECK(CvlBossBarFade_IsBossVulnerable(&st, fake_rdram, 0x800F9758u));

    /* 2b. Regression guard: object flags live at +0x02 (not +0x00, which holds object ID) */
    const uint32_t boss_obj = 0x80100400u;
    CvlBossBarFade_Reset(&st);
    CvlBossBarFade_SetBossTarget(&st, boss_obj, boss_atari, 0xB2u, 0);
    write_test_u16(fake_rdram, boss_obj + 0x00u, 0x20B2u); /* ID has NO 0x1000 bit */
    write_test_u16(fake_rdram, boss_obj + 0x02u, 0x1000u); /* Active/visible flag at +0x02 */
    CVL_CHECK(CvlBossBarFade_IsBossVulnerable(&st, fake_rdram, boss_hp_ptr));
    write_test_u16(fake_rdram, boss_obj + 0x02u, 0x0000u);
    CVL_CHECK(!CvlBossBarFade_IsBossVulnerable(&st, fake_rdram, boss_hp_ptr));

    /* 3. Boss name lookup */
    char name[64];
    CvlBossBarFade_ResolveBossName(0xB2u, 0, name, sizeof(name));
    CVL_CHECK(strcmp(name, "Count Dracula") == 0);
    CvlBossBarFade_ResolveBossName(0xD8u, 0, name, sizeof(name));
    CVL_CHECK(strcmp(name, "Sea Serpent") == 0);
    CvlBossBarFade_ResolveBossName(0xE9u, 0, name, sizeof(name));
    CVL_CHECK(strcmp(name, "Giant Skeleton") == 0);
    CvlBossBarFade_ResolveBossName(0xEFu, 0, name, sizeof(name));
    CVL_CHECK(strcmp(name, "White Dragon") == 0);
    CVL_CHECK(CvlBossBarFade_IsBossOid(0xB2u));
    CVL_CHECK(CvlBossBarFade_IsBossOid(0xEFu));
    CVL_CHECK(!CvlBossBarFade_IsBossOid(0x18Au));
}

static void test_first_person_settings_roundtrip(void) {
    const char *tmp_path = "test_cvl_settings_tmp.json";
    CvlPortSettings out_s, in_s;
    port_settings_default(&out_s);
    CVL_CHECK(out_s.video.first_person == false);
    CVL_CHECK(fabsf(out_s.video.fov - 100.0f) < 0.01f);

    out_s.video.first_person = true;
    CVL_CHECK(port_settings_save(tmp_path, &out_s));
    CVL_CHECK(port_settings_load(tmp_path, &in_s));
    CVL_CHECK(in_s.video.first_person == true);

    out_s.video.first_person = false;
    CVL_CHECK(port_settings_save(tmp_path, &out_s));
    CVL_CHECK(port_settings_load(tmp_path, &in_s));
    CVL_CHECK(in_s.video.first_person == false);
    remove(tmp_path);
}

static void test_enemy_persistence(void) {
    CvlEnemyPersistenceState st;
    CvlEnemyPersistence_Init(&st);
    CVL_CHECK(!st.initialized);
    CVL_CHECK(st.killed_count == 0u);

    /* Kind filter: regular enemies tracked; pickups, doors, and bosses excluded */
    CVL_CHECK(CvlEnemyPersistence_IsTrackableEnemyKind(0x00A9));
    CVL_CHECK(CvlEnemyPersistence_IsTrackableEnemyKind(0x00AB));
    CVL_CHECK(!CvlEnemyPersistence_IsTrackableEnemyKind(0x00B2)); /* Dracula boss */
    CVL_CHECK(!CvlEnemyPersistence_IsTrackableEnemyKind(0x00E9)); /* Giant Skeleton boss */
    CVL_CHECK(!CvlEnemyPersistence_IsTrackableEnemyKind(0x00EF)); /* White Dragon boss */
    CVL_CHECK(!CvlEnemyPersistence_IsTrackableEnemyKind(0x0115)); /* Pickup sprite */
    CVL_CHECK(!CvlEnemyPersistence_IsTrackableEnemyKind(0x0050)); /* Non-enemy */
    CVL_CHECK(!CvlEnemyPersistence_IsTrackableEnemyKind(0x01B3)); /* Stage prop/door */

    /* Record kill + dedup */
    CvlEnemyPersistence_RecordKill(&st, 3, 0x80201000u);
    CvlEnemyPersistence_RecordKill(&st, 3, 0x80201000u);
    CvlEnemyPersistence_RecordKill(&st, 3, 0x80201020u);
    CVL_CHECK(st.killed_count == 2u);
    CVL_CHECK(CvlEnemyPersistence_IsKilled(&st, 3, 0x80201000u));
    CVL_CHECK(CvlEnemyPersistence_IsKilled(&st, 3, 0x80201020u));
    CVL_CHECK(!CvlEnemyPersistence_IsKilled(&st, 4, 0x80201000u));

    /* Same-stage death reload preserves killed entries once */
    CvlEnemyPersistence_MarkPlayerDeath(&st);
    CVL_CHECK(CvlEnemyPersistence_OnStageReset(&st, 3));
    CVL_CHECK(CvlEnemyPersistence_IsKilled(&st, 3, 0x80201000u));
    CVL_CHECK(CvlEnemyPersistence_IsKilled(&st, 3, 0x80201020u));

    /* Subsequent non-death reset clears killed entries */
    CVL_CHECK(!CvlEnemyPersistence_OnStageReset(&st, 3));
    CVL_CHECK(st.killed_count == 0u);
    CVL_CHECK(!CvlEnemyPersistence_IsKilled(&st, 3, 0x80201000u));

    /* Stage change clears even if death was armed */
    CvlEnemyPersistence_RecordKill(&st, 3, 0x80201040u);
    CvlEnemyPersistence_MarkPlayerDeath(&st);
    CVL_CHECK(!CvlEnemyPersistence_OnStageReset(&st, 7));
    CVL_CHECK(st.killed_count == 0u);
    CVL_CHECK(!CvlEnemyPersistence_IsKilled(&st, 3, 0x80201040u));

    /* Explicit clear resets everything */
    CvlEnemyPersistence_RecordKill(&st, 7, 0x80202000u);
    CvlEnemyPersistence_Clear(&st);
    CVL_CHECK(!st.initialized);
    CVL_CHECK(st.killed_count == 0u);
}

static void test_throwables_and_gem_healing(void) {
    /* Cooldown durations = 2x vanilla gem cost (with Holy Water explicitly 8s) */
    CVL_CHECK(fabsf(cvl_throwable_cooldown_sec(CVL_SUBWEAPON_KNIFE) - 2.0f) < 1e-4f);
    CVL_CHECK(fabsf(cvl_throwable_cooldown_sec(CVL_SUBWEAPON_AXE) - 4.0f) < 1e-4f);
    CVL_CHECK(fabsf(cvl_throwable_cooldown_sec(CVL_SUBWEAPON_HOLY_WATER) - 8.0f) < 1e-4f);
    CVL_CHECK(fabsf(cvl_throwable_cooldown_sec(CVL_SUBWEAPON_CROSS) - 10.0f) < 1e-4f);
    CVL_CHECK(fabsf(cvl_throwable_cooldown_sec(CVL_SUBWEAPON_NONE) - 0.0f) < 1e-4f);

    /* Gem heal scaling: small red jewel = 1/4 max HP, largest = full heal */
    CVL_CHECK(cvl_gem_heal_amount(0x02) == 2500);
    CVL_CHECK(cvl_gem_heal_amount(0x04) == 5000);
    CVL_CHECK(cvl_gem_heal_amount(0x05) == 7500);
    CVL_CHECK(cvl_gem_heal_amount(0x03) == 10000);
    CVL_CHECK(cvl_gem_heal_amount(0x06) == 10000);
    CVL_CHECK(cvl_gem_heal_amount(0x07) == 0);

    CvlThrowableState st;
    cvl_throwables_init(&st);
    CVL_CHECK(cvl_throwables_unlocked_count(&st) == 0);
    CVL_CHECK(!cvl_throwables_is_unlocked(&st, CVL_SUBWEAPON_AXE));
    CVL_CHECK(cvl_throwables_unlock(&st, CVL_SUBWEAPON_AXE));
    CVL_CHECK(!cvl_throwables_unlock(&st, CVL_SUBWEAPON_AXE)); /* already unlocked */
    CVL_CHECK(cvl_throwables_is_unlocked(&st, CVL_SUBWEAPON_AXE));
    CVL_CHECK(cvl_throwables_unlock(&st, CVL_SUBWEAPON_KNIFE));
    CVL_CHECK(cvl_throwables_unlocked_count(&st) == 2);

    /* Serialization round-trip */
    char buf[64];
    cvl_throwables_serialize(&st, buf, sizeof(buf));
    CvlThrowableState loaded;
    cvl_throwables_init(&loaded);
    cvl_throwables_parse(&loaded, buf);
    CVL_CHECK(cvl_throwables_is_unlocked(&loaded, CVL_SUBWEAPON_AXE));
    CVL_CHECK(cvl_throwables_is_unlocked(&loaded, CVL_SUBWEAPON_KNIFE));
    CVL_CHECK(!cvl_throwables_is_unlocked(&loaded, CVL_SUBWEAPON_CROSS));

    /* Cooldown gating, burst grace, pause freeze, and bottom-up fill fraction */
    CVL_CHECK(fabsf(cvl_throwables_fill_fraction(&st) - 1.0f) < 1e-4f);
    CVL_CHECK(cvl_throwables_try_throw(&st, CVL_SUBWEAPON_AXE, false));
    CVL_CHECK(fabsf(st.cooldown_rem - 4.0f) < 1e-4f);
    CVL_CHECK(fabsf(cvl_throwables_fill_fraction(&st) - 0.0f) < 1e-4f);
    /* Second fresh throw blocked while on cooldown */
    CVL_CHECK(!cvl_throwables_try_throw(&st, CVL_SUBWEAPON_AXE, false));
    /* Burst follow-up allowed within grace window */
    CVL_CHECK(cvl_throwables_try_throw(&st, CVL_SUBWEAPON_AXE, true));
    /* Pause freezes cooldown */
    cvl_throwables_tick(&st, 2.0f, true);
    CVL_CHECK(fabsf(st.cooldown_rem - 4.0f) < 1e-4f);
    /* Half cooldown -> 0.50 fill fraction */
    cvl_throwables_tick(&st, 2.0f, false);
    CVL_CHECK(fabsf(cvl_throwables_fill_fraction(&st) - 0.5f) < 1e-3f);
    /* Burst grace expired after 2.0s */
    CVL_CHECK(!cvl_throwables_try_throw(&st, CVL_SUBWEAPON_AXE, true));
    /* Finish cooldown -> full ready + flash */
    cvl_throwables_tick(&st, 2.5f, false);
    CVL_CHECK(st.cooldown_rem == 0.0f);
    CVL_CHECK(st.ready_flash > 0.0f);
    CVL_CHECK(fabsf(cvl_throwables_fill_fraction(&st) - 1.0f) < 1e-4f);
    CVL_CHECK(cvl_throwables_try_throw(&st, CVL_SUBWEAPON_KNIFE, false));
    CVL_CHECK(fabsf(st.cooldown_rem - 2.0f) < 1e-4f);
    cvl_throwables_reset_cooldown(&st);
    CVL_CHECK(st.cooldown_rem == 0.0f);
}

int main(void) {
    test_profile_parsing();
    test_retro_mapping_and_swaps();
    test_deadzone_and_sensitivity();
    test_custom_bindings();
    test_menu_mouse_projection_and_suppression();
    test_modern_twin_stick_cvl_mapping();
    test_twin_stick_camera_curve_and_acceleration();
    test_capture_gate_and_intro_key_filter();
    test_combo_pak_probe_and_rumble_stop();
    test_click_through_suppression_latch();
    test_mkb_action_adventure_layout_and_rebinds();
    test_dark_souls_slide_sprint_state_machine();
    test_smart_control_filter();
    test_guided_air_control();
    test_boss_bar_invincible_fade();
    test_boss_bar_live_ai_invuln_and_names();
    test_quick_slots_state_machine();
    test_hazard_surface_safety();
    test_hazard_death_classification_and_penalty();
    test_hazard_safe_spot_tracking_and_selection();
    test_hazard_idle_state_stack_reset();
    test_hazard_staged_sequence();
    test_first_person_settings_roundtrip();
    test_enemy_persistence();
    test_throwables_and_gem_healing();
    printf("[test_controls] All CVL control mapping unit tests passed.\n");
    return 0;
}
