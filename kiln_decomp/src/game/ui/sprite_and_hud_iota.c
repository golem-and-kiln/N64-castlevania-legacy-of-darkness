/* UI sprite/particle transform, spherical offset, and effect spawn helpers. */

#include "game_api.h"
#include "ui/sprite_and_hud_iota.h"

#define UI_IOTA_FLAG_ATTACHED    0x04000000U
#define UI_IOTA_FLAG_HIGH_BIT16  0x8000U
#define UI_IOTA_MODE_SET         0x8000U
#define UI_IOTA_MODE_ADD         0x4000U
#define UI_IOTA_MODE_MUL         0x2000U
#define UI_IOTA_FIG_SKIP_MASK    0x1008U
#define UI_IOTA_EFFECT_SPAWN_ARG 0x20000000
#define UI_IOTA_BASE_ANGLE       0x3BE0U
#define UI_IOTA_PRESET_BIT_0     0x01U /* sets primary=0x4FFFF5FF, secondary=0x0000FC80 */
#define UI_IOTA_PRESET_BIT_1     0x02U /* sets primary=0xFFF54FFF, secondary=0x00FC0080 */
#define UI_IOTA_PRESET_BIT_2     0x04U /* sets primary=0xF54FFFFF, secondary=0xFC000080 */
#define UI_IOTA_PRESET_BIT_3     0x08U /* sets primary=0xF5FF4FFF, secondary=0xFC000080 */
#define UI_IOTA_PRESET_BIT_4     0x10U /* sets primary=-1,         secondary=0xAA4EFFC0 */
#define UI_IOTA_PRESET_BIT_5     0x20U /* sets primary=0xFFF54FFF, secondary=0x70C0D080 */

static UiIotaRenderParams * UiSprite_Iota_GetRenderParams(void *node) {
    UiIotaSpriteObj *sprite = node;

    if (PoolObject_ValidateActive(node) == 0U) {
        return NULL;
    }
    return sprite->render_params;
}

static UiIotaTransform * UiSprite_Iota_GetTransform(void *node) {
    UiIotaSpriteObj *sprite = node;

    if (PoolObject_ValidateActive(node) == 0U) {
        return NULL;
    }
    return sprite->transform;
}

static void UiSprite_Iota_ApplyVec3Op(UiIotaVec3f *dst, f32 x, f32 y, f32 z, u16 mode) {
    switch (mode) {
    case UI_IOTA_MODE_ADD:
        dst->x += x;
        dst->y += y;
        dst->z += z;
        break;
    case UI_IOTA_MODE_MUL:
        dst->x *= x;
        dst->y *= y;
        dst->z *= z;
        break;
    case UI_IOTA_MODE_SET:
    default:
        dst->x = x;
        dst->y = y;
        dst->z = z;
        break;
    }
}

static f32 UiSprite_Iota_RandomSignedAxis(f32 bound) {
    s32 limit = (s32)((u32)(bound * 100.0f) & 0xFFFFU);
    f32 val = (f32)(u32)CoreObj_Leaf_0102(limit) / 100.0f;

    if (CoreObj_Leaf_0102(8) != 0) {
        val *= -1.0f;
    }
    return val;
}

/* Computes signed tangent scaling factor divided by 10 for directional sway. */
static f32 UiSprite_Iota_ComputeSwayFactor(u16 angle) {
    f32 sin_norm = (f32)(s16)sins(angle) / 32768.0f;
    f32 cos_norm = (f32)coss(angle) / 32768.0f;

    return (sin_norm / cos_norm) / 10.0f;
}

void * UiSprite_Math_0181(void *node, f32 value) {
    UiIotaRenderParams *params = UiSprite_Iota_GetRenderParams(node);

    if (params == NULL) {
        return NULL;
    }
    params->primary_scale = value;
    return node;
}

void * UiSprite_Math_0182(void *node, f32 value) {
    UiIotaRenderParams *params = UiSprite_Iota_GetRenderParams(node);

    if (params == NULL) {
        return NULL;
    }
    params->secondary_scale = value;
    return node;
}

void * UiSprite_Math_0183(void *node, f32 value) {
    UiIotaRenderParams *params = UiSprite_Iota_GetRenderParams(node);

    if (params == NULL) {
        return NULL;
    }
    params->intensity = value;
    return node;
}

void * UiSprite_Math_0184(void *node, void *vec) {
    UiIotaVec3f *src = vec;
    UiIotaRenderParams *params = UiSprite_Iota_GetRenderParams(node);

    if (params == NULL) {
        return NULL;
    }
    params->offset.x = src->x;
    params->offset.y = src->y;
    params->offset.z = src->z;
    return node;
}

