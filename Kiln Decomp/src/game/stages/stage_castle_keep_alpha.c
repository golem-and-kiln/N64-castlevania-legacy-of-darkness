/*
 * Castle Keep alpha stage module: ambient proximity triggers, timed hazard
 * spawners, and rolling/falling projectile state machines and collisions.
 */

#include <string.h>
#include "game_api.h"
#include "stages/stage_castle_keep_alpha.h"

#define CASTLE_KEEP_GRAVITY_STEP (-0.108888887f)
#define CASTLE_KEEP_AIR_DRAG     0.006
#define CASTLE_KEEP_FLAG_EASY    0x10U
#define CASTLE_KEEP_FLAG_HARD    0x40U

static const u16 sAmbientSoundIds[4] = {
    0x02AEU,
    0x03C2U,
    0x03C3U,
    0x03C4U,
};

static s16 sAmbientSoundCycleIndex = 0;

static const CastleKeepSpawnPattern sSpawnPatterns[24] = {
    { 0xACAC4444U, 0x0018, 0x0249U,      0, 0U },
    { 0xD1D17070U, 0x0021, 0x0249U,      0, 0U },
    { 0xA8A8A0A0U, 0x000C, 0x0249U, -32768, 0U },
    { 0xA8A81111U, 0x0018, 0x0249U, -32768, 0U },
    { 0xA8A81111U, 0x0039, 0x024AU, -16384, 2U },
    { 0x90909090U, 0x0036, 0x024AU, -16384, 0U },
    { 0x11111111U, 0x003C, 0x024AU,      0, 3U },
    { 0xA8A8A0A0U, 0x0030, 0x024AU,      0, 4U },
    { 0xA4A4A4A4U, 0x0030, 0x024AU,  16384, 7U },
    { 0xACAC9090U, 0x002A, 0x024AU,  16384, 3U },
    { 0x11111111U, 0x0021, 0x024AU, -32768, 4U },
    { 0xA0A0A0A0U, 0x0036, 0x024AU, -32768, 6U },
    { 0x11111111U, 0x003C, 0x0249U,  16384, 1U },
    { 0xA0A0A0A0U, 0x0036, 0x0249U,  16384, 1U },
    { 0xA8A8A8A8U, 0x0036, 0x0249U,      0, 1U },
    { 0x11111111U, 0x0042, 0x0249U,      0, 1U },
    { 0xA8A8A8A8U, 0x0039, 0x0249U,      0, 1U },
    { 0x11111111U, 0x004B, 0x0249U, -16384, 1U },
    { 0xA0A0A0A0U, 0x0045, 0x0249U, -16384, 1U },
    { 0xA8A8A8A8U, 0x003F, 0x0249U, -16384, 1U },
    { 0xACAC9090U, 0x002A, 0x024AU, -16384, 2U },
    { 0x11111111U, 0x0036, 0x024AU, -16384, 2U },
    { 0xA8A8A8A8U, 0x000C, 0x0249U,      0, 0U },
    { 0xCA8A9892U, 0x000B, 0x0249U,      0, 0U },
};

static void StageCastleKeep_DispatchSpawner(void *node, u8 state_idx) {
    switch (state_idx) {
        case CASTLE_KEEP_STATE_INIT:
            StageCastleKeep_Math_0033(node);
            break;
        case CASTLE_KEEP_STATE_UPDATE:
            StageCastleKeep_Math_0034(node);
            break;
        case CASTLE_KEEP_STATE_DESTROY:
            StageCastleKeep_Leaf_0035(node);
            break;
        default:
            break;
    }
}

static void StageCastleKeep_DispatchProjectile(void *node, u8 state_idx) {
    switch (state_idx) {
        case CASTLE_KEEP_STATE_INIT:
            StageCastleKeep_Math_0039(node);
            break;
        case CASTLE_KEEP_STATE_UPDATE:
            StageCastleKeep_Math_0040(node);
            break;
        case CASTLE_KEEP_STATE_DESTROY:
            StageCastleKeep_Leaf_0049(node);
            break;
        default:
            break;
    }
}

