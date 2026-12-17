/* Switch gallery core stage mechanisms: floor switches, falling blocks, dust particles, and parallax backdrop. */

#include <string.h>
#include "game_api.h"
#include "stages/stage_switch_gallery_core.h"

static const SwitchGallerySwitchConfig kSwitchGalleryConfigTable[2] = {
    { CVL_SEG06_OFF_02AA90, 0U, 2.0f, 0x212 },
    { CVL_SEG06_OFF_02AA90, 0U, 2.0f, 0x213 },
};

static const Vec3f kFallBlockCamEye = { 32.0f, 139.5f, -331.9f };
static const Vec3f kFallBlockCamAt = { 79.0f, 137.2f, -294.6f };

static void *decode_handle_u32(u32 raw_bits) {
    void *handle = NULL;
    size_t copy_len = sizeof(raw_bits) < sizeof(handle) ? sizeof(raw_bits) : sizeof(handle);
    memcpy(&handle, &raw_bits, copy_len);
    return handle;
}

static void *decode_handle_s32(s32 raw_bits) {
    void *handle = NULL;
    size_t copy_len = sizeof(raw_bits) < sizeof(handle) ? sizeof(raw_bits) : sizeof(handle);
    memcpy(&handle, &raw_bits, copy_len);
    return handle;
}

static void *encode_fn_handle(SwitchGalleryParticleCallback callback) {
    void *handle = NULL;
    size_t copy_len = sizeof(callback) < sizeof(handle) ? sizeof(callback) : sizeof(handle);
    memcpy(&handle, &callback, copy_len);
    return handle;
}

static void sync_figure_colors(SwitchGalleryFigure *fig) {
    memcpy(&fig->color_word, &gGameState.state_field_2B0C, sizeof(fig->color_word));
    memcpy(&fig->env_word, &gGameState.state_field_007C, sizeof(fig->env_word));
}

void *StageSwitchGallery_Leaf_0001(void *raw_obj) {
    SwitchGalleryBaseObj *obj = raw_obj;
    SwitchGalleryStateSlot *slot;
    void *result = NULL;

    obj->state_depth = (s16)(obj->state_depth + 1);
    slot = &obj->state_stack[obj->state_depth];
    slot->step_count = (u8)(slot->step_count + 1U);

    switch (slot->state_id) {
        case 0U:
            StageSwitchGallery_Math_0002(obj);
            break;
        case 1U:
            result = StageSwitchGallery_Step_0003(obj);
            break;
        default:
            break;
    }

    obj->state_depth = (s16)(obj->state_depth - 1);
    return result;
}