void UiSprite_Step_0185(void *node, s32 preset_id, s32 param) {
    s32 color_primary = 0;
    s32 color_secondary = 0;

    switch ((u16)preset_id) {
    case UI_IOTA_PRESET_BIT_0:
        color_primary = (s32)0x4FFFF5FFU;
        color_secondary = (s32)0x0000FC80U;
        break;
    case UI_IOTA_PRESET_BIT_1:
        color_primary = (s32)0xFFF54FFFU;
        color_secondary = (s32)0x00FC0080U;
        break;
    case UI_IOTA_PRESET_BIT_2:
        color_primary = (s32)0xF54FFFFFU;
        color_secondary = (s32)0xFC000080U;
        break;
    case UI_IOTA_PRESET_BIT_3:
        color_primary = (s32)0xF5FF4FFFU;
        color_secondary = (s32)0xFC000080U;
        break;
    case UI_IOTA_PRESET_BIT_4:
        color_primary = -1;
        color_secondary = (s32)0xAA4EFFC0U;
        break;
    case UI_IOTA_PRESET_BIT_5:
        color_primary = (s32)0xFFF54FFFU;
        color_secondary = (s32)0x70C0D080U;
        break;
    default:
        break;
    }
    UiSprite_Step_0186(node, 6, 0x33, color_primary, color_secondary, (u16)param);
}

void UiSprite_Step_0186(void *node, s16 pos_x, s16 pos_y, s32 color_primary, s32 color_secondary, u16 param) {
    CvlFigureNode *cur = node;

    while (cur != NULL) {
        if (cur->next_sibling != NULL) {
            UiSprite_Step_0186(cur->next_sibling, pos_x, pos_y, color_primary, color_secondary, param);
        }
        if ((cur->type_id & UI_IOTA_FIG_SKIP_MASK) == 0U) {
            void *spawned = UiSprite_Step_0114(0, pos_x, pos_y, NULL, NULL, UI_IOTA_EFFECT_SPAWN_ARG);
            void *attached = UiSprite_Step_0170(spawned, cur);

            if (attached != NULL) {
                UiSprite_Step_0144(attached, color_primary, 0x800U);
                UiSprite_Step_0144(attached, color_secondary, 0x400U);
                if (param != 0U) {
                    UiSprite_Step_0150(attached, param);
                }
            }
        }
        cur = cur->first_child;
    }
}

void * UiSprite_Leaf_0187(void *owner_node, void *target_transform, s32 unused_flag, void *fallback_pos) {
    UiIotaSpriteObj *owner = owner_node;
    UiIotaTransform *target = target_transform;
    UiIotaDrawInstance *instance;

    (void)unused_flag;
    if (target != NULL) {
        if ((owner->flags | UI_IOTA_FLAG_HIGH_BIT16) != 0U) {
            instance = UiSprite_Step_0113(0, 0, &target->alt_pos, UI_IOTA_EFFECT_SPAWN_ARG);
        } else {
            instance = UiSprite_Step_0113(0, 0, &target->pos, UI_IOTA_EFFECT_SPAWN_ARG);
        }
    } else {
        instance = UiSprite_Step_0113(0, 0, fallback_pos, UI_IOTA_EFFECT_SPAWN_ARG);
    }
    if (instance != NULL) {
        UiSprite_Step_0152(instance, UiSprite_Leaf_0188);
        instance->owner = owner_node;
    }
    return instance;
}

void UiSprite_Leaf_0188(void *node) {
    UiIotaSpriteObj *sprite = node;
    UiIotaTransform *transform = sprite->transform;

    if (transform == NULL) {
        UiSprite_Step_0154(node);
        return;
    }
    if (sprite->spawn_count >= 2U) {
        UiSprite_Step_0113(0x1A, 0x1A, &transform->pos, UI_IOTA_EFFECT_SPAWN_ARG);
        UiSprite_Step_0154(node);
    }
}

void UiSprite_Leaf_0189(void *node) {
    UiIotaDrawInstance *instance = node;

    if ((instance->flags & UI_IOTA_FLAG_ATTACHED) != 0U && instance->owner != NULL) {
        instance->owner = NULL;
    }
}

s32 UiSprite_Math_0190(f32 radius, void *unused_ctx, void *out_vec) {
    UiIotaVec3f *out = out_vec;
    f32 rand_y = UiSprite_Iota_RandomSignedAxis(radius);
    f32 rem_radius = __osSdkHelper_118((radius * radius) - (rand_y * rand_y));
    f32 rand_x = UiSprite_Iota_RandomSignedAxis(rem_radius);
    f32 rand_z = __osSdkHelper_118((rem_radius * rem_radius) - (rand_x * rand_x));

    (void)unused_ctx;
    if (CoreObj_Leaf_0102(8) != 0) {
        rand_z *= -1.0f;
    }
    out->x = rand_x;
    out->y = rand_y;
    out->z = rand_z;
    return 0;
}

void UiSprite_Math_0191(f32 radius, void *src_pos, void *dst_pos) {
    UiIotaVec3f *src = src_pos;
    UiIotaVec3f *dst = dst_pos;
    UiIotaVec3f offset;

    UiSprite_Math_0190(radius, src_pos, &offset);
    dst->x = offset.x + src->x;
    dst->y = offset.y + src->y;
    dst->z = offset.z + src->z;
}

