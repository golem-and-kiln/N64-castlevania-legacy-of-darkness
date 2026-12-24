/*
 * Art Tower stage core actors: destructible barrels (with item drops,
 * flying debris fragments, and dust particles) and triggered swinging gates.
 */
#include "game_api.h"
#include "stages/stage_art_tower_core.h"

#define ART_TOWER_GATE_SEG_LEFT  0x06015038U
#define ART_TOWER_GATE_SEG_RIGHT 0x060157C8U

static const s16 sArtTowerSignTable[2] = { 1, -1 };

static const ArtTowerBarrelDrop sBarrelDropTable[15] = {
    { 0U, 0x0002U, 0x0000014C, 0x0001U, 0U },
    { 0U, 0x001DU, 0x0000014B, 0x0001U, 0U },
    { 0U, 0x0003U, 0x0000014A, 0x0001U, 0U },
    { 0U, 0x0002U, 0x00000149, 0x0000U, 0U },
    { 0U, 0x0000U, 0x00000000, 0x0001U, 0U },
    { 0U, 0x0002U, 0x00000148, 0x0001U, 0U },
    { 0U, 0x0000U, 0x00000000, 0x0000U, 0U },
    { 0U, 0x0002U, 0x00000147, 0x0001U, 0U },
    { 0U, 0x0002U, 0x00000146, 0x0001U, 0U },
    { 0U, 0x0002U, 0x00000145, 0x0001U, 0U },
    { 0U, 0x0002U, 0x00000144, 0x0001U, 0U },
    { 0U, 0x0003U, 0x00000143, 0x0001U, 0U },
    { 0U, 0x0010U, 0x00000142, 0x0001U, 0U },
    { 0U, 0x0003U, 0x00000141, 0x0001U, 0U },
    { 0U, 0x000CU, 0x00000140, 0x0001U, 0U },
};

static const ArtTowerGateConfig sGateConfigTable[2] = {
    { ART_TOWER_GATE_SEG_LEFT,  -1, 0x013CU, 0U },
    { ART_TOWER_GATE_SEG_RIGHT,  1, 0x013DU, 0U },
};

void * StageArtTower_Leaf_0001(void *node) {
    ArtTowerBarrelObject *barrel = node;
    s16 depth = barrel->state_depth + 1;
    StageArtTowerArtTowerStateSlot *slot = &barrel->state_slots[depth];

    barrel->state_depth = depth;
    slot->counter++;
    switch (slot->state) {
        case ART_TOWER_BARREL_PHASE_INIT:
            StageArtTower_Step_0002(barrel);
            break;
        case ART_TOWER_BARREL_PHASE_UPDATE:
            StageArtTower_Step_0003(barrel);
            break;
        default:
            break;
    }
    barrel->state_depth--;
    return NULL;
}

void StageArtTower_Step_0002(void *node) {
    ArtTowerBarrelObject *barrel = node;
    ArtTowerActorInfo *actor_info = barrel->actor_info;
    ArtTowerBarrelWork *work = CoreObj_Step_0067(barrel, 0, 0x18, 0);
    ArtTowerModel *model;
    void *dlist_ptr = NULL;
    u32 dlist_seg = CVL_SEG06_OFF_0130B8;

    if (work == NULL) {
        barrel->destroy(barrel);
        return;
    }
    work->drop_cfg = &sBarrelDropTable[actor_info->variant_id];
    model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    barrel->figure = model;
    if (model == NULL) {
        barrel->destroy(barrel);
        return;
    }
    memcpy(&model->asset_base, &gWorkMem_0473, sizeof(model->asset_base));
    model->texture_phys = osVirtualToPhysical(&gStaticData_1414);
    model->flags |= 0x0800U;
    memcpy(&dlist_ptr, &dlist_seg, sizeof(dlist_seg));
    model->dlist_seg = dlist_ptr;
    model->flags |= 0x0100U;
    model->model_handle = WorldGen_Step_0104(dlist_ptr, model->asset_base, 8);
    memcpy(model->color_rgba, &gGameState.state_field_2B0C, sizeof(model->color_rgba));
    memcpy(model->env_rgba, &gGameState.state_field_007C, sizeof(model->env_rgba));
    WorldGen_Leaf_0036(barrel, model);
    if (StageArtTower_Leaf_0008(barrel) != 0) {
        barrel->destroy(barrel);
        return;
    }
    work->orig_destroy = barrel->destroy;
    barrel->destroy = StageArtTower_Leaf_0009;
    work->alpha = 0xFFU;
    WorldGen_Leaf_0039(barrel);
    CoreObj_Leaf_0039(barrel->state_slots, &barrel->state_depth);
}

