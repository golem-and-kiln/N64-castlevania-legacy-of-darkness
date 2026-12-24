#ifndef WORLD_SCENE_AND_COLLISION_CORE_H
#define WORLD_SCENE_AND_COLLISION_CORE_H

#include "common.h"
#include "types/cvl_math.h"

#define WORLD_COL_SEG06_OFF_03DFB8 0x0603DFB8U

/* Packed RGBA color with direct access to the trailing alpha byte. */
typedef union WorldColRgba {
    u32 rgba;
    struct {
        u8 r;
        u8 g;
        u8 b;
        u8 a;
    } ch;
} WorldColRgba;

/* Scene-effect figure node layout used by world collision/effect handlers. */
typedef struct SceneAndCollisionWorldColFigure {
    s16 flags0;
    u16 flags2;
    u8 pad_04[0x14];
    WorldColRgba color0;
    WorldColRgba color1;
    WorldColRgba color2;
    WorldColRgba color3;
    u16 frame_idx;
    u8 pad_2A[0x0A];
    u32 dl_offset_34;
    u8 pad_38[0x04];
    u32 dl_offset_3C;
    u8 pad_40[0x10];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[0x06];
    Vec3f scale;
    u8 pad_74[0x34];
    u8 extra_a8[0x10];
} SceneAndCollisionWorldColFigure;

/* Effect object node passed to world collision/effect update callbacks. */
typedef struct WorldColEffectNode {
    u8 pad_00[0x0E];
    u16 timer;
    u8 pad_10[0x0C];
    SceneAndCollisionWorldColFigure *figure;
    u8 pad_20[0x54];
    u8 phase;
    u8 pad_75[3];
} WorldColEffectNode;

/* Per-instance sprite/figure sub-effect state block. */
typedef struct WorldColEffectWork {
    u8 pad_00[4];
    SceneAndCollisionWorldColFigure *figs[6];
    f32 scales[2];
    s16 delays[6];
} WorldColEffectWork;

/* Segment 0x06 animation header slice. */
typedef struct SceneAndCollisionWorldColSeg06Header {
    u8 pad_00[6];
    u16 frame_count;
} SceneAndCollisionWorldColSeg06Header;

typedef void (*WorldColPhaseFn)(void *);

/* Sub-effect figure slot indices in WorldColEffectWork::figs. */
typedef enum WorldColSlotIndex {
    WORLD_COL_SLOT_0 = 0,
    WORLD_COL_SLOT_1 = 1,
    WORLD_COL_SLOT_2 = 2,
    WORLD_COL_SLOT_3 = 3,
    WORLD_COL_SLOT_4 = 4,
    WORLD_COL_SLOT_5 = 5,
    WORLD_COL_SLOT_COUNT = 6
} WorldColSlotIndex;

#endif /* WORLD_SCENE_AND_COLLISION_CORE_H */