static void StageCastleKeep_DispatchProjectileSub(void *node, u8 state_idx) {
    switch (state_idx) {
        case CASTLE_KEEP_PROJ_SUB_SELECT:
            StageCastleKeep_Leaf_0041(node);
            break;
        case CASTLE_KEEP_PROJ_SUB_ROLL:
            StageCastleKeep_Leaf_0042(node);
            break;
        case CASTLE_KEEP_PROJ_SUB_FALL:
            StageCastleKeep_Leaf_0047(node);
            break;
        case CASTLE_KEEP_PROJ_SUB_IMPACT:
            StageCastleKeep_Leaf_0048(node);
            break;
        default:
            break;
    }
}

static void StageCastleKeep_DispatchProjectileMotion(void *node, u8 state_idx) {
    switch (state_idx) {
        case CASTLE_KEEP_MOTION_LAUNCH:
            StageCastleKeep_Leaf_0043(node);
            break;
        case CASTLE_KEEP_MOTION_SEEK_FLOOR:
            StageCastleKeep_Math_0044(node);
            break;
        case CASTLE_KEEP_MOTION_FOLLOW_FLOOR:
            StageCastleKeep_Math_0045(node);
            break;
        case CASTLE_KEEP_MOTION_AIRBORNE:
            StageCastleKeep_Leaf_0046(node, 0, 0, 0);
            break;
        default:
            break;
    }
}

static void StageCastleKeep_DispatchKeepHazard(void *node, u8 state_idx) {
    switch (state_idx) {
        case CASTLE_KEEP_STATE_INIT:
            StageCastleKeep_Math_0053(node);
            break;
        case CASTLE_KEEP_STATE_UPDATE:
            StageCastleKeep_Math_0054(node);
            break;
        case CASTLE_KEEP_STATE_DESTROY:
            StageCastleKeep_Leaf_0061(node);
            break;
        default:
            break;
    }
}

void StageCastleKeep_Math_0027(void *node) {
    CastleKeepTriggerObj *obj = node;
    CastleKeepFigure *fig = obj->figure;
    u16 orientation = obj->stage_params->orientation;
    void *raw_player = gGameState.state_field_2960;
    CastleKeepFigure *player_fig = raw_player;
    void *raw_ref = gStaticData_1622;
    CastleKeepFigure *const *ref_slot = raw_ref;
    CastleKeepFigure *ref_fig = *ref_slot;

    if ((orientation == 0U) || (orientation == CVL_FLAG_HIGH_BIT16)) {
        f32 obj_x = fig->pos.x;
        f32 player_x = player_fig->pos.x;

        if ((obj_x < player_x) && (ref_fig->pos.x < obj_x)) {
            return;
        }
        if ((player_x < obj_x) && (obj_x < ref_fig->pos.x)) {
            return;
        }
    } else {
        f32 obj_z = fig->pos.z;
        f32 player_z = player_fig->pos.z;

        if ((obj_z < player_z) && (ref_fig->pos.z < obj_z)) {
            return;
        }
        if ((player_z < obj_z) && (obj_z < ref_fig->pos.z)) {
            return;
        }
    }

    if (obj->work.active_count < obj->work.max_count) {
        f64 delta_y = (f64)(player_fig->pos.y - fig->pos.y);

        if ((delta_y > -80.0) && (delta_y < 10.0)) {
            obj->work.target->active_flag = 1;
            raw_player = gGameState.state_field_2960;
            player_fig = raw_player;
        }

        if ((f64)Archive_Step_0092(&fig->pos, &player_fig->pos) < 180.0) {
            f32 height_diff;

            raw_player = gGameState.state_field_2960;
            player_fig = raw_player;
            height_diff = fig->pos.y - player_fig->pos.y;
            if (height_diff < 0.0f) {
                height_diff = -height_diff;
            }
            if ((f64)height_diff < 30.0) {
                void *sight_ctx = NULL;

                memcpy(&sight_ctx, &gGameState.state_field_2B6C, sizeof(gGameState.state_field_2B6C));
                if (PlayerCore_Math_0113(sight_ctx, &fig->pos, 1.0f) == 1) {
                    StageCastleKeep_Leaf_0078(&fig->pos);
                }
            }
        }

        obj->work.cooldown = 0x2D;
        CoreObj_Leaf_0039(obj->state_entries, &obj->state_depth);
    }
}

