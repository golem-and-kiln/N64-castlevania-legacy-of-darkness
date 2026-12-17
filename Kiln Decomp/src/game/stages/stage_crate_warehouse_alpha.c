/* Crate warehouse stage objects, water ripples, and Serpent boss camera controller. */

#include "game_api.h"
#include "stages/stage_crate_warehouse_alpha.h"

static const s32 sCrateTypeFlags[5] = {
    0x00000001, 0x00000002, 0x00000004, 0x00000008, 0x00000010,
};

static const u32 sCrateModelSegOffsets[7] = {
    0x06017850U, 0x06017850U, 0x06019AB0U, 0x06019AB0U,
    0x06019AB0U, 0x06019AB0U, 0x06019AB0U,
};

static const f32 sCameraHeights[4] = { 14.0f, 24.0f, 55.0f, 24.0f };
static const f32 sCameraDists[4] = { 48.0f, 76.0f, 130.0f, 76.0f };

static s32 sCameraModeIndex = 1;
static f32 sCameraHeight = 24.0f;
static f32 sCameraDist = 107.0f;

static s32 StageCrateWarehouse_ReadStateWord(const u8 *bytes) {
    s32 val = 0;

    memcpy(&val, bytes, sizeof(val));
    return val;
}

static void StageCrateWarehouse_DispatchPhase2(CvlCrateNode *node, u8 func_idx) {
    switch (func_idx) {
    case RIPPLE_PHASE_ALLOC:
        StageCrateWarehouse_Leaf_0044(node);
        break;
    case RIPPLE_PHASE_SETUP:
        StageCrateWarehouse_Step_0045(node);
        break;
    case RIPPLE_PHASE_BOB:
        StageCrateWarehouse_Math_0046(node);
        break;
    default:
        break;
    }
}

void *StageCrateWarehouse_Leaf_0027(void *sprite) {
    Vec3f vel;

    vel.x = 0.0f;
    vel.y = 0.0799999982f;
    vel.z = 0.0f;
    UiSprite_Math_0138(sprite, &vel, 0x4000);
    return NULL;
}

void *StageCrateWarehouse_Leaf_0028(void *sprite) {
    Vec3f vel;

    vel.x = 0.0f;
    vel.y = 0.0399999991f;
    vel.z = 0.0f;
    UiSprite_Math_0138(sprite, &vel, 0x4000);
    return NULL;
}

void *StageCrateWarehouse_Math_0029(void *parent, void *pos_ptr) {
    Vec3f *pos = pos_ptr;
    CvlCrateChildObj *child = ObjectNode_CreateChild(parent, 0x224);

    if (child == NULL) {
        return NULL;
    }

    child->pos_x = (s16)pos->x;
    child->pos_y = (s16)pos->y;
    child->active = 1;
    child->pos_z = (s16)pos->z;
    return child;
}

void *StageCrateWarehouse_Leaf_0030(void *arg) {
    CvlCrateNode *node = arg;
    s16 depth = (s16)(node->state_depth + 1);
    CvlCrateStateSlot *slot = &node->state_slots[depth];

    node->state_depth = depth;
    slot->counter++;
    switch (slot->func_idx) {
    case CRATE_PHASE_INIT:
        StageCrateWarehouse_Step_0031(node);
        break;
    case CRATE_PHASE_UPDATE:
        StageCrateWarehouse_Math_0032(node);
        break;
    default:
        break;
    }
    node->state_depth = (s16)(node->state_depth - 1);
    return NULL;
}

