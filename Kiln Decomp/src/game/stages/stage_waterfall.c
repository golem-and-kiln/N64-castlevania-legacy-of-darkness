/* Waterfall stage object behavior, UV/alpha animation, flow pushback, and splash particles. */

#include "game_api.h"
#include "stages/stage_waterfall.h"

#define WATERFALL_SEG06_HEAD 0x0600BDF8U
#define WATERFALL_SEG06_MODEL 0x0600BE28U
#define WATERFALL_SEG06_ANIM 0x06001C00U
#define WATERFALL_RENDER_NODE_TYPE 0x201
#define WATERFALL_CLIP_FLAGS_MASK (-0x81)
#define WATERFALL_MODEL_ALLOC_ID 8
#define WATERFALL_MESH_BUILD_COUNT 0xA
#define WATERFALL_ALPHA_BASE 0x80
#define WATERFALL_WAVE_ANGLE_STEP 0x1B4
#define WATERFALL_SFX_CHANNEL 0x214
#define WATERFALL_QUEST_GATE_ALT_FLAG 0x2A6
#define WATERFALL_SPLASH_COUNT 5
#define WATERFALL_SPLASH_STEP_X 12.5
#define WATERFALL_PLAYER_PUSH_VEL_Y (-3.33333325f)
#define WATERFALL_PLAYER_PUSH_SCALE_Z 6.66666666667
#define WATERFALL_ACTOR_PUSH_DELTA_Y (-3.33333333333)
#define WATERFALL_ACTOR_PUSH_SCALE_Z 6.66666666667
#define WATERFALL_SPLASH_VEL_Y 0.333333343f
#define WATERFALL_SPLASH_GROWTH 1.00625002f

static StageWaterfallConfig sWaterfallConfigs[2] = {
    {
        WATERFALL_SEG06_HEAD,
        WATERFALL_SEG06_MODEL,
        WATERFALL_SEG06_ANIM,
        0U,
        0U,
        0U,
        { -2.0f, -2.0f },
        0x00010606U,
        0x00000202U,
        0xB8C8A080U,
        0x000000DA,
        -533,
        -80,
        500,
        -494,
        -10,
        560,
        -540,
        -70,
        555,
        0U,
    },
    {
        WATERFALL_SEG06_HEAD,
        WATERFALL_SEG06_MODEL,
        WATERFALL_SEG06_ANIM,
        0U,
        0U,
        0U,
        { -2.0f, -2.0f },
        0x00010606U,
        0x00000202U,
        0xB8C8A080U,
        0x000000D9,
        585,
        -80,
        -600,
        624,
        -10,
        -540,
        580,
        -70,
        -545,
        0U,
    },
};

static const f32 sWaterfallSplashZOffsets[WATERFALL_SPLASH_COUNT] = {
    0.0f,
    5.0f,
    10.0f,
    5.0f,
    0.0f,
};

/* Return nonzero if pos lies within the waterfall's inclusive axis-aligned bounds */
static s32 StageWaterfall_PointInBounds(const StageWaterfallConfig *cfg, const Vec3f *pos) {
    if (pos->x < (f32)cfg->x_min || pos->x > (f32)cfg->x_max) {
        return 0;
    }
    if (pos->z < (f32)cfg->z_min || pos->z > (f32)cfg->z_max) {
        return 0;
    }
    if (pos->y < (f32)cfg->y_min || pos->y > (f32)cfg->y_max) {
        return 0;
    }
    return 1;
}

/* Dispatch a waterfall coroutine state handler by slot function ID */
static void StageWaterfall_DispatchState(u8 func_id, StageWaterfallObject *obj) {
    switch (func_id) {
        case WATERFALL_STATE_INIT:
            StageWaterfall_Step_0002(obj);
            break;
        case WATERFALL_STATE_UPDATE:
            StageWaterfall_Math_0003(obj);
            break;
        default:
            break;
    }
}

