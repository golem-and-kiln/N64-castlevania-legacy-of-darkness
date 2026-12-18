/* Player camera follow, collision pushback, orbit control, and screen shake logic. */

#include "game_api.h"
#include "player/player_common_beta.h"

void PlayerCore_Step_0053(void *node_ptr) {
    PlayerCamNode *node = node_ptr;
    PlayerCamCtrl *ctrl = node->ctrl;

    switch (ctrl->mode) {
    case CAM_MODE_02:
        PlayerCore_Step_0071(node);
        break;
    case CAM_MODE_03:
        PlayerCore_Math_0080(node);
        break;
    case CAM_MODE_04:
    case CAM_MODE_05:
        break;
    case CAM_MODE_06:
        PlayerCore_Math_0083(node);
        break;
    case CAM_MODE_07:
        PlayerCore_Step_0084(node);
        break;
    case CAM_MODE_08:
        Camera_Step_0048(node);
        break;
    case CAM_MODE_09:
        PlayerCore_Step_0085();
        break;
    case CAM_MODE_10:
        PlayerCore_Math_0087(node);
        break;
    default:
        break;
    }
}

s32 PlayerCore_Step_0054(void *node_ptr) {
    PlayerCamNode *node = node_ptr;
    PlayerCamCtrl *ctrl = node->ctrl;

    if (PlayerCore_Leaf_0046(node) != 0) {
        PlayerCamNode *target_node = ctrl->target_obj;
        target_node->ctrl->mode = 3;
    }
    return PlayerCore_Step_0045(node, ctrl->sub_mode);
}

void PlayerCore_Step_0055(void *node_ptr) {
    PlayerCamNode *node = node_ptr;
    PlayerCamCtrl *ctrl = node->ctrl;

    if (ctrl->sub_mode >= 8 && ctrl->sub_mode <= 33) {
        Archive_Leaf_0106(&ctrl->vel, 0.0f, 0.0f, 0.0f);
    }
    if (PlayerCore_Leaf_0091(node) != 0) {
        Archive_Leaf_0106(&ctrl->vel, 0.0f, 0.0f, 0.0f);
    }
    Archive_Leaf_0095(&ctrl->pos, &ctrl->pos, &ctrl->vel);
    Archive_Leaf_0106(&ctrl->vel, 0.0f, 0.0f, 0.0f);
}

void PlayerCore_Math_0056(void *node_ptr) {
    PlayerCamNode *node = node_ptr;
    PlayerCamCtrl *ctrl = node->ctrl;
    Vec3f delta;
    f32 dist;
    f32 min_dist;
    f32 max_dist;

    Archive_Leaf_0097(&delta, &ctrl->target_pos);
    delta.y += ctrl->height_offset;
    if (gWorkMem_0445 == 0x1D) {
        delta.y = (f32)((f64)delta.y + 13.0);
    }
    Archive_Leaf_0096(&delta, &delta, &ctrl->pos);
    dist = Archive_Math_0102(&delta, &delta);

    min_dist = ctrl->min_dist;
    if (dist < min_dist) {
        f32 scale = (f32)((f64)(dist - min_dist) * 0.125);
        delta.x *= scale;
        delta.z *= scale;
    } else {
        max_dist = ctrl->max_dist;
        if (max_dist < dist) {
            f32 scale = (f32)((f64)(dist - max_dist) * 0.125);
            delta.x *= scale;
            delta.z *= scale;
        } else {
            delta.x = 0.0f;
            delta.z = 0.0f;
        }
    }

    delta.y = (f32)((f64)(delta.y * dist) * 0.0666666666667);
    Archive_Step_0107(&delta);
    PlayerCore_Step_0095(node, &delta);
}

f32 PlayerCore_Leaf_0057(f32 val) {
    f32 sq = val * val;

    if (gWorkMem_0421 & 1U) {
        return sq;
    }
    return -sq;
}

f32 PlayerCore_Leaf_0058(f32 val) {
    f32 sq = val * val;

    switch ((s32)gWorkMem_0421 % 4) {
    case SHAKE_QUAD_0:
        return 0.0f;
    case SHAKE_QUAD_1:
        return sq;
    case SHAKE_QUAD_2:
        return 0.0f;
    case SHAKE_QUAD_3:
        return -sq;
    default:
        return 0.0f;
    }
}

