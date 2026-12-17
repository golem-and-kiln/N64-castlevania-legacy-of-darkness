/* Player spatial, orientation, and status flag query helpers. */

#include <string.h>

#include "game_api.h"
#include "player/player_common_epsilon.h"

static PlayerEpsilonObject *PlayerEpsilon_GetPrimaryObject(void) {
    PlayerEpsilonObject *obj = NULL;
    size_t copy_size = sizeof(gWorkMem_0459);

    if (sizeof(obj) < copy_size) {
        copy_size = sizeof(obj);
    }
    memcpy(&obj, &gWorkMem_0459, copy_size);
    return obj;
}

static PlayerEpsilonActor *PlayerEpsilon_GetPrimaryActor(void) {
    PlayerEpsilonActor *actor = NULL;
    size_t copy_size = sizeof(gWorkMem_0460);

    if (sizeof(actor) < copy_size) {
        copy_size = sizeof(actor);
    }
    memcpy(&actor, &gWorkMem_0460, copy_size);
    return actor;
}

s32 PlayerCore_Step_0131(void *target) {
    PlayerEpsilonObject *obj = PlayerEpsilon_GetPrimaryObject();

    if ((obj->flags_hi & 0x8000U) == 0U) {
        return GfxVfx_Math_0048(obj, target) != NULL;
    }
    return 0;
}

void PlayerCore_Leaf_0132(s32 arg) {
    (void)arg;
}

void PlayerCore_Math_0133(void *out_vec, s32 dir_mode) {
    PlayerEpsilonActor *actor = PlayerEpsilon_GetPrimaryActor();
    s16 yaw = actor->rot.y;
    u16 angle;
    s16 cos_val;
    s32 sin_val;

    switch (dir_mode) {
        case PLAYER_YAW_OFFSET_180:
            yaw = (s16)(s32)((f32)yaw - 32768.0f);
            break;
        case PLAYER_YAW_OFFSET_POS_90:
            yaw = (s16)(s32)((f32)yaw + 16384.0f);
            break;
        case PLAYER_YAW_OFFSET_NEG_90:
            yaw = (s16)(s32)((f32)yaw - 16384.0f);
            break;
        default:
            break;
    }

    angle = (u16)yaw;
    cos_val = (s16)coss(angle);
    sin_val = sins(angle);
    Archive_Leaf_0106(out_vec, (f32)cos_val / 32768.0f, 0.0f, (f32)(-sin_val) / 32768.0f);
}

void PlayerCore_Step_0134(s32 value) {
    PlayerEpsilonObject *obj = PlayerEpsilon_GetPrimaryObject();
    PlayerEpsilonActor *actor = obj->actor;

    if (actor != NULL) {
        PlayerCore_Leaf_0125(actor, value);
    }
}

s32 PlayerCore_Leaf_0135(void) {
    PlayerEpsilonObject *obj = PlayerEpsilon_GetPrimaryObject();
    PlayerEpsilonActor *actor = obj->actor;

    if (actor != NULL) {
        return (actor->flags_hi & 0x8000U) == 0U;
    }
    return 0;
}

s32 PlayerCore_Leaf_0136(void *node) {
    (void)node;
    return 0;
}

f32 PlayerCore_Leaf_0137(void) {
    return -1.0f;
}

s32 PlayerCore_Math_0138(void *out_pos) {
    Vec3f *pos = out_pos;
    PlayerEpsilonActor *actor = PlayerEpsilon_GetPrimaryActor();
    f32 height_offset = PlayerCore_Leaf_0137();

    if (height_offset >= 0.0f) {
        Archive_Leaf_0097(pos, &actor->pos);
        pos->y -= height_offset;
        return 1;
    }
    return 0;
}

s32 PlayerCore_Leaf_0139(void) {
    return 0;
}

s32 PlayerCore_Step_0140(void) {
    CvlStatusRecord *status = PlayerCore_Leaf_0130(PlayerEpsilon_GetPrimaryObject());

    if (status != NULL) {
        return (status->flags & 0x80000000U) != 0U;
    }
    return 1;
}

s32 PlayerCore_Step_0141(void) {
    CvlStatusRecord *status = PlayerCore_Leaf_0130(PlayerEpsilon_GetPrimaryObject());

    if (status != NULL) {
        return (status->flags & 0x2000U) != 0U;
    }
    return 0;
}

