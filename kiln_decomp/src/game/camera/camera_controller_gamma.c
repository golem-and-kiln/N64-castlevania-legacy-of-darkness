/* Camera collision probing, wall-avoidance steering, and turn-assist helpers. */

#include "game_api.h"
#include "camera/camera_controller_gamma.h"

static void Camera_ReadVec3f(const void *src, Vec3f *dst) {
    memcpy(dst, src, sizeof(*dst));
}

static s32 Camera_FloatToBits(f32 val) {
    s32 bits;
    memcpy(&bits, &val, sizeof(bits));
    return bits;
}

static f32 Camera_BitsToFloat(s32 bits) {
    f32 val;
    memcpy(&val, &bits, sizeof(val));
    return val;
}

static void *Camera_WordToPtr(s32 word) {
    void *ptr = NULL;
    memcpy(&ptr, &word, sizeof(word));
    return ptr;
}

static void Camera_ReadProbeEntry(const s32 *words, s32 index,
                                  void **out_obj_a, f32 *out_dist,
                                  void **out_obj_b, Vec3f *out_normal,
                                  Vec3f *out_hit_pos, Vec3f *out_point) {
    s32 base = index * 24;
    if (out_obj_a != NULL) {
        *out_obj_a = Camera_WordToPtr(words[base + 3]);
    }
    if (out_dist != NULL) {
        *out_dist = Camera_BitsToFloat(words[base + 5]);
    }
    if (out_obj_b != NULL) {
        *out_obj_b = Camera_WordToPtr(words[base + 6]);
    }
    if (out_normal != NULL) {
        memcpy(out_normal, &words[base + 7], sizeof(*out_normal));
    }
    if (out_hit_pos != NULL) {
        memcpy(out_hit_pos, &words[base + 11], sizeof(*out_hit_pos));
    }
    if (out_point != NULL) {
        memcpy(out_point, &words[base + 18], sizeof(*out_point));
    }
}

static void Camera_DispatchProbe91(const s32 *w, void *pos, s32 scale_bits, void *out) {
    Camera_Math_0091(
        w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7], w[8], w[9],
        w[10], w[11], w[12], w[13], w[14], w[15], w[16], w[17], w[18], w[19],
        w[20], w[21], w[22], w[23], w[24], w[25], w[26], w[27], w[28], w[29],
        w[30], w[31], w[32], w[33], w[34], w[35], w[36], w[37], w[38], w[39],
        w[40], w[41], w[42], w[43], w[44], w[45], w[46], w[47], w[48], w[49],
        w[50], w[51], w[52], w[53], w[54], w[55], w[56], w[57], w[58], w[59],
        w[60], w[61], w[62], w[63], w[64], w[65], w[66], w[67], w[68], w[69],
        w[70], w[71], w[72], w[73], w[74], w[75], w[76], w[77], w[78], w[79],
        w[80], w[81], w[82], w[83], w[84], w[85], w[86], w[87], w[88], w[89],
        w[90], w[91], w[92], w[93], w[94], w[95], w[96], w[97], w[98], w[99],
        w[100], w[101], w[102], w[103], w[104], w[105], w[106], w[107], w[108], w[109],
        w[110], w[111], w[112], w[113], w[114], w[115], w[116], w[117], w[118], w[119],
        w[120], w[121], w[122], w[123], w[124], w[125], w[126], w[127], w[128], w[129],
        w[130], w[131], w[132], w[133], w[134], w[135], w[136], w[137], w[138], w[139],
        w[140], w[141], w[142], w[143], w[144], w[145], w[146], w[147], w[148], w[149],
        pos, scale_bits, out);
}

static void Camera_DispatchProbe92(const s32 *w, void *out) {
    Camera_Math_0092(
        w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7], w[8], w[9],
        w[10], w[11], w[12], w[13], w[14], w[15], w[16], w[17], w[18], w[19],
        w[20], w[21], w[22], w[23], w[24], w[25], w[26], w[27], w[28], w[29],
        w[30], w[31], w[32], w[33], w[34], w[35], w[36], w[37], w[38], w[39],
        w[40], w[41], w[42], w[43], w[44], w[45], w[46], w[47], w[48], w[49],
        w[50], w[51], w[52], w[53], w[54], w[55], w[56], w[57], w[58], w[59],
        w[60], w[61], w[62], w[63], w[64], w[65], w[66], w[67], w[68], w[69],
        w[70], w[71], w[72], w[73], w[74], w[75], w[76], w[77], w[78], w[79],
        w[80], w[81], w[82], w[83], w[84], w[85], w[86], w[87], w[88], w[89],
        w[90], w[91], w[92], w[93], w[94], w[95], w[96], w[97], w[98], w[99],
        w[100], w[101], w[102], w[103], w[104], w[105], w[106], w[107], w[108], w[109],
        w[110], w[111], w[112], w[113], w[114], w[115], w[116], w[117], w[118], w[119],
        w[120], w[121], w[122], w[123], w[124], w[125], w[126], w[127], w[128], w[129],
        w[130], w[131], w[132], w[133], w[134], w[135], w[136], w[137], w[138], w[139],
        w[140], w[141], w[142], w[143], w[144], w[145], w[146], w[147], w[148], w[149],
        out);
}