void * StageArtTower_Step_0003(void *node) {
    ArtTowerBarrelObject *barrel = node;
    ArtTowerBarrelWork *work = barrel->work;
    ArtTowerModel *model = barrel->figure;
    s16 depth;
    StageArtTowerArtTowerStateSlot *slot;

    if (WorldGen_Step_0034(barrel, &model->pos) != 0) {
        barrel->destroy(barrel);
        return NULL;
    }
    memcpy(model->color_rgba, &gGameState.state_field_2B0C, sizeof(model->color_rgba));
    memcpy(model->env_rgba, &gGameState.state_field_007C, sizeof(model->env_rgba));
    model->color_rgba[3] = work->alpha;
    depth = barrel->state_depth + 1;
    slot = &barrel->state_slots[depth];
    barrel->state_depth = depth;
    slot->counter++;
    switch (slot->state) {
        case ART_TOWER_BARREL_WAIT_HIT:
            StageArtTower_Leaf_0004(barrel);
            break;
        case ART_TOWER_BARREL_BREAK:
            StageArtTower_Math_0005(barrel);
            break;
        case ART_TOWER_BARREL_FADE_OUT:
            StageArtTower_Leaf_0006(barrel);
            break;
        default:
            break;
    }
    barrel->state_depth--;
    return NULL;
}

void StageArtTower_Leaf_0004(void *node) {
    ArtTowerBarrelObject *barrel = node;
    ArtTowerModel *model = barrel->figure;
    ArtTowerBarrelWork *work = barrel->work;

    if (work->hitbox->hit_state != 0U) {
        work->hitbox->flags_00 &= 0xF0FFU;
        GfxVfx_Step_0051(work->hitbox);
        work->alpha = 0xE0U;
        Archive_Step_0184(0x2F3);
        Archive_Math_0176(0x153, &model->pos);
        CoreObj_Leaf_0039(barrel->state_slots, &barrel->state_depth);
    }
}

void StageArtTower_Math_0005(void *node) {
    ArtTowerBarrelObject *barrel = node;
    ArtTowerBarrelWork *work = barrel->work;
    ArtTowerModel *model = barrel->figure;
    s32 should_spawn = 1;
    s32 event_flag = work->drop_cfg->event_flag;
    s32 index;

    if (event_flag != 0) {
        if (CoreObj_Leaf_0106(&gWorkMem_0431, event_flag) != 0) {
            should_spawn = 0;
        }
    }
    if (should_spawn == 1) {
        const ArtTowerBarrelDrop *drop = work->drop_cfg;
        WorldMech_Math_0103(barrel, &model->pos, drop->item_id, drop->item_param, drop->event_flag);
    }

    for (index = 0; index < 4; index++) {
        void *parent_node = NULL;
        void *debris;

        memcpy(&parent_node, &gGameState.state_field_2914, sizeof(gGameState.state_field_2914));
        debris = ObjectNode_CreateChild(parent_node, 0x217);
        if (debris != NULL) {
            Vec3f start_pos;
            Vec3f vel;
            u32 rnd_x;
            u32 rnd_y;
            u32 rnd_z;

            start_pos.x = model->pos.x;
            start_pos.y = model->pos.y + 8.0f;
            start_pos.z = model->pos.z;
            rnd_x = (u32)CoreObj_Leaf_0102(0x2710);
            vel.x = (f32)(((f64)(f32)rnd_x * 0.0001) * 0.800000011921);
            rnd_y = (u32)CoreObj_Leaf_0102(0x2710);
            vel.y = (f32)(((f64)(f32)rnd_y * 0.0001) * 0.40000000596);
            rnd_z = (u32)CoreObj_Leaf_0102(0x2710);
            vel.z = (f32)(((f64)(f32)rnd_z * 0.0001) * 0.800000011921);
            StageArtTower_Leaf_0015(debris, &start_pos, &vel, 0x12);
        }
    }

    for (index = 0; index < 16; index++) {
        Vec3f spawn_pos;
        u32 rnd_x = (u32)CoreObj_Leaf_0102(0x2710) & 0xFFFFU;
        s32 sign_x = CoreObj_Leaf_0102(2);
        u32 rnd_y;
        u32 rnd_z;
        s32 sign_z;
        void *smoke;

        spawn_pos.x = (f32)(((f64)sArtTowerSignTable[sign_x] * ((2.0 * ((f64)(f32)rnd_x * 0.0001)) + 1.0)) +
                            (f64)model->pos.x);
        rnd_y = (u32)CoreObj_Leaf_0102(0x2710);
        spawn_pos.y = (f32)(((((f64)(f32)rnd_y * 0.0001) * 10.0) + 3.0) + (f64)model->pos.y);
        rnd_z = (u32)CoreObj_Leaf_0102(0x2710) & 0xFFFFU;
        sign_z = CoreObj_Leaf_0102(2);
        spawn_pos.z = (f32)(((f64)sArtTowerSignTable[sign_z] * ((2.0 * ((f64)(f32)rnd_z * 0.0001)) + 1.0)) +
                            (f64)model->pos.z);
        smoke = UiSprite_Step_0114(0, 0x1E, 0x1E, &spawn_pos, 0, 0x20800000);
        if (smoke != NULL) {
            Vec3f scale = { 0.150000006f, 0.150000006f, 0.150000006f };

            UiSprite_Math_0138(smoke, &scale, 0x8000);
            UiSprite_Step_0144(smoke, 0xC08040FFU, 0x800);
            UiSprite_Step_0152(smoke, StageArtTower_Leaf_0007);
        }
    }

    model->texture_phys = osVirtualToPhysical(&gStaticData_1415);
    CoreObj_Leaf_0039(barrel->state_slots, &barrel->state_depth);
}

