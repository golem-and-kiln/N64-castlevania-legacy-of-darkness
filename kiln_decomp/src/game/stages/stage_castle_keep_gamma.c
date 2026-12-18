/* Castle Keep stage actor tracking, collision pushback, hit probe, and effect helpers. */

#include "game_api.h"
#include "stages/stage_castle_keep_gamma.h"

#define STAGE_KEEP_SLOT_COUNT 32
#define STAGE_KEEP_PUSH_SQ_MAX 529.0
#define STAGE_KEEP_VEL_DAMPING 0.946666666667
#define STAGE_KEEP_PUSH_CAP 0.266666666667
#define STAGE_KEEP_PARTICLE_STEP 0.0001

static void *sCastleKeepObjects[STAGE_KEEP_SLOT_COUNT];
static s16 sCastleKeepSoundCycle = 0;
static const u16 sCastleKeepSoundIds[4] = { 0x02ADU, 0x03BFU, 0x03C0U, 0x03C1U };

static void StageCastleKeep_DispatchState(u8 state_id, CvlObjectNode *obj) {
    s32 obj_bits = 0;

    if (state_id == 0U) {
        StageCastleKeep_Step_0070(obj);
    } else if (state_id == 1U) {
        memcpy(&obj_bits, &obj, sizeof(obj_bits) < sizeof(obj) ? sizeof(obj_bits) : sizeof(obj));
        StageCastleKeep_Leaf_0071(obj_bits);
    }
}

s32 StageCastleKeep_Math_0068(void *node) {
    StageKeepActor *actor = node;
    StageKeepActorData *actor_data = actor->data;
    StageKeepPosBlock *actor_pos = actor->pos_block;
    s32 collided = 0;
    s32 idx;

    for (idx = 0; idx < STAGE_KEEP_SLOT_COUNT; idx++) {
        StageKeepActor *other = StageCastleKeep_Leaf_0073(idx);

        if ((other != NULL) && (other != actor)) {
            StageKeepPosBlock *other_pos = other->pos_block;

            if (other_pos != NULL) {
                f32 dx = other_pos->pos.x - actor_pos->pos.x;
                f32 dy = other_pos->pos.y - actor_pos->pos.y;
                f32 dz = other_pos->pos.z - actor_pos->pos.z;
                f32 dist_sq = (dx * dx) + (dy * dy) + (dz * dz);

                if ((f64)dist_sq < STAGE_KEEP_PUSH_SQ_MAX) {
                    StageKeepActorData *other_data = other->data;
                    StageKeepMotionInfo *motion = actor_data->motion;
                    StageKeepVelocity *vel = &other_data->vel;
                    f32 push_x = motion->push_x;
                    f32 push_z = motion->push_z;
                    f64 push_len = (f64)__osSdkHelper_118((push_x * push_x) + (push_z * push_z));

                    collided = 1;
                    if (STAGE_KEEP_PUSH_CAP <= push_len) {
                        f64 scale = STAGE_KEEP_PUSH_CAP / push_len;

                        push_x = (f32)((f64)push_x * scale);
                        push_z = (f32)((f64)push_z * scale);
                    }

                    actor_pos->pos.x += push_x;
                    actor_pos->pos.z += push_z;
                    vel->vx = (f32)((f64)vel->vx * STAGE_KEEP_VEL_DAMPING);
                    vel->vz = (f32)((f64)vel->vz * STAGE_KEEP_VEL_DAMPING);
                    vel->speed = __osSdkHelper_118((vel->vx * vel->vx) + (vel->vz * vel->vz));

                    if ((other_data->flags & CVL_FLAG_HIGH_BIT32) == 0U) {
                        other_data->flags |= CVL_FLAG_HIGH_BIT32;
                    }
                }
            }
        }
    }

    return collided;
}

