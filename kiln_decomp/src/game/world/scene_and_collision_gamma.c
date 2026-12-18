/* World scene-graph and collision burst effect spawner. */

#include "game_api.h"
#include "world/scene_and_collision_gamma.h"

#include <string.h>

static const u32 kColorDefaultA = 0xD3FFFFFFU;
static const u32 kColorAltCheck = 0xF5F5F7FFU;

static const WorldColGammaSpriteTemplate kTemplateBurstSmall = {
    { 0x49624212U, WORLD_COL_GAMMA_RGBA(0x80, 0x80, 0x00, 0xFF),
      WORLD_COL_GAMMA_RGBA(0x80, 0x00, 0x00, 0xFF), 0x3E19999AU, 0x3E19999AU,
      0x3E19999AU, 0x00030000U, 0x001E001EU, 0x18000096U, 0x00000000U }
};

static const WorldColGammaSpriteTemplate kTemplateBurstLarge = {
    { 0x49C34212U, 0xF5FF4FFFU, 0xFC0000FFU, 0x3E99999AU, 0x3E99999AU,
      0x3E99999AU, 0x00020000U, 0x0000000FU, 0x1800012CU, 0x00000000U }
};

static const f32 kModeScaleValues[3] = { 1.0f, 1.2f, 1.5f };
static const f32 kScaleSecondaryValues[3] = { 1.0f, 1.3f, 1.8f };
static const f32 kRadiusFactor = 0.6f;
static const f32 kMinScaleY = 0.0001f;
static const f32 kSpriteLiftY = 2.6f;
static const f32 kGravityHeavy = 9.8f;
static const f32 kDragLight = 0.05f;
static const f32 kDragFine = 0.03f;
static const f32 kFadeScale = 0.8f;
static const f64 kGroundProbeOffsetY = 0.6;
static const f32 kGroundDecayScale = 0.2f;
static const f64 kGroundDelayWeight = 0.2;
static const f32 kVfxRadiusScale = 1.3f;
static const f32 kVfxHeightSmall = 0.1f;

static s32 WorldColGamma_TryApplyGroundHit(
    const WorldColGammaCollisionResult *col,
    Vec3f *pos,
    WorldColGammaHitNode **out_node) {
    f32 dy;
    f32 abs_dy;

    if ((col->flags & 0x8800U) == 0U) {
        return 0;
    }

    if ((col->flags & 0x8000U) != 0U) {
        dy = col->dy_primary;
        abs_dy = (dy < 0.0f) ? -dy : dy;
        if (abs_dy < 20.0f) {
            pos->y += dy;
            if (out_node != NULL) {
                *out_node = col->hit_primary;
            }
            return 1;
        }
    }

    if ((col->flags & 0x800U) != 0U) {
        dy = col->dy_secondary;
        abs_dy = (dy < 0.0f) ? -dy : dy;
        if (abs_dy < 20.0f) {
            pos->y += dy;
            if (out_node != NULL) {
                *out_node = col->hit_secondary;
            }
            return 1;
        }
    }

    return 0;
}

static void WorldColGamma_ApplyVfxColors(
    WorldColGammaVfx *vfx,
    u32 base_color,
    u32 model_color,
    s16 default_timer,
    u16 default_flags) {
    vfx->flags_0A &= 0xFFFCU;
    if (base_color != model_color) {
        vfx->flags_0A = (u16)((vfx->flags_0A & 0xF9FFU) | 0x0A00U);
        vfx->timer_06 = 0x3E8;
        if (model_color == kColorAltCheck) {
            vfx->kind_02 = 0x10;
        }
    } else {
        u16 masked = (u16)((vfx->flags_0A & 0x8FFFU) | default_flags);
        vfx->timer_06 = default_timer;
        vfx->flags_0A = (u16)((masked & 0xF9FFU) | 0x0800U);
    }
}

