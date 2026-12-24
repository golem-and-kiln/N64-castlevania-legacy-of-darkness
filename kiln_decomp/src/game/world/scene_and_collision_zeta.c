/*
 * Particle beam, tracking ribbon, and radial orb effect helpers for scene and collision objects.
 */

#include "game_api.h"
#include "world/scene_and_collision_zeta.h"

void WorldCol_Step_0057(void *node) {
    SceneAndCollisionWorldColSpriteNode *sprite = node;
    WorldColBeamData *data = UiSprite_Step_0162(node);
    s16 half_turn = 0x4000;
    Vec3s rot;

    if (data->flags & 8U) {
        half_turn = -0x4000;
    }
    if (sprite->target == NULL) {
        UiSprite_Step_0153(node);
        return;
    }

    rot.y = 0;
    rot.x = (data->flags & 2U) ? half_turn : 0;
    rot.z = (data->flags & 4U) ? half_turn : 0;

    if (GfxVfx_Math_0191(data, sprite->target) == 0) {
        if (data->flags & 0x80U) {
            UiSprite_Step_0154(node);
            return;
        }
        UiSprite_Step_0153(node);
        return;
    }

    if (!(data->flags & 0x10U)) {
        rot.x = 0;
        rot.z = 0;
    }
    UiSprite_Step_0137(node, &rot, 0x8000U);
}

void * WorldCol_Math_0058(void *pos_ptr, void *offset_ptr, void *scale_ptr, f32 lifetime, s32 preset_id, s32 mode, s32 extra_flags) {
    void *raw_presets = &gStaticData_0316;
    const WorldColEffectPreset *presets = raw_presets;
    WorldColEffectPreset preset = presets[preset_id];
    const Vec3f *pos = pos_ptr;
    const Vec3f *offset = offset_ptr;
    void *sprite;

    preset.flags |= (u32)extra_flags;
    sprite = UiSprite_Step_0115(0, (s16)preset_id, pos_ptr, NULL, &preset, 0x20800000);
    if (sprite != NULL) {
        WorldColBeamData *data = UiSprite_Step_0162(sprite);

        if (data != NULL) {
            UiSprite_Step_0152(sprite, WorldCol_Step_0057);
            data->owner = sprite;
            data->mode = (s8)mode;
            data->lifetime = lifetime;
            data->offset = *offset;
            data->blend_sum = (u8)(u32)(pos->x + offset->y + offset->z);
            Archive_Leaf_0097(&data->pos_14, pos_ptr);
            Archive_Leaf_0097(&data->pos_20, pos_ptr);
            Archive_Leaf_0097(&data->pos_2C, pos_ptr);
            UiSprite_Math_0138(sprite, scale_ptr, 0x8000U);
            data->state = 2;
        } else {
            UiSprite_Step_0154(sprite);
            sprite = NULL;
        }
    }
    return sprite;
}

void * WorldCol_Math_0059(void *pos_ptr, void *offset_ptr, f32 scale_val, f32 rate_mul, f32 lifetime, s32 flags, s32 preset_id, s32 mode, s32 extra_flags) {
    Vec3f scale_vec;
    void *sprite;

    scale_vec.x = scale_val;
    scale_vec.y = scale_val;
    scale_vec.z = scale_val;
    sprite = WorldCol_Math_0058(pos_ptr, offset_ptr, &scale_vec, lifetime, preset_id, mode, extra_flags);
    if (sprite != NULL) {
        WorldColBeamData *data = UiSprite_Step_0162(sprite);

        data->flags |= (u32)flags;
        if (rate_mul != 0.0f) {
            data->rate = scale_val * rate_mul * 10.0f;
        } else {
            data->flags |= 0x04000000U;
        }
    }
    return sprite;
}

void * WorldCol_Math_0060(void *pos_ptr, void *offset_ptr, f32 scale_val, f32 rate_mul, f32 lifetime, s32 flags, s32 preset_id, s32 mode) {
    return WorldCol_Math_0059(pos_ptr, offset_ptr, scale_val, rate_mul, lifetime, flags, preset_id, mode, 0);
}

