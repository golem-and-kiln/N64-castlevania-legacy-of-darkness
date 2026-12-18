/* Coffin crypt sliding lid stage object, physics, and dust/debris particle effects. */

#include <string.h>

#include "game_api.h"
#include "stages/stage_coffin_crypt.h"

static const Vec3f sCoffinCoverStartPos = { 143.0f, 24.0f, -566.0f };
static const Vec3f sCoffinCoverResetPos = { 54.0f, 0.0f, -412.0f };
static const s16 sCoffinSigns[2] = { 1, -1 };

static void *CoffinSegOffsetToPtr(u32 seg_offset) {
    void *ptr = NULL;
    size_t copy_len = sizeof(seg_offset) < sizeof(ptr) ? sizeof(seg_offset) : sizeof(ptr);

    memcpy(&ptr, &seg_offset, copy_len);
    return ptr;
}

static void *CoffinFnToPtr(CoffinSpriteCallback fn) {
    void *ptr = NULL;
    size_t copy_len = sizeof(fn) < sizeof(ptr) ? sizeof(fn) : sizeof(ptr);

    memcpy(&ptr, &fn, copy_len);
    return ptr;
}

static f64 CoffinRandomSignedSpread(f64 scale) {
    u16 mag = (u16)CoreObj_Leaf_0102(0x2710);
    s16 sign = sCoffinSigns[CoreObj_Leaf_0102(2)];

    return (f64)sign * ((f64)mag * 0.0001 * scale);
}

static f32 CoffinRandomUnit(void) {
    u32 raw = (u32)CoreObj_Leaf_0102(0x2710);

    return (f32)raw;
}

static void CoffinSpawnDebrisBurst(CoffinCryptFigure *fig, s32 count, f64 spread_scale) {
    void *debris_update = CoffinFnToPtr(StageCoffinCrypt_Leaf_0008);
    s32 i;

    for (i = 0; i < count; i++) {
        Vec3f spawn_pos;
        f64 dx = CoffinRandomSignedSpread(spread_scale);
        void *sprite;

        spawn_pos.x = fig->pos.x + dx;
        spawn_pos.y = fig->pos.y;
        spawn_pos.z = fig->pos.z;
        sprite = UiSprite_Step_0114(0, 0x1E, 0x1E, &spawn_pos, NULL, 0x20800000);
        if (sprite != NULL) {
            CoffinParticleVel *vel = UiSprite_Step_0162(sprite);

            if (vel == NULL) {
                UiSprite_Step_0154(sprite);
            } else {
                f32 scale_val = (CoffinRandomUnit() * 0.0001 * 0.3) + 0.1;
                Vec3f scale_vec;
                u16 vz_rand;
                s16 vz_sign;

                scale_vec.x = scale_val;
                scale_vec.y = scale_val;
                scale_vec.z = scale_val;
                UiSprite_Math_0138(sprite, &scale_vec, 0x8000);

                vel->vel.x = (CoffinRandomUnit() * 0.0001 * 1.5) + 1.0;
                vel->vel.y = (CoffinRandomUnit() * 0.0001 * 1.5) + 1.0;

                vz_rand = (u16)CoreObj_Leaf_0102(0x2710);
                vz_sign = sCoffinSigns[CoreObj_Leaf_0102(2)];
                vel->vel.z = (f64)vz_sign * (1.0 + ((f64)vz_rand * 0.0001 * 1.5));

                if (dx < 0.0f) {
                    vel->vel.x *= -1.0f;
                }
                UiSprite_Step_0152(sprite, debris_update);
            }
        }
    }
}

void * StageCoffinCrypt_Leaf_0001(void *arg) {
    CoffinCryptObject *obj = arg;
    s16 depth = obj->state_depth + 1;

    obj->state_depth = depth;
    obj->state_stack[depth].counter++;
    switch (obj->state_stack[depth].state) {
        case COFFIN_ROOT_PHASE_0:
            StageCoffinCrypt_Math_0002(obj);
            break;
        case COFFIN_ROOT_PHASE_1:
            StageCoffinCrypt_Step_0003(obj);
            break;
        default:
            break;
    }
    obj->state_depth--;
    return NULL;
}

