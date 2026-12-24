/* Homing boomerang/projectile initialization, targeting, collision, and return update logic. */
#include "game_api.h"
#include "gfx/render_pipeline_zeta.h"

static void Zeta_DispatchState(ZetaProjectileNode *node) {
    ZetaStateSlot *slot = &node->state_stack[node->state_depth];
    void *raw_tbl = &gStaticData_0230;
    ZetaStateHandler *handlers = raw_tbl;

    slot->step++;
    handlers[slot->handler_id](node);
}

static void Zeta_AdvanceAndDispatch(ZetaProjectileNode *node) {
    void *raw_fn = CoreObj_Leaf_0044;
    ZetaLeaf44Fn advance_fn = raw_fn;

    advance_fn(&node->state_stack[0], &node->state_depth, 2);
    Zeta_DispatchState(node);
}

static ZetaSceneNode *Zeta_GetPlayerAttachNode(ZetaGameStateView *gs, int deep_child) {
    ZetaSceneNode *base = gs->scene_root->child_14->child_14->child_14->prev_or_alt;

    if (!(gs->player_info->flags_0E & 0x40U)) {
        base = base->prev_or_alt;
    }
    if (deep_child) {
        return base->child_14->child_14;
    }
    return base;
}

static f32 Zeta_Sqrt(f32 x) {
    void *raw_fn = __osSdkHelper_118;
    ZetaSqrtFn sqrt_fn = raw_fn;

    return sqrt_fn(x);
}

static f32 Zeta_Sin(u16 angle) {
    void *raw_fn = sins;
    ZetaTrigFn sin_fn = raw_fn;

    return (f32)sin_fn(angle);
}

static f32 Zeta_Cos(u16 angle) {
    void *raw_fn = coss;
    ZetaTrigFn cos_fn = raw_fn;

    return (f32)cos_fn(angle);
}

static void Zeta_UpdateLookupTargetMask(void *target, u16 mask_bit, int enable) {
    void *raw_cnt = &gLookupRecordCount;
    s32 *cnt_ptr = raw_cnt;
    s32 count = *cnt_ptr;
    void *raw_tbl = &gLookupRecordTable;
    ZetaLookupEntry *entries = raw_tbl;
    s32 i;

    for (i = 0; i < count; i++) {
        if (entries[i].target == target) {
            if (enable) {
                entries[i].flags |= mask_bit;
            } else {
                entries[i].flags &= (u16)(~mask_bit);
            }
            break;
        }
    }
}

static void Zeta_ApplyMatrixRotation(ZetaRenderObj *render_obj, const ZetaProjBody *body, f32 dx, f32 dy, f32 dz) {
    ZetaTransformMat mat;
    void *raw_rot_fn = CoreMath_Math_0003;
    ZetaMatRotateFn rot_fn = raw_rot_fn;

    CoreObj_Math_0092(&mat, body->rot_x, dx, dy, dz);
    rot_fn(render_obj, body->rot_y, mat.m[2][0], mat.m[2][1], mat.m[2][2]);
}

static void Zeta_LaunchAlongDelta(ZetaProjBody *body, f32 dx, f32 dy, f32 dz, f32 speed) {
    void *raw_cfg = &gWorkMem_0462;
    ZetaPhysicsConfig **cfg_ptr = raw_cfg;
    s16 steps;
    Vec3f dir;
    f64 cur_steps;

    steps = (s16)(Zeta_Sqrt((dz * dz) + (dx * dx)) / speed);
    body->step_total = steps;
    body->step_count = steps;
    if (steps != 0) {
        f64 inv_steps = (f64)steps;
        f32 max_accel = (f32)((f64)(*cfg_ptr)->gravity * -2.0);
        f32 ax = (f32)(((f64)body->vel.x * -2.0) / inv_steps);
        f32 ay = (f32)(((f64)body->vel.y * -2.0) / inv_steps);
        f32 az = (f32)(((f64)body->vel.z * -2.0) / inv_steps);

        body->accel.x = ax;
        body->accel.y = ay;
        body->accel.z = az;
        if (max_accel < Zeta_Sqrt((ax * ax) + (ay * ay) + (az * az))) {
            CoreObj_Math_0100(&body->accel, max_accel);
        }
    }
    dir.x = dx;
    dir.y = dy;
    dir.z = dz;
    CoreObj_Math_0100(&dir, 1.0f);
    body->vel.x = dir.x * speed;
    body->vel.y = dir.y * speed;
    body->vel.z = dir.z * speed;
    cur_steps = (f64)body->step_count;
    body->vel.x = (f32)((f64)body->vel.x + (0.5 * (f64)(-body->accel.x) * cur_steps));
    body->vel.y = (f32)((f64)body->vel.y + (0.5 * (f64)(-body->accel.y) * cur_steps));
    body->vel.z = (f32)((f64)body->vel.z + (0.5 * (f64)(-body->accel.z) * cur_steps));
}

