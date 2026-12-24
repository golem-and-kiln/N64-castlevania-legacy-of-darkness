/*
 * Saw-boss arena hazard controllers: circular track saws, ceiling drop saws,
 * and boss step platform initialization, audio, spark VFX, and hitboxes.
 */
#include "game_api.h"
#include "stages/stage_saw_boss_core.h"

#include <string.h>

#define SAW_FLAG_VISIBLE       0x0100U
#define SAW_FLAG_ACTIVE        0x0800U
#define SAW_TRACK_WAYPOINT_MSK 0x000FU
#define SAW_TRACK_SIDE_ALT     0x0010U
#define SAW_TRACK_SFX_START    0x0100U
#define SAW_TRACK_SFX_PLAYING  0x0200U
#define SAW_TRACK_SFX_STOP     0x0400U
#define SAW_HITBOX_ACTIVE_MASK 0x0900U
#define SAW_HITBOX_CLEAR_MASK  0xF6FFU
#define SAW_HIT_TYPE_BLADE     0x02AF
#define SAW_DIFF_EASY_BIT      0x0010U
#define SAW_DIFF_HARD_BIT      0x0040U
#define SAW_BLADE_SPIN_STEP    0x1000
#define SAW_PAUSE_FRAMES       7U
#define SAW_TRIG_SCALE         32768.0f

static const SawTrackConfig sTrackSawConfigs[4] = {
    {
        { { 2056, 1170 }, { 2056, 1130 }, { 2104, 1130 }, { 2104, 1170 } },
        { 1.0f, 1.4f, 2.2f },
        0x0000U,
        0x038DU,
        0x0391U,
        0U
    },
    {
        { { 2156, 1170 }, { 2204, 1170 }, { 2204, 1130 }, { 2156, 1130 } },
        { 1.0f, 1.4f, 2.2f },
        0x0010U,
        0x038EU,
        0x0392U,
        0U
    },
    {
        { { 2156, 1090 }, { 2204, 1090 }, { 2204, 1130 }, { 2156, 1130 } },
        { 1.8f, 2.1f, 3.2f },
        0x0010U,
        0x038CU,
        0x0390U,
        0U
    },
    {
        { { 2056, 1090 }, { 2056, 1130 }, { 2104, 1130 }, { 2104, 1090 } },
        { 1.0f, 1.4f, 2.2f },
        0x0000U,
        0x038BU,
        0x038FU,
        0U
    }
};

static const SawCeilingConfig sCeilingSawConfigs[3] = {
    { -2701, 986, -120, 45U, 0x038BU },
    { -2701, 986,  -60,  0U, 0x038CU },
    { -2701, 986,    0, 30U, 0x038DU }
};

static const Vec3s sBossStepStartPos = { 1090, 210, 880 };

static void *StageSawBoss_DispatchTrackSaw(SawTrackActor *actor, u8 state_id) {
    switch (state_id) {
        case 0U:
            return StageSawBoss_Math_0002(actor);
        case 1U:
            return StageSawBoss_Math_0003(actor);
        default:
            return NULL;
    }
}

static void *StageSawBoss_DispatchCeilingSaw(SawCeilingActor *actor, u8 state_id) {
    switch (state_id) {
        case 0U:
            return StageSawBoss_Math_0014(actor);
        case 1U:
            return StageSawBoss_Math_0015(actor);
        default:
            return NULL;
    }
}

static void *StageSawBoss_DispatchBossStep(SawStepActor *actor, u8 state_id) {
    switch (state_id) {
        case 0U:
            return StageSawBoss_Math_0026(actor);
        case 1U:
            return StageSawBoss_Step_0027(actor);
        default:
            return NULL;
    }
}