void *StageCastleKeep_Leaf_0069(void *node) {
    CvlObjectNode *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    s32 stack_idx;

    obj->state_depth = depth;
    stack_idx = depth * 2;
    obj->state_stack[stack_idx] += 1;
    StageCastleKeep_DispatchState(obj->state_stack[stack_idx + 1], obj);
    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void *StageCastleKeep_Step_0070(void *node) {
    CvlObjectNode *obj = node;
    s32 idx;
    s32 stack_idx;

    for (idx = 0; idx < STAGE_KEEP_SLOT_COUNT; idx++) {
        sCastleKeepObjects[idx] = NULL;
    }

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    stack_idx = obj->state_depth * 2;
    obj->state_stack[stack_idx] += 1;
    StageCastleKeep_DispatchState(obj->state_stack[stack_idx + 1], obj);
    return NULL;
}

void StageCastleKeep_Leaf_0071(s32 state_param) {
    (void)state_param;
}

s32 StageCastleKeep_Leaf_0072(void *entry) {
    s32 idx;

    for (idx = 0; idx < STAGE_KEEP_SLOT_COUNT; idx++) {
        if (sCastleKeepObjects[idx] == NULL) {
            sCastleKeepObjects[idx] = entry;
            return idx;
        }
    }

    return CVL_INDEX_INVALID;
}

void *StageCastleKeep_Leaf_0073(s32 index) {
    return sCastleKeepObjects[index];
}

void StageCastleKeep_Leaf_0074(void *entry) {
    s32 idx;

    for (idx = 0; idx < STAGE_KEEP_SLOT_COUNT; idx++) {
        if (sCastleKeepObjects[idx] == entry) {
            sCastleKeepObjects[idx] = NULL;
        }
    }
}

void *StageCastleKeep_Math_0075(void *context, f32 max_dist, void *probe_ptr) {
    StageKeepHitProbe *probe = probe_ptr;
    StageKeepHitSlot *best = NULL;
    u32 flags;

    GfxRender_Math_0090(context, probe);
    flags = probe->flags;

    if ((flags & 0x8000U) != 0U) {
        f32 offset = probe->primary.offset;
        f32 abs_offset = (offset < 0.0f) ? -offset : offset;

        if (abs_offset <= max_dist) {
            best = &probe->primary;
        }
    }

    if ((flags & 0x0800U) != 0U) {
        f32 sec_offset = probe->secondary.offset;
        f32 abs_sec = (sec_offset < 0.0f) ? -sec_offset : sec_offset;

        if (best != NULL) {
            f32 best_offset = best->offset;
            f32 abs_best = (best_offset < 0.0f) ? -best_offset : best_offset;

            if (abs_sec < abs_best) {
                best = &probe->secondary;
            }
        } else if (abs_sec <= max_dist) {
            best = &probe->secondary;
        }
    }

    return best;
}

void StageCastleKeep_Leaf_0076(void *node) {
    StageKeepActor *actor = node;
    StageKeepActorData *actor_data = actor->data;
    StageKeepMotionInfo *motion = actor_data->motion;

    if (motion->hit_active != 0U) {
        GfxVfx_Step_0051(motion);
        motion->health = (s16)(motion->health - motion->damage);

        if (motion->health <= 0) {
            actor_data->flags |= CVL_FLAG_HIGH_BIT32;
            motion->flags &= 0xFEFFU;
            motion->flags &= 0xFDFFU;
            motion->flags &= 0xF7FFU;
            GfxVfx_Step_0068(actor, 0U);
            return;
        }

        actor_data->flags |= 0x0003C000U;
    }
}

void StageCastleKeep_Leaf_0077(void *node, f32 spread) {
    StageKeepActor *actor = node;
    StageKeepPosBlock *pos_block = actor->pos_block;
    f64 spread_d = (f64)spread;
    f64 half_spread_d = spread_d * 0.5;
    s32 idx;

    for (idx = 0; idx < 2; idx++) {
        Vec3f spawn_pos;
        Vec3f spawn_scale;
        s32 rand_x;
        s32 rand_y;
        f32 rand_y_f;
        s32 rand_z;
        void *sprite;

        rand_x = CoreObj_Leaf_0102(0x4E20) - 0x2710;
        spawn_pos.x = (f32)(((f64)rand_x * STAGE_KEEP_PARTICLE_STEP * half_spread_d) + (f64)pos_block->pos.x);

        rand_y = CoreObj_Leaf_0102(0x2710);
        rand_y_f = (f32)rand_y;
        if (rand_y < 0) {
            rand_y_f += 4294967296.0f;
        }
        spawn_pos.y = (f32)(((f64)rand_y_f * STAGE_KEEP_PARTICLE_STEP * spread_d) + (f64)pos_block->pos.y);

        rand_z = CoreObj_Leaf_0102(0x4E20) - 0x2710;
        spawn_pos.z = (f32)(((f64)rand_z * STAGE_KEEP_PARTICLE_STEP * half_spread_d) + (f64)pos_block->pos.z);

        spawn_scale.x = 3.0f;
        spawn_scale.y = 3.0f;
        spawn_scale.z = 3.0f;

        sprite = UiSprite_Step_0113(0x1A, 0x1A, &spawn_pos, 0x20000000);
        if (sprite != NULL) {
            UiSprite_Math_0138(sprite, &spawn_scale, 0x2000U);
        }
    }
}

void StageCastleKeep_Leaf_0078(void *pos) {
    sCastleKeepSoundCycle += 1;
    if (sCastleKeepSoundCycle >= 4) {
        sCastleKeepSoundCycle = 0;
    }
    Archive_Math_0176(sCastleKeepSoundIds[sCastleKeepSoundCycle], pos);
}
