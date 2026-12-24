/* Clock Tower stage cutscene state machine, effect controller, and 3D vector/matrix math helpers. */

#include "game_api.h"
#include "stages/stage_clock_tower_iota.h"

static u32 sCutscenePulseCounter = 0;
static s16 sCutsceneStepFlag = 0;

static void StageClockTower_DispatchState(ClockTowerCutsceneObj *obj, u8 state_id) {
    switch (state_id) {
        case CLOCK_TOWER_PHASE_0:
            StageClockTower_Step_0193(obj);
            break;
        case CLOCK_TOWER_PHASE_1:
            StageClockTower_Leaf_0194(obj);
            break;
        case CLOCK_TOWER_PHASE_2:
            StageClockTower_Step_0195(obj);
            break;
        case CLOCK_TOWER_PHASE_3:
            StageClockTower_Leaf_0196(obj);
            break;
    }
}

static ClockTowerActor *StageClockTower_GetPlayerActor(void) {
    ClockTowerActor *player = NULL;

    memcpy(&player, &gWorkMem_0460,
           sizeof(player) < sizeof(gWorkMem_0460) ? sizeof(player) : sizeof(gWorkMem_0460));
    return player;
}

void StageClockTower_Leaf_0189(void *node_ptr) {
    ClockTowerLiftObj *obj = node_ptr;
    ClockTowerActor *actor = obj->actor;
    ClockTowerBounds *bounds = obj->bounds;
    f64 limit_y;

    actor->pos.y += obj->step_y;
    limit_y = (f64)bounds->target_y + 15.0;
    if (limit_y <= (f64)actor->pos.y) {
        actor->pos.y = (f32)limit_y;
        if (Archive_Step_0220(obj->archive_handle) != 0) {
            Archive_Step_0211(obj->archive_handle);
            obj->archive_handle = 0;
        }
        CoreObj_Leaf_0044(obj->state_slots, &obj->state_depth, 0);
    }
}

void StageClockTower_Leaf_0190(void *node_ptr) {
    ClockTowerCutsceneObj *obj = node_ptr;

    obj->callback(obj);
}

s32 StageClockTower_Step_0191(void *node_ptr) {
    ClockTowerLiftObj *obj = node_ptr;

    if (Archive_Step_0220(obj->archive_handle) != 0) {
        Archive_Step_0211(obj->archive_handle);
    }
    WorldGen_Leaf_0125(obj);
    obj->saved_callback(obj);
    return 0;
}

void * StageClockTower_Leaf_0192(void *node_ptr) {
    ClockTowerCutsceneObj *obj = node_ptr;
    s16 depth = (s16)(obj->state_depth + 1);
    StageClockTowerClockTowerStateSlotV6 *slot = &obj->state_slots[depth];

    obj->state_depth = depth;
    slot->counter++;
    StageClockTower_DispatchState(obj, slot->state_id);
    obj->state_depth--;
    return NULL;
}

void * StageClockTower_Step_0193(void *node_ptr) {
    ClockTowerCutsceneObj *obj = node_ptr;
    ClockTowerCutsceneWork *work;
    ClockTowerActor *actor;
    StageClockTowerClockTowerStateSlotV6 *slot;
    void *parent_obj = NULL;

    work = CoreObj_Step_0067(obj, 0, 0xC, 0);
    if (work == NULL) {
        obj->callback(obj);
        return NULL;
    }
    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x1DE) != 0) {
        obj->callback(obj);
        return NULL;
    }

    actor = CoreObj_Math_0131(0x10, gWorkMem_0319[0]);
    obj->actor = actor;
    if (actor == NULL) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, actor);
    actor->state_value = 0;
    work->effect = NULL;
    sCutsceneStepFlag = 0;
    work->saved_callback = obj->callback;
    obj->callback = StageClockTower_Leaf_0197;

    if (StageClockTower_Leaf_0198(obj) == 0) {
        obj->callback(obj);
        return NULL;
    }

    memcpy(&parent_obj, &gWorkMem_0456,
           sizeof(parent_obj) < sizeof(gWorkMem_0456) ? sizeof(parent_obj) : sizeof(gWorkMem_0456));
    if (ObjectNode_CreateChild(parent_obj, 0x210D) == NULL) {
        obj->callback(obj);
    }

    GfxVfx_Step_0068(obj, 0);
    obj->flags |= 0x1000U;
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);

    slot = &obj->state_slots[obj->state_depth];
    slot->counter++;
    StageClockTower_DispatchState(obj, slot->state_id);
    return NULL;
}