void *StageSawBoss_Leaf_0001(void *node) {
    SawTrackActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);
    SawStateSlot *slot = &actor->state_stack[depth];

    actor->state_depth = depth;
    slot->step_count++;
    StageSawBoss_DispatchTrackSaw(actor, slot->state_id);
    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void *StageSawBoss_Math_0002(void *node) {
    SawTrackActor *actor = node;
    SawSpawnData *spawn = actor->spawn_data;
    void *dlist = NULL;
    u32 seg_addr;
    u32 mode_flags = 0U;
    StageSawBossSawBossFigure *fig;
    StageSawBossSawBossFigure *blade;
    const SawTrackConfig *cfg;
    s32 sfx_handle;
    SawStateSlot *slot;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->figure = fig;
    if (fig == NULL) {
        actor->destroy_fn(actor);
        return NULL;
    }

    fig->flags |= SAW_FLAG_ACTIVE;
    fig->flags |= SAW_FLAG_VISIBLE;
    seg_addr = CVL_SEG06_OFF_019550;
    memcpy(&dlist, &seg_addr, sizeof(seg_addr));
    fig->dlist = dlist;
    fig->asset_bank = gGameState.state_field_2B14;
    memcpy(&fig->color_18, &gGameState.state_field_2B0C, sizeof(fig->color_18));
    memcpy(&fig->color_24, &gGameState.state_field_007C, sizeof(fig->color_24));
    WorldGen_Leaf_0036(actor, fig);
    fig->collision_mesh = WorldGen_Step_0104(fig->dlist, fig->asset_bank, 8);

    blade = CoreObj_Math_0132(0x10, fig);
    if (blade == NULL) {
        actor->destroy_fn(actor);
        return NULL;
    }

    blade->flags |= SAW_FLAG_ACTIVE;
    blade->flags |= SAW_FLAG_VISIBLE;
    seg_addr = CVL_SEG06_OFF_0196B8;
    dlist = NULL;
    memcpy(&dlist, &seg_addr, sizeof(seg_addr));
    blade->dlist = dlist;
    blade->asset_bank = gGameState.state_field_2B14;
    memcpy(&blade->color_18, &gGameState.state_field_2B0C, sizeof(blade->color_18));
    blade->pos.z = 10.0f;
    memcpy(&blade->color_24, &gGameState.state_field_007C, sizeof(blade->color_24));
    blade->rot.y = CoreObj_Leaf_0102(0);

    cfg = &sTrackSawConfigs[spawn->variant_index];
    actor->config = cfg;
    actor->spark_vfx = NULL;
    actor->track_flags = cfg->init_flags;

    memcpy(&mode_flags, &gWorkMem_0432, sizeof(mode_flags));
    if ((mode_flags & SAW_DIFF_EASY_BIT) != 0U) {
        actor->difficulty = 0U;
    } else if ((mode_flags & SAW_DIFF_HARD_BIT) != 0U) {
        actor->difficulty = 2U;
    } else {
        actor->difficulty = 1U;
    }

    actor->prev_destroy_fn = actor->destroy_fn;
    actor->destroy_fn = StageSawBoss_Step_0006;
    if (StageSawBoss_Leaf_0007(actor) == 0) {
        actor->destroy_fn(actor);
        return NULL;
    }

    sfx_handle = Archive_Step_0209(actor->config->move_sfx_id, &fig->pos);
    actor->move_sfx_handle = sfx_handle;
    if (Archive_Step_0220(sfx_handle) != 0) {
        Archive_Math_0214(actor->move_sfx_handle, 50.0f, 150.0f);
        Archive_Math_0215(actor->move_sfx_handle, 2.0f, 0.0f);
    }

    if (actor->spawn_data != NULL) {
        WorldGen_Leaf_0039(actor);
    }

    CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 1);
    slot = &actor->state_stack[actor->state_depth];
    slot->step_count++;
    return StageSawBoss_DispatchTrackSaw(actor, slot->state_id);
}