void StageSwitchGallery_Math_0002(void *raw_obj) {
    SwitchGallerySwitchObj *obj = raw_obj;
    SwitchGallerySpawnParams *params = obj->spawn_params;
    SwitchGalleryFigure *switch_fig;
    SwitchGalleryFigure *base_fig;
    void *col_handle;
    s32 flag_bit;
    s32 flag_set;
    u16 variant;

    switch_fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->figure = switch_fig;
    obj->switch_state.config_table = kSwitchGalleryConfigTable;

    switch_fig->display_list = decode_handle_u32(CVL_SEG06_OFF_02AA90);
    switch_fig->render_flags |= 0x900U;
    switch_fig->segment_base = gGameState.state_field_2B14;
    sync_figure_colors(switch_fig);
    WorldGen_Leaf_0036(obj, switch_fig);

    base_fig = CoreObj_Math_0131(1, switch_fig);
    base_fig->display_list = decode_handle_u32(CVL_SEG06_OFF_02AB88);
    base_fig->render_flags |= 0x900U;
    base_fig->segment_base = gGameState.state_field_2B14;
    sync_figure_colors(base_fig);
    WorldGen_Leaf_0036(obj, base_fig);

    base_fig->pos.y = (f32)((f64)base_fig->pos.y - 8.0);
    obj->switch_state.is_pressed = 0;
    obj->switch_state.press_offset = 0.0f;
    obj->switch_state.base_y = switch_fig->pos.y;

    obj->flags |= 0x1800U;
    col_handle = WorldGen_Step_0104(switch_fig->display_list, switch_fig->segment_base, 1);
    switch_fig->collision_handle = col_handle;
    obj->collision_handle = col_handle;
    obj->collision_callback = StageSwitchGallery_Leaf_0009;
    WorldGen_Step_0123(obj);

    obj->flags |= 0x1800U;
    col_handle = WorldGen_Step_0104(base_fig->display_list, base_fig->segment_base, 1);
    base_fig->collision_handle = col_handle;
    obj->collision_handle = col_handle;

    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    obj->switch_state.prev_destroy_callback = obj->destroy_callback;
    obj->destroy_callback = StageSwitchGallery_Step_0010;
    WorldGen_Leaf_0039(obj);

    flag_bit = obj->switch_state.config_table[0].flag_bit;
    flag_set = 0;
    if (flag_bit != 0) {
        flag_set = CoreObj_Leaf_0106(gWorkMem_0431, flag_bit);
    }
    if ((flag_set == 0) && (params->variant_id == 1U)) {
        switch_fig->pos.y = -50.0f;
        base_fig->pos.y = -50.0f;
        switch_fig->flags |= CVL_FLAG_HIGH_BIT16;
        base_fig->flags |= CVL_FLAG_HIGH_BIT16;
        CoreObj_Leaf_0047(&obj->state_stack[0], &obj->state_depth, 4);
        return;
    }

    variant = params->variant_id;
    flag_bit = obj->switch_state.config_table[variant].flag_bit;
    flag_set = 0;
    if (flag_bit != 0) {
        flag_set = CoreObj_Leaf_0106(gWorkMem_0431, flag_bit);
        variant = params->variant_id;
    }
    if ((flag_set != 0) && (variant == 0U)) {
        switch_fig->pos.y = -50.0f;
        base_fig->pos.y = -50.0f;
        switch_fig->flags |= CVL_FLAG_HIGH_BIT16;
        base_fig->flags |= CVL_FLAG_HIGH_BIT16;
        CoreObj_Leaf_0047(&obj->state_stack[0], &obj->state_depth, 4);
        return;
    }

    flag_bit = obj->switch_state.config_table[variant].flag_bit;
    flag_set = 0;
    if (flag_bit != 0) {
        flag_set = CoreObj_Leaf_0106(gWorkMem_0431, flag_bit);
    }
    if (flag_set != 0) {
        obj->switch_state.press_offset = obj->switch_state.config_table[params->variant_id].press_depth;
        switch_fig->pos.y = obj->switch_state.base_y - obj->switch_state.press_offset;
        CoreObj_Leaf_0047(&obj->state_stack[0], &obj->state_depth, 4);
    }
}

void *StageSwitchGallery_Step_0003(void *raw_obj) {
    SwitchGallerySwitchObj *obj = raw_obj;
    SwitchGalleryFigure *fig = obj->figure;
    SwitchGalleryStateSlot *slot;

    sync_figure_colors(fig);
    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->destroy_callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0159(fig, &obj->switch_state.prev_pos);

    obj->state_depth = (s16)(obj->state_depth + 1);
    slot = &obj->state_stack[obj->state_depth];
    slot->step_count = (u8)(slot->step_count + 1U);

    switch (slot->state_id) {
        case 0U:
            StageSwitchGallery_Leaf_0004(obj);
            break;
        case 1U:
            StageSwitchGallery_Leaf_0005(obj);
            break;
        case 2U:
            StageSwitchGallery_Leaf_0006(obj);
            break;
        case 3U:
            StageSwitchGallery_Math_0007(obj);
            break;
        case 4U:
            StageSwitchGallery_Leaf_0008(obj);
            break;
        default:
            break;
    }

    obj->state_depth = (s16)(obj->state_depth - 1);
    StageSwitchGallery_Step_0095(fig);
    obj->switch_state.is_pressed = 0;
    return NULL;
}