void UiSprite_Leaf_0192(void *node, void *base_pos, void *scale_vec, s32 mode) {
    UiIotaDrawInstance *instance = node;
    UiIotaVec3f *base = base_pos;
    UiIotaVec3f *scale = scale_vec;
    UiIotaVec3f target_pos = {0.0f, 0.0f, 0.0f};
    u16 dir_mode = (u16)mode;

    if ((instance->flags & UI_IOTA_FLAG_ATTACHED) == 0U) {
        return;
    }

    if (dir_mode == 1U || dir_mode == 2U || dir_mode == 4U || dir_mode == 8U) {
        u16 prod = (u16)(instance->anim_frame * instance->angle_rate);
        u16 angle = (dir_mode == 1U || dir_mode == 4U) ? (u16)(UI_IOTA_BASE_ANGLE - prod) : prod;
        f32 factor = UiSprite_Iota_ComputeSwayFactor(angle);
        f32 sign = (dir_mode == 1U || dir_mode == 8U) ? -1.0f : 1.0f;

        target_pos.x = base->x + (sign * factor * scale->x);
        target_pos.y = base->y + (sign * factor * scale->y);
        target_pos.z = base->z + (sign * factor * scale->z);
    }

    UiSprite_Math_0136(node, &target_pos, UI_IOTA_MODE_SET);
}

void UiSprite_Leaf_0193(void) {
}

s32 UiSprite_Math_0194(void *node, f32 x, f32 y, f32 z, u16 mode) {
    UiIotaTransform *transform = UiSprite_Iota_GetTransform(node);

    if (transform != NULL) {
        UiSprite_Iota_ApplyVec3Op(&transform->pos, x, y, z, mode);
    }
    return 0;
}

s32 UiSprite_Step_0195(void *node, s16 rx, s16 ry, s16 rz, u16 mode) {
    UiIotaTransform *transform = UiSprite_Iota_GetTransform(node);

    if (transform == NULL) {
        return 0;
    }

    switch (mode) {
    case UI_IOTA_MODE_ADD:
        transform->rot.x = (s16)(transform->rot.x + rx);
        transform->rot.y = (s16)(transform->rot.y + ry);
        transform->rot.z = (s16)(transform->rot.z + rz);
        break;
    case UI_IOTA_MODE_SET:
    default:
        transform->rot.x = rx;
        transform->rot.y = ry;
        transform->rot.z = rz;
        break;
    }
    return 0;
}

s32 UiSprite_Math_0196(void *node, f32 sx, f32 sy, f32 sz, u16 mode) {
    UiIotaTransform *transform = UiSprite_Iota_GetTransform(node);

    if (transform != NULL) {
        UiSprite_Iota_ApplyVec3Op(&transform->scale, sx, sy, sz, mode);
    }
    return 0;
}

void UiSprite_Leaf_0197(void *from_vec, void *to_vec, void *out_pitch, void *out_yaw) {
    UiIotaVec3f *from = from_vec;
    UiIotaVec3f *to = to_vec;
    s16 *pitch = out_pitch;
    s16 *yaw = out_yaw;
    f32 dx = from->x - to->x;
    f32 dz = from->z - to->z;
    f32 dist;
    f32 abs_dy;
    f32 horiz_dist;
    s16 pitch_angle;

    if ((f64)dx == 0.0 && (f64)dz == 0.0) {
        *yaw = 0;
    } else {
        *yaw = CoreObj_Math_0112(dx, dz);
    }

    dist = Archive_Step_0092(to_vec, from_vec);
    abs_dy = (from->y < to->y) ? -(from->y - to->y) : (from->y - to->y);
    horiz_dist = __osSdkHelper_118((dist * dist) - (abs_dy * abs_dy));
    pitch_angle = CoreObj_Math_0112(abs_dy, horiz_dist);
    *pitch = (to->y <= from->y) ? (s16)(-pitch_angle) : pitch_angle;
}

void UiSprite_Math_0198(void *out_vec, f32 radius, s16 pitch, u16 yaw) {
    UiIotaVec3f *out = out_vec;
    f32 y = ((f32)sins((u16)pitch) / 32768.0f) * radius;
    f32 horiz_radius = __osSdkHelper_118((radius * radius) - (y * y));

    out->y = y;
    out->x = ((f32)sins(yaw) / 32768.0f) * horiz_radius;
    out->z = ((f32)coss(yaw) / 32768.0f) * horiz_radius;
}

void UiSprite_Leaf_0199(s32 param) {
    (void)param;
}

void UiSprite_Leaf_0200(s32 param) {
    (void)param;
}

void UiSprite_Leaf_0201(s32 param) {
    (void)param;
}

void UiSprite_Leaf_0202(s32 param) {
    (void)param;
}

void UiSprite_Leaf_0203(s32 param) {
    (void)param;
}

void UiSprite_Leaf_0204(s32 param) {
    (void)param;
}

void UiSprite_Leaf_0205(s32 param) {
    (void)param;
}

void UiSprite_Leaf_0206(s32 param) {
    (void)param;
}
