/* Visual aura, lens-flare, and trail effect state machines for actors. */

#include "game_api.h"
#include "actor/entity_behavior_zeta.h"

#define ZETA_TRAIL_NODE_COUNT 15
#define ZETA_ANGLE_SCALE      0.005493164f
#define ZETA_EPSILON_ZERO     0.0000001
#define ZETA_CORE_SCALE_STEP  0.6
#define ZETA_CORE_GROW_RATE   0.05

static f32 zeta_read_frame_rate(void) {
    const void *raw = &gGameState;
    const ZetaGameStateHead *head = raw;

    return head->frame_rate;
}

static void *zeta_read_ptr_from_scalar(const void *scalar_global) {
    void *ptr = NULL;

    memcpy(&ptr, scalar_global, sizeof(u32));
    return ptr;
}

static f64 zeta_read_f64_or_fallback(const void *sym, size_t sym_size, f64 fallback) {
    f64 value = fallback;

    if (sym_size == sizeof(f64)) {
        memcpy(&value, sym, sizeof(value));
    }
    return value;
}

void ActorCore_Leaf_0063(void *obj_ptr) {
    ZetaEffectObj *obj = obj_ptr;
    ZetaEffectDataA *data = UiSprite_Step_0162(obj);

    if (!(data->flags & 1U)) {
        obj->phase++;
    }
}

void ActorCore_Leaf_0064(void *obj_ptr) {
    ZetaEffectObj *obj = obj_ptr;
    ZetaEffectDataA *data = UiSprite_Step_0162(obj);
    f32 frame_rate = zeta_read_frame_rate();
    u32 total_frames = (u32)(frame_rate * gStaticData_1279);
    f64 threshold;

    data->progress -= 1.0f / (f32)total_frames;
    if (data->flags & 1U) {
        u32 remaining_base = (u32)(frame_rate * gStaticData_1279);

        obj->phase = 1;
        obj->timer = (u16)(u32)((f32)remaining_base * data->progress);
        return;
    }

    threshold = zeta_read_f64_or_fallback(&gStaticData_1280, sizeof(gStaticData_1280), ZETA_EPSILON_ZERO);
    if ((f64)data->progress <= threshold) {
        data->progress = 0.0f;
        obj->timer = 0;
        obj->phase = 0;
    }
}

void *ActorCore_Leaf_0065(void *obj_ptr) {
    ZetaEffectObj *obj = obj_ptr;
    void *data = UiSprite_Step_0162(obj);

    obj->phase++;
    return data;
}

s32 ActorCore_Leaf_0066(void *obj_ptr) {
    ZetaEffectObj *obj = obj_ptr;
    ZetaEffectDataA *data = UiSprite_Step_0162(obj);
    ZetaFigNode *cam_fig;
    void *work_mem;
    Vec3f ray_dir;
    ZetaRayHit ray_hit;

    if (data->flags & 2U) {
        return 0;
    }

    work_mem = zeta_read_ptr_from_scalar(&gWorkMem_0490);
    if (PlayerCore_Math_0113(work_mem, &obj->fig->pos, 0) == 0) {
        return 0;
    }

    cam_fig = zeta_read_ptr_from_scalar(&gStaticData_1622);
    Archive_Leaf_0096(&ray_dir, &cam_fig->pos, &obj->fig->pos);
    GfxRender_Math_0095(&obj->fig->pos, &ray_dir, 0, 0, &ray_hit);
    if ((ray_hit.flags & 0x10000000U) && !(*ray_hit.surface_flags & 0x2000U)) {
        return 0;
    }

    if (data->flags & 4U) {
        Archive_Leaf_0096(&ray_dir, &obj->fig->pos, &cam_fig->pos);
        Archive_Math_0094(&ray_dir, &ray_dir, 300.0f);
        GfxRender_Math_0092(&obj->fig->pos, &ray_dir, 0, 0, &ray_hit);
        if ((ray_hit.flags & 0x20000000U) && !(*ray_hit.surface_flags & 0x2000U)) {
            return 0;
        }
    }

    return 1;
}

