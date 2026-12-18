/* Saw boss stage sliding gates, collidable pillars, ambient wind zones, and intro setup. */
#include "game_api.h"
#include "stages/stage_saw_boss_beta.h"

#include <string.h>

static const SawBossOffsetXZ sGateDustOffsets[4] = {
    { 0, -30 },
    { -4, -30 },
    { -12, -25 },
    { -20, -21 },
};

static const SawBossOffsetXZ sPillarDustOffsets[4] = {
    { 20, -20 },
    { 20, 20 },
    { -20, -20 },
    { -20, 20 },
};

static const SawBossZoneBounds sWindyZoneBounds[4] = {
    { -200, -360, 200, -100, -100, -210 },
    { 1020, 920, 310, 130, -850, -890 },
    { -40, -80, 220, 120, 180, 100 },
    { -2600, -2725, 860, 660, -180, -230 },
};

static const SawBossZoneStageConfig sWindyStageConfigs[16] = {
    { 0x413, 1, 1 },
    { 0, 0, 1 },
    { 0, 0, 2 },
    { 0x1BF, 0, 2 },
    { 0x81BF, 0, 0 },
    { 0x413, 1, 2 },
    { 0x413, 1, 3 },
    { 0x1BF, 0, 3 },
    { 0x81BF, 0, 0 },
    { 0x81BF, 0, 0 },
    { 0x413, 1, 4 },
    { 0x1BF, 0, 1 },
    { 0x1BF, 0, 4 },
    { 0x1BF, 0, 0 },
    { 0x1BF, 0, 4 },
    { 0x1BF, 0, 1 },
};

static SawBossCameraTarget sSawBossCameraTarget = { 0 };

static s32 SawBoss_PackS32(u32 bits) {
    s32 value = 0;

    memcpy(&value, &bits, sizeof(value));
    return value;
}

static SawBossFigure *SawBoss_ReadFigurePtr(const void *src) {
    SawBossFigure *ptr = NULL;

    memcpy(&ptr, src, sizeof(u32) < sizeof(ptr) ? sizeof(u32) : sizeof(ptr));
    return ptr;
}

static u16 SawBoss_ReadU16WordHead(const u32 *src) {
    u16 value = 0;

    memcpy(&value, src, sizeof(value));
    return value;
}

static void SawBoss_SpawnDustBurst(const Vec3f *center, const SawBossOffsetXZ *offsets, size_t count) {
    size_t i;

    for (i = 0; i < count; i++) {
        Vec3f dust_pos;
        void *sprite;

        dust_pos.x = (f32)offsets[i].dx + center->x;
        dust_pos.y = (f32)(center->y + 5.0);
        dust_pos.z = (f32)offsets[i].dz + center->z;
        sprite = UiSprite_Step_0113(0x1E, 0x1E, &dust_pos, 0x20000000);
        if (sprite != NULL) {
            Vec3f dust_scale = { 3.0f, 3.0f, 3.0f };

            UiSprite_Math_0138(sprite, &dust_scale, 0x2000);
            UiSprite_Step_0144(sprite, SawBoss_PackS32(0xA0A0A0FFU), 0x800);
        }
    }
}

static void SawBoss_StartGateAudio(SawBossActorNode *node, Vec3f *pos) {
    Archive_Math_0176(0x152, pos);
    node->sound_handle = Archive_Step_0209(0x172, pos);
    if (Archive_Step_0220(node->sound_handle) != 0) {
        Archive_Math_0214(node->sound_handle, 50.0f, 200.0f);
        Archive_Math_0215(node->sound_handle, 1.5f, 0.0f);
    }
}

static void SawBoss_UpdateGateAudio(s32 sound_handle, Vec3f *pos) {
    if (Archive_Step_0220(sound_handle) == 0) {
        return;
    }

    Archive_Step_0218(sound_handle, pos);
    if (gWorkMem_0496 & 1) {
        if (Archive_Step_0222(sound_handle) == 0) {
            Archive_Step_0221(sound_handle, 1);
        }
    } else if (Archive_Step_0222(sound_handle) != 0) {
        Archive_Step_0221(sound_handle, 0);
    }
}

