/*
 * Stage crystal puzzle entities: orbiting ring crystals, destructible turret crystals,
 * predictive projectile firing, shatter shard particles, and central seal unlock checks.
 */

#include <string.h>
#include "game_api.h"
#include "stages/stage_crystal_puzzle_alpha.h"

/* Overlay-local render slot handles populated by the crystal puzzle stage setup */
static void *sCrystalRenderSlot[2] = { NULL, NULL };

/* Display-list offsets for primary and secondary crystal geometry */
static const u32 kCrystalDisplayLists[2] = {
    0x0600DBE8U,
    0x0600EA18U,
};

/* World anchor positions for the 18 orbiting ring crystals (3 rings of 6) */
static const Vec3f kCrystalAnchorPositions[18] = {
    { 710.0f, 230.0f, 460.0f },
    { 768.0f, 230.0f, 426.0f },
    { 769.0f, 230.0f, 355.0f },
    { 710.0f, 230.0f, 320.0f },
    { 652.0f, 230.0f, 355.0f },
    { 653.0f, 230.0f, 426.0f },
    { 922.0f, 290.0f, 375.0f },
    { 921.0f, 290.0f, 306.0f },
    { 980.0f, 290.0f, 270.0f },
    { 1039.0f, 290.0f, 306.0f },
    { 1038.0f, 290.0f, 375.0f },
    { 980.0f, 290.0f, 410.0f },
    { 477.0f, 600.0f, -279.0f },
    { 482.0f, 600.0f, -207.0f },
    { 417.0f, 600.0f, -167.0f },
    { 354.0f, 600.0f, -202.0f },
    { 357.0f, 600.0f, -277.0f },
    { 417.0f, 600.0f, -315.0f },
};

/* Stage flag IDs that must all be set to unlock the central seal crystal */
static const u16 kCrystalUnlockFlags[6] = {
    0x01AFU, 0x01B0U, 0x01B1U, 0x01B2U, 0x01B3U, 0x01B4U,
};

void StageCrystalPuzzle_Math_0026(void *node_ptr) {
    CrystalOrbitNode *node = node_ptr;
    CrystalSpawnParams *params = node->spawn_params;
    CrystalFigure *fig = node->figure;
    Vec3f check_pos;
    f64 center_x;
    f64 center_z;
    u32 mode_flags;
    u16 angle_step;
    u16 cur_angle;
    u16 next_angle;
    u16 bob_angle;
    f32 bob_sin;
    f32 base_y;

    WorldGen_Leaf_0159(fig, &node->motion_ctx);
    memcpy(&fig->prim_color, &gGameState.state_field_2B0C, sizeof(fig->prim_color));
    fig->prim_color.a = 0xC0U;
    memcpy(&fig->env_color, &gGameState.state_field_007C, sizeof(fig->env_color));
    node->orbit_tick = (u16)(node->orbit_tick + 1U);
    StageCrystalPuzzle_Step_0064(fig);

    mode_flags = gWorkMem_0432;
    if ((mode_flags & 0x10U) != 0U) {
        return;
    }
    angle_step = ((mode_flags & 0x40U) != 0U) ? 0xC0U : 0x80U;

    switch (params->crystal_id) {
        case 0U:
        case 1U:
        case 2U:
        case 3U:
        case 4U:
        case 5U:
            check_pos.x = 710.5f;
            check_pos.y = 240.0f;
            check_pos.z = 390.0f;
            center_x = 710.5;
            center_z = 390.0;
            break;
        case 6U:
        case 7U:
        case 8U:
        case 9U:
        case 10U:
        case 11U:
            check_pos.x = 980.0f;
            check_pos.y = 290.0f;
            check_pos.z = 340.0f;
            center_x = 980.0;
            center_z = 340.0;
            break;
        case 12U:
        case 13U:
        case 14U:
        case 15U:
        case 16U:
        case 17U:
            check_pos.x = 418.0f;
            check_pos.y = 590.0f;
            check_pos.z = -241.0f;
            center_x = 418.0;
            center_z = -241.0;
            break;
        default:
            return;
    }

    if (WorldGen_Step_0034(node, &check_pos) != 0) {
        node->destroy_cb(node);
    }

    cur_angle = (u16)CoreObj_Math_0111(
        (f32)(-((f64)fig->pos.z - center_z)),
        (f32)((f64)fig->pos.x - center_x));
    next_angle = (u16)(cur_angle + angle_step);
    fig->pos.x = (f32)(((f64)((f32)coss(next_angle) / 32768.0f) * 80.0) + center_x);
    fig->pos.z = (f32)(((f64)((f32)sins(next_angle) / 32768.0f) * -80.0) + center_z);

    bob_angle = (u16)(u32)((f32)node->orbit_tick * (9600.0f / kFloatConst_0276));
    bob_sin = (f32)sins(bob_angle) / 32768.0f;
    base_y = kCrystalAnchorPositions[params->crystal_id].y;
    fig->pos.y = (f32)((f64)(base_y + (((bob_sin * 2.0f) * 15.0f) - 15.0f)) + 10.0);
}

