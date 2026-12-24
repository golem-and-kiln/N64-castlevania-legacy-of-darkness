#ifndef DOORS_AND_GATES_ETA_H
#define DOORS_AND_GATES_ETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*DoorActionFn)(void *);
typedef void (*DoorWarpTransitionFn)(void *, void *);

/* Stage overlay IDs handled by door effect setup (neutral IDs until mapped to stage names) */
typedef enum DoorStageOverlayId {
    DOOR_STAGE_OVERLAY_0X1E = 0x1E,
    DOOR_STAGE_OVERLAY_0X20 = 0x20,
    DOOR_STAGE_OVERLAY_0X23 = 0x23
} DoorStageOverlayId;

/* Low-nibble mode values selecting door effect state dispatch tables */
typedef enum DoorEffectMode {
    DOOR_EFFECT_MODE_0 = 0,
    DOOR_EFFECT_MODE_1 = 1,
    DOOR_EFFECT_MODE_2 = 2,
    DOOR_EFFECT_MODE_3 = 3,
    DOOR_EFFECT_MODE_4 = 4
} DoorEffectMode;

/* Packed two-byte state stack entry in door/gate objects */
typedef struct DoorsAndGatesDoorStateSlot {
    u8 counter;
    u8 state;
} DoorsAndGatesDoorStateSlot;

/* Stage warp entry referenced by warp trigger objects */
typedef struct DoorWarpEntry {
    u16 mode;
    u8 target_stage;
    u8 target_entrance;
    u8 fade_index;
    u8 pad_05[3];
} DoorWarpEntry;

/* Fade and screen transition descriptor (8 bytes) */
typedef struct DoorWarpFadeDesc {
    u16 fade_in_time;
    u16 fade_out_time;
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 pad_07;
} DoorWarpFadeDesc;

/* Spawn placement and variant parameters attached at object offset 0x70 */
typedef struct DoorsAndGatesDoorSpawnParams {
    u32 pad_00;
    Vec3f pos;
    s16 pad_10;
    s16 pad_12;
    u16 rot_x;
    u16 rot_y;
    u16 variant;
} DoorsAndGatesDoorSpawnParams;

/* Door owner sub-block used to set transition active flag */
typedef struct DoorOwnerSub {
    u8 pad_00[0x3C];
    s16 active_flag;
} DoorOwnerSub;

typedef struct DoorOwnerBlock {
    u8 pad_00[0x60];
    DoorOwnerSub *sub_60;
} DoorOwnerBlock;

/* Door/gate stage warp trigger object */
typedef struct DoorWarpObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    DoorsAndGatesDoorStateSlot states[3];
    s16 state_depth;
    DoorActionFn callback;
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    void *work_param;
    s16 state_index;
    s16 timer;
    void *figure;
    s32 pad_30;
    DoorWarpEntry *warp_entry;
    u8 pad_38[8];
    u32 trigger_flags;
    u8 pad_44[0x2C];
    DoorsAndGatesDoorSpawnParams *spawn_params;
} DoorWarpObject;

/* Preset configuration for door/gate effect emitters (12 bytes) */
typedef struct DoorEffectPreset {
    u32 model_id;
    f32 travel_dist;
    u8 wait_frames;
    u8 phase_mod;
    u16 flags;
} DoorEffectPreset;

/* Visual effect configuration entry (16 bytes) */
typedef struct DoorVfxPreset {
    s16 scale_x;
    s16 scale_y;
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u16 param_0A;
    u16 param_0C;
    u16 param_0E;
} DoorVfxPreset;

/* Visual effect instance attached to a door effect object */
typedef struct DoorVfxNode {
    u16 flags_00;
    u16 kind;
    u16 pad_04;
    u16 active_flags;
    u16 pad_08;
    u16 mode_flags;
    u8 pad_0C[0x42];
    u16 param_4E;
    u16 param_50;
    u16 param_52;
    Vec3f offset;
    f32 scale_x;
    f32 scale_y;
} DoorVfxNode;

/* Scene model instance used by door/gate effects and tracked actors */
typedef struct DoorModelNode {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    u8 pad_08[0x10];
    s32 slot_18;
    u32 pad_1C;
    s32 slot_24;
    u8 pad_28[0x14];
    u32 model_id;
    s32 asset_bank;
    u8 pad_44[0x0C];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[0x12];
    void *collision_handle;
} DoorModelNode;

/* Player velocity/motion parameters used for predictive tracking */
typedef struct DoorPlayerParams {
    u8 pad_00[0x2C];
    f32 speed_x;
    u32 pad_30;
    f32 speed_z;
} DoorPlayerParams;

/* Camera direction work block */
typedef struct DoorCameraDir {
    u8 pad_00[0x30];
    f32 dir_z;
} DoorCameraDir;

/* Door/gate effect controller object */
typedef struct DoorEffectObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    DoorsAndGatesDoorStateSlot states[3];
    s16 state_depth;
    DoorActionFn callback;
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    DoorModelNode *model;
    s16 state_index;
    s16 timer;
    void *figure;
    s32 pad_30;
    DoorActionFn saved_callback;
    DoorVfxNode *vfx;
    const DoorEffectPreset *preset;
    u32 pad_40;
    u16 action_flags;
    s16 step_timer;
    f32 dist_to_player;
    Vec3f target_pos;
    u8 pad_58[0x18];
    DoorsAndGatesDoorSpawnParams *spawn_params;
} DoorEffectObject;

STATIC_ASSERT(sizeof(DoorsAndGatesDoorStateSlot) == 2, "DoorStateSlot must be 2 bytes");
STATIC_ASSERT(sizeof(DoorWarpFadeDesc) == 8, "DoorWarpFadeDesc must be 8 bytes");
STATIC_ASSERT(sizeof(DoorEffectPreset) == 12, "DoorEffectPreset must be 12 bytes");
STATIC_ASSERT(sizeof(DoorVfxPreset) == 16, "DoorVfxPreset must be 16 bytes");
STATIC_ASSERT(sizeof(DoorPlayerParams) == 0x38, "DoorPlayerParams must be 0x38 bytes");
STATIC_ASSERT(sizeof(DoorCameraDir) == 0x34, "DoorCameraDir must be 0x34 bytes");

#endif /* DOORS_AND_GATES_ETA_H */
