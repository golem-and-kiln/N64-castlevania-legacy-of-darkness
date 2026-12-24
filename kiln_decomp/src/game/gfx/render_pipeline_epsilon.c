/* Projectile targeting, trajectory setup, simulation, and impact handling. */

#include "game_api.h"
#include "gfx/render_pipeline_epsilon.h"

static void GfxRender_DispatchPushState(GfxRenderNode *node, void *raw_table) {
    GfxRenderStateHandler *handlers = raw_table;
    s16 depth = node->state_depth + 1;

    node->state_depth = depth;
    node->state_stack[depth * 2] += 1;
    handlers[node->state_stack[(depth * 2) + 1]](node);
    node->state_depth -= 1;
}

static void GfxRender_DispatchCurrentState(GfxRenderNode *node, void *raw_table) {
    GfxRenderStateHandler *handlers = raw_table;
    s16 depth = node->state_depth;

    node->state_stack[depth * 2] += 1;
    handlers[node->state_stack[(depth * 2) + 1]](node);
}

static void GfxRender_InitSubTarget(GfxSubTarget *sub, f32 time_scale, u8 default_param_64) {
    if (sub == NULL) {
        return;
    }

    sub->flags_68 &= 0xF0EC;
    sub->param_64 = 0;
    sub->param_65 = 0;
    sub->flags_68 |= 0x80;
    sub->flags_68 &= 0x7FFF;
    sub->param_63 = 0;
    sub->flags_68 &= 0xFFBF;
    sub->mode_60 = 5;

    if ((sub->flags_68 & 0x100) == 0) {
        sub->param_64 = default_param_64;
        sub->param_66 = 0x64;
        sub->flags_68 = (sub->flags_68 & 0xFF7F) | 0x10;
    }

    if ((sub->flags_68 & 0x200) == 0) {
        sub->param_65 = (u8)(time_scale * 0.100000001f);
        sub->param_67 = 0x19;
        sub->flags_68 = (sub->flags_68 & 0xFF7F) | 0x18;
    }
}

static GfxBoneNode *GfxRender_ResolveOriginBone(RenderPipelineEpsilonGfxGameStateView *gs) {
    GfxBoneNode *base = gs->player_actor->next_14->next_14->next_14->child_10;
    GfxBoneNode *bone;

    if ((gs->player_ctrl->flags_0E & 0x40) != 0) {
        bone = base->next_14->next_14;
    } else {
        bone = base->child_10->next_14->next_14;
    }

    CoreMath_Step_0098(bone);
    return bone;
}

static void GfxRender_SetOriginAndTrail(GfxProjMotion *motion, GfxFigureModel *model, Vec3f pos) {
    motion->start_pos = pos;
    motion->end_pos = pos;
    if (model != NULL) {
        model->pos = pos;
    }
    motion->trail_pos[0] = pos;
    motion->trail_pos[1] = pos;
    motion->trail_pos[2] = pos;
}

static void GfxRender_ComputeLaunchVelocity(
    GfxProjMotion *motion,
    Vec3f delta,
    f32 base_speed,
    f32 ctrl_dir_x,
    f32 ctrl_dir_z,
    f32 gravity
) {
    f32 horiz_dist = sqrtf((delta.z * delta.z) + (delta.x * delta.x));
    f32 speed = base_speed;
    Vec3f dir = delta;
    s16 steps;

    if (horiz_dist != 0.0f) {
        f32 inv_dist = (f32)(1.0 / (f64)horiz_dist);
        f32 forward_dot = (ctrl_dir_x * (delta.x * inv_dist)) + ((delta.z * inv_dist) * ctrl_dir_z);
        if ((f64)forward_dot > 0.0) {
            speed += forward_dot;
        }
    }

    steps = (s16)(horiz_dist / speed);
    motion->step_timer = steps;
    motion->total_steps = steps;
    motion->gravity = gravity;

    CoreObj_Math_0100(&dir, 1.0f);
    motion->vel.x = dir.x * speed;
    motion->vel.y = dir.y * speed;
    motion->vel.z = dir.z * speed;
    motion->vel.y = (f32)((f64)motion->vel.y + (0.5 * -(f64)motion->gravity * (f64)motion->step_timer));
}

