/* Tree-based node attribute/color/vector interpolation and keyframe animation helpers. */
#include "game_api.h"
#include "core/math_and_lists_theta.h"
#include <string.h>

void CoreMath_Math_0175(s32 anim_ctx, s32 root_node, s32 mask) {
    s32 start_frame = 0;
    s32 end_frame = 0;
    s32 step_data = 0;
    void *anim_ptr = NULL;
    void *root_ptr = NULL;
    void *mask_ptr = NULL;

    memcpy(&anim_ptr, &anim_ctx, sizeof(s32));
    memcpy(&root_ptr, &root_node, sizeof(s32));
    memcpy(&mask_ptr, &mask, sizeof(s32));
    gWorkMem_0030 = CoreMath_Leaf_0169(anim_ptr, &start_frame, &end_frame);
    CoreMath_Leaf_0102(root_ptr, CoreMath_Step_0174, mask_ptr, &step_data);
}

void CoreMath_Step_0176(void *node_arg, s32 mask, void *data_arg) {
    CvlThetaNode *node = node_arg;
    s32 *data = data_arg;
    Vec3f interp_vec;
    u8 *start_ptr = NULL;
    u8 *end_ptr = NULL;

    memcpy(&start_ptr, &gWorkMem_0031[0], sizeof(s32));
    memcpy(&end_ptr, &gWorkMem_0031[4], sizeof(s32));
    if ((mask == 0) || (node->active_mask & mask)) {
        CoreMath_Leaf_0154(&node->pos, *data, &node->pos,
            CoreMath_Step_0155(&interp_vec, gWorkMem_0030, start_ptr, end_ptr));
    }
    start_ptr += 8;
    end_ptr += 8;
    memcpy(&gWorkMem_0031[0], &start_ptr, sizeof(s32));
    memcpy(&gWorkMem_0031[4], &end_ptr, sizeof(s32));
}

void CoreMath_Math_0177(s32 anim_ctx, s32 root_node, s32 mask) {
    s32 start_frame = 0;
    s32 end_frame = 0;
    s32 step_data = 0;
    void *anim_ptr = NULL;
    void *root_ptr = NULL;
    void *mask_ptr = NULL;

    memcpy(&anim_ptr, &anim_ctx, sizeof(s32));
    memcpy(&root_ptr, &root_node, sizeof(s32));
    memcpy(&mask_ptr, &mask, sizeof(s32));
    gWorkMem_0030 = CoreMath_Leaf_0169(anim_ptr, &start_frame, &end_frame);
    CoreMath_Leaf_0102(root_ptr, CoreMath_Step_0176, mask_ptr, &step_data);
}

void *CoreMath_Leaf_0178(void *out_arg, void *packed_arg) {
    Vec3f *out = out_arg;
    CvlThetaPackedVec *packed = packed_arg;
    u32 mid_bits;

    out->x = (f32)((f64)(f32)(packed->word0 >> 12) * (f64)gStaticData_0557);
    mid_bits = (packed->word1 >> 24) | (u32)((packed->word0 << 20) >> 12);
    out->y = (f32)((f64)(f32)mid_bits * (f64)gStaticData_0557);
    out->z = (f32)((f64)(f32)((s32)(packed->word1 << 8) >> 12) * (f64)gStaticData_0557);
    return out;
}

void *CoreMath_Leaf_0179(void *dst_arg, void *src_arg) {
    Vec3f *dst = dst_arg;
    Vec3f *src = src_arg;

    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
    return dst;
}

void *CoreMath_Leaf_0180(void *out_arg, f32 weight, void *start_arg, void *end_arg) {
    Vec3f *out = out_arg;
    Vec3f *start = start_arg;
    Vec3f *end = end_arg;

    out->x = start->x + ((end->x - start->x) * weight);
    out->y = start->y + ((end->y - start->y) * weight);
    out->z = start->z + ((end->z - start->z) * weight);
    return out;
}

void *CoreMath_Step_0181(void *out_arg, f32 weight, void *packed_start, void *packed_end) {
    Vec3f *out = out_arg;
    Vec3f end_vec;

    CoreMath_Leaf_0178(out, packed_start);
    CoreMath_Leaf_0180(out, weight, out, CoreMath_Leaf_0178(&end_vec, packed_end));
    return out;
}

void CoreMath_Leaf_0182(void *rgba_arg, f32 weight, u8 target) {
    u8 *rgba = rgba_arg;
    s32 i;

    for (i = 0; i < 4; i++) {
        s32 cur = rgba[i];
        rgba[i] = (u8)(s32)((f32)cur + ((f32)((s32)target - cur) * weight));
    }
}

void CoreMath_Leaf_0183(void *node_arg, s32 slot) {
    CvlThetaNode *node = node_arg;

    node->active_mask |= (u16)(0x800 >> slot);
}

void CoreMath_Leaf_0184(void *node_arg, s32 slot) {
    CvlThetaNode *node = node_arg;

    node->active_mask &= (u16)~(0x800 >> slot);
}

