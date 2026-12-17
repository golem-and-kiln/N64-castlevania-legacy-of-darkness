#ifndef ENEMY_AI_CORE_DELTA_H
#define ENEMY_AI_CORE_DELTA_H

#include "types/cvl_structs.h"

/* Axis-aligned 3D bounding box used by spatial queries */
typedef struct EnemyBvhBox {
    f32 min[3];
    f32 max[3];
} EnemyBvhBox;

/* Spatial query record for enemy collision volumes */
typedef struct EnemyHitQuery {
    Vec3s pos;
    Vec3s rot;
    EnemyBvhBox bounds;
    u16 slot_id;
    s16 active_flag;
} EnemyHitQuery;

/* BVH tree node (leaf when axis == -1) */
typedef struct EnemyBvhNode {
    s16 axis;
    s16 value;
    union {
        s16 *indices;
        struct {
            s16 left;
            s16 right;
        } children;
    } data;
} EnemyBvhNode;

/* Root descriptor for a BVH collision volume set */
typedef struct EnemyBvhRoot {
    s32 clear_size;
    EnemyHitQuery *queries;
    EnemyBvhBox bounds;
} EnemyBvhRoot;

/* Metadata attached to a collision target */
typedef struct EnemyHitTargetInfo {
    u8 pad_00[0x18];
    s32 hit_data;
    s16 clear_size;
    s16 pad_1E;
} EnemyHitTargetInfo;

/* Target volume tested against spatial queries */
typedef struct EnemyHitTarget {
    u32 pad_00;
    EnemyHitTargetInfo *info;
    u32 pad_08[2];
    EnemyBvhNode *bvh_nodes;
    u32 pad_14;
    EnemyBvhBox bounds;
} EnemyHitTarget;

/* Cached transformed query/target pair indexed by object list order */
typedef struct EnemyHitEntry {
    u8 pad_00[0x6C];
    EnemyHitTarget target;
    EnemyHitQuery query;
} EnemyHitEntry;

typedef struct EnemyHitEntrySlot {
    s32 index;
    EnemyHitEntry *entry;
} EnemyHitEntrySlot;

/* Output hit record sorted by closest distance */
typedef struct EnemyHitResult {
    f32 pos[3];
    u8 pad_0C[0x0C];
    f32 distance;
    u8 pad_1C[0x44];
    s16 active;
    s16 pad_62;
} EnemyHitResult;

/* Shared spatial collision scratch state */
typedef struct EnemyHitState {
    u8 pad_00[4];
    EnemyHitTarget *targets;
    u32 pad_08;
    s32 current_obj;
    s32 current_index;
    u8 pad_14[0x48];
    EnemyBvhBox cur_bounds;
    u8 pad_74[0x90];
    EnemyBvhBox query_bounds;
    EnemyBvhBox sub_bounds;
    u8 pad_134[0x34];
    s32 cur_hit_data;
    u8 pad_16C[0xC4];
    EnemyHitResult group1[2];
    u8 pad_2F8[0x194];
    EnemyHitResult group2[2];
} EnemyHitState;

/* Slot mapping from figure part ID to target array index */
typedef struct EnemySceneSlotMap {
    u16 key_id;
    u16 mapped_id;
} EnemySceneSlotMap;

/* Scene-level BVH query configuration */
typedef struct EnemySceneContext {
    u32 pad_00;
    s32 context_id;
    u32 pad_08;
    EnemySceneSlotMap *slot_map;
    EnemyBvhRoot *bvh_a;
    EnemyBvhRoot *bvh_b;
    EnemyBvhRoot *bvh_c;
    u32 pad_1C;
    s32 extra_count;
    EnemyBvhRoot **extra_bvhs;
    s32 param_a;
    s32 param_b;
    s32 param_c;
    u32 pad_34;
    s32 *extra_params;
} EnemySceneContext;

/* Figure part metadata holding collision slot ID */
typedef struct EnemyHitObjectMeta {
    u8 pad_00[0x20];
    u16 part_id;
    u16 pad_22;
} EnemyHitObjectMeta;

/* Extended scene-graph figure node with collision transform and metadata */
typedef struct EnemyHitFigureNode {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x0C];
    struct EnemyHitFigureNode *next_sibling;
    struct EnemyHitFigureNode *first_child;
    u8 pad_18[0x38];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[0x12];
    EnemyHitObjectMeta *meta;
    u8 xform_data[16];
} EnemyHitFigureNode;

/* Enemy object descriptor referencing its collision figure root */
typedef struct EnemyHitObject {
    s16 kind_id;
    s16 pad_02;
    u8 pad_04[0x20];
    EnemyHitFigureNode *hit_fig;
} EnemyHitObject;

/* Intrusive singly-linked list of active enemy collision objects */
typedef struct EnemyHitObjectListNode {
    struct EnemyHitObjectListNode *next;
    EnemyHitObject *obj;
} EnemyHitObjectListNode;

#endif /* ENEMY_AI_CORE_DELTA_H */
