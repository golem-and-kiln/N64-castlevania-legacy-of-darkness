#ifndef STAGE_CLOCK_TOWER_KAPPA_H
#define STAGE_CLOCK_TOWER_KAPPA_H

#include "common.h"

/* Neutral slot indices for selecting a child figure node on a 7-step cycle */
typedef enum ClockTowerNodeSlot {
    CLOCK_TOWER_NODE_SLOT_0 = 0,
    CLOCK_TOWER_NODE_SLOT_1 = 1,
    CLOCK_TOWER_NODE_SLOT_2 = 2,
    CLOCK_TOWER_NODE_SLOT_3 = 3,
    CLOCK_TOWER_NODE_SLOT_4 = 4,
    CLOCK_TOWER_NODE_SLOT_5 = 5,
    CLOCK_TOWER_NODE_SLOT_6 = 6
} ClockTowerNodeSlot;

/* Stage Clock Tower state tracking and dual parameter arrays */
typedef struct ClockTowerStageWork {
    s16 active;
    s16 duration;
    s16 mode;
    s16 sub_mode;
    s16 timer;
    s16 pad_0a;
    s32 values_a[7];
    s32 values_b[7];
} ClockTowerStageWork;

#endif /* STAGE_CLOCK_TOWER_KAPPA_H */
