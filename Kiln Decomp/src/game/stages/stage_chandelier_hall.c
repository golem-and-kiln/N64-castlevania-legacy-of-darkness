/* Chandelier Hall stage actors: swinging chandeliers, moving fire platform,
 * and stage item drop selector. */

#include <string.h>
#include "game_api.h"
#include "stages/stage_chandelier_hall.h"

static const ChandelierConfig sChandelierConfigs[2] = {
    { CVL_SEG06_OFF_011068, CVL_SEG06_OFF_011150, 0U, 0x037DU },
    { CVL_SEG06_OFF_011068, CVL_SEG06_OFF_011150, 0U, 0x037EU },
};

static const ChandelierActionFn sChandelierStates[2] = {
    StageChandelierHall_Math_0002,
    StageChandelierHall_Math_0003,
};

static const Vec3f sPlatformPosA = { 0.0f, 74.0f, -281.0f };
static const Vec3f sPlatformPosB = { 0.0f, 74.0f, -564.0f };

static const s16 sRandomSigns[2] = { 1, -1 };

static const ChandelierActionFn sPlatformMoveStates[5] = {
    StageChandelierHall_Math_0012,
    StageChandelierHall_Math_0011,
    StageChandelierHall_Math_0012,
    StageChandelierHall_Math_0010,
    WorldDoor_Leaf_0005,
};

static void *make_seg_handle(u32 seg_off) {
    void *handle = NULL;
    memcpy(&handle, &seg_off, sizeof(seg_off));
    return handle;
}

void *StageChandelierHall_Leaf_0001(void *node) {
    ChandelierObj *obj = node;
    s16 depth = obj->state_depth + 1;
    ChandelierStateSlot *slot = &obj->state_slots[depth];

    obj->state_depth = depth;
    slot->counter += 1U;
    sChandelierStates[slot->state_id](obj);
    obj->state_depth -= 1;
    return NULL;
}

void StageChandelierHall_Math_0002(void *node) {
    ChandelierObj *obj = node;
    ChandelierFigure *main_fig;
    ChandelierFigure *child_fig;
    void *primary_dl;
    void *secondary_dl;

    obj->config = &sChandelierConfigs[obj->placement->variant_id];
    main_fig = CoreObj_Math_0131(0x10, gWorkMem_0319[0]);
    obj->figure = main_fig;
    if (main_fig == NULL) {
        return;
    }

    primary_dl = make_seg_handle(CVL_SEG06_OFF_011068);
    main_fig->flags |= 0x800U;
    main_fig->flags |= 0x40U;
    main_fig->dl_handle = primary_dl;
    main_fig->flags |= 0x80U;
    main_fig->asset_bank = gWorkMem_0473;
    main_fig->dl_data = WorldGen_Step_0104(primary_dl, gWorkMem_0473, 8);
    memcpy(main_fig->light_color, &gGameState.state_field_2B0C, 4);
    memcpy(main_fig->fog_color, &gGameState.state_field_007C, 4);
    WorldGen_Leaf_0036(obj, main_fig);

    child_fig = CoreObj_Math_0132(0x10, main_fig);
    if (child_fig == NULL) {
        if (obj->figure != NULL) {
            CoreObj_Step_0117(obj->figure, 0U);
            obj->figure = NULL;
        }
        return;
    }

    secondary_dl = make_seg_handle(CVL_SEG06_OFF_011150);
    child_fig->flags |= 0x800U;
    child_fig->dl_handle = secondary_dl;
    child_fig->flags |= 0x80U;
    child_fig->asset_bank = gWorkMem_0473;
    child_fig->dl_data = WorldGen_Step_0104(secondary_dl, gWorkMem_0473, 8);
    memcpy(child_fig->light_color, &gGameState.state_field_2B0C, 4);
    memcpy(child_fig->fog_color, &gGameState.state_field_007C, 4);

    if (StageChandelierHall_Leaf_0004(obj) == 0) {
        if (obj->figure != NULL) {
            CoreObj_Step_0117(obj->figure, 0U);
            obj->figure = NULL;
        }
        return;
    }

    obj->prev_destroy_cb = obj->destroy_cb;
    obj->destroy_cb = StageChandelierHall_Step_0005;
    obj->swing_phase = (u16)CoreObj_Leaf_0102(0xFFFF);

    if ((gWorkMem_0432 & 0x10) != 0) {
        obj->swing_speed = 64.0f;
    } else if ((gWorkMem_0432 & 0x20) != 0) {
        obj->swing_speed = 128.0f;
    } else if ((gWorkMem_0432 & 0x40) != 0) {
        obj->swing_speed = 224.0f;
    }

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
}

