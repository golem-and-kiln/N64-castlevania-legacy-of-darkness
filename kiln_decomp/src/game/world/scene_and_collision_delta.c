/* Scene-graph delta updates, beam scaling, and floor collision adjustments for world effects. */

#include "game_api.h"
#include "world/scene_and_collision_delta.h"

static f32 scene_abs_f32(f32 value) {
    if (value < 0.0f) {
        return -value;
    }
    return value;
}

static s16 scene_seg06_frame_limit(void) {
    void *gs_raw = &gGameState;
    SceneGameStateView *gs = gs_raw;
    void *entry_raw = &gs->seg6_base[CVL_SEG06_OFF_03D850 & 0xFFFFFFU];
    const SceneSeg06Entry *entry = entry_raw;

    return (s16)(entry->frame_count - 1);
}

static void scene_update_secondary_beam(SceneBeamElement *beam, const SceneDeltaConfig *cfg,
                                        const SceneFigureNode *root_fig) {
    f32 scale_y = root_fig->scale.y;
    f32 base_scale = cfg->base_scale;
    f32 min_scale = cfg->min_scale;
    f32 child_scale_y = root_fig->first_child->scale.y;
    f64 span = (f64)((cfg->target_scale - min_scale) / scale_y);
    f64 base_term = (f64)(base_scale / scale_y) * 6.0;

    beam->length = (min_scale / scale_y) + ((f32)(span + base_term) * (child_scale_y / base_scale));
}

static void scene_copy_colors(SceneFigureNode *dst, const SceneFigureNode *src) {
    dst->prim_r = src->prim_r;
    dst->prim_g = src->prim_g;
    dst->prim_b = src->prim_b;
    dst->prim_a = src->prim_a;
    dst->sec_r = src->sec_r;
    dst->sec_g = src->sec_g;
    dst->sec_b = src->sec_b;
    dst->sec_a = src->sec_a;
}

