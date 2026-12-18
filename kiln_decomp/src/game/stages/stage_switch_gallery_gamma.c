/* Switch Gallery stage hazard behaviors: falling blocks, falling rocks, and rest steps. */

#include <string.h>
#include "game_api.h"
#include "stages/stage_switch_gallery_gamma.h"

static s16 sFallRockSoundAlt = 0;
static s16 sRestStepSoundAlt = 0;

static f32 StageSwitchGallery_ReadFrameDelta(void) {
    f32 frame_dt = 0.0f;

    memcpy(&frame_dt, &gGameState.state_field_0008, sizeof(frame_dt));
    return frame_dt;
}

static void StageSwitchGallery_DispatchFull(u8 state, void *node) {
    switch (state) {
    case GALLERY_STATE_BLOCK_TRIGGER:
        StageSwitchGallery_Leaf_0082(node);
        break;
    case GALLERY_STATE_BLOCK_FALL:
        StageSwitchGallery_Leaf_0083(node);
        break;
    case GALLERY_STATE_ROCK_INIT:
        StageSwitchGallery_Leaf_0087(node);
        break;
    case GALLERY_STATE_ROCK_WAIT:
        StageSwitchGallery_Leaf_0088(node);
        break;
    case GALLERY_STATE_ROCK_FINISH:
        StageSwitchGallery_Leaf_0091(node);
        break;
    case GALLERY_STATE_ROCK_SPAWN:
        StageSwitchGallery_Leaf_0089(node);
        break;
    case GALLERY_STATE_ROCK_FALL:
        StageSwitchGallery_Math_0090(node);
        break;
    default:
        break;
    }
}

static void StageSwitchGallery_DispatchRock(u8 state, void *node) {
    switch (state) {
    case GALLERY_ROCK_STATE_INIT:
        StageSwitchGallery_Leaf_0087(node);
        break;
    case GALLERY_ROCK_STATE_WAIT:
        StageSwitchGallery_Leaf_0088(node);
        break;
    case GALLERY_ROCK_STATE_FINISH:
        StageSwitchGallery_Leaf_0091(node);
        break;
    case GALLERY_ROCK_STATE_SPAWN:
        StageSwitchGallery_Leaf_0089(node);
        break;
    case GALLERY_ROCK_STATE_FALL:
        StageSwitchGallery_Math_0090(node);
        break;
    default:
        break;
    }
}

static void StageSwitchGallery_DispatchRockFall(u8 state, void *node) {
    switch (state) {
    case GALLERY_ROCK_FALL_SPAWN:
        StageSwitchGallery_Leaf_0089(node);
        break;
    case GALLERY_ROCK_FALL_STEP:
        StageSwitchGallery_Math_0090(node);
        break;
    default:
        break;
    }
}

static void StageSwitchGallery_StepRockGravity(StageSwitchGalleryRockObj *obj,
                                               StageSwitchGalleryFigure *fig) {
    f32 frame_dt = StageSwitchGallery_ReadFrameDelta();
    f32 accel;
    f64 step_y;
    f64 fade_step;

    obj->fall_timer += 1;
    accel = (f32)(-98.0 / (frame_dt * frame_dt));
    step_y = (6.0 / frame_dt) + (accel * (f32)obj->fall_timer);
    fig->pos.y = (f32)(fig->pos.y + step_y);

    fade_step = 4.0 / frame_dt;
    if (fig->scale.x > 0.0) {
        fig->scale.x = (f32)(fig->scale.x - fade_step);
    } else {
        fig->scale.x = 0.0f;
    }

    if (fig->scale.y > 0.0) {
        fig->scale.y = (f32)(fig->scale.y - fade_step);
    } else {
        fig->scale.y = 0.0f;
    }

    if (fig->scale.z > 0.0) {
        fig->scale.z = (f32)(fig->scale.z - fade_step);
    } else {
        fig->scale.z = 0.0f;
    }
}