void StageCrateWarehouse_Step_0031(void *arg) {
    CvlCrateNode *node = arg;
    CvlCrateSpawnParams *spawn = node->spawn_params;
    CvlCrateWork *work = CoreObj_Step_0067(node, 0, 0x30, 0);
    const s32 *flag_ptr;
    CvlCrateFigure *fig;
    u32 seg_off = CVL_SEG06_OFF_01AA68;
    void *seg_ptr = NULL;

    if (work == NULL) {
        node->callback(node);
        return;
    }

    flag_ptr = &sCrateTypeFlags[spawn->type_index];
    work->table.flag_entry = flag_ptr;
    if (WorldGen_Leaf_0134(*flag_ptr) != 0) {
        node->callback(node);
        return;
    }

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    node->figure = fig;
    if (fig == NULL) {
        node->callback(node);
        return;
    }

    memcpy(&seg_ptr, &seg_off, sizeof(seg_off) < sizeof(seg_ptr) ? sizeof(seg_off) : sizeof(seg_ptr));
    fig->flags |= 0x800;
    fig->flags |= 0x100;
    fig->model_offset = seg_ptr;
    fig->work_mem = (s32)gWorkMem_0473;
    fig->dlist_handle = WorldGen_Step_0104(seg_ptr, (s32)gWorkMem_0473, 1);
    fig->scene_flag_a = StageCrateWarehouse_ReadStateWord(&gGameState.state_field_2B0C);
    fig->scene_flag_b = StageCrateWarehouse_ReadStateWord(&gGameState.state_field_007C);
    WorldGen_Leaf_0036(node, fig);
    WorldGen_Step_0123(node);

    work->prev_callback = node->callback;
    node->callback = StageCrateWarehouse_Step_0042;
    node->flags |= 0x1000;
    node->col_work = WorldGen_Step_0103(fig->model_offset, fig->work_mem);
    node->flags |= 0x800;
    node->hit_cb = StageCrateWarehouse_Step_0041;
    WorldGen_Leaf_0039(node);
    CoreObj_Leaf_0039(&node->state_slots[0], &node->state_depth);
}

void *StageCrateWarehouse_Math_0032(void *arg) {
    CvlCrateNode *node = arg;
    CvlCrateWork *work = node->work_data;
    CvlCrateSpawnParams *spawn = node->spawn_params;
    CvlCrateFigure *fig = node->figure;
    s16 depth;
    CvlCrateStateSlot *slot;

    if (WorldGen_Step_0034(node, &fig->pos) != 0) {
        node->callback(node);
        return NULL;
    }

    fig->scene_flag_a = StageCrateWarehouse_ReadStateWord(&gGameState.state_field_2B0C);
    fig->scene_flag_b = StageCrateWarehouse_ReadStateWord(&gGameState.state_field_007C);
    WorldGen_Leaf_0159(fig, &work->col_bounds);

    depth = (s16)(node->state_depth + 1);
    slot = &node->state_slots[depth];
    node->state_depth = depth;
    slot->counter++;
    switch (slot->func_idx) {
    case CRATE_SUBSTATE_WAIT_FLAG:
        StageCrateWarehouse_Math_0033(node);
        break;
    case CRATE_SUBSTATE_SINK:
        StageCrateWarehouse_Leaf_0034(node);
        break;
    case CRATE_SUBSTATE_DOOR: {
        s32 node_bits = 0;

        memcpy(&node_bits, &node, sizeof(node_bits) < sizeof(node) ? sizeof(node_bits) : sizeof(node));
        WorldDoor_Leaf_0004(node_bits);
        break;
    }
    default:
        break;
    }
    node->state_depth = (s16)(node->state_depth - 1);

    fig->pos.y = spawn->pos_y + work->sink_offset;
    work->hit_flag = 0;
    return NULL;
}

void StageCrateWarehouse_Math_0033(void *arg) {
    CvlCrateNode *node = arg;
    CvlCrateWork *work = node->work_data;
    CvlCrateFigure *fig = node->figure;

    if (WorldGen_Leaf_0134(*work->table.flag_entry) != 0) {
        work->sink_speed = 24.0f;
        Archive_Math_0176(0x127, &fig->pos);
        CoreObj_Leaf_0039(&node->state_slots[0], &node->state_depth);
    }
}