void *StageSawBoss_Math_0003(void *node) {
    SawTrackActor *actor = node;
    StageSawBossSawBossFigure *fig = actor->figure;
    StageSawBossSawBossFigure *blade = fig->first_child;
    void *player_raw = gGameState.state_field_2960;
    StageSawBossSawBossFigure *player_fig = player_raw;
    s16 depth;
    SawStateSlot *slot;
    s32 sfx_handle;

    if (WorldGen_Step_0034(actor, &fig->pos) != 0) {
        actor->destroy_fn(actor);
        return NULL;
    }

    blade->rot.y = (s16)(blade->rot.y + SAW_BLADE_SPIN_STEP);

    depth = (s16)(actor->state_depth + 1);
    slot = &actor->state_stack[depth];
    actor->state_depth = depth;
    slot->step_count++;
    switch (slot->state_id) {
        case 0U:
            StageSawBoss_Leaf_0004(actor);
            break;
        case 1U:
            StageSawBoss_Math_0005(actor);
            break;
        default:
            break;
    }
    actor->state_depth = (s16)(actor->state_depth - 1);

    memcpy(&fig->color_18, &gGameState.state_field_2B0C, sizeof(fig->color_18));
    memcpy(&fig->color_24, &gGameState.state_field_007C, sizeof(fig->color_24));
    memcpy(&fig->first_child->color_18, &gGameState.state_field_2B0C, sizeof(fig->first_child->color_18));
    memcpy(&fig->first_child->color_24, &gGameState.state_field_007C, sizeof(fig->first_child->color_24));

    if (Archive_Step_0220(actor->move_sfx_handle) != 0) {
        Archive_Step_0218(actor->move_sfx_handle, &fig->pos);
    }

    if ((actor->track_flags & SAW_TRACK_SFX_START) != 0U) {
        sfx_handle = Archive_Step_0209(actor->config->spark_sfx_id, &fig->pos);
        actor->spark_sfx_handle = sfx_handle;
        if (Archive_Step_0220(sfx_handle) != 0) {
            Archive_Math_0214(actor->spark_sfx_handle, 50.0f, 150.0f);
            Archive_Math_0215(actor->spark_sfx_handle, 3.0f, 0.0f);
        }
        actor->track_flags = (u16)(actor->track_flags & ~SAW_TRACK_SFX_START);
        actor->track_flags = (u16)(actor->track_flags | SAW_TRACK_SFX_PLAYING);
    }

    if (((actor->track_flags & SAW_TRACK_SFX_PLAYING) != 0U) &&
        (Archive_Step_0220(actor->spark_sfx_handle) != 0)) {
        Archive_Step_0218(actor->spark_sfx_handle, &fig->pos);
    }

    if ((actor->track_flags & SAW_TRACK_SFX_STOP) != 0U) {
        if (Archive_Step_0220(actor->spark_sfx_handle) != 0) {
            Archive_Step_0211(actor->spark_sfx_handle);
            actor->spark_sfx_handle = 0;
        }
        actor->track_flags = (u16)(actor->track_flags & ~SAW_TRACK_SFX_START);
        actor->track_flags = (u16)(actor->track_flags & ~SAW_TRACK_SFX_PLAYING);
        actor->track_flags = (u16)(actor->track_flags & ~SAW_TRACK_SFX_STOP);
    }

    if ((f64)WorldGen_Math_0148(&player_fig->pos, &fig->pos) < 30.0) {
        StageSawBoss_Leaf_0008(actor, 0, 0);
    } else {
        StageSawBoss_Leaf_0009(actor);
    }
    return NULL;
}

void StageSawBoss_Leaf_0004(void *node) {
    SawTrackActor *actor = node;
    u16 next_idx = (u16)((actor->track_flags & SAW_TRACK_WAYPOINT_MSK) + 1U);
    Vec3f target;

    actor->traveled_dist = 0.0f;
    if (next_idx >= 4U) {
        next_idx = 0U;
    }

    actor->track_flags = (u16)((actor->track_flags & 0xFFF0U) | next_idx);
    target.x = (f32)actor->config->waypoints[next_idx].x;
    target.y = actor->spawn_data->pos.y;
    target.z = (f32)actor->config->waypoints[next_idx].z;

    actor->segment_dist = WorldGen_Math_0148(&actor->figure->pos, &target);
    actor->move_angle = WorldGen_Math_0151(&actor->figure->pos, &target, 0, 0);
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

void StageSawBoss_Math_0005(void *node) {
    SawTrackActor *actor = node;
    SawSpawnData *spawn = actor->spawn_data;
    StageSawBossSawBossFigure *fig = actor->figure;
    u16 track_flags = actor->track_flags;
    u16 wp_idx = (u16)(track_flags & SAW_TRACK_WAYPOINT_MSK);
    f32 speed = actor->config->speeds[actor->difficulty];
    f32 abs_speed;

    if ((track_flags & SAW_TRACK_SIDE_ALT) != 0U) {
        if (wp_idx == 3U) {
            speed = (f32)((f64)speed * 0.5);
            if (actor->spark_vfx == NULL) {
                StageSawBoss_Leaf_0011(actor, NULL);
                actor->track_flags = (u16)(actor->track_flags | SAW_TRACK_SFX_START);
            }
        }
    } else if (wp_idx == 2U) {
        speed = (f32)((f64)speed * 0.5);
        if (actor->spark_vfx == NULL) {
            s32 side_flag = 1;
            void *side_ptr = NULL;

            memcpy(&side_ptr, &side_flag, sizeof(side_flag));
            StageSawBoss_Leaf_0011(actor, side_ptr);
            actor->track_flags = (u16)(actor->track_flags | SAW_TRACK_SFX_START);
        }
    }

    StageSawBoss_Leaf_0010(actor, actor->move_angle, speed);
    abs_speed = (speed > 0.0f) ? speed : -speed;
    actor->traveled_dist += abs_speed;

    if (!(actor->traveled_dist < actor->segment_dist)) {
        fig->pos.x = (f32)actor->config->waypoints[wp_idx].x;
        fig->pos.y = spawn->pos.y;
        fig->pos.z = (f32)actor->config->waypoints[wp_idx].z;
        if (actor->spark_vfx != NULL) {
            StageSawBoss_Leaf_0012(actor);
            actor->track_flags = (u16)(actor->track_flags | SAW_TRACK_SFX_STOP);
        }
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 0);
    }
}