void StageCoffinCrypt_Math_0002(void *arg) {
    CoffinCryptObject *obj = arg;
    void *raw_gs = &gGameState;
    const CoffinGameStateView *gs = raw_gs;
    void *dlist_ptr = CoffinSegOffsetToPtr(CVL_SEG06_OFF_00F368);
    CoffinCryptFigure *fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    u16 flags;

    obj->figure = fig;
    flags = fig->flags | 0x100;
    fig->flags = flags;
    fig->dlist_offset = dlist_ptr;
    fig->flags = flags | 0x800;
    fig->work_mem = (s32)gWorkMem_0473;
    fig->world_handle = WorldGen_Step_0104(dlist_ptr, (s32)gWorkMem_0473, 1);
    fig->draw_flags = gs->draw_flags;
    fig->map_color = gs->map_color;
    fig->pos = sCoffinCoverStartPos;
    obj->flags_lo |= 0x1000;
    obj->room_handle = WorldGen_Step_0103(fig->dlist_offset, fig->work_mem);
    WorldGen_Step_0123(obj);
    obj->saved_callback = obj->callback;
    obj->callback = StageCoffinCrypt_Step_0011;
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void * StageCoffinCrypt_Step_0003(void *arg) {
    CoffinCryptObject *obj = arg;
    CoffinCryptFigure *fig = obj->figure;
    void *raw_gs = &gGameState;
    const CoffinGameStateView *gs = raw_gs;
    s16 depth;

    if (WorldGen_Step_0034(obj, &obj->room_link->state_word) != 0) {
        obj->callback(obj);
        return NULL;
    }

    fig->draw_flags = gs->draw_flags;
    fig->map_color = gs->map_color;
    if (obj->state_flag == -1) {
        obj->state_flag = 0;
        Archive_Step_0184(0x816A);
        Archive_Step_0184(0x816B);
        Archive_Step_0184(0x816C);
        Archive_Step_0184(0x816D);
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 4);
    }

    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    obj->state_stack[depth].counter++;
    switch (obj->state_stack[depth].state) {
        case COFFIN_SUBSTATE_0:
            StageCoffinCrypt_Leaf_0004(obj);
            break;
        case COFFIN_SUBSTATE_1:
            StageCoffinCrypt_Leaf_0005(obj);
            break;
        case COFFIN_SUBSTATE_2:
            StageCoffinCrypt_Math_0007(obj);
            break;
        case COFFIN_SUBSTATE_3:
            StageCoffinCrypt_Math_0009(obj);
            break;
        case COFFIN_SUBSTATE_4:
            StageCoffinCrypt_Leaf_0010(obj);
            break;
        case COFFIN_SUBSTATE_5: {
            s32 obj_bits = 0;
            size_t copy_len = sizeof(obj_bits) < sizeof(obj) ? sizeof(obj_bits) : sizeof(obj);

            memcpy(&obj_bits, &obj, copy_len);
            WorldDoor_Leaf_0004(obj_bits);
            break;
        }
        default:
            break;
    }
    obj->state_depth--;
    return NULL;
}

