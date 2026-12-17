#ifndef CHAR_CORNELL_A_BETA_H
#define CHAR_CORNELL_A_BETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Phase A handler indices */
typedef enum CornellPhaseAId {
    CORNELL_PHASE_A_0 = 0,
    CORNELL_PHASE_A_1 = 1,
    CORNELL_PHASE_A_2 = 2,
    CORNELL_PHASE_A_3 = 3,
    CORNELL_PHASE_A_4 = 4
} CornellPhaseAId;

/* Phase B handler indices */
typedef enum CornellPhaseBId {
    CORNELL_PHASE_B_0 = 0,
    CORNELL_PHASE_B_1 = 1,
    CORNELL_PHASE_B_2 = 2,
    CORNELL_PHASE_B_3 = 3,
    CORNELL_PHASE_B_4 = 4
} CornellPhaseBId;

/* Phase C handler indices */
typedef enum CornellPhaseCId {
    CORNELL_PHASE_C_0 = 0,
    CORNELL_PHASE_C_1 = 1,
    CORNELL_PHASE_C_2 = 2,
    CORNELL_PHASE_C_3 = 3
} CornellPhaseCId;

/* Phase D handler indices */
typedef enum CornellPhaseDId {
    CORNELL_PHASE_D_0 = 0,
    CORNELL_PHASE_D_1 = 1,
    CORNELL_PHASE_D_2 = 2,
    CORNELL_PHASE_D_3 = 3,
    CORNELL_PHASE_D_4 = 4
} CornellPhaseDId;

/* Two-byte coroutine state entry stored in a character object's state stack */
typedef struct CornellStateEntry {
    u8 sub_step;
    u8 handler_id;
} CornellStateEntry;

/* Hierarchical model/scene node used by Cornell effect and player rigs */
typedef struct CornellModelNode {
    s16 type_id;                        /* 0x00 */
    u16 flags;                          /* 0x02 */
    u32 attr_flags;                     /* 0x04 */
    struct CornellModelNode *parent;       /* 0x08 */
    void *owner_link;                   /* 0x0C */
    struct CornellModelNode *next_sibling; /* 0x10 */
    struct CornellModelNode *first_child;  /* 0x14 */
    u8 pad_18[0x24];                    /* 0x18 */
    u32 dlist_addr;                     /* 0x3C */
    s32 alpha;                          /* 0x40 */
    u8 pad_44[0x0C];                    /* 0x44 */
    Vec3f pos;                          /* 0x50 */
    Vec3s rot;                          /* 0x5C */
    s16 rot_pad;                        /* 0x62 */
    u32 pad_64;                         /* 0x64 */
    Vec3f scale;                        /* 0x68 */
    u32 pad_74;                         /* 0x74 */
    Vec3f world_pos;                    /* 0x78 */
} CornellModelNode;

/* Animation/attachment controller linked from CornellEffectObj->anim */
typedef struct CornellAnimCtrl {
    u8 pad_00[0x60];                    /* 0x00 */
    u8 mode_60;                         /* 0x60 */
    u8 pad_61[2];                       /* 0x61 */
    u8 param_63;                        /* 0x63 */
    u8 param_64;                        /* 0x64 */
    u8 param_65;                        /* 0x65 */
    u8 param_66;                        /* 0x66 */
    u8 param_67;                        /* 0x67 */
    u16 flags_68;                       /* 0x68 */
} CornellAnimCtrl;

/* VFX parameter block returned by GfxVfx_Step_0012 */
typedef struct CornellVfxParams {
    u16 flags_00;                       /* 0x00 */
    s16 kind_02;                        /* 0x02 */
    s16 pad_04;                         /* 0x04 */
    s16 timer_06;                       /* 0x06 */
    s16 pad_08;                         /* 0x08 */
    u16 flags_0A;                       /* 0x0A */
    u8 pad_0C[0x4C];                    /* 0x0C */
    f32 min_val;                        /* 0x58 */
    f32 pad_5C;                         /* 0x5C */
    f32 max_val;                        /* 0x60 */
} CornellVfxParams;