void StageCastleKeep_Math_0028(void *node) {
    CastleKeepTriggerObj *obj = node;
    CastleKeepFigure *fig = obj->figure;

    if (obj->work.cooldown == 0) {
        void *raw_player = NULL;
        CastleKeepFigure *player_fig;

        memcpy(&raw_player, &gWorkMem_0460, sizeof(gWorkMem_0460));
        player_fig = raw_player;

        if ((f64)Archive_Step_0092(&fig->pos, &player_fig->pos) < 180.0) {
            void *raw_state_player = gGameState.state_field_2960;
            CastleKeepFigure *state_player = raw_state_player;
            f32 height_diff = fig->pos.y - state_player->pos.y;

            if (height_diff < 0.0f) {
                height_diff = -height_diff;
            }
            if (((f64)height_diff < 30.0) && (Archive_Step_0220(obj->work.sound_handle) == 0)) {
                f32 check_diff;

                raw_state_player = gGameState.state_field_2960;
                state_player = raw_state_player;
                check_diff = fig->pos.y - state_player->pos.y;
                if (check_diff < 0.0f) {
                    check_diff = -check_diff;
                }
                if ((f64)check_diff < 30.0) {
                    void *sight_ctx = NULL;

                    memcpy(&sight_ctx, &gGameState.state_field_2B6C, sizeof(gGameState.state_field_2B6C));
                    if (PlayerCore_Math_0113(sight_ctx, &fig->pos, 1.0f) == 1) {
                        s32 sound_handle;

                        sAmbientSoundCycleIndex++;
                        if (sAmbientSoundCycleIndex >= 4) {
                            sAmbientSoundCycleIndex = 0;
                        }
                        sound_handle = Archive_Step_0209(sAmbientSoundIds[sAmbientSoundCycleIndex], &fig->pos);
                        obj->work.sound_handle = sound_handle;
                        if (Archive_Step_0220(sound_handle) != 0) {
                            Archive_Math_0214(obj->work.sound_handle, 40.0f, 180.0f);
                            Archive_Math_0215(obj->work.sound_handle, 3.0f, 0.0f);
                        }
                    }
                }
            }
        }
    } else {
        obj->work.cooldown--;
    }

    if (obj->work.active_count >= obj->work.max_count) {
        obj->work.target->active_flag = 0;
        if (Archive_Step_0220(obj->work.sound_handle) != 0) {
            Archive_Step_0211(obj->work.sound_handle);
            obj->work.sound_handle = 0;
        }
        CoreObj_Leaf_0044(obj->state_entries, &obj->state_depth, 0);
    }
}

void StageCastleKeep_Leaf_0029(void *node) {
    CastleKeepTriggerObj *obj = node;

    obj->callback(obj);
}

s32 StageCastleKeep_Leaf_0030(void *node) {
    CastleKeepTriggerObj *obj = node;
    void *raw_col = GfxVfx_Step_0012(obj->figure, 1, 0x0800);
    CastleKeepCollisionBox *col;
    u16 mask_flags;

    if (raw_col == NULL) {
        return 0;
    }

    col = raw_col;
    obj->work.collider = col;
    mask_flags = (u16)((col->mask_flags & 0xF9FFU) | 0x0400U);
    col->mask_flags = (u16)((mask_flags & 0xFFFCU) | 0x0003U);
    col->pitch_offset = 0x4000;
    col->yaw_offset = 0;
    col->roll_offset = 0;
    col->offset.x = 0.0f;
    col->offset.y = 0.0f;
    col->offset.z = 0.0f;
    col->radius = 30.0f;
    col->height = 100.0f;
    obj->work.saved_callback = obj->callback;
    obj->callback = StageCastleKeep_Leaf_0031;
    return 1;
}

s32 StageCastleKeep_Leaf_0031(void *node) {
    CastleKeepTriggerObj *obj = node;

    if (Archive_Step_0220(obj->work.sound_handle) != 0) {
        Archive_Step_0211(obj->work.sound_handle);
    }
    if (obj->work.collider != NULL) {
        Flags_SetHighBit16(obj->work.collider);
    }
    if (obj->work.target != NULL) {
        obj->work.target->destroyed_flag = 1;
    }
    return obj->work.saved_callback(obj);
}

void *StageCastleKeep_Leaf_0032(void *node) {
    CastleKeepSpawnerObj *obj = node;
    CastleKeepStateEntry *entry;

    obj->state_depth++;
    entry = &obj->state_entries[obj->state_depth];
    entry->step++;
    StageCastleKeep_DispatchSpawner(obj, entry->state_idx);
    obj->state_depth--;
    return NULL;
}

