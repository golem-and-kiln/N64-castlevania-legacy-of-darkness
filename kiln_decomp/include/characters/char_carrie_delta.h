#ifndef CHAR_CARRIE_DELTA_H
#define CHAR_CARRIE_DELTA_H

#include "common.h"
#include "types/cvl_math.h"

/* Color constants (RGBA8888) */
#define CARRIE_COLOR_WHITE        0xFFFFFFFFU
#define CARRIE_COLOR_WHITE_TRANSP 0xFFFFFF00U
#define CARRIE_COLOR_INNER_ENV    0x435AFFFFU
#define CARRIE_COLOR_OUTER_ENV    0x390AFCFFU
#define CARRIE_COLOR_HALO_PRIM    0x8239D84EU
#define CARRIE_COLOR_HALO_ENV     0xB0FFA3FFU
#define CARRIE_COLOR_SPRITE_A_ENV ((0x80U << 24) | 0x0030A0FFU)
#define CARRIE_COLOR_SPRITE_B_ENV 0x5050C0FFU
#define CARRIE_COLOR_SPARK_ENV    0xC8A020FFU

/* Display list builder modes for CharCarrie_Leaf_0078 */
typedef enum CarrieDlistMode {
    CARRIE_DL_MODE_HALO = 1,
    CARRIE_DL_MODE_AURA = 2
} CarrieDlistMode;

/* Color palette indices for spawned spark particles */
typedef enum CarrieSparkColor {
    CARRIE_SPARK_BLUE = 0,
    CARRIE_SPARK_VIOLET = 1,
    CARRIE_SPARK_GOLD = 2
} CarrieSparkColor;

/* N64 F3DEX2 / RDP 64-bit display list command pair */
typedef struct CarrieGfxCmd {
    u32 w0;
    u32 w1;
} CarrieGfxCmd;

/* Display list slot holding per-frame double/triple-buffered command arrays */
typedef struct CarrieBufferSlot {
    void *header;
    CarrieGfxCmd *buffers[4];
} CarrieBufferSlot;

/* Owner record holding active effect display list slots */
typedef struct CarrieBufferOwner {
    u8 pad_00[0x34];
    CarrieBufferSlot *slots[4];
} CarrieBufferOwner;

/* Extended scene/model/sprite node used by Carrie's aura effect */
typedef struct CarrieSceneNode {
    u16 type_flags;
    u16 flags;
    u8 pad_04[0x0C];
    struct CarrieSceneNode *next;
    struct CarrieSceneNode *child;
    u32 prim_color;
    u32 env_color;
    s32 age;
    u8 phase_timer;
    u8 pad_25[2];
    u8 fade_val;
    u16 frame_index;
    u8 pad_2A[0x0A];
    u32 vtx_addr;
    u32 dlist_phys;
    u32 dlist_seg;
    void *matrix_ptr;
    u8 pad_44[0x0C];
    Vec3f vel;
    s16 rot_z;
    u8 pad_5E[0x0A];
    Vec3f scale;
    f32 speed;
} CarrieSceneNode;

/* Main Carrie aura effect state object */
typedef struct CarrieEffectObj {
    u8 pad_00[0x0C];
    u16 tex_coord_a;
    u16 tex_coord_b;
    u8 pad_10[4];
    CarrieBufferOwner *owner;
    u8 pad_18[4];
    CarrieSceneNode *root_node;
    u8 pad_20[0x38];
    s16 aura_phase;
    u8 pad_5A[2];
    f32 base_scale_a;
    f32 base_scale_b;
    u8 pad_64[4];
    s16 pulse_timer;
    s16 pulse_period;
    s16 tex_coord_c;
    u8 pad_6E[2];
    f32 pulse_amp;
    u8 state_count;
} CarrieEffectObj;

#endif /* CHAR_CARRIE_DELTA_H */