void StageArtTower_Leaf_0006(void *node) {
    ArtTowerBarrelObject *barrel = node;
    ArtTowerBarrelWork *work = barrel->work;

    if (work->alpha < 7U) {
        barrel->destroy(barrel);
        return;
    }
    work->alpha -= 7U;
}

void * StageArtTower_Leaf_0007(void *sprite) {
    ArtTowerModel *model = UiSprite_Step_0160(sprite);

    model->pos.y = (f32)((f64)model->pos.y - 0.1);
    return NULL;
}

s32 StageArtTower_Leaf_0008(void *node) {
    ArtTowerBarrelObject *barrel = node;
    ArtTowerBarrelWork *work = barrel->work;
    ArtTowerHitbox *hitbox = GfxVfx_Step_0012(barrel->figure, 1, 0xA00);

    if (hitbox == NULL) {
        return 1;
    }
    work->hitbox = hitbox;
    hitbox->attr_flags = (u16)((hitbox->attr_flags & 0xF9FFU) | 0x0400U);
    hitbox->attr_flags = (u16)((hitbox->attr_flags & 0xFFFCU) | 0x0003U);
    hitbox->damage_type = 0x14;
    hitbox->active = 1;
    hitbox->offset_rot.x = 0;
    hitbox->offset_rot.y = 0;
    hitbox->offset_rot.z = 0;
    hitbox->offset_pos.x = 0.0f;
    hitbox->offset_pos.y = 0.0f;
    hitbox->offset_pos.z = 0.0f;
    hitbox->height = 120.0f;
    hitbox->radius = 50.0f;
    return 0;
}

s32 StageArtTower_Leaf_0009(void *node) {
    ArtTowerBarrelObject *barrel = node;
    ArtTowerBarrelWork *work = barrel->work;

    if (work->hitbox != NULL) {
        Flags_SetHighBit16(work->hitbox);
    }
    return work->orig_destroy(barrel);
}

void * StageArtTower_Leaf_0010(void *node) {
    ArtTowerDebrisObject *debris = node;
    s16 depth = debris->state_depth + 1;
    StageArtTowerArtTowerStateSlot *slot = &debris->state_slots[depth];

    debris->state_depth = depth;
    slot->counter++;
    switch (slot->state) {
        case ART_TOWER_DEBRIS_WAIT_READY:
            StageArtTower_Leaf_0011(debris);
            break;
        case ART_TOWER_DEBRIS_INIT_MODEL:
            StageArtTower_Math_0012(debris);
            break;
        case ART_TOWER_DEBRIS_ANIMATE:
            StageArtTower_Leaf_0013(debris);
            break;
        default:
            break;
    }
    debris->state_depth--;
    return NULL;
}

