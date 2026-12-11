#ifndef CORE_MATH_AND_LISTS_GAMMA_H
#define CORE_MATH_AND_LISTS_GAMMA_H

#include "common.h"

/* Dual-value slot payload supporting pointer or integer identifier access */
typedef union CvlAnimSlotValue {
    void *ptr;
    s32 id;
} CvlAnimSlotValue;

/* Header descriptor passed to primary slot initialization */
typedef struct CvlAnimTrackHeader {
    u16 header_type;
    u16 header_flags;
    u16 header_id;
    u16 frame_info;
} CvlAnimTrackHeader;

/* Target descriptor carrying a context word at offset 0x14 */
typedef struct CvlAnimSourceTarget {
    u32 header_words[5];
    CvlAnimSlotValue context;
} CvlAnimSourceTarget;

/* Single animation/motion track slot (0x1C bytes on 32-bit target) */
typedef struct CvlAnimTrackSlot {
    u8 flags;
    u8 blend_counter;
    u8 rate_fixed;
    u8 state_byte_03;
    u8 state_byte_04;
    u8 step_duration;
    u8 entry_index;
    u8 channel_id;
    CvlAnimSlotValue primary;
    CvlAnimSlotValue secondary;
    s32 track_id;
    s32 sub_id;
    s32 aux_id;
} CvlAnimTrackSlot;

/* Dual-slot animation/motion controller */
typedef struct CvlDualAnimController {
    u8 active_flags;
    u8 blend_active;
    s8 mode;
    u8 pad_03;
    s32 owner_data;
    CvlAnimTrackSlot slots[2];
} CvlDualAnimController;

/* ABI-bridging unions for canonical void* / s32 signatures */
typedef union CvlRateBits {
    void *ptr;
    f32 fval;
} CvlRateBits;

typedef union CvlDualHandle {
    s32 raw;
    void *ptr;
} CvlDualHandle;

typedef union CvlPredicateFn {
    void *ptr;
    s32 (*call)(void);
} CvlPredicateFn;

#endif /* CORE_MATH_AND_LISTS_GAMMA_H */
