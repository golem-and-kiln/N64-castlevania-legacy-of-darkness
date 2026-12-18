#ifndef WORLD_STAGE_MECHANISMS_THETA_H
#define WORLD_STAGE_MECHANISMS_THETA_H

#include "types/cvl_math.h"

/* Axis-aligned bounding box stored as min/max 3-float vectors */
typedef struct WorldMechAabb {
    f32 min[3];
    f32 max[3];
} WorldMechAabb;

/* Triangle mesh reference inside a collision slot */
typedef struct WorldMechTriMesh {
    u8 pad_00[0x18];
    u32 surface_id;
    s16 tri_count;
    s16 pad_1E;
} WorldMechTriMesh;

/* Collision slot entry (0x30 bytes) */
typedef struct WorldMechSlot {
    WorldMechTriMesh *meshes[3];
    u32 tag;
    u32 pad_10[2];
    f32 bounds[2][3];
} WorldMechSlot;

/* Collision query / triangle entry (0x28 bytes) */
typedef struct WorldMechQuery {
    Vec3s pos;
    Vec3s rot;
    f32 bounds[2][3];
    s16 slot_index;
    s16 inactive;
} WorldMechQuery;

/* Hit record entry in WorldMechWork (0xC8 bytes) */
typedef struct WorldMechHitRecord {
    Vec3f pos;
    u8 pad_0C[0x0C];
    f32 dist;
    f32 dist_sq;
    u8 pad_20[0x40];
    s16 active;
    u8 pad_62[0x66];
} WorldMechHitRecord;

/* Dynamic collision object holding an embedded slot and query */
typedef struct WorldMechDynObj {
    u8 pad_00[0x6C];
    WorldMechSlot slot;
    WorldMechQuery query;
} WorldMechDynObj;

/* Entry mapping an object list index to a dynamic collision object */
typedef struct WorldMechDynEntry {
    s32 entry_id;
    WorldMechDynObj *dyn;
} WorldMechDynEntry;

/* BSP node (8 bytes): leaf when axis == -1, internal split node otherwise */
typedef struct WorldMechBspNode {
    s16 axis;
    s16 value;
    union {
        s16 *tri_list;
        struct {
            s16 left;
            s16 right;
        } children;
    } data;
} WorldMechBspNode;

/* Static mesh group traversed against the BSP tree */
typedef struct WorldMechMeshGroup {
    u32 visited_size;
    WorldMechQuery *tris;
    f32 bounds[2][3];
} WorldMechMeshGroup;

/* Mesh-ID to slot-index lookup entry */
typedef struct WorldMechIdEntry {
    u16 flags;
    u16 slot_id;
} WorldMechIdEntry;

/* Global collision setup context */
typedef struct WorldMechColCtx {
    u32 pad_00;
    s32 col_id;
    u32 pad_08;
    WorldMechIdEntry *id_table;
    WorldMechMeshGroup *fixed_groups[3];
    u32 pad_1C;
    s32 group_count;
    WorldMechMeshGroup **groups;
    s32 fixed_bsps[3];
    u32 pad_34;
    s32 *bsps;
} WorldMechColCtx;

/* Per-model mesh metadata */
typedef struct WorldMechModelData {
    u8 pad_00[0x20];
    u16 mesh_id;
    s16 pad_22;
} WorldMechModelData;

/* Hierarchical model/actor node used by collision traversal */
typedef struct WorldMechModelNode {
    u16 type_flags;
    u16 flags;
    u8 pad_04[0x0C];
    struct WorldMechModelNode *next_sibling;
    struct WorldMechModelNode *first_child;
    u8 pad_18[0x38];
    Vec3f pos;
    Vec3s rot;
    s16 pad_62;
    u8 pad_64[0x10];
    WorldMechModelData *data;
    CvlMtx4f world_mtx;
} WorldMechModelNode;

/* Scene object wrapper pointing to its model hierarchy */
typedef struct WorldMechActorObj {
    u16 kind_id;
    u16 flags;
    u8 pad_04[0x20];
    WorldMechModelNode *model;
} WorldMechActorObj;

/* Linked list entry for active collision objects */
typedef struct WorldMechObjEntry {
    struct WorldMechObjEntry *next;
    WorldMechActorObj *obj;
} WorldMechObjEntry;

/* Workspace for stage mechanism collision & ray/bounds testing */
typedef struct WorldMechWork {
    u32 pad_00;
    WorldMechSlot *slots;
    u32 pad_08;
    WorldMechActorObj *current_obj;
    s32 entry_index;
    f32 ray_start[3];
    f32 ray_dir[3];
    u8 pad_2C[0x0C];
    f32 check_a[3];
    f32 check_b[3];
    u8 pad_50[0x0C];
    f32 cur_bounds[2][3];
    u8 pad_74[0xF4];
    u32 surface_id;
    u8 pad_16C[0xC4];
    WorldMechHitRecord primary_hits[3];
    u8 pad_488[4];
    WorldMechHitRecord secondary_hits[3];
    u32 layer_mask;
} WorldMechWork;

#endif /* WORLD_STAGE_MECHANISMS_THETA_H */