void * WorldCol_Math_0061(void *pos_ptr, void *offset_ptr, void *scale_ptr, f32 rate_check, f32 lifetime, s32 flags, s32 preset_id, s32 mode, s32 extra_flags) {
    void *sprite = WorldCol_Math_0058(pos_ptr, offset_ptr, scale_ptr, lifetime, preset_id, mode, extra_flags);

    if (sprite != NULL) {
        WorldColBeamData *data = UiSprite_Step_0162(sprite);

        data->flags |= (u32)flags;
        if (rate_check == 0.0f) {
            data->flags |= 0x04000000U;
        }
    }
    return sprite;
}

void * WorldCol_Math_0062(void *pos_ptr, void *offset_ptr, void *scale_ptr, f32 rate_check, f32 lifetime, s32 flags, s32 preset_id, s32 mode) {
    return WorldCol_Math_0061(pos_ptr, offset_ptr, scale_ptr, rate_check, lifetime, flags, preset_id, mode, 0);
}

void * WorldCol_Math_0063(void *pos_ptr, s16 angle, f32 speed, f32 scale_val, f32 rate_mul, f32 lifetime, s32 flags, s32 preset_id, s32 mode, s32 extra_flags) {
    u16 angle_u16 = (u16)angle;
    Vec3f offset;
    Vec3f scale_vec;
    void *sprite;

    offset.x = ((f32)coss(angle_u16) / 32768.0f) * speed;
    offset.y = 0.0f;
    offset.z = -((f32)sins(angle_u16) / 32768.0f) * speed;

    scale_vec.x = scale_val;
    scale_vec.y = scale_val;
    scale_vec.z = scale_val;

    sprite = WorldCol_Math_0058(pos_ptr, &offset, &scale_vec, lifetime, preset_id, mode, extra_flags);
    if (sprite != NULL) {
        WorldColBeamData *data = UiSprite_Step_0162(sprite);

        data->flags |= (u32)flags;
        if (rate_mul != 0.0f) {
            data->rate = scale_val * rate_mul;
        } else {
            data->flags |= 0x04000000U;
        }
    }
    return sprite;
}

void * WorldCol_Math_0064(void *pos_ptr, s16 angle, f32 speed, f32 scale_val, f32 rate_mul, f32 lifetime, s32 flags, s32 preset_id, s32 mode) {
    return WorldCol_Math_0063(pos_ptr, angle, speed, scale_val, rate_mul, lifetime, flags, preset_id, mode, 0);
}

void * WorldCol_Math_0065(void *pos_ptr, void *offset_ptr, f32 scale_val, f32 rate_mul, f32 lifetime, s32 flags, s32 preset_id, s32 mode, s32 extra_flags) {
    Vec3f scale_vec;
    void *sprite;

    scale_vec.x = scale_val;
    scale_vec.y = scale_val;
    scale_vec.z = scale_val;
    sprite = WorldCol_Math_0058(pos_ptr, offset_ptr, &scale_vec, lifetime, preset_id, mode, extra_flags);
    if (sprite != NULL) {
        WorldColBeamData *data = UiSprite_Step_0162(sprite);

        data->flags |= (u32)flags;
        if (rate_mul != 0.0f) {
            data->rate = scale_val * rate_mul;
        } else {
            data->flags |= 0x04000000U;
        }
    }
    return sprite;
}

void * WorldCol_Math_0066(void *pos_ptr, void *offset_ptr, f32 scale_val, f32 rate_mul, f32 lifetime, s32 flags, s32 preset_id, s32 mode) {
    return WorldCol_Math_0065(pos_ptr, offset_ptr, scale_val, rate_mul, lifetime, flags, preset_id, mode, 0);
}

void WorldCol_Step_0067(void *pos_a, void *pos_b, void *holder_ptr) {
    WorldColModelNode *holder = holder_ptr;
    u32 vec_a[3];
    u32 vec_b[2];
    u32 mtx_buf[16];
    void *mat_src = holder->matrix_words;

    Archive_Leaf_0110(pos_a, pos_a, mat_src);
    CoreObj_Math_0089(mat_src, vec_a, vec_b);
    CoreObj_Math_0083(mtx_buf, vec_b);
    Archive_Leaf_0110(pos_b, pos_b, mtx_buf);
}