static void GfxRender_AdvanceMotion(
    GfxProjMotion *motion,
    GfxFigureModel *model,
    Vec3f *target_pos,
    Vec3f *out_delta
) {
    s16 step = motion->step_timer;
    f32 step_f = (f32)step;
    f32 err_x = target_pos->x - (motion->end_pos.x + (motion->vel.x * step_f));
    f32 err_z = target_pos->z - (motion->end_pos.z + (motion->vel.z * step_f));
    f32 vx;
    f32 vy;
    f32 vz;
    f32 t;
    Vec3f cur_pos;

    if (step != 0) {
        f32 err_dist = sqrtf((err_x * err_x) + (err_z * err_z));
        if ((f64)err_dist < 10.0) {
            s16 total = motion->total_steps;
            f32 blend = 0.5f;
            if (total != 0) {
                blend = (f32)(0.5 + ((0.5 * (f64)motion->step_timer) / (f64)total));
            }
            motion->end_pos.x += err_x * blend;
            motion->end_pos.z += err_z * blend;
        }
    }

    vx = motion->vel.x;
    vy = motion->vel.y;
    vz = motion->vel.z;

    motion->start_pos.x += vx;
    motion->start_pos.y += vy;
    motion->start_pos.z += vz;
    motion->end_pos.x += vx;
    motion->end_pos.y += vy;
    motion->end_pos.z += vz;
    motion->vel.y = vy + motion->gravity;

    t = 1.0f;
    if (motion->total_steps != 0) {
        t = 1.0f - ((f32)motion->step_timer / (f32)motion->total_steps);
    }

    cur_pos.x = ((motion->end_pos.x - motion->start_pos.x) * t) + motion->start_pos.x;
    cur_pos.y = ((motion->end_pos.y - motion->start_pos.y) * t) + motion->start_pos.y;
    cur_pos.z = ((motion->end_pos.z - motion->start_pos.z) * t) + motion->start_pos.z;

    out_delta->x = cur_pos.x - model->pos.x;
    out_delta->y = cur_pos.y - model->pos.y;
    out_delta->z = cur_pos.z - model->pos.z;
    model->pos = cur_pos;
}

void * GfxRender_Step_0069(void *pos, void *node, u32 param) {
    GfxRenderNode *obj = node;
    GfxProjContext *ctx;
    void *raw_count = gLookupRecordCount;
    s32 *count_ptr = raw_count;
    s32 count = *count_ptr;
    void *raw_table = gLookupRecordTable;
    GfxLookupEntry *entries = raw_table;
    s32 i;

    if (Memory_IsInArenaBounds(node) == 0) {
        return NULL;
    }
    if ((obj->flags & 0x1000) == 0) {
        return NULL;
    }

    ctx = obj->ctx;
    if (((u32)(size_t)ctx >> 28) != 8) {
        return NULL;
    }
    if (((u32)(size_t)ctx->vfx >> 28) != 8) {
        return NULL;
    }

    for (i = 0; i < count; i++) {
        if (node == entries[i].owner) {
            if (((entries[i].flags & 1) != 0) && (GfxVfx_Math_0050(node, pos, (s32)param) != NULL)) {
                return &entries[i];
            }
            return NULL;
        }
    }

    return NULL;
}

void * GfxRender_Math_0070(void *hit_info, void *origin, u16 filter_mask) {
    GfxTargetHitInfo *info = hit_info;
    Vec3f *orig = origin;
    f32 best_dist = 10000.0f;
    void *best_entry = NULL;
    void *best_owner = NULL;
    u32 best_part_id = 0;
    Vec3f best_pos = { 0.0f, 0.0f, 0.0f };
    Vec3f cand_pos;
    u32 cand_part_id;
    GfxTargetEntry *entry;

    CoreObj_Leaf_0010(hit_info, 0x24);
    GfxRender_Leaf_0067();

    entry = GfxRender_Step_0068(&cand_pos, &cand_part_id);
    while (entry != NULL) {
        if ((entry->mask_flags & filter_mask) == 0) {
            f32 dx = cand_pos.x - orig->x;
            f32 dy = cand_pos.y - orig->y;
            f32 dz = cand_pos.z - orig->z;
            f32 dist = sqrtf((dz * dz) + ((dx * dx) + (dy * dy)));
            if (dist < best_dist) {
                best_entry = entry;
                best_dist = dist;
                best_owner = entry->owner;
                best_part_id = cand_part_id;
                best_pos = cand_pos;
            }
        }
        entry = GfxRender_Step_0068(&cand_pos, &cand_part_id);
    }

    if ((f64)best_dist < 6.11035156) {
        info->flags |= 0x40000000;
        info->target_obj = best_owner;
        info->distance = best_dist;
        info->target_part_id = best_part_id;
        info->hit_pos = best_pos;
        return best_entry;
    }

    return NULL;
}

