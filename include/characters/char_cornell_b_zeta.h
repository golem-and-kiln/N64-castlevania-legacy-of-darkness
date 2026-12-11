#ifndef CHAR_CORNELL_B_ZETA_H
#define CHAR_CORNELL_B_ZETA_H

#include "types/cvl_structs.h"

/* N64 vertex entry (16 bytes) used in double-buffered cloth vertex arrays */
typedef struct CornellClothVertex {
    s16 x;
    s16 y;
    s16 z;
    u16 flag;
    s16 s;
    s16 t;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} CornellClothVertex;

/* Double-buffered vertex buffer container */
typedef struct CornellClothMeshBuffers {
    u32 header;
    CornellClothVertex *vtx_buf[2];
} CornellClothMeshBuffers;

/* Constraint weight table entry */
typedef struct CornellClothWeight {
    u8 dst_index;
    u8 src_index;
    u16 reserved;
    f32 weight;
} CornellClothWeight;

/* Cloth simulation parameters block (0x28 bytes) */
typedef struct CornellClothParams {
    s16 mode;
    s16 pad_02;
    Vec3f gravity;
    Vec3f wind;
    s16 pad_1C;
    s16 step_scale;
    u32 flags;
    const s16 *pinned_verts;
} CornellClothParams;

/* Cloth simulation work structure (0x4A+ bytes) */
typedef struct CornellClothSim {
    u32 seg_addr;
    const CornellClothWeight *weights;
    const u16 *edges;
    u32 reserved_0C;
    CornellClothMeshBuffers *buffers;
    u8 pad_14[0x0C];
    CornellClothParams params;
    u16 flags;
} CornellClothSim;

/* Bone/hierarchy node navigated from Cornell object's bone root */
typedef struct CornellBoneNode {
    u8 pad_00[0x10];
    struct CornellBoneNode *next;
    struct CornellBoneNode *child;
    u8 pad_18[0x24];
    u32 sprite_handle;
    u8 pad_40[0x20];
    s16 rot_angle;
    u8 pad_62[0x16];
    Vec3f world_offset;
} CornellBoneNode;

/* Object state stack slot handler indices */
typedef enum CornellClothStage {
    CORNELL_CLOTH_STAGE_0 = 0,
    CORNELL_CLOTH_STAGE_1 = 1,
    CORNELL_CLOTH_STAGE_2 = 2,
    CORNELL_CLOTH_STAGE_3 = 3,
    CORNELL_CLOTH_STAGE_4 = 4
} CornellClothStage;

/* Object state stack entry */
typedef struct CornellClothStateSlot {
    u8 phase;
    u8 handler_index;
} CornellClothStateSlot;

/* Cloth controller object node */
typedef struct CornellClothObject {
    u8 pad_00[0x08];
    CornellClothStateSlot state_slots[3];
    s16 state_depth;
    void (*destroy_cb)(void *);
    u8 pad_14[0x10];
    CornellBoneNode *bone_root;
    u8 pad_28[0x3C];
    CornellClothSim *cloth;
} CornellClothObject;

#endif /* CHAR_CORNELL_B_ZETA_H */