void WorldCol_Math_0068(void *node) {
    SceneAndCollisionWorldColSpriteNode *sprite = node;
    WorldColTrackData *data = UiSprite_Step_0162(node);
    WorldColModelNode *model = UiSprite_Step_0160(node);
    Vec3f *pos = &model->pos;
    Vec3f delta;
    f32 dist;

    if (sprite->target == NULL) {
        UiSprite_Step_0153(node);
        return;
    }

    Archive_Leaf_0096(&delta, data->target_pos, pos);
    dist = Archive_Step_0092(data->target_pos, pos);
    Archive_Math_0102(&delta, &delta);
    Archive_Leaf_0099(&delta, &delta, data->speed * dist);
    Archive_Leaf_0095(pos, pos, &delta);
}

void * WorldCol_Math_0069(void *parent_ptr, s16 preset_id, f32 speed, s16 alpha_pct, f32 scale) {
    SceneAndCollisionWorldColSpriteNode *parent_sprite = parent_ptr;
    WorldColModelNode *parent_model = UiSprite_Step_0160(parent_ptr);
    void *raw_presets = &gStaticData_0316;
    const WorldColEffectPreset *presets = raw_presets;
    WorldColEffectPreset preset = presets[preset_id];
    void *sprite;

    preset.flags |= parent_sprite->flags & 0x100000U;
    sprite = UiSprite_Step_0115(0, preset_id, &parent_model->pos, parent_ptr, &preset, 0x20800000);
    if (sprite != NULL) {
        WorldColTrackData *data = UiSprite_Step_0162(sprite);

        if (data != NULL) {
            WorldColModelNode *child_model;
            s32 color_1c;
            u8 base_alpha;
            f32 scaled_alpha;
            Vec3f scaled_vec;

            UiSprite_Step_0152(sprite, WorldCol_Math_0068);
            data->target_pos = &parent_model->pos;
            data->speed = speed;
            data->scale = scale;

            child_model = UiSprite_Step_0160(sprite);
            child_model->color_18 = UiSprite_Step_0143(parent_ptr, 0x800U);
            color_1c = UiSprite_Step_0143(parent_ptr, 0x400U);

            base_alpha = (u8)(color_1c & 0xFF);
            scaled_alpha = ((f32)base_alpha / 100.0f) * (f32)alpha_pct;
            if (scaled_alpha < 0.0f) {
                scaled_alpha = 0.0f;
            } else if (scaled_alpha > 255.0f) {
                scaled_alpha = 255.0f;
            }

            data->alpha = (s16)scaled_alpha;
            color_1c = (s32)(((u32)color_1c & ~0xFFU) | (u32)(u8)(u32)scaled_alpha);
            child_model->color_1C = color_1c;

            Archive_Leaf_0099(&scaled_vec, &parent_model->scale, scale);
            UiSprite_Math_0138(sprite, &scaled_vec, 0x8000U);
        } else {
            UiSprite_Step_0154(sprite);
            sprite = NULL;
        }
    }
    return sprite;
}

void WorldCol_Step_0070(void *node) {
    WorldCol_Math_0076(node);
}

s32 WorldCol_Step_0071(void *node) {
    return WorldCol_Leaf_0077(node);
}

void WorldCol_Step_0072(void *node) {
    WorldCol_Math_0075(node);
}

void WorldCol_Step_0073(void *node) {
    WorldCol_Leaf_0074(node);
}

void WorldCol_Leaf_0074(void *node) {
    SceneAndCollisionWorldColSpriteNode *sprite = node;
    WorldColModelNode *target = sprite->target;
    void *raw_a = &gStaticData_0361;
    void *raw_b = &gStaticData_0362;
    const Vec3f *src_a = raw_a;
    const Vec3f *src_b = raw_b;
    Vec3f vec_a = *src_a;
    Vec3f vec_b = *src_b;

    if (target == NULL) {
        UiSprite_Step_0154(node);
        return;
    }

    if ((sprite->age % 3U) == 0U) {
        f32 scale_mul = gStaticData_1036;
        u16 angle_a;
        u16 angle_b;
        void *child;

        UiSprite_Math_0136(node, &vec_a, 0x4000U);
        sprite->scale_vec.x *= scale_mul;
        sprite->scale_vec.y *= scale_mul;
        sprite->scale_vec.z *= scale_mul;

        angle_a = (u16)((sprite->age << 12) & 0xFFFFU);
        angle_b = (u16)(((sprite->age << 12) + 0x2000U) & 0xFFFFU);
        vec_b.x = (f32)(((f64)((f32)sins(angle_a) / 32768.0f)) * 3.5);
        vec_b.z = (f32)(((f64)((f32)sins(angle_b) / 32768.0f)) * 3.5);

        if (target->flags & 0x8000U) {
            child = UiSprite_Step_0113(0x1A, 0x1A, &target->alt_pos, 0x20000000);
        } else {
            child = UiSprite_Step_0113(0x1A, 0x1A, &target->pos, 0x20000000);
        }

        UiSprite_Math_0136(child, &vec_b, 0x4000U);
        UiSprite_Step_0144(child, target->color_18, 0x800U);
        UiSprite_Step_0144(child, target->color_1C, 0x400U);
        UiSprite_Math_0138(child, &sprite->scale_vec, 0x2000U);
        UiSprite_Step_0145(child, 1U);
    }
}