void * StageArtTower_Leaf_0011(void *node) {
    ArtTowerDebrisObject *debris = node;

    if (debris->initialized == 1U) {
        StageArtTowerArtTowerStateSlot *slot;

        CoreObj_Leaf_0039(debris->state_slots, &debris->state_depth);
        slot = &debris->state_slots[debris->state_depth];
        slot->counter++;
        switch (slot->state) {
            case ART_TOWER_DEBRIS_WAIT_READY:
                StageArtTower_Leaf_0011(debris);
                break;
            case ART_TOWER_DEBRIS_INIT_MODEL:
                StageArtTower_Math_0012(debris);
                break;
            case ART_TOWER_DEBRIS_ANIMATE:
                StageArtTower_Leaf_0013(debris);
                break;
            default:
                break;
        }
    }
    return NULL;
}

void StageArtTower_Math_0012(void *node) {
    ArtTowerDebrisObject *debris = node;
    void *dlist_ptr = NULL;
    u32 dlist_seg = CVL_SEG06_OFF_011FC8;
    ArtTowerModel *model;
    u32 spin_mag;

    model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    debris->figure = model;
    if (model == NULL) {
        debris->destroy(debris);
        return;
    }
    model->flags |= 0x0800U;
    memcpy(&dlist_ptr, &dlist_seg, sizeof(dlist_seg));
    model->dlist_seg = dlist_ptr;
    model->flags |= 0x0100U;
    memcpy(&model->asset_base, &gWorkMem_0473, sizeof(model->asset_base));
    model->model_handle = WorldGen_Step_0104(dlist_ptr, model->asset_base, 8);
    memcpy(model->color_rgba, &gGameState.state_field_2B0C, sizeof(model->color_rgba));
    memcpy(model->env_rgba, &gGameState.state_field_007C, sizeof(model->env_rgba));
    model->pos = debris->start_pos;
    model->rot.x = (s16)CoreObj_Leaf_0102(0xFFFF);
    model->rot.y = (s16)CoreObj_Leaf_0102(0xFFFF);
    model->rot.z = (s16)CoreObj_Leaf_0102(0xFFFF);
    spin_mag = (u32)CoreObj_Leaf_0102(0x1000) & 0xFFFFU;
    debris->rot_vel.x = (s16)(sArtTowerSignTable[CoreObj_Leaf_0102(2)] * (s32)spin_mag);
    spin_mag = (u32)CoreObj_Leaf_0102(0x1000) & 0xFFFFU;
    debris->rot_vel.y = (s16)(sArtTowerSignTable[CoreObj_Leaf_0102(2)] * (s32)spin_mag);
    spin_mag = (u32)CoreObj_Leaf_0102(0x1000) & 0xFFFFU;
    debris->rot_vel.z = (s16)(sArtTowerSignTable[CoreObj_Leaf_0102(2)] * (s32)spin_mag);
    CoreObj_Leaf_0039(debris->state_slots, &debris->state_depth);
}

void * StageArtTower_Leaf_0013(void *node) {
    ArtTowerDebrisObject *debris = node;
    ArtTowerModel *model = debris->figure;
    s16 depth;
    StageArtTowerArtTowerStateSlot *slot;

    memcpy(model->color_rgba, &gGameState.state_field_2B0C, sizeof(model->color_rgba));
    memcpy(model->env_rgba, &gGameState.state_field_007C, sizeof(model->env_rgba));
    depth = debris->state_depth + 1;
    slot = &debris->state_slots[depth];
    debris->state_depth = depth;
    slot->counter++;
    if (slot->state == 0U) {
        StageArtTower_Leaf_0014(debris);
    }
    debris->state_depth--;
    return NULL;
}

void StageArtTower_Leaf_0014(void *node) {
    ArtTowerDebrisObject *debris = node;
    ArtTowerModel *model = debris->figure;

    if (debris->frame_count >= debris->max_frames) {
        debris->destroy(debris);
        return;
    }
    debris->frame_count++;
    model->pos.x += debris->vel.x;
    model->pos.y += debris->vel.y;
    model->pos.z += debris->vel.z;
    model->rot.x += debris->rot_vel.x;
    model->rot.y += debris->rot_vel.y;
    model->rot.z += debris->rot_vel.z;
}

void StageArtTower_Leaf_0015(void *node, void *pos_ptr, void *vel_ptr, s32 duration) {
    ArtTowerDebrisObject *debris = node;
    const Vec3f *pos = pos_ptr;
    const Vec3f *vel = vel_ptr;

    debris->start_pos = *pos;
    debris->vel = *vel;
    debris->max_frames = (u32)duration;
    debris->initialized = 1U;
}