void * StageClockTower_Leaf_0194(void *node_ptr) {
    ClockTowerCutsceneObj *obj = node_ptr;
    ClockTowerActor *actor = obj->actor;
    ClockTowerActor *player = StageClockTower_GetPlayerActor();
    ClockTowerCutsceneWork *work = obj->work;
    ClockTowerEffect *effect = work->effect;
    f32 dx = player->pos.x - actor->pos.x;
    f32 dz = player->pos.z - actor->pos.z;
    f32 dist = __osSdkHelper_118((dx * dx) + (dz * dz));

    if ((f64)dist <= 250.0) {
        void *timer_ptr = &effect->timer;
        s32 timer_addr_bits = 0;
        StageClockTowerClockTowerStateSlotV6 *slot;

        memcpy(&timer_addr_bits, &timer_ptr,
               sizeof(timer_addr_bits) < sizeof(timer_ptr) ? sizeof(timer_addr_bits) : sizeof(timer_ptr));
        UiMenu_Math_0062(0, timer_addr_bits, effect->timer);
        StageClockTower_Step_0219();
        Archive_Step_0184(0x84);
        sCutsceneStepFlag = 1;
        (void)sCutsceneStepFlag;
        gWorkMem_0481 = 1;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);

        slot = &obj->state_slots[obj->state_depth];
        slot->counter++;
        StageClockTower_DispatchState(obj, slot->state_id);
    }
    return NULL;
}

void * StageClockTower_Step_0195(void *node_ptr) {
    ClockTowerCutsceneObj *obj = node_ptr;
    ClockTowerCutsceneWork *work = obj->work;

    if ((sCutscenePulseCounter & 0x3FU) == 0U) {
        GfxVfx_Step_0068(obj, 2);
    } else {
        GfxVfx_Step_0068(obj, 3);
    }

    work->flags &= ~0x0003C000U;
    StageClockTower_Leaf_0199(obj);

    if ((work->flags & CVL_FLAG_HIGH_BIT32) != 0U) {
        void *door;
        StageClockTowerClockTowerStateSlotV6 *slot;

        Bitset_SetBit(gWorkMem_0431, 0x1DE);
        StageClockTower_Step_0220();
        UiMenu_Step_0063();
        gWorkMem_0481 = 0;
        door = WorldGen_Step_0137(0x1B9, 0);
        if (door != NULL) {
            WorldDoor_Leaf_0171(door);
        }
        Bitset_ClearBit(gWorkMem_0431, 0x1DF);
        Archive_Step_0184(8);
        Archive_Step_0184(0x178);
        Archive_Step_0184(0x229);
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);

        slot = &obj->state_slots[obj->state_depth];
        slot->counter++;
        StageClockTower_DispatchState(obj, slot->state_id);
    }
    return NULL;
}

void StageClockTower_Leaf_0196(void *node_ptr) {
    ClockTowerCutsceneObj *obj = node_ptr;

    obj->callback(obj);
}

s32 StageClockTower_Leaf_0197(void *node_ptr) {
    ClockTowerCutsceneObj *obj = node_ptr;
    ClockTowerCutsceneWork *work = obj->work;
    ClockTowerEffect *effect = work->effect;

    if (effect != NULL) {
        Flags_SetHighBit16(effect);
    }
    GfxVfx_Step_0087(obj);
    work->saved_callback(obj);
    return 0;
}