static f32 Camera_SelectMinProbeRatio(const CameraProbeGroup *group) {
    f32 best = group->ratios[0];
    s32 i;

    for (i = 1; i < 3; i++) {
        f32 candidate = group->ratios[i];
        if (best == 0.0f) {
            best = candidate;
        } else if (candidate != 0.0f && candidate < best && group->flags[i] == 0) {
            best = candidate;
        }
    }
    return best;
}

s32 Camera_Math_0079(void *origin, void *ray_dir, void *unused) {
    s32 words[150];
    Vec3f unit_dir;
    Vec3f scaled_dir;
    Vec3f probe_offset;
    Vec3f hit_pos;
    Vec3f hit_normal;
    Vec3f pushed_vec;
    Vec3f adjusted_vec;
    Vec3f shifted_point;
    void *obj_a = NULL;
    void *obj_b = NULL;
    Vec3f hit_point;
    f32 ray_len;

    (void)unused;
    if (Archive_Math_0102(&unit_dir, ray_dir) == 0.0f) {
        return 0;
    }

    ray_len = (f32)((f64)Archive_Math_0093(ray_dir) + 0.001);
    Archive_Leaf_0099(&scaled_dir, &unit_dir, ray_len);
    Archive_Leaf_0095(&probe_offset, origin, &scaled_dir);
    GfxRender_Math_0089(origin, &scaled_dir, words, 2);

    if ((words[1] & 0x20000000) == 0) {
        return 0;
    }

    Camera_ReadProbeEntry(words, 1, &obj_a, NULL, &obj_b, NULL, &hit_pos, &hit_point);
    if (Camera_Step_0085(obj_a, obj_b) == 0) {
        return 0;
    }

    Archive_Leaf_0097(&hit_normal, &hit_pos);
    if ((hit_normal.z * scaled_dir.z + scaled_dir.x * hit_normal.x) < 0.0f) {
        Archive_Leaf_0099(&pushed_vec, &hit_pos, 0.001f);
        Archive_Leaf_0095(&pushed_vec, &pushed_vec, &hit_point);
        Archive_Leaf_0096(ray_dir, &pushed_vec, origin);
        return 1;
    }

    Archive_Leaf_0099(&shifted_point, &hit_pos, 0.001f);
    Archive_Leaf_0095(&adjusted_vec, &hit_point, &shifted_point);
    Archive_Leaf_0096(ray_dir, &adjusted_vec, origin);
    return 1;
}

void Camera_Step_0080(void *node, f32 step_scale) {
    CameraActor *actor = node;
    CameraControllerGammaCameraControllerData *ctrl = actor->ctrl;
    s32 result = Camera_Math_0081(&ctrl->base_pos, &ctrl->target_offset, step_scale);

    if (result == 1) {
        Camera_Leaf_0086(node, 1);
    }
}

s32 Camera_Math_0081(void *pos_a, void *pos_b, f32 radius) {
    Vec3f *vec_a = pos_a;
    Vec3f *vec_b = pos_b;
    Vec3f disp_primary;
    Vec3f disp_secondary;
    Vec3f ray_delta;
    Vec3f probe_pos;
    CameraStepRayResult ray_result;
    f64 radius_eps;
    f32 radius_eps_f;
    void *raw_primary = &gStaticData_1657;
    void *raw_secondary = &gStaticData_1658;
    s32 bits_1653;
    s32 bits_1654;
    void *hit_count_ptr;
    s32 hit_count = 0;

    Camera_ReadVec3f(raw_primary, &disp_primary);
    Camera_ReadVec3f(raw_secondary, &disp_secondary);
    Archive_Leaf_0095(&ray_delta, pos_a, pos_b);

    radius_eps = (f64)radius + 0.001;
    radius_eps_f = (f32)radius_eps;
    memcpy(&bits_1653, &gStaticData_1653, sizeof(bits_1653));
    memcpy(&bits_1654, &gStaticData_1654, sizeof(bits_1654));
    GfxRender_Math_0096(&ray_delta,
                        Camera_FloatToBits(radius_eps_f),
                        bits_1653,
                        bits_1654,
                        &ray_result);

    if ((ray_result.flags & 0x8000U) == 0) {
        return 0;
    }

    if (Camera_Step_0085(ray_result.primary.hit_obj_a, ray_result.primary.hit_obj_b) != 0) {
        f32 pen = (f32)(radius_eps - (f64)ray_result.primary.dist);
        f32 proj = (ray_result.primary.scale * (ray_result.primary.normal.z * pen)) +
                   (ray_result.primary.normal.x * pen * ray_result.primary.dir.y);
        if (proj >= 0.0f) {
            Archive_Leaf_0099(&disp_primary, &ray_result.primary.normal, pen);
        }
    }

    if ((ray_result.flags & 0x800U) != 0 &&
        Camera_Step_0085(ray_result.secondary.hit_obj_a, ray_result.secondary.hit_obj_b) != 0) {
        f32 pen = (f32)(radius_eps - (f64)ray_result.secondary.dist);
        f32 proj = (ray_result.secondary.scale * (ray_result.secondary.normal.z * pen)) +
                   (ray_result.secondary.normal.x * pen * ray_result.secondary.dir.y);
        if (proj >= 0.0f) {
            Archive_Leaf_0099(&disp_secondary, &ray_result.secondary.normal, pen);
        }
    }

    probe_pos.x = disp_secondary.x + (vec_a->x + vec_b->x + disp_primary.x);
    probe_pos.y = disp_secondary.y + (vec_a->y + vec_b->y + disp_primary.y);
    probe_pos.z = disp_secondary.z + (vec_a->z + vec_b->z + disp_primary.z);

    hit_count_ptr = Camera_Math_0037(&probe_pos, 5, &kFloatConst_0007);
    memcpy(&hit_count, &hit_count_ptr, sizeof(hit_count));
    if (hit_count < 2) {
        vec_b->x += disp_primary.x + disp_secondary.x;
        vec_b->z += disp_primary.z + disp_secondary.z;
        return 1;
    }

    Archive_Leaf_0096(pos_b, &kFloatConst_0007, pos_a);
    return 1;
}