f32 PlayerCore_Leaf_0059(f32 val) {
    f32 sq = val * val;
    const f32 diag = 0.707106769f;

    switch (gWorkMem_0421 & 7U) {
    case SHAKE_OCT_0:
        return 0.0f;
    case SHAKE_OCT_1:
        return sq * diag;
    case SHAKE_OCT_2:
        return sq;
    case SHAKE_OCT_3:
        return sq * diag;
    case SHAKE_OCT_4:
        return 0.0f;
    case SHAKE_OCT_5:
        return (-sq) * diag;
    case SHAKE_OCT_6:
        return sq;
    case SHAKE_OCT_7:
        return (-sq) * diag;
    default:
        return 0.0f;
    }
}

f32 PlayerCore_Step_0060(s32 scale_bits, s32 axis_idx) {
    f32 scale;

    memcpy(&scale, &scale_bits, sizeof(scale));
    switch (axis_idx) {
    case SHAKE_AXIS_0:
        return PlayerCore_Leaf_0057(scale);
    case SHAKE_AXIS_1:
        return PlayerCore_Leaf_0058(scale);
    case SHAKE_AXIS_2:
    default:
        return PlayerCore_Leaf_0059(scale);
    }
}

void PlayerCore_Math_0061(void *node_ptr) {
    PlayerCamNode *node = node_ptr;
    PlayerCamCtrl *ctrl = node->ctrl;

    if (ctrl->shake_timer > 0) {
        void *raw_zero = &gStaticData_1631;
        const Vec3f *zero_vec = raw_zero;
        Vec3f offset = *zero_vec;
        Vec3f fwd;
        Vec3f right;
        Vec3f up;
        f32 t = 1.0f;
        s32 axis_idx = 0;
        s32 t_bits;
        void *raw_target = NULL;
        PlayerShakeTarget *shake_target;

        Archive_Leaf_0096(&fwd, &ctrl->target_pos, &ctrl->pos);
        Archive_Leaf_0104(&right, &fwd, &gStaticData_0561);
        Archive_Leaf_0104(&up, &right, &fwd);

        if (ctrl->shake_mask & 8U) {
            t = (f32)ctrl->shake_timer / (f32)ctrl->shake_duration;
        }
        if (ctrl->shake_mask & 1U) {
            memcpy(&t_bits, &t, sizeof(t_bits));
            Archive_Math_0094(&right, &right, PlayerCore_Step_0060(t_bits, 0) * ctrl->shake_amp);
            Archive_Leaf_0095(&offset, &offset, &right);
            axis_idx = 1;
        }
        if (ctrl->shake_mask & 2U) {
            memcpy(&t_bits, &t, sizeof(t_bits));
            Archive_Math_0094(&up, &up, PlayerCore_Step_0060(t_bits, axis_idx) * ctrl->shake_amp);
            Archive_Leaf_0095(&offset, &offset, &up);
            axis_idx += 1;
        }
        if (ctrl->shake_mask & 4U) {
            memcpy(&t_bits, &t, sizeof(t_bits));
            Archive_Math_0094(&fwd, &fwd, PlayerCore_Step_0060(t_bits, axis_idx) * ctrl->shake_amp);
            Archive_Leaf_0095(&offset, &offset, &fwd);
        }

        memcpy(&raw_target, &gStaticData_1622, sizeof(raw_target));
        shake_target = raw_target;
        Archive_Leaf_0095(&shake_target->pos_primary, &shake_target->pos_primary, &offset);
        Archive_Leaf_0095(&shake_target->pos_secondary, &shake_target->pos_secondary, &offset);
        ctrl->shake_timer -= 1;
    }
}

void PlayerCore_Step_0062(void *node_ptr) {
    PlayerCamNode *node = node_ptr;
    PlayerCamCtrl *ctrl = node->ctrl;

    if (gWorkMem_0459 != 0) {
        PlayerCore_Step_0063(node);
        PlayerCore_Step_0160(ctrl->figure);
    }
}

