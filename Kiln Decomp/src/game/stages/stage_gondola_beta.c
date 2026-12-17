/* Gondola beta stage state initialization and threshold checks. */

#include "game_api.h"
#include "stages/stage_gondola_beta.h"
#include <string.h>

static const StageGondolaWorkData *get_gondola_work_data(void) {
    const StageGondolaWorkData *work = NULL;

    memcpy(&work, &gWorkMem_0460,
           sizeof(work) < sizeof(gWorkMem_0460) ? sizeof(work) : sizeof(gWorkMem_0460));
    return work;
}

void StageGondola_Leaf_0053(void *node) {
    StageGondolaObject *obj = node;
    StageGondolaSubState *sub_state = obj->state_data;

    sub_state->mode = 2;
    sub_state->value_30 = 0.0f;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageGondola_Leaf_0054(void) {
}

s32 StageGondola_Leaf_0055(s32 unused) {
    const StageGondolaWorkData *work = get_gondola_work_data();
    f32 value = work->threshold_54;

    (void)unused;
    if ((value > 140.0f) && (value <= 350.0f)) {
        return 1;
    }
    return 0;
}

s32 StageGondola_Leaf_0056(s32 unused) {
    const StageGondolaWorkData *work = get_gondola_work_data();

    (void)unused;
    if (work->threshold_54 > 350.0f) {
        return 1;
    }
    return 0;
}

s32 StageGondola_Leaf_0057(s32 unused) {
    (void)unused;
    if ((gWorkMem_0446 == 1) || (gWorkMem_0446 == 7)) {
        return 0;
    }
    return 1;
}
