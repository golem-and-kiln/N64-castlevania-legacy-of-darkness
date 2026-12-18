#ifndef GFX_DISPLAY_LIST_AND_MODEL_CORE_H
#define GFX_DISPLAY_LIST_AND_MODEL_CORE_H

#include "types/cvl_structs.h"

/* Callback function pointer types passed into math interpolation helpers. */
typedef s32 (*GfxModelStepCallbackFn)(void *ctx);
typedef s32 (*GfxModelLeafCallbackFn)(void *ctx, s32 param);

/* Button remapping modes used by GfxModel_Math_0012. */
typedef enum GfxModelButtonRemapMode {
    GFX_MODEL_REMAP_MODE_0 = 0, /* keep original bitmask */
    GFX_MODEL_REMAP_MODE_1 = 1, /* swap bits 0x0008 and 0x2000 */
    GFX_MODEL_REMAP_MODE_2 = 2  /* apply alternate 9-bit button mapping */
} GfxModelButtonRemapMode;

/* Slot within a 64-byte model animation channel record. */
typedef struct GfxModelAnimSlot {
    u8 slot_flags;
    u8 pad_01[7];
    s32 param_a;
    void *param_b;
    u32 reserved_10;
    void *anim_source;
    s32 anim_id;
} GfxModelAnimSlot;

/* 64-byte animation channel descriptor containing two alternating slots. */
typedef struct GfxModelAnimChannel {
    u8 flags;
    u8 pad_01[7];
    GfxModelAnimSlot slots[2];
} GfxModelAnimChannel;

/* Character asset table entry loaded via PI DMA. */
typedef struct GfxModelAssetLoadEntry {
    u32 descriptor;
    u32 rom_offset;
} GfxModelAssetLoadEntry;

/* Hierarchical bone/transform node used by model interpolation and IK. */
typedef struct GfxModelBoneNode {
    u8 pad_00[0x10];
    struct GfxModelBoneNode *child;
    struct GfxModelBoneNode *parent;
    u8 pad_18[0x12];
    s16 state_mode;
    u8 pad_2C[4];
    void *matrix_ptr;
    void *extra_ptr;
    u8 pad_38[0x24];
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    u8 pad_62[0x16];
    u8 matrix_primary[0x30];
    u8 matrix_secondary[0x30];
} GfxModelBoneNode;

/* Dual-slot attachment lookup container used by model slot queries. */
typedef struct GfxModelSlotPair {
    u8 pad_00[0x60];
    GfxModelBoneNode *primary_slot;
    GfxModelBoneNode *secondary_slot;
} GfxModelSlotPair;

/* Extended actor workspace data linked from actor->extra. */
typedef struct GfxModelActorExtra {
    u32 flags;
    u32 reserved_04;
    u8 pad_08[0x14];
    Vec3f pos;
    u8 pad_28[0x0C];
    f32 vel_x;
    f32 reserved_38;
    f32 vel_z;
    u8 pad_40[0x18];
    u8 track_state[0x92];
    s16 track_result;
    s16 env_timer;
    u8 pad_EE[0x18E];
    f32 height;
    u8 pad_280[0x0C];
    f32 speed_tier0;
    u32 reserved_290;
    f32 speed_tier1;
    u32 reserved_298;
    f32 speed_tier2;
    u32 reserved_2A0;
    f32 speed_tier3;
} GfxModelActorExtra;

/* Actor node layout with typed bone and extended workspace pointers. */
typedef struct GfxModelActor {
    u8 pad_00[0x24];
    GfxModelBoneNode *bone_ref;
    u8 pad_28[0x0C];
    GfxModelActorExtra *extra;
} GfxModelActor;

/* Target node owning primary/secondary transform buffers. */
typedef struct GfxModelTargetNode {
    u16 kind_id;
    u16 flags;
    u8 pad_04[0x4C];
    u8 primary_buf[0x58];
    u8 secondary_buf[0x58];
} GfxModelTargetNode;

/* Transform resolution node referencing an owner or secondary target. */
typedef struct GfxModelTransformNode {
    u32 flags;
    GfxModelTargetNode *owner;
    GfxModelTargetNode *secondary;
    s32 cached_data;
    u8 matrix_buf[0x40];
} GfxModelTransformNode;

/* Player input and movement vector work block. */
typedef struct GfxModelInputState {
    u8 pad_00[6];
    u16 buttons_pressed;
    u16 buttons_held;
    u8 pad_0A[0x22];
    f32 move_x;
    f32 move_z;
    f32 stick_mag;
    u8 pad_38[0x10];
    f32 raw_stick_x;
    f32 raw_stick_z;
} GfxModelInputState;

/* Camera work block providing yaw and reference vector. */
typedef struct GfxModelCameraState {
    u8 pad_00[0x5E];
    s16 yaw;
    u8 pad_60[8];
    Vec3f reference_pos;
} GfxModelCameraState;

/* 14-byte raw controller record stored in game state. */
typedef struct GfxModelPadRecord {
    u16 header;
    u16 buttons_held;
    u16 buttons_pressed;
    s16 stick_x;
    s16 stick_y;
    u16 reserved_0A;
    u16 reserved_0C;
} GfxModelPadRecord;

STATIC_ASSERT(sizeof(GfxModelPadRecord) == 0xE, "GfxModelPadRecord must be 14 bytes");

/* Player body state holding world position at offset 0x50. */
typedef struct GfxModelPlayerBody {
    u8 pad_00[0x50];
    Vec3f pos;
} GfxModelPlayerBody;

/* Player action descriptor pair. */
typedef struct GfxModelPlayerAction {
    s32 sub_id;
    s32 action_id;
} GfxModelPlayerAction;

/* Player actor wrapper referencing action descriptor at offset 0x34. */
typedef struct GfxModelPlayerActor {
    u8 pad_00[0x34];
    GfxModelPlayerAction *action;
} GfxModelPlayerActor;

/* Subset view of global game state for model, input, and trail updates. */
typedef struct GfxModelGameState {
    u8 pad_0000[8];
    f32 frame_scale;
    u8 pad_000C[0x528];
    GfxModelPadRecord pad_records[4];
    u8 pad_056C[4];
    s32 asset_handles[0x8BF];
    s16 button_remap_mode;
    u8 pad_286E[6];
    s16 char_overlay_index;
    u8 pad_2876[0x4E];
    u32 env_flags;
    s16 env_timer;
    u8 pad_28CA[0x92];
    GfxModelTargetNode *player_flags_node;
    GfxModelPlayerBody *player_body;
    u32 *player_state_flags;
    u8 pad_2968[8];
    s16 trail_count;
    s16 trail_write_idx;
    Vec3f trail_positions[30];
    u8 pad_2ADC[8];
    s16 lock_input_flag;
    s16 invert_stick_timer;
    u8 pad_2AEA[0x6E];
    s32 env_tier_index;
    u8 pad_2B5C[0x10];
    GfxModelPlayerActor *player_actor;
} GfxModelGameState;

#endif /* GFX_DISPLAY_LIST_AND_MODEL_CORE_H */