void * StageArtTower_Leaf_0016(void *node) {
    ArtTowerGateObject *gate = node;
    s16 depth = gate->state_depth + 1;
    StageArtTowerArtTowerStateSlot *slot = &gate->state_slots[depth];

    gate->state_depth = depth;
    slot->counter++;
    switch (slot->state) {
        case ART_TOWER_GATE_PHASE_ALLOC:
            StageArtTower_Leaf_0017(gate);
            break;
        case ART_TOWER_GATE_PHASE_INIT:
            StageArtTower_Step_0018(gate);
            break;
        case ART_TOWER_GATE_PHASE_UPDATE:
            StageArtTower_Step_0019(gate);
            break;
        default:
            break;
    }
    gate->state_depth--;
    return NULL;
}

void * StageArtTower_Leaf_0017(void *node) {
    ArtTowerGateObject *gate = node;
    ArtTowerActorInfo *actor_info = gate->actor_info;
    ArtTowerGateWork *work = CoreObj_Step_0067(gate, 0, 0x34, 0);
    StageArtTowerArtTowerStateSlot *slot;

    if (work == NULL) {
        gate->destroy(gate);
        return NULL;
    }
    work->config = &sGateConfigTable[actor_info->variant_id];
    CoreObj_Leaf_0039(gate->state_slots, &gate->state_depth);
    slot = &gate->state_slots[gate->state_depth];
    slot->counter++;
    switch (slot->state) {
        case ART_TOWER_GATE_PHASE_ALLOC:
            StageArtTower_Leaf_0017(gate);
            break;
        case ART_TOWER_GATE_PHASE_INIT:
            StageArtTower_Step_0018(gate);
            break;
        case ART_TOWER_GATE_PHASE_UPDATE:
            StageArtTower_Step_0019(gate);
            break;
        default:
            break;
    }
    return NULL;
}

void * StageArtTower_Step_0018(void *node) {
    ArtTowerGateObject *gate = node;
    ArtTowerGateWork *work = gate->work;
    void *dlist_ptr = NULL;
    u32 dlist_seg;
    ArtTowerModel *model;
    u16 event_flag;
    s32 is_open = 0;
    StageArtTowerArtTowerStateSlot *slot;

    model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    gate->figure = model;
    if (model == NULL) {
        gate->destroy(gate);
        return NULL;
    }
    memcpy(&model->asset_base, &gWorkMem_0473, sizeof(model->asset_base));
    model->flags |= 0x0800U;
    dlist_seg = work->config->dlist_seg;
    memcpy(&dlist_ptr, &dlist_seg, sizeof(dlist_seg));
    model->flags |= 0x0100U;
    model->dlist_seg = dlist_ptr;
    model->model_handle = WorldGen_Step_0104(dlist_ptr, model->asset_base, 1);
    memcpy(model->color_rgba, &gGameState.state_field_2B0C, sizeof(model->color_rgba));
    memcpy(model->env_rgba, &gGameState.state_field_007C, sizeof(model->env_rgba));
    WorldGen_Leaf_0036(gate, model);
    WorldGen_Step_0123(gate);
    work->orig_destroy = gate->destroy;
    gate->destroy = StageArtTower_Step_0026;
    gate->flags |= 0x1000U;
    gate->collision_mesh = WorldGen_Step_0103(model->dlist_seg, model->asset_base);
    gate->flags |= 0x0800U;
    gate->collision_cb = StageArtTower_Step_0025;
    event_flag = work->config->event_flag;
    if (event_flag != 0U) {
        is_open = CoreObj_Leaf_0106(&gWorkMem_0431, event_flag);
    }
    if (is_open != 0) {
        work->already_open = 1U;
    }
    WorldGen_Leaf_0039(gate);
    CoreObj_Leaf_0039(gate->state_slots, &gate->state_depth);
    slot = &gate->state_slots[gate->state_depth];
    slot->counter++;
    switch (slot->state) {
        case ART_TOWER_GATE_PHASE_ALLOC:
            StageArtTower_Leaf_0017(gate);
            break;
        case ART_TOWER_GATE_PHASE_INIT:
            StageArtTower_Step_0018(gate);
            break;
        case ART_TOWER_GATE_PHASE_UPDATE:
            StageArtTower_Step_0019(gate);
            break;
        default:
            break;
    }
    return NULL;
}