void *StageCastleKeep_Math_0033(void *node) {
    CastleKeepSpawnerObj *obj = node;
    const CastleKeepSpawnPattern *pattern = &sSpawnPatterns[obj->stage_params->pattern_id];
    CastleKeepStateEntry *entry;

    obj->spawner.pattern = pattern;
    obj->spawner.bit_index = 15U;
    obj->spawner.timer = pattern->interval;
    if (((u32)gGameState.state_field_2858 & CASTLE_KEEP_FLAG_HARD) != 0U) {
        obj->spawner.bit_mask = (u16)(pattern->pattern_bits >> 16);
    } else {
        obj->spawner.bit_mask = (u16)pattern->pattern_bits;
    }
    if (((u32)gGameState.state_field_2858 & CASTLE_KEEP_FLAG_EASY) != 0U) {
        obj->spawner.bit_mask = 0x8888U;
        obj->spawner.timer = (s16)(2.0 * (f64)obj->spawner.timer);
    }

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_entries, &obj->state_depth);
    entry = &obj->state_entries[obj->state_depth];
    entry->step++;
    StageCastleKeep_DispatchSpawner(obj, entry->state_idx);
    return NULL;
}

void *StageCastleKeep_Math_0034(void *node) {
    CastleKeepSpawnerObj *obj = node;
    CastleKeepStageParams *params = obj->stage_params;

    if (obj->spawner.pattern->mode != 1U) {
        if (WorldGen_Step_0034(obj, &params->spawn_pos) != 0) {
            CastleKeepStateEntry *entry;

            CoreObj_Leaf_0039(obj->state_entries, &obj->state_depth);
            entry = &obj->state_entries[obj->state_depth];
            entry->step++;
            StageCastleKeep_DispatchSpawner(obj, entry->state_idx);
            return NULL;
        }
    }

    obj->spawner.timer--;
    if (obj->spawner.timer <= 0) {
        void *raw_player = NULL;
        CastleKeepFigure *player_fig;
        f64 player_y;
        f64 spawn_y;
        s32 can_spawn = 0;

        memcpy(&raw_player, &gWorkMem_0460, sizeof(gWorkMem_0460));
        player_fig = raw_player;
        player_y = (f64)player_fig->pos.y;
        spawn_y = (f64)params->spawn_pos.y;

        if (((player_y - 75.0) < spawn_y) && (spawn_y < (player_y + 175.0)) &&
            (StageCastleKeep_Leaf_0036(obj) != 0)) {
            can_spawn = 1;
        } else if (StageCastleKeep_Leaf_0037(obj) != 0) {
            can_spawn = 1;
        }

        if ((can_spawn != 0) && ((obj->spawner.bit_mask & (1U << obj->spawner.bit_index)) != 0U)) {
            void *parent_ptr = NULL;
            void *raw_child;

            memcpy(&parent_ptr, &gWorkMem_0449, sizeof(gWorkMem_0449));
            raw_child = ObjectNode_CreateChild(parent_ptr, (s32)obj->spawner.pattern->child_kind_id);
            if (raw_child != NULL) {
                CastleKeepProjectileObj *child = raw_child;
                u16 mode = obj->spawner.pattern->mode;

                child->spawn_pos = params->spawn_pos;
                child->spawn_yaw = (s32)obj->spawner.pattern->yaw_angle;
                if (mode == 7U) {
                    if ((obj->spawner.bit_index == 2U) || (obj->spawner.bit_index == 10U)) {
                        child->spawn_mode = 5;
                    } else {
                        child->spawn_mode = 3;
                    }
                } else {
                    child->spawn_mode = (s32)mode;
                }
            }
        }

        obj->spawner.bit_index = (u16)((obj->spawner.bit_index - 1U) & 0x0FU);
        obj->spawner.timer = obj->spawner.pattern->interval;
        if ((gWorkMem_0432 & CASTLE_KEEP_FLAG_EASY) != 0U) {
            obj->spawner.timer = (s16)(2.0 * (f64)obj->spawner.timer);
        }
    }

    return NULL;
}

void StageCastleKeep_Leaf_0035(void *node) {
    CastleKeepSpawnerObj *obj = node;

    obj->callback(obj);
}