static void Zeta_StepSpinAngles(ZetaProjBody *body, f32 frame_scale, void *c_deg_raw, void *c_bin_raw, void *c_rate_raw) {
    f64 *c_deg = c_deg_raw;
    f64 *c_bin = c_bin_raw;
    f64 *c_rate = c_rate_raw;
    f64 deg_per_frame = *c_deg / (f64)frame_scale;

    body->rot_x = (s16)((f64)body->rot_x - ((*c_rate * deg_per_frame) * *c_bin));
    body->rot_y = (s16)((f64)body->rot_y - ((3.0 * deg_per_frame) * *c_bin));
}

void GfxRender_Math_0079(void *node_raw) {
    ZetaProjectileNode *node = node_raw;
    ZetaProjBody *body = &node->work->body;
    Vec3f probe_pos;
    Vec3f delta;
    ZetaSurfaceProbe probe;

    if (!(body->ray.flags & 0x40000000U)) {
        return;
    }
    probe_pos = body->ray.hit_pos;
    delta.x = probe_pos.x - body->lead_pos.x;
    delta.y = probe_pos.y - body->lead_pos.y;
    delta.z = probe_pos.z - body->lead_pos.z;
    if (Zeta_Sqrt((delta.z * delta.z) + (delta.x * delta.x)) > 25.0) {
        CoreObj_Math_0100(&delta, -25.0f);
        probe_pos.x += delta.x;
        probe_pos.z += delta.z;
    }
    GfxRender_Math_0090(&probe_pos, &probe);
    if ((probe.flags & 0x800U) && (probe.dy > -25.0)) {
        probe_pos.y += probe.dy;
        body->ray.hit_pos = probe_pos;
    }
}

void GfxRender_Leaf_0080(void *node_raw) {
    ZetaProjectileNode *node = node_raw;
    s16 depth = (s16)(node->state_depth + 1);

    node->state_depth = depth;
    Zeta_DispatchState(node);
    node->state_depth = (s16)(node->state_depth - 1);
}