void Camera_Leaf_0082(void) {
}

void Camera_Math_0083(void *node) {
    CameraActor *actor = node;
    CameraControllerGammaCameraControllerData *ctrl;
    u32 work_flags = 0;
    f32 neg_eps;

    memcpy(&work_flags, gWorkMem_0447, sizeof(work_flags));
    if ((work_flags & 0x10000000U) == 0) {
        return;
    }

    ctrl = actor->ctrl;
    if ((ctrl->flags & 0x40000000U) == 0 || (s32)ctrl->flags < 0) {
        return;
    }

    if (ctrl->mode != 0 && ctrl->mode != 8) {
        return;
    }

    switch (ctrl->state) {
    case CAM_CTRL_STATE_09:
    case CAM_CTRL_STATE_10:
    case CAM_CTRL_STATE_12:
    case CAM_CTRL_STATE_13:
    case CAM_CTRL_STATE_14:
    case CAM_CTRL_STATE_15:
    case CAM_CTRL_STATE_17:
    case CAM_CTRL_STATE_19:
    case CAM_CTRL_STATE_26:
    case CAM_CTRL_STATE_27:
    case CAM_CTRL_STATE_28:
    case CAM_CTRL_STATE_29:
    case CAM_CTRL_STATE_30:
    case CAM_CTRL_STATE_31:
    case CAM_CTRL_STATE_32:
    case CAM_CTRL_STATE_33:
    case CAM_CTRL_STATE_48:
    case CAM_CTRL_STATE_49:
        break;
    case CAM_CTRL_STATE_51: {
        CameraSubTarget *sub = ctrl->sub_target;
        u8 sub_state;

        if (sub == NULL) {
            return;
        }
        sub_state = ctrl->sub_entries[sub->index].state;
        switch (sub_state) {
        case CAM_SUB_STATE_07:
        case CAM_SUB_STATE_08:
        case CAM_SUB_STATE_09:
        case CAM_SUB_STATE_10:
        case CAM_SUB_STATE_12:
        case CAM_SUB_STATE_15:
            break;
        default:
            return;
        }
        break;
    }
    default:
        return;
    }

    Camera_Leaf_0087(node);
    neg_eps = -0.00999999978f;
    memcpy(&gStaticData_1653, &neg_eps, sizeof(gStaticData_1653));
    memcpy(&gStaticData_1654, &neg_eps, sizeof(gStaticData_1654));
    gStaticData_1655 = 0;
    Camera_Step_0068(node, 7.0f);
    Camera_Math_0078(node, 7.0f);
    Camera_Step_0070(node, 7.0f);
    Camera_Step_0075(node, Camera_FloatToBits(7.5f));
    Camera_Step_0080(node, 7.0f);
    Camera_Step_0069(node, 7.0f);
}

f32 Camera_Math_0084(f32 dist, f32 angle_deg, f32 unused, void *out_tan_dist) {
    f32 *out = out_tan_dist;
    f32 scaled = angle_deg * 182.044449f;
    u32 raw_angle;
    s32 angle;
    s16 sin_val;
    s32 cos_val;
    f32 tan_dist;

    (void)unused;
    if (scaled >= 0.0f && scaled < 4294967296.0f) {
        raw_angle = (u32)scaled;
    } else {
        raw_angle = 0xFFFFFFFFU;
    }
    angle = (s32)(raw_angle & 0xFFFFU);
    sin_val = (s16)sins(angle);
    cos_val = coss(angle);

    if (out == NULL) {
        return 0.0f;
    }

    tan_dist = ((sin_val / 32767.0f) / (cos_val / 32767.0f)) * dist;
    *out = tan_dist;
    return tan_dist * 0.75f;
}