void StageChandelierHall_Math_0003(void *node) {
    ChandelierObj *obj = node;
    ChandelierFigure *main_fig = obj->figure;
    ChandelierFigure *child_fig = main_fig->first_child;
    u16 angle;
    f32 sin_val;
    f32 sin_sq;
    f64 swing_norm;

    if (WorldGen_Step_0034(obj, obj->placement->spawn_info) != 0) {
        obj->destroy_cb(obj);
        return;
    }

    memcpy(main_fig->light_color, &gGameState.state_field_2B0C, 4);
    memcpy(main_fig->fog_color, &gGameState.state_field_007C, 4);
    memcpy(child_fig->light_color, &gGameState.state_field_2B0C, 4);
    memcpy(child_fig->fog_color, &gGameState.state_field_007C, 4);

    angle = (u16)(u32)(obj->swing_speed * (f32)obj->swing_phase);
    sin_val = (f32)sins(angle) / 32768.0f;
    sin_sq = sin_val * sin_val;
    swing_norm = (f64)sin_sq;
    main_fig->rot.z = (s16)((sin_sq * 5632.0f) - 2816.0f);
    obj->swing_phase += 1U;

    if ((0.9 <= swing_norm) || (swing_norm <= 0.1)) {
        if (Archive_Step_0220(obj->sound_handle) == 0) {
            obj->sound_handle = Archive_Step_0209(obj->config->sound_id, &main_fig->pos);
            if (Archive_Step_0220(obj->sound_handle) != 0) {
                Archive_Math_0214(obj->sound_handle, 10.0f, 300.0f);
                Archive_Math_0215(obj->sound_handle, 2.0f, 0.0f);
            }
        }
    } else if (Archive_Step_0220(obj->sound_handle) != 0) {
        Archive_Step_0211(obj->sound_handle);
        obj->sound_handle = 0;
    }

    child_fig->rot.y = (s16)(-main_fig->rot.y);

    if (Archive_Step_0220(obj->sound_handle) != 0) {
        Archive_Step_0218(obj->sound_handle, &main_fig->pos);
    }

    if (obj->hitbox_group->hit_triggered != 0) {
        Archive_Math_0176(0x37F, &main_fig->pos);
    }
}

s32 StageChandelierHall_Leaf_0004(void *node) {
    ChandelierObj *obj = node;
    s32 damage = 0;
    ChandelierHitboxGroup *group;
    ChandelierHitbox *box;

    if ((gWorkMem_0432 & 0x10) != 0) {
        damage = GfxVfx_Leaf_0060(10.0f);
    } else if ((gWorkMem_0432 & 0x20) != 0) {
        damage = GfxVfx_Leaf_0060(20.0f);
    } else if ((gWorkMem_0432 & 0x40) != 0) {
        damage = GfxVfx_Leaf_0060(40.0f);
    }

    group = GfxVfx_Step_0008(obj->figure);
    if (group == NULL) {
        return 0;
    }

    obj->hitbox_group = group;
    group->damage = (s16)damage;
    group->flags_02 = 0x4000U;
    group->attr_flags = (u16)((group->attr_flags & 0xF9FFU) | 0x0400U);
    group->attr_flags = (u16)((group->attr_flags & 0xFFFCU) | 0x0003U);

    box = GfxVfx_Step_0010(obj->figure->first_child, 0);
    if (box == NULL) {
        if (obj->hitbox_group != NULL) {
            Flags_SetHighBit16(obj->hitbox_group);
            obj->hitbox_group = NULL;
        }
        return 0;
    }

    GfxVfx_Leaf_0014(group, box, 9);
    box->shape_flags = 0x4000U;
    box->rot.x = 0;
    box->rot.y = 0;
    box->rot.z = 0;
    box->damage = (s16)damage;
    box->offset.y = -1640.0f;
    box->offset.x = 0.0f;
    box->offset.z = 0.0f;
    box->radius = 220.0f;
    return 1;
}