s32 StageCastleKeep_Leaf_0036(void *node) {
    CastleKeepSpawnerObj *obj = node;
    void *raw_player = NULL;
    CastleKeepFigure *player_fig;

    if (obj->spawner.pattern->mode == 1U) {
        return 0;
    }

    memcpy(&raw_player, &gWorkMem_0460, sizeof(gWorkMem_0460));
    player_fig = raw_player;

    switch (obj->stage_params->pattern_id) {
        case CASTLE_KEEP_PATTERN_ID_06:
            if (((f64)player_fig->pos.x < -200.0) && ((f64)player_fig->pos.y > 320.0) &&
                (-180.0 < (f64)player_fig->pos.z)) {
                return 1;
            }
            return 0;
        case CASTLE_KEEP_PATTERN_ID_08:
            if (((f64)player_fig->pos.x < -180.0) && (370.0 < (f64)player_fig->pos.y) &&
                ((f64)player_fig->pos.z > 200.0)) {
                return 1;
            }
            return 0;
        case CASTLE_KEEP_PATTERN_ID_10:
            if (((f64)player_fig->pos.x > 200.0) && (410.0 < (f64)player_fig->pos.y) &&
                ((f64)player_fig->pos.z < 180.0)) {
                return 1;
            }
            return 0;
        default:
            return 1;
    }
}

s32 StageCastleKeep_Leaf_0037(void *node) {
    CastleKeepSpawnerObj *obj = node;
    void *raw_player = NULL;
    CastleKeepFigure *player_fig;

    if (obj->spawner.pattern->mode != 1U) {
        return 0;
    }

    memcpy(&raw_player, &gWorkMem_0460, sizeof(gWorkMem_0460));
    player_fig = raw_player;

    switch (obj->spawner.pattern->yaw_angle) {
        case CASTLE_KEEP_YAW_POS_X:
            return ((f64)player_fig->pos.x > 0.0) ? 1 : 0;
        case CASTLE_KEEP_YAW_NEG_Z:
            return ((f64)player_fig->pos.z < 0.0) ? 1 : 0;
        case CASTLE_KEEP_YAW_POS_Z:
            return ((f64)player_fig->pos.z > 0.0) ? 1 : 0;
        default:
            return 0;
    }
}

void *StageCastleKeep_Leaf_0038(void *node) {
    CastleKeepProjectileObj *obj = node;
    CastleKeepStateEntry *entry;

    obj->state_depth++;
    entry = &obj->state_entries[obj->state_depth];
    entry->step++;
    StageCastleKeep_DispatchProjectile(obj, entry->state_idx);
    obj->state_depth--;
    return NULL;
}

void *StageCastleKeep_Math_0039(void *node) {
    CastleKeepProjectileObj *obj = node;
    void *raw_work = CoreObj_Step_0067(obj, 0, 0x3C, 0);
    CastleKeepProjectileWork *work;
    void *raw_fig;
    CastleKeepFigure *fig;
    void *raw_sub;
    CastleKeepFigure *sub_fig;
    void *seg_ptr = NULL;
    u32 seg_addr = CVL_SEG06_OFF_0129C8;
    void *raw_player = NULL;
    CastleKeepFigure *player_fig;
    CastleKeepStateEntry *entry;

    if (raw_work == NULL) {
        obj->callback(obj);
        return NULL;
    }
    work = raw_work;

    raw_fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->figure = raw_fig;
    if (raw_fig == NULL) {
        obj->callback(obj);
        return NULL;
    }
    fig = raw_fig;

    fig->pos.x = obj->spawn_pos.x;
    fig->pos.y = obj->spawn_pos.y;
    fig->pos.z = obj->spawn_pos.z;
    fig->rot.z = 0;
    fig->rot.y = (s16)obj->spawn_yaw;
    fig->rot.x = fig->rot.z;
    fig->model_dlist = 0U;
    fig->texture_bank = gWorkMem_0473;
    memcpy(&seg_ptr, &seg_addr, sizeof(seg_addr));
    fig->anim_data = WorldGen_Step_0104(seg_ptr, (s32)gWorkMem_0473, 8);

    raw_sub = CoreObj_Math_0132(0x10, fig);
    if (raw_sub == NULL) {
        obj->callback(obj);
        return NULL;
    }
    sub_fig = raw_sub;

    sub_fig->model_dlist = CVL_SEG06_OFF_0129C8;
    sub_fig->flags |= 0x0900U;
    sub_fig->texture_bank = (u32)gGameState.state_field_2B14;
    memcpy(&sub_fig->lighting_param, &gGameState.state_field_2B0C, sizeof(sub_fig->lighting_param));
    memcpy(&sub_fig->render_env, &gGameState.state_field_007C, sizeof(sub_fig->render_env));

    work->vel.x = 0.0f;
    work->vel.y = 0.0f;
    work->vel.z = 0.0f;
    work->behavior_mode = (u16)obj->spawn_mode;
    work->motion_acc = 0.0f;
    work->hit_timer = 3;
    work->heading_angle = (u16)sub_fig->parent->rot.y;

    if (StageCastleKeep_Leaf_0050(obj) == 0) {
        obj->callback(obj);
        return NULL;
    }

    obj->flags |= 0x1000U;
    WorldGen_Leaf_0039(obj);

    memcpy(&raw_player, &gWorkMem_0460, sizeof(gWorkMem_0460));
    player_fig = raw_player;
    if ((f64)Archive_Step_0092(&sub_fig->parent->pos, &player_fig->pos) < 200.0) {
        Archive_Math_0176(0x027DU, &sub_fig->parent->pos);
    }

    CoreObj_Leaf_0039(obj->state_entries, &obj->state_depth);
    entry = &obj->state_entries[obj->state_depth];
    entry->step++;
    StageCastleKeep_DispatchProjectile(obj, entry->state_idx);
    return NULL;
}