s32 StageCrystalPuzzle_Step_0027(void *node_ptr, void *ctx_ptr) {
    CrystalOrbitNode *node = node_ptr;
    return WorldGen_Leaf_0157(node->figure, ctx_ptr, &node->motion_ctx);
}

s32 StageCrystalPuzzle_Step_0028(void *node_ptr) {
    CrystalCallbackNode *node = node_ptr;
    WorldGen_Leaf_0125(node);
    return node->step_cb(node);
}

void *StageCrystalPuzzle_Leaf_0029(void *node_ptr) {
    CrystalEntityNode *node = node_ptr;
    CrystalStateSlot *slot;
    void *result = NULL;

    node->state_depth = (s16)(node->state_depth + 1);
    slot = &node->state_stack[node->state_depth];
    slot->timer = (u8)(slot->timer + 1U);
    switch (slot->state_id) {
        case 0U:
            StageCrystalPuzzle_Leaf_0030(node);
            break;
        case 1U:
            StageCrystalPuzzle_Math_0031(node);
            break;
        case 2U:
            result = StageCrystalPuzzle_Step_0032(node);
            break;
        case 3U:
            StageCrystalPuzzle_Math_0035(node);
            break;
        default:
            break;
    }
    node->state_depth = (s16)(node->state_depth - 1);
    return result;
}

void StageCrystalPuzzle_Leaf_0030(void *node_ptr) {
    CrystalEntityNode *node = node_ptr;

    if (CoreObj_Step_0067(node, 0, 0x28U, 0) == NULL) {
        node->destroy_cb(node);
        return;
    }
    node->flags |= 0x1000U;
    CoreObj_Leaf_0039(&node->state_stack[0], &node->state_depth);
}