static void SawBoss_DispatchPillarState(SawBossPillarNode *node, u8 state) {
    switch (state) {
        case SAW_BOSS_PILLAR_STATE_INIT:
            StageSawBoss_Step_0060(node);
            break;
        case SAW_BOSS_PILLAR_STATE_ACTIVE:
            StageSawBoss_Step_0061(node);
            break;
        case SAW_BOSS_PILLAR_STATE_SPAWN_DUST:
            StageSawBoss_Leaf_0062(node);
            break;
        case SAW_BOSS_PILLAR_STATE_DROP:
            StageSawBoss_Leaf_0063(node);
            break;
        case SAW_BOSS_PILLAR_STATE_WAIT:
            StageSawBoss_Leaf_0064(node);
            break;
        case SAW_BOSS_PILLAR_STATE_SLIDE:
            StageSawBoss_Leaf_0065(node);
            break;
        case SAW_BOSS_PILLAR_STATE_IDLE: {
            s32 node_bits = 0;

            memcpy(&node_bits, &node, sizeof(node_bits) < sizeof(node) ? sizeof(node_bits) : sizeof(node));
            StageSawBoss_Leaf_0066(node_bits);
            break;
        }
        default:
            break;
    }
}

void StageSawBoss_Math_0053(void *node_ptr) {
    SawBossActorNode *node = node_ptr;
    SawBossFigure *fig = node->figure;
    SawBossTarget *target = node->target;

    if (node->hit_flags & 0x1000) {
        SawBoss_SpawnDustBurst(&target->pos, sGateDustOffsets, 4);
        node->speed = 0.0f;
        SawBoss_StartGateAudio(node, &fig->pos);
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    }
}

void StageSawBoss_Math_0054(void *node_ptr) {
    SawBossActorNode *node = node_ptr;
    SawBossFigure *fig = node->figure;
    SawBossFigure *player_fig = SawBoss_ReadFigurePtr(&gWorkMem_0460);

    if (node->speed < 60.0f) {
        node->speed += 1.0f;
    } else {
        node->speed = 60.0f;
    }

    fig->pos.x += node->speed / 30.0f;
    SawBoss_UpdateGateAudio(node->sound_handle, &fig->pos);

    if ((f64)fig->pos.x >= -1195.0) {
        f32 dist_x;

        fig->pos.x = -1195.0f;
        node->speed = 0.0f;
        dist_x = player_fig->pos.x - fig->pos.x;
        if (dist_x <= 0.0f) {
            dist_x = -dist_x;
        }
        if (dist_x <= 200.0f) {
            if (!(gWorkMem_0496 & 1)) {
                Archive_Math_0176(0x152, &fig->pos);
            }
            if (Archive_Step_0220(node->sound_handle) != 0) {
                Archive_Step_0211(node->sound_handle);
                node->sound_handle = 0;
            }
            CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
            return;
        }
        CoreObj_Leaf_0044(node->state_stack, &node->state_depth, 3);
    }
}

void StageSawBoss_Math_0055(void *node_ptr) {
    SawBossActorNode *node = node_ptr;
    SawBossFigure *fig = node->figure;
    SawBossFigure *player_fig = SawBoss_ReadFigurePtr(&gWorkMem_0460);

    if ((fig->pos.y - 30.0f) >= player_fig->pos.y) {
        SawBoss_StartGateAudio(node, &fig->pos);
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    }
}

void StageSawBoss_Math_0056(void *node_ptr) {
    SawBossActorNode *node = node_ptr;
    SawBossFigure *fig = node->figure;
    SawBossTarget *target = node->target;

    if (WorldGen_Math_0148(&target->pos, &fig->pos) <= 120.0f) {
        if (node->speed > 2.0f) {
            node->speed -= 2.0f;
        } else {
            node->speed = 2.0f;
        }
    } else {
        node->speed = 120.0f;
    }

    fig->pos.x -= node->speed / 30.0f;
    SawBoss_UpdateGateAudio(node->sound_handle, &fig->pos);

    if (fig->pos.x <= target->pos.x) {
        fig->pos.x = target->pos.x;
        if (!(gWorkMem_0496 & 1)) {
            Archive_Math_0176(0x152, &fig->pos);
        }
        if (Archive_Step_0220(node->sound_handle) != 0) {
            Archive_Step_0211(node->sound_handle);
            node->sound_handle = 0;
        }
        CoreObj_Leaf_0044(node->state_stack, &node->state_depth, 0);
    }
}

s32 StageSawBoss_Step_0057(void *node_ptr) {
    SawBossActorNode *node = node_ptr;

    if (Archive_Step_0220(node->sound_handle) != 0) {
        Archive_Step_0211(node->sound_handle);
    }
    WorldGen_Leaf_0125(node);
    node->saved_callback(node);
    return 0;
}

s32 StageSawBoss_Step_0058(void *node_ptr, void *unused) {
    SawBossActorNode *node = node_ptr;

    (void)unused;
    node->hit_flags |= 0x1000;
    return WorldGen_Leaf_0157(node->figure, node->col_header, node);
}