void StageSwitchGallery_Leaf_0004(void *raw_obj) {
    SwitchGallerySwitchObj *obj = raw_obj;
    SwitchGallerySpawnParams *params = obj->spawn_params;

    obj->switch_state.press_offset = 0.0f;
    if (obj->switch_state.is_pressed != 0) {
        Archive_Step_0184(0x29E);
        Bitset_SetBit(gWorkMem_0431, obj->switch_state.config_table[params->variant_id].flag_bit);
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }
}

s32 StageSwitchGallery_Leaf_0005(void *raw_obj) {
    SwitchGallerySwitchObj *obj = raw_obj;
    SwitchGallerySpawnParams *params = obj->spawn_params;
    SwitchGalleryFigure *fig = obj->figure;
    const SwitchGallerySwitchConfig *config_table = obj->switch_state.config_table;
    f32 press_offset;
    u16 variant;

    press_offset = obj->switch_state.press_offset + (config_table[params->variant_id].press_depth / 30.0f);
    obj->switch_state.press_offset = press_offset;
    variant = params->variant_id;

    if (config_table[variant].press_depth < press_offset) {
        if (variant == 0U) {
            Archive_Step_0184(0x829E);
            Archive_Step_0184(0x27D);
            CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
        } else {
            CoreObj_Leaf_0044(&obj->state_stack[0], &obj->state_depth, 4);
        }
    }

    fig->pos.y = obj->switch_state.base_y - obj->switch_state.press_offset;
    return 0;
}

void StageSwitchGallery_Leaf_0006(void *raw_obj) {
    SwitchGallerySwitchObj *obj = raw_obj;
    SwitchGalleryFigure *fig = obj->figure;
    u32 timer = obj->frame_timer;
    s32 sound_handle;

    obj->frame_timer = timer + 1U;
    if (timer >= 0x5BU) {
        obj->frame_timer = 0U;
        sound_handle = Archive_Step_0209(0x29EU, &fig->pos);
        obj->switch_state.sound_handle = sound_handle;
        if (Archive_Step_0220(sound_handle) != 0) {
            Archive_Math_0214(obj->switch_state.sound_handle, 20.0f, 300.0f);
            Archive_Math_0215(obj->switch_state.sound_handle, 2.0f, 0.0f);
        }
        Archive_Step_0184(0x126);
        Archive_Step_0184(0x35F);
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }
}

