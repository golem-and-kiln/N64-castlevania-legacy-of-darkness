/*
 * Switch gallery stage actors: crumbling trigger blocks, sequence controller,
 * and rising/sinking symbol platform rows.
 */
#include "game_api.h"
#include "stages/stage_switch_gallery_alpha.h"

static const Vec3f sGalleryControllerAnchor = { 35.0f, 350.0f, -1110.0f };

static const StageGallerySymbolDesc sPlatformSymbolTable[STAGE_GALLERY_SYMBOL_COUNT] = {
    { STAGE_GALLERY_SYMBOL_DL_PRIMARY, 9, 9 },
    { STAGE_GALLERY_SYMBOL_DL_PRIMARY, 0, 0 },
    { STAGE_GALLERY_SYMBOL_DL_PRIMARY, 1, 1 },
    { STAGE_GALLERY_SYMBOL_DL_PRIMARY, 2, 2 },
    { STAGE_GALLERY_SYMBOL_DL_PRIMARY, 4, 4 },
    { STAGE_GALLERY_SYMBOL_DL_PRIMARY, 8, 8 },
    { STAGE_GALLERY_SYMBOL_DL_PRIMARY, 12, 12 },
    { STAGE_GALLERY_SYMBOL_DL_PRIMARY, 6, 6 },
    { STAGE_GALLERY_SYMBOL_DL_PRIMARY, 7, 7 },
    { STAGE_GALLERY_SYMBOL_DL_PRIMARY, 11, 11 },
    { STAGE_GALLERY_SYMBOL_DL_PRIMARY, 10, 10 },
    { STAGE_GALLERY_SYMBOL_DL_PRIMARY, 3, 3 },
    { STAGE_GALLERY_SYMBOL_DL_PRIMARY, 5, 5 },
    { STAGE_GALLERY_SYMBOL_DL_ALT, 9, 9 },
    { STAGE_GALLERY_SYMBOL_DL_ALT, 0, 0 },
    { STAGE_GALLERY_SYMBOL_DL_ALT, 1, 1 },
    { STAGE_GALLERY_SYMBOL_DL_ALT, 2, 2 },
    { STAGE_GALLERY_SYMBOL_DL_ALT, 4, 4 },
    { STAGE_GALLERY_SYMBOL_DL_ALT, 8, 8 },
    { STAGE_GALLERY_SYMBOL_DL_ALT, 12, 12 },
    { STAGE_GALLERY_SYMBOL_DL_ALT, 12, 12 },
};

static StageGalleryObject *sGalleryLeftBlocks[STAGE_GALLERY_ROW_COUNT];
static StageGalleryObject *sGalleryRightBlocks[STAGE_GALLERY_ROW_COUNT];
static StageGalleryObject *sGalleryCenterBlocks[STAGE_GALLERY_ROW_COUNT];

static StageGalleryModel *StageSwitchGallery_GetPlayerModel(void) {
    StageGalleryModel *player = NULL;
    size_t copy_len = sizeof(gWorkMem_0460) < sizeof(player) ? sizeof(gWorkMem_0460) : sizeof(player);

    memcpy(&player, &gWorkMem_0460, copy_len);
    return player;
}

static void *StageSwitchGallery_U32ToHandle(u32 value) {
    void *handle = NULL;
    size_t copy_len = sizeof(value) < sizeof(handle) ? sizeof(value) : sizeof(handle);

    memcpy(&handle, &value, copy_len);
    return handle;
}