s32 StageClockTower_Leaf_0198(void *node_ptr) {
    ClockTowerCutsceneObj *obj = node_ptr;
    ClockTowerCutsceneWork *work = obj->work;
    s16 timer_init = 0x4E20;
    ClockTowerEffect *effect;

    if ((gWorkMem_0432 & 0x10U) != 0U) {
        timer_init = 0x36B0;
    }
    if ((gWorkMem_0432 & 0x40U) != 0U) {
        timer_init = 0x6590;
    }

    effect = GfxVfx_Step_0012(obj->actor, 1, 0xA00);
    if (effect == NULL) {
        return 0;
    }

    work->effect = effect;
    effect->flags_high &= 0xF9FFU;
    effect->flags_high |= 0x0400U;
    effect->flags_high &= 0xFFFCU;
    effect->flags_high |= 0x0003U;
    effect->timer = timer_init;
    effect->kind = 1;
    effect->target_x = -260.0f;
    effect->target_y = 120.0f;
    effect->target_z = 700.0f;
    return 1;
}

void StageClockTower_Leaf_0199(void *node_ptr) {
    ClockTowerCutsceneObj *obj = node_ptr;
    ClockTowerCutsceneWork *work = obj->work;
    ClockTowerActor *actor = obj->actor;
    ClockTowerEffect *effect = work->effect;
    Vec3f spark_pos;
    Vec3f spark_scale;
    void *sprite;

    if (effect->active == 0U) {
        return;
    }

    GfxVfx_Step_0051(effect);
    effect->timer = (s16)(effect->timer - effect->damage);
    if (effect->timer <= 0) {
        work->flags |= CVL_FLAG_HIGH_BIT32;
        effect->flags_low &= 0xFDFFU;
        effect->flags_low &= 0xF7FFU;
        GfxVfx_Step_0068(obj, 0x10);
        return;
    }

    spark_pos.x = (f32)(((effect->pos.x - actor->pos.x) * 0.2) + effect->pos.x);
    spark_pos.y = (f32)(((effect->pos.y - actor->pos.y) * 0.2) + effect->pos.y);
    spark_pos.z = (f32)(((effect->pos.z - actor->pos.z) * 0.2) + effect->pos.z);
    spark_scale.x = 0.1f;
    spark_scale.y = 0.1f;
    spark_scale.z = 0.1f;

    sprite = UiSprite_Step_0113(0x22, 0x22, &spark_pos, 0x20000000);
    if (sprite != NULL) {
        UiSprite_Math_0138(sprite, &spark_scale, 0x8000U);
    }
    work->flags |= 0x3C000U;
}

s16 StageClockTower_Math_0200(void *target_pos) {
    ClockTowerActor *player = StageClockTower_GetPlayerActor();
    Vec3f delta;

    Archive_Leaf_0096(&delta, &player->pos, target_pos);
    return CoreObj_Math_0112(delta.x, delta.z);
}

s32 StageClockTower_Leaf_0201(s16 angle_a, s16 angle_b) {
    s32 diff = (angle_b - angle_a) & 0xFFFF;

    if (diff == 0) {
        return 0;
    }
    if (diff < 0x8001) {
        return 1;
    }
    return -1;
}

s32 StageClockTower_Math_0202(void *vec_a, void *vec_b) {
    Vec3f cross;

    Archive_Leaf_0104(&cross, vec_a, vec_b);
    if ((f64)cross.y == 0.0) {
        if ((f64)Archive_Leaf_0103(vec_a, vec_b) > 0.0) {
            return 0;
        }
        return 1;
    }
    if ((f64)cross.y > 0.0) {
        return 1;
    }
    return -1;
}

f32 StageClockTower_Math_0203(s16 angle_a, s16 angle_b) {
    u16 diff = (u16)(angle_a - angle_b);

    return (f32)coss(diff) / 32767.0f;
}

