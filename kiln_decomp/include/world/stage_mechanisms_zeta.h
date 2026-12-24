#ifndef WORLD_STAGE_MECHANISMS_ZETA_H
#define WORLD_STAGE_MECHANISMS_ZETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Neutral selector IDs for gWorkMem_0445 mechanism table lookup. */
typedef enum MechTableSelectorId {
    MECH_TABLE_SELECTOR_00 = 0,
    MECH_TABLE_SELECTOR_02 = 2,
    MECH_TABLE_SELECTOR_16 = 16,
    MECH_TABLE_SELECTOR_41 = 41
} MechTableSelectorId;

/* State stack slot inside a mechanism object header (0x08..0x0D). */
typedef struct StageMechanismsZetaMechStateSlot {
    u8 step;
    u8 state_id;
} StageMechanismsZetaMechStateSlot;

typedef void (*MechStateFunc)(void *);

/* Model mesh descriptor attached at MechFigureNode::model_data (0x74). */
typedef struct MechModelData {
    u8 pad_00[0x20];
    u16 mesh_id;
} MechModelData;

/* Figure/render node created by CoreObj_Math_0131 and used by mechanism objects. */
typedef struct MechFigureNode {
    u16 flags;
    u16 sub_flags;
    u8 pad_04[0x0C];
    struct MechFigureNode *next_sibling;
    struct MechFigureNode *first_child;
    u32 color_primary;
    u8 pad_1C[0x08];
    u32 color_secondary;
    u8 pad_28[0x10];
    s32 disp_result;
    void *model_def;
    s32 param_40;
    u8 pad_44[0x0C];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    f32 pad_64;
    f32 scale_x;
    f32 scale_y;
    f32 scale_z;
    MechModelData *model_data;
    CvlMtx4f matrix;
} MechFigureNode;

/* Animated UV/alpha state for water surface mechanisms (0x34 of MechWaterObject). */
typedef struct MechWaterScrollData {
    u8 pad_00[0x18];
    f32 u[2];
    f32 v[2];
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 pad_2B;
    s16 alpha;
} MechWaterScrollData;

/* Water surface scrolling mechanism object. */
typedef struct MechWaterObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageMechanismsZetaMechStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    MechFigureNode *fig;
    u8 pad_28[0x0C];
    MechWaterScrollData *scroll_data;
    s32 pad_38;
    f32 scroll_u_vel[2];
    f32 scroll_v_vel[2];
    s32 wave_phase;
} MechWaterObject;

/* Keyframe entry for rotating mechanism animation (8 bytes). */
typedef struct MechKeyframe {
    s32 angle_fp;
    s16 duration;
    s16 sfx_flag;
} MechKeyframe;

/* Spawn configuration attached to a mechanism table entry (0x10 of MechEntry). */
typedef struct MechSpawnConfig {
    s16 object_id;
    u16 trigger_id;
    u16 spawn_param_a;
    u16 spawn_param_b;
} MechSpawnConfig;

/* Mechanism table entry indexed by stage_id and slot_index (20 bytes). */
typedef struct MechEntry {
    void *model_def;
    MechKeyframe *keyframes;
    u16 flag_id;
    u16 pad_0A;
    s32 world_flag;
    MechSpawnConfig *spawn_cfg;
} MechEntry;

/* Spawn parameter block passed to UiHud_Step_0010 (0x34 of MechObject). */
typedef struct StageMechanismsZetaMechSpawnData {
    u32 reserved_00;
    Vec3f pos;
    s16 object_id;
    s16 pad_12;
    u16 spawn_param_a;
    u16 spawn_param_b;
    u16 trigger_id;
} StageMechanismsZetaMechSpawnData;

/* Stage placement parameter block at MechObject::stage_params (0x70). */
typedef struct MechStageParams {
    s32 pad_00;
    Vec3f pos;
    s32 pad_10;
    u16 init_angle;
    u16 pad_16;
    u16 slot_index;
} MechStageParams;

/* Rotating stage mechanism object (switches, levers, gates, gears). */
typedef struct StageMechanismsZetaMechObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageMechanismsZetaMechStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    struct StageMechanismsZetaMechObject *next_sibling;
    void *prev_sibling;
    MechFigureNode *fig;
    u8 pad_28[0x0C];
    StageMechanismsZetaMechSpawnData *spawn_data;
    MechEntry *mech_entry;
    MechKeyframe *keyframe_cursor;
    s32 angle_accum;
    s32 angle_step;
    s32 anim_timer;
    s32 anim_duration;
    s32 base_angle;
    s16 triggered;
    s16 interact_ready;
    s16 wait_timer;
    u8 pad_5A[0x0A];
    s32 state_64;
    u8 pad_68[0x08];
    MechStageParams *stage_params;
} StageMechanismsZetaMechObject;

/* Linked-list wrapper entry in gWorkMem_0318 for active figure collision sync. */
typedef struct MechListNode {
    struct MechListNode *next;
    StageMechanismsZetaMechObject *obj;
} MechListNode;

/* Mesh-to-collision-entry lookup pair in MechCollisionManager::id_map. */
typedef struct MechMeshMapEntry {
    u16 reserved_00;
    u16 entry_index;
} MechMeshMapEntry;

/* Static collision shape template entry (48 bytes). */
typedef struct MechCollisionEntry {
    u8 data[0x30];
} MechCollisionEntry;

/* Global dynamic mechanism collision manager (gWorkMem_0337). */
typedef struct MechCollisionManager {
    u32 reserved_00;
    MechCollisionEntry *entries;
    u32 reserved_08;
    MechMeshMapEntry *id_map;
} MechCollisionManager;

/* Active dynamic collision slot written by WorldMech_Math_0169 (196 bytes). */
typedef struct MechActiveSlot {
    u8 data[0xC4];
} MechActiveSlot;

/* Active dynamic collision reference entry in gWorkMem_0340 (8 bytes). */
typedef struct MechActiveRef {
    u32 object_index;
    MechActiveSlot *slot;
} MechActiveRef;

/* Transform/instance descriptor passed to WorldMech_Math_0169. */
typedef struct MechColliderInstance {
    Vec3s pos_scaled;
    Vec3s rot;
    u8 pad_0C[0x18];
    u16 entry_index;
    s16 active_flag;
} MechColliderInstance;

#endif /* WORLD_STAGE_MECHANISMS_ZETA_H */
