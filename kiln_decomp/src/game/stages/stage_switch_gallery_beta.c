/* Switch gallery beta stage objects: falling blocks, static blocks,
 * crumbling steps, dust particle updates, and state-machine dispatchers. */

#include "game_api.h"
#include "stages/stage_switch_gallery_beta.h"

static void *sFallingBlockRegistry[16];

static const StageGalleryOverlaySpec sFallingBlockOverlaySpecs[6] = {
    { GALLERY_SEG06_FALLING_OVERLAY, 6, 6 },
    { GALLERY_SEG06_FALLING_OVERLAY, 7, 7 },
    { GALLERY_SEG06_FALLING_OVERLAY, 11, 11 },
    { GALLERY_SEG06_FALLING_OVERLAY, 10, 10 },
    { GALLERY_SEG06_FALLING_OVERLAY, 3, 3 },
    { GALLERY_SEG06_FALLING_OVERLAY, 5, 5 },
};

static const StageGalleryOverlaySpec sStaticBlockOverlaySpecs[8] = {
    { GALLERY_SEG06_STATIC_OVERLAY, 9, 9 },
    { GALLERY_SEG06_STATIC_OVERLAY, 0, 0 },
    { GALLERY_SEG06_STATIC_OVERLAY, 1, 1 },
    { GALLERY_SEG06_STATIC_OVERLAY, 2, 2 },
    { GALLERY_SEG06_STATIC_OVERLAY, 4, 4 },
    { GALLERY_SEG06_STATIC_OVERLAY, 8, 8 },
    { GALLERY_SEG06_STATIC_OVERLAY, 12, 12 },
    { GALLERY_SEG06_STATIC_OVERLAY, 12, 12 },
};