f32 StageClockTower_Step_0204(void *vec_a, void *vec_b) {
    Vec3f norm_a;
    Vec3f norm_b;

    Archive_Math_0102(&norm_a, vec_a);
    Archive_Math_0102(&norm_b, vec_b);
    return Archive_Leaf_0103(&norm_a, &norm_b);
}

s32 StageClockTower_Math_0205(void *obj_a, void *obj_b, f32 x_pos, f32 z_pos, void *out_hit) {
    StageClockTowerClockTowerRaycastHit hit_a;
    StageClockTowerClockTowerRaycastHit hit_b;
    StageClockTowerClockTowerRaycastHit hit_c;
    ClockTowerRaycastData *best = NULL;
    s32 x_bits = 0;
    s32 z_bits = 0;

    memcpy(&x_bits, &x_pos, sizeof(x_bits));
    memcpy(&z_bits, &z_pos, sizeof(z_bits));

    GfxRender_Math_0095(obj_a, obj_b, x_bits, z_bits, &hit_a);
    GfxRender_Math_0093(obj_a, obj_b, &hit_b);
    GfxRender_Math_0094(obj_a, obj_b, &hit_c);

    if ((hit_a.flags & 0x8000U) != 0U) {
        best = &hit_a.data;
    }
    if ((hit_b.flags & 0x8000U) != 0U) {
        if ((best == NULL) || (hit_b.data.dist < best->dist)) {
            best = &hit_b.data;
        }
    }
    if ((hit_c.flags & 0x8000U) != 0U) {
        if ((best == NULL) || (hit_c.data.dist < best->dist)) {
            best = &hit_c.data;
        }
    }
    if (best == NULL) {
        return 0;
    }

    CoreObj_Leaf_0011(best, out_hit, 0x60U);
    return 1;
}

f32 StageClockTower_Math_0206(void *pos_ptr, s16 yaw) {
    Vec3f *pos = pos_ptr;
    ClockTowerActor *player = StageClockTower_GetPlayerActor();
    u16 perp_angle = (u16)(yaw + 0x4000);
    s16 cos_val = coss(perp_angle);
    s16 sin_val = sins(perp_angle);
    f32 proj = ((player->pos.x - pos->x) * ((f32)sin_val / 32767.0f)) +
               (((f32)cos_val / 32767.0f) * (player->pos.z - pos->z));

    return (proj < 0.0f) ? -proj : proj;
}

f32 StageClockTower_Math_0207(void *pos_ptr, void *out_dir) {
    Vec3f *pos = pos_ptr;
    Vec3f *dir = out_dir;
    ClockTowerActor *player = StageClockTower_GetPlayerActor();

    dir->y = 0.0f;
    dir->x = player->pos.x - pos->x;
    dir->z = player->pos.z - pos->z;
    return Archive_Math_0093(dir);
}

void StageClockTower_Leaf_0208(void) {
}

s32 StageClockTower_Math_0209(void *pos_ptr, s16 yaw, void *out_pos) {
    Vec3f *out = out_pos;
    ClockTowerActor *player = StageClockTower_GetPlayerActor();
    Vec3f to_player;
    Vec3f perp;
    s16 target_yaw;
    f32 dist;

    StageClockTower_Math_0207(pos_ptr, &to_player);
    target_yaw = CoreObj_Math_0112(to_player.z, to_player.x);
    if (StageClockTower_Leaf_0201(yaw, target_yaw) == 1) {
        u16 angle = (u16)(yaw - 0x4000);

        perp.y = 0.0f;
        perp.x = (f32)sins(angle) / 32767.0f;
        perp.z = (f32)coss(angle) / 32767.0f;
    } else {
        u16 angle = (u16)(yaw + 0x4000);

        perp.y = 0.0f;
        perp.x = (f32)sins(angle) / 32767.0f;
        perp.z = (f32)coss(angle) / 32767.0f;
    }

    dist = StageClockTower_Math_0206(pos_ptr, yaw);
    out->y = 0.0f;
    out->x = (perp.x * dist) + player->pos.x;
    out->z = (perp.z * dist) + player->pos.z;
    return 0;
}