s32 WorldCol_Math_0037(void *node) {
    SceneDeltaObj *obj = node;
    SceneFigureNode *root_fig = obj->root_fig;
    SceneSpriteHandle *handle = UiSprite_Step_0161(obj);
    SceneDeltaConfig *cfg = handle->config;
    SceneFigureNode *fig;
    u8 last_active_idx = 0;
    s32 all_inactive = 1;
    s32 idx;

    fig = root_fig->first_child->next_sibling->next_sibling->next_sibling->next_sibling->next_sibling;
    for (idx = 0; (idx < 5) && (fig != NULL); idx++) {
        if (fig->inactive == 0) {
            WorldCol_Leaf_0040(fig, cfg->anim_speed, scene_seg06_frame_limit(), fig->anim_reset);
            if ((fig->flags_lo & 0x4000U) == 0) {
                all_inactive = 0;
                if ((fig->flags_hi & (s16)CVL_FLAG_HIGH_BIT16) != 0) {
                    if (fig->delay_counter == 0) {
                        fig->flags_hi &= 0x7FFF;
                    } else {
                        fig->delay_counter -= 1;
                    }
                } else {
                    last_active_idx = (u8)idx;
                    if (WorldCol_Leaf_0041(obj, fig) != 0) {
                        fig->flags_hi |= (s16)CVL_FLAG_HIGH_BIT16;
                        fig->flags_lo |= 0x4000U;
                    }
                }
            }
        }
        fig = fig->next_sibling;
    }

    if ((all_inactive != 0) && (cfg->primary_fig != NULL)) {
        CoreObj_Step_0117(
            root_fig->first_child->next_sibling->next_sibling->next_sibling->next_sibling->next_sibling,
            0);
        if (cfg->primary_fig != NULL) {
            Flags_SetHighBit16(cfg->primary_fig);
        }
        cfg->primary_fig = NULL;
    }

    fig = root_fig->first_child;
    for (idx = 0; (idx < 5) && (fig != NULL); idx++) {
        if (fig->inactive == 0) {
            if (fig->col_check_flag != 0) {
                WorldCol_Math_0039(fig);
            }
            if ((fig->flags_hi & (s16)CVL_FLAG_HIGH_BIT16) != 0) {
                all_inactive = 0;
                if (fig->delay_counter == 0) {
                    fig->flags_hi &= 0x7FFF;
                } else {
                    fig->delay_counter -= 1;
                }
            } else {
                WorldCol_Leaf_0040(fig, cfg->anim_speed, scene_seg06_frame_limit(), fig->anim_reset);
                WorldCol_Leaf_0042(obj, fig);
            }
        }
        fig = fig->next_sibling;
    }

    if ((cfg->delay_frames < obj->frame_timer) && (all_inactive != 0)) {
        obj->step_index += 1;
    }

    if (cfg->primary_fig != NULL) {
        SceneBeamElement *primary = cfg->primary_fig;
        s32 step;

        fig = root_fig->first_child->next_sibling->next_sibling->next_sibling->next_sibling->next_sibling;
        for (step = 0; (step < (s32)last_active_idx) && (fig != NULL); step++) {
            fig = fig->next_sibling;
        }

        if ((fig->flags_hi & (s16)CVL_FLAG_HIGH_BIT16) == 0) {
            Vec3f root_pos;
            Vec3f fig_pos;
            s16 yaw = 0;
            s16 pitch = 0;

            Archive_Leaf_0097(&root_pos, &root_fig->pos);
            Archive_Leaf_0097(&fig_pos, &fig->pos);
            primary->scale_z = Archive_Step_0092(&fig_pos, &root_pos) / root_fig->scale.x;
            WorldCol_Leaf_0096(&fig_pos, &root_pos, &yaw, &pitch);
            primary->rot_y = (s16)(~yaw + 0xC000);
            primary->length = 40.0f;
            if (fig->phase != 0) {
                primary->width = (fig->scale.y / fig->target_scale) * 75.0f;
            }
        } else {
            primary->scale_z = gStaticData_1023;
        }
    }

    if (cfg->secondary_fig != NULL) {
        scene_update_secondary_beam(cfg->secondary_fig, cfg, root_fig);
    }

    obj->frame_timer += 1;
    return 0;
}

void WorldCol_Math_0038(void *node) {
    SceneDeltaObj *obj = node;
    SceneFigureNode *root_fig = obj->root_fig;
    SceneSpriteHandle *handle = UiSprite_Step_0161(obj);
    SceneDeltaConfig *cfg = handle->config;
    SceneFigureNode *fig = root_fig->first_child;
    SceneFigureNode *first_fig;
    s32 all_inactive = 1;
    s32 idx;

    for (idx = 0; (idx < 5) && (fig != NULL); idx++) {
        if ((fig->flags_hi & (s16)CVL_FLAG_HIGH_BIT16) == 0) {
            all_inactive = 0;
            if (fig->col_check_flag != 0) {
                WorldCol_Math_0039(fig);
            }
            WorldCol_Leaf_0040(fig, cfg->anim_speed, scene_seg06_frame_limit(), fig->anim_reset);
            if (WorldCol_Leaf_0042(obj, fig) != 0) {
                fig->flags_hi |= (s16)CVL_FLAG_HIGH_BIT16;
            }
        }
        fig = fig->next_sibling;
    }

    if (cfg->secondary_fig != NULL) {
        scene_update_secondary_beam(cfg->secondary_fig, cfg, root_fig);
    }

    first_fig = root_fig->first_child;
    if ((first_fig->flags_hi & (s16)CVL_FLAG_HIGH_BIT16) == 0) {
        if (all_inactive != 0) {
            root_fig->prim_r = 0;
            root_fig->prim_g = 0;
            root_fig->prim_b = 0;
            root_fig->prim_a = 0xFF;
        } else {
            f32 scale_ratio = first_fig->scale.y / cfg->base_scale;

            if (scale_ratio > 1.0f) {
                scale_ratio = 1.0f;
            }
            root_fig->prim_r = (u8)((f32)first_fig->prim_r * scale_ratio);
            root_fig->prim_g = (u8)((f32)first_fig->prim_g * scale_ratio);
            root_fig->prim_b = (u8)((f32)first_fig->prim_b * scale_ratio);
        }
    } else {
        obj->owner->motion.vel_x = 0.0f;
        obj->owner->motion.vel_y = 0.0f;
    }

    if (all_inactive != 0) {
        UiSprite_Step_0154(obj);
    }
}