void StageCrystalPuzzle_Math_0031(void *node_ptr) {
    CrystalEntityNode *node = node_ptr;
    CrystalWorkData *work = node->work_data;
    CrystalSpawnParams *params = node->spawn_params;
    CrystalCollider *collider;
    s16 slot_idx;

    if (params->crystal_id == 0U && (gGameState.state_field_2858 & 0x40) == 0) {
        node->destroy_cb(node);
        return;
    }

    for (slot_idx = 0; slot_idx < 2; slot_idx++) {
        CrystalFigure *fig;
        u32 dl_offset = kCrystalDisplayLists[slot_idx];

        if (slot_idx == 0) {
            fig = CoreObj_Math_0131(0x201, sCrystalRenderSlot[0]);
        } else {
            fig = CoreObj_Math_0131(0x210, sCrystalRenderSlot[1]);
        }

        fig->segment_base = gGameState.state_field_2B14;
        fig->display_list = dl_offset;
        if (slot_idx == 0) {
            void *dl_handle = NULL;
            void *col_handle;

            node->figures[0] = fig;
            memcpy(&dl_handle, &dl_offset, sizeof(dl_offset));
            col_handle = WorldGen_Step_0104(dl_handle, fig->segment_base, 8);
            fig->collision_data = col_handle;
            node->collision_handle = col_handle;
        } else {
            node->figures[slot_idx] = fig;
        }

        fig->flags |= 0x0D00U;
        memcpy(&fig->prim_color, &gGameState.state_field_2B0C, sizeof(fig->prim_color));
        fig->fog_color = -1;
        memcpy(&fig->env_color, &gGameState.state_field_007C, sizeof(fig->env_color));
        WorldGen_Leaf_0036(node, fig);
    }

    collider = GfxVfx_Step_0012(node->figures[0], 1, 0x0A00);
    if (collider != NULL) {
        work->collider = collider;
        collider->attr_flags = (u16)((collider->attr_flags & 0xF9FFU) | 0x0200U);
        collider->attr_flags = (u16)((collider->attr_flags & 0xFFFCU) | 0x0003U);
        collider->team_id = 1;
        collider->hp = 1000;
        collider->offset.x = 0.0f;
        collider->offset.y = 0.0f;
        collider->offset.z = 0.0f;
        collider->radius = 50.0f;
        collider->height = 250.0f;
    }

    work->prev_destroy_cb = node->destroy_cb;
    node->destroy_cb = StageCrystalPuzzle_Leaf_0036;
    work->collider->flags &= (u16)~0x0800U;
    work->random_seed = (s16)CoreObj_Leaf_0102(0x7FFF);
    work->hit_cooldown = 0;
    WorldGen_Leaf_0039(node);
    GfxVfx_Step_0068(node, 0U);
    CoreObj_Leaf_0039(&node->state_stack[0], &node->state_depth);
}

void *StageCrystalPuzzle_Step_0032(void *node_ptr) {
    CrystalEntityNode *node = node_ptr;
    CrystalWorkData *work = node->work_data;
    CrystalFigure *fig = node->figures[0];
    CrystalCollider *collider = work->collider;
    void *player_fig = NULL;
    CrystalStateSlot *slot;

    if (WorldGen_Step_0034(node, &fig->pos) != 0) {
        node->destroy_cb(node);
        return NULL;
    }

    memcpy(&player_fig, &gWorkMem_0460, sizeof(gWorkMem_0460));
    if (StageCrystalPuzzle_Leaf_0038(player_fig, fig, 120.0f) != 0) {
        GfxVfx_Step_0068(node, 1U);
        work->collider->flags |= 0x0800U;
    } else {
        GfxVfx_Step_0068(node, 0U);
        work->collider->flags &= (u16)~0x0800U;
    }

    if (work->projectile != NULL && work->projectile->flags == 1U) {
        work->projectile = NULL;
    }

    if (work->hit_cooldown > 0) {
        work->hit_cooldown--;
    } else if (collider->hit_flag != 0U) {
        work->hit_cooldown = 0;
        collider->hp = (s16)(collider->hp - collider->last_damage);
        GfxVfx_Step_0051(collider);
        if (collider->hp <= 0) {
            if (work->projectile != NULL) {
                work->projectile->status_flags |= CVL_FLAG_HIGH_BIT32;
            }
            Archive_Math_0176(0x0228U, &fig->pos);
            CoreObj_Leaf_0039(&node->state_stack[0], &node->state_depth);
            return NULL;
        }
    }

    node->state_depth = (s16)(node->state_depth + 1);
    slot = &node->state_stack[node->state_depth];
    slot->timer = (u8)(slot->timer + 1U);
    switch (slot->state_id) {
        case 0U:
            StageCrystalPuzzle_Step_0033(node);
            break;
        case 1U:
            StageCrystalPuzzle_Math_0034(node);
            break;
        default:
            break;
    }
    node->state_depth = (s16)(node->state_depth - 1);
    return NULL;
}