void * StageArtTower_Step_0019(void *node) {
    ArtTowerGateObject *gate = node;
    ArtTowerGateWork *work = gate->work;
    ArtTowerActorInfo *actor_info = gate->actor_info;
    ArtTowerModel *model = gate->figure;
    s16 depth;
    StageArtTowerArtTowerStateSlot *slot;

    if (WorldGen_Step_0034(gate, &model->pos) != 0) {
        gate->destroy(gate);
        return NULL;
    }
    memcpy(model->color_rgba, &gGameState.state_field_2B0C, sizeof(model->color_rgba));
    memcpy(model->env_rgba, &gGameState.state_field_007C, sizeof(model->env_rgba));
    WorldGen_Leaf_0160(model, work->move_state);
    if (work->already_open == 0U) {
        depth = gate->state_depth + 1;
        slot = &gate->state_slots[depth];
        gate->state_depth = depth;
        slot->counter++;
        switch (slot->state) {
            case ART_TOWER_GATE_WAIT_TRIGGER:
                StageArtTower_Step_0020(gate);
                break;
            case ART_TOWER_GATE_SWING_OPEN:
                StageArtTower_Step_0021(gate);
                break;
            case ART_TOWER_GATE_SPAWN_DUST:
                StageArtTower_Leaf_0023(gate);
                break;
            case ART_TOWER_GATE_IDLE_OPEN: {
                s32 gate_bits = 0;
                memcpy(&gate_bits, &gate, sizeof(gate_bits));
                WorldDoor_Leaf_0004(gate_bits);
                break;
            }
            default:
                break;
        }
        gate->state_depth--;
    } else {
        depth = gate->state_depth + 1;
        slot = &gate->state_slots[depth];
        gate->state_depth = depth;
        slot->counter++;
        switch (slot->state) {
            case ART_TOWER_GATE_SNAP_OPEN:
                StageArtTower_Leaf_0022(gate);
                break;
            case ART_TOWER_GATE_ALREADY_OPEN_IDLE: {
                s32 gate_bits = 0;
                memcpy(&gate_bits, &gate, sizeof(gate_bits));
                WorldDoor_Leaf_0004(gate_bits);
                break;
            }
            default:
                break;
        }
        gate->state_depth--;
    }
    model->rot.y = (s16)(actor_info->base_yaw + ((s16)work->open_angle * work->config->dir_sign));
    work->player_contact = 0;
    return NULL;
}

void StageArtTower_Step_0020(void *node) {
    ArtTowerGateObject *gate = node;
    ArtTowerGateWork *work = gate->work;
    ArtTowerModel *model = gate->figure;
    s32 triggered = 0;

    if (work->config->event_flag != 0U) {
        triggered = CoreObj_Leaf_0106(&gWorkMem_0431, work->config->event_flag);
    }
    if (triggered != 0) {
        work->sound_handle = Archive_Step_0209(0x19FU, &model->pos);
        if (Archive_Step_0220(work->sound_handle) != 0) {
            Archive_Math_0214(work->sound_handle, 10.0f, 160.0f);
            Archive_Math_0215(work->sound_handle, 8.0f, 0.0f);
        }
        CoreObj_Leaf_0039(gate->state_slots, &gate->state_depth);
    }
}

void StageArtTower_Step_0021(void *node) {
    ArtTowerGateObject *gate = node;
    ArtTowerGateWork *work = gate->work;
    ArtTowerModel *model = gate->figure;

    if (work->angular_speed >= 0xC0U) {
        work->angular_speed = 0xC0U;
    } else {
        work->angular_speed += 2U;
    }
    work->open_angle += work->angular_speed;
    if (Archive_Step_0220(work->sound_handle) != 0) {
        Archive_Step_0218(work->sound_handle, &model->pos);
    }
    if (work->open_angle >= 0x4000U) {
        work->open_angle = 0x4000U;
        if (Archive_Step_0220(work->sound_handle) != 0) {
            Archive_Step_0211(work->sound_handle);
            work->sound_handle = 0;
        }
        Archive_Math_0176(0x2F2, &model->pos);
        CoreObj_Leaf_0039(gate->state_slots, &gate->state_depth);
    }
}