s32 Camera_Step_0085(void *obj_a, void *obj_b) {
    u16 *head_a = obj_a;
    s16 *head_b = obj_b;
    u16 kind_a;
    s32 kind_b;

    if (head_a == NULL) {
        return 0;
    }

    kind_a = *head_a & 0xFFU;
    if (kind_a == 4 || kind_a == 0x29 || kind_a == 0x2A || kind_a == 0x2B) {
        return 0;
    }

    if (head_b == NULL || Memory_IsInArenaBounds(obj_b) == 0) {
        return 1;
    }

    kind_b = *head_b & 0x7FF;
    switch (kind_b) {
    case CAM_COLLISION_SKIP_01BC:
    case CAM_COLLISION_SKIP_01BE:
    case CAM_COLLISION_SKIP_01BF:
    case CAM_COLLISION_SKIP_01C2:
    case CAM_COLLISION_SKIP_01C4:
    case CAM_COLLISION_SKIP_01C5:
    case CAM_COLLISION_SKIP_01C7:
    case CAM_COLLISION_SKIP_01C9:
    case CAM_COLLISION_SKIP_01FE:
    case CAM_COLLISION_SKIP_0200:
    case CAM_COLLISION_SKIP_0207:
    case CAM_COLLISION_SKIP_0239:
    case CAM_COLLISION_SKIP_0277:
        return 0;
    default:
        return 1;
    }
}

s32 Camera_Leaf_0086(void *node, s32 mask) {
    CameraActor *actor = node;
    CameraControllerGammaCameraControllerData *ctrl = actor->ctrl;

    ctrl->status_flags |= (u8)mask;
    return 0;
}

s32 Camera_Leaf_0087(void *node) {
    CameraActor *actor = node;

    actor->ctrl->status_flags = 0;
    return 0;
}

s32 Camera_Leaf_0088(void *node, s32 mask) {
    CameraActor *actor = node;

    return (actor->ctrl->status_flags & (mask & 0xFF)) != 0;
}

void Camera_Leaf_0089(void) {
    void *raw_vecs = &kFloatConst_0007;
    f32 *vecs = raw_vecs;
    void *raw_blocks = &gStaticData_1656;
    CameraResetBlock *blocks = raw_blocks;
    s32 i;
    s32 j;

    vecs[0] = 0.0f;
    vecs[1] = 0.0f;
    vecs[2] = 0.0f;
    vecs[3] = 0.0f;
    vecs[4] = 0.0f;
    vecs[5] = 0.0f;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 12; j++) {
            blocks[i].values[j] = 0.0f;
        }
    }
}

void Camera_Math_0090(void *pos_a, void *pos_b, s32 step_a_bits, f32 offset_y,
                      f32 base_y, s32 step_b_bits, f32 delta_y, f32 scale_out,
                      void *out_result) {
    s32 words_center[150];
    s32 words_probe[150];
    Vec3f center_pos;
    Vec3f right_dir;
    Vec3f forward_dir;
    Vec3f ray_start;
    Vec3f ray_end;
    Vec3f ray_delta;
    f32 step_a = Camera_BitsToFloat(step_a_bits);
    f32 step_b = Camera_BitsToFloat(step_b_bits);
    s32 scale_bits = Camera_FloatToBits(scale_out);
    f32 y_shift;

    if (pos_a == NULL || pos_b == NULL || out_result == NULL) {
        return;
    }

    Archive_Leaf_0096(&center_pos, pos_a, pos_a);
    center_pos.y += base_y;
    Archive_Leaf_0104(&right_dir, &gStaticData_0561, &center_pos);
    Archive_Math_0094(&forward_dir, &right_dir, step_a);
    GfxRender_Math_0089(pos_a, &center_pos, words_center, 7);
    Camera_DispatchProbe91(words_center, &center_pos, scale_bits, &gStaticData_1663);

    /* Lower-left probe */
    Archive_Leaf_0095(&ray_start, pos_a, &forward_dir);
    ray_start.y -= offset_y;
    Archive_Math_0094(&ray_end, &right_dir, step_b);
    Archive_Leaf_0095(&ray_end, pos_b, &ray_end);
    y_shift = base_y - delta_y;
    ray_end.y += y_shift;
    Archive_Leaf_0096(&ray_delta, &ray_end, &ray_start);
    GfxRender_Math_0089(&ray_start, &ray_delta, words_probe, 7);
    Camera_DispatchProbe91(words_probe, &center_pos, scale_bits, &gStaticData_1659);
    Camera_DispatchProbe92(words_probe, &gStaticData_1659);

    /* Lower-right probe */
    Archive_Leaf_0096(&ray_start, pos_a, &forward_dir);
    ray_start.y -= offset_y;
    Archive_Math_0094(&ray_end, &right_dir, step_b);
    Archive_Leaf_0096(&ray_end, pos_b, &ray_end);
    ray_end.y += y_shift;
    Archive_Leaf_0096(&ray_delta, &ray_end, &ray_start);
    GfxRender_Math_0089(&ray_start, &ray_delta, words_probe, 7);
    Camera_DispatchProbe91(words_probe, &center_pos, scale_bits, &gStaticData_1661);
    Camera_DispatchProbe92(words_probe, &gStaticData_1661);

    /* Upper-left probe */
    Archive_Leaf_0095(&ray_start, pos_a, &forward_dir);
    ray_start.y += offset_y;
    Archive_Math_0094(&ray_end, &right_dir, step_b);
    Archive_Leaf_0095(&ray_end, pos_b, &ray_end);
    y_shift = base_y + delta_y;
    ray_end.y += y_shift;
    Archive_Leaf_0096(&ray_delta, &ray_end, &ray_start);
    GfxRender_Math_0089(&ray_start, &ray_delta, words_probe, 7);
    Camera_DispatchProbe91(words_probe, &center_pos, scale_bits, &gStaticData_1665);
    Camera_DispatchProbe92(words_probe, &gStaticData_1665);

    /* Upper-right probe */
    Archive_Leaf_0096(&ray_start, pos_a, &forward_dir);
    ray_start.y += offset_y;
    Archive_Math_0094(&ray_end, &right_dir, step_b);
    Archive_Leaf_0096(&ray_end, pos_b, &ray_end);
    ray_end.y += y_shift;
    Archive_Leaf_0096(&ray_delta, &ray_end, &ray_start);
    GfxRender_Math_0089(&ray_start, &ray_delta, words_probe, 7);
    Camera_DispatchProbe91(words_probe, &center_pos, scale_bits, &gStaticData_1667);
    Camera_DispatchProbe92(words_probe, &gStaticData_1667);

    Camera_Math_0093(out_result, &gStaticData_1659, &gStaticData_1661,
                     &gStaticData_1663, &gStaticData_1665, &gStaticData_1667);
}

