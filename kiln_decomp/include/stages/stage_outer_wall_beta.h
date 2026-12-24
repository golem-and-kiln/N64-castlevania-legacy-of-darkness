#ifndef STAGE_OUTER_WALL_BETA_H
#define STAGE_OUTER_WALL_BETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Hierarchical state-machine slot (counter + active state index) */
typedef struct StageOuterWallOuterWallStateSlot {
    u8 counter;
    u8 state;
} StageOuterWallOuterWallStateSlot;

/* Spawn placement descriptor for Outer Wall stage objects */
typedef struct OuterWallSpawnInfo {
    u32 flags;
    Vec3f pos;
} OuterWallSpawnInfo;

/* Overlay-local spawn table entry */
typedef struct OuterWallSpawnEntry {
    Vec3f pos;
    u16 actor_id;
    u16 param;
    u32 reserved;
} OuterWallSpawnEntry;

/* Overlay-local barrier visual effect initialization descriptor */
typedef struct OuterWallEffectInit {
    u32 model_a;
    u32 model_b;
    u32 texture_offset;
    u32 reserved_0c;
    f32 uv_scale_a;
    f32 uv_scale_b;
    f32 uv_offset_a;
    f32 uv_offset_b;
    u32 mode_word;
    u32 reserved_24;
} OuterWallEffectInit;

/* Runtime scrolling/color effect descriptor */
typedef struct OuterWallEffectDesc {
    u8 pad_00[0x12];
    u8 shift_u;
    u8 shift_v;
    u8 pad_14[0x04];
    f32 scroll_u1;
    f32 scroll_u2;
    f32 scroll_v1;
    f32 scroll_v2;
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 mode;
    s16 alpha;
    s16 pad_2e;
} OuterWallEffectDesc;

/* Renderable scene figure node used by Outer Wall stage objects */
typedef struct StageOuterWallOuterWallFigure {
    u16 flags;
    u16 render_flags;
    u8 pad_04[0x14];
    u32 ambient_color;
    u8 pad_1c[0x08];
    u32 fog_color;
    u8 pad_28[0x10];
    s32 effect_handle;
    void *model_asset;
    s32 asset_table;
    u8 pad_44[0x0c];
    Vec3f pos;
    u8 pad_5c[0x10];
    f32 scale_y;
    u8 pad_70[0x04];
    void *material_data;
} StageOuterWallOuterWallFigure;

/* Trigger volume box linked to an Outer Wall barrier */
typedef struct OuterWallTriggerBox {
    u16 header_id;
    u16 box_flags;
    u16 pad_04;
    s16 damage_param;
    u8 pad_08[0x10];
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    f32 radius;
    f32 height;
    u32 pad_2c;
    struct OuterWallTriggerBox *next;
} OuterWallTriggerBox;

/* Trigger volume group managing barrier hitboxes */
typedef struct OuterWallTriggerGroup {
    u16 flags;
    u8 pad_02[0x08];
    u16 config_flags;
    u8 pad_0c[0x48];
    s32 hit_active;
    u8 pad_58[0x08];
    OuterWallTriggerBox *first_box;
} OuterWallTriggerGroup;

/* Linked actor node referenced by the barrier controller */
typedef struct OuterWallLinkedActor {
    u16 kind_id;
    u16 flags;
    u8 pad_04[0x20];
    StageOuterWallOuterWallFigure *figure;
} OuterWallLinkedActor;

/* Player status sub-record inspected for barrier hit feedback */
typedef struct OuterWallPlayerStatus {
    u8 pad_00[0x48];
    u16 flags;
} OuterWallPlayerStatus;

/* Player controller handle stored in game state */
typedef struct OuterWallPlayerCtrl {
    void *owner;
    OuterWallPlayerStatus *status;
} OuterWallPlayerCtrl;

/* Simple stage object with chained destructor at payload start */
typedef struct OuterWallSimpleObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageOuterWallOuterWallStateSlot state_stack[3];
    s16 state_depth;
    s32 (*destroy_cb)(void *);
    u8 pad_14[0x20];
    s32 (*orig_destroy_cb)(void *);
} OuterWallSimpleObj;

/* Outer Wall fiery barrier controller object */
typedef struct OuterWallBarrierObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageOuterWallOuterWallStateSlot state_stack[3];
    s16 state_depth;
    s32 (*destroy_cb)(void *);
    u8 pad_14[0x10];
    StageOuterWallOuterWallFigure *figure;
    u8 pad_28[0x0c];
    OuterWallEffectDesc *effect_desc;
    u32 reserved_38;
    OuterWallTriggerGroup *trigger_group;
    s32 (*orig_destroy_cb)(void *);
    u32 alpha_phase;
    s16 wave_timer_u[2];
    s16 wave_timer_v[2];
    OuterWallLinkedActor *linked_actor;
    s16 light_timer;
    u16 light_phase;
    s16 hit_sfx_cooldown;
    u8 pad_5a[0x06];
    s32 (*collision_cb)(void *, void *);
    u32 reserved_64;
    void *model_anim;
    u32 reserved_6c;
    OuterWallSpawnInfo *spawn_info;
} OuterWallBarrierObj;

/* Collision transform state embedded in sliding gate objects */
typedef struct OuterWallGateColState {
    u32 words[3];
} OuterWallGateColState;

/* Outer Wall sliding gate controller object */
typedef struct StageOuterWallOuterWallGateObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageOuterWallOuterWallStateSlot state_stack[3];
    s16 state_depth;
    s32 (*destroy_cb)(void *);
    u8 pad_14[0x10];
    StageOuterWallOuterWallFigure *figure;
    u8 pad_28[0x0c];
    s32 (*orig_destroy_cb)(void *);
    OuterWallGateColState col_state;
    u16 gate_variant;
    s16 slide_delay;
    s32 slide_sfx_handle;
    u8 pad_4c[0x14];
    s32 (*collision_cb)(void *, void *);
    u32 reserved_64;
    void *model_anim;
    u32 reserved_6c;
    OuterWallSpawnInfo *spawn_info;
} StageOuterWallOuterWallGateObj;

#endif /* STAGE_OUTER_WALL_BETA_H */