void PlayerCore_Step_0063(void *node_ptr) {
    PlayerCamNode *node = node_ptr;
    PlayerCamCtrl *ctrl = node->ctrl;

    if (PlayerCore_Leaf_0046(node) != 0) {
        s32 anim_mode = 0;

        switch (ctrl->sub_mode) {
        case CAM_SUBMODE_01:
        case CAM_SUBMODE_51:
            anim_mode = 1;
            break;
        case CAM_SUBMODE_02:
        case CAM_SUBMODE_49:
            anim_mode = 2;
            break;
        case CAM_SUBMODE_03:
        case CAM_SUBMODE_48:
            anim_mode = 3;
            break;
        case CAM_SUBMODE_24:
            if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x93) == 0) {
                PlayerCore_Leaf_0166(ctrl->figure, 0);
            } else {
                anim_mode = 5;
            }
            break;
        default:
            if (ctrl->sub_mode >= CAM_SUBMODE_08 && ctrl->sub_mode <= CAM_SUBMODE_33) {
                anim_mode = 4;
            }
            break;
        }
        PlayerCore_Leaf_0170(ctrl->figure, anim_mode);
    }

    if (gWorkMem_0459 == 0) {
        PlayerCore_Leaf_0166(ctrl->figure, 0);
    } else {
        PlayerCore_Leaf_0166(ctrl->figure, 1);
    }
}

s32 PlayerCore_Leaf_0064(void *node_ptr) {
    PlayerCamNode *node = node_ptr;
    PlayerCamCtrl *ctrl = node->ctrl;
    s32 force_increase = 0;
    s32 sub_mode = ctrl->sub_mode;

    if (sub_mode == 0 || (sub_mode >= 8 && sub_mode <= 33)) {
        force_increase = 1;
    }

    if (((ctrl->state_flags & 0xA0000000U) != 0U) && (force_increase == 0)) {
        ctrl->blend_alpha -= (f32)(1.0 / (f64)(30.0f * 1.5f));
        if (ctrl->blend_alpha < 0.0f) {
            ctrl->blend_alpha = 0.0f;
        }
    } else {
        ctrl->blend_alpha += (f32)(1.0 / (f64)(30.0f * 1.5f));
        if (1.0f < ctrl->blend_alpha) {
            ctrl->blend_alpha = 1.0f;
        }
    }
    return 0;
}

s32 PlayerCore_Leaf_0065(void *node_ptr) {
    PlayerCamNode *node = node_ptr;
    PlayerCamCtrl *ctrl = node->ctrl;
    f32 target = ctrl->target_max_dist;
    f32 cur = ctrl->max_dist;
    f32 denom = (target < cur) ? 5.0f : 30.0f;

    ctrl->max_dist = cur + (((target - cur) / denom) * 1.0f);
    ctrl->min_dist = ctrl->max_dist * (ctrl->base_min_dist / target);
    return 0;
}

s32 PlayerCore_Math_0066(void *base_pos_ptr, void *pos_ptr, s32 unused) {
    Vec3f *pos = pos_ptr;
    Vec3f sum;
    PlayerWallProbe probe;

    (void)unused;
    Archive_Leaf_0095(&sum, base_pos_ptr, pos_ptr);
    if (GfxVfx_Math_0006(&sum, 0x40A00000, (s32)0xC0A00000U, 0x40E00000, &probe) & 0x40000000) {
        return 0;
    }
    if (PlayerCore_Step_0158(probe.hits[0].surface_a, probe.hits[0].surface_b) != 0) {
        f32 push0;

        if (PlayerCore_Step_0158(probe.hits[1].surface_a, probe.hits[1].surface_b) != 0) {
            f32 push1;

            if (((probe.hits[0].dist + probe.hits[1].dist) * 0.5f) < 4.5999999f) {
                Archive_Leaf_0106(pos_ptr, 0.0f, 0.0f, 0.0f);
                return 1;
            }
            push1 = 7.0f - probe.hits[1].dist;
            pos->x += probe.hits[1].dir_x * push1;
            pos->z += probe.hits[1].dir_z * push1;
        }
        push0 = 7.0f - probe.hits[0].dist;
        pos->x += probe.hits[0].dir_x * push0;
        pos->z += probe.hits[0].dir_z * push0;
        return 1;
    }
    return 0;
}

s32 PlayerCore_Math_0067(void *base_pos_ptr, void *pos_ptr, f32 scale) {
    Vec3f *pos = pos_ptr;
    Vec3f sum;
    PlayerRayHit hit;
    s32 scale_bits;

    Archive_Leaf_0095(&sum, base_pos_ptr, pos_ptr);
    if (GfxVfx_Math_0003(&sum, &gStaticData_1632, &hit) & 0x40000000) {
        return 0;
    }
    if (PlayerCore_Step_0158(hit.surface_a, hit.surface_b) != 0) {
        pos->y = (f32)((f64)pos->y + ((15.0 + (f64)(hit.pos.y - sum.y)) * (f64)scale));
        return 1;
    }
    memcpy(&scale_bits, &scale, sizeof(scale_bits));
    return PlayerCore_Step_0068(base_pos_ptr, pos_ptr, scale_bits);
}