void GfxRender_Leaf_0071(void *node) {
    GfxRenderNode *obj = node;

    GfxRender_DispatchPushState(obj, gStaticData_0220);
}

void GfxRender_Math_0072(void *node) {
    GfxRenderNode *obj = node;
    void *raw_gs = &gGameState;
    RenderPipelineEpsilonGfxGameStateView *gs = raw_gs;
    void *raw_data_ptr = gStaticData_1622;
    void **data_ptr_slot = raw_data_ptr;
    void *raw_scales = gStaticData_0222;
    f32 *scales = raw_scales;
    void *raw_speeds = gStaticData_0221;
    f32 *speeds = raw_speeds;
    void *raw_sounds = gStaticData_0223;
    u16 *sounds = raw_sounds;
    GfxProjContext *ctx;
    GfxProjMotion *motion;
    GfxFigureModel *model;
    GfxVfxTarget *vfx;
    GfxBoneNode *bone;
    Vec3f delta;
    f32 base_speed;

    if (CoreObj_Step_0067(node, 0, 0xB8, 0) == 0) {
        obj->callback(obj);
        return;
    }

    ctx = obj->ctx;
    motion = &ctx->motion;
    motion->type_id = 0;
    motion->param_04 = (s16)obj->spawn_param;
    motion->style_id = gs->active_style;

    model = CoreObj_Math_0131(0x210, *data_ptr_slot);
    obj->model = model;
    if (model == NULL) {
        obj->callback(obj);
        return;
    }

    model->display_list = CVL_SEG06_OFF_008288;
    model->segment_base = gs->stage_seg_base;

    vfx = GfxVfx_Step_0012(model, 2, 0x100);
    ctx->vfx = vfx;
    if (vfx == NULL) {
        obj->callback(obj);
        return;
    }

    vfx->flags = (vfx->flags & 0xF9FF) | 0x800;
    vfx->mode = 1;
    vfx->radius_54 = 25.0f;
    vfx->radius_58 = 7.5f;
    vfx->scale_60 = 10.0f;
    vfx->flags = (vfx->flags & 0x8FFF) | 0x1000;
    vfx->length_06 = (s16)(scales[motion->style_id] * 300.0f);

    GfxVfx_Step_0221(0, -10, 0, 0, 10, 0, 0x6E406E00, (s32)0xFF009618U, 1, obj, (s32)(size_t)model->vfx_buf);
    GfxRender_InitSubTarget(obj->sub_target, gs->time_scale, 0);

    bone = GfxRender_ResolveOriginBone(gs);
    GfxRender_SetOriginAndTrail(motion, model, bone->world_pos);

    if (motion->style_id != 0) {
        ActorCore_Leaf_0012(model, motion->style_id);
    }

    CoreObj_Leaf_0011(gWorkMem_0164, &motion->transform, 0x24);
    if ((motion->transform.flags >> 29) != 0) {
        Vec3f *target_pos = TransformNode_ResolveBuffer(&motion->transform);
        delta.x = target_pos->x - motion->start_pos.x;
        delta.y = target_pos->y - motion->start_pos.y;
        delta.z = target_pos->z - motion->start_pos.z;
    } else {
        f32 reach = gs->player_ctrl->range_info->range_08;
        u16 yaw = gs->player_actor->yaw;
        f32 off_x = reach * ((f32)coss(yaw) / 32767.0f);
        f32 off_y = (f32)((f64)gs->player_ctrl->height_274 * 0.5);
        f32 off_z = reach * (-(f32)sins(yaw) / 32767.0f);

        delta.x = (off_x + gs->player_actor->pos.x) - motion->start_pos.x;
        delta.y = (off_y + gs->player_actor->pos.y) - motion->start_pos.y;
        delta.z = (off_z + gs->player_actor->pos.z) - motion->start_pos.z;
    }

    base_speed = (f32)((f64)speeds[gs->speed_tier] * (1.0 / (f64)gs->time_scale));
    GfxRender_ComputeLaunchVelocity(
        motion,
        delta,
        base_speed,
        gs->player_ctrl->dir_x,
        gs->player_ctrl->dir_z,
        gs->player_ctrl->gravity
    );

    CoreMath_Math_0001(model, 0, motion->vel.x, motion->vel.y, motion->vel.z);

    if (motion->param_04 == 0) {
        Archive_Math_0176(sounds[motion->style_id], &gs->player_actor->pos);
    }

    obj->flags |= 0x1000;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void GfxRender_Math_0073(void *node) {
    GfxRenderNode *obj = node;
    GfxProjContext *ctx = obj->ctx;
    GfxVfxTarget *vfx = ctx->vfx;
    GfxFigureModel *model = obj->model;
    GfxProjMotion *motion = &ctx->motion;
    void *raw_sounds = gStaticData_0224;
    u16 *sounds = raw_sounds;
    Vec3f *target_pos = TransformNode_ResolveBuffer(&motion->transform);
    Vec3f delta;
    s16 ray_step;
    s32 hit_res;

    GfxRender_AdvanceMotion(motion, model, target_pos, &delta);

    ray_step = motion->ray_step;
    motion->ray_step = ray_step + 1;
    hit_res = GfxRender_Math_0088(node, ray_step);
    if (hit_res < 0) {
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);
        GfxRender_DispatchCurrentState(obj, gStaticData_0220);
        return;
    }

    if (hit_res != 0) {
        s32 impact_kind = (motion->impact_kind == 4) ? 2 : 0;

        CoreObj_Math_0100(&delta, 1.0f);
        model->pos.x = motion->hit_pos.x - delta.x;
        model->pos.y = motion->hit_pos.y - delta.y;
        model->pos.z = motion->hit_pos.z - delta.z;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        ActorCore_Math_0053(
            impact_kind,
            &model->pos,
            &motion->vel,
            &motion->hit_normal,
            3.0f,
            1.0f,
            (s32)GFX_COLOR_IMPACT_PRIMARY,
            (s32)GFX_COLOR_IMPACT_SECONDARY
        );
        Archive_Math_0176(sounds[motion->style_id], &model->pos);
    }

    CoreMath_Math_0001(model, 0, delta.x, delta.y, delta.z);

    if (vfx->finished != 0) {
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);
        GfxRender_DispatchCurrentState(obj, gStaticData_0220);
        return;
    }

    if (motion->step_timer != 0) {
        motion->step_timer -= 1;
    }
}