void *StageCastleKeep_Math_0040(void *node) {
    CastleKeepProjectileObj *obj = node;
    CastleKeepProjectileWork *work = obj->work;
    CastleKeepFigure *fig = obj->figure;
    CastleKeepCollisionBox *col = work->collider;
    void *raw_player = NULL;
    CastleKeepFigure *player_fig;
    CastleKeepStateEntry *entry;
    f32 dx;
    f32 dy;
    f32 dz;

    memcpy(&raw_player, &gWorkMem_0460, sizeof(gWorkMem_0460));
    player_fig = raw_player;

    if (work->behavior_mode == 0U) {
        if (WorldGen_Leaf_0011(&fig->pos) != 0) {
            CoreObj_Leaf_0039(obj->state_entries, &obj->state_depth);
            entry = &obj->state_entries[obj->state_depth];
            entry->step++;
            StageCastleKeep_DispatchProjectile(obj, entry->state_idx);
            return NULL;
        }
    }

    work->status_flags &= 0xFFFC3FFFU;
    if ((f64)fig->pos.y < -120.0) {
        CoreObj_Leaf_0039(obj->state_entries, &obj->state_depth);
        entry = &obj->state_entries[obj->state_depth];
        entry->step++;
        StageCastleKeep_DispatchProjectile(obj, entry->state_idx);
        return NULL;
    }

    if ((work->status_flags & CVL_FLAG_HIGH_BIT32) != 0U) {
        if (work->hit_timer == 3) {
            Archive_Math_0176(0x02C6U, &fig->pos);
        }
        StageCastleKeep_Leaf_0077(obj, 25.0f);
        work->hit_timer--;
        if (work->hit_timer <= 0) {
            CoreObj_Leaf_0047(obj->state_entries, &obj->state_depth, 3);
        }
    } else {
        StageCastleKeep_Leaf_0076(obj);
    }

    fig->lighting_param = gWorkMem_0471;
    fig->render_env = gWorkMem_0410;

    obj->state_depth++;
    entry = &obj->state_entries[obj->state_depth];
    entry->step++;
    StageCastleKeep_DispatchProjectileSub(obj, entry->state_idx);
    obj->state_depth--;

    dx = player_fig->pos.x - fig->pos.x;
    if (dx < 0.0f) {
        dx = -dx;
    }
    dy = player_fig->pos.y - fig->pos.y;
    if (dy < 0.0f) {
        dy = -dy;
    }
    dz = player_fig->pos.z - fig->pos.z;
    if (dz < 0.0f) {
        dz = -dz;
    }

    if (((f64)dx < 100.0) && ((f64)dy < 100.0) && ((f64)dz < 100.0)) {
        col->status_flags |= 0x0100U;
        col->status_flags |= 0x0800U;
        col->status_flags |= 0x0200U;
    } else {
        col->status_flags &= 0xFEFFU;
        col->status_flags &= 0xF7FFU;
        col->status_flags &= 0xFDFFU;
    }

    if ((work->status_flags & CVL_FLAG_HIGH_BIT32) != 0U) {
        col->status_flags &= 0xFEFFU;
        col->status_flags &= 0xF7FFU;
        col->status_flags &= 0xFDFFU;
    }

    fig->pos.x += work->vel.x;
    fig->pos.y += work->vel.y;
    fig->pos.z += work->vel.z;
    return NULL;
}