void StageSwitchGallery_Math_0007(void *raw_obj) {
    SwitchGallerySwitchObj *obj = raw_obj;
    SwitchGalleryFigure *fig = obj->figure;
    SwitchGalleryFigure *child_fig = fig->child;
    f32 shake_x;
    f32 drop_y;
    f32 shake_z;
    u16 angle;

    obj->frame_timer = obj->frame_timer + 1U;
    if (Archive_Step_0220(obj->switch_state.sound_handle) != 0) {
        Archive_Step_0218(obj->switch_state.sound_handle, &fig->pos);
    }

    angle = (u16)((obj->frame_timer << 14) & 0xFFFFU);
    shake_x = (f32)(((f64)((f32)sins(angle) / 32768.0f)) * 0.5);
    drop_y = (f32)((f64)((f32)(98.0 / (f64)kFloatConst_0276)) * 0.1);
    angle = (u16)((obj->frame_timer << 14) & 0xFFFFU);
    shake_z = (f32)(((f64)((f32)sins(angle) / 32768.0f)) * 0.5);

    fig->pos.x += shake_x;
    fig->pos.y -= drop_y;
    fig->pos.z += shake_z;
    child_fig->pos.x += shake_x;
    child_fig->pos.y -= drop_y;
    child_fig->pos.z += shake_z;

    if ((obj->frame_timer % 10U) == 0U) {
        s32 idx;
        for (idx = 0; idx < 2; idx++) {
            Vec3f spawn_pos;
            void *particle;

            spawn_pos.x = (f32)((((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001) * 20.0) + (f64)fig->pos.x);
            if (idx == 0) {
                spawn_pos.y = -40.0f;
            } else {
                u32 rand_y = (u32)CoreObj_Leaf_0102(0x2710);
                spawn_pos.y = (f32)(((f64)fig->pos.y - (((f64)(f32)rand_y * 0.0001) * 50.0)) - 10.0);
            }
            spawn_pos.z = (f32)((((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001) * 20.0) + (f64)fig->pos.z);

            particle = UiSprite_Step_0113(0x1E, 0x1E, &spawn_pos, 0x20000000);
            if (particle != NULL) {
                u32 rand_scale = (u32)CoreObj_Leaf_0102(0x2710);
                f32 scale_val = (f32)((((f64)(f32)rand_scale * 0.0001) * 0.5) + 0.3);
                Vec3f scale_vec;

                scale_vec.x = scale_val;
                scale_vec.y = scale_val;
                scale_vec.z = scale_val;
                UiSprite_Math_0138(particle, &scale_vec, 0x8000U);
                UiSprite_Step_0144(particle, 0x574830FF, 0x800U);
                UiSprite_Step_0152(particle, encode_fn_handle(StageSwitchGallery_Leaf_0022));
            }
        }
    }

    if ((f64)fig->pos.y < -50.0) {
        fig->flags |= CVL_FLAG_HIGH_BIT16;
        child_fig->flags |= CVL_FLAG_HIGH_BIT16;
        if (Archive_Step_0220(obj->switch_state.sound_handle) != 0) {
            Archive_Step_0211(obj->switch_state.sound_handle);
            obj->switch_state.sound_handle = 0;
            Archive_Math_0175(0x29EU, 0.0f, 0.0f);
        }
        Archive_Math_0176(0x27DU, &fig->pos);
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }
}

void StageSwitchGallery_Leaf_0008(void *raw_obj) {
    SwitchGallerySwitchObj *obj = raw_obj;
    SwitchGallerySpawnParams *params = obj->spawn_params;
    SwitchGalleryFigure *fig = obj->figure;
    SwitchGalleryFigure *child_fig = fig->child;
    s32 primary_set = 0;

    if (obj->switch_state.config_table[0].flag_bit != 0) {
        primary_set = CoreObj_Leaf_0106(gWorkMem_0431, obj->switch_state.config_table[0].flag_bit);
    }

    if (primary_set != 0) {
        s32 secondary_bit = obj->switch_state.config_table[1].flag_bit;
        s32 secondary_set = 0;

        if (secondary_bit != 0) {
            secondary_set = CoreObj_Leaf_0106(gWorkMem_0431, secondary_bit);
        }
        if ((secondary_set == 0) && (params->variant_id == 1U)) {
            fig->pos.y = 93.0f;
            child_fig->pos.y = 85.0f;
            fig->flags &= 0x7FFFU;
            child_fig->flags &= 0x7FFFU;
            CoreObj_Leaf_0044(&obj->state_stack[0], &obj->state_depth, 0);
        }
    }
}

s32 StageSwitchGallery_Leaf_0009(void *raw_obj, void *other_collider) {
    SwitchGallerySwitchObj *obj = raw_obj;
    SwitchGalleryFigure *fig = obj->figure;

    if (other_collider == gWorkMem_0115) {
        SwitchGalleryFigure *player_fig = decode_handle_u32(gWorkMem_0460);
        f32 dx = fig->pos.x - player_fig->pos.x;

        if (dx < 0.0f) {
            dx = -dx;
        }
        if (dx < 8.0f) {
            f32 dz = fig->pos.z - player_fig->pos.z;

            if (dz < 0.0f) {
                dz = -dz;
            }
            if (dz < 8.0f) {
                obj->switch_state.is_pressed = 1;
                fig = obj->figure;
            }
        }
    }

    return WorldGen_Leaf_0157(fig, other_collider, &obj->switch_state.prev_pos);
}

s32 StageSwitchGallery_Step_0010(void *raw_obj) {
    SwitchGallerySwitchObj *obj = raw_obj;

    WorldGen_Leaf_0125(obj);
    return obj->switch_state.prev_destroy_callback(obj);
}

void *StageSwitchGallery_Leaf_0011(void *raw_obj) {
    SwitchGalleryBaseObj *obj = raw_obj;
    SwitchGalleryStateSlot *slot;
    void *result = NULL;

    obj->state_depth = (s16)(obj->state_depth + 1);
    slot = &obj->state_stack[obj->state_depth];
    slot->step_count = (u8)(slot->step_count + 1U);

    switch (slot->state_id) {
        case 0U:
            StageSwitchGallery_Leaf_0012(obj);
            break;
        case 1U:
            StageSwitchGallery_Math_0013(obj);
            break;
        case 2U:
            result = StageSwitchGallery_Leaf_0014(obj);
            break;
        default:
            break;
    }

    obj->state_depth = (s16)(obj->state_depth - 1);
    return result;
}

void StageSwitchGallery_Leaf_0012(void *raw_obj) {
    SwitchGalleryFallBlockObj *obj = raw_obj;

    if (CoreObj_Step_0067(obj, 0, 0x20U, 0) == NULL) {
        obj->destroy_callback(obj);
        return;
    }

    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

void StageSwitchGallery_Math_0013(void *raw_obj) {
    SwitchGalleryFallBlockObj *obj = raw_obj;
    SwitchGallerySpawnParams *params = obj->spawn_params;
    SwitchGalleryFallBlockWork *work = obj->fall_work;
    SwitchGalleryFigure *fig;
    void *col_handle;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->figure = fig;
    WorldGen_Leaf_0036(obj, fig);

    fig->display_list = decode_handle_u32(CVL_SEG06_OFF_0277E8);
    fig->render_flags |= 0x900U;
    fig->segment_base = gGameState.state_field_2B14;
    sync_figure_colors(fig);
    fig->pos.y = (f32)((f64)fig->pos.y + 200.0);

    obj->flags |= 0x1800U;
    col_handle = WorldGen_Step_0104(fig->display_list, fig->segment_base, 1);
    fig->collision_handle = col_handle;
    obj->collision_handle = col_handle;
    obj->collision_callback = StageSwitchGallery_Leaf_0021;
    WorldGen_Step_0123(obj);

    work->prev_destroy_callback = obj->destroy_callback;
    obj->destroy_callback = StageSwitchGallery_Step_0020;
    work->already_fallen = 0U;

    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    WorldGen_Leaf_0039(obj);

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x213) != 0) {
        fig->pos.y = params->initial_pos.y;
        work->already_fallen = 1U;
        CoreObj_Leaf_0047(&obj->state_stack[0], &obj->state_depth, 4);
    }
}

void *StageSwitchGallery_Leaf_0014(void *raw_obj) {
    SwitchGalleryFallBlockObj *obj = raw_obj;
    SwitchGalleryFigure *fig = obj->figure;
    SwitchGalleryFallBlockWork *work = obj->fall_work;
    SwitchGalleryStateSlot *slot;

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->destroy_callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0159(fig, &work->prev_pos);

    obj->state_depth = (s16)(obj->state_depth + 1);
    slot = &obj->state_stack[obj->state_depth];
    slot->step_count = (u8)(slot->step_count + 1U);

    switch (slot->state_id) {
        case 0U:
            StageSwitchGallery_Leaf_0015(obj);
            break;
        case 1U:
            StageSwitchGallery_Math_0016(obj);
            break;
        case 2U:
            StageSwitchGallery_Leaf_0017(obj);
            break;
        case 3U:
            StageSwitchGallery_Leaf_0018(obj);
            break;
        case 4U:
            StageSwitchGallery_Leaf_0019(obj);
            break;
        default:
            break;
    }

    obj->state_depth = (s16)(obj->state_depth - 1);
    sync_figure_colors(fig);
    return NULL;
}

void StageSwitchGallery_Leaf_0015(void *raw_obj) {
    SwitchGalleryFallBlockObj *obj = raw_obj;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x213) != 0) {
        if (obj->frame_timer != 0U) {
            obj->frame_timer = 0U;
            CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
            return;
        }
        obj->frame_timer = obj->frame_timer + 1U;
    }
}