void StageChandelierHall_Step_0005(void *node) {
    ChandelierObj *obj = node;

    if (obj->hitbox_group != NULL) {
        Flags_SetHighBit16(obj->hitbox_group);
        obj->hitbox_group = NULL;
    }

    if (Archive_Step_0220(obj->sound_handle) != 0) {
        Archive_Step_0211(obj->sound_handle);
        obj->sound_handle = 0;
    }

    obj->prev_destroy_cb(obj);
}

static void dispatch_fire_platform_state(FirePlatformObj *obj, u8 state_id) {
    switch (state_id) {
        case FIRE_PLATFORM_STATE_ALLOC:
            StageChandelierHall_Leaf_0007(obj);
            break;
        case FIRE_PLATFORM_STATE_INIT:
            StageChandelierHall_Math_0008(obj);
            break;
        case FIRE_PLATFORM_STATE_UPDATE:
            StageChandelierHall_Math_0009(obj);
            break;
        default:
            break;
    }
}

void *StageChandelierHall_Leaf_0006(void *node) {
    FirePlatformObj *obj = node;
    s16 depth = obj->state_depth + 1;
    ChandelierStateSlot *slot = &obj->state_slots[depth];

    obj->state_depth = depth;
    slot->counter += 1U;
    dispatch_fire_platform_state(obj, slot->state_id);
    obj->state_depth -= 1;
    return NULL;
}

void *StageChandelierHall_Leaf_0007(void *node) {
    FirePlatformObj *obj = node;
    ChandelierStateSlot *slot;

    if (CoreObj_Step_0067(obj, 0, 0x48, 0) == 0) {
        obj->destroy_cb(obj);
        return NULL;
    }

    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    slot = &obj->state_slots[obj->state_depth];
    slot->counter += 1U;
    dispatch_fire_platform_state(obj, slot->state_id);
    return NULL;
}

void StageChandelierHall_Math_0008(void *node) {
    FirePlatformObj *obj = node;
    FirePlatformWork *work = obj->work;
    ChandelierFigure *fig;
    void *dl_handle;
    s32 idx;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->figure = fig;
    if (fig == NULL) {
        return;
    }

    dl_handle = make_seg_handle(CVL_SEG06_OFF_0124D0);
    fig->flags |= 0x800U;
    fig->dl_handle = dl_handle;
    fig->flags |= 0x100U;
    fig->asset_bank = gGameState.state_field_2B14;
    fig->dl_data = WorldGen_Step_0104(dl_handle, gGameState.state_field_2B14, 1);
    memcpy(fig->light_color, &gGameState.state_field_2B0C, 4);
    memcpy(fig->fog_color, &gGameState.state_field_007C, 4);
    WorldGen_Leaf_0036(obj, fig);
    WorldGen_Step_0123(obj);

    obj->flags |= 0x1000U;
    obj->collision_mesh = WorldGen_Step_0103(fig->dl_handle, fig->asset_bank);
    obj->flags |= 0x0800U;
    obj->collision_cb = StageChandelierHall_Step_0014;
    WorldGen_Leaf_0159(fig, &work->collision_sync);

    if (StageChandelierHall_Leaf_0016(obj) == 0) {
        if (obj->figure != NULL) {
            CoreObj_Step_0117(obj->figure, 0U);
            obj->figure = NULL;
        }
        return;
    }

    work->prev_destroy_cb = obj->destroy_cb;
    obj->destroy_cb = StageChandelierHall_Step_0015;
    fig->pos = sPlatformPosA;
    work->target_pos = sPlatformPosB;
    work->hitbox_group->knockback_param = -100.0f;
    work->direction = 1U;

    for (idx = 0; idx < 10; idx++) {
        Vec3f spawn_pos;
        u16 rand_x = (u16)CoreObj_Leaf_0102(10000);
        s16 sign_x = sRandomSigns[CoreObj_Leaf_0102(2)];
        u16 rand_z;
        s16 sign_z;
        void *sprite;

        s32 fig_handle = 0;

        spawn_pos.y = 140.0f;
        spawn_pos.x = (f32)((f64)sign_x * ((f64)rand_x * 0.0001 * 4.0) * 10.0);

        rand_z = (u16)CoreObj_Leaf_0102(10000);
        sign_z = sRandomSigns[CoreObj_Leaf_0102(2)];
        spawn_pos.z = (f32)((f64)sign_z * ((f64)rand_z * 0.0001 * 10.0) * 10.0);

        memcpy(&fig_handle, &fig, sizeof(fig_handle) < sizeof(fig) ? sizeof(fig_handle) : sizeof(fig));
        sprite = UiSprite_Step_0114(fig_handle, 6, 6, &spawn_pos, work->flame_sprite_group, 0x20000000);
        if (sprite != NULL) {
            u16 rand_scale = (u16)CoreObj_Leaf_0102(10000);
            f32 scale_val = (f32)(((f64)rand_scale * 0.0001 * 1.6) + 1.0);

            if (work->flame_sprite_group == NULL) {
                work->flame_sprite_group = sprite;
            }
            spawn_pos.x = scale_val;
            spawn_pos.z = scale_val;
            spawn_pos.y = (f32)((f64)scale_val * 1.2);
            UiSprite_Math_0138(sprite, &spawn_pos, 0x8000);
            UiSprite_Step_0151(sprite, 2, 0x40);
        }
    }

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
}