void WorldCol_Math_0039(void *node) {
    SceneFigureNode *fig = node;
    SceneColProbeResult col_result;
    s16 *surface = NULL;

    GfxRender_Math_0090(&fig->pos, &col_result);
    if (((col_result.hit_flags & 0x8000U) != 0) && (scene_abs_f32(col_result.dy_primary) < 20.0f)) {
        fig->pos.y += col_result.dy_primary;
        surface = col_result.surface_primary;
    } else if (((col_result.hit_flags & 0x800U) != 0) &&
               (scene_abs_f32(col_result.dy_secondary) < 20.0f)) {
        fig->pos.y += col_result.dy_secondary;
        surface = col_result.surface_secondary;
    } else {
        fig->flags_hi |= (s16)CVL_FLAG_HIGH_BIT16;
        fig->inactive = 1;
    }

    if ((surface != NULL) && ((*surface & 0x800) != 0)) {
        WorldGen_Leaf_0156(surface, fig);
    }
}

s32 WorldCol_Leaf_0040(void *node, s16 rate, s16 limit, u8 reset_val) {
    SceneFigureNode *fig = node;
    s32 step = 0x100 / (s32)rate;
    u8 cur = fig->prim_a;

    if (step < (s32)cur) {
        fig->prim_a = (u8)(cur - step);
        return 0;
    }

    fig->prim_a = reset_val;
    fig->frame_counter = (u16)(fig->frame_counter + 1);
    if ((s32)fig->frame_counter >= (s32)limit) {
        fig->frame_counter = 0;
        return 1;
    }
    return 0;
}

s32 WorldCol_Leaf_0041(void *owner, void *node) {
    SceneFigureNode *fig = node;

    (void)owner;
    if ((fig->flags_hi < 0) || (fig->grow_frames == 0) || (fig->shrink_frames == 0)) {
        return 0;
    }

    fig->anim_tick += 1;
    switch (fig->phase) {
        case SCENE_SCALE_PHASE_0:
            fig->scale.y += fig->target_scale / (f32)fig->grow_frames;
            if ((u32)fig->grow_frames < fig->anim_tick) {
                fig->phase += 1;
            }
            return 0;
        case SCENE_SCALE_PHASE_1:
            fig->scale.y -= fig->target_scale / (f32)fig->shrink_frames;
            if (fig->scale.y < 0.0f) {
                return 1;
            }
            return 0;
        default:
            return 0;
    }
}

s32 WorldCol_Leaf_0042(void *owner, void *node) {
    SceneDeltaObj *obj = owner;
    SceneFigureNode *fig = node;

    if ((fig->flags_hi < 0) || (fig->grow_frames == 0) || (fig->shrink_frames == 0)) {
        return 0;
    }

    fig->anim_tick += 1;
    switch (fig->phase) {
        case SCENE_SCALE_PHASE_0:
            fig->scale.y += fig->target_scale / (f32)fig->grow_frames;
            if ((u32)fig->grow_frames < fig->anim_tick) {
                fig->phase = SCENE_SCALE_PHASE_3;
            }
            return 0;
        case SCENE_SCALE_PHASE_1:
            fig->scale.y += fig->secondary_scale / (f32)fig->hold_frames;
            if (fig->anim_tick >= (u32)fig->hold_frames) {
                fig->phase += 1;
            }
            return 0;
        case SCENE_SCALE_PHASE_2:
            fig->scale.y -= (fig->secondary_scale - fig->target_scale) / (f32)fig->grow_frames;
            if (fig->anim_tick >= ((u32)fig->grow_frames + (u32)fig->hold_frames)) {
                fig->phase += 1;
            }
            return 0;
        case SCENE_SCALE_PHASE_3:
            if (obj->step_index == 2) {
                fig->phase += 1;
            }
            return 0;
        case SCENE_SCALE_PHASE_4:
            fig->scale.y -= fig->target_scale / (f32)fig->shrink_frames;
            if (fig->scale.y < 0.0f) {
                return 1;
            }
            return 0;
        default:
            return 0;
    }
}