s32 StageCrystalPuzzle_Step_0033(void *node_ptr) {
    CrystalEntityNode *node = node_ptr;
    CrystalFigure *fig = node->figures[0];
    void *player_fig = NULL;

    if (fig->prim_color.g < 0xA0U) {
        fig->prim_color.g = (u8)(fig->prim_color.g + 1U);
        fig->prim_color.r = (u8)(fig->prim_color.r - 5U);
        fig->prim_color.b = (u8)(fig->prim_color.b + 8U);
    } else {
        node->frame_counter++;
    }

    memcpy(&player_fig, &gWorkMem_0460, sizeof(gWorkMem_0460));
    if (StageCrystalPuzzle_Leaf_0038(player_fig, fig, 120.0f) != 0 &&
        StageCrystalPuzzle_Leaf_0063(node, fig) != 0) {
        u32 fire_interval = ((gWorkMem_0432 & 0x40U) != 0U) ? 0x14U : 0x3CU;

        if ((node->frame_counter % fire_interval) == 0U) {
            node->frame_counter++;
            CoreObj_Leaf_0039(&node->state_stack[0], &node->state_depth);
        }
    }
    return 0;
}

void StageCrystalPuzzle_Math_0034(void *node_ptr) {
    CrystalEntityNode *node = node_ptr;
    CrystalFigure *fig = node->figures[0];
    CrystalWorkData *work = node->work_data;

    if (fig->prim_color.g >= 0x91U) {
        fig->prim_color.g = (u8)(fig->prim_color.g - 1U);
        fig->prim_color.r = (u8)(fig->prim_color.r + 5U);
        fig->prim_color.b = (u8)(fig->prim_color.b - 8U);
        return;
    }

    if (work->collider->hp > 0) {
        Vec3f aim_dir;
        Vec3f spawn_pos;
        void *owner_actor = NULL;
        s32 proj_handle;
        CrystalProjectileNode *proj = NULL;

        StageCrystalPuzzle_Leaf_0037(fig, &aim_dir);
        spawn_pos.x = fig->pos.x;
        spawn_pos.y = (f32)((f64)fig->pos.y + 30.0);
        spawn_pos.z = fig->pos.z;

        memcpy(&owner_actor, &gWorkMem_0456, sizeof(gWorkMem_0456));
        proj_handle = ActorCore_Leaf_0089(owner_actor, &spawn_pos, &aim_dir);
        memcpy(&proj, &proj_handle, sizeof(proj_handle));
        work->projectile = proj;
        if (proj != NULL) {
            proj->work->speed = (f32)GfxVfx_Leaf_0060(5.0f);
            proj->status_flags |= 0x20U;
        }
        CoreObj_Leaf_0044(&node->state_stack[0], &node->state_depth, 0);
    }
}

void StageCrystalPuzzle_Math_0035(void *node_ptr) {
    CrystalEntityNode *node = node_ptr;
    CrystalFigure *fig;
    Vec3f drop_pos;
    s32 color_word = 0;
    s16 slot_idx;

    node->frame_counter++;
    for (slot_idx = 0; slot_idx < 2; slot_idx++) {
        node->figures[slot_idx]->type_id |= CVL_FLAG_HIGH_BIT16;
    }

    fig = node->figures[0];
    memcpy(&color_word, &fig->prim_color, sizeof(color_word));
    StageCrystalPuzzle_Leaf_0060(fig, color_word, 10.0f);

    drop_pos.x = fig->pos.x;
    drop_pos.y = (f32)((f64)fig->pos.y + 1.0);
    drop_pos.z = fig->pos.z;

    if ((gWorkMem_0432 & 0x40U) == 0U && CoreObj_Leaf_0102(2) == 0) {
        WorldMech_Math_0103(node, &drop_pos, 2U, 0x4001U, 0);
    } else if (CoreObj_Leaf_0102(5) == 0) {
        WorldMech_Math_0103(node, &drop_pos, 3U, 0x4001U, 0);
    }
    node->destroy_cb(node);
}