void StageSwitchGallery_Math_0016(void *raw_obj) {
    SwitchGalleryFallBlockObj *obj = raw_obj;
    u32 timer = obj->frame_timer;
    u16 variant = obj->spawn_params->variant_id;

    if (timer == (u32)(variant * 4U)) {
        Vec3f cam_eye;
        Vec3f cam_at;

        if (variant == 0U) {
            SwitchGalleryPlayerState *player_state = decode_handle_s32(gGameState.state_field_2968);
            void *raw_player_fig = gGameState.state_field_2960;
            SwitchGalleryFigure *player_fig = raw_player_fig;

            gGameState.state_field_2908 |= 0x40;
            player_state->vel.z = 0.0f;
            player_state->vel.y = player_state->vel.z;
            player_state->vel.x = player_state->vel.z;
            player_fig->pos.x = -50.0f;
            player_state->pos.x = player_fig->pos.x;
            player_fig->pos.y = 93.0f;
            player_state->pos.y = player_fig->pos.y;
            player_fig->pos.z = -370.0f;
            player_state->pos.z = player_fig->pos.z;
        }

        PlayerCore_Leaf_0109(decode_handle_s32(gGameState.state_field_2B6C));
        PlayerCore_Leaf_0088(decode_handle_s32(gGameState.state_field_2B6C), 0);

        cam_eye = kFallBlockCamEye;
        cam_at = kFallBlockCamAt;
        PlayerCore_Math_0102(decode_handle_s32(gGameState.state_field_2B6C), &cam_eye);
        PlayerCore_Step_0101(decode_handle_s32(gGameState.state_field_2B6C), &cam_at);

        obj->frame_timer = 0U;
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
        timer = obj->frame_timer;
    }

    obj->frame_timer = timer + 1U;
}