void StageSawBoss_Step_0006(void *node) {
    SawTrackActor *actor = node;

    if (actor->hitbox_owner != NULL) {
        Flags_SetHighBit16(actor->hitbox_owner);
    }
    if (Archive_Step_0220(actor->move_sfx_handle) != 0) {
        Archive_Step_0211(actor->move_sfx_handle);
        actor->move_sfx_handle = 0;
    }
    if (Archive_Step_0220(actor->spark_sfx_handle) != 0) {
        Archive_Step_0211(actor->spark_sfx_handle);
        actor->spark_sfx_handle = 0;
    }
    actor->prev_destroy_fn(actor);
}

s32 StageSawBoss_Leaf_0007(void *node) {
    SawTrackActor *actor = node;
    StageSawBossSawBossFigure *fig = actor->figure;
    SawHitboxOwner *owner;
    SawHitboxPart *part;
    u16 attr_bits;

    owner = GfxVfx_Step_0008(fig);
    if (owner == NULL) {
        return 0;
    }

    actor->hitbox_owner = owner;
    attr_bits = (u16)(owner->flags_0a & 0xFFFCU);
    attr_bits = (u16)(attr_bits | 0x0003U);
    attr_bits = (u16)(attr_bits & 0xF9FFU);
    owner->flags_0a = (u16)(attr_bits | 0x0400U);

    part = GfxVfx_Step_0010(fig, 1);
    if (part == NULL) {
        return 0;
    }
    GfxVfx_Leaf_0014(owner, part, 9);
    part->rot_x = 0x4000;
    part->rot_y = -0x4000;
    part->rot_z = 0;
    part->radius = 30.0f;
    part->offset.y = 30.0f;
    part->height = 350.0f;
    part->offset.x = 50.0f;
    part->offset.z = 0.0f;

    part = GfxVfx_Step_0010(fig, 1);
    if (part == NULL) {
        return 0;
    }
    GfxVfx_Leaf_0014(owner, part, 9);
    part->mode = 0x4001U;
    part->hit_type = SAW_HIT_TYPE_BLADE;
    part->damage = (s16)((actor->difficulty * 500) + 500);
    part->rot_x = 0x4000;
    part->rot_y = 0;
    part->rot_z = 0;
    part->offset.x = 0.0f;
    part->offset.y = 0.0f;
    part->offset.z = 0.0f;
    part->radius = 20.0f;
    part->height = 190.0f;
    return 1;
}