void StageCrystalPuzzle_Leaf_0036(void *node_ptr) {
    CrystalEntityNode *node = node_ptr;
    CrystalWorkData *work = node->work_data;

    GfxVfx_Step_0087(node);
    Flags_SetHighBit16(work->collider);
    work->prev_destroy_cb(node);
}

s32 StageCrystalPuzzle_Leaf_0037(void *fig_ptr, void *out_dir_ptr) {
    CrystalFigure *fig = fig_ptr;
    Vec3f *out_dir = out_dir_ptr;
    CrystalPlayerState *player_state = gWorkMem_0462;
    CrystalFigure *player_fig = NULL;
    f32 move_scale = player_state->move_scale;
    f32 vel_x = player_state->vel_x;
    f32 vel_z = player_state->vel_z;
    f32 speed_xz;
    f32 target_x;
    f32 target_y;
    f32 target_z;
    f64 move_scale_d;
    f64 speed_d;
    f32 cos_yaw;
    f32 sin_yaw;

    speed_xz = __osSdkHelper_118((vel_x * vel_x) + (vel_z * vel_z));
    memcpy(&player_fig, &gWorkMem_0460, sizeof(gWorkMem_0460));

    target_x = player_fig->pos.x;
    target_y = (f32)((f64)player_fig->pos.y + 5.0);
    target_z = player_fig->pos.z;

    move_scale_d = (f64)move_scale;
    speed_d = (f64)speed_xz;

    cos_yaw = (f32)coss((u16)player_fig->rot.y) / 32768.0f;
    target_x = (f32)((f64)target_x + (((10.0 * (f64)cos_yaw) * speed_d) / move_scale_d));

    sin_yaw = (f32)sins((u16)player_fig->rot.y) / 32768.0f;
    target_z = (f32)((f64)target_z - (((10.0 * (f64)sin_yaw) * speed_d) / move_scale_d));

    out_dir->x = target_x - fig->pos.x;
    out_dir->y = (f32)((f64)target_y - ((f64)fig->pos.y + 30.0));
    out_dir->z = target_z - fig->pos.z;
    return 0;
}

s32 StageCrystalPuzzle_Leaf_0038(void *fig_a_ptr, void *fig_b_ptr, f32 max_dist) {
    CrystalFigure *fig_a = fig_a_ptr;
    CrystalFigure *fig_b = fig_b_ptr;
    f32 delta_x = fig_b->pos.x - fig_a->pos.x;
    f32 delta_z;

    if ((f64)delta_x < 0.0) {
        delta_x = -delta_x;
    }
    if (max_dist < delta_x) {
        return 0;
    }

    delta_z = fig_b->pos.z - fig_a->pos.z;
    if ((f64)delta_z < 0.0) {
        delta_z = -delta_z;
    }
    if (max_dist < delta_z) {
        return 0;
    }
    return 1;
}

void *StageCrystalPuzzle_Leaf_0039(void *node_ptr) {
    CrystalShardNode *node = node_ptr;
    CrystalStateSlot *slot;

    node->state_depth = (s16)(node->state_depth + 1);
    slot = &node->state_stack[node->state_depth];
    slot->timer = (u8)(slot->timer + 1U);
    switch (slot->state_id) {
        case 0U:
            StageCrystalPuzzle_Leaf_0040(node);
            break;
        case 1U:
            StageCrystalPuzzle_Leaf_0041(node);
            break;
        default:
            break;
    }
    node->state_depth = (s16)(node->state_depth - 1);
    return NULL;
}

