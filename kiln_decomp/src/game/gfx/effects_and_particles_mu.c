/* Ribbon trail vertex builder and target-tracking camera controller effects. */

#include "game_api.h"
#include "gfx/effects_and_particles_mu.h"

static const f32 kCameraInitPosStep = 0.1f;
static const f32 kCameraRadiusScale = 0.8f;
static const f32 kCameraYawThreshold = 1820.44446f;
static const f32 kCameraOrbitStep = 364.088898f;

static void gfx_mtx_translate(f32 mf[4][4], f32 x, f32 y, f32 z) {
    guMtxIdentF(mf);
    mf[3][0] = x;
    mf[3][1] = y;
    mf[3][2] = z;
}

static void gfx_mtx_l2f(f32 mf[4][4], void *raw_mtx) {
    s16 *int_parts = raw_mtx;
    s32 r;
    s32 c;

    for (r = 0; r < 4; r++) {
        for (c = 0; c < 4; c++) {
            s32 idx = (r * 4) + c;
            s32 hi = int_parts[idx];
            u16 lo = (u16)int_parts[idx + 16];
            s32 fixed = (hi << 16) | (s32)lo;
            mf[r][c] = (f32)fixed / 65536.0f;
        }
    }
}

static s16 gfx_round_to_s16(f32 val) {
    if (val < 0.0f) {
        return (s16)(val - 0.5f);
    }
    return (s16)(val + 0.5f);
}

static f32 gfx_sqrt_f32(f32 x) {
    f32 guess;
    s32 iter;

    if (x <= 0.0f) {
        return 0.0f;
    }
    guess = x * 0.5f;
    if (guess < 1.0f) {
        guess = 1.0f;
    }
    for (iter = 0; iter < 12; iter++) {
        guess = 0.5f * (guess + (x / guess));
    }
    return guess;
}

static s16 gfx_atan2_s16(f32 y, f32 x) {
    f32 abs_x;
    f32 abs_y;
    f32 ratio;
    f32 angle_rad;
    f32 pi = 3.14159265f;

    if (x == 0.0f && y == 0.0f) {
        return 0;
    }
    abs_x = (x < 0.0f) ? -x : x;
    abs_y = (y < 0.0f) ? -y : y;
    if (abs_x >= abs_y) {
        ratio = abs_y / abs_x;
        angle_rad = ratio * (0.97239411f - (0.19194795f * ratio * ratio));
    } else {
        ratio = abs_x / abs_y;
        angle_rad = (pi * 0.5f) - (ratio * (0.97239411f - (0.19194795f * ratio * ratio)));
    }
    if (x < 0.0f) {
        angle_rad = pi - angle_rad;
    }
    if (y < 0.0f) {
        angle_rad = -angle_rad;
    }
    return (s16)(angle_rad * (32768.0f / pi));
}