void StageSwitchGallery_Leaf_0017(void *raw_obj) {
    SwitchGalleryFallBlockObj *obj = raw_obj;
    SwitchGallerySpawnParams *params = obj->spawn_params;
    SwitchGalleryFigure *fig = obj->figure;
    Vec3f cam_eye;
    Vec3f cam_at;
    u32 timer;
    f32 fall_step;
    f32 jitter;
    u16 angle;

    timer = obj->frame_timer + 1U;
    obj->frame_timer = timer;

    fall_step = (f32)((f64)((f32)((98.0 / (f64)kFloatConst_0276) * (f64)(f32)timer)) * 0.1);
    if ((f64)fall_step > 6.0) {
        fall_step = 6.0f;
    }

    angle = (u16)((timer << 14) & 0xFFFFU);
    jitter = (f32)sins(angle) / 32768.0f;
    fig->pos.y -= fall_step;
    fig->pos.x = (f32)((f64)fig->pos.x + (2.0 * (f64)jitter));

    angle = (u16)((obj->frame_timer << 14) & 0xFFFFU);
    jitter = (f32)sins(angle) / 32768.0f;
    fig->pos.z = (f32)((f64)fig->pos.z + (2.0 * (f64)jitter));

    if (fig->pos.y < params->initial_pos.y) {
        fig->pos.x = params->initial_pos.x;
        fig->pos.y = params->initial_pos.y;
        fig->pos.z = params->initial_pos.z;
        obj->frame_timer = 0U;

        Archive_Math_0176(0x105U, &fig->pos);
        if (params->variant_id == 0U) {
            Archive_Step_0184(0x35F);
        }
        if ((params->variant_id % 2U) != 0U) {
            Archive_Math_0176(0x27DU, &fig->pos);
        } else {
            Archive_Math_0176(0x27EU, &fig->pos);
        }
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }

    cam_eye = kFallBlockCamEye;
    cam_at = kFallBlockCamAt;
    PlayerCore_Math_0102(decode_handle_u32(gWorkMem_0490), &cam_eye);
    PlayerCore_Step_0101(decode_handle_u32(gWorkMem_0490), &cam_at);
}