void StageCrystalPuzzle_Leaf_0040(void *node_ptr) {
    CrystalShardNode *node = node_ptr;
    CrystalFigure *primary;
    CrystalFigure *secondary;
    u32 rand_val;
    f64 launch_scale;

    primary = CoreObj_Math_0131(0x210, gWorkMem_0319[0]);
    node->figures[0] = primary;
    if (primary == NULL) {
        node->destroy_cb(node);
        return;
    }

    primary->display_list = CVL_SEG06_OFF_00DE40;
    primary->flags |= 0x0D00U;
    primary->segment_base = (s32)gWorkMem_0473;
    memcpy(&primary->prim_color, &node->shard.tint_rgba, sizeof(primary->prim_color));
    primary->pos = node->shard.init_pos;
    primary->rot.x = node->shard.init_rot_x;
    primary->rot.y = node->shard.init_rot_y;
    primary->rot.z = 0;
    primary->scale.x = node->shard.init_scale_x;
    primary->scale.y = node->shard.init_scale_y;

    rand_val = (u32)CoreObj_Leaf_0102(10000);
    launch_scale = (((f64)(f32)rand_val * 0.0001) * 0.5) + 1.0;
    node->shard.vel_y = (f32)(launch_scale * (49.0 / (f64)kFloatConst_0276));

    secondary = CoreObj_Math_0131(0x210, sCrystalRenderSlot[1]);
    secondary->display_list = CVL_SEG06_OFF_00EB88;
    secondary->flags |= 0x0D00U;
    secondary->segment_base = (s32)gWorkMem_0473;
    node->figures[1] = secondary;
    secondary->fog_color = -1;
    secondary->pos = node->shard.init_pos;
    secondary->rot.x = node->shard.init_rot_x;
    secondary->rot.y = node->shard.init_rot_y;
    secondary->rot.z = 0;
    secondary->scale.x = node->shard.init_scale_x;
    secondary->scale.y = node->shard.init_scale_y;

    CoreObj_Leaf_0039(&node->state_stack[0], &node->state_depth);
}

void StageCrystalPuzzle_Leaf_0041(void *node_ptr) {
    CrystalShardNode *node = node_ptr;
    CrystalFigure *primary = node->figures[0];
    CrystalFigure *secondary = node->figures[1];
    u32 rand_x;
    u32 rand_z;
    f64 frame_rate;
    s16 spin_delta;

    node->frame_counter++;
    if (primary->prim_color.a >= 0x11U) {
        primary->prim_color.a = (u8)(primary->prim_color.a - 0x10U);
    }

    rand_x = (u32)CoreObj_Leaf_0102(10000);
    node->shard.vel_x = (f32)((f64)node->shard.vel_x *
        ((((f64)(f32)rand_x * 0.0001) * 0.05) + 0.93));

    frame_rate = (f64)kFloatConst_0276;
    node->shard.vel_y = (f32)((f64)node->shard.vel_y -
        ((49.0 / frame_rate) / (frame_rate * 0.5)));

    rand_z = (u32)CoreObj_Leaf_0102(10000);
    node->shard.vel_z = (f32)((f64)node->shard.vel_z *
        ((((f64)(f32)rand_z * 0.0001) * 0.05) + 0.93));

    primary->pos.x -= node->shard.vel_x;
    primary->pos.y += node->shard.vel_y;
    primary->pos.z -= node->shard.vel_z;

    primary->scale.x = (f32)((f64)primary->scale.x * 0.98);
    primary->scale.y = (f32)((f64)primary->scale.y * 0.98);
    primary->scale.z = (f32)((f64)primary->scale.z * 0.98);

    spin_delta = (s16)(node->frame_counter << 11);
    primary->rot.x = (s16)(primary->rot.x + spin_delta);
    primary->rot.y = (s16)(primary->rot.y + spin_delta);

    secondary->pos = primary->pos;
    secondary->rot.x = primary->rot.x;
    secondary->rot.y = primary->rot.y;
    secondary->scale = primary->scale;

    if (node->shard.max_lifetime < (f32)node->frame_counter) {
        node->destroy_cb(node);
    }
}