void StageArtTower_Leaf_0022(void *node) {
    ArtTowerGateObject *gate = node;

    gate->work->open_angle = 0x4000U;
    CoreObj_Leaf_0039(gate->state_slots, &gate->state_depth);
}

void StageArtTower_Leaf_0023(void *node) {
    ArtTowerGateObject *gate = node;
    ArtTowerActorInfo *actor_info = gate->actor_info;
    s32 index;

    for (index = 0; index < 8; index++) {
        Vec3f spawn_pos = { 0.0f, 0.0f, 0.0f };
        void *smoke;

        switch (actor_info->variant_id) {
            case ART_TOWER_GATE_VARIANT_LEFT: {
                u32 rnd_x = (u32)CoreObj_Leaf_0102(0x2710);
                u32 rnd_z;
                s32 sign_z;

                spawn_pos.x = (f32)(((((f64)(f32)rnd_x * 0.0001) * 140.0) + (f64)actor_info->spawn_pos.x) - 40.0);
                spawn_pos.y = actor_info->spawn_pos.y + 6.0f;
                rnd_z = (u32)CoreObj_Leaf_0102(0x2710) & 0xFFFFU;
                sign_z = CoreObj_Leaf_0102(2);
                spawn_pos.z = (f32)(((f64)sArtTowerSignTable[sign_z] * (((f64)(f32)rnd_z * 0.0001) * 6.0)) +
                                    (f64)actor_info->spawn_pos.z);
                break;
            }
            case ART_TOWER_GATE_VARIANT_RIGHT: {
                u32 rnd_x = (u32)CoreObj_Leaf_0102(0x2710) & 0xFFFFU;
                s32 sign_x = CoreObj_Leaf_0102(2);
                u32 rnd_z;
                s32 sign_z;

                spawn_pos.x = (f32)(((f64)sArtTowerSignTable[sign_x] * (((f64)(f32)rnd_x * 0.0001) * 100.0)) +
                                    (f64)actor_info->spawn_pos.x);
                spawn_pos.y = actor_info->spawn_pos.y + 6.0f;
                rnd_z = (u32)CoreObj_Leaf_0102(0x2710) & 0xFFFFU;
                sign_z = CoreObj_Leaf_0102(2);
                spawn_pos.z = (f32)(((f64)sArtTowerSignTable[sign_z] * (((f64)(f32)rnd_z * 0.0001) * 6.0)) +
                                    (f64)actor_info->spawn_pos.z);
                break;
            }
            default:
                break;
        }

        smoke = UiSprite_Step_0114(0, 0x1E, 0x1E, &spawn_pos, 0, 0x20800000);
        if (smoke != NULL) {
            ArtTowerSmokeData *smoke_data = UiSprite_Step_0162(smoke);

            if (smoke_data == NULL) {
                UiSprite_Step_0154(smoke);
            } else {
                Vec3f scale = { 0.0500000007f, 0.200000003f, 0.0500000007f };

                UiSprite_Math_0138(smoke, &scale, 0x8000);
                smoke_data->vel_x = 0.0f;
                smoke_data->vel_z = 0.0f;
                smoke_data->vel_y = -1.0f;
                UiSprite_Step_0152(smoke, StageArtTower_Leaf_0024);
            }
        }
    }

    CoreObj_Leaf_0039(gate->state_slots, &gate->state_depth);
}

void StageArtTower_Leaf_0024(void *sprite) {
    ArtTowerSmokeData *smoke_data = UiSprite_Step_0162(sprite);
    ArtTowerModel *model = UiSprite_Step_0160(sprite);

    model->pos.y += smoke_data->vel_y;
    smoke_data->vel_y = (f32)((f64)smoke_data->vel_y * 0.9);
}

s32 StageArtTower_Step_0025(void *node, void *other) {
    ArtTowerGateObject *gate = node;
    ArtTowerGateWork *work = gate->work;
    ArtTowerModel *model = gate->figure;

    if (other == &gWorkMem_0115) {
        work->player_contact = 1;
    }
    WorldGen_Math_0158(model, other, work->move_state);
    return 0;
}

void StageArtTower_Step_0026(void *node) {
    ArtTowerGateObject *gate = node;
    ArtTowerGateWork *work = gate->work;

    WorldGen_Leaf_0125(gate);
    if (Archive_Step_0220(work->sound_handle) != 0) {
        Archive_Step_0211(work->sound_handle);
        work->sound_handle = 0;
    }
    work->orig_destroy(gate);
}