void StageClockTower_Math_0210(void *target, void *vec_ptr, s16 slot_id) {
    Vec3f *vec = vec_ptr;

    CoreMath_Math_0001(target, slot_id, -vec->x, -vec->y, -vec->z);
}

s32 StageClockTower_Math_0211(void *vec_a, void *vec_b, s16 step_angle, void *out_vec) {
    Vec3f *a = vec_a;
    Vec3f cross;
    Vec3f norm_a;
    Vec3f norm_b;
    Vec3f norm_out;
    f32 dot_ab;

    Archive_Leaf_0104(&cross, vec_a, vec_b);
    if ((f64)Archive_Math_0093(&cross) == 0.0) {
        if ((f64)Archive_Leaf_0103(vec_a, vec_b) > 0.0) {
            Archive_Leaf_0097(out_vec, vec_b);
            return 1;
        }
        a->x = 0.001f;
        Archive_Leaf_0104(&cross, vec_a, vec_b);
    }

    Archive_Math_0111(out_vec, vec_a, &cross, step_angle);
    Archive_Math_0102(&norm_a, vec_a);
    Archive_Math_0102(&norm_b, vec_b);
    Archive_Math_0102(&norm_out, out_vec);
    dot_ab = Archive_Leaf_0103(&norm_a, &norm_b);
    if (Archive_Leaf_0103(&norm_a, &norm_out) < dot_ab) {
        Archive_Leaf_0097(out_vec, vec_b);
        return 1;
    }
    return 0;
}

void StageClockTower_Math_0212(void *actor_ptr, void *dir_ptr, u16 roll_angle) {
    ClockTowerActor *actor = actor_ptr;
    Vec3f norm_dir;
    s16 ctx_index;

    if (Archive_Math_0102(&norm_dir, dir_ptr) != 0.0f) {
        f32 yz_len = __osSdkHelper_118((norm_dir.z * norm_dir.z) + (norm_dir.y * norm_dir.y));
        f32 sin_roll;
        f32 cos_roll;

        if ((f64)yz_len == 0.0) {
            norm_dir.y = 1.0e-5f;
            yz_len = 1.0e-5f;
            Archive_Math_0102(&norm_dir, &norm_dir);
        }

        sin_roll = (f32)sins(roll_angle) / 32767.0f;
        cos_roll = (f32)coss(roll_angle) / 32767.0f;

        actor->mtx.m[0][0] = actor->scale.x * (cos_roll * yz_len);
        actor->mtx.m[0][1] =
            (((sin_roll * norm_dir.z) - (norm_dir.y * (cos_roll * norm_dir.x))) * actor->scale.x) / yz_len;
        actor->mtx.m[0][2] =
            (-((norm_dir.x * (cos_roll * norm_dir.z)) + (sin_roll * norm_dir.y)) * actor->scale.x) / yz_len;
        actor->mtx.m[0][3] = 0.0f;

        actor->mtx.m[1][0] = norm_dir.x * actor->scale.y;
        actor->mtx.m[1][1] = norm_dir.y * actor->scale.y;
        actor->mtx.m[1][2] = norm_dir.z * actor->scale.y;
        actor->mtx.m[1][3] = 0.0f;

        actor->mtx.m[2][0] = actor->scale.z * (sin_roll * yz_len);
        actor->mtx.m[2][1] =
            (-((norm_dir.y * (sin_roll * norm_dir.x)) + (cos_roll * norm_dir.z)) * actor->scale.z) / yz_len;
        actor->mtx.m[2][2] =
            (((cos_roll * norm_dir.y) - (norm_dir.z * (sin_roll * norm_dir.x))) * actor->scale.z) / yz_len;
        actor->mtx.m[2][3] = 0.0f;

        actor->mtx.m[3][0] = actor->pos.x;
        actor->mtx.m[3][1] = actor->pos.y;
        actor->mtx.m[3][2] = actor->pos.z;
        actor->mtx.m[3][3] = 1.0f;
    }

    ctx_index = (s16)gWorkMem_0414;
    CoreMath_Leaf_0100(&actor->mtx, actor->draw_contexts[ctx_index]);
    actor->flags |= 0x2000U;
}