void GfxRender_Leaf_0074(void *node) {
    GfxRenderNode *obj = node;

    Flags_SetHighBit16(obj->ctx->vfx);
    obj->callback(obj);
}

void GfxRender_Leaf_0075(void *node) {
    GfxRenderNode *obj = node;

    GfxRender_DispatchPushState(obj, gStaticData_0225);
}

void GfxRender_Math_0076(void *node) {
    GfxRenderNode *obj = node;
    void *raw_gs = &gGameState;
    RenderPipelineEpsilonGfxGameStateView *gs = raw_gs;
    void *raw_data_ptr = gStaticData_1622;
    void **data_ptr_slot = raw_data_ptr;
    void *raw_style_slot = &gWorkMem_0489;
    s16 *style_slot = raw_style_slot;
    void *raw_scales = gStaticData_0228;
    f32 *scales = raw_scales;
    void *raw_speeds = gStaticData_0226;
    f32 *speeds = raw_speeds;
    void *raw_speed_mults = gStaticData_0227;
    f32 *speed_mults = raw_speed_mults;
    void *raw_sub_actor = &gWorkMem_0460;
    GfxBoneNode **sub_actor_ptr = raw_sub_actor;
    GfxBoneNode *sub_actor = *sub_actor_ptr;
    void *raw_sub_ctrl = &gWorkMem_0462;
    GfxControllerInfo **sub_ctrl_ptr = raw_sub_ctrl;
    GfxControllerInfo *sub_ctrl = *sub_ctrl_ptr;
    GfxProjContext *ctx;
    GfxProjMotion *motion;
    GfxFigureModel *model;
    GfxVfxTarget *vfx;
    GfxBoneNode *bone;
    Vec3f delta;
    f32 base_speed;

    if (CoreObj_Step_0067(node, 0, 0xB8, 0) == 0) {
        obj->callback(obj);
        return;
    }

    ctx = obj->ctx;
    motion = &ctx->motion;
    motion->type_id = 1;
    motion->param_04 = (s16)obj->spawn_param;
    motion->style_id = *style_slot;

    model = CoreObj_Math_0131(0x210, *data_ptr_slot);
    obj->model = model;
    if (model == NULL) {
        obj->callback(obj);
        return;
    }

    model->display_list = CVL_SEG06_OFF_008A58;
    model->segment_base = gWorkMem_0474;

    vfx = GfxVfx_Step_0012(model, 2, 0x100);
    ctx->vfx = vfx;
    if (vfx == NULL) {
        obj->callback(obj);
        return;
    }

    vfx->flags = (vfx->flags & 0xF9FF) | 0x800;
    vfx->mode = 2;
    vfx->scale_60 = 30.0f;
    vfx->flags = (vfx->flags & 0x8FFF) | 0x2000;
    vfx->length_06 = (s16)(scales[motion->style_id] * 200.0f);

    GfxVfx_Step_0221(0, -11, 0, 0, 11, 0, 0x6E406E00, (s32)0xFF009618U, 1, obj, (s32)(size_t)model->vfx_buf);
    GfxRender_InitSubTarget(obj->sub_target, gs->time_scale, 1);

    bone = GfxRender_ResolveOriginBone(gs);
    GfxRender_SetOriginAndTrail(motion, model, bone->world_pos);

    CoreObj_Leaf_0011(gWorkMem_0164, &motion->transform, 0x24);
    if ((motion->transform.flags >> 29) != 0) {
        Vec3f *target_pos = TransformNode_ResolveBuffer(&motion->transform);
        GfxRender_Math_0079(node);
        delta.x = target_pos->x - motion->start_pos.x;
        delta.y = target_pos->y - motion->start_pos.y;
        delta.z = target_pos->z - motion->start_pos.z;
    } else {
        u16 yaw = sub_actor->yaw;
        f32 off_x = (f32)((f64)((f32)coss(yaw) / 32767.0f) * 3.0234375);
        f32 off_z = (f32)((f64)(-(f32)sins(yaw) / 32767.0f) * 3.0234375);

        delta.x = (off_x + sub_actor->pos.x) - motion->start_pos.x;
        delta.y = sub_actor->pos.y - motion->start_pos.y;
        delta.z = (off_z + sub_actor->pos.z) - motion->start_pos.z;
    }

    base_speed = (f32)((f64)speeds[gs->speed_tier] * (1.0 / (f64)gs->time_scale)) * speed_mults[motion->param_04];
    GfxRender_ComputeLaunchVelocity(
        motion,
        delta,
        base_speed,
        sub_ctrl->dir_x,
        sub_ctrl->dir_z,
        sub_ctrl->gravity
    );

    CoreMath_Math_0001(model, 0, motion->vel.x, motion->vel.y, motion->vel.z);

    if (motion->param_04 == 0) {
        Archive_Math_0176(0x219, &sub_actor->pos);
    }

    obj->flags |= 0x1000;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void GfxRender_Math_0077(void *node) {
    GfxRenderNode *obj = node;
    GfxProjContext *ctx = obj->ctx;
    GfxVfxTarget *vfx = ctx->vfx;
    GfxFigureModel *model = obj->model;
    GfxProjMotion *motion = &ctx->motion;
    void *raw_sounds = gStaticData_0229;
    u16 *sounds = raw_sounds;
    Vec3f *target_pos = TransformNode_ResolveBuffer(&motion->transform);
    Vec3f delta;
    CvlMtx4f spin_mtx;
    s16 ray_step;
    s32 hit_res;

    GfxRender_Math_0079(node);
    GfxRender_AdvanceMotion(motion, model, target_pos, &delta);

    ray_step = motion->ray_step;
    motion->ray_step = ray_step + 1;
    hit_res = GfxRender_Math_0088(node, ray_step);
    if (hit_res < 0) {
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);
        GfxRender_DispatchCurrentState(obj, gStaticData_0225);
        return;
    }

    if (hit_res != 0) {
        CoreObj_Math_0100(&delta, 1.0f);
        model->pos.x = motion->hit_pos.x - delta.x;
        model->pos.y = motion->hit_pos.y - delta.y;
        model->pos.z = motion->hit_pos.z - delta.z;

        if ((f64)motion->hit_normal.y <= 0.0) {
            s32 impact_kind = (motion->impact_kind == 4) ? 3 : 2;
            f32 dot2;

            ActorCore_Math_0053(
                impact_kind,
                &model->pos,
                &motion->vel,
                &motion->hit_normal,
                3.0f,
                1.0f,
                (s32)GFX_COLOR_IMPACT_PRIMARY,
                (s32)GFX_COLOR_IMPACT_SECONDARY
            );

            motion->end_pos = model->pos;
            motion->start_pos = model->pos;
            dot2 = (f32)(2.0 * (f64)(
                (motion->hit_normal.z * motion->vel.z) +
                (motion->vel.x * motion->hit_normal.x) +
                (motion->vel.y * motion->hit_normal.y)
            ));

            motion->vel.x -= motion->hit_normal.x * dot2;
            motion->vel.y -= motion->hit_normal.y * dot2;
            motion->vel.z -= motion->hit_normal.z * dot2;
            motion->step_timer = 0;
            motion->ray_step = 0;
            GfxRender_SetOriginAndTrail(motion, NULL, motion->end_pos);
        } else {
            void *sprite;
            s16 impact_yaw = 0x4000;

            impact_yaw = CoreObj_Math_0111(-motion->vel.z, motion->vel.x);

            sprite = UiSprite_Step_0113(0, 3, &model->pos, 0x20000000);
            if (sprite != NULL) {
                GfxImpactSpriteState *sprite_state = UiSprite_Step_0160(sprite);
                if (sprite_state != NULL) {
                    sprite_state->yaw_5E = impact_yaw;
                    sprite_state->style_28 = motion->style_id;
                }
            }

            Archive_Math_0176(sounds[motion->style_id], &model->pos);
            if (motion->style_id != 0) {
                Archive_Math_0176(0x300, &model->pos);
            }
            CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        }
    }

    CoreObj_Math_0092(&spin_mtx, 0, delta.x, delta.y, delta.z);
    CoreMath_Math_0003(model, motion->spin_angle, spin_mtx.m[2][0], spin_mtx.m[2][1], spin_mtx.m[2][2]);

    motion->spin_angle = (s16)((f64)motion->spin_angle - (3.0 * (3.8515625 / (f64)kFloatConst_0276) * 3.60555553));

    if ((vfx->finished != 0) && (vfx->hit_id != motion->last_hit_id)) {
        u32 rand_x = (u32)CoreObj_Leaf_0102(0x2710);
        u32 rand_z;

        motion->last_hit_id = vfx->hit_id;
        motion->step_timer = 0;
        motion->vel.x = (f32)(-(((f64)rand_x * 0.602399945 * 1.32499993) + 1.32499993) * (f64)motion->vel.x);

        rand_z = (u32)CoreObj_Leaf_0102(0x2710);
        motion->vel.z = (f32)(-(((f64)rand_z * 0.602399945 * 1.32499993) + 1.32499993) * (f64)motion->vel.z);
    }

    if (motion->step_timer != 0) {
        motion->step_timer -= 1;
    }
}

void GfxRender_Leaf_0078(void *node) {
    GfxRenderNode *obj = node;

    Flags_SetHighBit16(obj->ctx->vfx);
    obj->callback(obj);
}