void StageSwitchGallery_Leaf_0018(void *raw_obj) {
    SwitchGalleryFallBlockObj *obj = raw_obj;
    SwitchGalleryFigure *fig = obj->figure;
    Vec3f cam_eye;
    Vec3f cam_at;
    u32 timer = obj->frame_timer;

    if ((timer & 3U) == 0U) {
        s32 idx;
        for (idx = 0; idx < 2; idx++) {
            Vec3f spawn_pos;
            u32 rand_z;
            void *particle;

            if ((idx % 2) != 0) {
                spawn_pos.x = (f32)((f64)fig->pos.x + 20.0);
            } else {
                spawn_pos.x = (f32)((f64)fig->pos.x - 20.0);
            }
            spawn_pos.y = (f32)(((f64)fig->pos.y + 15.0) - (f64)obj->frame_timer);
            rand_z = (u32)CoreObj_Leaf_0102(0x2710);
            spawn_pos.z = (f32)(((((f64)(f32)rand_z * 0.0001) * 20.0) + (f64)fig->pos.z) - 10.0);

            particle = UiSprite_Step_0113(0x1E, 0x1E, &spawn_pos, 0x20000000);
            if (particle != NULL) {
                u32 rand_scale = (u32)CoreObj_Leaf_0102(0x2710);
                f32 scale_val = (f32)((((f64)(f32)rand_scale * 0.0001) * 0.5) + 0.5);
                Vec3f scale_vec;

                scale_vec.x = scale_val;
                scale_vec.y = scale_val;
                scale_vec.z = scale_val;
                UiSprite_Math_0138(particle, &scale_vec, 0x8000U);
                UiSprite_Step_0144(particle, 0x574830FF, 0x800U);
                UiSprite_Step_0152(particle, encode_fn_handle(StageSwitchGallery_Leaf_0022));
            }
        }
        timer = obj->frame_timer;
    }

    if (timer >= 0xAU) {
        obj->frame_timer = 0U;
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
        timer = obj->frame_timer;
    }

    obj->frame_timer = timer + 1U;
    cam_eye = kFallBlockCamEye;
    cam_at = kFallBlockCamAt;
    PlayerCore_Math_0102(decode_handle_s32(gGameState.state_field_2B6C), &cam_eye);
    PlayerCore_Step_0101(decode_handle_s32(gGameState.state_field_2B6C), &cam_at);
}

void StageSwitchGallery_Leaf_0019(void *raw_obj) {
    SwitchGalleryFallBlockObj *obj = raw_obj;
    SwitchGallerySpawnParams *params = obj->spawn_params;
    u32 timer = obj->frame_timer + 1U;

    obj->frame_timer = timer;
    if ((timer < 0x3CU) && (obj->fall_work->already_fallen == 0U)) {
        Vec3f cam_eye = kFallBlockCamEye;
        Vec3f cam_at = kFallBlockCamAt;

        PlayerCore_Math_0102(decode_handle_u32(gWorkMem_0490), &cam_eye);
        PlayerCore_Step_0101(decode_handle_u32(gWorkMem_0490), &cam_at);
        timer = obj->frame_timer;
    }

    if ((timer >= 0x3DU) && (params->variant_id == 5U)) {
        u32 cutscene_flags = 0U;

        PlayerCore_Step_0110(decode_handle_u32(gWorkMem_0490));
        memcpy(&cutscene_flags, gWorkMem_0447, sizeof(cutscene_flags));
        cutscene_flags &= ~0x40U;
        memcpy(gWorkMem_0447, &cutscene_flags, sizeof(cutscene_flags));
    }
}

s32 StageSwitchGallery_Step_0020(void *raw_obj) {
    SwitchGalleryFallBlockObj *obj = raw_obj;
    SwitchGalleryFallBlockWork *work = obj->fall_work;

    WorldGen_Leaf_0125(obj);
    return work->prev_destroy_callback(obj);
}

s32 StageSwitchGallery_Leaf_0021(void *raw_obj, void *other_collider) {
    SwitchGalleryFallBlockObj *obj = raw_obj;
    SwitchGalleryFallBlockWork *work = obj->fall_work;

    work->hit_flag = 1;
    return WorldGen_Leaf_0157(obj->figure, other_collider, &work->prev_pos);
}

void *StageSwitchGallery_Leaf_0022(void *particle) {
    Vec3f velocity;
    Vec3f scale;

    velocity.x = 0.0f;
    velocity.y = 1.0f;
    velocity.z = 0.0f;

    scale.x = 1.01999998f;
    scale.y = 1.01999998f;
    scale.z = 1.01999998f;

    UiSprite_Math_0136(particle, &velocity, 0x4000U);
    return UiSprite_Math_0138(particle, &scale, 0x2000U);
}