static void StageSwitchGallery_SpawnDustSprite(Vec3f *spawn_pos,
                                               f64 scale_range,
                                               StageSwitchGallerySpriteCallback sprite_cb) {
    void *sprite;

    sprite = UiSprite_Step_0113(0x1E, 0x1E, spawn_pos, 0x20000000);
    if (sprite != NULL) {
        Vec3f sprite_scale;
        f32 scale_val;
        void *cb_ptr = NULL;

        scale_val = (f32)(((f32)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * scale_range) + 0.3);
        sprite_scale.x = scale_val;
        sprite_scale.y = scale_val;
        sprite_scale.z = scale_val;

        UiSprite_Math_0138(sprite, &sprite_scale, 0x8000);
        UiSprite_Step_0144(sprite, 0x574830FF, 0x800);
        memcpy(&cb_ptr, &sprite_cb, sizeof(cb_ptr) < sizeof(sprite_cb) ? sizeof(cb_ptr) : sizeof(sprite_cb));
        UiSprite_Step_0152(sprite, cb_ptr);
    }
}

void StageSwitchGallery_Leaf_0079(void *node) {
    StageSwitchGalleryBlockObj *obj = node;

    if (CoreObj_Step_0067(obj, 0, 0x14, 0) == NULL) {
        obj->callback(obj);
        return;
    }
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
}

void StageSwitchGallery_Math_0080(void *node) {
    StageSwitchGalleryBlockObj *obj = node;
    StageSwitchGalleryFallWork *work = obj->work;
    StageSwitchGalleryFigure *fig;
    StageSwitchGalleryVfx *vfx;
    void *dl_ptr = NULL;
    void *atari_work;
    StageSwitchGalleryStepCallback step_fn = StageSwitchGallery_Step_0084;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x2AB) != 0) {
        obj->callback(obj);
        return;
    }

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return;
    }

    WorldGen_Leaf_0036(obj, fig);
    fig->param_40 = gWorkMem_0473;
    fig->phys_addr = osVirtualToPhysical(gStaticData_1414);
    fig->dl_addr = CVL_SEG06_OFF_02B810;
    fig->flags_02 |= 0x900;
    memcpy(&fig->color_rgba, &gGameState.state_field_2B0C, sizeof(fig->color_rgba));
    memcpy(&fig->fog_color, &gGameState.state_field_007C, sizeof(fig->fog_color));
    obj->flags_00 |= 0x1000;

    memcpy(&dl_ptr, &fig->dl_addr, sizeof(dl_ptr) < sizeof(fig->dl_addr) ? sizeof(dl_ptr) : sizeof(fig->dl_addr));
    atari_work = WorldGen_Step_0104(dl_ptr, (s32)fig->param_40, 1);
    fig->atari_work = atari_work;
    obj->atari_work = atari_work;

    WorldGen_Step_0123(obj);

    vfx = GfxVfx_Step_0012(fig, 1, 0x200);
    if (vfx != NULL) {
        u16 vfx_flags;

        work->vfx = vfx;
        vfx_flags = vfx->flags_0A & 0xF9FF;
        vfx->flags_0A = vfx_flags;
        vfx->mode_0D = 1;
        vfx->flags_0A = vfx_flags | 0x400;
        vfx->active_04 = 1;
        vfx->duration_08 = 0x3E8;
        vfx->param_60 = 100.0f;
        vfx->param_64 = 500.0f;
    }

    work->prev_callback = obj->callback;
    memcpy(&obj->callback, &step_fn, sizeof(obj->callback));
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    WorldGen_Leaf_0039(obj);
}

void * StageSwitchGallery_Leaf_0081(void *node) {
    StageSwitchGalleryBlockObj *obj = node;
    s16 depth;
    u8 state;

    if (WorldGen_Step_0034(obj, &obj->figure->pos) != 0) {
        obj->callback(obj);
        return NULL;
    }

    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    obj->state_slots[depth].sub_state += 1;
    state = obj->state_slots[depth].state;
    StageSwitchGallery_DispatchFull(state, obj);
    obj->state_depth -= 1;
    return NULL;
}