void *StageCrateWarehouse_Leaf_0034(void *arg) {
    CvlCrateNode *node = arg;
    CvlCrateWork *work = node->work_data;
    CvlCrateFigure *fig = node->figure;

    work->sink_offset -= work->sink_speed;
    if (work->sink_offset < -60.0f) {
        fig->type_id |= 0x8000U;
        CoreObj_Leaf_0039(&node->state_slots[0], &node->state_depth);
    }

    if (work->sink_offset < -20.0f) {
        s16 depth = (s16)(node->state_depth + 1);
        CvlCrateStateSlot *slot = &node->state_slots[depth];

        node->state_depth = depth;
        slot->counter++;
        switch (slot->func_idx) {
        case CRATE_SINK_SLOW_DOWN:
            StageCrateWarehouse_Leaf_0035(node);
            break;
        case CRATE_SINK_SPLASH_RING:
            StageCrateWarehouse_Leaf_0036(node);
            break;
        case CRATE_SINK_SPLASH_DROP_0:
        case CRATE_SINK_SPLASH_DROP_1:
        case CRATE_SINK_SPLASH_DROP_2:
        case CRATE_SINK_SPLASH_DROP_3:
        case CRATE_SINK_SPLASH_DROP_4:
        case CRATE_SINK_SPLASH_DROP_5:
            StageCrateWarehouse_Leaf_0038(node);
            break;
        case CRATE_SINK_DONE:
            StageCrateWarehouse_Leaf_0040(node);
            break;
        default:
            break;
        }
        node->state_depth = (s16)(node->state_depth - 1);
    }
    return NULL;
}

void StageCrateWarehouse_Leaf_0035(void *arg) {
    CvlCrateNode *node = arg;
    CvlCrateWork *work = node->work_data;
    CvlCrateFigure *fig = node->figure;

    work->sink_speed = 0.200000003f;
    Archive_Math_0176(0x1A7, &fig->pos);
    CoreObj_Leaf_0039(&node->state_slots[0], &node->state_depth);
}

void StageCrateWarehouse_Leaf_0036(void *arg) {
    CvlCrateNode *node = arg;
    CvlCrateSpawnParams *spawn = node->spawn_params;
    Vec3f pos;
    void *sprite;

    pos.x = spawn->pos_x;
    pos.y = 0.0f;
    pos.z = spawn->pos_z;
    sprite = UiSprite_Step_0114(0, 0xE, 0xE, &pos, 0, 0x20800000U);
    if (sprite != NULL) {
        Vec3f vel;

        vel.x = 0.100000001f;
        vel.y = 0.100000001f;
        vel.z = 0.100000001f;
        UiSprite_Math_0138(sprite, &vel, 0x8000);
        UiSprite_Step_0152(sprite, StageCrateWarehouse_Leaf_0037);
    }
    CoreObj_Leaf_0039(&node->state_slots[0], &node->state_depth);
}

void *StageCrateWarehouse_Leaf_0037(void *sprite) {
    Vec3f vel;

    vel.x = 0.0399999991f;
    vel.y = 0.00400000019f;
    vel.z = 0.0399999991f;
    UiSprite_Math_0138(sprite, &vel, 0x4000);
    return NULL;
}

void StageCrateWarehouse_Leaf_0038(void *arg) {
    CvlCrateNode *node = arg;
    CvlCrateSpawnParams *spawn = node->spawn_params;
    s16 signs[2] = { 1, -1 };
    Vec3f pos;
    u16 rand_x;
    u16 rand_z;
    s16 sign_x;
    s16 sign_z;
    void *sprite;

    rand_x = (u16)CoreObj_Leaf_0102(0x1E);
    sign_x = signs[CoreObj_Leaf_0102(2)];
    pos.y = 0.0f;
    pos.x = (f32)((s32)sign_x * (s32)rand_x) + spawn->pos_x;

    rand_z = (u16)CoreObj_Leaf_0102(0x1E);
    sign_z = signs[CoreObj_Leaf_0102(2)];
    pos.z = (f32)((s32)sign_z * (s32)rand_z) + spawn->pos_z;

    sprite = UiSprite_Step_0114(0, 0x1F, 0x1F, &pos, 0, 0x20800000U);
    if (sprite != NULL) {
        Vec3f vel;
        u32 rx = (u32)CoreObj_Leaf_0102(0x2710);
        u32 ry;
        u32 rz;

        vel.x = (f32)((((f64)rx * 0.0001) * 0.4) + 0.4);
        ry = (u32)CoreObj_Leaf_0102(0x2710);
        vel.y = (f32)((((f64)ry * 0.0001) * 0.4) + 0.4);
        rz = (u32)CoreObj_Leaf_0102(0x2710);
        vel.z = (f32)((((f64)rz * 0.0001) * 0.4) + 0.4);
        UiSprite_Math_0138(sprite, &vel, 0x8000);
        UiSprite_Step_0152(sprite, StageCrateWarehouse_Leaf_0039);
    }
    CoreObj_Leaf_0039(&node->state_slots[0], &node->state_depth);
}