s32 ActorCore_Leaf_0067(void *obj_ptr) {
    ZetaEffectObj *obj = obj_ptr;
    ZetaEffectDataA *data = UiSprite_Step_0162(obj);
    ZetaFigNode *cam_fig = zeta_read_ptr_from_scalar(&gStaticData_1622);
    ZetaFigNode *child;
    Vec3f base_pos;

    CoreObj_Leaf_0011(&data->base_offset, &base_pos, sizeof(Vec3f));
    if (data->parent_fig != NULL) {
        if (data->parent_fig->flags & CVL_FLAG_HIGH_BIT16) {
            base_pos.x += data->parent_fig->world_pos.x;
            base_pos.y += data->parent_fig->world_pos.y;
            base_pos.z += data->parent_fig->world_pos.z;
        } else {
            base_pos.x += data->parent_fig->pos.x;
            base_pos.y += data->parent_fig->pos.y;
            base_pos.z += data->parent_fig->pos.z;
        }
    }
    CoreObj_Leaf_0011(&base_pos, &obj->fig->pos, sizeof(Vec3f));

    if (obj->phase != 0) {
        Vec3f cam_look;
        Vec3f to_obj;
        Vec3f scaled_look;
        Vec3f step_vec;
        s32 idx = 0;

        obj->fig->type_id &= 0x7FFFU;
        if (data->flags & 8U) {
            f32 metric;

            Archive_Leaf_0096(&cam_look, &cam_fig->scale, &cam_fig->pos);
            Archive_Leaf_0096(&to_obj, &obj->fig->pos, &cam_fig->pos);
            metric = (f32)Archive_Math_0105(&cam_look, &to_obj) * ZETA_ANGLE_SCALE;
            data->angle_metric = metric;
            if ((f64)metric < 12.0) {
                obj->fig->color0_alpha = (u8)(u32)((1.0 - ((f64)data->angle_metric / 12.0)) * 160.0 * (f64)data->progress);
            } else {
                obj->fig->color0_alpha = 0;
            }
        } else {
            obj->fig->color0_alpha = 0;
        }

        Archive_Leaf_0096(&cam_look, &cam_fig->scale, &cam_fig->pos);
        Archive_Leaf_0096(&to_obj, &obj->fig->pos, &cam_fig->pos);
        Archive_Math_0094(&scaled_look, &cam_look, Archive_Math_0093(&to_obj) * data->segment_scales[0]);
        scaled_look.x += cam_fig->pos.x;
        scaled_look.y += cam_fig->pos.y;
        scaled_look.z += cam_fig->pos.z;
        Archive_Leaf_0096(&step_vec, &scaled_look, &obj->fig->pos);
        step_vec.x /= 5.0f;
        step_vec.y /= 5.0f;
        step_vec.z /= 5.0f;

        for (child = obj->fig->first_child; child != NULL; child = child->next_sibling) {
            f32 index_f;
            f32 child_scale;

            idx++;
            index_f = (f32)idx;
            child->color1_alpha = (u8)(s32)(64.0f * data->progress);
            child->pos.x = (step_vec.x * index_f * 2.0f) + obj->fig->pos.x;
            child->pos.y = (step_vec.y * index_f * 2.0f) + obj->fig->pos.y;
            child->pos.z = (step_vec.z * index_f * 2.0f) + obj->fig->pos.z;
            child_scale = data->segment_scales[idx] * data->scale_base;
            child->scale.z = child_scale;
            child->scale.y = child_scale;
            child->scale.x = child_scale;
        }
    } else {
        obj->fig->type_id |= CVL_FLAG_HIGH_BIT16;
        for (child = obj->fig->first_child; child != NULL; child = child->next_sibling) {
            CoreObj_Leaf_0011(&obj->fig->pos, &child->pos, sizeof(Vec3f));
        }
    }

    return 0;
}