void CoreMath_Step_0185(void *node_arg, s32 slot, s32 mask) {
    CvlThetaNode *node = node_arg;
    u16 filter = (u16)(mask & 0xFFFF);

    while (node != NULL) {
        if ((filter == 0) || (node->active_mask & filter)) {
            node->active_mask |= (u16)(0x800 >> slot);
        }
        if (node->first_child != NULL) {
            CoreMath_Step_0185(node->first_child, slot, filter);
        }
        if (node->type_flags & 0x800) {
            break;
        }
        node = node->next_sibling;
    }
}

void CoreMath_Step_0186(void *node_arg, s32 slot, s32 mask) {
    CvlThetaNode *node = node_arg;
    u16 filter = (u16)(mask & 0xFFFF);

    while (node != NULL) {
        if ((filter == 0) || (node->active_mask & filter)) {
            node->active_mask &= (u16)~(0x800 >> slot);
        }
        if (node->first_child != NULL) {
            CoreMath_Step_0186(node->first_child, slot, filter);
        }
        if (node->type_flags & 0x800) {
            break;
        }
        node = node->next_sibling;
    }
}

void CoreMath_Leaf_0187(void *node_arg, s32 slot, s32 value) {
    CvlThetaNode *node = node_arg;

    node->active_mask |= (u16)(0x800 >> slot);
    node->slot_words[slot] = value;
}

void CoreMath_Step_0188(void *node_arg, s32 slot, s32 value, u8 mask) {
    CvlThetaNode *node = node_arg;
    u16 filter = mask;

    while (node != NULL) {
        if ((filter == 0) || (node->active_mask & filter)) {
            node->active_mask |= (u16)(0x800 >> slot);
            node->slot_words[slot] = value;
        }
        if (node->first_child != NULL) {
            CoreMath_Step_0188(node->first_child, slot, value, (u8)filter);
        }
        if (node->type_flags & 0x800) {
            break;
        }
        node = node->next_sibling;
    }
}

void *CoreMath_Step_0189(void *node_arg, s32 slot, void *values_arg, u8 mask) {
    CvlThetaNode *node = node_arg;
    s32 *cursor = values_arg;
    u16 filter = mask;

    while (node != NULL) {
        if ((filter == 0) || (node->active_mask & filter)) {
            node->active_mask |= (u16)(0x800 >> slot);
            node->slot_words[slot] = *cursor;
            cursor++;
        }
        if (node->first_child != NULL) {
            cursor = CoreMath_Step_0189(node->first_child, slot, cursor, (u8)filter);
        }
        if (node->type_flags & 0x800) {
            break;
        }
        node = node->next_sibling;
    }
    return cursor;
}

void CoreMath_Step_0190(void *node_arg, s32 slot, u8 target, s32 mask) {
    CvlThetaNode *node = node_arg;
    u16 filter = (u16)(mask & 0xFFFF);
    f32 weight;

    weight = gWorkMem_0418;
    while (node != NULL) {
        if ((filter == 0) || (node->active_mask & filter)) {
            node->active_mask |= (u16)(0x800 >> slot);
            CoreMath_Leaf_0182(&node->slot_words[slot], weight, target);
        }
        if (node->first_child != NULL) {
            CoreMath_Step_0190(node->first_child, slot, target, filter);
        }
        if (node->type_flags & 0x800) {
            break;
        }
        node = node->next_sibling;
    }
}

void CoreMath_Math_0191(f32 weight, s32 target, u16 mask) {
    if (weight < 0.0f) {
        weight = 0.0f;
    }
    if (weight > 1.0f) {
        weight = 1.0f;
    }
    gWorkMem_0418 = weight;
    CoreMath_Step_0190(NULL, 0, (u8)target, mask);
}

void *CoreMath_Step_0192(void *node_arg, s32 slot, void *values_arg, s32 mask) {
    CvlThetaNode *node = node_arg;
    u32 *cursor = values_arg;
    u16 filter = (u16)(mask & 0xFFFF);
    f32 weight;

    weight = gWorkMem_0418;
    while (node != NULL) {
        if ((filter == 0) || (node->active_mask & filter)) {
            u32 target = *cursor;
            cursor++;
            node->active_mask |= (u16)(0x800 >> slot);
            CoreMath_Leaf_0182(&node->slot_words[slot], weight, (u8)target);
        }
        if (node->first_child != NULL) {
            cursor = CoreMath_Step_0192(node->first_child, slot, cursor, filter);
        }
        if (node->type_flags & 0x800) {
            break;
        }
        node = node->next_sibling;
    }
    return cursor;
}

void CoreMath_Math_0193(f32 weight, s32 target, u16 mask) {
    if (weight < 0.0f) {
        weight = 0.0f;
    }
    if (weight > 1.0f) {
        weight = 1.0f;
    }
    gWorkMem_0418 = weight;
    CoreMath_Step_0192(NULL, 0, &target, mask);
}

