#ifndef WORLD_DOORS_AND_GATES_BETA_H
#define WORLD_DOORS_AND_GATES_BETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*DoorBetaStateFunc)(void *obj);

typedef enum DoorBetaStageId {
    DOOR_BETA_STAGE_23 = 23,
    DOOR_BETA_STAGE_40 = 40,
    DOOR_BETA_STAGE_41 = 41
} DoorBetaStageId;

typedef enum DoorBetaActionId {
    DOOR_BETA_ACTION_1 = 1,
    DOOR_BETA_ACTION_2 = 2,
    DOOR_BETA_ACTION_3 = 3,
    DOOR_BETA_ACTION_4 = 4,
    DOOR_BETA_ACTION_10 = 10,
    DOOR_BETA_ACTION_11 = 11,
    DOOR_BETA_ACTION_12 = 12,
    DOOR_BETA_ACTION_13 = 13
} DoorBetaActionId;

typedef struct DoorBetaStateSlot {
    u8 step;
    u8 mode;
} DoorBetaStateSlot;

typedef struct DoorBetaConfig {
    u8 pad_00[8];
    u16 flags;
    u16 pad_0A;
} DoorBetaConfig;

typedef struct DoorBetaData {
    u8 pad_00[8];
    DoorBetaConfig *config;
    u8 pad_0C[14];
    u8 active;
    u8 pad_1B[3];
    u8 door_state;
    u8 current_action;
    u8 prev_action;
    u8 pad_21[3];
    u8 mode_flag;
    u8 pad_25[11];
    f32 open_pos;
    u32 pad_34;
    f32 velocity;
    void (*saved_callback)(void *obj);
} DoorBetaData;

typedef struct DoorBetaSpawnData {
    u32 pad_00;
    Vec3f pos;
    u8 pad_10[6];
    u16 yaw;
} DoorBetaSpawnData;

typedef struct DoorBetaModelNode {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    u8 pad_08[8];
    struct DoorBetaModelNode *next_sibling;
    struct DoorBetaModelNode *first_child;
    u8 bytes_18[4];
    u8 pad_1C[8];
    u8 bytes_24[4];
    u8 pad_28[20];
    void *asset_data;
    s32 level_id;
    u8 pad_44[12];
    Vec3f pos;
    u8 pad_5C[24];
    void *anim_data;
} DoorBetaModelNode;

typedef struct DoorBetaObj {
    u16 flags;
    u16 pad_02;
    u32 attributes;
    DoorBetaStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *obj);
    u8 pad_14[16];
    DoorBetaModelNode *model;
    u8 pad_28[12];
    DoorBetaData *data;
    u8 pad_38[48];
    void *collision_handle;
    u32 pad_6C;
    DoorBetaSpawnData *spawn_data;
} DoorBetaObj;

typedef struct DoorBetaModelAssetGroup {
    void *root_asset;
    void *right_asset;
    void *left_asset;
} DoorBetaModelAssetGroup;

#endif /* WORLD_DOORS_AND_GATES_BETA_H */