s32 PlayerCore_Step_0068(void *base_pos_ptr, void *pos_ptr, s32 scale_bits) {
    f32 scale;

    memcpy(&scale, &scale_bits, sizeof(scale));
    if (gWorkMem_0445 == 0x31) {
        Vec3f normal;
        Vec3f plane_pt;
        Vec3f sum;
        Vec3f out;

        if (PlayerCore_Leaf_0136(&normal) != 0 && PlayerCore_Math_0138(&plane_pt) != 0) {
            Archive_Leaf_0095(&sum, base_pos_ptr, pos_ptr);
            if (PlayerCore_Math_0069(&out, &plane_pt, &normal, &sum, &gStaticData_1689) != 0) {
                Archive_Leaf_0099(&out, &out, scale);
                Archive_Leaf_0095(pos_ptr, pos_ptr, &out);
                return 1;
            }
        }
    }
    return 0;
}

s32 PlayerCore_Math_0069(void *out_ptr, void *a_ptr, void *b_ptr, void *c_ptr, void *dir_ptr) {
    f32 denom = Archive_Leaf_0103(b_ptr, dir_ptr);

    if (denom != 0.0f) {
        f32 dot_ab = Archive_Leaf_0103(b_ptr, a_ptr);
        f32 dot_cb = Archive_Leaf_0103(b_ptr, c_ptr);
        f32 t = (dot_ab - dot_cb) / denom;

        if (t <= 1.0f) {
            Vec3f scaled;

            Archive_Leaf_0099(&scaled, dir_ptr, t);
            Archive_Leaf_0096(out_ptr, &scaled, dir_ptr);
            return 1;
        }
    }
    return 0;
}

s32 PlayerCore_Math_0070(void *base_pos_ptr, void *pos_ptr, s32 unused) {
    Vec3f *pos = pos_ptr;
    Vec3f sum;
    PlayerRayHit hit;

    (void)unused;
    Archive_Leaf_0095(&sum, base_pos_ptr, pos_ptr);
    if (GfxVfx_Math_0002(&sum, &gStaticData_1633, &hit) & 0x40000000) {
        return 0;
    }
    if (PlayerCore_Step_0158(hit.surface_a, hit.surface_b) != 0) {
        pos->y = (f32)((f64)pos->y - (10.0 - (f64)(hit.pos.y - sum.y)));
        return 1;
    }
    return 0;
}

void PlayerCore_Step_0071(void *node_ptr) {
    PlayerCore_Step_0074(node_ptr);
}

s32 PlayerCore_Leaf_0072(void *node_ptr) {
    PlayerCamNode *node = node_ptr;
    PlayerCamCtrl *ctrl = node->ctrl;
    void *raw_sub = gGameState.state_field_2960;
    const PlayerGameSubState *sub_state = raw_sub;

    ctrl->cam.pitch_target = 0;
    ctrl->cam.yaw_target = 0;
    ctrl->cam.pitch_cur = 0;
    ctrl->cam.yaw_cur = 0;
    ctrl->cam.scale = 1.0f;
    ctrl->cam.base_yaw = sub_state->cam_yaw;
    gGameState.state_field_2AE4 = 1;
    return 0;
}

void PlayerCore_Step_0073(void *node_ptr) {
    PlayerCamNode *node = node_ptr;
    PlayerCamCtrl *ctrl = node->ctrl;
    Vec3f hit_dir;
    Vec3f delta;

    if (PlayerCore_Math_0159(&hit_dir, &ctrl->pos, 10.0f) != 0) {
        Archive_Leaf_0096(&delta, &ctrl->target_pos, &ctrl->pos);
        if (Archive_Leaf_0103(&delta, &hit_dir) > 0.0f) {
            Archive_Math_0109(&delta, &delta, &hit_dir);
            Archive_Math_0094(&delta, &delta, 5.0f);
            Archive_Leaf_0095(&delta, &ctrl->pos, &delta);
            PlayerCore_Step_0043(node, &delta);
        }
    }
    gWorkMem_0466 = 0;
    PlayerCore_Step_0134(1);
}