void *StageSawBoss_Leaf_0059(void *node_ptr) {
    SawBossPillarNode *node = node_ptr;
    s16 depth = (s16)(node->state_depth + 1);

    node->state_depth = depth;
    node->state_stack[depth].step++;
    SawBoss_DispatchPillarState(node, node->state_stack[depth].state);
    node->state_depth--;
    return NULL;
}

void *StageSawBoss_Step_0060(void *node_ptr) {
    SawBossPillarNode *node = node_ptr;
    SawBossFigure *fig;
    void *gs_raw = &gGameState;
    const SawBossGameStateView *gs = gs_raw;
    s16 depth;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x265) != 0) {
        if (node->target != NULL) {
            WorldGen_Leaf_0039(node);
        }
        node->callback(node);
        return NULL;
    }

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    node->figure = fig;
    if (fig == NULL) {
        node->callback(node);
        return NULL;
    }

    fig->flags |= 0x800;
    fig->flags |= 0x100;
    {
        u32 seg_addr = CVL_SEG06_OFF_019D60;
        void *seg_ptr = NULL;

        memcpy(&seg_ptr, &seg_addr, sizeof(seg_addr) < sizeof(seg_ptr) ? sizeof(seg_addr) : sizeof(seg_ptr));
        fig->seg_addr = seg_ptr;
    }
    fig->anim_param = gs->segment_table;
    fig->packed_18 = gs->packed_2B0C;
    fig->packed_24 = gs->packed_007C;
    WorldGen_Leaf_0036(node, fig);
    node->kind_id |= 0x1000;
    node->model_info = WorldGen_Step_0103(fig->seg_addr, fig->anim_param);
    node->kind_id |= 0x800;
    node->col_callback = StageSawBoss_Step_0068;
    fig->model_part = WorldGen_Step_0104(fig->seg_addr, fig->anim_param, 1);
    WorldGen_Step_0123(node);
    node->saved_callback = node->callback;
    node->callback = StageSawBoss_Step_0067;
    node->hit_flags = 0;
    node->timer = 0;
    if (node->target != NULL) {
        WorldGen_Leaf_0039(node);
    }
    CoreObj_Leaf_0044(node->state_stack, &node->state_depth, 1);
    depth = node->state_depth;
    node->state_stack[depth].step++;
    SawBoss_DispatchPillarState(node, node->state_stack[depth].state);
    return NULL;
}

void *StageSawBoss_Step_0061(void *node_ptr) {
    SawBossPillarNode *node = node_ptr;
    SawBossFigure *fig = node->figure;
    void *gs_raw = &gGameState;
    const SawBossGameStateView *gs = gs_raw;
    s16 depth;

    if (WorldGen_Step_0034(&fig->pos, fig) != 0) {
        node->callback(node);
        return NULL;
    }

    fig->packed_18 = gs->packed_2B0C;
    fig->packed_24 = gs->packed_007C;
    WorldGen_Leaf_0159(fig, node->col_header);

    depth = (s16)(node->state_depth + 1);
    node->state_depth = depth;
    node->state_stack[depth].step++;
    SawBoss_DispatchPillarState(node, (u8)(node->state_stack[depth].state + 2));
    node->state_depth--;
    node->hit_flags &= 0xEFFF;
    return NULL;
}

void StageSawBoss_Leaf_0062(void *node_ptr) {
    SawBossPillarNode *node = node_ptr;
    SawBossTarget *target = node->target;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x265) != 0) {
        SawBoss_SpawnDustBurst(&target->pos, sPillarDustOffsets, 4);
        Archive_Step_0184(0x172);
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    }
}

void StageSawBoss_Leaf_0063(void *node_ptr) {
    SawBossPillarNode *node = node_ptr;
    SawBossTarget *target = node->target;
    SawBossFigure *fig = node->figure;

    fig->pos.y = target->pos.y - (0.326666653f * (f32)node->timer);
    node->timer++;
    if ((f64)fig->pos.y <= (f64)target->pos.y - 5.0) {
        node->timer = 0;
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    }
}

void StageSawBoss_Leaf_0064(void *node_ptr) {
    SawBossPillarNode *node = node_ptr;

    node->timer++;
    if (node->timer >= 0x1E) {
        node->timer = 0;
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    }
}

void StageSawBoss_Leaf_0065(void *node_ptr) {
    SawBossPillarNode *node = node_ptr;
    SawBossFigure *fig = node->figure;

    fig->pos.x = (f32)((f64)fig->pos.x + 0.333333333333);
    if ((f64)fig->pos.x >= (f64)node->target->pos.x + 37.0) {
        Archive_Step_0184(0x152);
        Archive_Step_0184(0x8172);
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    }
}