void WorldCol_Math_0036(void *obj_ptr) {
    WorldColGammaObject *obj = obj_ptr;
    WorldColGammaModel *model = obj->model;
    void *sprite_handle;
    WorldColGammaContext *ctx;
    WorldColGammaSubState *sub;
    WorldColGammaModel *first_spawned = NULL;
    WorldColGammaModel *attached_model = NULL;
    u8 has_collision_hit = 0;
    u8 child_alpha_21 = 0;
    s32 sprite_count = 0;
    u32 burst_param = 0;
    f32 mode_scale_a = 0.0f;
    f32 mode_scale_b = 0.0f;
    f32 min_dy = 0.0f;
    f32 max_dy = 0.0f;
    Vec3f spawn_pos;
    Vec3f burst_scale;
    WorldColGammaCollisionResult col;
    const WorldColGammaSeg06Table *seg06;
    f32 speed_factor;
    f32 horiz_speed = 0.0f;
    f32 vert_speed = 0.0f;
    s16 rot_offset = 0;
    u32 idx;
    void *seg_raw = NULL;
    void *tmpl_raw = &gStaticData_0319;
    const WorldColGammaSpriteTemplate *tmpl_medium = tmpl_raw;
    f32 float_const = 0.0f;

    UiSprite_Step_0134(obj);
    sprite_handle = UiSprite_Step_0161(obj);
    if (sprite_handle == NULL) {
        UiSprite_Step_0154(obj);
        return;
    }

    ctx = CoreObj_Step_0067(sprite_handle, 0, 0x38, 0);
    if (ctx == NULL) {
        UiSprite_Step_0154(obj);
        return;
    }

    obj->callback = WorldCol_Leaf_0043;
    sub = &ctx->sub;
    sub->color_a = kColorDefaultA;
    sub->mode = model->param_28;
    if (model->color_a != kColorDefaultA) {
        sub->mode = 0;
    }

    model->rot.z = 0;
    model->rot.y = (s16)((u16)model->rot.y + 0xC000U);
    model->rot.x = model->rot.z;

    if (sub->mode == 0) {
        f32 scale = kModeScaleValues[0];
        sub->inner_radius = model->scale.y * 25.0f;
        sub->outer_radius = model->scale.y * 70.0f;
        sub->step_dist = 10.0f;
        sub->max_dist = 50.0f;
        child_alpha_21 = 0;
        sprite_count = 3;
        burst_param = 8;
        mode_scale_a = scale;
        mode_scale_b = scale;
        if (model->color_a == sub->color_a) {
            model->color_a = 0xD9FFD7FFU;
            model->color_b = 0x2000FFFFU;
            sub->color_a = 0xD9FFD7FFU;
        }
    } else if (sub->mode == 1) {
        f32 scale = kModeScaleValues[1];
        sub->inner_radius = (model->scale.y * 25.0f) * scale;
        sub->outer_radius = (model->scale.y * 70.0f) * scale;
        sub->step_dist = 10.0f;
        sub->max_dist = 50.0f;
        child_alpha_21 = 1;
        sprite_count = 5;
        burst_param = 6;
        mode_scale_a = scale;
        mode_scale_b = kScaleSecondaryValues[1];
        if (model->color_a == sub->color_a) {
            model->color_a = 0xFFF7DEFFU;
            model->color_b = 0xD223FFFFU;
            sub->color_a = 0xFFF7DEFFU;
        }
    } else if (sub->mode == 2) {
        f32 scale = kModeScaleValues[2];
        sub->inner_radius = (model->scale.y * 25.0f) * scale;
        sub->outer_radius = (model->scale.y * 70.0f) * scale;
        model->scale.x *= scale;
        sub->step_dist = 15.0f;
        sub->max_dist = 75.0f;
        child_alpha_21 = 1;
        sprite_count = 10;
        burst_param = 6;
        mode_scale_a = scale;
        mode_scale_b = kScaleSecondaryValues[2];
        if (model->color_a == sub->color_a) {
            model->color_a = 0xFFFFCFFFU;
            model->color_b = 0x37FFA2FFU;
            sub->color_a = 0xFFFFCFFFU;
        }
    }

    model->scale.z = model->scale.x;
    sub->state_1C = 3;
    sub->max_height_delta = 0.0f;
    sub->min_height_delta = 0.0f;

    memcpy(&seg_raw, &gWorkMem_0429, sizeof(seg_raw));
    seg06 = seg_raw;

    for (idx = 0; idx < 5U; idx++) {
        s32 collision_miss = 0;
        WorldColGammaHitNode *hit_node = NULL;
        u32 step_num = (idx + 1U) >> 1;
        s16 angle;
        WorldColGammaModel *child;
        s32 rand_val;
        f32 radius_val;

        if ((idx & 1U) != 0U) {
            angle = (s16)(model->rot.y - (s32)(step_num * 0x3333U) + 0x8000);
        } else {
            angle = (s16)(model->rot.y + (s32)(step_num * 0x3333U) + 0x8000);
        }

        Archive_Leaf_0097(&spawn_pos, &model->pos);
        spawn_pos.x += ((f32)coss((u16)angle) / 32768.0f) * sub->step_dist;
        spawn_pos.z += ((f32)sins((u16)(-angle)) / 32768.0f) * sub->step_dist;
        spawn_pos.x += ((f32)coss((u16)model->rot.y) / 32768.0f) * sub->step_dist;
        spawn_pos.z += ((f32)sins((u16)(-model->rot.y)) / 32768.0f) * sub->step_dist;

        GfxRender_Math_0090(&spawn_pos, &col);
        if (WorldColGamma_TryApplyGroundHit(&col, &spawn_pos, &hit_node) == 0) {
            collision_miss = 1;
        }

        child = CoreObj_Math_0131(0x210, model);
        if (child == NULL) {
            UiSprite_Step_0154(obj);
            return;
        }

        child->pad_74 = 0;
        if (hit_node != NULL && Memory_IsInArenaBounds(hit_node) != 0) {
            if ((hit_node->flags & 0x800) != 0) {
                if ((s16)gWorkMem_0445 == 0x14) {
                    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x17D) == 0) {
                        break;
                    }
                }
                has_collision_hit = 1;
                child->pad_74 = 1;
                child->hit_ref_98 = hit_node;
            }
        }

        speed_factor = (f32)burst_param * kRadiusFactor;
        SpriteEntity_InitFromTables(child, 0x16, 0x42400200);

        child->flags_00 = (u16)(child->flags_00 | 0x8000U);
        child->color_a = model->color_a;
        child->color_b = model->color_b;
        child->pos = spawn_pos;
        child->scale.x = model->scale.x * 25.0f;
        child->scale.z = model->scale.z * 25.0f;
        child->scale.y = kMinScaleY;

        child->param_28 = (s16)CoreObj_Leaf_0102((u16)(seg06->item_count - 2U));
        rand_val = CoreObj_Leaf_0102(0x7F) + 0x7F;
        child->pad_20 = (u8)rand_val;
        child->param_23 = (u8)rand_val;
        child->param_22 = (u8)(u32)(speed_factor * (f32)step_num);

        child->work_8C = 0;
        child->duration_90 = sub->inner_radius;
        child->alpha_21 = child_alpha_21;
        child->mode_A0 = 3;
        child->timer_96 = 0x12;
        child->range_9C = sub->inner_radius * mode_scale_b;

        radius_val = (f32)(u32)CoreObj_Leaf_0102(0x4B) + 37.5f;
        if (sub->color_a != model->color_a) {
            child->timer_94 = (s16)(u32)(radius_val * 0.5f);
        } else {
            child->timer_94 = (s16)(u32)radius_val;
        }

        if (collision_miss != 0) {
            child->active_flag_24 = 1;
            child->flags_00 = (u16)(child->flags_00 | 0x8000U);
            child->flags_02 = (u16)(child->flags_02 | 0x4000U);
        } else {
            child->active_flag_24 = 0;
            if (first_spawned == NULL) {
                first_spawned = child;
                max_dy = 0.0f;
                min_dy = 0.0f;
            } else {
                f32 dy = child->pos.y - first_spawned->pos.y;
                if (max_dy < dy) {
                    max_dy = dy;
                }
                if (dy < min_dy) {
                    min_dy = dy;
                }
            }
        }
    }

    sub->min_height_delta = min_dy;
    sub->max_height_delta = max_dy;
    burst_scale.x = model->scale.x;
    burst_scale.y = model->scale.z;
    burst_scale.z = model->scale.y;

    memcpy(&float_const, &kFloatConst_0276, sizeof(float_const));

    for (idx = 0; idx < (u32)sprite_count; idx++) {
        WorldColGammaSprite *sprite = NULL;
        WorldColGammaSpriteTemplate sprite_tmpl;
        f32 gravity = 0.0f;
        f32 drag = 0.0f;
        u32 sub_kind = idx % 5U;

        if (idx != 5U) {
            if (sub_kind == 0U) {
                sprite_tmpl = kTemplateBurstLarge;
                sprite_tmpl.words[0] |= 0x00100000U;
                sprite = UiSprite_Step_0115(0, 0x1A, &model->pos, NULL, &sprite_tmpl, 0x20000000);
                UiSprite_Step_0145(sprite, 1);
                burst_scale.x += burst_scale.x;
                burst_scale.y += burst_scale.y;
                burst_scale.z += burst_scale.z;
                if (sprite != NULL) {
                    attached_model = sprite->model;
                }
                if (attached_model != NULL) {
                    attached_model->pos.y += kSpriteLiftY;
                }
            } else if (sub_kind == 1U || sub_kind == 2U) {
                u16 rand_limit = (u16)(u32)(6.0f * mode_scale_a * 0.5f * 100.0f);
                sprite_tmpl = *tmpl_medium;
                sprite_tmpl.words[0] |= 0x00100000U;
                gravity = kGravityHeavy;
                drag = kDragLight;
                sprite = UiSprite_Step_0115(0, 0x1D, &model->pos, NULL, &sprite_tmpl, 0x20000000);
                UiSprite_Step_0145(sprite, 3);
                if (sub_kind == 1U) {
                    burst_scale.x *= 0.5f;
                    burst_scale.y *= 0.5f;
                    burst_scale.z *= 0.5f;
                    rot_offset = (s16)(model->rot.y + 0x800);
                } else {
                    rot_offset = (s16)(model->rot.y - 0x800);
                }
                vert_speed = (f32)((f64)(u32)CoreObj_Leaf_0102(rand_limit) / 100.0) + horiz_speed;
                horiz_speed = (f32)((f64)(u32)CoreObj_Leaf_0102(0xC8) / 100.0) + 2.0f;
            } else {
                u16 rand_limit = (u16)(u32)(4.5f * mode_scale_a * 0.5f * 100.0f);
                u16 timer_arg;
                sprite_tmpl = kTemplateBurstSmall;
                sprite_tmpl.words[0] |= 0x00100000U;
                gravity = kGravityHeavy;
                drag = kDragFine;
                sprite = UiSprite_Step_0115(0, 6, &model->pos, NULL, &sprite_tmpl, 0x20000000);
                UiSprite_Step_0151(sprite, 0x40, 0x80);
                UiSprite_Step_0151(sprite, 0x4000, 0x40);
                timer_arg = (u16)(u32)(float_const * kFadeScale);
                UiSprite_Step_0147(sprite, timer_arg);
                UiSprite_Step_0153(sprite);
                if (sub_kind == 3U) {
                    f32 doubled;
                    rot_offset = (s16)(model->rot.y + 0x3000);
                    vert_speed = (f32)((f64)(u32)CoreObj_Leaf_0102(rand_limit) / 100.0) + horiz_speed;
                    horiz_speed = (f32)((f64)(u32)CoreObj_Leaf_0102(0x50) / 100.0) + kFadeScale;
                    doubled = burst_scale.x + burst_scale.x;
                    burst_scale.x = doubled;
                    burst_scale.y = doubled;
                    burst_scale.z = doubled;
                } else {
                    rot_offset = (s16)(model->rot.y - 0x3000);
                    vert_speed = (f32)((f64)(u32)CoreObj_Leaf_0102(rand_limit) / 100.0) + horiz_speed;
                    horiz_speed = (f32)((f64)(u32)CoreObj_Leaf_0102(0x50) / 100.0) + kFadeScale;
                }
            }

            UiSprite_Math_0138(sprite, &burst_scale, 0x8000U);
            UiSprite_Step_0144(sprite, model->color_a, 0x800U);
            UiSprite_Step_0144(sprite, model->color_b, 0x400U);

            if (idx != 0U) {
                Vec3f vel;
                f32 two_val = 2.0f;
                s32 two_bits = 0;

                vel.x = ((f32)coss((u16)rot_offset) / 32768.0f) * horiz_speed;
                vel.y = vert_speed;
                vel.z = ((f32)sins((u16)(-rot_offset)) / 32768.0f) * horiz_speed;

                memcpy(&two_bits, &two_val, sizeof(two_bits));
                if (UiSprite_Math_0179(sprite, two_bits, gravity, drag, &vel, 0.0f) == NULL) {
                    UiSprite_Step_0154(sprite);
                }
            }
        }
    }

    for (idx = 0; idx < 5U; idx++) {
        f32 step_dist = sub->max_dist / 5.0f;
        s16 angle = (s16)(CoreObj_Leaf_0102(0x800) + model->rot.y - 0x200);
        f32 idx_f = (f32)idx;
        f32 radius = (sub->step_dist + sub->step_dist) + (step_dist * idx_f);
        Vec3f probe_pos;
        s32 collision_miss = 0;
        WorldColGammaModel *child;
        s32 rand_val;
        f32 base_val;

        probe_pos.x = (((f32)coss((u16)angle) / 32768.0f) * radius) + model->pos.x;
        probe_pos.y = (f32)((f64)model->pos.y + kGroundProbeOffsetY);
        probe_pos.z = (((f32)sins((u16)(-angle)) / 32768.0f) * radius) + model->pos.z;

        GfxRender_Math_0090(&probe_pos, &col);
        if (WorldColGamma_TryApplyGroundHit(&col, &probe_pos, NULL) == 0) {
            collision_miss = 1;
        }

        child = CoreObj_Math_0131(0x210, model);
        if (child == NULL) {
            UiSprite_Step_0154(obj);
            return;
        }

        SpriteEntity_InitFromTables(child, 0x16, 0x42400200);
        child->flags_00 = (u16)(child->flags_00 | 0x8000U);
        child->color_a = model->color_a;
        child->color_b = model->color_b;
        Archive_Leaf_0097(&child->pos, &probe_pos);

        child->scale.x = model->scale.x * 25.0f;
        child->scale.z = model->scale.z * 25.0f;
        child->scale.y = kMinScaleY;

        child->param_28 = (s16)CoreObj_Leaf_0102((u16)(seg06->item_count - 2U));
        rand_val = CoreObj_Leaf_0102(0x7F) + 0x7F;
        child->pad_20 = (u8)rand_val;
        child->param_23 = (u8)rand_val;
        child->param_22 = (u8)(u32)(idx_f * kRadiusFactor);
        child->alpha_21 = 0;
        child->timer_94 = 0x12;
        child->timer_96 = 3;
        child->work_8C = 0;

        base_val = sub->outer_radius;
        child->duration_90 = (f32)((f64)(base_val * kGroundDecayScale * 2.0f) +
                                   ((((f64)base_val * kGroundDelayWeight) * 3.0) / 5.0) * (f64)(4U - idx));

        if (collision_miss != 0) {
            child->active_flag_24 = 1;
            child->flags_00 = (u16)(child->flags_00 | 0x8000U);
            child->flags_02 = (u16)(child->flags_02 | 0x4000U);
        } else {
            child->active_flag_24 = 0;
        }
    }

    if (first_spawned != NULL && has_collision_hit == 0) {
        WorldColGammaVfx *vfx_a = GfxVfx_Step_0012(model, 1, 0x100);
        ctx->vfx_primary = vfx_a;
        sub->vfx_secondary = vfx_a;
        if (vfx_a != NULL) {
            WorldColGamma_ApplyVfxColors(vfx_a, sub->color_a, model->color_a, 0x64, 0x5000U);
            vfx_a->radius_60 = (sub->step_dist * kVfxRadiusScale) / model->scale.x;
            vfx_a->angle_4E = (s16)0x8000;
            vfx_a->height_64 = (f32)(((((f64)sub->step_dist + (f64)sub->step_dist) / (f64)model->scale.x) * 2.0) + 40.0);
            vfx_a->scale_54 = sub->step_dist / model->scale.x;
        }
    }

    {
        WorldColGammaVfx *vfx_b = GfxVfx_Step_0012(model, 1, 0x100);
        sub->vfx_tertiary = vfx_b;
        if (vfx_b != NULL) {
            WorldColGamma_ApplyVfxColors(vfx_b, sub->color_a, model->color_a, 0x7D0, 0x2000U);
            vfx_b->radius_60 = 75.0f;
            vfx_b->angle_52 = (s16)0xC000;
            vfx_b->height_64 = kVfxHeightSmall;
        }
    }

    sub->state_18 = 0;
    obj->parent_data->scale_y *= 3.0f;
    obj->parent_data->scale_x *= 3.0f;

    if (sub->color_a == model->color_a) {
        obj->parent_data->owner = obj;
    }

    if (sub->color_a == model->color_a && has_collision_hit == 0) {
        sub->state_1A = (s16)(u32)((f64)float_const * 3.0);
    } else {
        sub->state_1A = 0;
    }

    Archive_Math_0176(0x245U, &model->pos);
    obj->step_counter = (u8)(obj->step_counter + 1U);
}