void WorldCol_Math_0075(void *node) {
    SceneAndCollisionWorldColSpriteNode *sprite = node;
    SceneAndCollisionWorldColOrbData *data = UiSprite_Step_0162(node);
    WorldColModelNode *target = sprite->target;
    s16 step_div = 0;
    u16 age;

    if (target == NULL) {
        UiSprite_Step_0154(node);
        return;
    }

    if ((sprite->flags & 8U) && (sprite->duration != 0U)) {
        u32 elapsed = (u32)(sprite->age - sprite->start_tick) & 0xFFFFU;
        step_div = (s16)(5.0f * ((f32)elapsed / (f32)sprite->duration));
    }

    age = sprite->age;
    if ((age % (step_div + 1)) == 0) {
        u8 kind = data->kind;
        u8 sub_kind = data->sub_kind;

        if (kind & 0x80U) {
            sub_kind = (u8)((sub_kind + target->step_index) & 0xFFU);
        }

        /* Variants 1 and 2 enable extra orb flags; 0 and remaining values use base variant */
        if ((kind & 7U) == 1U) {
            WorldCol_Step_0081(&target->pos, data->angle, sub_kind);
        } else if ((kind & 7U) == 2U) {
            WorldCol_Step_0082(&target->pos, data->angle, sub_kind);
        } else {
            WorldCol_Step_0080(&target->pos, data->angle, sub_kind);
        }
        age = sprite->age;
    }

    if ((age % 4U) == 0U) {
        u16 next_step = (u16)(target->step_index + 1U);

        target->step_index = next_step;
        if (next_step >= 8U) {
            target->step_index = next_step & 7U;
        }
    }
}

void WorldCol_Math_0076(void *node) {
    SceneAndCollisionWorldColSpriteNode *sprite = node;
    WorldColModelNode *target = sprite->target;
    SceneAndCollisionWorldColOrbData *data = UiSprite_Step_0162(node);
    void *raw_tbl = &gStaticData_0359;
    const f32 *scale_tbl = raw_tbl;
    u8 kind;
    f32 k;
    s32 base_angle;
    u16 trig_angle;
    f32 cos_val;
    s32 sin_raw;
    s16 age;

    if ((target == NULL) || (data == NULL)) {
        UiSprite_Step_0154(node);
        return;
    }

    kind = data->kind;
    k = scale_tbl[kind];
    base_angle = (s32)kind << 11;
    trig_angle = (u16)((base_angle + data->angle) & 0xFFFF);

    cos_val = (f32)coss(trig_angle) / 32768.0f;
    sin_raw = sins(trig_angle);
    age = (s16)sprite->age;

    target->pos.x += (f32)((f64)cos_val * 0.5);
    target->pos.y = (data->base_y - ((f32)(age * age) * k * gStaticData_1038)) + (gStaticData_1039 * (f32)age);
    target->scale.x *= gStaticData_1037;
    target->pos.z += (f32)((f64)(-((f32)sin_raw / 32768.0f)) * 0.5);
    target->scale.y *= gStaticData_1037;

    if ((data->flags & 1U) && (age == 3)) {
        if ((CoreObj_Leaf_0102(4) == 0) && (WorldCol_Leaf_0084(&target->pos, data->angle, data->sub_kind) != NULL)) {
            SceneAndCollisionWorldColOrbData *child_data = UiSprite_Step_0162(node);

            child_data->kind = data->kind;
            child_data->angle = data->angle;
            if (data->flags & 2U) {
                child_data->flags |= 2U;
            }
        }
    }
}