static s32 Gallery_FloatToBits(f32 value) {
    s32 bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static void Gallery_ApplyStageColors(StageGalleryFigure *fig) {
    memcpy(&fig->prim_color, &gGameState.state_field_2B0C, sizeof(fig->prim_color));
    memcpy(&fig->env_color, &gGameState.state_field_007C, sizeof(fig->env_color));
}

static void Gallery_ConfigureRumbleSound(s32 sound_handle) {
    if (Archive_Step_0220(sound_handle) != 0) {
        Archive_Math_0214(sound_handle, Gallery_FloatToBits(20.0f), Gallery_FloatToBits(500.0f));
        Archive_Math_0215(sound_handle, Gallery_FloatToBits(3.0f), 0);
    }
}

static void Gallery_StopRumbleSound(StageGalleryFallData *data) {
    if (Archive_Step_0220(data->sound_handle) != 0) {
        Archive_Step_0211(data->sound_handle);
        data->sound_handle = 0;
        Archive_Math_0175(GALLERY_SFX_BLOCK_RUMBLE, 0, 0);
    }
}

void StageSwitchGallery_Math_0053(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    StageGalleryFallWork *work = actor->work;
    StageGalleryFigure *fig = actor->figure;
    StageGallerySpawnInfo *spawn_info = actor->spawn_info;
    StageGalleryFallData *data = &work->data;

    if ((WorldGen_Leaf_0134(1) != 0) && (data->fast_drop_started == 0)) {
        f64 fps = (f64)kFloatConst_0276;
        if ((gGameState.state_field_2858 & GALLERY_GAME_FLAG_HARD_MODE) != 0) {
            data->fall_timer = (s32)((fps * 4.0) - (0.5 * fps));
        } else {
            data->fall_timer = (s32)((fps * 10.0) - (0.5 * fps));
        }
        data->fast_drop_started = 1;
        data->fast_drop_active = 1;
        data->triggered = 0;
    }

    if (((data->triggered != 0) && (spawn_info->variant_id != 6)) || (data->fast_drop_active != 0)) {
        s32 next_timer = data->fall_timer + 1;
        f64 fps = (f64)kFloatConst_0276;
        f64 timer_d = (f64)next_timer;
        s32 hard_mode = (gGameState.state_field_2858 & GALLERY_GAME_FLAG_HARD_MODE) != 0;

        data->fall_timer = next_timer;
        if ((((10.0 * fps) < timer_d) && !hard_mode) || (((4.0 * fps) < timer_d) && hard_mode)) {
            u16 shake_angle;

            if (data->fast_drop_active != 0) {
                fig->pos.y = (f32)((f64)fig->pos.y - 5.0);
            } else {
                fig->pos.y = (f32)((f64)fig->pos.y - 0.5);
            }

            if (data->sound_started == 0) {
                s32 handle = Archive_Step_0209(GALLERY_SFX_BLOCK_RUMBLE, &fig->pos);
                data->sound_handle = handle;
                Gallery_ConfigureRumbleSound(handle);
                data->sound_started = (u8)(data->sound_started + 1);
            } else if (Archive_Step_0220(data->sound_handle) != 0) {
                Archive_Step_0218(data->sound_handle, &fig->pos);
            }

            shake_angle = (u16)((data->fall_timer << 14) & 0xFFFF);
            fig->pos.x = (f32)((f64)fig->pos.x + (((f64)((f32)sins(shake_angle) / 32768.0f)) * 0.5));
            shake_angle = (u16)((data->fall_timer << 14) & 0xFFFF);
            fig->pos.z = (f32)((f64)fig->pos.z + (((f64)((f32)sins(shake_angle) / 32768.0f)) * 0.5));

            if (((data->fall_timer % 10) == 0) && (data->fast_drop_active == 0)) {
                s32 dust_idx = 0;
                do {
                    Vec3f dust_pos;
                    void *sprite;

                    dust_pos.x = (f32)((((f64)((s32)CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001) * 10.0) + (f64)fig->pos.x);
                    if (dust_idx == 0) {
                        dust_pos.y = (f32)((f64)fig->pos.y + 240.0);
                    } else {
                        f32 rnd_y = (f32)(u32)CoreObj_Leaf_0102(0x2710);
                        dust_pos.y = (f32)((((f64)fig->pos.y + 200.0) - (((f64)rnd_y * 0.0001) * 50.0)) - 10.0);
                    }
                    dust_pos.z = (f32)((((f64)((s32)CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001) * 10.0) + (f64)fig->pos.z);

                    sprite = UiSprite_Step_0113(GALLERY_DUST_SPRITE_ID, GALLERY_DUST_SPRITE_ID, &dust_pos, GALLERY_DUST_SPAWN_FLAGS);
                    if (sprite != NULL) {
                        f32 rnd_scale = (f32)(u32)CoreObj_Leaf_0102(0x2710);
                        f32 scale_val = (f32)((((f64)rnd_scale * 0.0001) * 0.2) + 0.05);
                        Vec3f dust_scale;

                        dust_scale.x = scale_val;
                        dust_scale.y = scale_val;
                        dust_scale.z = scale_val;
                        UiSprite_Math_0138(sprite, &dust_scale, GALLERY_DUST_SCALE_SET_FLAG);
                        UiSprite_Step_0144(sprite, GALLERY_DUST_COLOR_RGBA, GALLERY_DUST_COLOR_FLAG);
                        UiSprite_Step_0152(sprite, StageSwitchGallery_Leaf_0022);
                    }
                    dust_idx += 1;
                } while (dust_idx != 1);
            }
        }
    }

    WorldGen_Leaf_0159(fig, &data->motion_delta);
    if ((f64)fig->pos.y < -250.0) {
        WorldGen_Leaf_0036(actor, fig);
        fig->pos.y = (f32)((f64)fig->pos.y - 300.0);
        data->rise_trigger = 0;
        data->fall_timer = 0;
        data->fast_drop_active = 0;
        data->fast_drop_started = 0;
        data->triggered = 0;
        WorldGen_Leaf_0125(actor);
        Gallery_StopRumbleSound(data);
        fig->flags = (s16)(fig->flags | (s16)CVL_FLAG_HIGH_BIT16);
        CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, 2);
    }
}

s32 StageSwitchGallery_Leaf_0054(void *actor_ptr, void *hit_source) {
    StageGalleryActor *actor = actor_ptr;
    StageGalleryFallWork *work = actor->work;
    void *player_marker = &gWorkMem_0115;

    if (hit_source == player_marker) {
        work->data.triggered = 1;
    }
    return WorldGen_Leaf_0157(actor->figure, hit_source, &work->data.motion_delta);
}

s32 StageSwitchGallery_Step_0055(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    StageGalleryFallWork *work = actor->work;

    actor->flags = (u16)(actor->flags & GALLERY_ACTOR_CLEAR_MASK);
    WorldGen_Leaf_0125(actor);
    return work->data.prev_destroy_fn(actor);
}

void *StageSwitchGallery_Leaf_0056(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    StageGalleryFigure *fig = actor->figure;
    s16 depth;
    StageSwitchGalleryStageGalleryStateSlot *slot;

    if ((fig != NULL) && (WorldGen_Step_0034(actor, &fig->pos) != 0)) {
        actor->destroy_fn(actor);
        return NULL;
    }

    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    slot = &actor->state_slots[depth];
    slot->step_count = (u8)(slot->step_count + 1);

    switch (slot->state_id) {
        case GALLERY_FALL_STATE_ALLOC:
            StageSwitchGallery_Leaf_0057(actor);
            break;
        case GALLERY_FALL_STATE_INIT:
            StageSwitchGallery_Math_0058(actor);
            break;
        case GALLERY_FALL_STATE_WAIT_RISE:
            StageSwitchGallery_Step_0059(actor);
            break;
        case GALLERY_FALL_STATE_RISE:
            StageSwitchGallery_Math_0060(actor);
            break;
        case GALLERY_FALL_STATE_ACTIVE_FALL:
            StageSwitchGallery_Math_0061(actor);
            break;
        default:
            break;
    }

    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void StageSwitchGallery_Leaf_0057(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;

    if (CoreObj_Step_0067(actor, 0, 0x30, 0) == 0) {
        actor->destroy_fn(actor);
        return;
    }
    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
}

s32 StageSwitchGallery_Math_0058(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    StageGalleryFallWork *work = actor->work;
    StageGallerySpawnInfo *spawn_info = actor->spawn_info;
    StageGalleryFigure *fig;
    StageGalleryFigure *overlay_fig;
    StageGalleryOverlaySpec spec;
    void *collider;
    void *dlist_handle = NULL;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->figure = fig;
    sFallingBlockRegistry[spawn_info->variant_id] = actor;

    WorldGen_Leaf_0036(actor, fig);
    fig->pos.y -= 200.0f;
    fig->dlist_addr = CVL_SEG06_OFF_02B568;
    fig->render_flags = (u16)(fig->render_flags | GALLERY_FIG_RENDER_FLAGS);
    fig->flags = (s16)(fig->flags | (s16)CVL_FLAG_HIGH_BIT16);
    fig->asset_base = gGameState.state_field_2B14;
    Gallery_ApplyStageColors(fig);

    actor->flags = (u16)(actor->flags | GALLERY_ACTOR_ACTIVE_FLAGS);
    memcpy(&dlist_handle, &fig->dlist_addr, sizeof(fig->dlist_addr));
    collider = WorldGen_Step_0104(dlist_handle, fig->asset_base, 1);
    fig->collider = collider;
    actor->collider = collider;
    actor->hit_cb = StageSwitchGallery_Leaf_0062;
    work->data.prev_destroy_fn = actor->destroy_fn;
    actor->destroy_fn = StageSwitchGallery_Step_0063;

    overlay_fig = CoreObj_Math_0132(1, fig);
    overlay_fig->render_flags = (u16)(overlay_fig->render_flags | GALLERY_FIG_RENDER_FLAGS);
    overlay_fig->asset_base = gGameState.state_field_2B14;
    Gallery_ApplyStageColors(overlay_fig);

    spec = sFallingBlockOverlaySpecs[spawn_info->variant_id];
    if (spec.tex_param_a != GALLERY_TEX_VARIANT_NONE) {
        u32 flagged_dlist = spec.dlist_addr | GALLERY_DLIST_ALT_TEX_FLAG;
        void *flagged_handle = NULL;
        overlay_fig->dlist_addr = flagged_dlist;
        overlay_fig->tex_param_a = spec.tex_param_a;
        overlay_fig->tex_param_b = spec.tex_param_b;
        memcpy(&flagged_handle, &flagged_dlist, sizeof(flagged_dlist));
        WorldGen_Leaf_0139(flagged_handle, overlay_fig->asset_base);
    } else {
        overlay_fig->dlist_addr = spec.dlist_addr;
    }

    work->data.dust_enabled = 0;
    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    return WorldGen_Leaf_0039(actor);
}

void StageSwitchGallery_Step_0059(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    StageGalleryFallWork *work = actor->work;
    StageGalleryFigure *fig = actor->figure;
    StageGalleryFallData *data = &work->data;

    WorldGen_Leaf_0159(fig, &data->motion_delta);
    if (data->rise_trigger != 0) {
        s32 handle;

        WorldGen_Step_0123(actor);
        fig->flags = (s16)(fig->flags & GALLERY_FIG_HIDDEN_MASK);
        handle = Archive_Step_0209(GALLERY_SFX_BLOCK_RUMBLE, &fig->pos);
        data->sound_handle = handle;
        Gallery_ConfigureRumbleSound(handle);
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }
}

void StageSwitchGallery_Math_0060(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    StageGalleryFallWork *work = actor->work;
    StageGallerySpawnInfo *spawn_info = actor->spawn_info;
    StageGalleryFigure *fig = actor->figure;
    StageGalleryFallData *data = &work->data;

    StageSwitchGallery_Leaf_0094(actor);
    WorldGen_Leaf_0159(fig, &data->motion_delta);

    if (spawn_info->origin.y < fig->pos.y) {
        data->fall_timer = 0;
        fig->pos.y = spawn_info->origin.y;
        fig->pos.x = spawn_info->origin.x;
        fig->pos.z = spawn_info->origin.z;
        Gallery_StopRumbleSound(data);
        StageSwitchGallery_Leaf_0096(actor);
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }

    if (Archive_Step_0220(data->sound_handle) != 0) {
        Archive_Step_0218(data->sound_handle, &fig->pos);
    }
}

void StageSwitchGallery_Math_0061(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    StageGalleryFallWork *work = actor->work;
    StageGalleryFigure *fig = actor->figure;
    StageGalleryFallData *data = &work->data;

    if ((WorldGen_Leaf_0134(1) != 0) && (data->fast_drop_started == 0)) {
        data->fast_drop_started = 1;
        data->fast_drop_active = 1;
        data->triggered = 0;
    }

    if ((data->triggered != 0) || (data->fast_drop_active != 0)) {
        s32 next_timer = data->fall_timer + 1;
        data->fall_timer = next_timer;

        if ((0.5 * (f64)kFloatConst_0276) < (f64)next_timer) {
            u16 shake_angle;

            fig->pos.y = (f32)((f64)fig->pos.y - 5.0);
            shake_angle = (u16)((data->fall_timer << 14) & 0xFFFF);
            fig->pos.x = (f32)((f64)fig->pos.x + (((f64)((f32)sins(shake_angle) / 32768.0f)) * 0.5));
            shake_angle = (u16)((data->fall_timer << 14) & 0xFFFF);
            fig->pos.z = (f32)((f64)fig->pos.z + (((f64)((f32)sins(shake_angle) / 32768.0f)) * 0.5));

            if (data->sound_started == 0) {
                s32 handle = Archive_Step_0209(GALLERY_SFX_BLOCK_RUMBLE, &fig->pos);
                data->sound_handle = handle;
                Gallery_ConfigureRumbleSound(handle);
                data->sound_started = (u8)(data->sound_started + 1);
            } else if (Archive_Step_0220(data->sound_handle) != 0) {
                Archive_Step_0218(data->sound_handle, &fig->pos);
            }

            if ((data->dust_enabled != 0) && ((data->fall_timer % 10) == 0)) {
                s32 dust_idx = 0;
                do {
                    Vec3f dust_pos;
                    void *sprite;

                    dust_pos.x = (f32)((((f64)((s32)CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001) * 100.0) + (f64)fig->pos.x);
                    if (dust_idx == 0) {
                        dust_pos.y = (f32)((f64)fig->pos.y + 240.0);
                    } else {
                        f32 rnd_y = (f32)(u32)CoreObj_Leaf_0102(0x2710);
                        dust_pos.y = (f32)((((f64)fig->pos.y + 200.0) - (((f64)rnd_y * 0.0001) * 50.0)) - 10.0);
                    }
                    dust_pos.z = (f32)((((f64)((s32)CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001) * 100.0) + (f64)fig->pos.z);

                    sprite = UiSprite_Step_0113(GALLERY_DUST_SPRITE_ID, GALLERY_DUST_SPRITE_ID, &dust_pos, GALLERY_DUST_SPAWN_FLAGS);
                    if (sprite != NULL) {
                        f32 rnd_scale = (f32)(u32)CoreObj_Leaf_0102(0x2710);
                        f32 scale_val = (f32)((((f64)rnd_scale * 0.0001) * 0.2) + 0.05);
                        Vec3f dust_scale;

                        dust_scale.x = scale_val;
                        dust_scale.y = scale_val;
                        dust_scale.z = scale_val;
                        UiSprite_Math_0138(sprite, &dust_scale, GALLERY_DUST_SCALE_SET_FLAG);
                        UiSprite_Step_0144(sprite, GALLERY_DUST_COLOR_RGBA, GALLERY_DUST_COLOR_FLAG);
                        UiSprite_Step_0152(sprite, StageSwitchGallery_Leaf_0022);
                    }
                    dust_idx += 1;
                } while (dust_idx != 1);
            }
        }
    }

    WorldGen_Leaf_0159(fig, &data->motion_delta);
    if ((f64)fig->pos.y < -250.0) {
        WorldGen_Leaf_0036(actor, fig);
        fig->pos.y = (f32)((f64)fig->pos.y - 300.0);
        data->rise_trigger = 0;
        data->fall_timer = 0;
        data->fast_drop_active = 0;
        data->triggered = 0;
        fig->flags = (s16)(fig->flags | (s16)CVL_FLAG_HIGH_BIT16);
        WorldGen_Leaf_0125(actor);
        Gallery_StopRumbleSound(data);
        CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, 2);
    }
}

s32 StageSwitchGallery_Leaf_0062(void *actor_ptr, void *hit_source) {
    StageGalleryActor *actor = actor_ptr;
    StageGalleryFallWork *work = actor->work;
    void *player_marker = &gWorkMem_0115;

    if (hit_source == player_marker) {
        work->data.triggered = 1;
    }
    return WorldGen_Leaf_0157(actor->figure, hit_source, &work->data.motion_delta);
}

s32 StageSwitchGallery_Step_0063(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    StageGalleryFallWork *work = actor->work;

    actor->flags = (u16)(actor->flags & GALLERY_ACTOR_CLEAR_MASK);
    WorldGen_Leaf_0125(actor);
    return work->data.prev_destroy_fn(actor);
}

void *StageSwitchGallery_Leaf_0064(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    s16 depth = (s16)(actor->state_depth + 1);
    StageSwitchGalleryStageGalleryStateSlot *slot = &actor->state_slots[depth];

    actor->state_depth = depth;
    slot->step_count = (u8)(slot->step_count + 1);

    switch (slot->state_id) {
        case GALLERY_STATIC_STATE_ALLOC:
            StageSwitchGallery_Leaf_0065(actor);
            break;
        case GALLERY_STATIC_STATE_INIT:
            StageSwitchGallery_Step_0066(actor);
            break;
        case GALLERY_STATIC_STATE_IDLE:
            StageSwitchGallery_Leaf_0067(actor);
            break;
        default:
            break;
    }

    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void StageSwitchGallery_Leaf_0065(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;

    if (CoreObj_Step_0067(actor, 0, 0x0C, 0) == 0) {
        actor->destroy_fn(actor);
        return;
    }
    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
}

s32 StageSwitchGallery_Step_0066(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    StageGalleryStaticWork *work = actor->work;
    StageGallerySpawnInfo *spawn_info = actor->spawn_info;
    StageGalleryFigure *fig;
    StageGalleryFigure *overlay_fig;
    StageGalleryOverlaySpec spec;
    void *collider;
    void *dlist_handle = NULL;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->figure = fig;
    WorldGen_Leaf_0036(actor, fig);

    fig->dlist_addr = CVL_SEG06_OFF_025670;
    fig->render_flags = (u16)(fig->render_flags | GALLERY_FIG_RENDER_FLAGS);
    fig->asset_base = gGameState.state_field_2B14;
    Gallery_ApplyStageColors(fig);

    actor->flags = (u16)(actor->flags | GALLERY_ACTOR_ACTIVE_FLAGS);
    memcpy(&dlist_handle, &fig->dlist_addr, sizeof(fig->dlist_addr));
    collider = WorldGen_Step_0104(dlist_handle, fig->asset_base, 1);
    fig->collider = collider;
    actor->collider = collider;
    WorldGen_Step_0123(actor);

    work->prev_destroy_fn = actor->destroy_fn;
    actor->destroy_fn = StageSwitchGallery_Step_0068;

    overlay_fig = CoreObj_Math_0132(1, fig);
    overlay_fig->render_flags = (u16)(overlay_fig->render_flags | GALLERY_FIG_RENDER_FLAGS);
    overlay_fig->asset_base = gGameState.state_field_2B14;
    Gallery_ApplyStageColors(overlay_fig);

    spec = sStaticBlockOverlaySpecs[spawn_info->variant_id];
    if (spec.tex_param_a != GALLERY_TEX_VARIANT_NONE) {
        u32 flagged_dlist = spec.dlist_addr | GALLERY_DLIST_ALT_TEX_FLAG;
        void *flagged_handle = NULL;
        overlay_fig->dlist_addr = flagged_dlist;
        overlay_fig->tex_param_a = spec.tex_param_a;
        overlay_fig->tex_param_b = spec.tex_param_b;
        memcpy(&flagged_handle, &flagged_dlist, sizeof(flagged_dlist));
        WorldGen_Leaf_0139(flagged_handle, overlay_fig->asset_base);
    } else {
        overlay_fig->dlist_addr = spec.dlist_addr;
    }

    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    return WorldGen_Leaf_0039(actor);
}

void StageSwitchGallery_Leaf_0067(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    StageGalleryFigure *fig = actor->figure;

    if ((fig != NULL) && (WorldGen_Step_0034(actor, &fig->pos) != 0)) {
        actor->destroy_fn(actor);
    }
}

s32 StageSwitchGallery_Step_0068(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    StageGalleryStaticWork *work = actor->work;

    WorldGen_Leaf_0125(actor);
    return work->prev_destroy_fn(actor);
}

void *StageSwitchGallery_Leaf_0069(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    s16 depth = (s16)(actor->state_depth + 1);
    StageSwitchGalleryStageGalleryStateSlot *slot = &actor->state_slots[depth];

    actor->state_depth = depth;
    slot->step_count = (u8)(slot->step_count + 1);

    switch (slot->state_id) {
        case GALLERY_STEP_STATE_ALLOC:
            StageSwitchGallery_Leaf_0070(actor);
            break;
        case GALLERY_STEP_STATE_INIT:
            StageSwitchGallery_Step_0071(actor);
            break;
        case GALLERY_STEP_STATE_ACTIVE:
            StageSwitchGallery_Step_0072(actor);
            break;
        default:
            break;
    }

    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void StageSwitchGallery_Leaf_0070(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;

    if (CoreObj_Step_0067(actor, 0, 0x2C, 0) == 0) {
        actor->destroy_fn(actor);
        return;
    }
    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
}

s32 StageSwitchGallery_Step_0071(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    StageGallerySpawnInfo *spawn_info = actor->spawn_info;
    StageGalleryStepWork *work = actor->work;
    StageGalleryFigure *fig;
    void *collider;
    void *dlist_handle = NULL;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->figure = fig;
    WorldGen_Leaf_0036(actor, fig);

    fig->asset_base = gWorkMem_0473;
    fig->palette_phys_addr = osVirtualToPhysical(&gStaticData_1414);
    if (spawn_info->variant_id < 8) {
        fig->dlist_addr = CVL_SEG06_OFF_0271D0;
    } else {
        fig->dlist_addr = CVL_SEG06_OFF_027460;
    }
    fig->render_flags = (u16)(fig->render_flags | GALLERY_FIG_RENDER_FLAGS);
    Gallery_ApplyStageColors(fig);

    actor->flags = (u16)(actor->flags | GALLERY_ACTOR_ACTIVE_FLAGS);
    memcpy(&dlist_handle, &fig->dlist_addr, sizeof(fig->dlist_addr));
    collider = WorldGen_Step_0104(dlist_handle, fig->asset_base, 1);
    fig->collider = collider;
    actor->collider = collider;
    actor->hit_cb = StageSwitchGallery_Leaf_0076;
    WorldGen_Step_0123(actor);

    work->data.prev_destroy_fn = actor->destroy_fn;
    actor->destroy_fn = StageSwitchGallery_Step_0075;
    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    return WorldGen_Leaf_0039(actor);
}

void *StageSwitchGallery_Step_0072(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    StageGalleryFigure *fig = actor->figure;
    StageGalleryStepWork *work = actor->work;
    s16 depth;
    StageSwitchGalleryStageGalleryStateSlot *slot;

    if (WorldGen_Step_0034(actor, &fig->pos) != 0) {
        actor->destroy_fn(actor);
        return NULL;
    }

    WorldGen_Leaf_0159(fig, &work->data.motion_delta);
    StageSwitchGallery_Step_0095(fig);

    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    slot = &actor->state_slots[depth];
    slot->step_count = (u8)(slot->step_count + 1);

    switch (slot->state_id) {
        case GALLERY_STEP_SUB_WAIT_CRUMBLE:
            StageSwitchGallery_Leaf_0073(actor);
            break;
        case GALLERY_STEP_SUB_FALL_FADE:
            StageSwitchGallery_Leaf_0074(actor);
            break;
        default:
            break;
    }

    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

s32 StageSwitchGallery_Leaf_0073(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    StageGallerySpawnInfo *spawn_info = actor->spawn_info;
    StageGalleryStepWork *work = actor->work;
    StageGalleryFigure *fig = actor->figure;
    StageGalleryStepData *data = &work->data;

    if (data->triggered != 0) {
        s32 delay_limit = 2;
        if ((gWorkMem_0432 & GALLERY_GAME_FLAG_HARD_MODE) != 0) {
            delay_limit = -1;
        }

        if (delay_limit < data->delay_frames) {
            s32 dust_idx = 0;

            fig->palette_phys_addr = osVirtualToPhysical(&gStaticData_1415);
            data->alpha_fixed = 0xFFFF;
            actor->frame_timer = 0;

            do {
                Vec3f dust_pos;
                f32 rnd_z;
                void *sprite;

                if (spawn_info->variant_id >= 9) {
                    if ((dust_idx % 2) != 0) {
                        dust_pos.x = (f32)((f64)fig->pos.x + 10.0);
                    } else {
                        dust_pos.x = (f32)((f64)fig->pos.x - 10.0);
                    }
                } else {
                    dust_pos.x = fig->pos.x;
                }

                dust_pos.y = (f32)(((f64)fig->pos.y + 15.0) - (f64)actor->frame_timer);
                rnd_z = (f32)(u32)CoreObj_Leaf_0102(0x2710);
                dust_pos.z = (f32)(((((f64)rnd_z * 0.0001) * 20.0) + (f64)fig->pos.z) - 10.0);

                sprite = UiSprite_Step_0113(GALLERY_DUST_SPRITE_ID, GALLERY_DUST_SPRITE_ID, &dust_pos, GALLERY_DUST_SPAWN_FLAGS);
                if (sprite != NULL) {
                    f32 rnd_scale = (f32)(u32)CoreObj_Leaf_0102(0x2710);
                    f32 scale_val = (f32)((((f64)rnd_scale * 0.0001) * 0.5) + 0.3);
                    Vec3f dust_scale;

                    dust_scale.x = scale_val;
                    dust_scale.y = scale_val;
                    dust_scale.z = scale_val;
                    UiSprite_Math_0138(sprite, &dust_scale, GALLERY_DUST_SCALE_SET_FLAG);
                    UiSprite_Step_0144(sprite, GALLERY_DUST_COLOR_RGBA, GALLERY_DUST_COLOR_FLAG);
                    UiSprite_Step_0152(sprite, StageSwitchGallery_Leaf_0077);
                }
                dust_idx += 1;
            } while (dust_idx != 2);

            Archive_Math_0176(GALLERY_SFX_STEP_CRUMBLE, &fig->pos);
            CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
        }

        data->delay_frames = (s16)(data->delay_frames + 1);
    }
    return 0;
}

s32 StageSwitchGallery_Leaf_0074(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    StageGallerySpawnInfo *spawn_info = actor->spawn_info;
    StageGalleryFigure *fig = actor->figure;
    StageGalleryStepWork *work = actor->work;
    StageGalleryStepData *data = &work->data;
    u32 elapsed = actor->frame_timer + 1;
    f32 drop_speed;
    u16 shake_angle;
    s32 next_alpha;

    actor->frame_timer = elapsed;
    if ((gGameState.state_field_2858 & GALLERY_GAME_FLAG_HARD_MODE) != 0) {
        drop_speed = (f32)((f64)(f32)((98.0 / (f64)kFloatConst_0276) * (f64)(f32)elapsed) * 0.5);
        if ((f64)drop_speed > 8.0) {
            drop_speed = 8.0f;
        }
    } else {
        drop_speed = (f32)((f64)(f32)((98.0 / (f64)kFloatConst_0276) * (f64)(f32)elapsed) * 0.1);
        if ((f64)drop_speed > 4.0) {
            drop_speed = 4.0f;
        }
    }

    shake_angle = (u16)((elapsed << 14) & 0xFFFF);
    fig->pos.y -= drop_speed;
    fig->pos.x = (f32)((f64)fig->pos.x + (2.0 * (f64)((f32)sins(shake_angle) / 32768.0f)));
    shake_angle = (u16)((actor->frame_timer << 14) & 0xFFFF);
    fig->pos.z = (f32)((f64)fig->pos.z + (2.0 * (f64)((f32)sins(shake_angle) / 32768.0f)));

    next_alpha = (s32)((f32)data->alpha_fixed - (65535.0f / (kFloatConst_0276 * 1.0f)));
    data->alpha_fixed = next_alpha;
    if (next_alpha > 0) {
        f64 fps = (f64)kFloatConst_0276;
        data->fade_progress = (f32)((f64)data->fade_progress + ((1.0 / fps) / fps));
        fig->prim_color.a = (u8)(next_alpha >> 8);
    } else {
        fig->flags = (s16)(fig->flags | (s16)CVL_FLAG_HIGH_BIT16);
    }

    if (fig->flags < 0) {
        fig->pos.x = spawn_info->origin.x;
        fig->pos.z = spawn_info->origin.z;
        actor->frame_timer = 0;
        return actor->destroy_fn(actor);
    }
    return 0;
}

s32 StageSwitchGallery_Step_0075(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    StageGalleryStepWork *work = actor->work;

    actor->flags = (u16)(actor->flags & GALLERY_ACTOR_CLEAR_MASK);
    WorldGen_Leaf_0125(actor);
    return work->data.prev_destroy_fn(actor);
}

s32 StageSwitchGallery_Leaf_0076(void *actor_ptr, void *hit_source) {
    StageGalleryActor *actor = actor_ptr;
    StageGalleryStepWork *work = actor->work;

    work->data.triggered = 1;
    return WorldGen_Leaf_0157(actor->figure, hit_source, &work->data.motion_delta);
}

void *StageSwitchGallery_Leaf_0077(void *sprite_ptr) {
    Vec3f velocity;
    Vec3f scale_mul;

    velocity.x = 0.0f;
    velocity.y = -1.0f;
    velocity.z = 0.0f;
    scale_mul.x = 1.00999999f;
    scale_mul.y = 1.00999999f;
    scale_mul.z = 1.00999999f;

    UiSprite_Math_0136(sprite_ptr, &velocity, GALLERY_DUST_VEL_FLAG);
    UiSprite_Math_0138(sprite_ptr, &scale_mul, GALLERY_DUST_SCALE_MUL_FLAG);
    return NULL;
}

void *StageSwitchGallery_Leaf_0078(void *actor_ptr) {
    StageGalleryActor *actor = actor_ptr;
    s16 depth = (s16)(actor->state_depth + 1);
    StageSwitchGalleryStageGalleryStateSlot *slot = &actor->state_slots[depth];

    actor->state_depth = depth;
    slot->step_count = (u8)(slot->step_count + 1);

    switch (slot->state_id) {
        case GALLERY_TAIL_STATE_0:
            StageSwitchGallery_Leaf_0079(actor);
            break;
        case GALLERY_TAIL_STATE_1:
            StageSwitchGallery_Math_0080(actor);
            break;
        case GALLERY_TAIL_STATE_2:
            StageSwitchGallery_Leaf_0081(actor);
            break;
        case GALLERY_TAIL_STATE_3:
            StageSwitchGallery_Leaf_0082(actor);
            break;
        case GALLERY_TAIL_STATE_4:
            StageSwitchGallery_Leaf_0083(actor);
            break;
        case GALLERY_TAIL_STATE_5:
            StageSwitchGallery_Leaf_0087(actor);
            break;
        case GALLERY_TAIL_STATE_6:
            StageSwitchGallery_Leaf_0088(actor);
            break;
        case GALLERY_TAIL_STATE_7:
            StageSwitchGallery_Leaf_0091(actor);
            break;
        case GALLERY_TAIL_STATE_8:
            StageSwitchGallery_Leaf_0089(actor);
            break;
        case GALLERY_TAIL_STATE_9:
            StageSwitchGallery_Math_0090(actor);
            break;
        default:
            break;
    }

    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}