void *StageCastleKeep_Leaf_0041(void *node) {
    CastleKeepProjectileObj *obj = node;
    CastleKeepStateEntry *entry;

    switch (obj->work->behavior_mode) {
        case CASTLE_KEEP_PROJ_MODE_ROLL:
            CoreObj_Leaf_0044(obj->state_entries, &obj->state_depth, CASTLE_KEEP_PROJ_SUB_ROLL);
            entry = &obj->state_entries[obj->state_depth];
            entry->step++;
            StageCastleKeep_DispatchProjectileSub(obj, entry->state_idx);
            return NULL;
        case CASTLE_KEEP_PROJ_MODE_FALL:
            CoreObj_Leaf_0044(obj->state_entries, &obj->state_depth, CASTLE_KEEP_PROJ_SUB_FALL);
            entry = &obj->state_entries[obj->state_depth];
            entry->step++;
            StageCastleKeep_DispatchProjectileSub(obj, entry->state_idx);
            return NULL;
        default:
            obj->callback(obj);
            return NULL;
    }
}

void *StageCastleKeep_Leaf_0042(void *node) {
    CastleKeepProjectileObj *obj = node;
    CastleKeepStateEntry *entry;

    obj->state_depth++;
    entry = &obj->state_entries[obj->state_depth];
    entry->step++;
    StageCastleKeep_DispatchProjectileMotion(obj, entry->state_idx);
    obj->state_depth--;
    return NULL;
}

void StageCastleKeep_Leaf_0043(void *node) {
    CastleKeepProjectileObj *obj = node;
    CastleKeepProjectileWork *work = obj->work;

    work->vel.x = (f32)((f64)(-((f32)coss(work->heading_angle) / 32768.0f)) * 2.0);
    work->vel.z = (f32)((f64)((f32)sins(work->heading_angle) / 32768.0f) * 2.0);
    if ((gWorkMem_0432 & CASTLE_KEEP_FLAG_HARD) != 0U) {
        work->vel.x = (f32)((f64)work->vel.x * 1.25);
        work->vel.z = (f32)((f64)work->vel.z * 1.25);
    }
    CoreObj_Leaf_0039(obj->state_entries, &obj->state_depth);
}

void StageCastleKeep_Math_0044(void *node) {
    CastleKeepProjectileObj *obj = node;
    CastleKeepFigure *fig = obj->figure;
    Vec3f probe_pos = fig->pos;
    CastleKeepFloorHit floor_buf;
    void *raw_hit = StageCastleKeep_Math_0075(&probe_pos, 10.0f, &floor_buf);

    if (raw_hit != NULL) {
        CastleKeepFloorHit *hit = raw_hit;

        fig->pos.y = hit->hit_y;
        CoreObj_Leaf_0039(obj->state_entries, &obj->state_depth);
    }
}

void StageCastleKeep_Math_0045(void *node) {
    CastleKeepProjectileObj *obj = node;
    CastleKeepFigure *fig = obj->figure;
    Vec3f probe_pos = fig->pos;
    CastleKeepFloorHit floor_buf;
    void *raw_hit = StageCastleKeep_Math_0075(&probe_pos, 10.0f, &floor_buf);

    if (raw_hit != NULL) {
        CastleKeepFloorHit *hit = raw_hit;

        fig->pos.y = hit->hit_y;
        return;
    }

    CoreObj_Leaf_0039(obj->state_entries, &obj->state_depth);
}

