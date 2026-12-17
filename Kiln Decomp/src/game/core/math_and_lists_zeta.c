/* Hierarchical node color keyframe evaluation, unpacking, and blending helpers. */

#include "game_api.h"
#include "core/math_and_lists_zeta.h"

static u32 **CoreMath_WorkStreamCur(void) {
    void *mem = gWorkMem_0032;
    return mem;
}

static u32 **CoreMath_WorkStreamNext(void) {
    void *mem = gWorkMem_0033;
    return mem;
}

static f32 *CoreMath_WorkBlendSlot(void) {
    void *mem = &gWorkMem_0030;
    return mem;
}

static Vec3s *CoreMath_SelectNodeColor(CvlColorNode *node, s32 use_secondary) {
    return use_secondary ? &node->secondary_color : &node->primary_color;
}

static void CoreMath_ApplyUnpackedColor(void *node_ptr, s32 flag_mask, void *blend_ptr,
                                        s32 use_secondary, s32 always_advance) {
    CvlColorNode *node = node_ptr;
    f32 *blend = blend_ptr;
    u32 **cur_slot = CoreMath_WorkStreamCur();
    Vec3s unpacked_color;

    if ((flag_mask == 0) || (node->flags & flag_mask)) {
        Vec3s *target = CoreMath_SelectNodeColor(node, use_secondary);
        CoreMath_Math_0104(target, *blend, target,
                           Color_UnpackRgba5551ToRgb16(&unpacked_color, *cur_slot));
        if (!always_advance) {
            (*cur_slot)++;
        }
    }
    if (always_advance) {
        (*cur_slot)++;
    }
}

static void CoreMath_ApplyStreamLerp(void *node_ptr, s32 flag_mask, void *blend_ptr,
                                     s32 use_secondary, s32 always_advance) {
    CvlColorNode *node = node_ptr;
    f32 *blend = blend_ptr;
    u32 **cur_slot = CoreMath_WorkStreamCur();
    u32 **next_slot = CoreMath_WorkStreamNext();

    if ((flag_mask == 0) || (node->flags & flag_mask)) {
        Vec3s *target = CoreMath_SelectNodeColor(node, use_secondary);
        CoreMath_Step_0105(target, *blend, *cur_slot, *next_slot);
        if (!always_advance) {
            (*cur_slot)++;
            (*next_slot)++;
        }
    }
    if (always_advance) {
        (*cur_slot)++;
        (*next_slot)++;
    }
}

static void CoreMath_ApplyBlendedStreamLerp(void *node_ptr, s32 flag_mask, void *blend_ptr,
                                            s32 use_secondary, s32 always_advance) {
    CvlColorNode *node = node_ptr;
    f32 *blend = blend_ptr;
    u32 **cur_slot = CoreMath_WorkStreamCur();
    u32 **next_slot = CoreMath_WorkStreamNext();
    f32 *track_blend = CoreMath_WorkBlendSlot();
    Vec3s lerped_color;

    if ((flag_mask == 0) || (node->flags & flag_mask)) {
        Vec3s *target = CoreMath_SelectNodeColor(node, use_secondary);
        CoreMath_Math_0104(target, *blend, target,
                           CoreMath_Step_0105(&lerped_color, *track_blend, *cur_slot, *next_slot));
        if (!always_advance) {
            (*cur_slot)++;
            (*next_slot)++;
        }
    }
    if (always_advance) {
        (*cur_slot)++;
        (*next_slot)++;
    }
}

void CoreMath_Leaf_0123(void *node_root, s32 flag_mask, void *color_stream) {
    *CoreMath_WorkStreamCur() = color_stream;
    CoreMath_Leaf_0102(node_root, CoreMath_Step_0122, &flag_mask, color_stream);
}

void CoreMath_Step_0124(void *node_ptr, s32 flag_mask, void *blend_ptr) {
    CoreMath_ApplyUnpackedColor(node_ptr, flag_mask, blend_ptr, 1, 0);
}

void CoreMath_Leaf_0125(void *node_root, s32 flag_mask, void *color_stream) {
    *CoreMath_WorkStreamCur() = color_stream;
    CoreMath_Leaf_0102(node_root, CoreMath_Step_0124, &flag_mask, color_stream);
}

void CoreMath_Step_0126(void *node_ptr, s32 flag_mask, void *blend_ptr) {
    CoreMath_ApplyUnpackedColor(node_ptr, flag_mask, blend_ptr, 0, 1);
}

void CoreMath_Leaf_0127(void *node_root, s32 flag_mask, void *color_stream) {
    *CoreMath_WorkStreamCur() = color_stream;
    CoreMath_Leaf_0102(node_root, CoreMath_Step_0126, &flag_mask, color_stream);
}

void CoreMath_Step_0128(void *node_ptr, s32 flag_mask, void *blend_ptr) {
    CoreMath_ApplyUnpackedColor(node_ptr, flag_mask, blend_ptr, 1, 1);
}

void CoreMath_Leaf_0129(void *node_root, s32 flag_mask, void *color_stream) {
    *CoreMath_WorkStreamCur() = color_stream;
    CoreMath_Leaf_0102(node_root, CoreMath_Step_0128, &flag_mask, color_stream);
}

void CoreMath_Step_0130(void *node_ptr, s32 flag_mask, void *blend_ptr) {
    CoreMath_ApplyStreamLerp(node_ptr, flag_mask, blend_ptr, 0, 0);
}

void CoreMath_Leaf_0131(void *node_root, s32 flag_mask, f32 blend, void *cur_stream, void *next_stream) {
    *CoreMath_WorkStreamCur() = cur_stream;
    *CoreMath_WorkStreamNext() = next_stream;
    CoreMath_Leaf_0102(node_root, CoreMath_Step_0130, &flag_mask, &blend);
}