/* Advance nested state depth, invoke the active slot handler, and restore depth */
void *StageWaterfall_Leaf_0001(void *obj_ptr) {
    StageWaterfallObject *obj = obj_ptr;
    StageWaterfallStateSlot *slot;

    obj->state_depth++;
    slot = &obj->state_slots[obj->state_depth];
    slot->step++;
    StageWaterfall_DispatchState(slot->func_id, obj);
    obj->state_depth--;
    return NULL;
}

/* Initialize a waterfall object, build its mesh and audio emitter, and enter update */
void *StageWaterfall_Step_0002(void *obj_ptr) {
    StageWaterfallObject *obj = obj_ptr;
    StageWaterfallConfig *cfg;
    StageWaterfallRenderNode *render_node;
    StageWaterfallMeshGroup *mesh_group;
    StageWaterfallStateSlot *slot;
    void *model_seg_ptr = NULL;
    void *cfg_kseg0 = NULL;
    u32 phys_kseg0;
    s32 gate_active = 0;

    cfg = &sWaterfallConfigs[obj->spawn_info->variant_index];
    obj->config = cfg;
    if (cfg->flag_id != 0) {
        gate_active = CoreObj_Leaf_0106(gWorkMem_0431, cfg->flag_id);
    }
    if (gate_active != 0) {
        if (obj->spawn_info != NULL) {
            WorldGen_Leaf_0039(obj);
        }
        obj->callback(obj);
        return NULL;
    }

    render_node = CoreObj_Math_0131(WATERFALL_RENDER_NODE_TYPE, gWorkMem_0319[0]);
    obj->render_node = render_node;
    if (render_node == NULL) {
        obj->callback(obj);
        return NULL;
    }

    render_node->flags |= 0x800U;
    render_node->flags |= 0x400U;
    memcpy(&render_node->palette_or_data, &gWorkMem_0473, sizeof(render_node->palette_or_data));
    render_node->clip_flags = WATERFALL_CLIP_FLAGS_MASK;
    render_node->model_seg_addr = cfg->model_seg_addr;
    render_node->color_rgba = cfg->color_rgba;
    obj->yaw = cfg->yaw;
    WorldGen_Leaf_0036(obj, render_node);

    memcpy(&model_seg_ptr, &render_node->model_seg_addr,
           sizeof(model_seg_ptr) < sizeof(render_node->model_seg_addr)
               ? sizeof(model_seg_ptr)
               : sizeof(render_node->model_seg_addr));
    render_node->mesh_handle = WorldGen_Step_0104(model_seg_ptr, render_node->palette_or_data, WATERFALL_MODEL_ALLOC_ID);

    phys_kseg0 = osVirtualToPhysical(obj->config) + CVL_KSEG0_START;
    memcpy(&cfg_kseg0, &phys_kseg0,
           sizeof(cfg_kseg0) < sizeof(phys_kseg0) ? sizeof(cfg_kseg0) : sizeof(phys_kseg0));
    mesh_group = WorldGen_Step_0128(obj, cfg_kseg0, WATERFALL_MESH_BUILD_COUNT);
    obj->mesh_group = mesh_group;
    if (mesh_group == NULL) {
        obj->callback(obj);
        return NULL;
    }

    mesh_group->color_r = (u8)((cfg->color_rgba & 0xFF000000U) >> 24);
    mesh_group->color_g = (u8)((cfg->color_rgba & 0x00FF0000U) >> 16);
    mesh_group->alpha = WATERFALL_ALPHA_BASE;
    mesh_group->color_b = (u8)((cfg->color_rgba & 0x0000FF00U) >> 8);
    render_node->mesh_state = WorldGen_Math_0127(mesh_group);

    obj->archive_handle = Archive_Step_0209(WATERFALL_SFX_CHANNEL, &render_node->pos);
    if (Archive_Step_0220(obj->archive_handle) != 0) {
        Archive_Math_0214(obj->archive_handle, 50.0f, 340.0f);
        Archive_Math_0215(obj->archive_handle, 2.0f, 0.0f);
    }

    obj->saved_callback = obj->callback;
    obj->callback = StageWaterfall_Step_0004;
    if (obj->spawn_info != NULL) {
        WorldGen_Leaf_0039(obj);
    }

    CoreObj_Leaf_0044(obj->state_slots, &obj->state_depth, 1);
    slot = &obj->state_slots[obj->state_depth];
    slot->step++;
    StageWaterfall_DispatchState(slot->func_id, obj);
    return NULL;
}