void GfxVfx_Math_0219(void *node) {
    TrailObject *trail = node;
    TrailFigureNode *fig = trail->fig;
    void *raw_buf_idx = &gWorkMem_0400;
    s16 *buf_idx_ptr = raw_buf_idx;
    f32 tip_mtx[4][4];
    f32 base_mtx[4][4];
    f32 local_mtx[4][4];
    s32 i;
    u16 flags;
    s32 alpha_is_zero;
    s32 step_bytes;

    if (trail->flags & 0x80) {
        if (trail->alpha_pct != 0) {
            u8 seg_count = trail->segment_count;
            s16 buf_idx = *buf_idx_ptr;
            CoreObj_Leaf_0011(
                trail->vtx,
                &fig->dlist_table->buffers[buf_idx][4 + seg_count],
                (u32)((seg_count << 5) + 0x20));
            fig->flags &= 0x7FFF;
        } else {
            fig->flags |= (s16)0x8000;
        }
        trail->flags &= 0xFFBB;
        return;
    }

    if (!(trail->flags & 0x8000)) {
        CvlMtx4f *src_mtx = trail->transform_src;
        s32 init_count = 0;
        TrailSample *sample;
        TrailVtx *vtx_pair;

        fig->pos[0] = src_mtx->m[3][0];
        fig->pos[1] = src_mtx->m[3][1];
        fig->pos[2] = src_mtx->m[3][2];

        gfx_mtx_translate(
            tip_mtx,
            (f32)trail->tip_offset[0],
            (f32)trail->tip_offset[1],
            (f32)trail->tip_offset[2]);
        gfx_mtx_translate(
            base_mtx,
            (f32)trail->base_offset[0],
            (f32)trail->base_offset[1],
            (f32)trail->base_offset[2]);

        if (!(trail->flags & 0x4000)) {
            CoreMath_Leaf_0099(tip_mtx, trail->transform_src, tip_mtx);
            CoreMath_Leaf_0099(base_mtx, trail->transform_src, base_mtx);
        } else {
            void *raw_mtx_idx = &gWorkMem_0414;
            s16 *mtx_idx_ptr = raw_mtx_idx;
            void **mtx_ptrs = trail->transform_src;
            s16 mtx_idx = *mtx_idx_ptr;

            gfx_mtx_l2f(local_mtx, mtx_ptrs[mtx_idx]);
            CoreMath_Leaf_0099(tip_mtx, local_mtx, tip_mtx);
            CoreMath_Leaf_0099(base_mtx, local_mtx, base_mtx);
        }

        flags = trail->flags;
        if (!(flags & 0x40)) {
            trail->head_byte_offset = 0;
            trail->flags = flags | 0x40;
            fig->prev_pos[0] = fig->pos[0];
            fig->prev_pos[1] = fig->pos[1];
            fig->prev_pos[2] = fig->pos[2];
            init_count = (((trail->segment_count + 1) * trail->sample_stride) - 1) & 0xFFFF;
        }

        sample = &trail->history[trail->head_byte_offset / 0x24];
        i = 0;
        if (init_count >= 0) {
            do {
                i = (i + 1) & 0xFFFF;
                sample->origin[0] = fig->pos[0];
                sample->origin[1] = fig->pos[1];
                sample->origin[2] = fig->pos[2];
                sample->tip[0] = tip_mtx[3][0];
                sample->tip[1] = tip_mtx[3][1];
                sample->tip[2] = tip_mtx[3][2];
                sample->base[0] = base_mtx[3][0];
                sample->base[1] = base_mtx[3][1];
                sample->base[2] = base_mtx[3][2];
                sample++;
            } while (init_count >= i);
            i = 0;
        }

        vtx_pair = trail->vtx;
        if ((trail->segment_count + 1) > 0) {
            s32 seg_idx = 0;
            do {
                u32 buf_size = trail->history_byte_size;
                u32 byte_off = (u32)trail->head_byte_offset
                    + ((buf_size / (u32)(trail->segment_count + 1)) * (u32)seg_idx);
                if (byte_off >= buf_size) {
                    byte_off -= buf_size;
                }
                sample = &trail->history[byte_off / 0x24U];
                vtx_pair[0].ob[0] = gfx_round_to_s16((sample->tip[0] - sample->origin[0]) - (fig->pos[0] - sample->origin[0]));
                vtx_pair[0].ob[1] = gfx_round_to_s16((sample->tip[1] - sample->origin[1]) - (fig->pos[1] - sample->origin[1]));
                vtx_pair[0].ob[2] = gfx_round_to_s16((sample->tip[2] - sample->origin[2]) - (fig->pos[2] - sample->origin[2]));
                vtx_pair[1].ob[0] = gfx_round_to_s16((sample->base[0] - sample->origin[0]) - (fig->pos[0] - sample->origin[0]));
                vtx_pair[1].ob[1] = gfx_round_to_s16((sample->base[1] - sample->origin[1]) - (fig->pos[1] - sample->origin[1]));
                vtx_pair[1].ob[2] = gfx_round_to_s16((sample->base[2] - sample->origin[2]) - (fig->pos[2] - sample->origin[2]));
                i = (i + 1) & 0xFFFF;
                seg_idx = i;
                vtx_pair += 2;
            } while (i < (trail->segment_count + 1));
        }
    }

    trail->flags &= 0xFFEF;
    for (i = 0; i < 2; i = (i + 1) & 0xFFFF) {
        if (trail->fade_delay[i] >= 0) {
            u16 cur_flags = trail->flags;
            s32 done_bit = (i << 10) + 0x400;
            if (!(cur_flags & done_bit) && !(cur_flags & (((i ^ 1) << 8) + 0x100))) {
                s32 active_bit = (i << 8) + 0x100;
                trail->flags = (u16)(cur_flags | 0x10 | active_bit);
                if ((i * 0x64) == trail->alpha_pct) {
                    trail->fade_delay[i]--;
                    if (trail->fade_delay[i] <= 0) {
                        u16 next_flags = (u16)(trail->flags | (u16)(i + 1));
                        u16 cleared = (u16)(next_flags & (u16)~active_bit);
                        trail->flags = next_flags;
                        trail->flags = cleared;
                        if (!(cleared & 0x1000)) {
                            trail->flags = (u16)(cleared | (u16)done_bit);
                        }
                        trail->fade_step = trail->fade_rate[i];
                    }
                }
            }
        }
    }

    flags = trail->flags;
    if (flags & 3) {
        if (((flags & 1) && (trail->alpha_pct >= 0x64)) || ((flags & 2) && (trail->alpha_pct <= 0))) {
            trail->flags = flags & 0xFFFC;
        } else {
            flags &= 0xFFFB;
            trail->flags = flags;
            if (flags & 1) {
                trail->alpha_pct += trail->fade_step;
                if (trail->alpha_pct >= 0x64) {
                    trail->alpha_pct = 0x64;
                    trail->flags &= 0xFFFE;
                }
            } else {
                trail->alpha_pct -= trail->fade_step;
                if (trail->alpha_pct <= 0) {
                    trail->alpha_pct = 0;
                    trail->flags &= 0xFFFD;
                }
            }
        }
    }

    alpha_is_zero = (trail->alpha_pct == 0);
    if (alpha_is_zero < 0) {
        fig->flags |= (s16)0x8000;
        flags = trail->flags;
        if ((flags & 9) == 8) {
            flags |= 0x80;
            trail->flags = flags;
        }
    } else {
        fig->flags &= 0x7FFF;
        flags = trail->flags & 0xFF7F;
        trail->flags = flags;
    }

    if (!(flags & 4)) {
        f32 alpha_scale;
        s32 vtx_count;
        s32 ch;

        memcpy(&alpha_scale, &gStaticData_0975, sizeof(f32));
        trail->flags = flags | 4;
        vtx_count = (trail->segment_count * 2) + 2;
        for (i = 0; i < vtx_count; i++) {
            trail->vtx[i].color.rgba = trail->default_vtx_color;
        }

        for (ch = 0; ch < 4; ch++) {
            u8 seg_cnt = trail->segment_count;
            u8 val = trail->color_cfg.channels[ch].value;
            u8 mode = trail->color_cfg.channels[ch].flags;
            u8 delta_src;
            s32 step;
            s32 toggle = 0;
            s32 seg_limit;
            TrailVtx *vtx_cursor = trail->vtx;

            if (ch == 3) {
                val = (u8)((u32)((f32)trail->alpha_pct * alpha_scale * (f32)val) & 0xFFU);
            }
            delta_src = (mode & 0x80) ? (u8)(0xFFU - val) : val;
            step = (delta_src / seg_cnt) & 0xFF;
            if ((mode & 0x30) == 0x30) {
                mode &= 0xEF;
                toggle = 0x20;
            }

            seg_limit = seg_cnt + 1;
            if (seg_limit > 0) {
                s32 seg = 0;
                s32 single_vtx = mode & 8;
                do {
                    s32 sub_count = single_vtx ? 1 : 2;
                    s32 sub;
                    for (sub = 0; sub < sub_count; sub++) {
                        if (!(toggle & 0x20)) {
                            if (!(mode & 0x10)) {
                                vtx_cursor[0].color.ch[ch] = val;
                                vtx_cursor += single_vtx ? 2 : 1;
                            } else {
                                vtx_cursor[1].color.ch[ch] = val;
                                vtx_cursor += single_vtx ? 2 : 1;
                            }
                        } else {
                            vtx_cursor += 1;
                        }
                    }
                    seg_limit = trail->segment_count + 1;
                    if (!(mode & 0x40)) {
                        val = (u8)((!(mode & 0x80) ? (val - step) : (val + step)) & 0xFF);
                    }
                    seg = (seg + 1) & 0xFFFF;
                    toggle = (toggle ^ (mode & 0x20)) & 0xFF;
                } while (seg < seg_limit);
            }
        }
        flags = trail->flags;
    }

    step_bytes = 0x24;
    if (flags & 0x20) {
        s16 unmatched = 3;
        for (i = 0; i < 3; i++) {
            if (fig->prev_pos[i] == fig->pos[i]) {
                unmatched--;
            }
        }
        if (unmatched == 0) {
            step_bytes = 0;
        }
    }

    for (i = 0; i < 3; i++) {
        fig->prev_pos[i] = fig->pos[i];
    }

    trail->head_byte_offset -= step_bytes;
    if (trail->head_byte_offset < 0) {
        trail->head_byte_offset = (s32)trail->history_byte_size - 0x24;
    }

    if ((trail->flags & 0x2000) && !(fig->prev_flags & 0x2000)) {
        fig->dlist_phys_a = osVirtualToPhysical(gStaticData_0270);
    }

    fig->prev_flags = trail->flags;
    {
        u8 seg_count = trail->segment_count;
        s16 buf_idx = *buf_idx_ptr;
        CoreObj_Leaf_0011(
            trail->vtx,
            &fig->dlist_table->buffers[buf_idx][4 + seg_count],
            (u32)((seg_count << 5) + 0x20));
        fig->dlist_phys_b = osVirtualToPhysical(fig->dlist_table->buffers[buf_idx]);
    }
}