void Camera_Math_0091(
    s32 w0, s32 w1, s32 w2, s32 w3, s32 w4, s32 w5, s32 w6, s32 w7, s32 w8, s32 w9,
    s32 w10, s32 w11, s32 w12, s32 w13, s32 w14, s32 w15, s32 w16, s32 w17, s32 w18, s32 w19,
    s32 w20, s32 w21, s32 w22, s32 w23, s32 w24, s32 w25, s32 w26, s32 w27, s32 w28, s32 w29,
    s32 w30, s32 w31, s32 w32, s32 w33, s32 w34, s32 w35, s32 w36, s32 w37, s32 w38, s32 w39,
    s32 w40, s32 w41, s32 w42, s32 w43, s32 w44, s32 w45, s32 w46, s32 w47, s32 w48, s32 w49,
    s32 w50, s32 w51, s32 w52, s32 w53, s32 w54, s32 w55, s32 w56, s32 w57, s32 w58, s32 w59,
    s32 w60, s32 w61, s32 w62, s32 w63, s32 w64, s32 w65, s32 w66, s32 w67, s32 w68, s32 w69,
    s32 w70, s32 w71, s32 w72, s32 w73, s32 w74, s32 w75, s32 w76, s32 w77, s32 w78, s32 w79,
    s32 w80, s32 w81, s32 w82, s32 w83, s32 w84, s32 w85, s32 w86, s32 w87, s32 w88, s32 w89,
    s32 w90, s32 w91, s32 w92, s32 w93, s32 w94, s32 w95, s32 w96, s32 w97, s32 w98, s32 w99,
    s32 w100, s32 w101, s32 w102, s32 w103, s32 w104, s32 w105, s32 w106, s32 w107, s32 w108, s32 w109,
    s32 w110, s32 w111, s32 w112, s32 w113, s32 w114, s32 w115, s32 w116, s32 w117, s32 w118, s32 w119,
    s32 w120, s32 w121, s32 w122, s32 w123, s32 w124, s32 w125, s32 w126, s32 w127, s32 w128, s32 w129,
    s32 w130, s32 w131, s32 w132, s32 w133, s32 w134, s32 w135, s32 w136, s32 w137, s32 w138, s32 w139,
    s32 w140, s32 w141, s32 w142, s32 w143, s32 w144, s32 w145, s32 w146, s32 w147, s32 w148, s32 w149,
    void *ref_vec, s32 unused_scale, void *out_ratios) {
    s32 words[150] = {
        w0, w1, w2, w3, w4, w5, w6, w7, w8, w9,
        w10, w11, w12, w13, w14, w15, w16, w17, w18, w19,
        w20, w21, w22, w23, w24, w25, w26, w27, w28, w29,
        w30, w31, w32, w33, w34, w35, w36, w37, w38, w39,
        w40, w41, w42, w43, w44, w45, w46, w47, w48, w49,
        w50, w51, w52, w53, w54, w55, w56, w57, w58, w59,
        w60, w61, w62, w63, w64, w65, w66, w67, w68, w69,
        w70, w71, w72, w73, w74, w75, w76, w77, w78, w79,
        w80, w81, w82, w83, w84, w85, w86, w87, w88, w89,
        w90, w91, w92, w93, w94, w95, w96, w97, w98, w99,
        w100, w101, w102, w103, w104, w105, w106, w107, w108, w109,
        w110, w111, w112, w113, w114, w115, w116, w117, w118, w119,
        w120, w121, w122, w123, w124, w125, w126, w127, w128, w129,
        w130, w131, w132, w133, w134, w135, w136, w137, w138, w139,
        w140, w141, w142, w143, w144, w145, w146, w147, w148, w149
    };
    f32 *ratios = out_ratios;
    s32 i;

    (void)unused_scale;
    for (i = 0; i < 3; i++) {
        void *obj_a;
        void *obj_b;
        f32 dist;

        if ((words[i] & 0x20000000) != 0) {
            Camera_ReadProbeEntry(words, i, &obj_a, &dist, &obj_b, NULL, NULL, NULL);
            if (Camera_Step_0085(obj_a, obj_b) != 0) {
                ratios[i] = dist / Archive_Math_0093(ref_vec);
                continue;
            }
        }
        ratios[i] = 0.0f;
    }
}