void CoreMath_Step_0194(void *node_arg, s32 slot, s16 value, s32 mask) {
    CvlThetaNode *node = node_arg;
    u16 filter = (u16)(mask & 0xFFFF);

    while (node != NULL) {
        if ((filter == 0) || (node->active_mask & filter)) {
            node->slot_shorts[slot] = value;
        }
        if (node->first_child != NULL) {
            CoreMath_Step_0194(node->first_child, slot, value, filter);
        }
        if (node->type_flags & 0x800) {
            break;
        }
        node = node->next_sibling;
    }
}

void *CoreMath_Step_0195(void *node_arg, s32 slot, void *values_arg, s32 mask) {
    CvlThetaNode *node = node_arg;
    s16 *cursor = values_arg;
    u16 filter = (u16)(mask & 0xFFFF);

    while (node != NULL) {
        if ((filter == 0) || (node->active_mask & filter)) {
            node->slot_shorts[slot] = *cursor;
            cursor++;
        }
        if (node->first_child != NULL) {
            cursor = CoreMath_Step_0195(node->first_child, slot, cursor, filter);
        }
        if (node->type_flags & 0x800) {
            break;
        }
        node = node->next_sibling;
    }
    return cursor;
}

void CoreMath_Step_0196(void *state_arg, s32 stride, u16 mask) {
    CvlInterpState *state = state_arg;

    CoreObj_Leaf_0010(state, 12);
    state->stride = (u8)stride;
    state->group_mask = (u8)mask;
}

void CoreMath_Leaf_0197(void *state_arg, void *keyframes_arg, f32 rate) {
    CvlInterpState *state = state_arg;
    u32 *keyframes = keyframes_arg;
    u8 scaled_rate;
    u32 duration;

    state->keyframes = keyframes;
    scaled_rate = (u8)(s32)(rate * 16.0f);
    state->speed = scaled_rate;
    state->flags = 0;
    state->state_pad = 0;
    state->progress = 0;
    state->keyframe_index = 0;
    duration = (((keyframes[state->stride - 1] & 0xFFU) * scaled_rate) + 7U) >> 4;
    if ((duration & 0xFFU) == 0U) {
        duration = 1U;
    }
    state->duration = (u8)duration;
}

void CoreMath_Step_0198(void *state_arg, void *keyframes_arg) {
    CvlInterpState *state = state_arg;
    u8 saved_stride = state->stride;

    state->stride = 2;
    CoreMath_Leaf_0197(state, keyframes_arg, 1.0f);
    state->stride = saved_stride;
    state->flags |= 0x02U;
}

void CoreMath_Math_0199(void *state_arg, void *out_color_arg) {
    CvlInterpState *state = state_arg;
    u32 *out_color = out_color_arg;
    u32 *keyframes = state->keyframes;
    u32 *curr;
    u32 *next;
    f32 weight = (f32)state->progress / (f32)state->duration;
    u8 saved_stride = state->stride;

    state->stride = 2;
    curr = keyframes + (state->keyframe_index * 2);
    next = curr + 2;
    if (curr[1] & 0x40000000U) {
        next = keyframes;
    }
    *out_color = curr[0];
    CoreMath_Leaf_0182(out_color, weight, (u8)next[0]);
    u32 keyframes_addr = 0;
    memcpy(&keyframes_addr, &keyframes, sizeof(s32));
    CoreMath_Leaf_0038(state, (u8)keyframes_addr, state->stride);
    state->stride = saved_stride;
}

s32 CoreMath_Math_0200(void *state_arg, s32 slot, void *target_node_arg) {
    CvlInterpState *state = state_arg;
    f32 weight = (f32)state->progress / (f32)state->duration;
    u32 *keyframes = state->keyframes;
    u32 keyframes_addr = 0;

    memcpy(&keyframes_addr, &keyframes, sizeof(s32));
    if (state->flags & 0x02U) {
        u8 saved_stride = state->stride;
        u32 *curr = keyframes + (state->keyframe_index * 2);
        u32 *next = curr + 2;
        s32 result;

        state->stride = 2;
        if (curr[1] & 0x40000000U) {
            next = keyframes;
        }
        CoreMath_Step_0188(target_node_arg, slot, (s32)curr[0], state->group_mask);
        CoreMath_Math_0191(weight, (s32)next[0], state->group_mask);
        result = CoreMath_Leaf_0038(state, (u8)keyframes_addr, state->stride);
        state->stride = saved_stride;
        return result;
    } else {
        u8 stride = state->stride;
        u32 *curr = keyframes + (state->keyframe_index * stride);
        u32 *next = curr + stride;

        if (curr[stride - 1] & 0x40000000U) {
            next = keyframes;
        }
        CoreMath_Step_0189(target_node_arg, slot, curr, state->group_mask);
        CoreMath_Math_0193(weight, (s32)next[0], state->group_mask);
        return CoreMath_Leaf_0038(state, (u8)keyframes_addr, state->stride);
    }
}
