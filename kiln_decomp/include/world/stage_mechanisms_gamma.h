#ifndef WORLD_STAGE_MECHANISMS_GAMMA_H
#define WORLD_STAGE_MECHANISMS_GAMMA_H

#include "common.h"

/* Packed 4-byte RGBA color / light sample shared by figure and game state fields */
typedef struct WorldMechColorBytes {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} WorldMechColorBytes;

/* State-machine stack slot (substate counter + state function table index) */
typedef struct StageMechanismsGammaWorldMechStateSlot {
    u8 substate;
    u8 state_id;
} StageMechanismsGammaWorldMechStateSlot;

/* Mechanism cluster layout variant IDs (index 0 spawns a secondary figure; 1..9 use single-figure path) */
typedef enum WorldMechClusterVariant {
    MECH_CLUSTER_PAIRED_0 = 0,
    MECH_CLUSTER_VARIANT_1 = 1,
    MECH_CLUSTER_VARIANT_2 = 2,
    MECH_CLUSTER_VARIANT_3 = 3,
    MECH_CLUSTER_VARIANT_4 = 4,
    MECH_CLUSTER_VARIANT_5 = 5,
    MECH_CLUSTER_VARIANT_6 = 6,
    MECH_CLUSTER_VARIANT_7 = 7,
    MECH_CLUSTER_VARIANT_8 = 8,
    MECH_CLUSTER_VARIANT_9 = 9
} WorldMechClusterVariant;

STATIC_ASSERT(sizeof(WorldMechColorBytes) == 4, "WorldMechColorBytes size");
STATIC_ASSERT(sizeof(StageMechanismsGammaWorldMechStateSlot) == 2, "WorldMechStateSlot size");

/* Partial view of gGameState fields used by breakable stage mechanisms */
typedef struct WorldMechGameStateView {
    u8 pad_0000[0x7C];
    WorldMechColorBytes ambient_color;
    u8 pad_0080[0x2850];
    s16 stage_overlay_index;
    u8 pad_28D2[0x23A];
    WorldMechColorBytes fog_color;
} WorldMechGameStateView;

/* Map actor descriptor holding the mechanism placement index */
typedef struct WorldMechMapActor {
    u8 pad_00[0x18];
    u16 entry_index;
    u16 pad_1A;
} WorldMechMapActor;

/* Figure/render node attached to breakable stage mechanisms */
typedef struct StageMechanismsGammaWorldMechFigure {
    u16 flags_00;
    u16 flags_02;
    u8 pad_04[0x14];
    WorldMechColorBytes color_18;
    u8 pad_1C[0x08];
    WorldMechColorBytes color_24;
    u8 pad_28[0x10];
    u32 dlist_phys;
    void *bank_ptr;
    s32 model_id;
    u8 pad_44[0x0C];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[0x12];
    void *extra_74;
} StageMechanismsGammaWorldMechFigure;

/* Sub-collider entry attached to a mechanism collider */
typedef struct WorldMechSubCollider {
    u8 pad_00[0x12];
    u16 part_00;
    u16 part_02;
    u16 part_04;
    u16 pad_18_pad;
    f32 part_08;
    f32 part_0C;
    f32 part_10;
    f32 part_14;
    f32 part_18;
} WorldMechSubCollider;

/* Primary hit collider attached to a breakable stage mechanism */
typedef struct WorldMechCollider {
    u16 flags_00;
    u16 pad_02;
    s16 kind_04;
    u16 pad_06;
    s16 weight_08;
    u16 flags_0A;
    u8 pad_0C;
    u8 active_0D;
    u8 pad_0E[0x3C];
    u8 hit_flag;
    u8 pad_4B[3];
    s16 offset_x;
    s16 offset_y;
    s16 offset_z;
    f32 center_x;
    f32 radius_x;
    f32 center_z;
    f32 radius_y;
    f32 radius_z;
} WorldMechCollider;

/* Spawned drop record (24 bytes per entry) */
typedef struct StageMechanismsGammaWorldMechDropSlot {
    s32 drop_handle;
    u16 item_id;
    s16 state_06;
    f32 base_y;
    f32 peak_y;
    u8 pad_10[0x08];
} StageMechanismsGammaWorldMechDropSlot;