void GfxVfx_Step_0220(void *tip_vec, void *base_vec, s32 color_hi, s32 color_lo, u8 sample_stride, void *parent, s32 transform_src) {
    Vec3s *tip = tip_vec;
    Vec3s *base = base_vec;

    GfxVfx_Step_0221(
        tip->x,
        tip->y,
        tip->z,
        base->x,
        base->y,
        base->z,
        color_hi,
        color_lo,
        sample_stride,
        parent,
        transform_src);
}

void *GfxVfx_Step_0221(s16 tip_x, s16 tip_y, s16 tip_z, s16 base_x, s16 base_y, s16 base_z, s32 color_hi, s32 color_lo, u8 sample_stride, void *parent, s32 transform_src) {
    TrailObject *trail = ObjectNode_CreateChild(parent, 0xFE);

    if (trail != NULL) {
        void *raw_fig_arg = gStaticData_1622;
        void **fig_arg_slot = raw_fig_arg;
        TrailFigureNode *fig;

        trail->transform_src = NULL;
        memcpy(&trail->transform_src, &transform_src, sizeof(transform_src));
        trail->color_cfg.packed[0] = color_hi;
        trail->color_cfg.packed[1] = color_lo;
        trail->flags &= 0xFFFB;
        trail->sample_stride = sample_stride;
        trail->tip_offset[0] = tip_x;
        trail->tip_offset[1] = tip_y;
        trail->tip_offset[2] = tip_z;
        trail->base_offset[0] = base_x;
        trail->base_offset[1] = base_y;
        trail->base_offset[2] = base_z;
        trail->segment_count = 0xF;

        fig = CoreObj_Math_0131(4, *fig_arg_slot);
        trail->fig = fig;
        if (fig != NULL) {
            fig->flags |= (s16)0x8000;
            fig->dlist_phys_a = osVirtualToPhysical(gStaticData_0269);
        } else {
            trail->destroy(trail);
        }
    }
    return trail;
}

