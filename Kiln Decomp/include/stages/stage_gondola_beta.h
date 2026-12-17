#ifndef STAGE_GONDOLA_BETA_H
#define STAGE_GONDOLA_BETA_H

#include "types/cvl_structs.h"

/* Sub-state record referenced by StageGondolaObject::state_data (0x34). */
typedef struct StageGondolaSubState {
    u8 pad_00[0x1E];
    u8 mode;
    u8 pad_1F[0x11];
    f32 value_30;
} StageGondolaSubState;

/* Stage gondola actor/object layout extending the common node header. */
typedef struct StageGondolaObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    struct CvlObjectNode *parent;
    struct CvlObjectNode *first_child;
    struct CvlObjectNode *next_sibling;
    void *prev_sibling;
    s32 work_param;
    s16 state_index;
    s16 timer;
    void *figure;
    s32 slot_30;
    StageGondolaSubState *state_data;
} StageGondolaObject;

/* Shared stage work record referenced by gWorkMem_0460. */
typedef struct StageGondolaWorkData {
    u8 pad_00[0x54];
    f32 threshold_54;
} StageGondolaWorkData;

#endif /* STAGE_GONDOLA_BETA_H */