void CoreMath_Step_0132(void *node_ptr, s32 flag_mask, void *blend_ptr) {
    CoreMath_ApplyStreamLerp(node_ptr, flag_mask, blend_ptr, 1, 0);
}

void CoreMath_Leaf_0133(void *node_root, s32 flag_mask, void *cur_stream, void *next_stream) {
    *CoreMath_WorkStreamCur() = cur_stream;
    *CoreMath_WorkStreamNext() = next_stream;
    CoreMath_Leaf_0102(node_root, CoreMath_Step_0132, &flag_mask, cur_stream);
}

void CoreMath_Step_0134(void *node_ptr, s32 flag_mask, void *blend_ptr) {
    CoreMath_ApplyStreamLerp(node_ptr, flag_mask, blend_ptr, 0, 1);
}

void CoreMath_Leaf_0135(void *node_root, s32 flag_mask, void *cur_stream, void *next_stream) {
    *CoreMath_WorkStreamCur() = cur_stream;
    *CoreMath_WorkStreamNext() = next_stream;
    CoreMath_Leaf_0102(node_root, CoreMath_Step_0134, &flag_mask, cur_stream);
}

void CoreMath_Step_0136(void *node_ptr, s32 flag_mask, void *blend_ptr) {
    CoreMath_ApplyStreamLerp(node_ptr, flag_mask, blend_ptr, 1, 1);
}

void CoreMath_Leaf_0137(void *node_root, s32 flag_mask, void *cur_stream, void *next_stream) {
    *CoreMath_WorkStreamCur() = cur_stream;
    *CoreMath_WorkStreamNext() = next_stream;
    CoreMath_Leaf_0102(node_root, CoreMath_Step_0136, &flag_mask, cur_stream);
}

f32 CoreMath_Leaf_0138(void *track_ptr, void *out_cur_ptr, void *out_next_ptr) {
    CvlColorTrack *track = track_ptr;
    u32 **out_cur = out_cur_ptr;
    u32 **out_next = out_next_ptr;
    f32 progress = (f32)track->elapsed / (f32)track->duration;
    u8 stride = track->stride;
    u32 *cur_frame = track->keyframes + ((u32)track->keyframe_index * (u32)stride);

    *out_cur = cur_frame;
    if ((cur_frame[stride - 1] & CVL_COLOR_KEYFRAME_LOOP_BIT) != 0U) {
        *out_next = track->keyframes;
    } else {
        *out_next = cur_frame + stride;
    }
    return progress;
}

void CoreMath_Step_0139(void *track_ptr, s32 flag_mask) {
    u32 *cur_frame;
    u32 *next_frame;
    f32 progress = CoreMath_Leaf_0138(track_ptr, &cur_frame, &next_frame);

    CoreMath_Leaf_0131(track_ptr, flag_mask, progress, cur_frame, next_frame);
}

void CoreMath_Step_0140(void *track_ptr, s32 flag_mask) {
    u32 *cur_frame;
    u32 *next_frame;

    CoreMath_Leaf_0138(track_ptr, &cur_frame, &next_frame);
    CoreMath_Leaf_0133(track_ptr, flag_mask, cur_frame, next_frame);
}

void CoreMath_Step_0141(void *track_ptr, s32 flag_mask) {
    u32 *cur_frame;
    u32 *next_frame;

    CoreMath_Leaf_0138(track_ptr, &cur_frame, &next_frame);
    CoreMath_Leaf_0135(track_ptr, flag_mask, cur_frame, next_frame);
}

void CoreMath_Step_0142(void *track_ptr, s32 flag_mask) {
    u32 *cur_frame;
    u32 *next_frame;

    CoreMath_Leaf_0138(track_ptr, &cur_frame, &next_frame);
    CoreMath_Leaf_0137(track_ptr, flag_mask, cur_frame, next_frame);
}

void CoreMath_Step_0143(void *node_ptr, s32 flag_mask, void *blend_ptr) {
    CoreMath_ApplyBlendedStreamLerp(node_ptr, flag_mask, blend_ptr, 0, 0);
}

void CoreMath_Math_0144(void *track_ptr, void *node_root, f32 blend) {
    *CoreMath_WorkBlendSlot() = CoreMath_Leaf_0138(track_ptr, gWorkMem_0032, gWorkMem_0033);
    CoreMath_Leaf_0102(node_root, CoreMath_Step_0143, track_ptr, &blend);
}

void CoreMath_Step_0145(void *node_ptr, s32 flag_mask, void *blend_ptr) {
    CoreMath_ApplyBlendedStreamLerp(node_ptr, flag_mask, blend_ptr, 1, 0);
}

void CoreMath_Math_0146(void *track_ptr, void *node_root, f32 blend) {
    *CoreMath_WorkBlendSlot() = CoreMath_Leaf_0138(track_ptr, gWorkMem_0032, gWorkMem_0033);
    CoreMath_Leaf_0102(node_root, CoreMath_Step_0145, track_ptr, &blend);
}

void CoreMath_Step_0147(void *node_ptr, s32 flag_mask, void *blend_ptr) {
    CoreMath_ApplyBlendedStreamLerp(node_ptr, flag_mask, blend_ptr, 0, 1);
}

void CoreMath_Math_0148(void *track_ptr, void *node_root, f32 blend) {
    *CoreMath_WorkBlendSlot() = CoreMath_Leaf_0138(track_ptr, gWorkMem_0032, gWorkMem_0033);
    CoreMath_Leaf_0102(node_root, CoreMath_Step_0147, track_ptr, &blend);
}