s32 PlayerCore_Step_0142(void) {
    CvlStatusRecord *status = PlayerCore_Leaf_0130(PlayerEpsilon_GetPrimaryObject());

    if (status != NULL) {
        return (status->flags & 0x200000U) != 0U;
    }
    return 1;
}

s16 PlayerCore_Leaf_0143(void) {
    return (s16)gWorkMem_0435;
}

f32 PlayerCore_Math_0144(void) {
    void *first = GfxModel_Leaf_0015(0);
    void *second = GfxModel_Leaf_0015(1);

    if ((first != NULL) && (second != NULL)) {
        Vec3f delta;

        Archive_Leaf_0096(&delta, first, second);
        delta.y = 0.0f;
        return Archive_Math_0093(&delta) * 30.0f;
    }
    return 0.0f;
}

void PlayerCore_Math_0145(void) {
    void *first = GfxModel_Leaf_0015(0);
    void *second = GfxModel_Leaf_0015(1);

    if ((first != NULL) && (second != NULL)) {
        (void)(Archive_Step_0092(first, second) * 30.0f);
    }
}

void PlayerCore_Math_0146(void *out_pos) {
    Vec3f *pos = out_pos;
    PlayerEpsilonActor *actor = PlayerEpsilon_GetPrimaryActor();
    s16 mode;

    Archive_Leaf_0097(pos, &actor->pos);
    mode = PlayerCore_Leaf_0143();
    if (mode == 1) {
        pos->y += 14.0;
    } else {
        pos->y += 18.0;
    }
}

void * PlayerCore_Step_0147(void *node) {
    if (PlayerCore_Leaf_0127(node) != 0) {
        return PlayerCore_Leaf_0130(node);
    }
    return NULL;
}

s32 PlayerCore_Step_0148(void *node, void *target) {
    PlayerEpsilonObject *obj = node;

    if (((obj->flags_hi & 0x8000U) == 0U) &&
        (PlayerCore_Leaf_0127(node) != 0) &&
        (GfxVfx_Math_0048(node, target) != NULL)) {
        return 1;
    }
    return 0;
}

s32 PlayerCore_Step_0149(void) {
    s32 result = 0;

    if (PlayerEpsilon_GetPrimaryObject() == NULL) {
        return 0;
    }
    if (PlayerCore_Step_0142() == 0) {
        return 0;
    }
    memcpy(&result, &gWorkMem_0312, sizeof(result));
    return result;
}

s32 PlayerCore_Leaf_0150(void *node) {
    PlayerEpsilonObject *obj = node;
    PlayerEpsilonActor *actor = obj->actor;

    if (actor != NULL) {
        return actor->rot.y + 0x4000;
    }
    return 0;
}

s32 PlayerCore_Step_0151(void *node, void *out_pos) {
    PlayerEpsilonObject *obj = node;
    PlayerEpsilonActor *actor = obj->actor;

    if (actor != NULL) {
        Archive_Leaf_0097(out_pos, &actor->pos);
        return 1;
    }
    return 0;
}

f32 PlayerCore_Leaf_0152(void *node) {
    PlayerEpsilonObject *obj = node;
    PlayerEpsilonSubInfo *sub = obj->sub_info;

    if (sub != NULL) {
        return (f32)sub->value_1c;
    }
    return 0.0f;
}

void PlayerCore_Math_0153(void *node, void *out_vec) {
    s32 raw_angle = PlayerCore_Leaf_0150(node);
    u16 angle = (u16)(raw_angle & 0xFFFF);
    s16 cos_val = (s16)coss(angle);
    s32 sin_val = sins(angle);

    Archive_Leaf_0106(out_vec, (f32)cos_val / 32768.0f, 0.0f, (f32)sin_val / 32768.0f);
}

s32 PlayerCore_Step_0154(void *node, void *target) {
    PlayerEpsilonObject *obj = node;

    return PlayerCore_Step_0148(obj->linked_obj, target);
}

s32 PlayerCore_Step_0155(void *node) {
    PlayerEpsilonObject *obj = node;
    CvlStatusRecord *status;

    if ((obj->flags_lo & 0x2U) == 0U) {
        return 0;
    }
    if ((obj->flags_lo & 0x10U) != 0U) {
        return 0;
    }
    status = PlayerCore_Step_0147(obj->linked_obj);
    if ((status != NULL) && ((status->flags & 0x80000000U) != 0U)) {
        return 0;
    }
    return 1;
}

s32 PlayerCore_Math_0156(void *vec_ptr) {
    Vec3f *vec = vec_ptr;

    return CoreObj_Math_0112(-vec->z, vec->x);
}