void WorldCol_Leaf_0043(void *node) {
    SceneSpriteHandle *handle = UiSprite_Step_0161(node);
    SceneDeltaConfig *cfg = handle->config;

    if (cfg->primary_fig != NULL) {
        Flags_SetHighBit16(cfg->primary_fig);
    }
    if (cfg->secondary_fig != NULL) {
        Flags_SetHighBit16(cfg->secondary_fig);
    }
    if (cfg->active_flag != 0) {
        cfg->active_flag = 0;
    }
}

void WorldCol_Leaf_0044(void *node) {
    SceneDeltaObj *obj = node;
    void *tbl_raw = &gStaticData_0357;
    const SceneStateHandler *handlers = tbl_raw;

    if (obj->root_fig == NULL) {
        UiSprite_Step_0154(obj);
        return;
    }
    handlers[obj->step_index](obj);
}

void WorldCol_Math_0045(void *node) {
    SceneDeltaObj *obj = node;
    SceneFigureNode *root_fig = obj->root_fig;
    f32 scale_decay = gStaticData_1025;
    f32 scale_step = gStaticData_1024;
    s32 ring;

    root_fig->prim_r = 0xFF;
    root_fig->prim_g = 0xFF;
    root_fig->prim_b = 0xE6;
    root_fig->prim_a = 0xFF;
    root_fig->sec_r = 0x55;
    root_fig->sec_g = 0xFF;
    root_fig->sec_b = 0x61;
    root_fig->sec_a = 0xFF;

    obj->radius_param = (s16)(kFloatConst_0276 * gStaticData_1024);
    obj->angle_offset = 0;
    obj->angle = 0;
    obj->phase_tick = 0;

    root_fig->flags_lo |= 0x80U;
    root_fig->anim_ptr_a = 0;
    root_fig->draw_list_off = 0;
    root_fig->anim_ptr_b = 0;

    for (ring = 0; ring < 2; ring++) {
        u32 step;
        s32 child_idx;

        for (step = 0; step < 5; step++) {
            scale_step *= scale_decay;
        }

        for (child_idx = 0; child_idx < 5; child_idx++) {
            void *alloc_node = CoreObj_Math_0132(0x210, root_fig);

            if (alloc_node != NULL) {
                SceneFigureNode *child = SpriteEntity_InitFromTables(alloc_node, 0xF, 0xC00000);

                if (child != NULL) {
                    f32 half_period = kFloatConst_0276 * 0.5f;
                    s16 half_period_i = (s16)half_period;
                    f32 phase_frac = (f32)(obj->phase_tick % half_period_i) / half_period;
                    u16 bob_angle = (u16)(s32)(65536.0f * phase_frac);
                    void *data_ptr = &gStaticData_0296;
                    u32 data_addr = 0;

                    child->prim_r = 0xFF;
                    child->prim_g = 0xFF;
                    child->prim_b = 0xE6;
                    child->prim_a = 0xFF;
                    child->sec_r = 0x55;
                    child->sec_g = 0xFF;
                    child->sec_b = 0x61;
                    child->sec_a = 0xFF;
                    child->flags_lo |= 0x1C00U;

                    child->pos.x += ((f32)sins((u16)obj->angle) / 32768.0f) * 30.0f;
                    child->pos.z += ((f32)coss((u16)obj->angle) / 32768.0f) * 30.0f;

                    memcpy(&data_addr, &data_ptr, sizeof(data_addr));
                    child->draw_list_off = data_addr & 0xFFFFFFU;
                    child->scale.z = scale_step;
                    child->scale.y = scale_step;
                    child->scale.x = scale_step;
                    child->pos.y = ((f32)sins(bob_angle) / 32768.0f) * 8.0f;

                    scale_step *= gStaticData_1026;
                }
            }
        }
    }

    obj->step_index += 1;
}

