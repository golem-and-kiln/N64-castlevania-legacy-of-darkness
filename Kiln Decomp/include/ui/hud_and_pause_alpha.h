#ifndef UI_HUD_AND_PAUSE_ALPHA_H
#define UI_HUD_AND_PAUSE_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* Keyframe segment describing interpolated position, yaw, and frame span */
typedef struct HudMotionSegment {
    u8 mode;
    u8 pad_01[3];
    s16 start_x;
    s16 start_y;
    s16 start_z;
    s16 end_x;
    s16 end_y;
    s16 end_z;
    s16 param;
    s16 start_frame;
    s16 end_frame;
} HudMotionSegment;

/* Persistent interpolation state computed at segment start */
typedef struct HudMotionState {
    f32 base_x;
    f32 delta_y;
    f32 base_z;
    f32 duration;
    f32 step_x;
    f32 step_y;
    f32 step_z;
} HudMotionState;

/* Tag descriptor attached to a motion target node */
typedef struct HudMotionTag {
    u8 pad_00[0x18];
    u16 id;
} HudMotionTag;

/* Transform target node manipulated by HUD motion helpers */
typedef struct HudMotionTarget {
    s16 kind_id;
    u8 pad_02[0x12];
    struct HudMotionTarget *parent;
    u8 pad_18[0x38];
    Vec3f pos;
    s16 rot_x;
    s16 yaw;
    u8 pad_60[4];
    s32 active_id;
    u8 pad_68[8];
    HudMotionTag *tag;
} HudMotionTarget;

/* Animation frame slot inside timeline object */
typedef struct HudAnimSlot {
    u8 pad_00[0x32];
    u16 anim_frame;
} HudAnimSlot;

/* Holder for active animation frame slot */
typedef struct HudAnimHolder {
    u8 pad_00[0x34];
    HudAnimSlot *slot;
} HudAnimHolder;

/* Draw-flag controller attached to a timeline object */
typedef struct HudDrawFlags {
    u8 pad_00[0x58];
    u32 draw_flags;
} HudDrawFlags;

/* Timeline controller object with frame counter and sub-controllers */
typedef struct HudTimelineObj {
    u8 pad_00[0x3C];
    HudAnimHolder *anim_holder;
    HudDrawFlags *draw_ctrl;
    u8 pad_44[0x24];
    u16 frame;
} HudTimelineObj;

/* Smoothed camera follow state */
typedef struct HudCameraFollow {
    Vec3f *target_pos;
    Vec3s *target_rot;
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
} HudCameraFollow;

/* Camera view struct with eye position at offset 0x68 */
typedef struct HudCameraView {
    u8 pad_00[0x68];
    Vec3f eye;
} HudCameraView;

/* Viewport and transition fields inside gGameState */
typedef struct HudViewportState {
    u8 pad_00[0x34];
    s16 layout_mode;
    u8 pad_36[0x1C];
    s16 screen_x;
    s16 pad_54;
    s16 screen_w;
    s16 pad_58;
    s16 delta_x;
    s16 pad_5C;
    s16 delta_w;
    u8 pad_60[6];
    s16 transition_a;
    s16 transition_b;
    s16 transition_c;
} HudViewportState;

/* Stack result buffer populated by GfxRender_Math_0090 */
typedef struct HudSurfaceProbe {
    u32 flags;
    s16 *primary_surface;
    u32 pad_08;
    f32 primary_height;
    u8 pad_10[0x54];
    s16 *secondary_surface;
    u32 pad_68;
    f32 secondary_height;
    u8 pad_70[0x118];
} HudSurfaceProbe;

STATIC_ASSERT(sizeof(HudMotionSegment) == 0x16, "HudMotionSegment size");
STATIC_ASSERT(sizeof(HudMotionState) == 0x1C, "HudMotionState size");
STATIC_ASSERT(sizeof(HudCameraView) == 0x74, "HudCameraView size");
STATIC_ASSERT(sizeof(HudViewportState) == 0x6C, "HudViewportState size");

#endif /* UI_HUD_AND_PAUSE_ALPHA_H */