u16 StageSawBoss_Leaf_0008(void *node, s32 unused_a, s32 unused_b) {
    SawTrackActor *actor = node;
    SawSpawnData *spawn = actor->spawn_data;
    SawHitboxOwner *owner = actor->hitbox_owner;
    SawHitboxPart *blade_part;
    void *player_raw = NULL;
    StageSawBossSawBossFigure *player_fig;
    u16 yaw;

    (void)unused_a;
    (void)unused_b;

    memcpy(&player_raw, &gWorkMem_0460, sizeof(gWorkMem_0460) < sizeof(player_raw) ? sizeof(gWorkMem_0460) : sizeof(player_raw));
    player_fig = player_raw;

    owner->flags_00 = (u16)(owner->flags_00 | SAW_HITBOX_ACTIVE_MASK);
    blade_part = owner->part_list->next;
    yaw = WorldGen_Math_0151(&actor->figure->pos, &player_fig->pos, 0, 0);
    blade_part->rot_y = (s16)(yaw - spawn->yaw);
    return (u16)blade_part->rot_y;
}

s32 StageSawBoss_Leaf_0009(void *node) {
    SawTrackActor *actor = node;

    actor->hitbox_owner->flags_00 = (u16)(actor->hitbox_owner->flags_00 & SAW_HITBOX_CLEAR_MASK);
    return 0;
}

void StageSawBoss_Leaf_0010(void *node, u16 angle, f32 speed) {
    SawTrackActor *actor = node;
    StageSawBossSawBossFigure *fig = actor->figure;

    fig->pos.x += speed * ((f32)sins(angle) / SAW_TRIG_SCALE);
    fig->pos.z += speed * ((f32)coss(angle) / SAW_TRIG_SCALE);
}

void StageSawBoss_Leaf_0011(void *node, void *side_flag) {
    SawTrackActor *actor = node;
    StageSawBossSawBossFigure *fig = actor->figure;
    u16 pitch = (side_flag != NULL) ? 0xC000U : 0x4000U;
    u16 yaw = (u16)(fig->rot.y + 0x4000);
    s16 sin_pitch;
    f32 sin_yaw;
    f32 cos_yaw;
    Vec3f dir;
    void *vfx;

    s32 fig_bits = 0;

    sin_pitch = sins(pitch);
    sin_yaw = (f32)sins(yaw);
    dir.x = (f32)((f64)(sin_yaw / SAW_TRIG_SCALE) * (f64)((f32)sin_pitch / SAW_TRIG_SCALE));
    dir.y = (f32)((f64)((f32)coss(pitch) / SAW_TRIG_SCALE));
    sin_pitch = sins(pitch);
    cos_yaw = (f32)coss(yaw);
    dir.z = (f32)((f64)(cos_yaw / SAW_TRIG_SCALE) * (f64)((f32)sin_pitch / SAW_TRIG_SCALE));

    memcpy(&fig_bits, &fig, sizeof(fig_bits) < sizeof(fig) ? sizeof(fig_bits) : sizeof(fig));
    vfx = ActorCore_Leaf_0054(fig_bits, &dir, 0x800, 0.0f);
    actor->spark_vfx = vfx;
    if (vfx != NULL) {
        Vec3f offset;

        offset.x = 180.0f;
        offset.y = 0.0f;
        offset.z = 0.0f;
        UiSprite_Math_0136(vfx, &offset, 0x4000);
    }
}

void StageSawBoss_Leaf_0012(void *node) {
    SawTrackActor *actor = node;

    if (actor->spark_vfx != NULL) {
        UiSprite_Step_0153(actor->spark_vfx);
        actor->spark_vfx = NULL;
    }
}