s16 StageCastleKeep_Leaf_0046(void *node, s32 unused_a, s32 unused_b, s32 unused_c) {
    CastleKeepProjectileObj *obj = node;
    CastleKeepFigure *fig = obj->figure;
    CastleKeepProjectileWork *work = obj->work;
    f32 vel_y = work->vel.y;
    s16 pitch_angle;

    (void)unused_a;
    (void)unused_b;
    (void)unused_c;

    work->vel.y = (f32)((f64)(vel_y + CASTLE_KEEP_GRAVITY_STEP) - (CASTLE_KEEP_AIR_DRAG * (f64)vel_y));
    pitch_angle = CoreObj_Math_0112(-work->vel.y, 2.0f);
    fig->first_child->rot.z = pitch_angle;
    return pitch_angle;
}

s32 StageCastleKeep_Leaf_0047(void *node) {
    CastleKeepProjectileObj *obj = node;
    CastleKeepProjectileWork *work = obj->work;
    f32 vel_y = work->vel.y;

    work->vel.y = (f32)((f64)(vel_y + CASTLE_KEEP_GRAVITY_STEP) - (CASTLE_KEEP_AIR_DRAG * (f64)vel_y));
    return 0;
}

void StageCastleKeep_Leaf_0048(void *node) {
    CastleKeepProjectileObj *obj = node;
    CastleKeepFigure *fig = obj->figure;
    Vec3f fx_pos;
    Vec3f fx_scale;
    void *fx_handle;

    fx_pos.x = fig->pos.x;
    fx_pos.y = (f32)((f64)fig->pos.y + 12.5);
    fx_pos.z = fig->pos.z;
    fx_scale.x = 8.0f;
    fx_scale.y = 8.0f;
    fx_scale.z = 8.0f;

    fx_handle = UiSprite_Step_0113(0x1A, 0x1A, &fx_pos, 0x20000000);
    if (fx_handle != NULL) {
        UiSprite_Math_0138(fx_handle, &fx_scale, 0x2000U);
    }

    obj->state_entries[obj->state_depth - 1].step = 0;
    CoreObj_Leaf_0037(obj->state_entries, &obj->state_depth);
}

void StageCastleKeep_Leaf_0049(void *node) {
    CastleKeepProjectileObj *obj = node;

    obj->callback(obj);
}

s32 StageCastleKeep_Leaf_0050(void *node) {
    CastleKeepProjectileObj *obj = node;
    CastleKeepProjectileWork *work = obj->work;
    s16 dmg_primary = 1000;
    s16 dmg_secondary = 1500;
    void *raw_col;
    CastleKeepCollisionBox *col;
    u16 mask_flags;

    if ((gWorkMem_0432 & CASTLE_KEEP_FLAG_EASY) != 0U) {
        dmg_primary = 500;
        dmg_secondary = 1000;
    }
    if ((gWorkMem_0432 & CASTLE_KEEP_FLAG_HARD) != 0U) {
        dmg_primary = 1500;
        dmg_secondary = 2000;
    }

    raw_col = GfxVfx_Step_0012(obj->figure->first_child, 0, 0x0B00);
    if (raw_col == NULL) {
        return 0;
    }

    col = raw_col;
    work->saved_callback = obj->callback;
    obj->callback = StageCastleKeep_Leaf_0051;
    work->collider = col;
    col->shape_flags = 0x4001U;
    mask_flags = (u16)((col->mask_flags & 0xF9FFU) | 0x0400U);
    col->mask_flags = (u16)((mask_flags & 0xFFFCU) | 0x0003U);
    col->damage_primary = dmg_primary;
    col->damage_secondary = dmg_secondary;
    col->hit_type = 1;
    col->pitch_offset = 0;
    col->yaw_offset = 0;
    col->roll_offset = 0;
    col->offset.y = 100.0f;
    col->offset.x = 0.0f;
    col->offset.z = 0.0f;
    col->radius = 130.0f;
    return 1;
}

s32 StageCastleKeep_Leaf_0051(void *node) {
    CastleKeepProjectileObj *obj = node;
    CastleKeepProjectileWork *work = obj->work;

    if (work->collider != NULL) {
        Flags_SetHighBit16(work->collider);
    }
    return work->saved_callback(obj);
}

void *StageCastleKeep_Leaf_0052(void *node) {
    CastleKeepProjectileObj *obj = node;
    CastleKeepStateEntry *entry;

    obj->state_depth++;
    entry = &obj->state_entries[obj->state_depth];
    entry->step++;
    StageCastleKeep_DispatchKeepHazard(obj, entry->state_idx);
    obj->state_depth--;
    return NULL;
}