void *StageCrystalPuzzle_Leaf_0042(void *node_ptr) {
    CrystalEntityNode *node = node_ptr;
    CrystalStateSlot *slot;

    node->state_depth = (s16)(node->state_depth + 1);
    slot = &node->state_stack[node->state_depth];
    slot->timer = (u8)(slot->timer + 1U);
    switch (slot->state_id) {
        case 0U:
            StageCrystalPuzzle_Leaf_0043(node);
            break;
        case 1U:
            StageCrystalPuzzle_Math_0044(node);
            break;
        case 2U:
            StageCrystalPuzzle_Leaf_0045(node);
            break;
        case 3U:
            StageCrystalPuzzle_Math_0046(node);
            break;
        case 4U:
            StageCrystalPuzzle_Step_0051(node);
            break;
        default:
            break;
    }
    node->state_depth = (s16)(node->state_depth - 1);
    return NULL;
}

void StageCrystalPuzzle_Leaf_0043(void *node_ptr) {
    CrystalEntityNode *node = node_ptr;

    if (CoreObj_Step_0067(node, 0, 0x10U, 0) == NULL) {
        node->destroy_cb(node);
        return;
    }
    node->flags |= 0x1000U;
    CoreObj_Leaf_0039(&node->state_stack[0], &node->state_depth);
}

void StageCrystalPuzzle_Math_0044(void *node_ptr) {
    CrystalEntityNode *node = node_ptr;
    CrystalWorkData *work = node->work_data;
    CrystalFigure *fig;
    CrystalCollider *collider;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x01AE) != 0) {
        node->destroy_cb(node);
        return;
    }

    fig = CoreObj_Math_0131(0x10, sCrystalRenderSlot[0]);
    node->figures[0] = fig;
    WorldGen_Leaf_0036(node, fig);

    fig->display_list = CVL_SEG06_OFF_00DD60;
    fig->flags |= 0x0D40U;
    fig->prim_color.r = 0xE0U;
    fig->prim_color.g = 0xB0U;
    fig->prim_color.b = 0xF0U;
    fig->prim_color.a = 0xFFU;
    fig->type_id |= CVL_FLAG_HIGH_BIT16;
    fig->segment_base = (s32)gWorkMem_0473;

    collider = GfxVfx_Step_0012(fig, 1, 0x0200);
    if (collider != NULL) {
        work->collider = collider;
        collider->attr_flags = (u16)((collider->attr_flags & 0xF9FFU) | 0x0400U);
        collider->mode_byte = 1U;
        collider->team_id = 1;
        collider->hp = 100;
        collider->offset.y = -125.0f;
        collider->radius = 30.0f;
        collider->height = 250.0f;
    }

    work->random_seed = (s16)CoreObj_Leaf_0102(0x7FFF);
    work->prev_destroy_cb = node->destroy_cb;
    node->destroy_cb = StageCrystalPuzzle_Leaf_0052;
    GfxVfx_Step_0068(node, 0U);
    WorldGen_Leaf_0039(node);
    CoreObj_Leaf_0039(&node->state_stack[0], &node->state_depth);
}

void StageCrystalPuzzle_Leaf_0045(void *node_ptr) {
    CrystalEntityNode *node = node_ptr;
    CrystalFigure *fig = node->figures[0];
    s16 cleared_count = 0;
    s16 idx;

    for (idx = 0; idx < 6; idx++) {
        u16 flag_id = kCrystalUnlockFlags[idx];
        s32 is_set = 0;

        if (flag_id != 0U) {
            is_set = CoreObj_Leaf_0106(gWorkMem_0431, (s32)flag_id);
        }
        if (is_set != 0) {
            cleared_count = (s16)(cleared_count + 1);
        }
    }

    if (cleared_count == 6) {
        fig->type_id &= (u16)~CVL_FLAG_HIGH_BIT16;
        CoreObj_Leaf_0039(&node->state_stack[0], &node->state_depth);
    }
}