void *StageSawBoss_Leaf_0013(void *node) {
    SawCeilingActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);
    SawStateSlot *slot = &actor->state_stack[depth];

    actor->state_depth = depth;
    slot->step_count++;
    StageSawBoss_DispatchCeilingSaw(actor, slot->state_id);
    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void *StageSawBoss_Math_0014(void *node) {
    SawCeilingActor *actor = node;
    SawSpawnData *spawn = actor->spawn_data;
    void *dlist = NULL;
    u32 seg_addr = CVL_SEG06_OFF_019A60;
    StageSawBossSawBossFigure *fig;
    StageSawBossSawBossFigure *blade;
    const SawCeilingConfig *cfg;
    s32 sfx_handle;
    SawStateSlot *slot;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->figure = fig;
    WorldGen_Leaf_0036(actor, fig);

    memcpy(&dlist, &seg_addr, sizeof(seg_addr));
    fig->collision_mesh = WorldGen_Step_0104(dlist, gGameState.state_field_2B14, 8);

    blade = CoreObj_Math_0132(0x10, fig);
    if (blade == NULL) {
        actor->destroy_fn(actor);
        return NULL;
    }

    blade->flags |= SAW_FLAG_ACTIVE;
    blade->flags |= SAW_FLAG_VISIBLE;
    blade->dlist = dlist;
    blade->asset_bank = gGameState.state_field_2B14;
    memcpy(&blade->color_18, &gGameState.state_field_2B0C, sizeof(blade->color_18));
    memcpy(&blade->color_24, &gGameState.state_field_007C, sizeof(blade->color_24));

    actor->timer = 0U;
    actor->state_flags = 0U;
    cfg = &sCeilingSawConfigs[spawn->variant_index];
    actor->config = cfg;

    if ((gGameState.state_field_2858 & SAW_DIFF_EASY_BIT) != 0) {
        actor->difficulty = 0U;
    } else if ((gGameState.state_field_2858 & SAW_DIFF_HARD_BIT) != 0) {
        actor->difficulty = 2U;
    } else {
        actor->difficulty = 1U;
    }

    actor->drop_angle = (u16)CoreObj_Math_0112((f32)cfg->target_x - spawn->pos.x,
                                               (f32)cfg->target_y - spawn->pos.y);
    blade->rot.z = CoreObj_Leaf_0102(0);

    actor->prev_destroy_fn = actor->destroy_fn;
    actor->destroy_fn = StageSawBoss_Step_0021;
    if (StageSawBoss_Leaf_0022(actor) == 0) {
        actor->destroy_fn(actor);
        return NULL;
    }

    sfx_handle = Archive_Step_0209(actor->config->sfx_id, &blade->pos);
    actor->sfx_handle = sfx_handle;
    if (Archive_Step_0220(sfx_handle) != 0) {
        Archive_Math_0214(actor->sfx_handle, 50.0f, 150.0f);
        Archive_Math_0215(actor->sfx_handle, 2.0f, 0.0f);
    }

    if (actor->spawn_data != NULL) {
        WorldGen_Leaf_0039(actor);
    }

    CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 1);
    slot = &actor->state_stack[actor->state_depth];
    slot->step_count++;
    return StageSawBoss_DispatchCeilingSaw(actor, slot->state_id);
}

void *StageSawBoss_Math_0015(void *node) {
    SawCeilingActor *actor = node;
    StageSawBossSawBossFigure *fig = actor->figure;
    StageSawBossSawBossFigure *blade = fig->first_child;
    void *player_raw = NULL;
    StageSawBossSawBossFigure *player_fig;
    s16 depth;
    SawStateSlot *slot;
    void *cam_ctx = NULL;
    s32 sfx_handle;

    memcpy(&player_raw, &gWorkMem_0460, sizeof(gWorkMem_0460) < sizeof(player_raw) ? sizeof(gWorkMem_0460) : sizeof(player_raw));
    player_fig = player_raw;

    if (WorldGen_Step_0034(actor, &fig->pos) != 0) {
        actor->destroy_fn(actor);
        return NULL;
    }

    blade->rot.z = (s16)(blade->rot.z + SAW_BLADE_SPIN_STEP);

    depth = (s16)(actor->state_depth + 1);
    slot = &actor->state_stack[depth];
    actor->state_depth = depth;
    slot->step_count++;
    switch (slot->state_id) {
        case 0U:
            StageSawBoss_Leaf_0016(actor);
            break;
        case 1U:
            StageSawBoss_Leaf_0018(actor);
            break;
        case 2U:
            StageSawBoss_Leaf_0019(actor);
            break;
        case 3U:
            StageSawBoss_Leaf_0017(actor);
            break;
        case 4U:
            StageSawBoss_Leaf_0020(actor);
            break;
        default:
            break;
    }
    actor->state_depth = (s16)(actor->state_depth - 1);

    memcpy(&blade->color_18, &gGameState.state_field_2B0C, sizeof(blade->color_18));
    memcpy(&blade->color_24, &gGameState.state_field_007C, sizeof(blade->color_24));

    memcpy(&cam_ctx, &gGameState.state_field_2B6C, sizeof(gGameState.state_field_2B6C));
    if (PlayerCore_Math_0113(cam_ctx, &fig->pos, 20.0f) != 0) {
        if (Archive_Step_0220(actor->sfx_handle) != 0) {
            Archive_Step_0218(actor->sfx_handle, &fig->pos);
        } else {
            sfx_handle = Archive_Step_0209(actor->config->sfx_id, &fig->pos);
            actor->sfx_handle = sfx_handle;
            if (Archive_Step_0220(sfx_handle) != 0) {
                Archive_Math_0214(actor->sfx_handle, 50.0f, 150.0f);
                Archive_Math_0215(actor->sfx_handle, 2.0f, 0.0f);
            }
        }
    } else if (Archive_Step_0220(actor->sfx_handle) != 0) {
        Archive_Step_0211(actor->sfx_handle);
        actor->sfx_handle = 0;
    }

    if ((f64)WorldGen_Math_0148(&player_fig->pos, &fig->pos) < 30.0) {
        StageSawBoss_Math_0023(actor, 0, 0, 0);
    } else {
        StageSawBoss_Leaf_0024(actor);
    }
    return NULL;
}

