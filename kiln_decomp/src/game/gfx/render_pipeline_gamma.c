/* Particle, sprite effect, and batch render pipeline helpers. */

#include "game_api.h"
#include "gfx/render_pipeline_gamma.h"

static void GfxRender_StepStatePush(GfxGammaNode *node, void *table_raw) {
    const GfxGammaStateHandler *fn_table = table_raw;
    s16 depth = (s16)(node->state_depth + 1);
    GfxGammaStateSlot *slot;

    node->state_depth = depth;
    slot = &node->state_stack[depth];
    slot->step++;
    fn_table[slot->handler_id](node);
    node->state_depth--;
}

void *GfxRender_Leaf_0047(void *node_ptr, s32 color_a, s32 color_b, void *y_base_ptr) {
    GfxGammaNode *node = node_ptr;
    GfxGammaFigure *fig = node->figure;
    void *owner_raw = node->target_or_sprite;
    GfxGammaFigure *owner = owner_raw;
    f32 *y_ptr = y_base_ptr;
    u16 work_flags;
    f64 rand_scale;
    f32 vel_x;
    f32 vel_y;
    f32 vel_z;
    f64 tmp_vy;
    u32 frame_div;
    GfxGammaFigure *anchor;
    Vec3f pos;
    GfxGammaSpriteInitCfg cfg;
    void *cfg_raw;
    void *sprite;
    f32 base_scale;
    Vec3f scale;
    f64 rand_y;
    GfxGammaSpriteData *sprite_data;

    work_flags = (u16)gWorkMem_0421;
    if ((work_flags & 1U) == 0U) {
        return NULL;
    }

    rand_scale = 0.0001;
    if (((f64)(u32)CoreObj_Leaf_0102(0x2710) * rand_scale * 100.0) >= 70.0) {
        return NULL;
    }

    if (y_ptr == NULL) {
        y_ptr = &owner->base_y;
    }

    vel_x = (f32)((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * rand_scale);
    tmp_vy = ((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * rand_scale * 0.5) + 5.0;
    frame_div = (u32)(kFloatConst_0276 * 1.0f);
    vel_y = (f32)(tmp_vy / (f64)frame_div);
    vel_z = (f32)((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * rand_scale);

    if (((f64)(u32)CoreObj_Leaf_0102(0x2710) * rand_scale * 100.0) < 10.0) {
        vel_x = (f32)((f64)vel_x * 1.8);
        vel_z = (f32)((f64)vel_z * 1.8);
    }

    anchor = fig->link_14->link_14;
    pos.x = (f32)((2.0 * ((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * rand_scale) * (f64)vel_x) +
                  (f64)anchor->anchor_pos.x);
    pos.y = (f32)((2.0 * ((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * rand_scale) * (f64)vel_y) +
                  (f64)(*y_ptr));
    pos.z = (f32)((2.0 * ((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * rand_scale) * (f64)vel_z) +
                  (f64)anchor->anchor_pos.z);

    cfg_raw = &gStaticData_0320;
    memcpy(&cfg, cfg_raw, sizeof(cfg));
    cfg.update_fn = GfxRender_Leaf_0048;
    cfg.flags |= 0x100000U;

    sprite = UiSprite_Step_0115(0, 0x1E, &pos, NULL, &cfg, 0x20000000);
    if (sprite == NULL) {
        return NULL;
    }

    base_scale = (f32)(((f64)(u32)CoreObj_Leaf_0102(0x2710) * rand_scale * 0.9) + 1.3);
    scale.x = base_scale;
    scale.z = base_scale;
    rand_y = (f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * rand_scale;
    scale.y = (f32)(((rand_y * 0.05) + 0.5) * (f64)base_scale);

    UiSprite_Math_0138(sprite, &scale, 0x2000U);
    UiSprite_Step_0145(sprite, 2U);
    UiSprite_Step_0147(sprite, (u16)((u32)(kFloatConst_0276 * 0.5f) & 0xFFFFU));

    if (color_a != 0) {
        UiSprite_Step_0144(sprite, color_a, 0x800U);
    }
    if (color_b != 0) {
        UiSprite_Step_0144(sprite, color_b, 0x400U);
    }

    sprite_data = UiSprite_Step_0160(sprite);
    if (sprite_data != NULL) {
        sprite_data->vel.x = vel_x;
        sprite_data->vel.y = vel_y;
        sprite_data->vel.z = vel_z;
    }

    return sprite_data;
}

void GfxRender_Leaf_0048(void *sprite) {
    GfxGammaSpriteData *sprite_data = UiSprite_Step_0160(sprite);

    if (sprite_data != NULL) {
        f32 vx = sprite_data->vel.x;
        f32 vy = sprite_data->vel.y;
        f32 vz = sprite_data->vel.z;

        sprite_data->pos.x += vx;
        sprite_data->pos.y += vy;
        sprite_data->pos.z += vz;

        sprite_data->vel.x = (f32)((f64)vx * 0.97);
        sprite_data->vel.y = (f32)((f64)vy * 1.02);
        sprite_data->vel.z = (f32)((f64)vz * 0.97);

        sprite_data->scale.x = (f32)((f64)sprite_data->scale.x * 1.004);
        sprite_data->scale.y = (f32)((f64)sprite_data->scale.y * 1.005);
        sprite_data->scale.z = (f32)((f64)sprite_data->scale.z * 1.004);
    }
}

void GfxRender_Leaf_0049(void *node_ptr) {
    GfxRender_StepStatePush(node_ptr, &gStaticData_0204);
}

void GfxRender_Math_0050(s32 target_param, f32 x, f32 y, f32 z, f32 duration) {
    void *parent_raw = &gWorkMem_0451;
    void *const *parent_slot = parent_raw;
    GfxGammaParamNode *created = ObjectNode_CreateChild(*parent_slot, 0xA7);

    if (created != NULL) {
        created->target_param = target_param;
        created->param_x = x;
        created->param_y = y;
        created->param_z = z;
        created->duration = (s32)(u32)(duration * kFloatConst_0276);
    }
}

void GfxRender_Leaf_0051(void *sprite) {
    GfxGammaSpriteObj *sprite_obj = sprite;
    GfxGammaParticleExtra *extra = sprite_obj->inner->particle_extra;
    GfxGammaSpriteData *sprite_data = UiSprite_Step_0160(sprite);
    f64 dt;
    f32 new_scale;

    sprite_data->pos.x += extra->vel.x;
    sprite_data->pos.y += extra->vel.y;
    sprite_data->pos.z += extra->vel.z;

    extra->vel.x = (f32)((f64)extra->vel.x * 0.98);
    dt = (f64)kFloatConst_0276;
    extra->vel.y = (f32)((f64)extra->vel.y + ((f64)(f32)(68.6 / dt) / (1.0 - dt)));
    extra->vel.z = (f32)((f64)extra->vel.z * 0.98);
    extra->scale_acc = (f32)((f64)extra->scale_acc + 0.005);

    new_scale = (f32)((f64)sprite_data->scale.x * (1.0 + (f64)extra->scale_acc));
    sprite_data->scale.z = new_scale;
    sprite_data->scale.y = new_scale;
    sprite_data->scale.x = new_scale;
}

s32 GfxRender_Leaf_0052(void *node_ptr) {
    GfxGammaNode *node = node_ptr;
    void *table_raw = &gStaticData_0204;
    const GfxGammaStateHandler *fn_table = table_raw;
    GfxGammaStateSlot *slot;

    if (node->target_or_sprite == NULL) {
        GfxGammaNode *parent = node->parent;

        if (parent != NULL) {
            GfxGammaFigure *fig = parent->figure;

            if (fig != NULL) {
                if ((fig->flags & 0x8000U) != 0U) {
                    node->target_or_sprite = &fig->anchor_pos;
                } else {
                    node->target_or_sprite = &fig->world_pos;
                }
            }
        }
    }

    if (node->param_x == 0.0f) {
        node->param_x = 8.0f;
    }
    if (node->param_y == 0.0f) {
        node->param_y = 16.0f;
    }
    if (node->param_z == 0.0f) {
        node->param_z = 3.0f;
    }
    if (node->timer_44 == 0) {
        node->timer_44 = 0x5A;
    }

    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    slot = &node->state_stack[node->state_depth];
    slot->step++;
    fn_table[slot->handler_id](node_ptr);
    return 0;
}

void GfxRender_Math_0053(void *node_ptr) {
    GfxGammaNode *node = node_ptr;
    void *gs_raw = &gGameState;
    GfxGammaGameStateView *gs = gs_raw;
    s32 prev_timer = node->timer_48;
    f64 rand_scale;
    u16 angle;
    s16 cos_val;
    s16 sin_val;
    Vec3f *target_pos;
    Vec3f pos;
    f32 y_min;
    f32 y_max;
    f64 rand_y;
    void *sprite;
    GfxGammaSpriteObj *sprite_obj;
    GfxGammaParticleExtra *extra;
    Vec3f scale;
    u16 rand_vx;
    u16 rand_vz;
    f64 cos_dir;
    f64 sin_dir;
    s32 range;
    s32 base;

    node->timer_48 = prev_timer - 1;
    if (prev_timer != 0) {
        return;
    }

    rand_scale = 0.0001;
    angle = (u16)(s32)((f64)(u32)CoreObj_Leaf_0102(0x2710) * rand_scale * 360.0 * (65536.0 / 360.0));
    cos_val = coss(angle);
    target_pos = node->target_or_sprite;

    pos.x = (f32)(((f64)(u32)CoreObj_Leaf_0102(0x2710) * rand_scale * (f64)node->param_z *
                   (f64)((f32)cos_val / 32767.0f)) +
                  (f64)target_pos->x);

    y_min = node->param_x;
    y_max = node->param_y;
    rand_y = (f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * rand_scale;
    pos.y = (f32)((rand_y * (0.5 * (f64)(y_max - y_min))) +
                  ((f64)target_pos->y + (0.5 * (f64)(y_min + y_max))));

    sin_val = sins(angle);
    pos.z = (f32)(((f64)(u32)CoreObj_Leaf_0102(0x2710) * rand_scale * (f64)node->param_z *
                   (f64)((f32)sin_val / 32767.0f)) +
                  (f64)target_pos->z);

    sprite = UiSprite_Step_0114(0, 0x1B, 0x1B, &pos, NULL, 0x20000000);
    if (sprite != NULL) {
        if (UiSprite_Step_0165(sprite, 0x10, 7, 0U) != NULL) {
            sprite_obj = sprite;
            extra = sprite_obj->inner->particle_extra;

            scale.x = (f32)(((f64)(u32)CoreObj_Leaf_0102(0x2710) * rand_scale * 0.03) + 0.04);
            scale.y = (f32)(((f64)(u32)CoreObj_Leaf_0102(0x2710) * rand_scale * 0.03) + 0.04);
            scale.z = (f32)(((f64)(u32)CoreObj_Leaf_0102(0x2710) * rand_scale * 0.03) + 0.04);

            UiSprite_Math_0138(sprite, &scale, 0x8000U);
            UiSprite_Step_0145(sprite, 2U);
            UiSprite_Step_0144(sprite, (s32)0xFF2020FFU, 0x800U);
            UiSprite_Step_0144(sprite, 0xD0, 0x400U);
            UiSprite_Step_0152(sprite, GfxRender_Leaf_0051);
            CoreObj_Leaf_0010(extra, 0x10U);

            rand_vx = (u16)CoreObj_Leaf_0102(0x2710);
            cos_dir = (f64)((f32)coss(angle) / 32767.0f);
            extra->vel.x = (f32)(cos_dir * (0.3 + ((f64)(u32)rand_vx * rand_scale * 0.5)));
            extra->vel.y = (f32)(((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * rand_scale * 0.5) + 0.6);

            rand_vz = (u16)CoreObj_Leaf_0102(0x2710);
            sin_dir = (f64)((f32)sins(angle) / 32767.0f);
            extra->vel.z = (f32)(sin_dir * -(0.3 + ((f64)(u32)rand_vz * rand_scale * 0.5)));
        } else {
            UiSprite_Step_0154(sprite);
        }
    }

    range = (s32)((u32)(gs->frame_scale * 0.16f) & 0xFFFFU);
    base = (s32)(u32)(gs->frame_scale * 0.1f);
    node->timer_48 = CoreObj_Leaf_0102(range) + base;
}

void GfxRender_Leaf_0054(void *node_ptr) {
    GfxRender_StepStatePush(node_ptr, &gStaticData_0205);
}

s32 GfxRender_Step_0055(void) {
    void *gs_raw = &gGameState;
    GfxGammaGameStateView *gs = gs_raw;

    if ((gs->flags_2858 & 0x80000000U) != 0U) {
        ObjectNode_CreateChild(gs->parent_node_291C, 0xA8);
        return 1;
    }
    return 0;
}

void GfxRender_Step_0056(void *node_ptr) {
    GfxGammaNode *node = node_ptr;
    void *gs_raw = &gGameState;
    GfxGammaGameStateView *gs = gs_raw;
    void *root_raw = &gWorkMem_0460;
    GfxGammaFigure *const *root_slot = root_raw;
    GfxGammaFigure *anchor;
    void *sprite;
    GfxGammaSpriteData *sprite_data;

    sprite = UiSprite_Step_0112(0, 0x49);
    node->target_or_sprite = sprite;
    if (sprite == NULL) {
        node->callback(node_ptr);
        return;
    }

    anchor = (*root_slot)->link_14->link_14->link_14->link_10->link_14->link_14;
    UiSprite_Math_0136(sprite, &anchor->anchor_pos, 0x8000U);

    sprite_data = UiSprite_Step_0160(node->target_or_sprite);
    sprite_data->flags |= 0x10U;
    sprite_data->owner_slot = &node->target_or_sprite;

    gs->flags_2858 &= 0x7FFFFFFFU;
    UiMenu_Leaf_0058(0x12, 1);
    {
        void *wm_raw = &gWorkMem_0447;
        u32 *wm_word = wm_raw;
        *wm_word |= 0x8000U;
    }
    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
}

void GfxRender_Math_0057(void *node_ptr) {
    GfxGammaNode *node = node_ptr;
    void *gs_raw = &gGameState;
    GfxGammaGameStateView *gs = gs_raw;
    GfxGammaFigure *player = gs->player_2960;
    GfxGammaFigure *anchor = player->link_14->link_14->link_14->link_10->link_14->link_14;
    GfxGammaSpriteSpawnParams params;
    void *sprite;

    CoreObj_Leaf_0010(&params, 0x9CU);
    params.kind_a = 0x2004;
    params.kind_b = 0x2710;
    params.flags = (u16)((params.flags & 0xF9FFU) | 0x400U);
    params.range_val = 250.0f;

    sprite = UiSprite_Step_0118(0, 0x1A, 0x1A, &anchor->anchor_pos, &params, 0x8000U, 1, NULL, 0x20000000);
    if (sprite != NULL) {
        void *scale_raw = &gStaticData_0206;

        UiSprite_Math_0138(sprite, scale_raw, 0x8000U);
        gs->angle_2AEC = CoreObj_Math_0111(-(gs->player_2960->world_pos.z - anchor->anchor_pos.z),
                                           gs->player_2960->world_pos.x - anchor->anchor_pos.x);
        gs->knockback_anim_id = -1;
        gs->knockback_sfx_id = 0xFFFFU;
        gs->knockback_horiz_speed = 7.0f;
        gs->knockback_vert_speed = 3.0f;
        Archive_Step_0184(0x196);
        Archive_Leaf_0011(-0x8000, 3, 0xC0, 0xC0, 0xC0U);
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    }
}

void GfxRender_Leaf_0058(void *node_ptr) {
    GfxGammaNode *node = node_ptr;
    void *root_raw = &gWorkMem_0460;
    GfxGammaFigure *const *root_slot = root_raw;
    GfxGammaFigure *anchor = (*root_slot)->link_14->link_14->link_14->link_10->link_14->link_14;
    void *ta_raw = &gStaticData_0207;
    void *tb_raw = &gStaticData_0209;
    void *tc_raw = &gStaticData_0211;
    void *va_raw = &gStaticData_0208;
    void *vb_raw = &gStaticData_0210;
    void *vc_raw = &gStaticData_0212;
    const s32 *table_a = ta_raw;
    const s32 *table_b = tb_raw;
    const s32 *table_c = tc_raw;
    Vec3f *vecs_a = va_raw;
    Vec3f *vecs_b = vb_raw;
    Vec3f *vecs_c = vc_raw;
    u32 step = node->state_stack[node->state_depth].step;
    f64 rand_scale = 0.0001;
    s32 idx = 0;

    do {
        if ((s32)step == table_a[idx]) {
            void *sprite = node->target_or_sprite;

            if (sprite != NULL) {
                GfxGammaSpriteData *sprite_data = UiSprite_Step_0160(sprite);

                if (sprite_data != NULL) {
                    Vec3f pos;
                    void *sub;

                    pos.x = (f32)(((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * rand_scale * 15.0) +
                                  (f64)sprite_data->pos.x);
                    pos.y = (f32)(((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * rand_scale * 13.0) +
                                  (f64)sprite_data->pos.y);
                    pos.z = (f32)(((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * rand_scale * 15.0) +
                                  (f64)sprite_data->pos.z);
                    sub = UiSprite_Step_0114(0, 0x1A, 0x1A, &pos, NULL, 0x20000000);
                    if (sub != NULL) {
                        UiSprite_Math_0138(sub, &vecs_a[idx], 0x8000U);
                    }
                }
            }
        }

        if ((s32)step == table_b[idx]) {
            void *sub = UiSprite_Step_0114(0, 0x1A, 0x1A, &anchor->anchor_pos, NULL, 0x20000000);

            if (sub != NULL) {
                UiSprite_Math_0138(sub, &vecs_b[idx], 0x8000U);
            }
        }

        if ((s32)step == table_c[idx]) {
            void *sub = UiSprite_Step_0114(0, 0x1E, 0x1E, &anchor->anchor_pos, NULL, 0x20000000);

            if (sub != NULL) {
                UiSprite_Math_0138(sub, &vecs_c[idx], 0x8000U);
                if (idx >= 3) {
                    UiSprite_Step_0144(sub, 0, 0x800U);
                }
            }
        }

        idx++;
    } while (idx != 2);

    if ((step < 3U) && (Archive_Leaf_0012() != 0)) {
        Archive_Leaf_0011(0x4000, 3, 0xA0, 0xA0, 0xA0U);
    }

    if ((s32)step >= 0x10) {
        void *wm_raw = &gWorkMem_0124;
        const u32 *wm_word = wm_raw;

        if ((*wm_word & 0x10U) != 0U) {
            CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
        }
    }
}

void GfxRender_Leaf_0059(void *node_ptr) {
    GfxGammaNode *node = node_ptr;

    if (node->target_or_sprite == NULL) {
        node->callback(node_ptr);
    }
}

void GfxRender_Leaf_0060(void *node_ptr) {
    GfxRender_StepStatePush(node_ptr, &gStaticData_0214);
}

s32 GfxRender_Leaf_0061(void *node_ptr) {
    GfxGammaNode *node = node_ptr;
    void *gs_raw = &gGameState;
    GfxGammaGameStateView *gs = gs_raw;
    void *table_raw = &gStaticData_0214;
    const GfxGammaStateHandler *fn_table = table_raw;

    if ((gs->obj_295C != NULL) && ((gs->obj_295C->flags & 0x1000U) != 0U) &&
        ((gs->flags_2908 & 0x10000000U) != 0U)) {
        GfxGammaStateSlot *slot;

        CoreObj_Leaf_0044(node->state_stack, &node->state_depth, 1);
        slot = &node->state_stack[node->state_depth];
        slot->step++;
        fn_table[slot->handler_id](node_ptr);
    }
    return 0;
}

void GfxRender_Math_0062(void *node_ptr) {
    static const u32 batch_flags[4] = {
        0x0E000000U,
        0x0A000000U,
        0x0A000000U,
        0x0B000000U,
    };
    GfxGammaNode *node = node_ptr;
    void *gs_raw = &gGameState;
    GfxGammaGameStateView *gs = gs_raw;
    GfxGammaBatchBlock *batch = gs->batch_2968;
    void *entries_raw = &gWorkMem_0166;
    Vec3f *const *entries_slot = entries_raw;
    Vec3f *entries = *entries_slot;
    void *model_raw = &gStaticData_1622;
    void *const *model_slot = model_raw;
    void *table_raw = &gStaticData_0214;
    const GfxGammaStateHandler *fn_table = table_raw;
    GfxGammaFigure *fig;
    GfxGammaStateSlot *slot;
    void *dlist_ptr;
    u32 dlist_addr;
    s16 half_scale = (s16)(u32)(gs->frame_scale * 0.5f);
    s32 idx;

    for (idx = 0; idx < 4; idx++) {
        batch->slots[idx].flags |= batch_flags[idx];
        batch->slots[idx].timer = half_scale;
        GfxRender_Leaf_0065(&batch->slots[idx], &entries[idx]);
    }

    gWorkMem_0169 = (s16)(u32)(gs->frame_scale * 0.5f);
    fig = CoreObj_Math_0131(0x210, *model_slot);
    node->figure = fig;
    if (fig == NULL) {
        CoreObj_Leaf_0044(node->state_stack, &node->state_depth, 3);
        slot = &node->state_stack[node->state_depth];
        slot->step++;
        fn_table[slot->handler_id](node_ptr);
        return;
    }

    dlist_ptr = &gStaticData_0213;
    dlist_addr = 0U;
    memcpy(&dlist_addr, &dlist_ptr, sizeof(dlist_addr));

    fig->flags |= 0xE0U;
    fig->dlist_addr = dlist_addr & 0xFFFFFFU;
    fig->flags |= 0x800U;
    fig->draw_mode = 0xFFFF00A0U;

    CoreObj_Leaf_0044(node->state_stack, &node->state_depth, 2);
    slot = &node->state_stack[node->state_depth];
    slot->step++;
    fn_table[slot->handler_id](node_ptr);
}