void PlayerCore_Step_0074(void *node_ptr) {
    PlayerCore_Step_0075(node_ptr);
    PlayerCore_Math_0077(node_ptr);
    PlayerCore_Step_0078(node_ptr);
    PlayerCore_Math_0079(node_ptr);
}

s32 PlayerCore_Step_0075(void *node_ptr) {
    PlayerCamNode *node = node_ptr;
    PlayerCamCtrl *ctrl = node->ctrl;

    PlayerCore_Math_0146(&ctrl->cam.pos);
    return PlayerCore_Math_0076(&ctrl->cam.pos);
}

s32 PlayerCore_Math_0076(void *pos_ptr) {
    Vec3f *pos = pos_ptr;
    PlayerWallProbe probe;
    f32 radius = 7.0f;
    s32 radius_bits;

    if (gWorkMem_0445 == 9) {
        radius = 7.0f + 4.0f;
    }
    memcpy(&radius_bits, &radius, sizeof(radius_bits));
    if (GfxVfx_Math_0006(pos_ptr, 0x3DCCCCCD, (s32)0xC0400000U, radius_bits, &probe) & 0x40000000) {
        return 0;
    }
    if (probe.hits[0].surface_a != NULL) {
        f32 push0;

        if (probe.hits[1].surface_a != NULL) {
            f32 push1 = radius - probe.hits[1].dist;
            pos->x += probe.hits[1].dir_x * push1;
            pos->z += probe.hits[1].dir_z * push1;
        }
        push0 = radius - probe.hits[0].dist;
        pos->x += probe.hits[0].dir_x * push0;
        pos->z += probe.hits[0].dir_z * push0;
        return 1;
    }
    return 0;
}

s32 PlayerCore_Math_0077(void *node_ptr) {
    PlayerCamNode *node = node_ptr;
    PlayerCamCtrl *ctrl = node->ctrl;
    f32 sin_val;
    f32 cos_val;
    f32 clamped;
    u16 pad_bits = 0;
    const f32 step = 546.133362f;
    const f32 smooth = 0.333333343f;

    PlayerCore_Math_0118(0, &sin_val, &cos_val);
    ctrl->cam.pitch_target = (s32)((f64)ctrl->cam.pitch_target + ((f64)(step * cos_val) * 1.5));
    ctrl->cam.yaw_target = (s32)((f64)ctrl->cam.yaw_target - ((f64)(step * sin_val) * 1.5));

    memcpy(&pad_bits, gWorkMem_0423, sizeof(pad_bits));
    if (pad_bits & 0x800U) {
        ctrl->cam.pitch_target = (s32)((f32)ctrl->cam.pitch_target + step);
    }
    if (pad_bits & 0x400U) {
        ctrl->cam.pitch_target = (s32)((f32)ctrl->cam.pitch_target - step);
    }
    if (pad_bits & 0x200U) {
        ctrl->cam.yaw_target = (s32)((f32)ctrl->cam.yaw_target + step);
    }
    if (pad_bits & 0x100U) {
        ctrl->cam.yaw_target = (s32)((f32)ctrl->cam.yaw_target - step);
    }

    clamped = Archive_Leaf_0118((f32)ctrl->cam.pitch_target, -15473.7783f, 15473.7783f);
    ctrl->cam.pitch_target = (s32)clamped;
    ctrl->cam.pitch_cur = (s32)((f32)ctrl->cam.pitch_cur + ((f32)(ctrl->cam.pitch_target - ctrl->cam.pitch_cur) * smooth));
    ctrl->cam.yaw_cur = (s32)((f32)ctrl->cam.yaw_cur + ((f32)(ctrl->cam.yaw_target - ctrl->cam.yaw_cur) * smooth));
    return 0;
}

void PlayerCore_Step_0078(void *node_ptr) {
    PlayerCamNode *node = node_ptr;
    PlayerCamCtrl *ctrl = node->ctrl;
    void *raw_base = &gStaticData_1634;
    const Vec3f *base_vec = raw_base;
    Vec3f offset = *base_vec;

    Archive_Math_0111(&offset, &offset, &gStaticData_0562, -ctrl->cam.pitch_cur);
    Archive_Math_0111(&offset, &offset, &gStaticData_0561, ctrl->cam.yaw_cur + ctrl->cam.base_yaw);
    Archive_Leaf_0095(&ctrl->cam.look_pos, &ctrl->cam.pos, &offset);
}