s32 ActorCore_Math_0068(void *owner_ptr) {
    ZetaEffectObj *owner = owner_ptr;
    const void *params_raw = &gStaticData_0316;
    const void *asset_ptr = &gStaticData_0296;
    ZetaSpriteParams sprite_params;
    ZetaEffectObj *sprite;
    ZetaEffectDataB *data;
    ZetaFigNode *core_fig;
    ZetaFigNode *trail_root;
    u32 seg_asset = 0;
    s32 i;
    s32 result = 0;

    memcpy(&sprite_params, params_raw, sizeof(sprite_params));
    sprite_params.words[0] |= 0x100000U;

    sprite = UiSprite_Step_0115(0, 0, &owner->owner_fig->pos, NULL, &sprite_params, 0x20800000);
    if (sprite == NULL) {
        return 0;
    }

    data = UiSprite_Step_0162(sprite);
    UiSprite_Step_0151(sprite, 2, 0x40U);
    if (data == NULL) {
        UiSprite_Step_0154(sprite);
        return 0;
    }

    sprite->fig->scale.z = 1.0f;
    sprite->fig->scale.y = 1.0f;
    sprite->fig->scale.x = 1.0f;
    UiSprite_Step_0152(sprite, ActorCore_Leaf_0069);

    core_fig = CoreObj_Math_0131(0x10, sprite->fig);
    data->core_fig = core_fig;
    if (core_fig == NULL) {
        UiSprite_Step_0154(sprite);
        return 0;
    }

    memcpy(&seg_asset, &asset_ptr, sizeof(seg_asset));
    seg_asset &= 0x00FFFFFFU;

    core_fig->type_id |= 0x8200U;
    core_fig->flags |= 0x10E0U;
    core_fig->dl_offset = CVL_SEG06_OFF_03C998;
    core_fig->render_param = 0xB2U;
    core_fig->seg_asset_ptr = seg_asset;
    CoreMath_Leaf_0187(core_fig, 0, -1);
    CoreMath_Leaf_0187(core_fig, 1, -0x7F01);
    CoreMath_Leaf_0187(core_fig, 2, 1);
    core_fig->scale.z = 0.5f;
    core_fig->scale.y = 0.5f;
    core_fig->scale.x = 0.5f;

    trail_root = CoreObj_Math_0131(0x1000, sprite->fig);
    data->trail_root = trail_root;
    if (trail_root == NULL) {
        UiSprite_Step_0154(sprite);
        return 0;
    }

    for (i = 0; i < ZETA_TRAIL_NODE_COUNT; i++) {
        ZetaFigNode *seg = CoreObj_Math_0131(0x10, data->trail_root);

        if (seg != NULL) {
            seg->dl_offset = CVL_SEG06_OFF_03C998;
            seg->type_id |= 0x200U;
            seg->flags |= 0x10E0U;
            seg->render_param = 0xB2U;
            seg->seg_asset_ptr = seg_asset;
            CoreMath_Leaf_0187(seg, 0, -0x7F01);
            CoreMath_Leaf_0187(seg, 1, -0x100);
            CoreMath_Leaf_0187(seg, 2, 1);
            seg->scale.z = gStaticData_1281;
            seg->scale.y = gStaticData_1281;
            seg->scale.x = gStaticData_1281;
        }
    }

    memcpy(&result, &sprite, sizeof(result));
    return result;
}

void *ActorCore_Leaf_0069(void *obj_ptr) {
    ZetaEffectObj *obj = obj_ptr;
    void *data = UiSprite_Step_0162(obj);
    const void *raw = &gStaticData_0412;
    const ZetaPhaseFn *phase_table = raw;

    phase_table[obj->phase](obj);
    return data;
}

s32 ActorCore_Leaf_0070(void *obj_ptr) {
    ZetaEffectObj *obj = obj_ptr;
    ZetaFigNode *root = zeta_read_ptr_from_scalar(&gWorkMem_0460);
    ZetaFigNode *n1 = root->first_child;
    ZetaFigNode *n2 = n1->first_child;
    ZetaFigNode *n3 = n2->first_child;
    ZetaFigNode *n2_sib = n2->next_sibling;
    ZetaFigNode *n3_sib = n3->next_sibling;
    void *bones_raw = &gWorkMem_0205;
    ZetaFigNode **bones = bones_raw;

    bones[0] = n3;
    bones[1] = n3_sib;
    bones[2] = n3_sib->first_child;
    bones[3] = n3_sib->first_child->first_child;
    bones[4] = n3_sib->next_sibling;
    bones[5] = n3_sib->next_sibling->first_child;
    bones[6] = n3_sib->next_sibling->first_child->first_child;
    bones[7] = n2;
    bones[8] = n1;
    bones[9] = n2_sib;
    bones[10] = n2_sib->first_child;
    bones[11] = n2_sib->first_child->first_child;
    bones[12] = n2_sib->next_sibling;
    bones[13] = n2_sib->next_sibling->first_child;
    bones[14] = n2_sib->next_sibling->first_child->first_child;
    bones[15] = NULL;

    obj->phase++;
    return 0;
}

s32 ActorCore_Math_0071(void *obj_ptr) {
    ZetaEffectObj *obj = obj_ptr;
    ZetaEffectDataB *data = UiSprite_Step_0162(obj);
    f32 frame_rate = zeta_read_frame_rate();
    ZetaFigNode *child;
    s32 idx = 0;

    ActorCore_Leaf_0076(obj);

    child = data->trail_root->first_child;
    if (child != NULL) {
        do {
            u32 max_frames = (u32)(frame_rate * gStaticData_1282);

            idx++;
            child->color1_alpha = (u8)(u32)(((f32)obj->timer / (f32)max_frames) * 128.0f);
            child = child->next_sibling;
        } while ((idx < ZETA_TRAIL_NODE_COUNT) && (child != NULL));
    }

    obj->timer++;
    if ((u32)obj->timer >= (u32)(frame_rate * gStaticData_1283)) {
        obj->timer = 0;
        obj->phase++;
    }

    return 0;
}