void GfxRender_Math_0081(void *node_raw) {
    ZetaProjectileNode *node = node_raw;
    void *raw_gs = &gGameState;
    ZetaGameStateView *gs = raw_gs;
    ZetaProjHeader *hdr;
    ZetaProjBody *body;
    ZetaRenderObj *render_obj;
    ZetaVfxCtrl *vfx;
    void *raw_init;
    void **init_ptr;
    void *raw_scale_tbl;
    f32 *scale_tbl;
    void *raw_spawn_fn;
    ZetaSpriteSpawnFn spawn_fn;
    void *sprite;
    ZetaSceneNode *attach_node;
    Vec3f delta;
    f32 step_speed;
    f32 adj_speed;
    f32 horiz_dist;
    Vec3f dir;
    void *raw_leaf_fn;
    ZetaLeaf39Fn leaf_fn;
    void *raw_sfx_fn;
    ZetaSfxPlayFn sfx_fn;

    if (CoreObj_Step_0067(node, 0, 0xB8, 0) == 0) {
        node->destroy_cb(node);
        return;
    }
    hdr = node->work;
    body = &hdr->body;
    body->proj_mode = 2;
    body->kind = (s16)node->work_param;
    body->mask_bit = 1;
    body->variant = gs->variant_2B66;

    for (;;) {
        u16 mask = body->mask_bit;
        u16 used = gs->player_info->active_mask;

        if (!(used & mask)) {
            gs->player_info->active_mask = used | mask;
            break;
        }
        mask = (u16)(mask << 1);
        body->mask_bit = mask;
        if (!(mask & 0xFFU)) {
            break;
        }
    }
    if (body->mask_bit == 0) {
        node->destroy_cb(node);
        return;
    }

    raw_init = &gStaticData_1622;
    init_ptr = raw_init;
    render_obj = CoreObj_Math_0131(0x210, *init_ptr);
    node->render_obj = render_obj;
    if (render_obj == NULL) {
        node->destroy_cb(node);
        return;
    }
    render_obj->draw_list_seg = CVL_SEG06_OFF_0068F0;
    render_obj->palette_or_ctx = gs->ctx_2B18;

    vfx = GfxVfx_Step_0012(render_obj, 2, 0x100);
    hdr->vfx_ctrl = vfx;
    if (vfx == NULL) {
        node->destroy_cb(node);
        return;
    }
    vfx->flags_0A = (u16)((vfx->flags_0A & 0xF9FFU) | 0x800U);
    vfx->hit_type = 1;
    vfx->param_60 = 30.0f;
    vfx->flags_0A = (u16)((vfx->flags_0A & 0x8FFFU) | 0x3000U);
    raw_scale_tbl = &gStaticData_0233;
    scale_tbl = raw_scale_tbl;
    vfx->scale_06 = (s16)(scale_tbl[body->variant] * 1000.0f);

    raw_spawn_fn = UiSprite_Step_0114;
    spawn_fn = raw_spawn_fn;
    sprite = spawn_fn(render_obj, 0x32, 0x32, NULL, 0, 0x20000000);
    if (sprite != NULL) {
        void *raw_color_tbl = &gStaticData_0234;
        Vec3f *color_tbl = raw_color_tbl;

        UiSprite_Math_0138(sprite, &color_tbl[body->variant], 0x2000);
    }

    {
        static const ZetaVfxColorPair sVariantColors[3] = {
            { 0x0040FF00, (s32)0xD900A018U },
            { (s32)0xDC40A500U, (s32)0xFF00A018U },
            { (s32)0xFF40A700U, 0x2800A018 },
        };
        void *raw_vfx_fn = GfxVfx_Step_0221;
        ZetaVfxSpawnFn vfx_spawn_fn = raw_vfx_fn;

        if ((body->variant >= 0) && (body->variant < 3)) {
            vfx_spawn_fn(
                0,
                0,
                0,
                0,
                0x1E,
                0,
                sVariantColors[body->variant].primary,
                sVariantColors[body->variant].secondary,
                1,
                node,
                &render_obj->extra_78
            );
        }
    }

    if (node->trail_ctrl != NULL) {
        node->trail_ctrl->flags_68 &= 0xF0ECU;
        node->trail_ctrl->val_64 = 0;
        node->trail_ctrl->val_65 = 0;
        if (node->trail_ctrl != NULL) {
            node->trail_ctrl->flags_68 |= 0x80U;
        }
        if (node->trail_ctrl != NULL) {
            node->trail_ctrl->flags_68 &= (u16)(~CVL_FLAG_HIGH_BIT16);
        }
        node->trail_ctrl->val_63 = 0;
        node->trail_ctrl->flags_68 &= 0xFFBFU;
    }
    if (node->trail_ctrl != NULL) {
        node->trail_ctrl->mode_60 = 5;
    }
    if ((node->trail_ctrl != NULL) && !(node->trail_ctrl->flags_68 & 0x100U)) {
        node->trail_ctrl->val_64 = 0;
        node->trail_ctrl->val_66 = 0x64;
        if (node->trail_ctrl != NULL) {
            node->trail_ctrl->flags_68 &= 0xFF7FU;
        }
        node->trail_ctrl->flags_68 |= 0x10U;
    }
    if ((node->trail_ctrl != NULL) && !(node->trail_ctrl->flags_68 & 0x200U)) {
        node->trail_ctrl->val_65 = (u8)(gs->frame_scale * gStaticData_0891);
        node->trail_ctrl->val_67 = 0x19;
        if (node->trail_ctrl != NULL) {
            node->trail_ctrl->flags_68 &= 0xFF7FU;
        }
        node->trail_ctrl->flags_68 |= 0x18U;
    }

    attach_node = Zeta_GetPlayerAttachNode(gs, 1);
    CoreMath_Step_0098(attach_node);

    body->base_pos = attach_node->world_pos;
    body->lead_pos = body->base_pos;
    render_obj->pos = body->base_pos;
    body->trail_pts[0] = body->base_pos;
    body->trail_pts[1] = body->base_pos;
    body->trail_pts[2] = body->base_pos;
    CoreObj_Leaf_0011(&gWorkMem_0164, &body->ray, 0x24);

    if ((body->ray.flags >> 29) != 0) {
        Vec3f *resolved;

        body->flags |= 0x8000U;
        node->timer_06 = (s16)(gs->frame_scale * gStaticData_0892);
        node->timer_04 = (s16)(gs->frame_scale * gStaticData_0892);
        if (body->ray.flags & 0x40000000U) {
            body->saved_target = body->ray.target;
        }
        resolved = TransformNode_ResolveBuffer(&body->ray);
        delta.x = resolved->x - body->base_pos.x;
        delta.y = resolved->y - body->base_pos.y;
        delta.z = resolved->z - body->base_pos.z;
        if (body->ray.flags & 0x40000000U) {
            Zeta_UpdateLookupTargetMask(body->ray.target, body->mask_bit, 1);
        }
    } else {
        f32 range = gs->player_info->param_150->throw_range;
        u16 yaw = gs->scene_root->yaw;
        f32 fwd_x = range * (Zeta_Cos(yaw) / gStaticData_0893);
        f32 fwd_y = (f32)((f64)gs->player_info->height_274 * 0.5);
        f32 fwd_z = range * -(Zeta_Sin(yaw) / gStaticData_0894);

        node->timer_06 = 1;
        node->timer_04 = (s16)(gs->frame_scale * 0.0f);
        delta.x = (fwd_x + gs->scene_root->pos.x) - body->base_pos.x;
        delta.y = (fwd_y + gs->scene_root->pos.y) - body->base_pos.y;
        delta.z = (fwd_z + gs->scene_root->pos.z) - body->base_pos.z;
    }

    {
        void *raw_spd = &gStaticData_0231;
        f32 *speed_tbl = raw_spd;
        void *raw_kind = &gStaticData_0232;
        f32 *kind_tbl = raw_kind;

        step_speed = (f32)((f64)speed_tbl[gs->speed_level] * (1.0 / (f64)gs->frame_scale)) * kind_tbl[body->kind];
    }
    horiz_dist = Zeta_Sqrt((delta.z * delta.z) + (delta.x * delta.x));
    adj_speed = step_speed;
    if (horiz_dist != 0.0f) {
        f32 inv_dist = (f32)(1.0 / (f64)horiz_dist);
        f32 proj = (gs->player_info->dir_x * (delta.x * inv_dist)) + ((delta.z * inv_dist) * gs->player_info->dir_z);

        if (proj > 0.0) {
            adj_speed += proj;
        }
    }
    {
        s16 steps = (s16)(horiz_dist / adj_speed);

        body->step_count = steps;
        body->step_total = steps;
    }
    dir = delta;
    CoreObj_Math_0100(&dir, 1.0f);
    body->vel.x = dir.x * adj_speed;
    body->vel.y = dir.y * adj_speed;
    body->vel.z = dir.z * adj_speed;
    {
        f64 cur_steps = (f64)body->step_count;

        body->vel.x = (f32)((f64)body->vel.x + (0.5 * (f64)(-body->accel.x) * cur_steps));
        body->vel.y = (f32)((f64)body->vel.y + (0.5 * (f64)(-body->accel.y) * cur_steps));
        body->vel.z = (f32)((f64)body->vel.z + (0.5 * (f64)(-body->accel.z) * cur_steps));
    }
    Zeta_ApplyMatrixRotation(render_obj, body, delta.x, delta.y, delta.z);
    Zeta_StepSpinAngles(body, gs->frame_scale, &gStaticData_0895, &gStaticData_0896, &gStaticData_0897);

    if (body->kind == 0) {
        raw_sfx_fn = Archive_Math_0176;
        sfx_fn = raw_sfx_fn;
        sfx_fn(0x21A, &gs->scene_root->pos);
    }
    node->flags |= 0x1000U;
    raw_leaf_fn = CoreObj_Leaf_0039;
    leaf_fn = raw_leaf_fn;
    leaf_fn(&node->state_stack[0], &node->state_depth);
}