s32 WorldCol_Leaf_0077(void *node) {
    SceneAndCollisionWorldColSpriteNode *sprite = node;
    WorldColModelNode *target = sprite->target;
    SceneAndCollisionWorldColOrbData *data = UiSprite_Step_0162(node);
    void *raw_tbl = &gStaticData_0359;
    const f32 *scale_tbl = raw_tbl;
    void *raw_d0 = &gStaticData_1040;
    const f64 *d0 = raw_d0;
    u8 kind;
    f32 k;
    s32 base_angle;
    u16 trig_angle;
    f32 cos_val;
    s32 sin_raw;
    s16 age;
    f64 dx;
    f64 dz;

    if ((target == NULL) || (data == NULL)) {
        return UiSprite_Step_0154(node);
    }

    kind = data->kind;
    k = scale_tbl[kind];
    base_angle = (s32)kind << 11;
    trig_angle = (u16)((base_angle + data->angle) & 0xFFFF);

    cos_val = (f32)coss(trig_angle) / 32768.0f;
    sin_raw = sins(trig_angle);
    age = (s16)sprite->age;

    dx = (f64)cos_val * 0.5;
    dz = (f64)(-((f32)sin_raw / 32768.0f)) * 0.5;

    target->pos.x += (f32)dx;
    target->pos.y += (data->base_y - ((f32)(age * age) * k * gStaticData_1043)) + (gStaticData_1044 * (f32)age);
    target->pos.z += (f32)dz;
    target->scale.x = (f32)((f64)target->scale.x * (*d0));
    target->scale.y = (f32)((f64)target->scale.y * (*d0));

    return 0;
}

void * WorldCol_Step_0078(void *target_ptr, s16 angle, s32 kind, f32 scale, u8 sub_kind) {
    return WorldCol_Leaf_0079(target_ptr, angle, (u8)(kind & 0xFF), scale, sub_kind);
}

void * WorldCol_Leaf_0079(void *target_ptr, s16 angle, u8 kind, f32 scale, u8 sub_kind) {
    WorldColModelNode *src = target_ptr;
    void *base = UiSprite_Step_0114(0, 0, 0, NULL, NULL, 0x20800000);
    SceneAndCollisionWorldColSpriteNode *sprite = UiSprite_Step_0170(base, target_ptr);
    Vec3f pos;
    f32 scaled_time;
    SceneAndCollisionWorldColOrbData *data;
    WorldColModelNode *target;

    if (sprite == NULL) {
        return NULL;
    }

    if (src->flags & 0x8000U) {
        Archive_Leaf_0097(&pos, &src->alt_pos);
    } else {
        Archive_Leaf_0097(&pos, &src->pos);
    }

    UiSprite_Math_0136(sprite, &pos, 0x8000U);
    UiSprite_Step_0152(sprite, WorldCol_Step_0072);

    scaled_time = (f32)(s16)(kFloatConst_0276 * scale);
    UiSprite_Step_0150(sprite, (u16)(s16)(scaled_time * gStaticData_1045));
    UiSprite_Step_0147(sprite, (u16)(s16)(scaled_time * gStaticData_1046));

    data = UiSprite_Step_0162(sprite);
    if (data == NULL) {
        UiSprite_Step_0154(sprite);
        return NULL;
    }

    data->angle = angle;
    data->kind = kind;
    data->sub_kind = sub_kind;

    target = sprite->target;
    if (target != NULL) {
        target->step_index = 0;
    }
    return sprite;
}

void * WorldCol_Step_0080(void *pos_ptr, s16 angle, u8 sub_kind) {
    return WorldCol_Math_0083(pos_ptr, angle, sub_kind);
}

void * WorldCol_Step_0081(void *pos_ptr, s16 angle, u8 sub_kind) {
    void *sprite = WorldCol_Math_0083(pos_ptr, angle, sub_kind);
    SceneAndCollisionWorldColOrbData *data;

    if (sprite == NULL) {
        return NULL;
    }

    data = UiSprite_Step_0162(sprite);
    data->flags |= 1U;
    return sprite;
}

void * WorldCol_Step_0082(void *pos_ptr, s16 angle, u8 sub_kind) {
    void *sprite = WorldCol_Math_0083(pos_ptr, angle, sub_kind);
    SceneAndCollisionWorldColOrbData *data;

    if (sprite == NULL) {
        return NULL;
    }

    data = UiSprite_Step_0162(sprite);
    data->flags |= 3U;
    return sprite;
}