void *StageSwitchGallery_Leaf_0023(void *raw_obj) {
    SwitchGalleryBaseObj *obj = raw_obj;
    SwitchGalleryStateSlot *slot;

    obj->state_depth = (s16)(obj->state_depth + 1);
    slot = &obj->state_stack[obj->state_depth];
    slot->step_count = (u8)(slot->step_count + 1U);

    switch (slot->state_id) {
        case 0U:
            StageSwitchGallery_Step_0024(obj);
            break;
        case 1U:
            StageSwitchGallery_Leaf_0025(obj);
            break;
        default:
            break;
    }

    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

s32 StageSwitchGallery_Step_0024(void *raw_obj) {
    SwitchGalleryBaseObj *obj = raw_obj;
    SwitchGalleryFigure *fig;

    fig = CoreObj_Math_0131(0x10, gWorkMem_0319[0]);
    obj->figure = fig;
    WorldGen_Leaf_0036(obj, fig);

    fig->display_list = decode_handle_u32(CVL_SEG06_OFF_0247E0);
    fig->render_flags |= 0x980U;
    fig->segment_base = gGameState.state_field_2B14;
    sync_figure_colors(fig);

    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    return WorldGen_Leaf_0039(obj);
}

s32 StageSwitchGallery_Leaf_0025(void *raw_obj) {
    SwitchGalleryBaseObj *obj = raw_obj;
    SwitchGalleryFigure *fig = obj->figure;
    SwitchGalleryFigure *player_fig;
    f32 player_z;

    if ((f64)fig->pos.z <= -170.0) {
        f64 target_z;

        player_fig = decode_handle_u32(gWorkMem_0460);
        target_z = (f64)player_fig->pos.z - 190.0;
        if (-530.0 <= target_z) {
            fig->pos.z = (f32)target_z;
        } else {
            fig->pos.z = -600.0f;
        }
    } else {
        fig->pos.z = -170.0f;
    }

    player_fig = decode_handle_u32(gWorkMem_0460);
    player_z = player_fig->pos.z;
    if ((f64)player_z < -10.0) {
        f32 rel_z = player_z + 200.0f;
        f64 height_delta = (f64)(rel_z * 70.0f) / 340.0;
        f32 abs_rel_z;

        if (height_delta < 0.0) {
            height_delta = -height_delta;
        }
        fig->pos.y = (f32)(height_delta + 90.0);

        abs_rel_z = (rel_z < 0.0f) ? -rel_z : rel_z;
        if (360.0 <= (f64)abs_rel_z) {
            fig->pos.y = 160.0f;
        }
    } else {
        f32 rel_z = (f32)((f64)player_z - (-170.0));
        f64 height_delta = (f64)(rel_z * 40.0f) / 30.0;

        if (height_delta < 0.0) {
            height_delta = -height_delta;
        }
        fig->pos.y = (f32)(height_delta + 50.0);
    }

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->destroy_callback(obj);
    }

    return 0;
}

void *StageSwitchGallery_Leaf_0026(void *raw_obj) {
    SwitchGalleryBaseObj *obj = raw_obj;
    SwitchGalleryStateSlot *slot;
    void *result = NULL;

    obj->state_depth = (s16)(obj->state_depth + 1);
    slot = &obj->state_stack[obj->state_depth];
    slot->step_count = (u8)(slot->step_count + 1U);

    switch (slot->state_id) {
        case 0U:
            StageSwitchGallery_Leaf_0027(obj);
            break;
        case 1U:
            StageSwitchGallery_Math_0028(obj);
            break;
        case 2U:
            result = StageSwitchGallery_Leaf_0029(obj);
            break;
        case 3U:
            StageSwitchGallery_Math_0030(obj);
            break;
        case 4U:
            StageSwitchGallery_Leaf_0031(obj);
            break;
        case 5U:
            StageSwitchGallery_Leaf_0032(obj);
            break;
        default:
            break;
    }

    obj->state_depth = (s16)(obj->state_depth - 1);
    return result;
}
