#ifndef GFX_RENDER_PIPELINE_DELTA_H
#define GFX_RENDER_PIPELINE_DELTA_H

#include "common.h"
#include "types/cvl_math.h"

/* Figure / actor node referenced by render lock-on and camera delta pipeline */
typedef struct RenderFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    struct RenderFigure *parent;
    u8 pad_0C[0x0C];
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 color_a;
    u8 pad_1C[0x08];
    struct RenderFigure *root_owner;
    u8 pad_28[0x0C];
    void *model_info;
    u8 pad_38[0x18];
    Vec3f pos;
    u8 pad_5C[0x0C];
    Vec3f scale;
} RenderFigure;

/* Model info header validated during target scanning */
typedef struct RenderModelInfo {
    u32 header_flags;
    void *geom_ptr;
} RenderModelInfo;

/* Bone hit result returned by VFX target resolver */
typedef struct RenderBoneHitInfo {
    u8 pad_00[0x24];
    f32 radius;
    u8 pad_28[0x04];
    RenderFigure *node;
    u8 pad_30[0x30];
    f32 alt_radius;
    u8 pad_64[0x04];
    RenderFigure *alt_node;
} RenderBoneHitInfo;

/* Generic object callback node used by delta helper leaves */
typedef struct RenderCallbackNode {
    u8 pad_00[0x10];
    void (*callback)(void *);
    u8 pad_14[0x08];
    void *param_1C;
    u8 pad_20[0x04];
    RenderFigure *figure;
} RenderCallbackNode;

/* Angular and distance bounds for a lock-on target channel (0x0C bytes) */
typedef struct RenderTargetRange {
    s16 max_yaw;
    s16 min_yaw;
    s16 max_pitch;
    s16 min_pitch;
    f32 max_dist;
} RenderTargetRange;

/* Table pointed to by gWorkMem_0166 holding lock-on range presets */
typedef struct RenderTargetTable {
    u8 header[0x24];
    RenderTargetRange ranges[8];
} RenderTargetTable;

/* Lock-on candidate / active selection state (0x24 bytes) */
typedef struct RenderTargetLock {
    u32 flags;
    RenderFigure *primary_target;
    RenderFigure *secondary_target;
    u32 sub_id;
    Vec3f pos;
    f32 distance;
    s16 yaw;
    s16 pitch;
} RenderTargetLock;

/* Extended active lock slot at gWorkMem_0168 (0x30 bytes) */
typedef struct RenderLockSlot {
    RenderTargetLock base;
    u32 reserved_24;
    f32 alpha;
    s16 blend_timer;
    s16 blend_duration;
} RenderLockSlot;

/* Per-channel lock-on tracking block inside player state (0x50 bytes) */
typedef struct RenderTargetChannel {
    u32 flags;
    Vec3f origin;
    Vec3f dir;
    RenderTargetRange *range;
    RenderLockSlot lock;
} RenderTargetChannel;

/* Player target tracking state referenced via gGameState.state_field_2968 */
typedef struct RenderPlayerState {
    u8 pad_000[0x134];
    RenderTargetChannel channels[4];
    f32 height_offset;
    u8 pad_278[0x08];
    f32 back_offset;
} RenderPlayerState;

/* Camera yaw descriptor pointed to by gWorkMem_0460 */
typedef struct RenderCameraState {
    u8 pad_00[0x5E];
    s16 yaw_offset;
} RenderCameraState;

/* Registry entry in gLookupRecordCount table (0x1C bytes) */
typedef struct RenderLockEntry {
    u32 flags;
    u32 part_mask;
    u8 pad_08[0x10];
    RenderFigure *target;
} RenderLockEntry;

/* Lock-on target registry located at gLookupRecordCount */
typedef struct RenderTargetRegistry {
    s32 count;
    RenderLockEntry entries[1];
} RenderTargetRegistry;

/* Overlay view of CvlGameState pointer slots at 0x2960 and 0x2968 */
typedef struct RenderGameStateView {
    u8 pad_0000[0x287E];
    s16 lock_preset_index;
    u8 pad_2880[0xE0];
    RenderFigure *focus_figure;
    u32 pad_2964;
    RenderPlayerState *player_state;
    u8 pad_296C[0x1CC];
    s16 special_mode;
} RenderGameStateView;

#endif /* GFX_RENDER_PIPELINE_DELTA_H */