void *StageCrateWarehouse_Leaf_0039(void *sprite) {
    Vec3f vel;

    vel.x = 0.0f;
    vel.y = 0.0500000007f;
    vel.z = 0.0f;
    UiSprite_Math_0138(sprite, &vel, 0x4000);
    return NULL;
}

void StageCrateWarehouse_Leaf_0040(void *arg) {
    CvlCrateNode *node = arg;

    node->callback(node);
}

s32 StageCrateWarehouse_Step_0041(void *arg, void *other) {
    CvlCrateNode *node = arg;
    CvlCrateWork *work = node->work_data;
    CvlCrateFigure *fig = node->figure;
    void *target = &gWorkMem_0115;

    if (other == target) {
        work->hit_flag = 1;
    }
    WorldGen_Leaf_0157(fig, other, &work->col_bounds);
    return 0;
}

s32 StageCrateWarehouse_Step_0042(void *arg) {
    CvlCrateNode *node = arg;
    CvlCrateWork *work = node->work_data;

    WorldGen_Leaf_0125(node);
    node->hit_cb = NULL;
    node->flags &= ~0x800;
    work->prev_callback(node);
    return 0;
}

void *StageCrateWarehouse_Leaf_0043(void *arg) {
    CvlCrateNode *node = arg;
    s16 depth = (s16)(node->state_depth + 1);
    CvlCrateStateSlot *slot = &node->state_slots[depth];

    node->state_depth = depth;
    slot->counter++;
    StageCrateWarehouse_DispatchPhase2(node, slot->func_idx);
    node->state_depth = (s16)(node->state_depth - 1);
    return NULL;
}

void *StageCrateWarehouse_Leaf_0044(void *arg) {
    CvlCrateNode *node = arg;
    CvlCrateSpawnParams *spawn = node->spawn_params;
    CvlCrateWork *work = CoreObj_Step_0067(node, 0, 0x24, 0);
    CvlCrateStateSlot *slot;

    if (work == NULL) {
        node->callback(node);
        return NULL;
    }

    work->table.model_seg_entry = &sCrateModelSegOffsets[spawn->type_index];
    CoreObj_Leaf_0039(&node->state_slots[0], &node->state_depth);
    slot = &node->state_slots[node->state_depth];
    slot->counter++;
    StageCrateWarehouse_DispatchPhase2(node, slot->func_idx);
    return NULL;
}

void StageCrateWarehouse_Step_0045(void *arg) {
    CvlCrateNode *node = arg;
    CvlCrateWork *work = node->work_data;
    CvlCrateFigure *fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    u32 seg_off = *work->table.model_seg_entry;
    void *seg_ptr = NULL;

    node->figure = fig;
    if (fig == NULL) {
        node->callback(node);
        return;
    }

    memcpy(&seg_ptr, &seg_off, sizeof(seg_off) < sizeof(seg_ptr) ? sizeof(seg_off) : sizeof(seg_ptr));
    fig->work_mem = (s32)gWorkMem_0473;
    fig->flags |= 0x800;
    fig->flags |= 0x100;
    fig->model_offset = seg_ptr;
    fig->dlist_handle = WorldGen_Step_0104(seg_ptr, (s32)gWorkMem_0473, 8);
    fig->scene_flag_a = StageCrateWarehouse_ReadStateWord(&gGameState.state_field_2B0C);
    fig->scene_flag_b = StageCrateWarehouse_ReadStateWord(&gGameState.state_field_007C);
    WorldGen_Leaf_0036(node, fig);
    work->rand_variant = CoreObj_Leaf_0102(0);
    WorldGen_Leaf_0039(node);
    CoreObj_Leaf_0039(&node->state_slots[0], &node->state_depth);
}