void Camera_Math_0092(
    s32 w0, s32 w1, s32 w2, s32 w3, s32 w4, s32 w5, s32 w6, s32 w7, s32 w8, s32 w9,
    s32 w10, s32 w11, s32 w12, s32 w13, s32 w14, s32 w15, s32 w16, s32 w17, s32 w18, s32 w19,
    s32 w20, s32 w21, s32 w22, s32 w23, s32 w24, s32 w25, s32 w26, s32 w27, s32 w28, s32 w29,
    s32 w30, s32 w31, s32 w32, s32 w33, s32 w34, s32 w35, s32 w36, s32 w37, s32 w38, s32 w39,
    s32 w40, s32 w41, s32 w42, s32 w43, s32 w44, s32 w45, s32 w46, s32 w47, s32 w48, s32 w49,
    s32 w50, s32 w51, s32 w52, s32 w53, s32 w54, s32 w55, s32 w56, s32 w57, s32 w58, s32 w59,
    s32 w60, s32 w61, s32 w62, s32 w63, s32 w64, s32 w65, s32 w66, s32 w67, s32 w68, s32 w69,
    s32 w70, s32 w71, s32 w72, s32 w73, s32 w74, s32 w75, s32 w76, s32 w77, s32 w78, s32 w79,
    s32 w80, s32 w81, s32 w82, s32 w83, s32 w84, s32 w85, s32 w86, s32 w87, s32 w88, s32 w89,
    s32 w90, s32 w91, s32 w92, s32 w93, s32 w94, s32 w95, s32 w96, s32 w97, s32 w98, s32 w99,
    s32 w100, s32 w101, s32 w102, s32 w103, s32 w104, s32 w105, s32 w106, s32 w107, s32 w108, s32 w109,
    s32 w110, s32 w111, s32 w112, s32 w113, s32 w114, s32 w115, s32 w116, s32 w117, s32 w118, s32 w119,
    s32 w120, s32 w121, s32 w122, s32 w123, s32 w124, s32 w125, s32 w126, s32 w127, s32 w128, s32 w129,
    s32 w130, s32 w131, s32 w132, s32 w133, s32 w134, s32 w135, s32 w136, s32 w137, s32 w138, s32 w139,
    s32 w140, s32 w141, s32 w142, s32 w143, s32 w144, s32 w145, s32 w146, s32 w147, s32 w148, s32 w149,
    void *out_group) {
    s32 words[150] = {
        w0, w1, w2, w3, w4, w5, w6, w7, w8, w9,
        w10, w11, w12, w13, w14, w15, w16, w17, w18, w19,
        w20, w21, w22, w23, w24, w25, w26, w27, w28, w29,
        w30, w31, w32, w33, w34, w35, w36, w37, w38, w39,
        w40, w41, w42, w43, w44, w45, w46, w47, w48, w49,
        w50, w51, w52, w53, w54, w55, w56, w57, w58, w59,
        w60, w61, w62, w63, w64, w65, w66, w67, w68, w69,
        w70, w71, w72, w73, w74, w75, w76, w77, w78, w79,
        w80, w81, w82, w83, w84, w85, w86, w87, w88, w89,
        w90, w91, w92, w93, w94, w95, w96, w97, w98, w99,
        w100, w101, w102, w103, w104, w105, w106, w107, w108, w109,
        w110, w111, w112, w113, w114, w115, w116, w117, w118, w119,
        w120, w121, w122, w123, w124, w125, w126, w127, w128, w129,
        w130, w131, w132, w133, w134, w135, w136, w137, w138, w139,
        w140, w141, w142, w143, w144, w145, w146, w147, w148, w149
    };
    CameraProbeGroup *group = out_group;
    s32 i;

    for (i = 0; i < 3; i++) {
        void *obj_a;
        void *obj_b;
        Vec3f normal;

        if ((words[i] & 0x20000000) == 0) {
            continue;
        }
        Camera_ReadProbeEntry(words, i, &obj_a, NULL, &obj_b, &normal, NULL, NULL);
        if (Camera_Step_0085(obj_a, obj_b) != 0) {
            f32 dot = Archive_Leaf_0103(&gStaticData_0561, &normal);
            f32 abs_dot = (dot < 0.0f) ? -dot : dot;
            group->flags[i] = (abs_dot >= 0.980000019f) ? 1 : 0;
        }
    }
}