void StageClockTower_Math_0213(void *actor_ptr, void *up_ptr, void *forward_ptr) {
    ClockTowerActor *actor = actor_ptr;
    Vec3f norm_up;
    Vec3f norm_forward;
    Vec3f right;
    s16 ctx_index;

    if ((Archive_Math_0102(&norm_up, up_ptr) != 0.0f) &&
        (Archive_Math_0102(&norm_forward, forward_ptr) != 0.0f)) {
        Archive_Leaf_0104(&right, &norm_up, &norm_forward);

        actor->mtx.m[0][0] = right.x * actor->scale.x;
        actor->mtx.m[0][1] = right.y * actor->scale.x;
        actor->mtx.m[0][2] = right.z * actor->scale.x;
        actor->mtx.m[0][3] = 0.0f;

        actor->mtx.m[1][0] = norm_up.x * actor->scale.y;
        actor->mtx.m[1][1] = norm_up.y * actor->scale.y;
        actor->mtx.m[1][2] = norm_up.z * actor->scale.y;
        actor->mtx.m[1][3] = 0.0f;

        actor->mtx.m[2][0] = norm_forward.x * actor->scale.z;
        actor->mtx.m[2][1] = norm_forward.y * actor->scale.z;
        actor->mtx.m[2][2] = norm_forward.z * actor->scale.z;
        actor->mtx.m[2][3] = 0.0f;

        actor->mtx.m[3][0] = actor->pos.x;
        actor->mtx.m[3][1] = actor->pos.y;
        actor->mtx.m[3][2] = actor->pos.z;
        actor->mtx.m[3][3] = 1.0f;
    }

    ctx_index = (s16)gWorkMem_0414;
    CoreMath_Leaf_0100(&actor->mtx, actor->draw_contexts[ctx_index]);
    actor->flags |= 0x2000U;
}

void * StageClockTower_Math_0214(void *mtx_in, void *out_pos, void *out_rot, void *out_scale) {
    CvlMtx4f mtx;
    f32 *scales = out_scale;
    f32 *pos_vals = out_pos;
    Vec3s *rot = out_rot;
    f32 cos_y;
    s32 row;
    s32 col;

    CoreObj_Leaf_0011(mtx_in, &mtx, 0x40U);

    for (row = 0; row < 3; row++) {
        f32 len = Archive_Math_0093(mtx.m[row]);

        scales[row] = len;
        if (len != 0.0f) {
            for (col = 0; col < 3; col++) {
                mtx.m[row][col] /= len;
            }
        }
    }

    for (col = 0; col < 3; col++) {
        pos_vals[col] = mtx.m[3][col];
        mtx.m[3][col] = 0.0f;
    }

    cos_y = __osSdkHelper_118((mtx.m[0][1] * mtx.m[0][1]) + (mtx.m[0][0] * mtx.m[0][0]));
    rot->y = CoreObj_Math_0112(-mtx.m[0][2], cos_y);
    if (cos_y != 0.0f) {
        rot->x = CoreObj_Math_0112(mtx.m[1][2] / cos_y, mtx.m[2][2] / cos_y);
        rot->z = CoreObj_Math_0112(mtx.m[0][1] / cos_y, mtx.m[0][0] / cos_y);
    } else {
        if ((f64)mtx.m[0][2] > 0.0) {
            rot->x = CoreObj_Math_0112(-mtx.m[2][1], -mtx.m[2][0]);
        } else {
            rot->x = CoreObj_Math_0112(-mtx.m[2][1], mtx.m[2][0]);
        }
        rot->z = 0;
    }
    return NULL;
}