void StageCrateWarehouse_Math_0046(void *arg) {
    CvlCrateNode *node = arg;
    CvlCrateSpawnParams *spawn = node->spawn_params;
    CvlCrateFigure *fig = node->figure;
    u16 angle;
    f32 offset;

    if (WorldGen_Step_0034(node, &fig->pos) != 0) {
        node->callback(node);
        return;
    }

    fig->scene_flag_a = StageCrateWarehouse_ReadStateWord(&gGameState.state_field_2B0C);
    fig->scene_flag_b = StageCrateWarehouse_ReadStateWord(&gGameState.state_field_007C);
    node->bob_phase += 0x222;
    angle = (u16)(node->bob_phase & 0xFFFF);
    offset = ((f32)sins(angle) / 32768.0f) * 1.20000005f;
    node->bob_offset = offset;
    fig->pos.y = spawn->pos_y + offset;
}

void StageCrateWarehouse_Step_0047(void) {
    void *cam_raw = NULL;
    CvlCameraNode *cam;

    memcpy(&cam_raw, &gWorkMem_0490,
           sizeof(gWorkMem_0490) < sizeof(cam_raw) ? sizeof(gWorkMem_0490) : sizeof(cam_raw));
    cam = cam_raw;

    if (cam->work_data->mode != 0x16) {
        PlayerCore_Leaf_0109(cam);
        PlayerCore_Leaf_0088(cam, 0x16);
    }
}

s32 StageCrateWarehouse_Step_0048(void) {
    void *cam_raw = NULL;

    memcpy(&cam_raw, &gWorkMem_0490,
           sizeof(gWorkMem_0490) < sizeof(cam_raw) ? sizeof(gWorkMem_0490) : sizeof(cam_raw));
    return PlayerCore_Step_0110(cam_raw);
}