void StageSwitchGallery_Leaf_0027(void *node) {
    StageGalleryObject *obj = node;

    if (CoreObj_Step_0067(obj, 0, 0x20, 0) == 0) {
        obj->destroy_cb(obj);
        return;
    }
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

s32 StageSwitchGallery_Math_0028(void *node) {
    StageGalleryObject *obj = node;
    StageGallerySwitchWork *work = obj->work;
    StageGalleryModel *model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    void *col_handle;
    StageGalleryHitbox *box;

    obj->model = model;
    WorldGen_Leaf_0036(obj, model);
    model->dlist_seg_addr = StageSwitchGallery_U32ToHandle(CVL_SEG06_OFF_027B78);
    model->segment_base = (s32)gWorkMem_0473;
    model->material_phys_addr = osVirtualToPhysical(&gStaticData_1414);
    model->render_flags |= STAGE_GALLERY_RENDER_FLAGS;
    memcpy(&model->prim_color, &gGameState.state_field_2B0C, sizeof(model->prim_color));
    memcpy(&model->env_color, &gGameState.state_field_007C, sizeof(model->env_color));
    obj->flags |= 0x1000U;

    col_handle = WorldGen_Step_0104(model->dlist_seg_addr, model->segment_base, 8);
    model->collision_handle = col_handle;
    obj->collision_data = col_handle;

    box = GfxVfx_Step_0012(model, 1, STAGE_GALLERY_RENDER_FLAGS);
    if (box != NULL) {
        work->hitbox = box;
        box->hit_type = 1U;
        box->mode_flags = (u16)((box->mode_flags & 0xF9FFU) | 0x0400U);
        if ((gWorkMem_0432 & 0x10U) != 0U) {
            box->damage_param = (s16)GfxVfx_Leaf_0060(6.0f);
        } else if ((gWorkMem_0432 & 0x20U) != 0U) {
            box->damage_param = (s16)GfxVfx_Leaf_0060(12.0f);
        } else {
            box->damage_param = (s16)GfxVfx_Leaf_0060(24.0f);
        }
        box->active_flag = 1;
        box->min_x = -80.0f;
        box->max_x = 80.0f;
        box->max_y = 200.0f;
    }

    work->orig_destroy = obj->destroy_cb;
    obj->destroy_cb = StageSwitchGallery_Leaf_0033;
    work->hitbox->flags &= 0xF6FFU;
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    return WorldGen_Leaf_0039(obj);
}

void *StageSwitchGallery_Leaf_0029(void *node) {
    StageGalleryObject *obj = node;
    StageGalleryModel *model = obj->model;
    s16 depth;

    if (WorldGen_Step_0034(obj, &model->pos) != 0) {
        obj->destroy_cb(obj);
        return NULL;
    }

    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    obj->state_stack[depth].step_count++;
    switch (obj->state_stack[depth].state_id) {
        case STAGE_SWITCH_BLOCK_WAIT_TRIGGER:
            StageSwitchGallery_Math_0030(obj);
            break;
        case STAGE_SWITCH_BLOCK_FALLING:
            StageSwitchGallery_Leaf_0031(obj);
            break;
        case STAGE_SWITCH_BLOCK_FADE_RESPAWN:
            StageSwitchGallery_Leaf_0032(obj);
            break;
        default:
            break;
    }
    obj->state_depth--;
    return NULL;
}

void StageSwitchGallery_Math_0030(void *node) {
    StageGalleryObject *obj = node;
    StageGalleryModel *model = obj->model;
    StageGallerySwitchWork *work = obj->work;
    StageGalleryModel *player = StageSwitchGallery_GetPlayerModel();

    if (StageSwitchGallery_Leaf_0093(player, model, 80.0f) != 0) {
        u32 timer = obj->timer;
        u32 interval;

        if (timer == 0x3CU) {
            work->hitbox->flags |= STAGE_GALLERY_RENDER_FLAGS;
            obj->timer = 0U;
            CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
            timer = obj->timer;
        }
        timer++;
        obj->timer = timer;
        interval = (u32)(s32)(kFloatConst_0276 / 2.0f);
        if ((interval != 0U) && ((timer % interval) == 1U) && (timer >= 0x1FU)) {
            StageGallerySparkNode *spark = ObjectNode_CreateChild(obj, 0x25E);
            if (spark != NULL) {
                spark->pos = model->pos;
            }
        }
    }
}

void StageSwitchGallery_Leaf_0031(void *node) {
    StageGalleryObject *obj = node;
    StageGalleryPlacement *placement = obj->placement;
    StageGalleryModel *model = obj->model;
    StageGallerySwitchWork *work = obj->work;
    u32 timer = obj->timer + 1U;
    f32 fall_step;
    s16 sin_x;
    s16 sin_z;
    f32 cur_y;
    u16 slot_id;
    int hit_low_floor;

    obj->timer = timer;
    fall_step = (f32)(((f64)(f32)((98.0 / (f64)kFloatConst_0276) * (f64)(f32)timer)) * 0.1);
    if ((f64)fall_step > 6.0) {
        fall_step = 6.0f;
    }

    sin_x = sins((u16)((timer << 14) & 0xFFFFU));
    model->pos.y -= fall_step;
    model->pos.x = (f32)((f64)model->pos.x + (((f64)((f32)sin_x / 32768.0f)) * 0.1));

    sin_z = sins((u16)((obj->timer << 14) & 0xFFFFU));
    cur_y = model->pos.y;
    model->pos.z = (f32)((f64)model->pos.z + (((f64)((f32)sin_z / 32768.0f)) * 0.1));

    slot_id = placement->slot_index;
    hit_low_floor = ((slot_id == 4U) || (slot_id == 6U) || (slot_id == 7U) || (slot_id == 8U)) && (cur_y < 5.0f);
    if (((f64)cur_y < -40.0) || hit_low_floor) {
        s32 dust_idx;

        model->material_phys_addr = osVirtualToPhysical(&gStaticData_1415);
        Archive_Math_0176(0x360, &model->pos);
        for (dust_idx = 0; dust_idx < 2; dust_idx++) {
            Vec3f dust_pos;
            void *sprite;

            dust_pos.x = (f32)((2.0 * ((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001)) + (f64)model->pos.x);
            dust_pos.y = (f32)((2.0 * ((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001)) + (f64)model->pos.y);
            dust_pos.z = (f32)((2.0 * ((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001)) + (f64)model->pos.z);
            sprite = UiSprite_Step_0113(0x1E, 0x1E, &dust_pos, 0x20000000);
            if (sprite != NULL) {
                u32 rand_scale = (u32)CoreObj_Leaf_0102(0x2710);
                f32 scale_val = (f32)((((f64)(f32)rand_scale * 0.0001) * 0.5) + 0.3);
                Vec3f scale_vec;

                scale_vec.x = scale_val;
                scale_vec.y = scale_val;
                scale_vec.z = scale_val;
                UiSprite_Math_0138(sprite, &scale_vec, 0x8000);
                UiSprite_Step_0144(sprite, 0x574830FF, 0x0800);
                UiSprite_Step_0152(sprite, StageSwitchGallery_Leaf_0022);
            }
        }
        work->hitbox->flags &= 0xFEFFU;
        work->fade_alpha = 0xFFFF;
        obj->timer = 0U;
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }
}

s32 StageSwitchGallery_Leaf_0032(void *node) {
    StageGalleryObject *obj = node;
    StageGalleryPlacement *placement = obj->placement;
    u32 timer = obj->timer + 1U;
    StageGalleryModel *model = obj->model;
    StageGallerySwitchWork *work = obj->work;
    s32 next_alpha;

    obj->timer = timer;
    if (timer >= 0x29U) {
        model->pos.x = placement->spawn_pos.x;
        model->pos.y = placement->spawn_pos.y;
        model->flags &= STAGE_GALLERY_FLAG_VISIBLE_MASK;
        model->pos.z = placement->spawn_pos.z;
        model->material_phys_addr = osVirtualToPhysical(&gStaticData_1414);
        obj->timer = 0U;
        work->fall_speed = 0.0f;
        CoreObj_Leaf_0044(&obj->state_stack[0], &obj->state_depth, 0);
        return 0;
    }

    next_alpha = (s32)((f32)work->fade_alpha - (65535.0f / (kFloatConst_0276 * 1.0f)));
    work->fade_alpha = next_alpha;
    if (next_alpha > 0) {
        f64 fps = (f64)kFloatConst_0276;

        work->fall_speed = (f32)((f64)work->fall_speed + ((1.0 / fps) / fps));
        model->pos.y -= work->fall_speed;
        model->prim_color.a = (u8)(work->fade_alpha >> 8);
        return 0;
    }

    model->flags |= STAGE_GALLERY_FLAG_HIDDEN;
    return 0;
}

s32 StageSwitchGallery_Leaf_0033(void *node) {
    StageGalleryObject *obj = node;
    StageGallerySwitchWork *work = obj->work;

    Flags_SetHighBit16(work->hitbox);
    return work->orig_destroy(obj);
}

void *StageSwitchGallery_Leaf_0034(void *node) {
    StageGalleryObject *obj = node;
    Vec3f anchor = sGalleryControllerAnchor;
    s16 depth;

    if (WorldGen_Step_0034(obj, &anchor) != 0) {
        obj->destroy_cb(obj);
        return NULL;
    }

    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    obj->state_stack[depth].step_count++;
    switch (obj->state_stack[depth].state_id) {
        case STAGE_GALLERY_CTRL_INIT:
            StageSwitchGallery_Step_0035(obj);
            break;
        case STAGE_GALLERY_CTRL_WAIT_START:
            StageSwitchGallery_Leaf_0036(obj);
            break;
        case STAGE_GALLERY_CTRL_STEP_CENTER:
            StageSwitchGallery_Leaf_0037(obj);
            break;
        case STAGE_GALLERY_CTRL_STEP_SIDE:
            StageSwitchGallery_Leaf_0038(obj);
            break;
        case STAGE_GALLERY_CTRL_FINISH:
            StageSwitchGallery_Leaf_0039(obj);
            break;
        default:
            break;
    }
    obj->state_depth--;
    return NULL;
}

void StageSwitchGallery_Step_0035(void *node) {
    StageGalleryObject *obj = node;
    s16 idx;

    for (idx = 0; idx < STAGE_GALLERY_ROW_COUNT; idx++) {
        sGalleryCenterBlocks[idx] = NULL;
        sGalleryLeftBlocks[idx] = NULL;
        sGalleryRightBlocks[idx] = NULL;
    }
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

void StageSwitchGallery_Leaf_0036(void *node) {
    StageGalleryObject *obj = node;

    obj->row_index = 0;
    if (sGalleryCenterBlocks[0] != NULL) {
        StageGalleryModel *model = sGalleryCenterBlocks[0]->model;

        if (model->pos.y < -160.0f) {
            if (WorldGen_Leaf_0134(1) != 0) {
                WorldGen_Leaf_0135(1);
            }
            if (model != NULL) {
                model->flags &= STAGE_GALLERY_FLAG_VISIBLE_MASK;
                CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
            }
        }
    }
}

void StageSwitchGallery_Leaf_0037(void *node) {
    StageGalleryObject *obj = node;
    s32 row = obj->row_index;
    StageGalleryObject *center = sGalleryCenterBlocks[row];

    if (center != NULL) {
        StageGalleryPlatformWork *center_work = center->work;

        if (center_work != NULL) {
            center_work->state.rise_enabled = 1;
            if ((center_work->state.stepped_on != 0) || (obj->row_index == 0)) {
                StageGalleryObject *left;
                StageGalleryObject *right;

                row = obj->row_index;
                left = sGalleryLeftBlocks[row];
                if (left != NULL) {
                    right = sGalleryRightBlocks[row];
                    if (right != NULL) {
                        StageGalleryModel *left_model = left->model;
                        StageGalleryModel *right_model;

                        if (left_model != NULL) {
                            left_model->flags &= STAGE_GALLERY_FLAG_VISIBLE_MASK;
                            right = sGalleryRightBlocks[obj->row_index];
                        }
                        right_model = right->model;
                        if (right_model != NULL) {
                            right_model->flags &= STAGE_GALLERY_FLAG_VISIBLE_MASK;
                        }
                        row = obj->row_index;
                        if (row != 0) {
                            StageGalleryPlatformWork *prev_center = sGalleryCenterBlocks[row - 1]->work;
                            StageGalleryPlatformWork *prev_left;
                            StageGalleryPlatformWork *prev_right;

                            prev_center->state.force_fall = 1;
                            prev_center->state.sink_timer = (s32)(((f64)kFloatConst_0276 * 10.0) * 3.0);

                            prev_left = sGalleryLeftBlocks[obj->row_index - 1]->work;
                            prev_left->state.force_fall = 1;
                            prev_left->state.sink_timer = (s32)(((f64)kFloatConst_0276 * 10.0) * 3.0);

                            prev_right = sGalleryRightBlocks[obj->row_index - 1]->work;
                            prev_right->state.force_fall = 1;
                            prev_right->state.sink_timer = (s32)(((f64)kFloatConst_0276 * 10.0) * 3.0);
                        }
                        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
                        return;
                    }
                }
            }
            row = obj->row_index;
        } else {
            return;
        }
    }

    {
        void *player_raw = gGameState.state_field_2960;
        StageGalleryModel *player = player_raw;

        if ((player->pos.y < 150.0f) && (row != 0)) {
            WorldGen_Leaf_0133(1);
            CoreObj_Leaf_0044(&obj->state_stack[0], &obj->state_depth, 1);
        }
    }
}

void StageSwitchGallery_Leaf_0038(void *node) {
    StageGalleryObject *obj = node;
    StageGalleryModel *player = StageSwitchGallery_GetPlayerModel();
    StageGalleryObject *left;
    StageGalleryObject *right;

    if ((player->pos.y < 150.0f) && (obj->row_index != 0)) {
        WorldGen_Leaf_0133(1);
        CoreObj_Leaf_0044(&obj->state_stack[0], &obj->state_depth, 1);
        return;
    }

    left = sGalleryLeftBlocks[obj->row_index];
    if (left != NULL) {
        StageGalleryPlatformWork *left_work = left->work;

        left_work->state.rise_enabled = 1;
        if (left_work->state.stepped_on != 0) {
            u32 next_row = (u32)(obj->row_index + 1);
            StageGalleryObject *next_center;

            obj->row_index = (s32)next_row;
            next_center = sGalleryCenterBlocks[next_row];
            if (next_center != NULL) {
                next_center->model->flags &= STAGE_GALLERY_FLAG_VISIBLE_MASK;
                if ((u32)obj->row_index < 6U) {
                    CoreObj_Leaf_0044(&obj->state_stack[0], &obj->state_depth, 2);
                } else {
                    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
                }
                return;
            }
            obj->row_index = (s32)(next_row - 1U);
        }
    }

    right = sGalleryRightBlocks[obj->row_index];
    if (right != NULL) {
        StageGalleryPlatformWork *right_work = right->work;

        right_work->state.rise_enabled = 1;
        if (right_work->state.stepped_on != 0) {
            WorldGen_Leaf_0133(1);
            obj->destroy_cb(obj);
        }
    }
}

void StageSwitchGallery_Leaf_0039(void *node) {
    StageGalleryObject *obj = node;

    if (sGalleryLeftBlocks[6] != NULL) {
        StageGalleryPlatformWork *work = sGalleryLeftBlocks[6]->work;
        work->state.rise_enabled = 1;
    }
    if (sGalleryCenterBlocks[6] != NULL) {
        StageGalleryPlatformWork *work = sGalleryCenterBlocks[6]->work;
        work->state.rise_enabled = 1;
    }
    obj->destroy_cb(obj);
}

void *StageSwitchGallery_Leaf_0040(void *node) {
    StageGalleryObject *obj = node;
    StageGalleryModel *model = obj->model;
    s16 depth;

    if ((model != NULL) && (WorldGen_Step_0034(obj, &model->pos) != 0)) {
        obj->destroy_cb(obj);
        return NULL;
    }

    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    obj->state_stack[depth].step_count++;
    switch (obj->state_stack[depth].state_id) {
        case STAGE_PLATFORM_ALLOC_WORK:
            StageSwitchGallery_Leaf_0041(obj);
            break;
        case STAGE_PLATFORM_INIT_MODEL:
            StageSwitchGallery_Math_0042(obj);
            break;
        case STAGE_PLATFORM_WAIT_RISE:
            StageSwitchGallery_Step_0043(obj);
            break;
        case STAGE_PLATFORM_RISING:
            StageSwitchGallery_Math_0044(obj);
            break;
        case STAGE_PLATFORM_ACTIVE_SINK:
            StageSwitchGallery_Math_0045(obj);
            break;
        default:
            break;
    }
    obj->state_depth--;
    return NULL;
}

void StageSwitchGallery_Leaf_0041(void *node) {
    StageGalleryObject *obj = node;

    if (CoreObj_Step_0067(obj, 0, 0x30, 0) == 0) {
        obj->destroy_cb(obj);
        return;
    }
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

s32 StageSwitchGallery_Math_0042(void *node) {
    StageGalleryObject *obj = node;
    StageGalleryPlatformWork *work = obj->work;
    StageGalleryPlacement *placement = obj->placement;
    StageGalleryModel *model = CoreObj_Math_0131(1, gWorkMem_0319[0]);

    obj->model = model;
    sGalleryCenterBlocks[placement->slot_index] = obj;
    WorldGen_Leaf_0036(obj, model);
    model->pos.y = (f32)((f64)model->pos.y - 200.0);
    model->dlist_seg_addr = StageSwitchGallery_U32ToHandle(CVL_SEG06_OFF_02B2E8);
    model->render_flags |= STAGE_GALLERY_RENDER_FLAGS;
    model->flags |= STAGE_GALLERY_FLAG_HIDDEN;
    model->segment_base = gGameState.state_field_2B14;
    memcpy(&model->prim_color, &gGameState.state_field_2B0C, sizeof(model->prim_color));
    memcpy(&model->env_color, &gGameState.state_field_007C, sizeof(model->env_color));
    obj->flags |= 0x1800U;
    obj->collision_data = WorldGen_Step_0103(model->dlist_seg_addr, model->segment_base);
    model->collision_handle = WorldGen_Step_0104(model->dlist_seg_addr, model->segment_base, 1);
    obj->collision_cb = StageSwitchGallery_Leaf_0046;
    work->state.orig_destroy = obj->destroy_cb;
    obj->destroy_cb = StageSwitchGallery_Step_0047;
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    return WorldGen_Leaf_0039(obj);
}

void StageSwitchGallery_Step_0043(void *node) {
    StageGalleryObject *obj = node;
    StageGalleryPlatformWork *work = obj->work;
    StageGalleryModel *model = obj->model;

    WorldGen_Leaf_0159(model, &work->state.motion_pos);
    if (work->state.rise_enabled != 0) {
        s32 snd;

        WorldGen_Step_0123(obj);
        model->flags &= STAGE_GALLERY_FLAG_VISIBLE_MASK;
        snd = Archive_Step_0209(0x29E, &model->pos);
        work->state.sound_handle = snd;
        if (Archive_Step_0220(snd) != 0) {
            Archive_Math_0214(work->state.sound_handle, 20.0f, 500.0f);
            Archive_Math_0215(work->state.sound_handle, 3.0f, 0.0f);
        }
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }
}

void StageSwitchGallery_Math_0044(void *node) {
    StageGalleryObject *obj = node;
    StageGalleryPlatformWork *work = obj->work;
    StageGalleryPlacement *placement = obj->placement;
    StageGalleryModel *model = obj->model;

    StageSwitchGallery_Leaf_0094(obj);
    WorldGen_Leaf_0159(model, &work->state.motion_pos);
    if (placement->spawn_pos.y < model->pos.y) {
        work->state.sink_timer = 0;
        model->pos.y = placement->spawn_pos.y;
        model->pos.x = placement->spawn_pos.x;
        model->pos.z = placement->spawn_pos.z;
        if (Archive_Step_0220(work->state.sound_handle) != 0) {
            Archive_Step_0211(work->state.sound_handle);
            work->state.sound_handle = 0;
            Archive_Math_0175(0x29EU, 0.0f, 0.0f);
        }
        StageSwitchGallery_Leaf_0096(obj);
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
        return;
    }

    if (Archive_Step_0220(work->state.sound_handle) != 0) {
        Archive_Step_0218(work->state.sound_handle, &model->pos);
    }
}

void StageSwitchGallery_Math_0045(void *node) {
    StageGalleryObject *obj = node;
    StageGalleryPlatformWork *work = obj->work;
    StageGalleryModel *model = obj->model;
    StageGalleryPlatformState *state = &work->state;

    if ((WorldGen_Leaf_0134(1) != 0) && (state->alarm_triggered == 0U)) {
        f64 fps = (f64)kFloatConst_0276;

        state->alarm_triggered = 1U;
        state->force_fall = 1;
        state->stepped_on = 0;
        state->sink_timer = (s32)((fps * 8.0) - (0.5 * fps));
    }

    if (((state->stepped_on != 0) && ((gGameState.state_field_2858 & 0x40) != 0)) || (state->force_fall != 0)) {
        s32 timer = state->sink_timer + 1;

        state->sink_timer = timer;
        if ((8.0 * (f64)kFloatConst_0276) < (f64)timer) {
            s16 sin_x;
            s16 sin_z;

            if (state->force_fall != 0) {
                model->pos.y = (f32)((f64)model->pos.y - 5.0);
            } else {
                model->pos.y = (f32)((f64)model->pos.y - 0.5);
            }

            if (state->sfx_started == 0U) {
                s32 snd = Archive_Step_0209(0x29E, &model->pos);

                state->sound_handle = snd;
                if (Archive_Step_0220(snd) != 0) {
                    Archive_Math_0214(state->sound_handle, 20.0f, 500.0f);
                    Archive_Math_0215(state->sound_handle, 3.0f, 0.0f);
                }
                state->sfx_started++;
            } else if (Archive_Step_0220(state->sound_handle) != 0) {
                Archive_Step_0218(state->sound_handle, &model->pos);
            }

            sin_x = sins((u16)((state->sink_timer << 14) & 0xFFFFU));
            model->pos.x = (f32)((f64)model->pos.x + (((f64)((f32)sin_x / 32768.0f)) * 0.5));

            sin_z = sins((u16)((state->sink_timer << 14) & 0xFFFFU));
            model->pos.z = (f32)((f64)model->pos.z + (((f64)((f32)sin_z / 32768.0f)) * 0.5));

            if (((state->sink_timer % 10) == 0) && (state->force_fall == 0)) {
                s32 dust_idx;

                for (dust_idx = 0; dust_idx < 1; dust_idx++) {
                    Vec3f dust_pos;
                    void *sprite;

                    dust_pos.x = (f32)((((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001) * 10.0) + (f64)model->pos.x);
                    if (dust_idx == 0) {
                        dust_pos.y = (f32)((f64)model->pos.y + 240.0);
                    } else {
                        u32 rand_y = (u32)CoreObj_Leaf_0102(0x2710);
                        dust_pos.y = (f32)((((f64)model->pos.y + 200.0) - (((f64)(f32)rand_y * 0.0001) * 50.0)) - 10.0);
                    }
                    dust_pos.z = (f32)((((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001) * 10.0) + (f64)model->pos.z);

                    sprite = UiSprite_Step_0113(0x1E, 0x1E, &dust_pos, 0x20000000);
                    if (sprite != NULL) {
                        u32 rand_scale = (u32)CoreObj_Leaf_0102(0x2710);
                        f32 scale_val = (f32)((((f64)(f32)rand_scale * 0.0001) * 0.2) + 0.05);
                        Vec3f scale_vec;

                        scale_vec.x = scale_val;
                        scale_vec.y = scale_val;
                        scale_vec.z = scale_val;
                        UiSprite_Math_0138(sprite, &scale_vec, 0x8000);
                        UiSprite_Step_0144(sprite, 0x574830FF, 0x0800);
                        UiSprite_Step_0152(sprite, StageSwitchGallery_Leaf_0022);
                    }
                }
            }
        }
    }

    WorldGen_Leaf_0159(model, &state->motion_pos);
    if ((f64)model->pos.y < -250.0) {
        WorldGen_Leaf_0036(obj, model);
        model->pos.y = (f32)((f64)model->pos.y - 300.0);
        WorldGen_Leaf_0125(obj);
        model->flags |= STAGE_GALLERY_FLAG_HIDDEN;
        state->rise_enabled = 0;
        state->sink_timer = 0;
        state->force_fall = 0;
        state->alarm_triggered = 0U;
        state->stepped_on = 0;
        if (Archive_Step_0220(state->sound_handle) != 0) {
            Archive_Step_0211(state->sound_handle);
            state->sound_handle = 0;
            Archive_Math_0175(0x29EU, 0.0f, 0.0f);
        }
        CoreObj_Leaf_0044(&obj->state_stack[0], &obj->state_depth, 2);
    }
}

s32 StageSwitchGallery_Leaf_0046(void *node, void *other) {
    StageGalleryObject *obj = node;
    StageGalleryPlatformWork *work = obj->work;
    void *player_tag = gWorkMem_0115;

    if (other == player_tag) {
        work->state.stepped_on = 1;
    }
    return WorldGen_Leaf_0157(obj->model, other, &work->state.motion_pos);
}

s32 StageSwitchGallery_Step_0047(void *node) {
    StageGalleryObject *obj = node;
    StageGalleryPlatformWork *work = obj->work;

    obj->flags &= 0xF7FFU;
    WorldGen_Leaf_0125(obj);
    return work->state.orig_destroy(obj);
}

void *StageSwitchGallery_Leaf_0048(void *node) {
    StageGalleryObject *obj = node;
    StageGalleryModel *model = obj->model;
    s16 depth;

    if ((model != NULL) && (WorldGen_Step_0034(obj, &model->pos) != 0)) {
        obj->destroy_cb(obj);
        return NULL;
    }

    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    obj->state_stack[depth].step_count++;
    switch (obj->state_stack[depth].state_id) {
        case STAGE_PLATFORM_ALLOC_WORK:
            StageSwitchGallery_Leaf_0049(obj);
            break;
        case STAGE_PLATFORM_INIT_MODEL:
            StageSwitchGallery_Math_0050(obj);
            break;
        case STAGE_PLATFORM_WAIT_RISE:
            StageSwitchGallery_Step_0051(obj);
            break;
        case STAGE_PLATFORM_RISING:
            StageSwitchGallery_Math_0052(obj);
            break;
        case STAGE_PLATFORM_ACTIVE_SINK:
            StageSwitchGallery_Math_0053(obj);
            break;
        default:
            break;
    }
    obj->state_depth--;
    return NULL;
}

void StageSwitchGallery_Leaf_0049(void *node) {
    StageGalleryObject *obj = node;

    if (CoreObj_Step_0067(obj, 0, 0x30, 0) == 0) {
        obj->destroy_cb(obj);
        return;
    }
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

s32 StageSwitchGallery_Math_0050(void *node) {
    StageGalleryObject *obj = node;
    StageGalleryPlatformWork *work = obj->work;
    StageGalleryPlacement *placement = obj->placement;
    StageGalleryModel *model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    void *col_handle;
    StageGalleryModel *symbol_model;
    StageGallerySymbolDesc desc;

    obj->model = model;
    sGalleryLeftBlocks[placement->slot_index] = obj;
    WorldGen_Leaf_0036(obj, model);
    model->pos.y -= 200.0f;
    model->dlist_seg_addr = StageSwitchGallery_U32ToHandle(CVL_SEG06_OFF_02ADA8);
    model->render_flags |= STAGE_GALLERY_RENDER_FLAGS;
    model->flags |= STAGE_GALLERY_FLAG_HIDDEN;
    model->segment_base = gGameState.state_field_2B14;
    memcpy(&model->prim_color, &gGameState.state_field_2B0C, sizeof(model->prim_color));
    memcpy(&model->env_color, &gGameState.state_field_007C, sizeof(model->env_color));
    obj->flags |= 0x1800U;

    col_handle = WorldGen_Step_0104(model->dlist_seg_addr, model->segment_base, 1);
    model->collision_handle = col_handle;
    obj->collision_data = col_handle;
    obj->collision_cb = StageSwitchGallery_Leaf_0054;
    work->state.orig_destroy = obj->destroy_cb;
    obj->destroy_cb = StageSwitchGallery_Step_0055;

    symbol_model = CoreObj_Math_0132(1, model);
    symbol_model->render_flags |= STAGE_GALLERY_RENDER_FLAGS;
    symbol_model->segment_base = gGameState.state_field_2B14;
    memcpy(&symbol_model->prim_color, &gGameState.state_field_2B0C, sizeof(symbol_model->prim_color));
    memcpy(&symbol_model->env_color, &gGameState.state_field_007C, sizeof(symbol_model->env_color));

    desc = sPlatformSymbolTable[placement->slot_index];
    if (desc.tex_param_a != STAGE_GALLERY_SYMBOL_NO_TEX) {
        void *dlist_handle = StageSwitchGallery_U32ToHandle(desc.dlist_seg_addr | 0x40000000U);

        symbol_model->dlist_seg_addr = dlist_handle;
        symbol_model->tex_param_a = desc.tex_param_a;
        symbol_model->tex_param_b = desc.tex_param_b;
        WorldGen_Leaf_0139(dlist_handle, symbol_model->segment_base);
    } else {
        symbol_model->dlist_seg_addr = StageSwitchGallery_U32ToHandle(desc.dlist_seg_addr);
    }

    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    return WorldGen_Leaf_0039(obj);
}

void StageSwitchGallery_Step_0051(void *node) {
    StageGalleryObject *obj = node;
    StageGalleryPlatformWork *work = obj->work;
    StageGalleryModel *model = obj->model;

    WorldGen_Leaf_0159(model, &work->state.motion_pos);
    if (work->state.rise_enabled != 0) {
        s32 snd;

        WorldGen_Step_0123(obj);
        model->flags &= STAGE_GALLERY_FLAG_VISIBLE_MASK;
        snd = Archive_Step_0209(0x29E, &model->pos);
        work->state.sound_handle = snd;
        if (Archive_Step_0220(snd) != 0) {
            Archive_Math_0214(work->state.sound_handle, 20.0f, 500.0f);
            Archive_Math_0215(work->state.sound_handle, 3.0f, 0.0f);
        }
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }
}

void StageSwitchGallery_Math_0052(void *node) {
    StageGalleryObject *obj = node;
    StageGalleryPlatformWork *work = obj->work;
    StageGalleryPlacement *placement = obj->placement;
    StageGalleryModel *model = obj->model;

    StageSwitchGallery_Leaf_0094(obj);
    WorldGen_Leaf_0159(model, &work->state.motion_pos);
    if (placement->spawn_pos.y < model->pos.y) {
        work->state.sink_timer = 0;
        model->pos.y = placement->spawn_pos.y;
        model->pos.x = placement->spawn_pos.x;
        model->pos.z = placement->spawn_pos.z;
        if (Archive_Step_0220(work->state.sound_handle) != 0) {
            Archive_Step_0211(work->state.sound_handle);
            work->state.sound_handle = 0;
            Archive_Math_0175(0x29EU, 0.0f, 0.0f);
        }
        StageSwitchGallery_Leaf_0096(obj);
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
        return;
    }

    if (Archive_Step_0220(work->state.sound_handle) != 0) {
        Archive_Step_0218(work->state.sound_handle, &model->pos);
    }
}