void *StageChandelierHall_Math_0009(void *node) {
    FirePlatformObj *obj = node;
    FirePlatformWork *work = obj->work;
    ChandelierFigure *fig = obj->figure;
    s16 depth;
    ChandelierStateSlot *slot;

    if (WorldGen_Step_0034(obj, obj->placement->spawn_info) != 0) {
        obj->destroy_cb(obj);
        return NULL;
    }

    memcpy(fig->light_color, &gGameState.state_field_2B0C, 4);
    memcpy(fig->fog_color, &gGameState.state_field_007C, 4);
    WorldGen_Leaf_0159(fig, &work->collision_sync);

    depth = obj->state_depth + 1;
    slot = &obj->state_slots[depth];
    obj->state_depth = depth;
    slot->counter += 1U;
    sPlatformMoveStates[slot->state_id](obj);
    obj->state_depth -= 1;

    if (work->side_hitbox_a->hit_state != 0U) {
        s16 dir_sign = sRandomSigns[CoreObj_Leaf_0102(2)];
        gWorkMem_0468 = (s16)((dir_sign << 13) + 0x4000);
        gWorkMem_0469 = work->side_hitbox_a->damage;
        kFloatConst_0277 = (f32)((f64)work->speed * 3.0);
        kFloatConst_0278 = (f32)((f64)work->speed * 0.8);
        work->side_hitbox_a->hit_state = 0U;
    }

    if (work->side_hitbox_b->hit_state != 0U) {
        s16 dir_sign = sRandomSigns[CoreObj_Leaf_0102(2)];
        gWorkMem_0468 = (s16)(dir_sign << 13);
        gWorkMem_0469 = work->side_hitbox_a->damage;
        kFloatConst_0277 = (f32)((f64)work->speed * 3.0);
        kFloatConst_0278 = (f32)((f64)work->speed * 0.8);
        work->side_hitbox_b->hit_state = 0U;
    }

    if (work->move_phase != 3U) {
        StageChandelierHall_Leaf_0013(obj);
    }

    if (Archive_Step_0220(work->sound_handle) != 0) {
        Archive_Step_0218(work->sound_handle, &fig->pos);
    }

    work->top_fire_hitbox->active_flags ^= 0x100U;

    if (((u32)gWorkMem_0450 % 12U) == 0U) {
        Vec3f spawn_pos;
        u16 rand_x = (u16)CoreObj_Leaf_0102(10000);
        s16 sign_x = sRandomSigns[CoreObj_Leaf_0102(2)];
        u16 rand_z;
        s16 sign_z;
        void *sprite;

        spawn_pos.x = (f32)(((f64)sign_x * ((f64)rand_x * 0.0001 * 4.0)) + (f64)fig->pos.x);
        spawn_pos.y = (f32)((f64)fig->pos.y + 20.0);

        rand_z = (u16)CoreObj_Leaf_0102(10000);
        sign_z = sRandomSigns[CoreObj_Leaf_0102(2)];
        spawn_pos.z = (f32)(((f64)sign_z * ((f64)rand_z * 0.0001 * 10.0)) + (f64)fig->pos.z);

        sprite = UiSprite_Step_0114(0, 0x12, 0x12, &spawn_pos, NULL, 0x20000000);
        if (sprite != NULL) {
            spawn_pos.x = 0.16f;
            spawn_pos.y = 0.16f;
            spawn_pos.z = 0.16f;
            UiSprite_Math_0138(sprite, &spawn_pos, 0x8000);
            UiSprite_Step_0150(sprite, 0xC);
        }
    }

    return NULL;
}

