/* Trap chamber projectile launcher and player-proximity trigger controller. */

#include "game_api.h"
#include "stages/stage_trap_chamber.h"

static const StageTrapZone sTrapZones[] = {
    { -230,  29, -179, 137, 0 },
    { -230,  29, -179, 137, 3 },
    { -356, 152, -247, 205, 0 },
    { -356, 152, -247, 205, 3 },
};

static void StageTrapChamber_Dispatch(u8 handler_id, void *node) {
    switch (handler_id) {
        case STAGE_TRAP_HANDLER_INIT:
            StageTrapChamber_Step_0002(node);
            break;
        case STAGE_TRAP_HANDLER_UPDATE:
            StageTrapChamber_Leaf_0003(node);
            break;
        case STAGE_TRAP_HANDLER_WAIT_TRIGGER:
            StageTrapChamber_Leaf_0004(node);
            break;
        case STAGE_TRAP_HANDLER_FIRE:
            StageTrapChamber_Math_0005(node);
            break;
        case STAGE_TRAP_HANDLER_COOLDOWN:
            StageTrapChamber_Leaf_0006(node);
            break;
        default:
            break;
    }
}

void * StageTrapChamber_Leaf_0001(void *node) {
    StageTrapChamberObject *obj = node;
    s16 depth;
    StageTrapStateEntry *entry;

    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    entry = &obj->state_stack[depth];
    entry->step_count++;
    StageTrapChamber_Dispatch(entry->handler_id, node);
    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void * StageTrapChamber_Step_0002(void *node) {
    StageTrapChamberObject *obj = node;
    StageTrapConfig *cfg = obj->config;
    const StageTrapZone *zone = &sTrapZones[cfg->zone_index];
    StageTrapStateEntry *entry;

    obj->trap.zone = zone;
    obj->trap.frame_timer = 0;
    obj->trap.fire_timer = 0;
    obj->trap.zone_mode = zone->mode;

    if (cfg != NULL) {
        WorldGen_Leaf_0039(node);
    }

    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
    entry = &obj->state_stack[obj->state_depth];
    entry->step_count++;
    StageTrapChamber_Dispatch(entry->handler_id, node);
    return NULL;
}

void * StageTrapChamber_Leaf_0003(void *node) {
    StageTrapChamberObject *obj = node;
    s16 depth;
    StageTrapStateEntry *entry;

    if (WorldGen_Step_0034(node, &obj->config->pos) != 0) {
        obj->callback(node);
        return NULL;
    }

    if ((gWorkMem_0496 & 1U) == 0U) {
        depth = (s16)(obj->state_depth + 1);
        obj->state_depth = depth;
        entry = &obj->state_stack[depth];
        entry->step_count++;
        StageTrapChamber_Dispatch((u8)(entry->handler_id + 2U), node);
        obj->state_depth = (s16)(obj->state_depth - 1);
    }

    return NULL;
}

void StageTrapChamber_Leaf_0004(void *node) {
    StageTrapChamberObject *obj = node;
    const StageTrapZone *zone = obj->trap.zone;
    void *raw_player = NULL;
    StageTrapPlayerState *player;
    f32 player_x;
    f32 player_z;
    size_t copy_len;

    copy_len = sizeof(raw_player) < sizeof(gWorkMem_0460) ? sizeof(raw_player) : sizeof(gWorkMem_0460);
    memcpy(&raw_player, &gWorkMem_0460, copy_len);
    player = raw_player;

    player_x = player->pos_x;
    if ((player_x >= (f32)zone->min_x) && (player_x <= (f32)zone->max_x)) {
        player_z = player->pos_z;
        if ((player_z >= (f32)zone->min_z) && (player_z <= (f32)zone->max_z)) {
            CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        }
    }
}

void StageTrapChamber_Math_0005(void *node) {
    StageTrapChamberObject *obj = node;
    StageTrapWork *trap = &obj->trap;
    StageTrapConfig *cfg = obj->config;
    Vec3f origin;
    Vec3f scale;
    Vec3f vel;
    Vec3s rot;
    s16 sin_pitch;
    s16 cos_pitch;
    s16 sin_yaw;
    s16 cos_yaw;
    u16 fire_timer;

    fire_timer = (u16)(obj->trap.fire_timer + 1U);
    obj->trap.frame_timer = (u16)(obj->trap.frame_timer + 1U);
    obj->trap.fire_timer = fire_timer;

    if ((f64)fire_timer >= 15.0) {
        trap->fire_timer = 0;
        Archive_Leaf_0097(&origin, &cfg->pos);

        sin_pitch = sins(0x4000U);
        sin_yaw = sins(cfg->angle);
        vel.x = (f32)(((f64)((f32)sin_yaw / 32768.0f)) * (1.2 * (f64)((f32)sin_pitch / 32768.0f)));

        cos_pitch = coss(0x4000U);
        vel.y = (f32)(((f64)((f32)cos_pitch / 32768.0f)) * 1.2);

        sin_pitch = sins(0x4000U);
        cos_yaw = coss(cfg->angle);
        vel.z = (f32)(((f64)((f32)cos_yaw / 32768.0f)) * (1.2 * (f64)((f32)sin_pitch / 32768.0f)));

        scale.x = 0.300000012f;
        scale.y = 0.300000012f;
        scale.z = 0.300000012f;

        rot.x = 0;
        rot.y = (s16)((s32)cfg->angle - 0x8000);
        rot.z = 0;

        StageTrapChamber_Math_0007(&origin, &scale, &vel, &rot, 0x1EU);

        if ((f64)trap->frame_timer >= 60.0) {
            trap->frame_timer = 0;
            CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        }
    }
}

void StageTrapChamber_Leaf_0006(void *node) {
    StageTrapChamberObject *obj = node;
    u16 frame_timer = (u16)(obj->trap.frame_timer + 1U);

    obj->trap.frame_timer = frame_timer;
    if ((f64)frame_timer >= 60.0) {
        obj->trap.frame_timer = 0;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 0);
    }
}

void StageTrapChamber_Math_0007(void *pos, void *scale, void *vel, void *rot, u16 param) {
    StageTrapSpriteDesc desc;
    void *sprite;
    f32 speed_f = 3.26666665f;
    f32 zero_f = 0.0f;
    s32 speed_bits = 0;
    s32 zero_bits = 0;

    CoreObj_Leaf_0010(&desc, (u32)sizeof(desc));
    desc.type = 4;
    desc.duration = 0x3E8;
    desc.flags = (u16)((((desc.flags & 0xF9FFU) | 0x0400U) & 0xFFFCU) | 0x0003U);
    desc.radius = 15.0f;

    memcpy(&speed_bits, &speed_f, sizeof(speed_bits));
    memcpy(&zero_bits, &zero_f, sizeof(zero_bits));

    sprite = UiSprite_Leaf_0117(
        0,
        0x2C,
        0x2C,
        pos,
        NULL,
        &desc,
        0x8000U,
        1,
        speed_bits,
        zero_bits,
        vel,
        1.0f
    );
    if (sprite != NULL) {
        UiSprite_Math_0138(sprite, scale, 0x8000U);
        UiSprite_Step_0137(sprite, rot, 0x8000U);
        UiSprite_Step_0150(sprite, param);
        Archive_Math_0176(0x217U, pos);
    }
}
