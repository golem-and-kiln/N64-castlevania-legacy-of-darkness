#ifndef WORLD_SCENE_AND_COLLISION_BETA_H
#define WORLD_SCENE_AND_COLLISION_BETA_H

#include "common.h"

typedef struct WorldColChildSprite {
    u16 kind_id;
    u16 flags;
    u8 pad_04[0x34];
    u32 data_addr;
} WorldColChildSprite;

typedef struct WorldColSceneNode {
    u8 pad_00[0x1C];
    WorldColChildSprite *child;
    u8 pad_20[0x24];
    s32 reset_state;
    u8 pad_48[0x2C];
    u8 state_index;
} WorldColSceneNode;

typedef struct WorldColStateEntry {
    void (*handler)(void *);
} WorldColStateEntry;

#endif /* WORLD_SCENE_AND_COLLISION_BETA_H */
