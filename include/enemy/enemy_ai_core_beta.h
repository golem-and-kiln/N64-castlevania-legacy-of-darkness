#ifndef ENEMY_AI_CORE_BETA_H
#define ENEMY_AI_CORE_BETA_H

#include "common.h"

/* Quad/triangle collision face with quantized vertices and AABB */
typedef struct CvlCollisionFace {
    f32 normal[3];
    f32 plane_dist;
    s16 verts[4][3];
    u8 pad_28[3];
    u8 surface_type;
    s16 min_x;
    s16 max_x;
    s16 min_y;
    s16 max_y;
    s16 min_z;
    s16 max_z;
    u8 pad_38[8];
} CvlCollisionFace;

/* KD-tree node (8 bytes on target: branch axis + split, or leaf -1 + count + index list) */
typedef struct CvlKdNode {
    s16 axis;
    s16 value;
    union {
        s16 *indices;
        struct {
            s16 left;
            s16 right;
        } children;
    } data;
} CvlKdNode;

/* Two-part 3D bounding box used during KD-tree traversal */
typedef struct CvlKdWorkBox {
    f32 min[3];
    f32 max[3];
} CvlKdWorkBox;

/* Collision layer descriptor holding face array and face count */
typedef struct CvlColLayer {
    u8 pad_00[0x18];
    CvlCollisionFace *faces;
    s16 face_count;
} CvlColLayer;

/* Collision mesh descriptor with KD-tree root and bounding box */
typedef struct CvlCollisionMesh {
    u8 pad_00[4];
    CvlColLayer *layer;
    u8 pad_08[8];
    CvlKdNode *kd_nodes;
    u8 pad_14[4];
    f32 bbox_min[3];
    f32 bbox_max[3];
} CvlCollisionMesh;

/* Sector mesh transform/bounds entry (0x28 bytes) */
typedef struct CvlSectorMeshEntry {
    s16 pos[3];
    s16 rot[3];
    f32 bbox_min[3];
    f32 bbox_max[3];
    s16 mesh_idx;
    s16 disabled;
} CvlSectorMeshEntry;

/* Sector collision descriptor */
typedef struct CvlSectorCollision {
    u32 visited_bytes;
    CvlSectorMeshEntry *entries;
    f32 bounds[6];
} CvlSectorCollision;

/* Dynamic collision object entry containing embedded mesh and transform */
typedef struct CvlObjectColEntry {
    u8 pad_00[0x6C];
    CvlCollisionMesh mesh;
    CvlSectorMeshEntry xform;
} CvlObjectColEntry;

/* Mapping from dynamic object index to its collision entry */
typedef struct CvlDynObjectSlot {
    s32 obj_index;
    CvlObjectColEntry *entry;
} CvlDynObjectSlot;

/* Model ID to collision mesh index entry (4 bytes, 1-based lookup) */
typedef struct CvlMeshIdEntry {
    s16 reserved;
    u16 mesh_idx;
} CvlMeshIdEntry;

/* Master stage collision header */
typedef struct CvlCollisionMaster {
    u8 pad_00[4];
    s32 init_param;
    u8 pad_08[4];
    CvlMeshIdEntry *id_table;
    void *sector_0;
    void *sector_1;
    void *sector_2;
    u8 pad_1C[4];
    s32 extra_count;
    void **extra_sectors;
    s32 bsp_0;
    s32 bsp_1;
    s32 bsp_2;
    u8 pad_34[4];
    s32 *extra_bsps;
} CvlCollisionMaster;

/* Single raycast hit slot (0x25C bytes) */
typedef struct CvlCollisionHit {
    f32 pos[3];
    f32 delta[3];
    f32 dist;
    f32 dist_sq;
    u8 pad_20[0x24];
    CvlCollisionFace *face;
    u8 plane_copy[0x10];
    s32 hit_tag;
    s16 hit_sub_id;
    u8 pad_5E[2];
    s16 has_hit;
    u8 pad_62[0x1FA];
} CvlCollisionHit;

/* Active collision query context */
typedef struct CvlCollisionContext {
    s16 *origin_data;
    CvlCollisionMesh *meshes;
    s32 ray_tag;
    void *cur_obj;
    s32 cur_obj_index;
    f32 query_origin[3];
    f32 query_delta[3];
    u8 pad_02C[0x18];
    f32 local_delta[3];
    u8 pad_050[0xC];
    f32 kd_box_min[3];
    f32 kd_box_max[3];
    u8 pad_074[0xDC];
    f32 search_min_y;
    f32 search_min_x;
    f32 search_min_z;
    f32 search_max_y;
    f32 search_max_x;
    f32 search_max_z;
    CvlCollisionFace *faces;
    u8 pad_16C[0x18];
    f32 sector_ray_start[3];
    u8 pad_190[0xC];
    f32 ray_param;
    u8 pad_1A0[0x20];
    f32 local_origin[3];
    u8 pad_1CC[0x18];
    u8 xform_state[0x4C];
    CvlCollisionHit hit_a;
    CvlCollisionHit hit_b;
} CvlCollisionContext;

/* Scene node model reference */
typedef struct CvlColSceneModelRef {
    u8 pad_00[0x20];
    u16 model_id;
} CvlColSceneModelRef;

/* Scene hierarchy node for collision traversal */
typedef struct CvlColSceneNode {
    u16 flags;
    u16 child_flags;
    u8 pad_04[0xC];
    struct CvlColSceneNode *next_sibling;
    struct CvlColSceneNode *first_child;
    u8 pad_18[0x38];
    f32 pos[3];
    s16 rot[3];
    u8 pad_62[0x12];
    CvlColSceneModelRef *model_ref;
    u8 world_mtx[4];
} CvlColSceneNode;

/* Actor object linked into the collision list */
typedef struct CvlColActor {
    u16 kind_id;
    u8 pad_02[0x22];
    CvlColSceneNode *scene_node;
} CvlColActor;

/* Intrusive list node of collidable actors */
typedef struct CvlColActorListNode {
    struct CvlColActorListNode *next;
    CvlColActor *actor;
} CvlColActorListNode;

#endif /* ENEMY_AI_CORE_BETA_H */
