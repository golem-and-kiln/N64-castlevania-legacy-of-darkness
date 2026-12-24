/* Updates active controller/save slot coordinates and dispatches entry processing. */

#include "game_api.h"
#include "input/controller_and_save_gamma.h"
#include <string.h>

static void *input_save_word_to_ptr(s32 word) {
    void *ptr = NULL;

    memcpy(&ptr, &word, sizeof(word));
    return ptr;
}

void *InputSave_Step_0077(void *state_ptr, void *target_a, s32 target_b, s32 mode) {
    ControllerAndSaveInputSaveEntry *entries = state_ptr;
    InputSaveSlot *active_slot = &entries[0].slots[entries[0].flags & INPUT_SAVE_FLAG_ACTIVE_SLOT];
    InputSaveSlot *result = NULL;
    s32 out_x = 0;
    void *out_y = NULL;
    s16 entry_index;

    CoreMath_Math_0089(input_save_word_to_ptr(active_slot->target_a), active_slot->target_b,
                       &active_slot->out_x, &active_slot->out_y);
    entry_index = CoreMath_Math_0089(target_a, target_b, &out_x, &out_y);

    if ((entries[0].flags & INPUT_SAVE_FLAG_DISABLED) == 0) {
        ControllerAndSaveInputSaveEntry *selected_entry = &entries[entry_index];

        result = CoreMath_Step_0082(selected_entry, out_x, out_y, (f32)mode, CoreMath_Step_0077);
    }

    if (result != NULL) {
        memcpy(&result->target_a, &target_a, sizeof(result->target_a));
        result->target_b = target_b;
    }

    return result;
}
