#ifndef STAGE_UPPER_ALCOVE_H
#define STAGE_UPPER_ALCOVE_H

#include "common.h"

/* Dispatch indices for the upper alcove state table */
typedef enum StageUpperAlcoveState {
    ALCOVE_STATE_BRIDGE_INIT = 0,
    ALCOVE_STATE_BRIDGE_UPDATE = 1,
    ALCOVE_STATE_CHAIN_SETUP = 2,
    ALCOVE_STATE_CHAIN_INIT = 3,
    ALCOVE_STATE_CHAIN_UPDATE = 4
} StageUpperAlcoveState;

/* Dispatch indices for the upper alcove chain sub-table */
typedef enum StageUpperAlcoveChainState {
    ALCOVE_CHAIN_SETUP = 0,
    ALCOVE_CHAIN_INIT = 1,
    ALCOVE_CHAIN_UPDATE = 2
} StageUpperAlcoveChainState;

/* Callback signature used by upper alcove stage object state handlers */
typedef s32 (*StageUpperAlcoveCallback)(void *node);

/* Stage spawn descriptor referenced from the upper alcove object */
typedef struct StageUpperAlcoveSpawnInfo {
    u8 header_bytes[0x18];
    u16 character_id;
} StageUpperAlcoveSpawnInfo;

/* Extended figure/model instance allocated for upper alcove stage objects */
typedef struct StageUpperAlcoveFigure {
    s16 type_id;
    u16 flags;
    u32 attr_flags;
    void *parent;
    void *owner_link;
    void *next_sibling;
    void *first_child;
    u32 primary_rgba;
    void *draw_list;
    f32 pos_x;
    u32 env_rgba;
    f32 pos_z;
    u8 transform_bytes[0x14];
    void *seg_offset;
    s32 model_param;
    u8 pre_anim_bytes[0x0C];
    u32 anim_state;
    f32 anim_frame;
    u8 post_anim_bytes[0x1C];
    void *anim_handle;
} StageUpperAlcoveFigure;

/* Upper alcove stage object node */
typedef struct StageUpperAlcoveObj {
    s16 flags;
    u16 sub_flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    StageUpperAlcoveCallback callback;
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageUpperAlcoveFigure *figure;
    s16 state_index;
    s16 timer;
    void *model_handle;
    f32 pos_x;
    void *extra_ref;
    u8 body_bytes[0x30];
    void *world_handle;
    u32 reserved_param;
    StageUpperAlcoveSpawnInfo *spawn_info;
} StageUpperAlcoveObj;

#endif /* STAGE_UPPER_ALCOVE_H */