/* Sprite state container linked from CornellEffectObj->sprite */
typedef struct CornellSpriteSlot {
    void *tex_addr;                     /* 0x00 */
    void *vtx_table;                    /* 0x04 */
    void *gfx_data;                     /* 0x08 */
    u8 pad_0C[0x14];                    /* 0x0C */
    u32 draw_ctrl;                      /* 0x20 */
} CornellSpriteSlot;

/* Spawned child object storing slot index parameter at offset 0x50 */
typedef struct CornellChildObj {
    u8 pad_00[0x50];                    /* 0x00 */
    void *param_50;                     /* 0x50 */
} CornellChildObj;

/* Cornell special-action effect object node */
typedef struct CornellEffectObj {
    u16 kind_id;                        /* 0x00 */
    u16 flags;                          /* 0x02 */
    u32 attributes;                     /* 0x04 */
    CornellStateEntry states[3];        /* 0x08 */
    s16 state_depth;                    /* 0x0E */
    void (*destroy)(void *);            /* 0x10 */
    void *parent;                       /* 0x14 */
    void *first_child;                  /* 0x18 */
    CornellAnimCtrl *anim;              /* 0x1C */
    void *prev_sibling;                 /* 0x20 */
    CornellModelNode *figure;           /* 0x24 */
    u8 pad_28[0x3C];                    /* 0x28 */
    CornellSpriteSlot *sprite;          /* 0x64 */
} CornellEffectObj;

/* Player actor state referenced via gWorkMem_0462 and gGameState.state_field_2968 */
typedef struct CornellActorState {
    u32 flags_00;                       /* 0x00 */
    u8 pad_04[0x08];                    /* 0x04 */
    u16 flags_0C;                       /* 0x0C */
    u16 flags_0E;                       /* 0x0E */
    u8 pad_10[0x124];                   /* 0x10 */
    u32 flags_134;                      /* 0x134 */
    u8 pad_138[0x1C];                   /* 0x138 */
    u8 block_154[0x24];                 /* 0x154 */
    u8 pad_178[0x0C];                   /* 0x178 */
    u32 flags_184;                      /* 0x184 */
    u8 pad_188[0x1C];                   /* 0x188 */
    u8 block_1A4[0x24];                 /* 0x1A4 */
    u8 pad_1C8[0x100];                  /* 0x1C8 */
    s32 flags_2C8;                      /* 0x2C8 */
} CornellActorState;

/* Controller input state view at gWorkMem_0110 */
typedef struct CornellInputState {
    u32 pad_00;                         /* 0x00 */
    u16 active;                         /* 0x04 */
    u16 pad_06;                         /* 0x06 */
    u16 held;                           /* 0x08 */
} CornellInputState;

/* Float timing header view overlaid on gGameState offsets 0x04 and 0x08 */
typedef struct CornellGameTimeView {
    u32 pad_00;                         /* 0x00 */
    f32 time_cur;                       /* 0x04 */
    f32 time_max;                       /* 0x08 */
} CornellGameTimeView;

/* Sprite vertex entry (8 bytes) */
typedef struct CornellSpriteVtxEntry {
    u32 header;
    f32 scale;
} CornellSpriteVtxEntry;

/* Sprite descriptor passed to UiSprite_Leaf_0051 */
typedef struct CornellSpriteDesc {
    u32 header_00;                      /* 0x00 */
    f32 val_04;                         /* 0x04 */
    f32 val_08;                         /* 0x08 */
    f32 val_0C;                         /* 0x0C */
    f32 val_10;                         /* 0x10 */
    f32 val_14;                         /* 0x14 */
    f32 val_18;                         /* 0x18 */
    s16 pad_1C;                         /* 0x1C */
    s16 angle_1E;                       /* 0x1E */
    u32 flags_20;                       /* 0x20 */
    void *frame_ptr;                    /* 0x24 */
} CornellSpriteDesc;

#endif /* CHAR_CORNELL_A_BETA_H */