void StageCoffinCrypt_Leaf_0004(void *arg) {
    CoffinCryptObject *obj = arg;
    CoffinCryptFigure *fig = obj->figure;

    if (obj->state_flag == 6) {
        obj->state_flag = 0;
        Archive_Math_0176(0x16A, &fig->pos);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageCoffinCrypt_Leaf_0005(void *arg) {
    CoffinCryptObject *obj = arg;
    CoffinCryptFigure *fig = obj->figure;
    s16 jitter = (s16)CoreObj_Leaf_0102(0x16C);
    u32 next_count;
    u32 mod_count;

    fig->rot.z = jitter;
    fig->rot.y = jitter;
    fig->rot.x = jitter;
    if (CoreObj_Leaf_0102(2) == 0) {
        Vec3f smoke_pos;
        void *sprite;

        smoke_pos.x = CoffinRandomSignedSpread(30.0) + fig->pos.x;
        smoke_pos.y = fig->pos.y;
        smoke_pos.z = CoffinRandomSignedSpread(30.0) + fig->pos.z;
        sprite = UiSprite_Step_0114(0, 0x1E, 0x1E, &smoke_pos, NULL, 0x20000000);
        if (sprite != NULL) {
            f32 scale_val = (CoffinRandomUnit() * 0.0001 * 0.3) + 0.1;

            smoke_pos.x = scale_val;
            smoke_pos.y = scale_val;
            smoke_pos.z = scale_val;
            UiSprite_Math_0138(sprite, &smoke_pos, 0x8000);
            UiSprite_Step_0152(sprite, CoffinFnToPtr(StageCoffinCrypt_Leaf_0006));
        }
    }

    next_count = obj->frame_counter + 1;
    mod_count = next_count % 90;
    obj->frame_counter = next_count;
    obj->frame_counter = mod_count;
    if (mod_count == 0) {
        Archive_Math_0176(0x16B, &fig->pos);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageCoffinCrypt_Leaf_0006(void *arg) {
    CoffinSpriteData *sprite = UiSprite_Step_0160(arg);

    sprite->pos.y += -0.100000001f;
    sprite->pos.z += 0.100000001f;
    sprite->scale_y += 0.00200000009f;
    sprite->scale_x = sprite->scale_y;
}

void StageCoffinCrypt_Math_0007(void *arg) {
    CoffinCryptObject *obj = arg;
    CoffinCryptFigure *fig = obj->figure;
    f32 prev_time = obj->elapsed_time;
    u16 angle = (u16)(u32)(182.0f * 54.0f);
    f32 horiz_dist;
    f32 elapsed;

    obj->elapsed_time = (prev_time + 1.0f) + (prev_time * 0.02);
    horiz_dist = ((coss(angle) / 32768.0f) * 120.0f * obj->elapsed_time) / 30.0f;
    fig->pos.x = sCoffinCoverStartPos.x + ((sins(0xEA9C) / 32768.0f) * horiz_dist);
    fig->pos.z = sCoffinCoverStartPos.z + ((coss(0xEA9C) / 32768.0f) * horiz_dist);

    elapsed = obj->elapsed_time;
    fig->pos.y = (sCoffinCoverStartPos.y + ((120.0f * (sins(angle) / 32768.0f) * elapsed) / 30.0f))
        - (49.0 * (((elapsed / 30.0f) * elapsed) / 30.0f));

    if (elapsed >= 5.0f) {
        fig->rot.x = (s16)((f64)fig->rot.x - 1600.0);
        fig->rot.z = (s16)((f64)fig->rot.z + 1600.0);
    } else {
        f64 t_dbl = elapsed;
        fig->rot.x = (s16)((f64)fig->rot.x - (64.0 * t_dbl * t_dbl));
        fig->rot.z = (s16)((f64)fig->rot.z + (64.0 * t_dbl * t_dbl));
    }

    if (fig->pos.y <= 0.0f) {
        fig->rot.x = 0;
        fig->rot.y = 0;
        fig->rot.z = 0;
        obj->saved_pos = fig->pos;
        obj->elapsed_time = 0.0f;
        CoffinSpawnDebrisBurst(fig, 0x10, 30.0);
        Archive_Math_0176(0x16C, &fig->pos);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageCoffinCrypt_Leaf_0008(void *arg) {
    CoffinParticleVel *vel = UiSprite_Step_0162(arg);
    CoffinSpriteData *sprite = UiSprite_Step_0160(arg);

    sprite->pos.x += vel->vel.x;
    sprite->pos.y += 0.2;
    sprite->pos.z += vel->vel.z;
    vel->vel.x *= 0.9;
    vel->vel.z *= 0.9;
}

void StageCoffinCrypt_Math_0009(void *arg) {
    CoffinCryptObject *obj = arg;
    CoffinCryptFigure *fig = obj->figure;
    f32 prev_time = obj->elapsed_time;
    u16 angle = (u16)(u32)(182.0f * 75.0f);
    f32 horiz_dist;
    f32 elapsed;

    obj->elapsed_time = (prev_time + 1.0f) + (prev_time * 0.02);
    horiz_dist = ((coss(angle) / 32768.0f) * 60.0f * obj->elapsed_time) / 30.0f;
    fig->pos.x = ((sins(0xEA9C) / 32768.0f) * horiz_dist) + obj->saved_pos.x;
    fig->pos.z = ((coss(0xEA9C) / 32768.0f) * horiz_dist) + obj->saved_pos.z;

    elapsed = obj->elapsed_time;
    fig->pos.y = (((sins(angle) / 32768.0f) * 60.0f * elapsed) / 30.0f)
        - (49.0 * (((elapsed / 30.0f) * elapsed) / 30.0f));
    fig->rot.x = (s16)((f64)fig->rot.x + 2432.0);

    if (fig->pos.y <= 0.0f) {
        CoffinSpawnDebrisBurst(fig, 0x20, 3.0);
        Archive_Math_0176(0x16D, &fig->pos);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageCoffinCrypt_Leaf_0010(void *arg) {
    CoffinCryptObject *obj = arg;
    CoffinCryptFigure *fig = obj->figure;

    obj->elapsed_time = 0.0f;
    fig->pos = sCoffinCoverResetPos;
    fig->rot.x = 0;
    fig->rot.y = 0;
    fig->rot.z = 0;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

s32 StageCoffinCrypt_Step_0011(void *arg) {
    CoffinCryptObject *obj = arg;

    WorldGen_Leaf_0125(obj);
    obj->saved_callback(obj);
    return 0;
}