s32 WorldCol_Math_0046(void *node) {
    SceneDeltaObj *obj = node;
    SceneFigureNode *root_fig = obj->root_fig;
    void *gs_raw = &gGameState;
    SceneGameStateView *gs = gs_raw;
    SceneFigureNode *target_fig = gs->player_root->first_child->first_child->first_child;
    SceneFigureNode *cur;
    SceneFigureNode *next;
    s32 pass;

    obj->frame_timer += 1;
    CoreMath_Step_0098(target_fig);
    Archive_Leaf_0097(&root_fig->pos, &target_fig->world_pos);
    root_fig->pos.y += 1.5f;
    obj->angle = (s16)(obj->angle + 0x800);
    obj->phase_tick += 1;

    if ((gs->pause_flag_a == 0) && (gs->pause_flag_b == 0)) {
        u8 alpha;

        if (root_fig->sec_a == 0xFF) {
            obj->frame_timer = 1;
        }
        alpha = (u8)(255.0f * (1.0f - ((f32)obj->frame_timer / (gs->frame_scale * gStaticData_1027))));
        root_fig->sec_a = alpha;
        if (alpha == 0) {
            UiSprite_Step_0154(obj);
            return 0;
        }
    }

    cur = root_fig->first_child;
    next = cur->next_sibling;
    for (pass = 0; pass < 2; pass++) {
        u32 idx;

        for (idx = 0; (idx < 4) && (cur != NULL) && (next != NULL); idx++) {
            Archive_Leaf_0097(&cur->pos, &next->pos);
            scene_copy_colors(cur, root_fig);
            next = next->next_sibling;
            cur = cur->next_sibling;
        }

        if (cur != NULL) {
            s16 ang = obj->angle;
            u16 ang_u16;
            f32 half_period;
            s16 half_period_i;
            f32 phase_frac;
            u16 bob_angle;

            if (pass != 0) {
                ang = (s16)(~ang);
            }
            ang_u16 = (u16)ang;
            cur->pos.x = ((f32)sins(ang_u16) / 32768.0f) * 30.0f;
            cur->pos.z = ((f32)coss(ang_u16) / 32768.0f) * 30.0f;

            half_period = gs->frame_scale * 0.5f;
            half_period_i = (s16)half_period;
            phase_frac = (f32)(obj->phase_tick % half_period_i) / half_period;
            if (pass != 0) {
                phase_frac = 1.0f - phase_frac;
            }
            bob_angle = (u16)(s32)(65536.0f * phase_frac);
            cur->pos.y = ((f32)sins(bob_angle) / 32768.0f) * 8.0f;

            scene_copy_colors(cur, root_fig);
            cur = cur->next_sibling;
            if (cur != NULL) {
                next = cur->next_sibling;
            }
        }
    }

    return 0;
}

void WorldCol_Leaf_0047(void *node) {
    SceneDeltaObj *obj = node;
    SceneSpriteVecBlock *vec_block;
    Vec3f scale_vec;
    s32 color_bits;
    u8 alpha;

    if (obj->root_fig == NULL) {
        UiSprite_Step_0153(obj);
        return;
    }

    vec_block = UiSprite_Step_0162(obj);
    UiSprite_Math_0136(obj, &vec_block->pos, 0x4000U);
    vec_block->pos.x = (f32)((f64)vec_block->pos.x * (f64)gStaticData_1028);
    vec_block->pos.y = (f32)((f64)vec_block->pos.y * (f64)gStaticData_1029);
    vec_block->pos.z = (f32)((f64)vec_block->pos.z * (f64)gStaticData_1028);

    scale_vec.x = gStaticData_1030;
    scale_vec.y = gStaticData_1030;
    scale_vec.z = gStaticData_1030;
    UiSprite_Math_0138(obj, &scale_vec, 0x2000U);

    color_bits = UiSprite_Step_0143(obj, 0x400U);
    alpha = (u8)((u32)color_bits & 0xFFU);
    if (alpha != 0) {
        s32 next_alpha = (s32)alpha - 2;

        alpha = (next_alpha >= 0) ? (u8)next_alpha : 0;
    }
    color_bits = (s32)(((u32)color_bits & ~0xFFU) | (u32)alpha);
    UiSprite_Step_0144(obj, color_bits, 0x400U);
}