void StageSawBoss_Leaf_0016(void *node) {
    SawCeilingActor *actor = node;

    actor->timer++;
    if (actor->timer >= actor->config->wait_frames) {
        actor->timer = 0U;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageSawBoss_Leaf_0017(void *node) {
    SawCeilingActor *actor = node;
    SawSpawnData *spawn = actor->spawn_data;
    StageSawBossSawBossFigure *fig = actor->figure;

    fig->pos.x += -3.0f * ((f32)sins(actor->drop_angle) / SAW_TRIG_SCALE);
    fig->pos.y += -3.0f * ((f32)coss(actor->drop_angle) / SAW_TRIG_SCALE);
    actor->timer++;

    if (!(fig->pos.y < spawn->pos.y)) {
        fig->pos.x = spawn->pos.x;
        fig->pos.y = spawn->pos.y;
        actor->timer = 0U;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageSawBoss_Leaf_0018(void *node) {
    SawCeilingActor *actor = node;
    StageSawBossSawBossFigure *fig = actor->figure;
    f32 speed;

    if (actor->difficulty != 0U) {
        u32 elapsed = (u32)actor->timer;

        speed = (f32)(((f64)(elapsed * elapsed) * 4.9) / 900.0);
    } else {
        speed = 3.0f;
    }

    fig->pos.x += speed * ((f32)sins(actor->drop_angle) / SAW_TRIG_SCALE);
    fig->pos.y += speed * ((f32)coss(actor->drop_angle) / SAW_TRIG_SCALE);
    actor->timer++;

    if (!((f32)actor->config->target_y < fig->pos.y)) {
        fig->pos.x = (f32)actor->config->target_x;
        fig->pos.y = (f32)actor->config->target_y;
        actor->timer = 0U;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageSawBoss_Leaf_0019(void *node) {
    SawCeilingActor *actor = node;

    actor->timer++;
    if (actor->timer >= SAW_PAUSE_FRAMES) {
        actor->timer = 0U;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageSawBoss_Leaf_0020(void *node) {
    SawCeilingActor *actor = node;

    actor->timer++;
    if (actor->timer >= SAW_PAUSE_FRAMES) {
        actor->timer = 0U;
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 1);
    }
}

void StageSawBoss_Step_0021(void *node) {
    SawCeilingActor *actor = node;

    if (actor->hitbox != NULL) {
        Flags_SetHighBit16(actor->hitbox);
    }
    if (Archive_Step_0220(actor->sfx_handle) != 0) {
        Archive_Step_0211(actor->sfx_handle);
        actor->sfx_handle = 0;
    }
    actor->prev_destroy_fn(actor);
}

s32 StageSawBoss_Leaf_0022(void *node) {
    SawCeilingActor *actor = node;
    SawCeilingHitbox *hb;
    u16 attr_bits;

    hb = GfxVfx_Step_0012(actor->figure, 1, 0);
    if (hb == NULL) {
        return 0;
    }

    actor->hitbox = hb;
    hb->mode = 1U;
    attr_bits = (u16)(hb->flags_0a & 0xFFFCU);
    attr_bits = (u16)(attr_bits | 0x0003U);
    attr_bits = (u16)(attr_bits & 0xF9FFU);
    hb->flags_0a = (u16)(attr_bits | 0x0400U);

    hb->hit_type = SAW_HIT_TYPE_BLADE;
    hb->offset.x = 0.0f;
    hb->damage = (s16)((actor->difficulty * 400) + 400);
    hb->offset.y = 0.0f;
    hb->offset.z = 0.0f;
    hb->radius = 15.0f;
    hb->height = 200.0f;
    hb->rot_x = 0;
    hb->rot_y = 0;
    hb->rot_z = 0;
    return 1;
}

s16 StageSawBoss_Math_0023(void *node, s32 unused_a, s32 unused_b, s32 unused_c) {
    SawCeilingActor *actor = node;
    SawCeilingHitbox *hb = actor->hitbox;
    StageSawBossSawBossFigure *fig = actor->figure;
    void *player_raw = NULL;
    StageSawBossSawBossFigure *player_fig;
    s16 angle;

    (void)unused_a;
    (void)unused_b;
    (void)unused_c;

    memcpy(&player_raw, &gWorkMem_0460, sizeof(gWorkMem_0460) < sizeof(player_raw) ? sizeof(gWorkMem_0460) : sizeof(player_raw));
    player_fig = player_raw;

    hb->flags_00 = (u16)(hb->flags_00 | SAW_HITBOX_ACTIVE_MASK);
    angle = CoreObj_Math_0112(player_fig->pos.x - fig->pos.x,
                              (player_fig->pos.y + 10.0f) - fig->pos.y);
    hb->rot_z = (s16)(-angle);
    return hb->rot_z;
}

s32 StageSawBoss_Leaf_0024(void *node) {
    SawCeilingActor *actor = node;

    actor->hitbox->flags_00 = (u16)(actor->hitbox->flags_00 & SAW_HITBOX_CLEAR_MASK);
    return 0;
}

void *StageSawBoss_Leaf_0025(void *node) {
    SawStepActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);
    SawStateSlot *slot = &actor->state_stack[depth];

    actor->state_depth = depth;
    slot->step_count++;
    StageSawBoss_DispatchBossStep(actor, slot->state_id);
    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void *StageSawBoss_Math_0026(void *node) {
    SawStepActor *actor = node;
    void *dlist = NULL;
    u32 seg_addr = CVL_SEG06_OFF_0198C8;
    s32 asset_bank = 0;
    StageSawBossSawBossFigure *fig;
    StageSawBossSawBossFigure *child;
    SawStateSlot *slot;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->figure = fig;
    if (fig == NULL) {
        actor->destroy_fn(actor);
        return NULL;
    }

    fig->pos.x = (f32)sBossStepStartPos.x;
    fig->pos.y = (f32)sBossStepStartPos.y;
    fig->pos.z = (f32)sBossStepStartPos.z;
    fig->rot.z = 0;
    fig->rot.y = 0;
    fig->rot.x = 0;

    memcpy(&dlist, &seg_addr, sizeof(seg_addr));
    memcpy(&asset_bank, &gWorkMem_0473, sizeof(asset_bank));
    fig->collision_mesh = WorldGen_Step_0104(dlist, asset_bank, 8);

    child = CoreObj_Math_0132(1, fig);
    if (child == NULL) {
        actor->destroy_fn(actor);
        return NULL;
    }

    child->flags |= SAW_FLAG_ACTIVE;
    child->flags |= SAW_FLAG_VISIBLE;
    child->dlist = dlist;
    child->asset_bank = gGameState.state_field_2B14;
    memcpy(&child->color_18, &gGameState.state_field_2B0C, sizeof(child->color_18));
    memcpy(&child->color_24, &gGameState.state_field_007C, sizeof(child->color_24));

    actor->step_state_16 = 0;
    actor->step_state_14 = 0;
    if (StageSawBoss_Leaf_0038(actor) == 0) {
        actor->destroy_fn(actor);
        return NULL;
    }

    StageSawBoss_Leaf_0039(actor);
    ActorCore_Leaf_0029(fig, 0x1E, 20.0f);
    StageSawBoss_Math_0041(actor);

    CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 1);
    slot = &actor->state_stack[actor->state_depth];
    slot->step_count++;
    return StageSawBoss_DispatchBossStep(actor, slot->state_id);
}