void ActorCore_Math_0072(void *obj_ptr) {
    ZetaEffectObj *obj = obj_ptr;
    ZetaEffectDataB *data = UiSprite_Step_0162(obj);
    ZetaFigNode *core_fig;
    u32 max_frames;
    f64 scale_mult;
    f32 scale;

    ActorCore_Leaf_0076(obj);
    ActorCore_Leaf_0077(obj);

    core_fig = data->core_fig;
    max_frames = (u32)(kFloatConst_0276 * gStaticData_1285);
    scale_mult = zeta_read_f64_or_fallback(&gStaticData_1284, sizeof(gStaticData_1284), ZETA_CORE_SCALE_STEP);
    scale = (f32)(((f64)obj->timer * scale_mult) / (f64)(f32)max_frames);
    core_fig->scale.z = scale;
    core_fig->scale.y = scale;
    core_fig->scale.x = scale;

    if (data->aura_sprite != NULL) {
        ActorCore_Leaf_0078(obj);
    }

    if (obj->timer == 0) {
        const void *params_raw = &gStaticData_0329;
        ZetaSpriteParams sprite_params;
        ZetaFigNode *root = zeta_read_ptr_from_scalar(&gWorkMem_0460);
        ZetaEffectObj *aura;

        memcpy(&sprite_params, params_raw, sizeof(sprite_params));
        sprite_params.words[0] |= 0x100000U;

        aura = UiSprite_Step_0115(0, 0, &root->first_child->first_child->world_pos, NULL, &sprite_params, 0x20000000);
        data->aura_sprite = aura;
        if (aura != NULL) {
            aura->fig->scale.z = gStaticData_1286;
            aura->fig->scale.y = gStaticData_1286;
            aura->fig->scale.x = gStaticData_1286;
            UiSprite_Step_0144(aura, -1, 0x800U);
            UiSprite_Step_0144(aura, 0xFF, 0x400U);
            UiSprite_Step_0147(aura, (u16)((u32)(kFloatConst_0276 / 5.0f) & 0xFFFFU));
            UiSprite_Step_0151(aura, 8, 0x40U);
            aura->fig->flags |= 0x10U;
            aura->fig->extra_ptr = &data->aura_sprite;
        }
    }

    obj->timer++;
    if ((u32)obj->timer >= (u32)(kFloatConst_0276 * gStaticData_1287)) {
        data->flags |= 1U;
        obj->timer = 0;
        obj->phase++;
    }
}

void ActorCore_Math_0073(void *obj_ptr) {
    ZetaEffectObj *obj = obj_ptr;
    ZetaEffectDataB *data = UiSprite_Step_0162(obj);

    ActorCore_Leaf_0076(obj);
    ActorCore_Leaf_0077(obj);

    if (data->aura_sprite != NULL) {
        ActorCore_Leaf_0078(obj);
    }

    if (data->flags & 2U) {
        ZetaFigNode *root = zeta_read_ptr_from_scalar(&gWorkMem_0460);
        Vec3f spawn_pos = root->first_child->first_child->world_pos;
        Vec3f particle_vel;
        ZetaParticleObj *particle;

        UiSprite_Step_0153(data->aura_sprite);
        particle_vel.x = 0.5f;
        particle_vel.y = 0.5f;
        particle_vel.z = 0.5f;
        particle = UiSprite_Step_0114(0, 0x22, 0x22, &spawn_pos, NULL, 0x20000000);
        if (particle != NULL) {
            UiSprite_Math_0138(particle, &particle_vel, 0x8000U);
            particle->scale.z = 1.5f;
            particle->scale.y = 1.5f;
            particle->scale.x = 1.5f;
            UiSprite_Step_0151(particle, 0x08000000, 0x80U);
            particle->duration = (u16)((s32)particle->duration / 4);
        }
        obj->phase++;
    }
}