void StageSwitchGallery_Leaf_0082(void *node) {
    StageSwitchGalleryBlockObj *obj = node;
    StageSwitchGalleryFallWork *work = obj->work;
    StageSwitchGalleryFigure *fig = obj->figure;
    StageSwitchGalleryVfx *vfx = work->vfx;
    StageSwitchGalleryVfx *vfx_cur;
    s32 i;

    if (vfx->trigger_4A == 0) {
        return;
    }

    Archive_Math_0176(0x145, &fig->pos);
    Bitset_SetBit(gWorkMem_0431, 0x2AB);
    GfxVfx_Step_0051(vfx);

    vfx_cur = work->vfx;
    work->fade_counter = 0xFFFF;
    vfx_cur->flags_00 &= 0xF9FF;

    for (i = 0; i != 5; i += 1) {
        Vec3f spawn_pos;

        spawn_pos.x = (f32)(((CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 5.0) + fig->pos.x);
        spawn_pos.y = (f32)(((f32)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * 20.0) + fig->pos.y);
        spawn_pos.z = (f32)(fig->pos.z + 10.0);

        StageSwitchGallery_SpawnDustSprite(&spawn_pos, 0.1, StageSwitchGallery_Leaf_0085);
    }

    fig->phys_addr = osVirtualToPhysical(gStaticData_1415);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
}

void StageSwitchGallery_Leaf_0083(void *node) {
    StageSwitchGalleryBlockObj *obj = node;
    StageSwitchGalleryFallWork *work = obj->work;
    StageSwitchGalleryFigure *fig = obj->figure;
    f32 frame_dt = StageSwitchGallery_ReadFrameDelta();
    s32 next_fade;

    next_fade = (s32)((f32)work->fade_counter - (65535.0f / (frame_dt * 1.0f)));
    work->fade_counter = next_fade;
    if (next_fade < 0) {
        fig->flags_00 |= CVL_FLAG_HIGH_BIT16;
        obj->callback(obj);
        return;
    }

    work->fall_speed = (f32)(work->fall_speed + ((10.0 / frame_dt) / frame_dt));
    fig->pos.y -= work->fall_speed;
    fig->color_rgba[3] = (u8)(work->fade_counter >> 8);
}

s32 StageSwitchGallery_Step_0084(void *node) {
    StageSwitchGalleryBlockObj *obj = node;
    StageSwitchGalleryFallWork *work = obj->work;

    Flags_SetHighBit16(work->vfx);
    WorldGen_Leaf_0125(obj);
    work->prev_callback(obj);
    return 0;
}

void * StageSwitchGallery_Leaf_0085(void *sprite) {
    Vec3f vel;

    vel.x = 0.0f;
    vel.y = -0.2f;
    vel.z = 0.0f;
    UiSprite_Math_0136(sprite, &vel, 0x4000);
    return NULL;
}

void * StageSwitchGallery_Leaf_0086(void *node) {
    StageSwitchGalleryRockObj *obj = node;
    s16 depth;
    u8 state;

    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    obj->state_slots[depth].sub_state += 1;
    state = obj->state_slots[depth].state;
    StageSwitchGallery_DispatchRock(state, obj);
    obj->state_depth -= 1;
    return NULL;
}

void * StageSwitchGallery_Leaf_0087(void *node) {
    StageSwitchGalleryRockObj *obj = node;
    StageSwitchGalleryFigure *fig;
    u8 state;

    fig = CoreObj_Math_0131(0x10, gWorkMem_0319[0]);
    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    fig->dl_addr = 0;
    fig->flags_02 |= 0x940;
    fig->param_40 = (u32)gGameState.state_field_2B14;
    memcpy(&fig->color_rgba, &gGameState.state_field_2B0C, sizeof(fig->color_rgba));
    memcpy(&fig->fog_color, &gGameState.state_field_007C, sizeof(fig->fog_color));

    fig->pos.x = obj->start_pos.x;
    fig->pos.y = obj->start_pos.y;
    fig->pos.z = obj->start_pos.z;
    fig->scale.x = 4.0f;
    fig->scale.z = 4.0f;
    fig->scale.y = 10.0f;

    obj->fall_timer = 0;
    obj->spawn_count = 0;

    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    obj->state_slots[obj->state_depth].sub_state += 1;
    state = obj->state_slots[obj->state_depth].state;
    StageSwitchGallery_DispatchRock(state, obj);
    return NULL;
}

void * StageSwitchGallery_Leaf_0088(void *node) {
    StageSwitchGalleryRockObj *obj = node;
    s16 depth;
    u8 state;

    if (WorldGen_Leaf_0011(&obj->figure->pos) != 0) {
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        obj->state_slots[obj->state_depth].sub_state += 1;
        state = obj->state_slots[obj->state_depth].state;
        StageSwitchGallery_DispatchRock(state, obj);
        return NULL;
    }

    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    obj->state_slots[depth].sub_state += 1;
    state = obj->state_slots[depth].state;
    StageSwitchGallery_DispatchRockFall(state, obj);
    obj->state_depth -= 1;
    return NULL;
}

void StageSwitchGallery_Leaf_0089(void *node) {
    StageSwitchGalleryRockObj *obj = node;
    StageSwitchGalleryFigure *fig = obj->figure;

    if (obj->spawn_count >= 4) {
        s32 sfx_handle;

        if ((sFallRockSoundAlt % 2) != 0) {
            sfx_handle = Archive_Step_0209(0x3A8, &fig->pos);
        } else {
            sfx_handle = Archive_Step_0209(0x3A9, &fig->pos);
        }
        obj->sfx_handle = sfx_handle;
        if (Archive_Step_0220(obj->sfx_handle) != 0) {
            Archive_Math_0214(obj->sfx_handle, 20.0f, 300.0f);
            Archive_Math_0215(obj->sfx_handle, 1.0f, 0.0f);
        }
        sFallRockSoundAlt += 1;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        return;
    }

    if ((CoreObj_Leaf_0102(0) & 1) == 0) {
        Vec3f spawn_pos;
        Vec3f sprite_scale;
        void *sprite;

        spawn_pos.x = (f32)((2.0 * ((CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001)) + obj->start_pos.x);
        spawn_pos.y = obj->start_pos.y;
        spawn_pos.z = (f32)((2.0 * ((CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001)) + obj->start_pos.z);

        sprite_scale.x = 0.14f;
        sprite_scale.y = 0.14f;
        sprite_scale.z = 0.14f;

        sprite = UiSprite_Step_0113(0x1E, 0x1E, &spawn_pos, 0x20800000);
        if (sprite != NULL) {
            static const u32 kDustColor = 0x908050FFU;
            s32 dust_color = 0;
            StageSwitchGallerySpriteCallback cb_fn = StageSwitchGallery_Leaf_0092;
            void *cb_ptr = NULL;
            StageSwitchGalleryTrailState *trail;
            f64 base_vy;

            UiSprite_Math_0138(sprite, &sprite_scale, 0x2000);
            memcpy(&dust_color, &kDustColor, sizeof(dust_color));
            UiSprite_Step_0144(sprite, dust_color, 0x800);
            memcpy(&cb_ptr, &cb_fn, sizeof(cb_ptr) < sizeof(cb_fn) ? sizeof(cb_ptr) : sizeof(cb_fn));
            UiSprite_Step_0152(sprite, cb_ptr);

            trail = UiSprite_Step_0162(sprite);
            base_vy = -100.0 / StageSwitchGallery_ReadFrameDelta();
            trail->vel_y = (f32)(((CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 0.1 * base_vy) + base_vy);
            obj->spawn_count += 1;
        }
    }

    StageSwitchGallery_StepRockGravity(obj, fig);
}

s32 StageSwitchGallery_Math_0090(void *node) {
    StageSwitchGalleryRockObj *obj = node;
    StageSwitchGalleryFigure *fig = obj->figure;

    if (Archive_Step_0220(obj->sfx_handle) != 0) {
        Archive_Step_0218(obj->sfx_handle, &fig->pos);
    }

    StageSwitchGallery_StepRockGravity(obj, fig);
    return 0;
}

void StageSwitchGallery_Leaf_0091(void *node) {
    StageSwitchGalleryRockObj *obj = node;

    if (Archive_Step_0220(obj->sfx_handle) != 0) {
        Archive_Step_0211(obj->sfx_handle);
        obj->sfx_handle = 0;
        if (sFallRockSoundAlt == 0) {
            Archive_Math_0175(0x3A8, 0.0f, 0.0f);
        } else {
            Archive_Math_0175(0x3A9, 0.0f, 0.0f);
        }
    }
    obj->callback(obj);
}

void * StageSwitchGallery_Leaf_0092(void *sprite) {
    StageSwitchGalleryTrailState *trail = UiSprite_Step_0162(sprite);
    f32 scale_step = (f32)(0.06 / kFloatConst_0276);
    Vec3f vel;
    Vec3f scale;

    vel.x = 0.0f;
    vel.y = trail->vel_y;
    vel.z = 0.0f;

    scale.x = scale_step;
    scale.y = scale_step;
    scale.z = scale_step;

    UiSprite_Math_0136(sprite, &vel, 0x4000);
    UiSprite_Math_0138(sprite, &scale, 0x4000);
    return NULL;
}

s32 StageSwitchGallery_Leaf_0093(void *fig_a, void *fig_b, f32 limit) {
    StageSwitchGalleryFigure *a = fig_a;
    StageSwitchGalleryFigure *b = fig_b;
    f32 dx = b->pos.x - a->pos.x;
    f32 dz;

    if (dx < 0.0) {
        dx = -dx;
    }
    if (limit < dx) {
        return 0;
    }

    dz = b->pos.z - a->pos.z;
    if (dz < 0.0) {
        dz = -dz;
    }
    if (limit < dz) {
        return 0;
    }

    return 1;
}

s32 StageSwitchGallery_Leaf_0094(void *node) {
    StageSwitchGalleryBlockObj *obj = node;
    StageSwitchGalleryFigure *fig = obj->figure;
    StageSwitchGalleryRestWork *work;
    u16 angle;
    s32 i;

    if (fig == NULL) {
        return 0;
    }

    work = obj->work;
    fig->pos.y = (f32)(fig->pos.y + 4.0);
    angle = (u16)((work->step_counter << 14) & 0xFFFF);
    fig->pos.x = (f32)(fig->pos.x + (sins(angle) / 32768.0f));
    fig->pos.z = (f32)(fig->pos.z + (sins(angle) / 32768.0f));

    if ((work->step_counter % 10) == 0) {
        i = 0;
        do {
            Vec3f spawn_pos;

            spawn_pos.x = (f32)(((CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 10.0) + fig->pos.x);
            if (i == 0) {
                spawn_pos.y = (f32)((fig->pos.y + 200.0) - ((f32)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * 10.0));
            } else {
                spawn_pos.y = (f32)((fig->pos.y + 200.0) - ((f32)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * 30.0));
            }
            spawn_pos.z = (f32)(((CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 10.0) + fig->pos.z);

            StageSwitchGallery_SpawnDustSprite(&spawn_pos, 0.4, StageSwitchGallery_Leaf_0022);
            i += 1;
        } while (i != 1);
    }

    work->step_counter += 1;
    return 0;
}

void StageSwitchGallery_Step_0095(void *fig_ptr) {
    StageSwitchGalleryFigure *fig = fig_ptr;
    StageSwitchGalleryFigure *player_fig = NULL;

    memcpy(&player_fig, &gWorkMem_0460, sizeof(player_fig) < sizeof(gWorkMem_0460) ? sizeof(player_fig) : sizeof(gWorkMem_0460));
    if (WorldGen_Math_0148(&fig->pos, &player_fig->pos) < 100.0f) {
        void *dl_ptr = NULL;

        memcpy(&dl_ptr, &fig->dl_addr, sizeof(dl_ptr) < sizeof(fig->dl_addr) ? sizeof(dl_ptr) : sizeof(fig->dl_addr));
        fig->atari_work = WorldGen_Step_0104(dl_ptr, (s32)fig->param_40, 1);
        return;
    }

    fig->atari_work = NULL;
}

void StageSwitchGallery_Leaf_0096(void *node) {
    StageSwitchGalleryBlockObj *obj = node;
    StageSwitchGalleryFigure *fig = obj->figure;
    Vec3f pos;

    pos.x = fig->pos.x;
    pos.y = (f32)(fig->pos.y + 200.0);
    pos.z = fig->pos.z;

    Archive_Math_0176(0x105, &pos);
    if ((sRestStepSoundAlt % 2) != 0) {
        Archive_Math_0176(0x27D, &pos);
    } else {
        Archive_Math_0176(0x27E, &pos);
    }
    sRestStepSoundAlt += 1;
}