void StageSawBoss_Leaf_0066(s32 unused) {
    (void)unused;
}

s32 StageSawBoss_Step_0067(void *node_ptr) {
    SawBossPillarNode *node = node_ptr;

    WorldGen_Leaf_0125(node);
    node->saved_callback(node);
    return 0;
}

s32 StageSawBoss_Step_0068(void *node_ptr, void *unused) {
    SawBossPillarNode *node = node_ptr;

    (void)unused;
    node->hit_flags |= 0x1000;
    return WorldGen_Leaf_0157(node->figure, node->col_header, node);
}

void *StageSawBoss_Leaf_0069(void *node_ptr) {
    SawBossZoneNode *node = node_ptr;
    s16 depth = (s16)(node->state_depth + 1);

    node->state_depth = depth;
    node->state_stack[depth].step++;
    switch (node->state_stack[depth].state) {
        case SAW_BOSS_ZONE_STATE_INIT:
            StageSawBoss_Step_0070(node);
            break;
        case SAW_BOSS_ZONE_STATE_CHECK:
            StageSawBoss_Leaf_0071(node);
            break;
        default:
            break;
    }
    node->state_depth--;
    return NULL;
}

void StageSawBoss_Step_0070(void *node_ptr) {
    SawBossZoneNode *node = node_ptr;
    u16 stage_id = SawBoss_ReadU16WordHead(&gWorkMem_0446);
    s32 sound_id = 0;
    s32 wind_off = 0;
    s32 zone_id = 0;

    if (stage_id < 16U) {
        sound_id = sWindyStageConfigs[stage_id].sound_id;
        wind_off = sWindyStageConfigs[stage_id].wind_off;
        zone_id = sWindyStageConfigs[stage_id].zone_id;
    }

    if (sound_id != 0) {
        Archive_Step_0184(sound_id);
    }
    if (wind_off == 0) {
        Archive_Step_0184(0x412);
    }
    if (node->trigger_data != NULL) {
        WorldGen_Leaf_0039(node);
    }

    if (zone_id != 0) {
        node->zone_index = zone_id;
        node->in_zone = wind_off;
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    } else {
        node->callback(node);
    }
}

void StageSawBoss_Leaf_0071(void *node_ptr) {
    SawBossZoneNode *node = node_ptr;
    const SawBossZoneBounds *bounds = &sWindyZoneBounds[node->zone_index - 1];
    SawBossFigure *player_fig = SawBoss_ReadFigurePtr(gStaticData_1622);
    s32 in_zone = 1;

    if ((f32)bounds->max_x < player_fig->pos.x) {
        in_zone = 0;
    }
    if (player_fig->pos.x < (f32)bounds->min_x) {
        in_zone = 0;
    }
    if ((f32)bounds->max_y < player_fig->pos.y) {
        in_zone = 0;
    }
    if (player_fig->pos.y < (f32)bounds->min_y) {
        in_zone = 0;
    }
    if ((f32)bounds->max_z < player_fig->pos.z) {
        in_zone = 0;
    }
    if (player_fig->pos.z < (f32)bounds->min_z) {
        in_zone = 0;
    }

    if (in_zone != node->in_zone) {
        if (in_zone != 0) {
            Archive_Step_0184(0x411);
        } else {
            Archive_Step_0184(0x412);
        }
        node->in_zone = in_zone;
    }
}

s32 StageSawBoss_Leaf_0072(s32 unused) {
    (void)unused;
    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x2A7) != 0) {
        return 1;
    }
    return 0;
}

void StageSawBoss_Math_0073(s16 param) {
    void *player_ctx = SawBoss_ReadFigurePtr(&gWorkMem_0490);
    Vec3f player_pos = { -1240.0f, 720.0f, 6.934937f };

    PlayerCore_Leaf_0088(player_ctx, 0x17);
    PlayerCore_Step_0094(player_ctx, &player_pos);

    sSawBossCameraTarget.target = NULL;
    sSawBossCameraTarget.flags = 0;
    sSawBossCameraTarget.param = param;
    sSawBossCameraTarget.dir.x = -0.696141005f;
    sSawBossCameraTarget.dir.y = -0.169098005f;
    sSawBossCameraTarget.dir.z = -0.697705984f;
    sSawBossCameraTarget.pos_x = -1195.0f;
    sSawBossCameraTarget.state = 0;
    sSawBossCameraTarget.pos_y = 710.0f;
    sSawBossCameraTarget.pos_z = -30.0f;
    sSawBossCameraTarget.look_y = 720.0f;
    sSawBossCameraTarget.look_z = 700.0f;
}
