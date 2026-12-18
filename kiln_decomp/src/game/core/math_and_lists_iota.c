/* Step state initialization and scaled increment helpers. */

#include "game_api.h"
#include "core/math_and_lists_iota.h"

void CoreMath_Step_0201(void *state_ptr, u16 value) {
    CoreMathStepState *state = state_ptr;

    CoreObj_Leaf_0010(state, 0x10U);
    state->value = (u8)value;
}

void CoreMath_Leaf_0202(void *state_ptr, u8 amount, f32 scale) {
    CoreMathStepState *state = state_ptr;
    u32 scaled = (u32)(scale * 16.0f);
    u8 scaled_byte = (u8)scaled;
    u8 step = (u8)((((u32)amount * (u32)scaled_byte) + 7U) >> 4);

    state->scaled_limit = scaled_byte;
    state->accum_01 = 0U;
    state->accum_04 = 0U;
    state->state_03 = 0U;
    state->phase_00 = 0U;

    if (step == 0U) {
        step = 1U;
    }
    state->step = step;
}
