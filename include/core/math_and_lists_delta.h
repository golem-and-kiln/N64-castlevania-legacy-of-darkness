#ifndef CORE_MATH_AND_LISTS_DELTA_H
#define CORE_MATH_AND_LISTS_DELTA_H

#include "common.h"

/* Cached animation data entry allocated on demand */
typedef struct CoreAnimCacheEntry {
    void *primary;
    void *secondary;
    s32 ttl;
} CoreAnimCacheEntry;

/* Descriptor for a contiguous chunk of animation frame data */
typedef struct CoreAnimChunkDesc {
    s32 entry_count;
    s16 group_id;
    u16 flags;
    u32 *primary_offsets;
    u8 *primary_base;
    u32 *secondary_offsets;
    u8 *secondary_base;
} CoreAnimChunkDesc;

/* Single animation playback channel (0x1C bytes) */
typedef struct CoreAnimChannel {
    u8 flags;
    u8 pad_01[6];
    u8 mask;
    void *track_a;
    void *track_b;
    void *track_c;
    void *anim_table;
    s32 frame_index;
} CoreAnimChannel;

/* Dual-channel animation blender state (0x40 bytes) */
typedef struct CoreAnimPair {
    u8 flags;
    u8 blend_step;
    u8 blend_duration;
    u8 pad_03;
    void (*callback)(void *, s32);
    CoreAnimChannel channels[2];
} CoreAnimPair;

/* Outer blend timing controller wrapping a dual-channel pair (0x48 bytes) */
typedef struct CoreAnimBlendCtrl {
    u16 flags;
    s16 timer;
    s16 duration;
    s16 result;
    CoreAnimPair pair;
} CoreAnimBlendCtrl;

/* Target skeleton/motion state referenced by animation host */
typedef struct CoreAnimTarget {
    u16 pad_00;
    u16 active_mask;
    u8 pad_04[0x54];
    f32 weight;
} CoreAnimTarget;

/* Animation host object holding a pointer to the target state */
typedef struct CoreAnimHost {
    u8 pad_00[0x14];
    CoreAnimTarget *target;
} CoreAnimHost;

/* Active motion slot entry in the global motion slot array (0xB8 bytes) */
typedef struct CoreMotionSlotEntry {
    s16 active;
    u16 flags;
    u8 pad_04[0x40];
    void *slots[29];
} CoreMotionSlotEntry;

typedef s32 (*CoreAnimFilterFn)(s32, s32);
typedef s32 (*CoreAnimPtrFilterFn)(void *, void *);

#endif /* CORE_MATH_AND_LISTS_DELTA_H */
