#ifndef STAGE_GENERATOR_ETA_H
#define STAGE_GENERATOR_ETA_H

#include "common.h"
#include "types/cvl_math.h"

#define STAGE_LIGHT_MODE_HIDE   1
#define STAGE_LIGHT_MODE_NEXT_A 2
#define STAGE_LIGHT_MODE_NEXT_B 3

typedef void (*StageSkyCallbackFn)(void *);

typedef struct StageAnglePair {
    u16 yaw;
    u16 pitch;
} StageAnglePair;

typedef struct StageLightingEntry {
    u32 colors[3];
    s32 light_colors[2];
    u16 light_angles[2][2];
} StageLightingEntry;

typedef struct StageLightingGroup {
    u16 is_static;
    u16 pad_02;
    StageLightingEntry *entries;
} StageLightingGroup;

typedef struct StageLightingState {
    s32 cur_slot;
    s32 prev_slot;
    f32 blend;
    s32 is_static;
    s32 reserved_10;
    StageLightingEntry *cur_entry;
    s32 fixed_mode;
} StageLightingState;

typedef struct StageSkyModel {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    void *parent;
    void *owner_link;
    void *next_sibling;
    void *first_child;
    void *matrix_ptr;
    void *draw_list;
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    Vec3f scale;
    u32 dlist_phys;
    void *extra_ptr;
    u8 pad_44[20];
    f32 height;
} StageSkyModel;

typedef struct StageSkyObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageSkyModel *model;
    s16 state_index;
    s16 timer;
    void *figure;
    u32 reserved_30;
    StageLightingState light_state;
} StageSkyObject;

typedef struct StageTransform {
    Vec3f pos;
    Vec3s rot;
    s16 pad_12;
} StageTransform;

typedef struct StageTransformNode {
    u8 pad_00[0x50];
    Vec3f pos;
    Vec3s rot;
    s16 pad_62;
} StageTransformNode;

#endif /* STAGE_GENERATOR_ETA_H */