/* Single-object placement record referenced by mech_state->placement */
typedef struct WorldMechPlacement {
    u16 table_index;
    u16 drop_item_id;
    s32 bitflag_id;
    u16 drop_param;
    u16 pad_0A;
} WorldMechPlacement;

/* Cluster placement record (12 bytes per entry) */
typedef struct WorldMechClusterPlacement {
    u16 table_index;
    u16 drop_count;
    const u16 *drop_items;
    s32 bitflag_id;
} WorldMechClusterPlacement;

/* Single-mesh breakable mechanism definition (40 bytes per entry) */
typedef struct WorldMechSingleMeshDef {
    u8 pad_00[0x08];
    void *dlist_ptr;
    u8 pad_0C[0x08];
    s16 vfx_param_14;
    s16 vfx_param_16;
    u16 flags_18;
    s16 drop_y_offset;
    u32 glow_packed;
    s32 vfx_count;
    u16 pad_24;
    u16 sfx_id;
} WorldMechSingleMeshDef;

/* Paired-mesh breakable mechanism definition (44 bytes per entry) */
typedef struct WorldMechPairDef {
    u8 pad_00[0x04];
    void *dlist_04;
    void *dlist_08;
    void *bank_0C;
    void *bank_10;
    s16 model_id;
    s16 col_radius_x;
    s16 col_radius_y;
    s16 col_radius_z;
    u16 flags_1C;
    s16 drop_y_offset;
    u32 glow_packed;
    s32 vfx_count;
    u16 pad_28;
    u16 sfx_id;
} WorldMechPairDef;

/* Multi-drop cluster mechanism definition (48 bytes per entry) */
typedef struct WorldMechClusterDef {
    u8 pad_00[0x0C];
    void *dlist_0C;
    void *dlist_10;
    void *bank_14;
    void *bank_18;
    s16 model_id;
    s16 col_radius_x;
    s16 col_radius_y;
    s16 col_radius_z;
    u16 flags_24;
    s16 scatter_range;
    s32 vfx_count;
    u16 pad_2C;
    u16 sfx_id;
} WorldMechClusterDef;

/* Sub-part collider geometry record (28 bytes per entry) */
typedef struct WorldMechSubPartDef {
    u16 part_00;
    u16 part_02;
    u16 part_04;
    u16 pad_06;
    f32 part_08;
    f32 part_0C;
    f32 part_10;
    f32 part_14;
    f32 part_18;
} WorldMechSubPartDef;

/* Multi-part breakable mechanism definition (36 bytes per entry) */
typedef struct WorldMechMultiPartDef {
    u8 pad_00[0x04];
    void *dlist_04;
    u32 pad_08;
    void *bank_0C;
    s16 model_id;
    s16 sub_part_count;
    const WorldMechSubPartDef *sub_parts;
    u16 flags_18;
    u16 pad_1A;
    u8 pad_1C[0x08];
} WorldMechMultiPartDef;

/* Per-instance mechanism runtime state (obj->mech_state) */
typedef struct WorldMechState {
    u8 pad_00[0x04];
    WorldMechCollider *collider;
    StageMechanismsGammaWorldMechDropSlot *drop_slots;
    s32 drop_count;
    void (*saved_callback)(void *);
    void *glow_sprite;
    WorldMechPlacement *placement;
    f32 fall_speed;
    s32 fade_timer;
    s16 hit_delay;
    u16 saved_collider_flags;
} WorldMechState;

/* Breakable mechanism object instance */
typedef struct WorldMechObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageMechanismsGammaWorldMechStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageMechanismsGammaWorldMechFigure *fig;
    StageMechanismsGammaWorldMechFigure *secondary_fig;
    void *res_2C;
    f32 res_30;
    WorldMechState *mech_state;
    u8 pad_38[0x30];
    void *room_handle;
    s32 pad_6C;
    WorldMechMapActor *map_actor;
} WorldMechObject;

typedef void (*WorldMechStateFn1)(void *);
typedef void (*WorldMechStateFn3)(void *, void *, void *);
typedef void (*WorldMechStateFn4)(void *, void *, void *, void *);

#endif /* WORLD_STAGE_MECHANISMS_GAMMA_H */