void StageCrateWarehouse_Math_0049(void *arg) {
    CvlCameraNode *cam = arg;
    CvlCameraWork *cam_work = cam->work_data;
    CvlSerpentBossNode *boss;
    CvlSerpentBossWork *boss_work;
    CvlCrateFigure *boss_fig;
    CvlCrateFigure *player_fig;
    CvlCrateFigure *water_fig;
    CvlCrateFigure *head_fig;
    Vec3f zero_vec;
    Vec3f look_offset;
    Vec3f player_pos;
    Vec3f target;
    Vec3f diff;
    Vec3f delta;
    Vec3f cam_pos;
    Vec3f look_at;
    Vec3f rot_in;
    s32 mode_idx;
    s16 phase;
    s16 angle_look;
    s16 angle_water;

    if (gGameState.state_field_2968 == 0 || gGameState.state_field_2960 == NULL) {
        return;
    }

    boss = CoreObj_Step_0056(0x20D8);
    if (boss == NULL || boss->figure == NULL) {
        return;
    }

    zero_vec.x = 0.0f;
    zero_vec.y = 0.0f;
    zero_vec.z = 0.0f;
    look_offset.x = 180.0f;
    look_offset.y = 0.0f;
    look_offset.z = 0.0f;

    if (gGameState.state_field_0538 & 0x800U) {
        sCameraModeIndex++;
        if (sCameraModeIndex >= 4) {
            sCameraModeIndex = 0;
        }
    }

    mode_idx = sCameraModeIndex;
    if (gGameState.state_field_0538 & 0x400U) {
        mode_idx--;
        if (mode_idx < 0) {
            mode_idx = 3;
        }
    }

    sCameraHeight = sCameraHeights[mode_idx];
    sCameraModeIndex = mode_idx;
    sCameraDist = sCameraDists[mode_idx];

    boss_work = boss->work_data;
    boss_fig = boss->figure;
    {
        void *player_raw = gGameState.state_field_2960;
        player_fig = player_raw;
    }
    CoreObj_Leaf_0011(&player_fig->pos, &player_pos, 0xC);

    {
        void *water_raw = NULL;

        memcpy(&water_raw, &gWorkMem_0460,
               sizeof(gWorkMem_0460) < sizeof(water_raw) ? sizeof(gWorkMem_0460) : sizeof(water_raw));
        water_fig = water_raw;
    }
    if (boss->sub_state != 4 && water_fig->pos.y > 55.0f) {
        Vec3f head_pos;

        head_fig = boss_fig->child->child->child->child->child->child->child->child;
        head_pos.x = head_fig->world_pos.x;
        head_pos.y = 30.0f;
        head_pos.z = head_fig->world_pos.z;
        CoreObj_Leaf_0011(&head_pos, &look_at, 0xC);
        PlayerCore_Step_0043(cam, &look_at);
        Archive_Leaf_0096(&delta, &player_pos, &look_at);
        {
            f32 scale_val = 30.0f;
            s32 scale_bits = 0;

            memcpy(&scale_bits, &scale_val, sizeof(scale_bits));
            Archive_Math_0094(&delta, &delta, scale_bits);
        }
        Archive_Leaf_0095(&cam_pos, &player_pos, &delta);
        cam_pos.y += 20.0f;
        cam_pos.z += 10.0f;
        PlayerCore_Step_0043(cam, &look_at);
        GfxVfx_Leaf_0136(&cam_pos, &cam_pos, &cam_work->cam_smooth);
        Archive_Step_0107(&cam_pos);
        PlayerCore_Step_0095(cam, &cam_pos);
        return;
    }

    phase = boss_work->phase;
    if (phase != 0 && phase != 1 && phase == 2 && boss_work->timer >= 0x8F) {
        phase = 0;
        if (player_pos.z < -12.0f) {
            player_pos.z = -12.0f;
        }
    }

    if (phase == 0) {
        s16 yaw;
        s16 rel_yaw;
        s16 abs_rel;
        s16 clamped;
        s16 cam_yaw;
        s16 pitch;

        head_fig = boss_fig->child->child->child->child->child->child->child->child;
        CoreMath_Step_0098(head_fig);
        target.x = boss_fig->pos.x;
        target.y = head_fig->world_pos.y - 15.0f;
        target.z = boss_fig->pos.z;
        if (target.y < 50.0f) {
            target.y = 30.0f;
        }
        if (target.y > 70.0f) {
            target.y = 70.0f;
        }
        if (player_pos.z < target.z) {
            target.z = player_pos.z;
        }
        player_pos.y = 30.0f + sCameraHeight;
        yaw = GfxVfx_Math_0128(&target, &player_pos);
        diff.x = target.x - player_pos.x;
        diff.y = target.y - player_pos.y;
        diff.z = target.z - player_pos.z;

        rel_yaw = (s16)(yaw - 0x4000);
        if ((rel_yaw & 0x8000) != 0) {
            abs_rel = (s16)(-rel_yaw);
        } else {
            abs_rel = rel_yaw;
        }
        if (abs_rel < 0x1200) {
            clamped = 0;
        } else if ((rel_yaw & 0x8000) != 0) {
            clamped = (s16)(rel_yaw + 0x1200);
        } else {
            clamped = (s16)(rel_yaw - 0x1200);
        }
        cam_yaw = (s16)(clamped + 0x4000);

        GfxVfx_Math_0139(&delta, &diff, (s16)(-yaw));
        delta.y = diff.y;
        pitch = GfxVfx_Math_0130(&delta, &zero_vec);
        if (pitch >= 0x801) {
            pitch = 0x800;
        }
        GfxVfx_Math_0140(&rot_in, &look_offset, pitch);
        rot_in.z = look_offset.z;
        GfxVfx_Math_0139(&delta, &rot_in, cam_yaw);
        delta.z = -delta.z;
        delta.y = rot_in.y;

        delta.x = target.x - player_pos.x;
        delta.y = target.y - player_pos.y;
        delta.z = target.z - player_pos.z;
        CoreObj_Leaf_0011(&delta, &diff, 0xC);
        diff.y = 0.0f;
        GfxVfx_Math_0143(&diff);

        cam_pos.x = player_pos.x - (diff.x * sCameraDist);
        cam_pos.z = player_pos.z - (diff.z * sCameraDist);
        cam_pos.y = 14.0f - (diff.z * sCameraDist);
        look_at.x = delta.x + player_pos.x;
        look_at.y = delta.y + player_pos.y;
        look_at.z = delta.z + player_pos.z;
    } else {
        head_fig = boss_fig->child->child->child->child->child->child->child->child;
        CoreMath_Step_0098(head_fig);
        player_pos.y += 10.0f;
        target.x = boss_fig->pos.x;
        target.y = head_fig->world_pos.y - 15.0f;
        target.z = boss_fig->pos.z;
        look_at.x = (player_pos.x + head_fig->world_pos.x) * 0.5f;
        look_at.y = (player_pos.y + head_fig->world_pos.y) * 0.5f;
        look_at.z = (player_pos.z + head_fig->world_pos.z) * 0.5f;
        diff.x = player_pos.x - boss_fig->pos.x;
        diff.y = 0.0f;
        diff.z = player_pos.z - boss_fig->pos.z;
        GfxVfx_Math_0143(&diff);
        cam_pos.x = (diff.x * 40.0f) + player_pos.x;
        cam_pos.y = (diff.y * 40.0f) + player_pos.y;
        cam_pos.z = (diff.z * 40.0f) + player_pos.z;
        {
            Vec3f *player_pos_ref = &player_pos;
            Vec3f *look_at_ref = &look_at;
            s32 player_bits = 0;
            s32 look_bits = 0;

            memcpy(&player_bits, &player_pos_ref,
                   sizeof(player_bits) < sizeof(player_pos_ref) ? sizeof(player_bits)
                                                                : sizeof(player_pos_ref));
            memcpy(&look_bits, &look_at_ref,
                   sizeof(look_bits) < sizeof(look_at_ref) ? sizeof(look_bits)
                                                           : sizeof(look_at_ref));
            WorldMech_Leaf_0175(player_bits, look_bits, -1);
        }
    }

    if (cam_pos.x > 300.0f) {
        cam_pos.x = 300.0f;
    }
    GfxVfx_Leaf_0136(&cam_pos, &cam_pos, &cam_work->cam_smooth);
    if (boss_work->phase == 0) {
        GfxVfx_Math_0123(&cam_pos, 10.0f);
    }
    GfxVfx_Leaf_0135(&cam_pos, &cam_pos, &cam_work->cam_smooth);
    angle_look = GfxVfx_Math_0128(&look_at, &cam_pos);
    angle_water = GfxVfx_Math_0128(&water_fig->pos, &cam_pos);
    GfxVfx_Leaf_0127(angle_water, angle_look);
    if (GfxVfx_Leaf_0127(angle_water, angle_look) >= 0x1201) {
        s16 offset_ang = ((angle_water - angle_look) & 0x8000) ? 0x1200 : -0x1200;
        Vec3f dir;

        GfxVfx_Math_0131(&dir, (s16)(offset_ang + angle_water), 100.0f);
        look_at.x = dir.x + cam_pos.x;
        look_at.z = dir.z + cam_pos.z;
    }
    GfxVfx_Leaf_0136(&cam_pos, &cam_pos, &cam_work->cam_smooth);
    Archive_Step_0107(&cam_pos);
    PlayerCore_Step_0095(cam, &cam_pos);
    PlayerCore_Step_0043(cam, &look_at);
}