/* Update waterfall UV scroll, sinusoidal alpha pulse, actor pushback, and splash sprites */
void StageWaterfall_Math_0003(void *obj_ptr) {
    StageWaterfallObject *obj = obj_ptr;
    StageWaterfallRenderNode *render_node = obj->render_node;
    StageWaterfallMeshGroup *mesh_group = obj->mesh_group;
    const StageWaterfallConfig *cfg = obj->config;
    void *registry_raw = gLookupRecordCount;
    const StageWaterfallActorRegistry *registry = registry_raw;
    f32 uv_period;
    u16 frame_counter;
    s32 idx;

    if (WorldGen_Step_0034(obj, &render_node->pos) != 0) {
        obj->callback(obj);
        return;
    }

    if (cfg->flag_id != 0 && CoreObj_Leaf_0106(gWorkMem_0431, cfg->flag_id) != 0) {
        obj->callback(obj);
        return;
    }

    frame_counter = (u16)gGameState.state_field_052C;
    uv_period = (f32)(1 << mesh_group->uv_shift);
    for (idx = 0; idx < 2; idx++) {
        mesh_group->uv_offset[idx] = WorldGen_Leaf_0143(cfg->uv_scroll_speed[idx] * (f32)frame_counter, uv_period);
    }

    obj->wave_angle += WATERFALL_WAVE_ANGLE_STEP;
    mesh_group->alpha = (s16)(((f64)sins(obj->wave_angle) / 32768.0) * 32.0) + WATERFALL_ALPHA_BASE;
    render_node->mesh_state = WorldGen_Math_0127(mesh_group);

    StageWaterfall_Leaf_0005(obj);

    if (registry->count != 0) {
        s32 actor_count = registry->count;
        for (idx = 0; idx < actor_count; idx++) {
            StageWaterfallObject *actor = registry->slots[idx].actor;
            if (actor != NULL && actor->render_node != NULL) {
                StageWaterfall_Leaf_0006(obj, actor->render_node, 0);
            }
        }
    }

    if (((u16)gGameState.state_field_052C % 4) == 0) {
        Vec3f splash_pos;
        Vec3f splash_scale;
        s32 splash_color;
        void *sprite;

        splash_pos.x = (f32)((f64)cfg->splash_x + (WATERFALL_SPLASH_STEP_X * (f64)obj->splash_step));
        splash_pos.y = (f32)cfg->splash_y;
        splash_pos.z = sWaterfallSplashZOffsets[obj->splash_step] + (f32)cfg->splash_z;
        splash_scale.x = 4.0f;
        splash_scale.y = 4.0f;
        splash_scale.z = 4.0f;
        splash_color = (s32)((cfg->color_rgba & ~0xFFU) | 0xFFU);

        sprite = UiSprite_Step_0113(0x1E, 0x1E, &splash_pos, 0x20000000);
        if (sprite != NULL) {
            StageWaterfallSpriteCallback splash_cb = StageWaterfall_Leaf_0007;
            void *splash_cb_ptr = NULL;

            memcpy(&splash_cb_ptr, &splash_cb,
                   sizeof(splash_cb_ptr) < sizeof(splash_cb) ? sizeof(splash_cb_ptr) : sizeof(splash_cb));
            UiSprite_Math_0138(sprite, &splash_scale, 0x2000);
            UiSprite_Step_0144(sprite, splash_color, 0x800);
            UiSprite_Step_0147(sprite, 0xF);
            UiSprite_Step_0152(sprite, splash_cb_ptr);
        }

        obj->splash_step++;
        if (obj->splash_step >= WATERFALL_SPLASH_COUNT) {
            obj->splash_step = 0;
        }
    }
}

