#ifndef STAGE_VILLA_MIRROR_BETA_H
#define STAGE_VILLA_MIRROR_BETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Plane equation (nx*x + ny*y + nz*z + d = 0) for Villa mirror reflection */
typedef struct VillaMirrorPlane {
    f32 nx;
    f32 ny;
    f32 nz;
    f32 d;
} VillaMirrorPlane;

/* 4x4 homogeneous transform matrix stored row-major */
typedef struct VillaMirrorMatrix {
    f32 rows[4][4];
} VillaMirrorMatrix;

/* Mirror stage parameter block attached at VillaMirrorObj+0x70 */
typedef struct VillaMirrorParams {
    u8 pad_00[4];
    Vec3f anchor;
    u8 pad_10[4];
    s16 nx;
    s16 nz;
    s16 dist;
    s16 pad_1A;
} VillaMirrorParams;

/* Mirrored figure tree node (0xB8 bytes) */
typedef struct VillaMirrorFigNode {
    s16 type_id;                        /* 0x00 */
    u16 flags;                          /* 0x02 */
    u32 attr_flags;                     /* 0x04 */
    struct VillaMirrorFigNode *parent;  /* 0x08 */
    void *owner_link;                   /* 0x0C */
    struct VillaMirrorFigNode *next_sibling; /* 0x10 */
    struct VillaMirrorFigNode *first_child;  /* 0x14 */
    u8 pad_18[0x18];                    /* 0x18..0x2F */
    void *draw_data;                    /* 0x30 */
    u32 pad_34;                         /* 0x34 */
    u32 asset_offset;                   /* 0x38 */
    u32 pad_3C[2];                      /* 0x3C..0x43 */
    void *matrix_slots[3];              /* 0x44..0x4F */
    Vec3f world_pos;                    /* 0x50..0x5B */
    u8 pad_5C[0x18];                    /* 0x5C..0x73 */
    struct VillaMirrorFigNode *source_fig; /* 0x74 */
    VillaMirrorMatrix matrix;           /* 0x78..0xB7 */
} VillaMirrorFigNode;

/* Mirror fog/backdrop sub-work allocated by mirror setup */
typedef struct VillaMirrorBackdrop {
    s16 type_id;        /* 0x00 */
    u16 flags;          /* 0x02 */
    u8 pad_04[0x14];    /* 0x04..0x17 */
    u32 env_word_18;    /* 0x18 */
    u8 pad_1C[0x08];    /* 0x1C..0x23 */
    u32 env_word_24;    /* 0x24 */
    u8 pad_28[0x14];    /* 0x28..0x3B */
    u32 draw_list;      /* 0x3C */
    s32 env_param_40;   /* 0x40 */
} VillaMirrorBackdrop;

/* Villa mirror stage object node (0x74 bytes) */
typedef struct VillaMirrorObj {
    s16 kind_id;                        /* 0x00 */
    u16 flags;                          /* 0x02 */
    u32 attributes;                     /* 0x04 */
    u8 state_stack[6];                  /* 0x08..0x0D */
    s16 state_depth;                    /* 0x0E */
    void (*callback)(void *);           /* 0x10 */
    struct VillaMirrorObj *parent;      /* 0x14 */
    struct VillaMirrorObj *first_child; /* 0x18 */
    struct VillaMirrorObj *next_sibling;/* 0x1C */
    void *prev_sibling;                 /* 0x20 */
    void *figure;                       /* 0x24 */
    void *mirror_root;                  /* 0x28 */
    u32 pad_2C[2];                      /* 0x2C..0x33 */
    VillaMirrorPlane plane;             /* 0x34..0x43 */
    u8 pad_44[0x2C];                    /* 0x44..0x6F */
    VillaMirrorParams *params;          /* 0x70 */
} VillaMirrorObj;

/* Pool entry scanned for mirrorable sprite/prop entities (0x78 bytes) */
typedef struct VillaMirrorPoolEntry {
    u32 flags;          /* 0x00 */
    u32 attributes;     /* 0x04 */
    u32 reserved[28];   /* 0x08..0x77 */
} VillaMirrorPoolEntry;

/* Extra sub-object slot table inside player/actor work block */
typedef struct VillaMirrorAuxSlot {
    u32 reserved[2];    /* 0x00..0x07 */
    void *obj;          /* 0x08 */
} VillaMirrorAuxSlot;

typedef struct VillaMirrorActorWork {
    u8 pad_00[0x2CC];
    VillaMirrorAuxSlot extra_slots[2];
} VillaMirrorActorWork;

typedef enum VillaMirrorBackdropSubstate {
    VILLA_MIRROR_BACKDROP_INIT = 0,
    VILLA_MIRROR_BACKDROP_UPDATE = 1
} VillaMirrorBackdropSubstate;

typedef enum VillaMirrorRunSubstate {
    VILLA_MIRROR_STATE_SETUP_PLANE = 0,
    VILLA_MIRROR_STATE_ALLOC_ROOT = 1,
    VILLA_MIRROR_STATE_BUILD_SCENE = 2,
    VILLA_MIRROR_STATE_CLEANUP = 3
} VillaMirrorRunSubstate;

#endif /* STAGE_VILLA_MIRROR_BETA_H */