void StageChandelierHall_Math_0010(void *node) {
    FirePlatformObj *obj = node;
    FirePlatformWork *work = obj->work;
    ChandelierFigure *fig = obj->figure;
    u16 next_timer = (u16)((u32)(u16)(work->wait_timer + 1U) % 90U);

    work->move_phase = 3U;
    work->wait_timer = next_timer;
    if (next_timer == 0U) {
        work->target_pos = sPlatformPosB;
        work->direction = 1U;
        if (Archive_Step_0220(work->sound_handle) == 0) {
            work->sound_handle = Archive_Step_0209(0x037BU, &fig->pos);
            if (Archive_Step_0220(work->sound_handle) != 0) {
                Archive_Math_0214(work->sound_handle, 10.0f, 200.0f);
                Archive_Math_0215(work->sound_handle, 6.0f, 0.0f);
                Archive_Step_0213(work->sound_handle, 1);
            }
        }
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void StageChandelierHall_Math_0011(void *node) {
    FirePlatformObj *obj = node;
    FirePlatformWork *work = obj->work;
    ChandelierFigure *fig = obj->figure;
    u16 next_timer = (u16)((u32)(u16)(work->wait_timer + 1U) % 90U);

    work->move_phase = 3U;
    work->wait_timer = next_timer;
    if (next_timer == 0U) {
        work->target_pos = sPlatformPosA;
        work->direction = 0U;
        if (Archive_Step_0220(work->sound_handle) == 0) {
            work->sound_handle = Archive_Step_0209(0x037BU, &fig->pos);
            if (Archive_Step_0220(work->sound_handle) != 0) {
                Archive_Math_0214(work->sound_handle, 10.0f, 200.0f);
                Archive_Math_0215(work->sound_handle, 6.0f, 0.0f);
                Archive_Step_0213(work->sound_handle, 1);
            }
        }
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void StageChandelierHall_Math_0012(void *node) {
    FirePlatformObj *obj = node;
    FirePlatformWork *work = obj->work;
    ChandelierFigure *fig = obj->figure;
    f32 dx = work->target_pos.x - fig->pos.x;
    f32 dy = work->target_pos.y - fig->pos.y;
    f32 dz = work->target_pos.z - fig->pos.z;
    f32 dist = __osSdkHelper_118((dz * dz) + ((dx * dx) + (dy * dy)));
    f32 step_speed;

    if (dist < 48.0f) {
        work->move_phase = 0U;
        work->speed -= 0.04f;
    } else if (work->speed < 2.0f) {
        work->move_phase = 1U;
        work->speed += 0.01f;
    } else {
        work->speed = 2.0f;
        work->move_phase = 2U;
    }

    step_speed = work->speed;
    fig->pos.x += (dx / dist) * step_speed;
    fig->pos.y += (dy / dist) * step_speed;
    fig->pos.z += (dz / dist) * step_speed;

    if (0.8 <= (f64)work->speed) {
        if (work->direction == 1U) {
            work->side_hitbox_a->active_flags |= 0x100U;
        } else {
            work->side_hitbox_b->active_flags |= 0x100U;
        }
    } else if (work->direction == 1U) {
        work->side_hitbox_a->active_flags &= (u16)(~0x100U);
    } else {
        work->side_hitbox_b->active_flags &= (u16)(~0x100U);
    }

    if (dist < step_speed) {
        fig->pos = work->target_pos;
        work->speed = 0.0f;
        work->side_hitbox_a->active_flags &= (u16)(~0x100U);
        work->side_hitbox_b->active_flags &= (u16)(~0x100U);
        if (Archive_Step_0220(work->sound_handle) != 0) {
            Archive_Step_0211(work->sound_handle);
            work->sound_handle = 0;
        }
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void StageChandelierHall_Leaf_0013(void *node) {
    FirePlatformObj *obj = node;
    ChandelierFigure *fig = obj->figure;
    u16 spark_chance = 12U;

    if (obj->work->move_phase == 0U) {
        spark_chance = (u16)(u32)(12.0 * 0.1);
    }

    if (CoreObj_Leaf_0102(spark_chance) == 0) {
        Vec3f spawn_pos;
        u16 rand_x = (u16)CoreObj_Leaf_0102(10000);
        s16 sign_x = sRandomSigns[CoreObj_Leaf_0102(2)];
        void *sprite;

        spawn_pos.x = (f32)(((f64)sign_x * ((f64)rand_x * 0.0001 * 4.0)) + (f64)fig->pos.x);
        spawn_pos.y = (f32)((f64)fig->pos.y - 3.0);
        spawn_pos.z = (f32)((f64)fig->pos.z + 5.0);

        sprite = UiSprite_Step_0114(0, 0x1B, 0x1B, &spawn_pos, NULL, 0x20000000);
        if (sprite != NULL) {
            spawn_pos.x = 0.06f;
            spawn_pos.y = 0.10f;
            spawn_pos.z = 0.06f;
            UiSprite_Math_0138(sprite, &spawn_pos, 0x8000);
            UiSprite_Step_0150(sprite, 1);
            UiSprite_Step_0144(sprite, 0xFF8040FFU, 0x800);
        }
    }

    if (CoreObj_Leaf_0102(spark_chance) == 0) {
        Vec3f spawn_pos;
        u16 rand_x = (u16)CoreObj_Leaf_0102(10000);
        s16 sign_x = sRandomSigns[CoreObj_Leaf_0102(2)];
        void *sprite;

        spawn_pos.x = (f32)(((f64)sign_x * ((f64)rand_x * 0.0001 * 4.0)) + (f64)fig->pos.x);
        spawn_pos.y = (f32)((f64)fig->pos.y - 3.0);
        spawn_pos.z = (f32)((f64)fig->pos.z - 5.0);

        sprite = UiSprite_Step_0114(0, 0x1B, 0x1B, &spawn_pos, NULL, 0x20000000);
        if (sprite != NULL) {
            spawn_pos.x = 0.06f;
            spawn_pos.y = 0.10f;
            spawn_pos.z = 0.06f;
            UiSprite_Math_0138(sprite, &spawn_pos, 0x8000);
            UiSprite_Step_0150(sprite, 1);
            UiSprite_Step_0144(sprite, 0xFF8040FFU, 0x800);
        }
    }
}

s32 StageChandelierHall_Step_0014(void *node, void *col_ctx) {
    FirePlatformObj *obj = node;

    WorldGen_Leaf_0157(obj->figure, col_ctx, &obj->work->collision_sync);
    return 0;
}

void StageChandelierHall_Step_0015(void *node) {
    FirePlatformObj *obj = node;
    FirePlatformWork *work = obj->work;

    WorldGen_Leaf_0125(obj);

    if (Archive_Step_0220(work->sound_handle) != 0) {
        Archive_Step_0211(work->sound_handle);
        work->sound_handle = 0;
    }

    if (work->hitbox_group != NULL) {
        Flags_SetHighBit16(work->hitbox_group);
        work->hitbox_group = NULL;
    }

    if (work->flame_sprite_group != NULL) {
        UiSprite_Step_0154(work->flame_sprite_group);
        work->flame_sprite_group = NULL;
    }

    work->prev_destroy_cb(obj);
}

s32 StageChandelierHall_Leaf_0016(void *node) {
    FirePlatformObj *obj = node;
    FirePlatformWork *work = obj->work;
    s32 damage = 0;
    ChandelierHitboxGroup *group;
    ChandelierHitbox *box;

    if ((gWorkMem_0432 & 0x10) != 0) {
        damage = GfxVfx_Leaf_0060(10.0f);
    } else if ((gWorkMem_0432 & 0x20) != 0) {
        damage = GfxVfx_Leaf_0060(20.0f);
    } else if ((gWorkMem_0432 & 0x40) != 0) {
        damage = GfxVfx_Leaf_0060(40.0f);
    }

    group = GfxVfx_Step_0008(obj->figure);
    if (group == NULL) {
        return 0;
    }

    work->hitbox_group = group;
    group->attr_flags = (u16)((group->attr_flags & 0xF9FFU) | 0x0400U);
    group->attr_flags = (u16)((group->attr_flags & 0xFFFCU) | 0x0003U);

    box = GfxVfx_Step_0010(obj->figure, 1);
    if (box == NULL) {
        if (work->hitbox_group != NULL) {
            Flags_SetHighBit16(work->hitbox_group);
            work->hitbox_group = NULL;
        }
        return 0;
    }

    work->side_hitbox_a = box;
    GfxVfx_Leaf_0014(group, box, 9);
    box->shape_flags = 0x2000U;
    box->rot.x = 0;
    box->rot.y = 0;
    box->rot.z = 0x4000;
    box->damage = (s16)damage;
    box->offset.x = 80.0f;
    box->offset.y = 30.0f;
    box->offset.z = -90.0f;
    box->height = 160.0f;
    box->radius = 60.0f;

    box = GfxVfx_Step_0010(obj->figure, 1);
    if (box == NULL) {
        if (work->hitbox_group != NULL) {
            Flags_SetHighBit16(work->hitbox_group);
            work->hitbox_group = NULL;
        }
        return 0;
    }

    work->side_hitbox_b = box;
    GfxVfx_Leaf_0014(group, box, 9);
    box->shape_flags = 0x2000U;
    box->rot.x = 0;
    box->rot.y = 0;
    box->rot.z = 0x4000;
    box->damage = (s16)damage;
    box->offset.x = 80.0f;
    box->offset.y = 30.0f;
    box->offset.z = 90.0f;
    box->height = 160.0f;
    box->radius = 60.0f;

    box = GfxVfx_Step_0010(obj->figure, 1);
    if (box == NULL) {
        if (work->hitbox_group != NULL) {
            Flags_SetHighBit16(work->hitbox_group);
            work->hitbox_group = NULL;
        }
        return 0;
    }

    work->top_fire_hitbox = box;
    GfxVfx_Leaf_0014(group, box, 1);
    box->shape_flags = 0xC004U;
    box->rot.x = 0x4000;
    box->rot.y = 0;
    box->rot.z = 0;
    box->damage = (s16)damage;
    box->offset.y = 140.0f;
    box->offset.z = -130.0f;
    box->height = 260.0f;
    box->offset.x = 0.0f;
    box->radius = 80.0f;
    return 1;
}

void StageChandelierHall_Step_0017(void *node) {
    ChandelierPlacement *placement = node;

    if (((gWorkMem_0432 & 0x30) != 0) && (UiMenu_Leaf_0059(8) < 6)) {
        placement->variant_id = 8U;
        return;
    }

    if (UiMenu_Leaf_0059(7) < 6) {
        placement->variant_id = 7U;
        return;
    }

    if (UiMenu_Leaf_0059(2) < 0x47) {
        placement->variant_id = 3U;
        return;
    }

    if (gGameState.state_field_2B62 < 2) {
        placement->variant_id = 0x0CU;
        return;
    }

    if (gGameState.state_field_2B66 >= 2) {
        return;
    }

    /* Select subweapon drop variant for states 0..4 */
    switch ((u16)gGameState.state_field_287E) {
        case CHANDELIER_DROP_SLOT_0:
            placement->variant_id = 0x10U;
            break;
        case CHANDELIER_DROP_SLOT_1:
            placement->variant_id = 0x0DU;
            break;
        case CHANDELIER_DROP_SLOT_2:
            placement->variant_id = 0x0EU;
            break;
        case CHANDELIER_DROP_SLOT_3:
            placement->variant_id = 0x0FU;
            break;
        case CHANDELIER_DROP_SLOT_4:
        default:
            break;
    }
}