/* Stop waterfall ambient audio handle and invoke saved teardown callback */
void StageWaterfall_Step_0004(void *obj_ptr) {
    StageWaterfallObject *obj = obj_ptr;

    if (Archive_Step_0220(obj->archive_handle) != 0) {
        Archive_Step_0211(obj->archive_handle);
    }
    obj->saved_callback(obj);
}

/* Push the player downward and outward when inside the waterfall bounding volume */
s32 StageWaterfall_Leaf_0005(void *obj_ptr) {
    StageWaterfallObject *obj = obj_ptr;
    const StageWaterfallConfig *cfg = obj->config;
    void *player_node_raw = gGameState.state_field_2960;
    const StageWaterfallRenderNode *player_node = player_node_raw;
    void *player_motion_raw = NULL;
    StageWaterfallPlayerMotion *player_motion;
    f32 y_span;

    if (!StageWaterfall_PointInBounds(cfg, &player_node->pos)) {
        return 0;
    }

    memcpy(&player_motion_raw, &gGameState.state_field_2968,
           sizeof(player_motion_raw) < sizeof(gGameState.state_field_2968)
               ? sizeof(player_motion_raw)
               : sizeof(gGameState.state_field_2968));
    player_motion = player_motion_raw;
    player_motion->vel_y = WATERFALL_PLAYER_PUSH_VEL_Y;

    y_span = (f32)(cfg->y_max - cfg->y_min);
    player_motion->vel_z = (f32)((f64)(((f32)cfg->y_max - player_node->pos.y) / y_span) * WATERFALL_PLAYER_PUSH_SCALE_Z);
    return 1;
}

/* Push an actor node downward and outward when inside the waterfall bounding volume */
s32 StageWaterfall_Leaf_0006(void *obj_ptr, void *target_ptr, s32 unused) {
    StageWaterfallObject *obj = obj_ptr;
    StageWaterfallRenderNode *target = target_ptr;
    const StageWaterfallConfig *cfg = obj->config;
    f32 pos_y;
    f32 pos_z;
    f32 y_span;

    (void)unused;

    if (!StageWaterfall_PointInBounds(cfg, &target->pos)) {
        return 0;
    }

    pos_y = target->pos.y;
    pos_z = target->pos.z;
    target->pos.y = (f32)((f64)pos_y + WATERFALL_ACTOR_PUSH_DELTA_Y);
    y_span = (f32)(cfg->y_max - cfg->y_min);
    target->pos.z = (f32)((f64)pos_z + (WATERFALL_ACTOR_PUSH_SCALE_Z * (f64)(((f32)cfg->y_max - target->pos.y) / y_span)));
    return 1;
}

/* Per-frame update callback for waterfall splash sprites: rise, fade alpha, and expand */
void *StageWaterfall_Leaf_0007(void *sprite) {
    Vec3f pos_delta;
    Vec3f scale;
    s32 color;

    pos_delta.x = 0.0f;
    pos_delta.y = WATERFALL_SPLASH_VEL_Y;
    pos_delta.z = 0.0f;
    UiSprite_Math_0136(sprite, &pos_delta, 0x4000);

    color = UiSprite_Step_0143(sprite, 0x800);
    if ((color & 0xFF) != 0) {
        color -= 2;
    }
    UiSprite_Step_0144(sprite, color, 0x800);

    scale.x = WATERFALL_SPLASH_GROWTH;
    scale.y = WATERFALL_SPLASH_GROWTH;
    scale.z = WATERFALL_SPLASH_GROWTH;
    UiSprite_Math_0138(sprite, &scale, 0x2000);
    return NULL;
}

/* Return whether the waterfall progression gate flag is active */
s32 StageWaterfall_Leaf_0008(s32 unused) {
    (void)unused;

    if (CoreObj_Leaf_0106(gWorkMem_0431, WATERFALL_QUEST_GATE_ALT_FLAG) != 0) {
        return 1;
    }
    return 0;
}