void *WorldCol_Leaf_0048(void *ctx, void *pos_in, void *scale_in, void *color_param, s16 sprite_id) {
    void *sprite = UiSprite_Step_0113((s32)sprite_id, sprite_id, ctx, 0x20800000);

    if (sprite != NULL) {
        SceneSpriteVecBlock *vec_block = UiSprite_Step_0162(sprite);

        if (vec_block != NULL) {
            const Vec3f *src_pos = pos_in;
            SceneStateHandler cb_fn = WorldCol_Leaf_0047;
            void *cb_ptr = NULL;

            if (scale_in != NULL) {
                UiSprite_Math_0138(sprite, scale_in, 0x2000U);
            }
            if (color_param != NULL) {
                s32 param_bits = 0;

                memcpy(&param_bits, &color_param, sizeof(param_bits));
                UiSprite_Step_0144(sprite, param_bits, 0x800U);
            }
            memcpy(&cb_ptr, &cb_fn, sizeof(cb_ptr));
            UiSprite_Step_0152(sprite, cb_ptr);
            vec_block->pos.x = src_pos->x;
            vec_block->pos.y = src_pos->y;
            vec_block->pos.z = src_pos->z;
        } else {
            UiSprite_Step_0154(sprite);
            sprite = NULL;
        }
    }

    return sprite;
}

void WorldCol_Leaf_0049(void *node) {
    SceneDeltaObj *obj = node;
    SceneSpriteWork *work = UiSprite_Step_0162(obj);
    void *tbl_raw = &gStaticData_0358;
    const SceneStateHandler *handlers = tbl_raw;

    if ((work->attach_target->flags_lo & 0x8000U) != 0) {
        UiSprite_Step_0154(obj);
        work->flags |= 0x4000U;
        return;
    }

    if (obj->root_fig == NULL) {
        UiSprite_Step_0153(obj);
        return;
    }

    handlers[obj->step_index](obj);
}

s32 WorldCol_Leaf_0050(void *node) {
    SceneDeltaObj *obj = node;
    SceneSpriteWork *work = UiSprite_Step_0162(obj);
    SceneFigureNode *target = work->target_fig;
    SceneAttachTarget *attach = work->attach_target;
    Vec3f pos;
    s32 color_bits;

    if (target == NULL) {
        SceneFigureNode *parent;

        target = work->base_fig;
        parent = target->parent;
        while ((parent != NULL) && ((target->flags_hi & 0x1000) == 0)) {
            target = parent;
            parent = target->parent;
        }
        work->target_fig = target;
    }

    if ((target->ground_height == 0.0f) && (attach->pos_block != NULL)) {
        pos = attach->pos_block->pos;
    } else {
        pos = target->pos;
    }

    UiSprite_Math_0136(obj, &pos, 0x8000U);
    if (gWorkMem_0445 == 0x1C) {
        work->flags |= CVL_FLAG_HIGH_BIT32;
    }

    UiSprite_Step_0139(obj, (s16)-0x8000, 0x40U);
    obj->attributes &= ~2U;

    if (work->attach_target != NULL) {
        s32 attach_bits = 0;

        memcpy(&attach_bits, &work->attach_target, sizeof(attach_bits));
        UiSprite_Step_0156(obj, attach_bits);
    }

    color_bits = UiSprite_Step_0143(obj, 0x400U);
    work->alpha_byte = (u8)((u32)color_bits & 0xFFU);
    obj->step_index += 1;
    return color_bits;
}
