#ifndef CAMERA_CONTROLLER_DELTA_H
#define CAMERA_CONTROLLER_DELTA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*CameraDeltaCallback)(void *);

/* State stack entry in the pickup/interaction object node */
typedef struct CameraDeltaStateSlot {
    u8 substate;
    u8 state;
} CameraDeltaStateSlot;

/* Menu/visual descriptor returned by UiMenu_Leaf_0051 */
typedef struct CameraPickupMenuDesc {
    u32 model_id;      /* 0x00 */
    f32 scale;         /* 0x04 */
    u8 anim_index;     /* 0x08 */
    u8 palette_index;  /* 0x09 */
    u8 alpha;          /* 0x0A */
    u8 pad_0B;         /* 0x0B */
    u8 prompt_id;      /* 0x0C */
    u8 flags;          /* 0x0D */
} CameraPickupMenuDesc;

/* Spawn metadata attached to pickup node at offset 0x70 */
typedef struct CameraPickupSource {
    u32 pad_00;        /* 0x00 */
    Vec3f pos;         /* 0x04..0x0F */
    u8 pad_10[4];      /* 0x10..0x13 */
    u16 flag_id;       /* 0x14 */
    u16 spawn_flags;   /* 0x16 */
    u16 item_index;    /* 0x18 */
    u16 pad_1A;        /* 0x1A */
} CameraPickupSource;

/* 0x210-byte figure/render node allocated via CoreObj_Math_0131 */
typedef struct CameraPickupFigure {
    u16 flags_00;      /* 0x00 */
    u16 flags_02;      /* 0x02 */
    u8 pad_04[20];     /* 0x04..0x17 */
    s32 rgba;          /* 0x18..0x1B (0xRRGGBBAA; alpha in low 8 bits) */
    u8 pad_1C[12];     /* 0x1C..0x27 */
    u16 anim_index;    /* 0x28 */
    u16 palette_index; /* 0x2A */
    u8 pad_2C[12];     /* 0x2C..0x37 */
    u32 model_data;    /* 0x38 */
    u32 display_id;    /* 0x3C */
    u32 work_ref;      /* 0x40 */
    u8 pad_44[12];     /* 0x44..0x4F */
    Vec3f pos;         /* 0x50..0x5B */
    Vec3s rot;         /* 0x5C..0x61 */
    u16 pad_62;        /* 0x62 */
    u8 pad_64[4];      /* 0x64..0x67 */
    Vec3f scale;       /* 0x68..0x73 */
} CameraPickupFigure;

/* Pickup / key-item interaction controller node */
typedef struct CameraDeltaNode {
    u16 kind_id;                          /* 0x00 */
    u16 flags;                            /* 0x02 */
    u16 fade_timer;                       /* 0x04 */
    u16 pad_06;                           /* 0x06 */
    CameraDeltaStateSlot state_stack[3];  /* 0x08..0x0D */
    s16 state_depth;                      /* 0x0E */
    void (*callback)(void *);             /* 0x10 */
    struct CameraDeltaNode *parent;       /* 0x14 */
    u8 pad_18[12];                        /* 0x18..0x23 */
    CameraPickupFigure *figure;           /* 0x24 */
    u8 pad_28[12];                        /* 0x28..0x33 */
    union {
        f32 target_y;
        struct CameraDeltaNode *owner;
    } slot_34;                            /* 0x34 */
    u16 item_index;                       /* 0x38 */
    u16 key_sub_id;                       /* 0x3A */
    s32 active_state;                     /* 0x3C */
    union {
        f32 pos_z;
        s16 child_param;
    } slot_40;                            /* 0x40 */
    u16 fade_hold;                        /* 0x44 */
    u16 drop_timer;                       /* 0x46 */
    u16 prompt_timer;                     /* 0x48 */
    u16 prompt_state;                     /* 0x4A */
    u16 respawn_delay;                    /* 0x4C */
    u16 respawn_duration;                 /* 0x4E */
    u16 spawn_flags;                      /* 0x50 */
    u16 menu_cursor;                      /* 0x52 */
    u8 pad_54[2];                         /* 0x54..0x55 */
    u16 menu_flags;                       /* 0x56 */
    u32 param_58;                         /* 0x58 */
    u16 param_5C;                         /* 0x5C */
    u16 param_5E;                         /* 0x5E */
    void *sprite_handle;                  /* 0x60 */
    f32 pos_x;                            /* 0x64 */
    f32 pos_y;                            /* 0x68 */
    u32 pad_6C;                           /* 0x6C */
    CameraPickupSource *source;           /* 0x70 */
} CameraDeltaNode;

/* Standard pickup table entry (20 bytes) */
typedef struct CameraPickupTableEntry {
    u16 pad_00;        /* 0x00 */
    u16 type;          /* 0x02 */
    u8 pad_04[12];     /* 0x04..0x0F */
    u16 param_10;      /* 0x10 */
    u16 pad_12;        /* 0x12 */
} CameraPickupTableEntry;

/* Key-item / trigger table entry (20 bytes) */
typedef struct CameraKeyTableEntry {
    u16 flags;         /* 0x00 */
    u16 pad_02;        /* 0x02 */
    s32 bit_index;     /* 0x04 */
    s16 item_id;       /* 0x08 */
    u16 sub_id;        /* 0x0A */
    u8 pad_0C[6];      /* 0x0C..0x11 */
    u16 prev_sub_id;   /* 0x12 (offset -2 of the following entry) */
} CameraKeyTableEntry;

/* Pickup type cases that apply vertical/rotation offsets at spawn */
enum CameraPickupSpawnCase {
    CAMERA_PICKUP_KIND_0F = 0x0F,
    CAMERA_PICKUP_KIND_10 = 0x10,
    CAMERA_PICKUP_KIND_16 = 0x16,
    CAMERA_PICKUP_KIND_18 = 0x18,
    CAMERA_PICKUP_KIND_19 = 0x19,
    CAMERA_PICKUP_KIND_1A = 0x1A
};

/* Prompt/dialog states returned by CombatCore_Step_0090 */
enum CameraDialogStepState {
    CAMERA_DIALOG_STATE_CHOICE = 0,
    CAMERA_DIALOG_STATE_ADVANCE = 2
};

#endif /* CAMERA_CONTROLLER_DELTA_H */