s32 GfxVfx_Leaf_0222(void *tip_src, void *base_src, s32 node_addr) {
    s16 *tip = tip_src;
    s16 *base = base_src;

    if (node_addr != 0) {
        void *raw = NULL;
        TrailObject *trail;
        s32 i;

        memcpy(&raw, &node_addr, sizeof(node_addr));
        trail = raw;
        for (i = 0; i < 3; i++) {
            trail->tip_offset[i] = tip[i];
            trail->base_offset[i] = base[i];
        }
    }
    return node_addr;
}

void GfxVfx_Leaf_0223(s32 color_hi, s32 color_lo, void *node) {
    TrailObject *trail = node;

    if (trail != NULL) {
        trail->color_cfg.packed[0] = color_hi;
        trail->color_cfg.packed[1] = color_lo;
        trail->flags &= 0xFFFB;
    }
}

/* Note: game_api.h declares GfxVfx_Math_0224(void), omitting the object pointer parameter. */
static s32 gfx_camera_step_impl(void *node) {
    EffectsAndParticlesCameraObject *cam_obj = node;
    void *raw_target = NULL;
    EffectsAndParticlesCameraActor *target_node;
    void *raw_ctrl = NULL;
    CameraCtrlFlags *ctrl;
    CameraParentNode *parent_obj;
    EffectsAndParticlesCameraActor *cam_actor;
    EffectsAndParticlesCameraActor *anchor_actor;
    EffectsAndParticlesCameraActor *max_actor;
    EffectsAndParticlesCameraActor *saved_actor_b;
    CameraWork *work;
    Vec3f delta_vec;
    Vec3f dir_vec;
    Vec3f *look_target_pos;
    CameraProbeResult probe_out;
    f32 y_height_diff;
    f32 dist_3d;
    s16 aim_yaw;
    u32 flags;

    if (cam_obj == NULL) {
        return 0;
    }
    memcpy(&raw_target, &gGameState.state_field_2960, sizeof(gGameState.state_field_2960));
    memcpy(&raw_ctrl, &gGameState.state_field_295C, sizeof(gGameState.state_field_295C));
    target_node = raw_target;
    ctrl = raw_ctrl;
    if (target_node == NULL) {
        return 0;
    }
    parent_obj = cam_obj->parent;
    cam_actor = parent_obj->actor;
    work = &cam_obj->work;

    if (!(ctrl->flags & 0x1000)) {
        return 0;
    }

    anchor_actor = target_node->next->next->next;
    if ((s32)work->flags >= 0) {
        s16 yaw_bias = (gGameState.state_field_052C & 1) ? 0 : (s16)0x8000;
        work->actor_a = cam_actor;
        work->actor_b = cam_actor;
        work->look_target_pos = &work->target_pos;
        work->target_pos.x = kCameraInitPosStep;
        work->target_pos.y = kCameraInitPosStep;
        work->target_pos.z = kCameraInitPosStep;
        cam_obj->angle_y = (s16)(yaw_bias + cam_actor->yaw);
        work->clamped_dist = 0;
        work->dist = 0.0f;
        if (work->min_dist_thresh == 0) {
            work->min_dist_thresh = 0xF;
        }
        if (work->max_dist_step == 0) {
            work->max_dist_step = 0x31;
        }
    }

    flags = work->flags;
    if (flags & 0x60000000U) {
        work->flags = flags & 0xDFFFFFFFU;
        return 0;
    }

    work->flags = flags & 0x7FF1C03FU;
    max_actor = cam_actor;
    if (work->target_override == NULL) {
        f32 max_y = cam_actor->world_pos.y;
        EffectsAndParticlesCameraActor *iter = cam_actor->next;
        while (iter != NULL) {
            if (max_y <= iter->world_pos.y) {
                max_y = iter->world_pos.y;
                max_actor = iter;
            }
            iter = iter->next;
        }
        y_height_diff = max_y - cam_actor->world_pos.y;
    } else {
        max_actor = work->target_override;
        y_height_diff = max_actor->world_pos.y - cam_actor->world_pos.y;
    }

    delta_vec.x = anchor_actor->world_pos.x - max_actor->world_pos.x;
    delta_vec.y = anchor_actor->world_pos.y - max_actor->world_pos.y;
    delta_vec.z = anchor_actor->world_pos.z - max_actor->world_pos.z;

    Archive_Step_0092(&anchor_actor->world_pos, &max_actor->world_pos);
    dist_3d = gfx_sqrt_f32(
        (delta_vec.x * delta_vec.x) + (delta_vec.y * delta_vec.y) + (delta_vec.z * delta_vec.z));

    Archive_Math_0102(&dir_vec, &delta_vec);
    Archive_Leaf_0099(&dir_vec, &dir_vec, 10.0f);
    if (dir_vec.x == 0.0f && dir_vec.z == 0.0f) {
        aim_yaw = 0;
    } else {
        CoreObj_Math_0112(-dir_vec.z, dir_vec.x);
        aim_yaw = gfx_atan2_s16(-dir_vec.z, dir_vec.x);
    }

    work->actor_b = target_node;
    work->look_target_pos = &anchor_actor->world_pos;
    work->clamped_dist = (s16)dist_3d;
    work->move_speed_param = (s16)(u32)dist_3d;
    work->aim_yaw = aim_yaw;
    work->saved_yaw = aim_yaw;

    if ((work->flags & 0x4001U) == 1U) {
        f32 threshold = (f32)(work->max_dist_step * 10) * kCameraRadiusScale;
        Vec3f ov_pos;
        f32 dx1;
        f32 dy1;
        f32 dz1;
        f32 dx2;
        f32 dy2;
        f32 dz2;
        f32 dist_target;

        if (parent_obj->override_vec != NULL) {
            ov_pos = parent_obj->override_vec->pos;
        } else {
            ov_pos.x = 0.0f;
            ov_pos.y = 0.0f;
            ov_pos.z = 0.0f;
        }

        dx1 = cam_actor->pos.x - ov_pos.x;
        dy1 = cam_actor->pos.y - ov_pos.y;
        dz1 = cam_actor->pos.z - ov_pos.z;
        work->target_dist = (s16)gfx_sqrt_f32((dx1 * dx1) + (dy1 * dy1) + (dz1 * dz1));

        dx2 = target_node->pos.x - ov_pos.x;
        dy2 = target_node->pos.y - ov_pos.y;
        dz2 = target_node->pos.z - ov_pos.z;
        dist_target = gfx_sqrt_f32((dx2 * dx2) + (dy2 * dy2) + (dz2 * dz2));

        if ((threshold < dist_target) || (work->flags & 0x00400000U)) {
            work->target_pos = ov_pos;
            work->flags = (work->flags | 0x04000002U) & 0xFFFFFFFBU;
        } else {
            work->flags = (work->flags | 4U) & 0xFBFFFFFDU;
        }
    }

    work->flags &= 0xFFFE7FFFU;
    if (work->flags & 0x4000U) {
        s32 next_pos_update = 0;
        s32 loop_cont;
        do {
            u8 idx = work->cmd_idx;
            EffectsAndParticlesCameraCmdEntry *cmds = work->cmd_list;
            EffectsAndParticlesCameraCmdEntry *cmd = &cmds[idx];

            loop_cont = 0;
            switch (cmd->opcode) {
            case CAM_OP_RANDOM_JUMP: {
                s32 next_idx = CoreObj_Leaf_0102((u16)cmd->param0);
                work->flags |= 0x01000000U;
                work->cmd_idx = (u8)(next_idx + 1);
                loop_cont = 1;
                break;
            }
            case CAM_OP_WAIT_ARRIVE:
                if (work->flags & 0x00800000U) {
                    u32 next_flags = work->flags & 0xFF7FFFFFU;
                    work->cmd_idx = (u8)(idx + 1);
                    work->flags = next_flags;
                    if (next_flags & 0x01000000U) {
                        work->cmd_idx = 0;
                    }
                }
                next_pos_update++;
                break;
            case CAM_OP_SET_PARAM:
                work->flags |= 0x00010000U;
                idx = (u8)(idx + 1);
                work->cmd_idx = idx;
                work->cmd_param = cmd->param0;
                if (cmds[idx].opcode != CAM_OP_HOLD_UNTIL_ARRIVE) {
                    loop_cont = 1;
                }
                break;
            case CAM_OP_STOP_SCRIPT:
                work->flags &= 0xFFFFBFFFU;
                break;
            case CAM_OP_SWITCH_SPHERE:
                work->flags = (work->flags & 0xFFFFBFFFU) | 1U;
                break;
            case CAM_OP_SET_OVERRIDE_POS: {
                CameraOverrideVec *ov = parent_obj->override_vec;
                ov->pos.x = (f32)cmd->param0;
                ov->pos.y = (f32)cmds[work->cmd_idx].param1;
                ov->pos.z = (f32)cmds[work->cmd_idx].param2;
                work->cmd_idx = (u8)(work->cmd_idx + 1);
                break;
            }
            case CAM_OP_MOVE_NEXT:
                work->cmd_idx = (u8)(idx + 1);
                next_pos_update++;
                break;
            case CAM_OP_HOLD_UNTIL_ARRIVE:
                if (work->flags & 0x00800000U) {
                    work->flags |= 0x8000U;
                }
                next_pos_update++;
                break;
            default:
                work->cmd_idx = 0;
                break;
            }

            if (next_pos_update != 0) {
                EffectsAndParticlesCameraCmdEntry *cur_cmd = &work->cmd_list[work->cmd_idx];
                work->target_pos.x = (f32)cur_cmd->param0;
                work->target_pos.y = (f32)cur_cmd->param1;
                work->target_pos.z = (f32)cur_cmd->param2;
            }
        } while (loop_cont != 0);
    }

    if (!(work->flags & 0x18004002U)) {
        if (work->clamped_dist < 0x1F4) {
            u8 probe_step = work->probe_step;
            s32 slot = probe_step % 3;

            GfxVfx_Step_0161(probe_step, &max_actor->world_pos, &delta_vec, &probe_out);
            work->probe_step = (u8)(probe_step + 1);
            if (slot == 0) {
                if (probe_out.flags & 0x80008000U) {
                    work->flags &= ~0x8U;
                } else {
                    work->flags |= 0x8U;
                }
            } else if (slot == 1) {
                if (probe_out.flags & 0x80008000U) {
                    work->flags &= ~0x10U;
                } else {
                    work->flags |= 0x10U;
                }
            } else if (slot == 2) {
                if (probe_out.flags & 0x80008000U) {
                    work->flags &= ~0x20U;
                } else {
                    work->flags |= 0x20U;
                }
            }

            work->flags |= 0x08000000U;
            if ((work->flags & 0x10U) && (work->flags & 0x8U) && (work->flags & 0x20U)) {
                work->flags &= 0xFDFFFFFFU;
            } else {
                work->flags |= 0x02000000U;
            }
        } else {
            work->flags &= 0xFDFFFFFFU;
        }
    } else {
        work->flags &= 0xF7FFFFFFU;
    }

    work->flags &= 0xEFFFFFFFU;
    saved_actor_b = work->actor_b;
    if (work->flags & 0x06004000U) {
        f32 dx = work->target_pos.x - cam_actor->pos.x;
        f32 dz = work->target_pos.z - cam_actor->pos.z;
        f32 dx3;
        f32 dy3;
        f32 dz3;

        look_target_pos = &work->target_pos;
        work->look_target_pos = look_target_pos;
        work->dist = gfx_sqrt_f32((dx * dx) + (dz * dz));

        dx3 = work->target_pos.x - max_actor->world_pos.x;
        dy3 = work->target_pos.y - max_actor->world_pos.y;
        dz3 = work->target_pos.z - max_actor->world_pos.z;
        work->clamped_dist = (s16)gfx_sqrt_f32((dx3 * dx3) + (dy3 * dy3) + (dz3 * dz3));

        delta_vec.x = dx3;
        delta_vec.y = dy3;
        delta_vec.z = dz3;
        Archive_Math_0102(&delta_vec, &delta_vec);
        Archive_Leaf_0099(&delta_vec, &delta_vec, 10.0f);
        if (delta_vec.x == 0.0f && delta_vec.z == 0.0f) {
            work->aim_yaw = 0;
        } else {
            CoreObj_Math_0112(-delta_vec.z, delta_vec.x);
            work->aim_yaw = gfx_atan2_s16(-delta_vec.z, delta_vec.x);
        }
        work->flags &= 0xFBFFFFFFU;
    } else {
        look_target_pos = work->look_target_pos;
    }

    work->flags &= 0xFF7FFFFFU;
    if (work->dist < (f32)work->min_dist_thresh) {
        work->flags |= 0x00800000U;
    }

    if (!(work->flags & 0x02000000U)) {
        work->actor_a = saved_actor_b->next->next->next;
    }

    work->dist = gfx_sqrt_f32((delta_vec.z * delta_vec.z) + (delta_vec.x * delta_vec.x));

    {
        s16 yaw_diff = (s16)(work->aim_yaw - cam_actor->yaw);
        s32 abs_diff = (yaw_diff < 0) ? -yaw_diff : yaw_diff;
        if ((f32)abs_diff < kCameraYawThreshold) {
            work->flags |= 0x00080000U;
        }
    }
    {
        s16 saved_diff = (s16)(work->saved_yaw - cam_actor->yaw);
        s32 abs_diff = (saved_diff < 0) ? -saved_diff : saved_diff;
        if ((f32)abs_diff < kCameraYawThreshold) {
            work->flags |= 0x40U;
        }
    }

    if ((s16)(work->aim_yaw - cam_actor->yaw) >= 0) {
        work->flags |= 0x400U;
    }

    if (!(work->flags & 0x02000000U)) {
        u16 shifted_aim = (u16)(work->aim_yaw - cam_actor->yaw + 0x4000);
        u16 shifted_actor = (u16)(saved_actor_b->yaw - cam_actor->yaw + 0x4000);
        f64 y_diff_target;
        f64 y_diff_cam;

        if ((s32)shifted_aim >= 0x8000) {
            work->flags |= 0x80U;
        }
        if ((s32)shifted_actor >= 0x8000) {
            if (!(work->flags & 0x80U)) {
                work->flags |= 0x100U;
            }
        }
        if (Angle_QuantizeQuadrant((s16)(saved_actor_b->yaw - cam_actor->yaw)) == 2) {
            work->flags |= 0x200U;
        }

        y_diff_target = (f64)(max_actor->world_pos.y - saved_actor_b->world_pos.y);
        y_diff_cam = (f64)(work->actor_a->world_pos.y - cam_actor->world_pos.y);
        if (y_diff_cam <= (y_diff_target * 0.5)) {
            work->flags |= 0x800U;
        } else if (y_diff_cam <= (y_diff_target * 1.5)) {
            work->flags |= 0x1000U;
        } else {
            work->flags |= 0x2000U;
        }

        work->target_pos = *look_target_pos;
    }

    if (work->clamped_dist < 0x31) {
        work->flags |= 0x00020000U;
    }
    if (work->clamped_dist < 0x1B) {
        work->flags |= 0x00040000U;
    }

    if ((work->flags & 0x00100000U) && (work->flags & 0x02000000U)) {
        f32 step_dist = y_height_diff * 2.0f;
        f32 cos_a = (f32)coss((u16)cam_obj->angle_y) / 32768.0f;
        f32 sin_a = (f32)sins((u16)cam_obj->angle_y) / 32768.0f;
        f32 mat[4];
        f32 sin_scaled;

        CoreObj_Leaf_0010(mat, sizeof(mat));
        CoreObj_Leaf_0011(&cam_actor->pos, &work->target_pos, sizeof(Vec3f));
        sin_scaled = step_dist * sin_a;
        if (!(work->flags & 0x00200000U)) {
            mat[0] = cos_a;
            mat[1] = sin_a;
        } else {
            mat[2] = cos_a;
            mat[3] = sin_a;
        }
        work->target_pos.x += ((step_dist * mat[0]) + (step_dist * mat[3])) - sin_scaled;
        work->target_pos.y += ((step_dist * mat[2]) + sin_scaled) - (step_dist * mat[1]);
        work->target_pos.z += ((step_dist * cos_a) + (step_dist * mat[1])) - (step_dist * mat[3]);
        cam_obj->angle_y = (s16)(u32)((f32)(u16)cam_obj->angle_y + kCameraOrbitStep);
    }

    work->flags = (work->flags | 0x80000000U) & 0xEFFFFFFFU;
    return 0;
}

s32 GfxVfx_Math_0224(void) {
    return gfx_camera_step_impl(NULL);
}
