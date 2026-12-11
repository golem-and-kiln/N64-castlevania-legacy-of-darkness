#ifndef CORE_MATH_AND_LISTS_IOTA_H
#define CORE_MATH_AND_LISTS_IOTA_H

#include "common.h"

/* Compact 8-byte step state configured by CoreMath_Step_0201 and CoreMath_Leaf_0202 */
typedef struct CoreMathStepState {
    u8 field_00;
    u8 field_01;
    u8 scaled_limit;
    u8 field_03;
    u8 field_04;
    u8 step;
    u8 field_06;
    u8 value;
} CoreMathStepState;

#endif /* CORE_MATH_AND_LISTS_IOTA_H */