void Camera_Math_0093(void *out_vec, void *group_ll, void *group_lr,
                      void *group_center, void *group_ul, void *group_ur) {
    Vec3f *out = out_vec;
    const CameraProbeGroup *ll = group_ll;
    const CameraProbeGroup *lr = group_lr;
    const CameraProbeGroup *center = group_center;
    const CameraProbeGroup *ul = group_ul;
    const CameraProbeGroup *ur = group_ur;
    CameraActor *work_actor;
    CameraLinkHolder *link_holder;
    void *raw_work = NULL;
    void *raw_link = NULL;
    f32 min_ll;
    f32 min_ul;
    f32 min_lr;
    f32 min_ur;
    f32 diff;
    f32 steer;
    f32 base_yaw;
    s32 reset_steer;

    min_ll = Camera_SelectMinProbeRatio(ll);
    min_ul = Camera_SelectMinProbeRatio(ul);
    min_lr = Camera_SelectMinProbeRatio(lr);
    min_ur = Camera_SelectMinProbeRatio(ur);

    memcpy(&raw_work, &gWorkMem_0490,
           sizeof(gWorkMem_0490) <= sizeof(raw_work) ? sizeof(gWorkMem_0490) : sizeof(raw_work));
    work_actor = raw_work;

    reset_steer = 0;
    if (min_ll == 0.0f && min_lr == 0.0f && min_ul == 0.0f && min_ur == 0.0f) {
        reset_steer = 1;
    } else if (min_ll != 0.0f && min_lr != 0.0f && min_ul == 0.0f && min_ur == 0.0f) {
        reset_steer = 1;
    } else if (min_ll == 0.0f && min_lr == 0.0f && min_ul != 0.0f && min_ur != 0.0f) {
        reset_steer = 1;
    }

    if (reset_steer != 0) {
        out->x = 0.0f;
        out->y = PlayerCore_Leaf_0223(&work_actor->ctrl->focus_pos);
        return;
    }

    diff = (min_ll + min_ul) - (min_lr + min_ur);
    steer = diff;
    if (center->ratios[1] != 0.0f) {
        steer = 2.0f * diff;
    }
    out->x = steer;
    base_yaw = PlayerCore_Leaf_0223(&work_actor->ctrl->focus_pos);
    memcpy(&raw_link, gStaticData_1622, sizeof(u32));
    link_holder = raw_link;
    out->y = (f32)((((f64)link_holder->offset_vec->x * 3.14159265359) / 180.0) * (f64)steer + (f64)base_yaw);
}

void Camera_Leaf_0094(void) {
}

void Camera_Leaf_0095(void) {
    CameraProbeGroup init_val;
    void *raw_init = &gStaticData_1671;
    void *raw_g0 = &gStaticData_1659;
    void *raw_g1 = &gStaticData_1661;
    void *raw_g2 = &gStaticData_1663;
    void *raw_g3 = &gStaticData_1665;
    void *raw_g4 = &gStaticData_1667;

    memcpy(&init_val, raw_init, sizeof(init_val));
    memcpy(raw_g4, &init_val, sizeof(init_val));
    memcpy(raw_g3, &init_val, sizeof(init_val));
    memcpy(raw_g2, &init_val, sizeof(init_val));
    memcpy(raw_g1, &init_val, sizeof(init_val));
    memcpy(raw_g0, &init_val, sizeof(init_val));
}

s32 Camera_Leaf_0096(void) {
    void *raw_groups[5] = {
        &gStaticData_1659,
        &gStaticData_1661,
        &gStaticData_1663,
        &gStaticData_1665,
        &gStaticData_1667
    };
    s32 mask = 0;
    s32 i;
    s32 j;

    for (i = 0; i < 5; i++) {
        const CameraProbeGroup *group = raw_groups[i];
        for (j = 0; j < 3; j++) {
            if (group->ratios[j] != 0.0f) {
                mask |= (1 << i);
            }
        }
    }

    return (mask == 0x1F) ? 1 : 0;
}

void Camera_Math_0097(void *node, void *ray_start, void *ray_end, void *out_pos) {
    CameraActor *actor = node;
    CameraControllerGammaCameraControllerData *ctrl = actor->ctrl;
    s32 words[150];
    Vec3f ray_delta;
    Vec3f unit_dir;
    Vec3f step_vec;
    Vec3f fallback_vec;
    f32 min_dist = 65535.0f;
    f32 tan_dist;
    s32 i;

    Archive_Leaf_0096(&ray_delta, ray_end, ray_start);
    GfxRender_Math_0089(ray_start, &ray_delta, words, 7);

    for (i = 0; i < 3; i++) {
        void *obj_a;
        void *obj_b;
        f32 dist;
        Vec3f hit_point;

        if ((words[i] & 0x20000000) == 0) {
            continue;
        }
        Camera_ReadProbeEntry(words, i, &obj_a, &dist, &obj_b, NULL, NULL, &hit_point);
        if (Camera_Step_0085(obj_a, obj_b) != 0 && dist < min_dist) {
            min_dist = dist;
            Archive_Leaf_0097(out_pos, &hit_point);
        }
    }

    if (min_dist == 65535.0f) {
        return;
    }

    {
        Vec3f *offset = ctrl->owner_link->offset_vec;
        Camera_Math_0084(offset->z, offset->x, 0.0f, &tan_dist);
    }

    if (tan_dist < min_dist) {
        Archive_Math_0102(&unit_dir, &ray_delta);
        Archive_Leaf_0099(&step_vec, &unit_dir, (f32)((f64)tan_dist + 0.001));
        Archive_Leaf_0096(out_pos, out_pos, &step_vec);
    } else {
        Archive_Leaf_0096(&fallback_vec, ray_start, out_pos);
        Archive_Leaf_0095(out_pos, ray_start, &fallback_vec);
    }
}

