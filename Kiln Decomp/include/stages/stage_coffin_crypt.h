#ifndef STAGE_COFFIN_CRYPT_H
#define STAGE_COFFIN_CRYPT_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*CoffinSpriteCallback)(void *ctx);
typedef s32 (*CoffinObjectCallback)(void *ctx);

/* Root state indices for CoffinCryptObject state depth 0. */
typedef enum CoffinRootPhase {
    COFFIN_ROOT_PHASE_0 = 0, /* initializes figure, room handle, and callback */
    COFFIN_ROOT_PHASE_1 = 1  /* runs active cover update sub-state machine */
} CoffinRootPhase;

/* Update sub-state indices for CoffinCryptObject state depth 1. */
typedef enum CoffinCoverSubstate {
    COFFIN_SUBSTATE_0 = 0, /* waits for state_flag == 6 and triggers SFX 0x16A */
    COFFIN_SUBSTATE_1 = 1, /* shakes lid, spawns dust for 90 frames, triggers SFX 0x16B */
    COFFIN_SUBSTATE_2 = 2, /* primary parabolic launch, 16-particle burst, SFX 0x16C */
    COFFIN_SUBSTATE_3 = 3, /* secondary bounce arc, 32-particle burst, SFX 0x16D */
    COFFIN_SUBSTATE_4 = 4, /* resets lid position and rotation to resting pose */
    COFFIN_SUBSTATE_5 = 5  /* delegates to WorldDoor_Leaf_0004 */
} CoffinCoverSubstate;

/* Two-byte slot inside the hierarchical object state stack. */
typedef struct CoffinStateSlot {
    u8 counter;
    u8 state;
} CoffinStateSlot;

/* Linked room descriptor holding the active state word at offset 0x04. */
typedef struct CoffinRoomLink {
    u32 header;
    u32 state_word;
} CoffinRoomLink;

/* Renderable 3D figure node allocated for the sliding coffin lid. */
typedef struct CoffinCryptFigure {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x14];
    u32 draw_flags;
    u8 pad_1C[0x08];
    u32 map_color;
    u8 pad_28[0x14];
    void *dlist_offset;
    s32 work_mem;
    u8 pad_44[0x0C];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[0x12];
    void *world_handle;
} CoffinCryptFigure;

/* Coffin crypt cover object tracking state stack, motion, and figure handle. */
typedef struct CoffinCryptObject {
    u16 flags_lo;
    u16 flags_hi;
    u32 attributes;
    CoffinStateSlot state_stack[3];
    s16 state_depth;
    CoffinObjectCallback callback;
    u8 pad_14[0x10];
    CoffinCryptFigure *figure;
    u8 pad_28[0x0C];
    Vec3f saved_pos;
    u32 frame_counter;
    f32 elapsed_time;
    CoffinObjectCallback saved_callback;
    u8 pad_4C[0x18];
    s32 state_flag;
    void *room_handle;
    u8 pad_6C[0x04];
    CoffinRoomLink *room_link;
} CoffinCryptObject;

/* Particle sprite transform fields accessed via UiSprite_Step_0160. */
typedef struct CoffinSpriteData {
    u8 pad_00[0x50];
    Vec3f pos;
    u8 pad_5C[0x0C];
    f32 scale_x;
    f32 scale_y;
} CoffinSpriteData;

/* Particle velocity state attached to sprite instances via UiSprite_Step_0162. */
typedef struct CoffinParticleVel {
    u8 pad_00[0x08];
    Vec3f vel;
} CoffinParticleVel;

/* Read-only 32-bit word view over gGameState fields copied into figure nodes. */
typedef struct CoffinGameStateView {
    u8 pad_00[0x7C];
    u32 map_color;
    u8 pad_80[0x2A8C];
    u32 draw_flags;
} CoffinGameStateView;

#endif /* STAGE_COFFIN_CRYPT_H */