void GfxRender_Math_0082(void *node_raw) {
    ZetaProjectileNode *node = node_raw;
    ZetaProjHeader *hdr = node->work;
    ZetaVfxCtrl *vfx = hdr->vfx_ctrl;
    ZetaRenderObj *render_obj = node->render_obj;
    ZetaProjBody *body = &hdr->body;
    void *raw_gs = &gGameState;
    ZetaGameStateView *gs = raw_gs;
    Vec3f *target_pos;
    s16 steps_left;
    f32 steps_f;
    f32 half_t2;
    f32 err_x;
    f32 err_y;
    f32 err_z;
    f32 thresh;
    f32 blend;
    f32 next_x;
    f32 next_y;
    f32 next_z;
    Vec3f move_delta;
    s32 hit_res;

    target_pos = TransformNode_ResolveBuffer(&body->ray);
    steps_left = body->step_count;
    steps_f = (f32)steps_left;
    half_t2 = (f32)((f64)(steps_left * steps_left) * 0.5);
    err_x = target_pos->x - (body->lead_pos.x + (body->vel.x * steps_f) + (body->accel.x * half_t2));
    err_y = target_pos->y - (body->lead_pos.y + (body->vel.y * steps_f) + (body->accel.y * half_t2));
    err_z = target_pos->z - (body->lead_pos.z + (body->vel.z * steps_f) + (body->accel.z * half_t2));
    thresh = (body->flags & 0x2000U) ? 30.0f : 10.0f;

    if (steps_left != 0) {
        if (Zeta_Sqrt((err_x * err_x) + (err_z * err_z)) < thresh) {
            f32 weight = 0.5f;

            if (body->step_total != 0) {
                weight = (f32)(0.5f + ((0.5 * (f64)body->step_count) / (f64)body->step_total));
            }
            body->lead_pos.x += err_x * weight;
            body->lead_pos.y += err_y * weight;
            body->lead_pos.z += err_z * weight;
        }
    }

    body->base_pos.x += body->vel.x;
    body->base_pos.y += body->vel.y;
    body->base_pos.z += body->vel.z;
    body->lead_pos.x += body->vel.x;
    body->lead_pos.y += body->vel.y;
    body->lead_pos.z += body->vel.z;
    body->vel.x += body->accel.x;
    body->vel.y += body->accel.y;
    body->vel.z += body->accel.z;
    if (body->step_count == 0) {
        body->accel.x *= 0.75f;
        body->accel.y *= 0.75f;
        body->accel.z *= 0.75f;
    }

    blend = 1.0f;
    if (body->step_total != 0) {
        blend = 1.0f - ((f32)body->step_count / (f32)body->step_total);
    }
    next_x = ((body->lead_pos.x - body->base_pos.x) * blend) + body->base_pos.x;
    next_y = ((body->lead_pos.y - body->base_pos.y) * blend) + body->base_pos.y;
    next_z = ((body->lead_pos.z - body->base_pos.z) * blend) + body->base_pos.z;
    move_delta.x = next_x - render_obj->pos.x;
    move_delta.y = next_y - render_obj->pos.y;
    move_delta.z = next_z - render_obj->pos.z;
    render_obj->pos.x = next_x;
    render_obj->pos.y = next_y;
    render_obj->pos.z = next_z;

    if (body->flags & 0x2000U) {
        ZetaSceneNode *ret_node = Zeta_GetPlayerAttachNode(gs, 0);
        f32 dx = render_obj->pos.x - ret_node->world_pos.x;
        f32 dy = render_obj->pos.y - ret_node->world_pos.y;
        f32 dz = render_obj->pos.z - ret_node->world_pos.z;

        if (Zeta_Sqrt((dx * dx) + (dy * dy) + (dz * dz)) < 10.0) {
            Zeta_AdvanceAndDispatch(node);
            return;
        }
    }

    {
        s16 tick = body->coll_tick;

        body->coll_tick = (s16)(tick + 1);
        hit_res = GfxRender_Math_0088(node, tick);
    }
    if (hit_res < 0) {
        Zeta_AdvanceAndDispatch(node);
        return;
    }
    if (hit_res != 0) {
        Vec3f norm_vel;
        void *raw_c898 = &gStaticData_0898;
        f64 *c898 = raw_c898;
        f64 dot;

        CoreObj_Math_0100(&move_delta, 1.0f);
        render_obj->pos.x = body->impact_pos.x - move_delta.x;
        render_obj->pos.y = body->impact_pos.y - move_delta.y;
        render_obj->pos.z = body->impact_pos.z - move_delta.z;
        norm_vel = body->vel;
        if (Zeta_Sqrt((norm_vel.z * norm_vel.z) + ((norm_vel.x * norm_vel.x) + (norm_vel.y * norm_vel.y))) != 0.0f) {
            CoreObj_Math_0100(&norm_vel, 1.0f);
        }
        dot = (f64)((body->hit_normal.z * norm_vel.z) + ((norm_vel.x * body->hit_normal.x) + (norm_vel.y * body->hit_normal.y)));
        if (dot < *c898) {
            s32 spark_kind = (body->hit_kind == 4) ? 2 : 0;
            void *raw_sfx_tbl = &gStaticData_0235;
            u16 *sfx_tbl = raw_sfx_tbl;
            void *raw_sfx_fn = Archive_Math_0176;
            ZetaSfxPlayFn sfx_fn = raw_sfx_fn;

            ActorCore_Math_0053(
                spark_kind,
                &render_obj->pos,
                &body->vel,
                &body->hit_normal,
                3.0f,
                1.0f,
                ZETA_COLOR_SPARK_PRIMARY,
                (s32)ZETA_COLOR_SPARK_SECONDARY
            );
            sfx_fn(sfx_tbl[body->variant], &render_obj->pos);
        }
        if (dot > -0.5) {
            f32 two_vn = (f32)(2.0 * (f64)((body->hit_normal.z * body->vel.z) + ((body->vel.x * body->hit_normal.x) + (body->vel.y * body->hit_normal.y))));

            body->lead_pos = render_obj->pos;
            body->base_pos = body->lead_pos;
            body->vel.x -= body->hit_normal.x * two_vn;
            body->vel.y -= body->hit_normal.y * two_vn;
            body->vel.z -= body->hit_normal.z * two_vn;
            node->timer_04 = 0;
            body->coll_tick = 0;
            body->step_count = node->timer_04;
            body->trail_pts[0] = body->lead_pos;
            body->trail_pts[1] = body->lead_pos;
            body->trail_pts[2] = body->lead_pos;
        } else {
            void *raw_fn = CoreObj_Leaf_0044;
            ZetaLeaf44Fn advance_fn = raw_fn;

            advance_fn(&node->state_stack[0], &node->state_depth, 2);
        }
    }

    Zeta_ApplyMatrixRotation(render_obj, body, move_delta.x, move_delta.y, move_delta.z);
    Zeta_StepSpinAngles(body, gs->frame_scale, &gStaticData_0899, &gStaticData_0900, &gStaticData_0901);

    if ((vfx->active_4B != 0) && (vfx->frame_1C != body->vfx_state_30)) {
        body->vfx_state_30 = vfx->frame_1C;
        body->flags &= (u16)(~CVL_FLAG_HIGH_BIT16);
        node->timer_04 = 0;
        body->step_count = node->timer_04;
    }

    if (!(body->flags & 0x2000U) && (body->step_count == 0)) {
        node->timer_04 = (s16)(node->timer_04 - 1);
        if (node->timer_04 < 0) {
            if (node->timer_06 != 0) {
                RenderPipelineZetaZetaRayHit search_hit;
                void *raw_entry;
                ZetaLookupEntry *hit_entry;

                node->timer_06 = (s16)(node->timer_06 - 1);
                if ((node->timer_06 == 0) && !(body->flags & 0x1000U)) {
                    body->flags |= 0x1000U;
                    if (body->saved_target != NULL) {
                        Zeta_UpdateLookupTargetMask(body->saved_target, body->mask_bit, 0);
                    }
                }
                raw_entry = GfxRender_Math_0070(&search_hit, &render_obj->pos, body->mask_bit);
                hit_entry = raw_entry;
                if ((search_hit.flags & 0x40000000U) && (search_hit.dist < 200.0)) {
                    body->flags |= 0x8000U;
                    CoreObj_Leaf_0011(&search_hit, &body->ray, 0x24);
                    node->timer_06 = (s16)(gs->frame_scale * gStaticData_0902);
                    node->timer_04 = (s16)(gs->frame_scale * gStaticData_0902);
                    hit_entry->flags |= body->mask_bit;
                    body->base_pos = render_obj->pos;
                    body->lead_pos = render_obj->pos;
                    Zeta_LaunchAlongDelta(
                        body,
                        body->ray.hit_pos.x - body->lead_pos.x,
                        body->ray.hit_pos.y - body->lead_pos.y,
                        body->ray.hit_pos.z - body->lead_pos.z,
                        (f32)((1.0 / (f64)gs->frame_scale) * 120.0)
                    );
                }
            } else {
                ZetaSceneNode *ret_node = Zeta_GetPlayerAttachNode(gs, 0);

                body->flags |= 0x2000U;
                body->base_pos = render_obj->pos;
                body->lead_pos = render_obj->pos;
                body->ray.flags = CVL_FLAG_HIGH_BIT32;
                body->ray.owner = ret_node;
                Zeta_LaunchAlongDelta(
                    body,
                    ret_node->world_pos.x - body->lead_pos.x,
                    ret_node->world_pos.y - body->lead_pos.y,
                    ret_node->world_pos.z - body->lead_pos.z,
                    (f32)((1.0 / (f64)gs->frame_scale) * 120.0)
                );
            }
        }
    }

    if (body->step_count != 0) {
        body->step_count = (s16)(body->step_count - 1);
    }
}