f32 Camera_Leaf_0098(f32 angle, f32 target) {
    f64 diff = (f64)(angle - target);
    f32 abs_diff;
    f32 scaled;

    if (diff > 3.14159265359) {
        angle = (f32)((f64)angle - 6.28318530718);
    } else if (diff < -3.14159265359) {
        angle = (f32)((f64)angle + 6.28318530718);
    }

    abs_diff = (target < angle) ? -(target - angle) : (target - angle);
    scaled = (f32)((f64)abs_diff * 0.0666666666667);
    if (target < angle) {
        return scaled * -1.0f;
    }
    return scaled;
}

void Camera_Math_0099(void *node, s32 unused_a, f32 target_angle, s32 unused_b, void *out_delta) {
    CameraActor *actor = node;
    f32 *delta = out_delta;
    Vec3f *focus;
    f32 cur_angle;
    f32 step;
    f32 next_angle;
    f32 rem;
    f32 abs_step;

    (void)unused_a;
    (void)unused_b;
    if (delta == NULL) {
        return;
    }

    focus = &actor->ctrl->focus_pos;
    if (target_angle == 65535.0f) {
        return;
    }

    cur_angle = PlayerCore_Leaf_0223(focus);
    step = Camera_Leaf_0098(cur_angle, target_angle);
    next_angle = cur_angle + step;

    if ((PlayerCore_Leaf_0224(focus) + (next_angle + *delta)) < target_angle) {
        rem = -((PlayerCore_Leaf_0224(focus) + (next_angle + *delta)) - target_angle);
    } else {
        rem = (PlayerCore_Leaf_0224(focus) + (next_angle + *delta)) - target_angle;
    }

    abs_step = (step < 0.0f) ? -step : step;
    if (rem < abs_step) {
        *delta = target_angle - cur_angle;
    } else {
        *delta = step;
    }

    if (step != 0.0f) {
        Camera_Leaf_0102(node, 4);
    }
}

void Camera_Math_0100(void *node, void *out_delta, s32 skip_turn) {
    CameraActor *actor = node;
    CameraControllerGammaCameraControllerData *ctrl = actor->ctrl;
    Vec3f steer_result;
    void *raw_result = &gStaticData_1672;

    if ((gGameState.state_field_052C & 3) == 0) {
        Vec3f ray_dir;
        Vec3f ray_pos;
        Vec3f anchor_pos;
        f32 tan_dist;
        f32 scale_y;
        Vec3f *offset_vec;
        void *raw_anchor = NULL;
        CameraWorkMemAnchor *anchor;

        if ((gGameState.state_field_2908 & 0x10000000) == 0 ||
            (s32)ctrl->flags < 0 ||
            ctrl->mode != 0 ||
            (ctrl->state != 0x30 && ctrl->state != 0x31)) {
            return;
        }

        Camera_Leaf_0103(node);
        Archive_Leaf_0095(&ray_dir, &ctrl->base_pos, &ctrl->target_offset);
        Archive_Leaf_0096(&ray_pos, &ray_dir, &ctrl->focus_pos);
        offset_vec = ctrl->owner_link->offset_vec;
        scale_y = Camera_Math_0084(offset_vec->z, offset_vec->x, Archive_Math_0093(&ray_pos), &tan_dist);
        memcpy(&raw_anchor, &gWorkMem_0460,
               sizeof(gWorkMem_0460) <= sizeof(raw_anchor) ? sizeof(gWorkMem_0460) : sizeof(raw_anchor));
        anchor = raw_anchor;
        Archive_Leaf_0097(&anchor_pos, &anchor->anchor_pos);
        offset_vec = ctrl->owner_link->offset_vec;
        Camera_Math_0090(&ray_dir, &anchor_pos,
                         Camera_FloatToBits(tan_dist), scale_y, 12.0f,
                         Camera_FloatToBits(3.5f), 4.0f, offset_vec->z,
                         raw_result);
    }

    if (skip_turn == 0) {
        Camera_ReadVec3f(raw_result, &steer_result);
        Camera_Math_0099(node,
                         Camera_FloatToBits(steer_result.x),
                         steer_result.y,
                         Camera_FloatToBits(steer_result.z),
                         out_delta);
    }
}

void Camera_Leaf_0101(void) {
    void *raw = &gStaticData_1672;
    Vec3f init_vec;

    init_vec.x = 0.0f;
    init_vec.y = 65535.0f;
    init_vec.z = 0.0f;
    memcpy(raw, &init_vec, sizeof(init_vec));
}

s32 Camera_Leaf_0102(void *node, s32 mask) {
    CameraActor *actor = node;
    CameraControllerGammaCameraControllerData *ctrl = actor->ctrl;

    ctrl->turn_flags |= (u8)mask;
    return 0;
}

s32 Camera_Leaf_0103(void *node) {
    CameraActor *actor = node;

    actor->ctrl->turn_flags = 0;
    return 0;
}

s32 Camera_Leaf_0104(void *node, s32 mask) {
    CameraActor *actor = node;

    return (actor->ctrl->turn_flags & (mask & 0xFF)) != 0;
}