void ActorCore_Math_0074(void *obj_ptr) {
    ZetaEffectObj *obj = obj_ptr;
    ZetaEffectDataB *data = UiSprite_Step_0162(obj);
    f32 frame_rate = zeta_read_frame_rate();
    ZetaFigNode *child;
    ZetaFigNode *core_fig;
    f32 phase_scale;
    f64 grow_rate;
    s32 idx = 0;

    ActorCore_Leaf_0076(obj);

    child = data->trail_root->first_child;
    if (child != NULL) {
        do {
            u32 max_frames = (u32)(frame_rate * gStaticData_1288);

            idx++;
            child->color1_alpha = (u8)(u32)((1.0f - ((f32)obj->timer / (f32)max_frames)) * 128.0f);
            child = child->next_sibling;
        } while ((idx < ZETA_TRAIL_NODE_COUNT) && (child != NULL));
    }

    ActorCore_Leaf_0077(obj);

    core_fig = data->core_fig;
    phase_scale = gStaticData_1289;
    if (core_fig->color1_alpha > 0U) {
        u32 fade_frames = (u32)(frame_rate * phase_scale) / 3U;

        core_fig->color1_alpha = (u8)(u32)((1.0f - ((f32)obj->timer / (f32)fade_frames)) * 255.0f);
    }

    grow_rate = zeta_read_f64_or_fallback(&gStaticData_1290, sizeof(gStaticData_1290), ZETA_CORE_GROW_RATE);
    core_fig->scale.z = (f32)((f64)core_fig->scale.z + grow_rate);
    core_fig->scale.y = core_fig->scale.z;
    core_fig->scale.x = core_fig->scale.z;

    if (data->aura_sprite != NULL) {
        ActorCore_Leaf_0078(obj);
        phase_scale = gStaticData_1291;
    }

    obj->timer++;
    if ((u32)obj->timer >= (u32)(frame_rate * phase_scale)) {
        obj->timer = 0;
        obj->phase++;
    }
}

s32 ActorCore_Leaf_0075(void *obj_ptr) {
    return UiSprite_Step_0154(obj_ptr);
}

void ActorCore_Leaf_0076(void *obj_ptr) {
    ZetaEffectDataB *data = UiSprite_Step_0162(obj_ptr);
    ZetaFigNode *child = data->trail_root->first_child;
    const void *bones_raw = &gWorkMem_0205;
    ZetaFigNode *const *bones = bones_raw;
    const void *scales_raw = &gStaticData_0409;
    const ZetaBoneScale *scales = scales_raw;
    const void *offsets_raw = &gStaticData_0410;
    const f32 *y_offsets = offsets_raw;
    s32 i;

    if (child != NULL) {
        f32 scale_factor = gStaticData_1292;

        for (i = 0; (i < ZETA_TRAIL_NODE_COUNT) && (child != NULL); i++) {
            ZetaFigNode *bone = bones[i];

            CoreMath_Step_0098(bone);
            child->pos.x = bone->world_pos.x;
            child->pos.y = y_offsets[i] + bone->world_pos.y;
            child->pos.z = bone->world_pos.z;
            child->scale.x = bone->scale.x * (scales[i].xz * scale_factor);
            child->scale.y = bone->scale.y * (scales[i].y * scale_factor);
            child->scale.z = bone->scale.z * (scales[i].xz * scale_factor);
            child = child->next_sibling;
        }
    }
}

void ActorCore_Leaf_0077(void *obj_ptr) {
    ZetaEffectDataB *data = UiSprite_Step_0162(obj_ptr);
    ZetaFigNode *core_fig = data->core_fig;
    void *player_ptr = gGameState.state_field_2960;
    ZetaFigNode *player_fig = player_ptr;
    ZetaFigNode *target = player_fig->first_child->first_child;
    ZetaFigNode *cam_fig = zeta_read_ptr_from_scalar(&gStaticData_1622);
    Vec3f dir;

    core_fig->type_id &= 0x7FFFU;
    core_fig->pos.x = target->world_pos.x;
    core_fig->pos.y = target->world_pos.y;
    core_fig->pos.z = target->world_pos.z;

    Archive_Leaf_0096(&dir, &cam_fig->pos, &core_fig->pos);
    Archive_Math_0094(&dir, &dir, 5.0f);
    core_fig->pos.x += dir.x;
    core_fig->pos.y += dir.y;
    core_fig->pos.z += dir.z;
}

void ActorCore_Leaf_0078(void *obj_ptr) {
    ZetaEffectDataB *data = UiSprite_Step_0162(obj_ptr);
    ZetaFigNode *aura_fig = data->aura_sprite->fig;
    void *player_ptr = gGameState.state_field_2960;
    ZetaFigNode *player_fig = player_ptr;
    ZetaFigNode *target = player_fig->first_child->first_child;

    aura_fig->pos.x = target->world_pos.x;
    aura_fig->pos.y = target->world_pos.y;
    aura_fig->pos.z = target->world_pos.z;
}
