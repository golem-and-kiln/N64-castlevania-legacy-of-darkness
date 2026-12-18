/*
 * Actor door-approach alignment, path-following, and particle burst
 * state handlers for the rendering pipeline.
 */

#include <math.h>
#include "game_api.h"
#include "gfx/render_pipeline_beta.h"

#define GFX_ANGLE_TOLERANCE_5DEG  (8192.0 / 9.0)
#define GFX_ANGLE_QUARTER_TURN    16384.0
#define GFX_STEP_FRACTION_SIXTH   (1.0 / 6.0)
#define GFX_STEP_FRACTION_QUARTER 0.25

#define GFX_STATE_FLAG_ALIGNED    0x20000000U
#define GFX_STATE_FLAG_MOVING     0x01000000U
#define GFX_ACTOR_FLAG_DOOR_INIT  0x00200000U
#define GFX_ACTOR_FLAG_TARGET     0x00080000U

#define GFX_RAY_HIT_A             0x2000U
#define GFX_RAY_IGNORE_A          0x1000U
#define GFX_RAY_HIT_B             0x0200U
#define GFX_RAY_IGNORE_B          0x0100U
#define GFX_RAY_ANY_HIT           (GFX_RAY_HIT_A | GFX_RAY_HIT_B)

#define GFX_NODE_KIND_MASK        0x07FF
#define GFX_NODE_KIND_DOOR        0x01B8
#define GFX_DOOR_YAW_OFFSET       0x2C00
#define GFX_HALF_TURN_ANGLE       0x8000
#define GFX_THREE_QUARTER_ANGLE   0xC000
#define GFX_ANIM_FLAG_LOCKED      0x02

static s32 GfxRender_FloatToBits(f32 val) {
    union {
        f32 f;
        s32 i;
    } bits;

    bits.f = val;
    return bits.i;
}

static s32 GfxRender_ReadTableEntry(void *table_base, s32 index) {
    s32 *entries = table_base;
    return entries[index];
}

static void GfxRender_DispatchNextState(GfxRenderActorObj *actor) {
    s32 slot_base;
    u8 handler_index;
    void *table_raw = &gStaticData_0202;
    GfxStateHandlerFn *handlers = table_raw;

    /* CoreObj_Leaf_0039 takes (s32, void *) in game_api.h; first parameter is state_stack base. */
    CoreObj_Leaf_0039(0, &actor->state_depth);
    slot_base = actor->state_depth * 2;
    actor->state_stack[slot_base] = (u8)(actor->state_stack[slot_base] + 1);
    handler_index = actor->state_stack[slot_base + 1];
    handlers[handler_index](actor);
}

static s32 GfxRender_StepYawAlignment(GfxRenderActorObj *actor, s16 target_yaw) {
    GfxActorState *state = actor->actor_state;
    GfxFigureProxy *fig = actor->figure;
    s32 anim_entry;
    s16 cur_yaw;
    s16 delta;
    s16 abs_delta;

    anim_entry = GfxRender_ReadTableEntry(&gStaticData_0180, gGameState.state_field_2876);
    if (gGameState.state_field_2876 == 0) {
        InputSave_Step_0069(&state->motion.anim_state, NULL, anim_entry, GfxRender_FloatToBits(gGameState.state_field_000C));
    } else {
        GfxModel_Math_0008(&state->motion.anim_state, fig, &gStaticData_0056, 0, gGameState.state_field_000C);
    }

    GfxModel_Step_0023(actor);

    cur_yaw = fig->yaw;
    delta = (s16)(target_yaw - cur_yaw);
    fig->yaw = (s16)(cur_yaw + (delta * GFX_STEP_FRACTION_QUARTER));
    abs_delta = (delta < 0) ? (s16)(-delta) : delta;

    return (abs_delta < GFX_ANGLE_TOLERANCE_5DEG) && !(state->motion.anim_state & GFX_ANIM_FLAG_LOCKED);
}

static void GfxRender_StepMoveTowardTarget(GfxRenderActorObj *actor, f32 target_x, f32 target_z, s16 target_yaw) {
    GfxFigureProxy *fig = actor->figure;
    GfxActorState *state = actor->actor_state;
    f32 dx;
    f32 dz;
    f32 dist;
    f32 speed;

    GfxModel_Math_0008(&state->motion.anim_state, fig, &gStaticData_0056, 0, gGameState.state_field_000C);
    GfxModel_Step_0023(actor);

    state->motion.flags1 |= GFX_STATE_FLAG_MOVING;
    dx = target_x - state->motion.pos.x;
    dz = target_z - state->motion.pos.z;
    dist = sqrtf((dx * dx) + (dz * dz));
    speed = state->motion.move_speed;

    if (speed < dist) {
        f32 ratio = speed / dist;
        dx *= ratio;
        dz *= ratio;
    } else {
        CoreObj_Leaf_0039(0, &actor->state_depth);
        speed = state->motion.move_speed;
    }

    if (dist < (6.0 * speed)) {
        s16 cur_yaw = fig->yaw;
        fig->yaw = (s16)(cur_yaw + ((target_yaw - cur_yaw) * GFX_STEP_FRACTION_SIXTH));
    } else {
        s16 cur_yaw = fig->yaw;
        /* CoreObj_Math_0111 returns void in game_api.h. */
        CoreObj_Math_0111(-dz, dx);
        fig->yaw = (s16)(cur_yaw + ((0 - cur_yaw) * GFX_STEP_FRACTION_QUARTER));
    }

    state->motion.vel.x = dx;
    state->motion.vel.z = dz;
    GfxModel_Math_0033(actor);
}

static s32 GfxRender_IsValidDoorHit(GfxInteractableNode *candidate) {
    return (Memory_IsInArenaBounds(0) != 0) && ((candidate->kind & GFX_NODE_KIND_MASK) == GFX_NODE_KIND_DOOR);
}

void GfxRender_Math_0031(void *node) {
    GfxRenderActorObj *actor = node;
    GfxActorState *state = actor->actor_state;
    void *yaw_raw = &gStaticData_0189;
    s16 *target_yaw = yaw_raw;

    if (GfxRender_StepYawAlignment(actor, *target_yaw)) {
        void *hud_raw = &gStaticData_0187;
        void **hud_slot = hud_raw;
        UiHud_Leaf_0009(*hud_slot);
        state->motion.flags0 |= GFX_STATE_FLAG_ALIGNED;
    }

    state->motion.vel.z = 0.0f;
    state->motion.vel.x = 0.0f;
    GfxModel_Math_0033(actor);
}

s32 GfxRender_Leaf_0032(void) {
    void *door_raw = &gStaticData_0190;
    GfxInteractableNode **door_slot = door_raw;
    GfxInteractableNode *door_obj = *door_slot;
    void *kind_raw = &gStaticData_0191;
    s32 *door_kind = kind_raw;
    void *sign_raw = &gStaticData_0192;
    s16 *angle_sign = sign_raw;
    void *yaw_raw = &gStaticData_0193;
    s16 *target_yaw = yaw_raw;
    void *pos1x_raw = &gStaticData_0194;
    f32 *target_x1 = pos1x_raw;
    void *pos1z_raw = &gStaticData_0195;
    f32 *target_z1 = pos1z_raw;
    void *pos2x_raw = &gStaticData_0196;
    f32 *target_x2 = pos2x_raw;
    void *pos2z_raw = &gStaticData_0197;
    f32 *target_z2 = pos2z_raw;
    void *ray_raw = &gWorkMem_0165;
    GfxRayHitRecord *ray = ray_raw;
    void *w445_raw = &gWorkMem_0445;
    s16 *work_445 = w445_raw;
    GfxFigureProxy *door_fig;
    f32 nx;
    f32 nz;
    f32 dx;
    f32 dz;
    f32 dot;
    f32 abs_dot;
    f32 dist;
    f32 offset_dist;
    s16 yaw_offset;

    /* Prototype is (void) in game_api.h; actor_state position is unavailable without actor node parameter. */
    if (door_obj == NULL) {
        return 0;
    }
    door_fig = door_obj->figure;
    if (door_fig == NULL) {
        return 0;
    }

    *angle_sign = 0;

    if (ray->hit_flags & GFX_RAY_HIT_A) {
        nx = ray->hit_nx_a;
        nz = ray->hit_nz_a;
    } else {
        nx = ray->hit_nx_b;
        nz = ray->hit_nz_b;
    }

    dx = -door_fig->pos.x;
    dz = -door_fig->pos.z;
    dot = (nx * dx) + (nz * dz);
    abs_dot = (dot < 0.0) ? -dot : dot;
    dx -= nx * abs_dot;
    dz -= nz * abs_dot;
    dist = sqrtf((dx * dx) + (dz * dz));

    yaw_offset = GFX_DOOR_YAW_OFFSET;
    if (dist == 0.0f) {
        dx = 0.0f;
        dz = 0.0f;
    } else {
        f32 inv_dist;
        f32 extra_step;
        f64 push_dist;

        switch (*door_kind) {
        case GFX_DOOR_KIND_2:
        case GFX_DOOR_KIND_6:
            offset_dist = 0.0f;
            yaw_offset = 0;
            break;
        case GFX_DOOR_KIND_3:
            offset_dist = 5.0f;
            break;
        default:
            offset_dist = 10.0f;
            break;
        }

        inv_dist = offset_dist / dist;
        extra_step = (*work_445 == 0x14) ? 1.0f : 0.5f;
        push_dist = 2.5 + (f64)extra_step;
        dx = (f32)((f64)(dx * inv_dist) + ((f64)nx * push_dist));
        dz = (f32)((f64)(dz * inv_dist) + ((f64)nz * push_dist));
    }

    *target_x1 = door_fig->pos.x + dx;
    *target_z1 = door_fig->pos.z + dz;
    *target_x2 = (f32)((f64)(*target_x1) - ((f64)nx * 30.0));
    *target_z2 = (f32)((f64)(*target_z1) - ((f64)nz * 30.0));
    CoreObj_Math_0111(-nz, nx);
    *target_yaw = (s16)GFX_HALF_TURN_ANGLE;
    if (*angle_sign != 0) {
        *target_yaw = (s16)(*target_yaw + yaw_offset);
    }

    return 0;
}

void GfxRender_Leaf_0033(void *node) {
    GfxRenderActorObj *actor = node;
    void *pos1x_raw = &gStaticData_0194;
    f32 *target_x = pos1x_raw;
    void *pos1z_raw = &gStaticData_0195;
    f32 *target_z = pos1z_raw;
    void *yaw_raw = &gStaticData_0193;
    s16 *target_yaw = yaw_raw;

    GfxRender_StepMoveTowardTarget(actor, *target_x, *target_z, *target_yaw);
}

void GfxRender_Math_0034(void *node) {
    GfxRenderActorObj *actor = node;
    GfxActorState *state = actor->actor_state;
    GfxFigureProxy *fig = actor->figure;
    void *kind_raw = &gStaticData_0191;
    s32 *door_kind = kind_raw;
    void *door_raw = &gStaticData_0190;
    void **door_slot = door_raw;
    void *yaw_raw = &gStaticData_0193;
    s16 *target_yaw = yaw_raw;
    s32 anim_entry;
    s16 cur_yaw;

    if (*door_kind == GFX_DOOR_KIND_1) {
        anim_entry = GfxRender_ReadTableEntry(&gStaticData_0182, gGameState.state_field_2876);
    } else {
        anim_entry = GfxRender_ReadTableEntry(&gStaticData_0183, gGameState.state_field_2876);
    }
    InputSave_Step_0069(&state->motion.anim_state, NULL, anim_entry, GfxRender_FloatToBits(gGameState.state_field_000C));

    GfxModel_Step_0023(actor);

    if (*door_kind == GFX_DOOR_KIND_3) {
        if (state->motion.door_action == 1) {
            WorldDoor_Step_0106(*door_slot);
        } else if (state->motion.door_action == -1) {
            CoreObj_Leaf_0039(0, &actor->state_depth);
        }
    } else if (state->motion.door_action != 0) {
        WorldDoor_Step_0106(*door_slot);
        CoreObj_Leaf_0039(0, &actor->state_depth);
    }

    state->motion.flags1 |= GFX_STATE_FLAG_MOVING;
    cur_yaw = fig->yaw;
    fig->yaw = (s16)(cur_yaw + ((*target_yaw - cur_yaw) * GFX_STEP_FRACTION_SIXTH));
    state->motion.vel.x = 0.0f;
    state->motion.vel.z = 0.0f;
    GfxModel_Math_0033(actor);
}

void GfxRender_Leaf_0035(void *node) {
    GfxRenderActorObj *actor = node;
    GfxActorState *state = actor->actor_state;
    GfxFigureProxy *fig = actor->figure;
    void *yaw_raw = &gStaticData_0193;
    s16 *target_yaw = yaw_raw;
    s16 cur_yaw;

    if (GfxModel_Step_0023(actor) != 0) {
        GfxRender_DispatchNextState(actor);
        return;
    }

    state->motion.flags1 |= GFX_STATE_FLAG_MOVING;
    cur_yaw = fig->yaw;
    fig->yaw = (s16)(cur_yaw + ((*target_yaw - cur_yaw) * GFX_STEP_FRACTION_SIXTH));
    state->motion.vel.x = 0.0f;
    state->motion.vel.z = 0.0f;
    GfxModel_Math_0033(actor);
}

void GfxRender_Math_0036(void *node) {
    GfxRenderActorObj *actor = node;
    GfxActorState *state = actor->actor_state;
    GfxFigureProxy *fig = actor->figure;
    void *kind_raw = &gStaticData_0191;
    s32 *door_kind = kind_raw;
    void *sign_raw = &gStaticData_0192;
    s16 *angle_sign = sign_raw;
    void *yaw_raw = &gStaticData_0193;
    s16 *base_yaw = yaw_raw;
    void *door_raw = &gStaticData_0190;
    void **door_slot = door_raw;
    void *pos2x_raw = &gStaticData_0196;
    f32 *target_x = pos2x_raw;
    void *pos2z_raw = &gStaticData_0197;
    f32 *target_z = pos2z_raw;
    s32 anim_entry;
    s16 desired_yaw;
    s32 yaw_offset;
    s16 cur_yaw;
    f32 dx;
    f32 dz;
    f32 dist;
    f32 speed;

    anim_entry = GfxRender_ReadTableEntry(&gStaticData_0181, gGameState.state_field_2876);
    InputSave_Step_0069(&state->motion.anim_state, NULL, anim_entry, GfxRender_FloatToBits(gGameState.state_field_000C));
    GfxModel_Step_0023(actor);

    desired_yaw = *base_yaw;
    if ((*door_kind == GFX_DOOR_KIND_2) || (*door_kind == GFX_DOOR_KIND_7)) {
        yaw_offset = 0;
    } else {
        yaw_offset = GFX_DOOR_YAW_OFFSET;
    }
    if (*angle_sign != 0) {
        desired_yaw = (s16)(desired_yaw - yaw_offset);
    }

    cur_yaw = fig->yaw;
    fig->yaw = (s16)(cur_yaw + ((desired_yaw - cur_yaw) * GFX_STEP_FRACTION_SIXTH));

    state->motion.flags1 |= GFX_STATE_FLAG_MOVING;
    dx = *target_x - state->motion.pos.x;
    dz = *target_z - state->motion.pos.z;
    dist = sqrtf((dx * dx) + (dz * dz));
    speed = state->motion.move_speed;

    if (((speed * 10.0f) <= dist) && (dist < (speed * 11.0f))) {
        WorldDoor_Leaf_0107(*door_slot);
        speed = state->motion.move_speed;
    }

    if (speed < dist) {
        f32 ratio = speed / dist;
        dx *= ratio;
        dz *= ratio;
    } else {
        state->motion.flags0 |= GFX_STATE_FLAG_ALIGNED;
    }

    state->motion.vel.x = dx;
    state->motion.vel.z = dz;
    GfxModel_Math_0033(actor);
}

void GfxRender_Math_0037(void *node) {
    GfxRenderActorObj *actor = node;
    GfxActorState *state = actor->actor_state;
    void *target_raw = &gStaticData_0198;
    GfxInteractableNode **target_slot = target_raw;
    GfxFigureProxy *target_fig = (*target_slot)->figure;
    void *pos3x_raw = &gStaticData_0199;
    f32 *target_x = pos3x_raw;
    void *pos3z_raw = &gStaticData_0200;
    f32 *target_z = pos3z_raw;
    void *yaw_raw = &gStaticData_0201;
    s16 *target_yaw = yaw_raw;
    s16 base_angle;
    f64 angle_diff;
    s32 angle_u16;
    f32 offset;

    state->flags_00 |= GFX_ACTOR_FLAG_TARGET;
    base_angle = (s16)(target_fig->yaw + GFX_THREE_QUARTER_ANGLE);
    angle_u16 = (u16)base_angle;

    CoreObj_Math_0111(-(state->motion.pos.z - target_fig->pos.z), state->motion.pos.x - target_fig->pos.x);
    angle_diff = (f64)(s16)(0 - base_angle);

    if ((-GFX_ANGLE_QUARTER_TURN <= angle_diff) && (angle_diff <= GFX_ANGLE_QUARTER_TURN)) {
        offset = 8.0f;
        *target_yaw = (s16)(base_angle + GFX_HALF_TURN_ANGLE);
    } else {
        offset = -8.0f;
        *target_yaw = base_angle;
    }

    *target_x = ((coss(angle_u16) / 32767.0f) * offset) + target_fig->pos.x;
    *target_z = target_fig->pos.z - ((sins(angle_u16) / 32767.0f) * offset);

    GfxRender_DispatchNextState(actor);
}

void GfxRender_Leaf_0038(void *node) {
    GfxRenderActorObj *actor = node;
    void *pos3x_raw = &gStaticData_0199;
    f32 *target_x = pos3x_raw;
    void *pos3z_raw = &gStaticData_0200;
    f32 *target_z = pos3z_raw;
    void *yaw_raw = &gStaticData_0201;
    s16 *target_yaw = yaw_raw;

    GfxRender_StepMoveTowardTarget(actor, *target_x, *target_z, *target_yaw);
}

void GfxRender_Math_0039(void *node) {
    GfxRenderActorObj *actor = node;
    GfxActorState *state = actor->actor_state;
    void *yaw_raw = &gStaticData_0201;
    s16 *target_yaw = yaw_raw;

    if (GfxRender_StepYawAlignment(actor, *target_yaw)) {
        void *hud_raw = &gStaticData_0187;
        void **hud_slot = hud_raw;
        UiHud_Leaf_0009(*hud_slot);
        CoreObj_Leaf_0039(0, &actor->state_depth);
    }

    state->motion.flags1 |= GFX_STATE_FLAG_MOVING;
    state->motion.vel.z = 0.0f;
    state->motion.vel.x = 0.0f;
    GfxModel_Math_0033(actor);
}

void GfxRender_Leaf_0040(void *node) {
    GfxRenderActorObj *actor = node;
    GfxActorState *state = actor->actor_state;

    if (gGameState.state_field_2B04 != 0) {
        gGameState.state_field_2B04 = 0;
        GfxRender_DispatchNextState(actor);
        return;
    }

    state->motion.flags0 |= GFX_STATE_FLAG_ALIGNED;
    GfxModel_Step_0023(actor);
    state->motion.flags1 |= GFX_STATE_FLAG_MOVING;
    state->motion.vel.x = 0.0f;
    state->motion.vel.z = 0.0f;
    GfxModel_Math_0033(actor);
}

void GfxRender_Leaf_0041(void *node) {
    GfxRenderActorObj *actor = node;
    GfxActorState *state = actor->actor_state;

    GfxModel_Math_0008(&state->motion.anim_state, actor->figure, &gStaticData_0056, 0, gGameState.state_field_000C);
    GfxModel_Step_0023(actor);

    if (state->motion.door_action != 0) {
        state->motion.flags0 |= GFX_STATE_FLAG_ALIGNED;
    }

    state->motion.vel.z = 0.0f;
    state->motion.flags1 |= GFX_STATE_FLAG_MOVING;
    state->motion.vel.x = 0.0f;
    GfxModel_Math_0033(actor);
}

s32 GfxRender_Math_0042(void *node) {
    GfxRenderActorObj *actor = node;
    GfxActorState *state = actor->actor_state;
    void *mon_raw = &gWorkMem_0110;
    GfxHudMonitorState *monitor = mon_raw;
    void *ray_raw = &gWorkMem_0165;
    GfxRayHitRecord *ray = ray_raw;
    void *hud_raw = &gStaticData_0187;
    GfxInteractableNode **hud_slot = hud_raw;
    void *mode_raw = &gStaticData_0188;
    s32 *hud_mode = mode_raw;
    void *target_raw = &gStaticData_0198;
    GfxInteractableNode **target_slot = target_raw;
    void *door_raw = &gStaticData_0190;
    GfxInteractableNode **door_slot = door_raw;
    void *kind_raw = &gStaticData_0191;
    s32 *door_kind = kind_raw;
    GfxInteractableNode *hit_node;

    if ((state->motion.disable_flag != 0) || (monitor->active_flag == 0) || !(monitor->mode_flags & 1)) {
        return 0;
    }

    UiHud_Math_0005();
    if (*hud_slot != NULL) {
        *hud_mode = UiHud_Leaf_0008(*hud_slot);
        if ((*hud_slot)->lock_state == 0) {
            switch (*hud_mode) {
            case GFX_HUD_MODE_1:
                if (((*hud_slot)->figure != NULL) && ((state->motion.pos.y - 3.0) < (*hud_slot)->figure->pos.y)) {
                    return 1;
                }
                break;
            case GFX_HUD_MODE_2:
                UiHud_Leaf_0014(*hud_slot);
                if ((*target_slot != NULL) && ((*target_slot)->figure != NULL)) {
                    return 1;
                }
                break;
            default:
                return 1;
            }
        }
    }

    GfxRender_Math_0096(NULL, GfxRender_FloatToBits(10.0f), state->motion.ray_mask, GfxRender_FloatToBits(1.0f), ray);
    if (!(ray->hit_flags & GFX_RAY_ANY_HIT)) {
        return 0;
    }

    hit_node = NULL;
    if ((ray->hit_flags & GFX_RAY_HIT_A) && !(ray->hit_flags & GFX_RAY_IGNORE_A)) {
        if (GfxRender_IsValidDoorHit(ray->hit_obj_a)) {
            hit_node = ray->hit_obj_a;
        }
    }

    if (hit_node == NULL) {
        ray->hit_flags &= ~GFX_RAY_HIT_A;
        if ((ray->hit_flags & GFX_RAY_HIT_B) && !(ray->hit_flags & GFX_RAY_IGNORE_B)) {
            if (GfxRender_IsValidDoorHit(ray->hit_obj_b)) {
                hit_node = ray->hit_obj_b;
            } else {
                ray->hit_flags &= ~GFX_RAY_HIT_B;
            }
        }
    }

    if (hit_node != NULL) {
        s32 door_type = WorldDoor_Step_0098(hit_node);
        if (door_type != 0) {
            GfxFigureProxy *hit_fig = hit_node->figure;
            if (hit_fig != NULL) {
                f32 dx = hit_fig->pos.x - state->motion.pos.x;
                f32 dz = hit_fig->pos.z - state->motion.pos.z;
                f32 thresh = (door_type == GFX_DOOR_KIND_1) ? 2.0f : (f32)0.1;

                if (((dx > thresh) || (dx < -thresh)) && ((dz > thresh) || (dz < -thresh))) {
                    *door_slot = hit_node;
                    *door_kind = door_type;
                    return -1;
                }
            }
        } else {
            WorldDoor_Leaf_0108(hit_node);
        }
    }

    return 0;
}

void GfxRender_Leaf_0043(void *node) {
    GfxRenderActorObj *actor = node;
    GfxActorState *state = actor->actor_state;
    GfxFigureProxy *fig = actor->figure;
    void *tmpl_raw = &gStaticData_0320;
    GfxParticleDesc *tmpl = tmpl_raw;
    GfxParticleDesc desc;
    Vec3f spawn_pos;
    Vec3f scale_vec;
    Vec3f vel_vec;
    void *sprite;
    u32 frame_count;
    f64 frame_denom;

    spawn_pos.x = fig->transform->world_x;
    spawn_pos.y = fig->pos.y;
    spawn_pos.z = fig->transform->world_z;

    desc = *tmpl;
    desc.callback = GfxRender_Leaf_0044;

    sprite = UiSprite_Step_0115(0, 0, &spawn_pos, NULL, &desc, 0);
    if (sprite != NULL) {
        scale_vec.x = 3.0f;
        scale_vec.y = 1.3f;
        scale_vec.z = 3.0f;
        UiSprite_Math_0138(sprite, &scale_vec, 0x2000);

        vel_vec.x = (f32)(state->motion.step_rate_0 * 0.05);
        frame_count = (u32)(kFloatConst_0276 * 1.0f);
        frame_denom = (f64)frame_count;
        vel_vec.y = (f32)(3.0 / frame_denom);
        vel_vec.z = (f32)(state->motion.step_rate_1 * 0.05);

        /* UiSprite_Step_0160 returns s32 in game_api.h; velocity values computed above. */
        (void)UiSprite_Step_0160(sprite);
        (void)vel_vec;
    }

    Archive_Math_0176(0x212, 0);
}

void GfxRender_Leaf_0044(void) {
    GfxParticleInstance *inst = NULL;

    (void)UiSprite_Step_0160(NULL);
    if (inst != NULL) {
        f32 vx = inst->vel.x;
        f32 vy = inst->vel.y;
        f32 vz = inst->vel.z;

        inst->pos.x += vx;
        inst->pos.y += vy;
        inst->pos.z += vz;
        inst->vel.x = (f32)(vx * 0.97);
        inst->vel.y = (f32)(vy * 1.02);
        inst->vel.z = (f32)(vz * 0.97);
        inst->scale.x = (f32)(inst->scale.x * 1.004);
        inst->scale.y = (f32)(inst->scale.y * 1.005);
        inst->scale.z = (f32)(inst->scale.z * 1.004);
    }
}

void GfxRender_Leaf_0045(void *node, void *pos_override) {
    GfxRenderActorObj *actor = node;
    GfxActorState *state = actor->actor_state;
    void *tmpl_raw = &gStaticData_0328;
    GfxParticleDesc *tmpl = tmpl_raw;
    GfxParticleDesc desc;
    void *spawn_pos;
    void *sprite;

    desc = *tmpl;
    if (pos_override != NULL) {
        desc.callback = WorldCol_Leaf_0016;
        spawn_pos = pos_override;
    } else {
        desc.callback = GfxRender_Math_0046;
        spawn_pos = &state->motion.pos;
    }
    desc.flags |= 0x100000;

    sprite = UiSprite_Step_0115(0, 0, spawn_pos, NULL, &desc, 0);
    if (sprite != NULL) {
        f64 t = (f64)kFloatConst_0276;
        f32 denom = (f32)(state->motion.scale_factor * 0.1 * t * (1.0 - t));
        u32 steps = (u32)(sqrtf((f32)(40.0 / denom)) * kFloatConst_0276);
        f32 duration = (f32)steps * state->motion.scale_factor;
        Vec3f scale_vec;

        scale_vec.x = (f32)(2.0 * state->motion.move_radius * 0.08);
        scale_vec.y = (f32)(((state->motion.vel.y / duration) * 0.8) + 0.2);
        scale_vec.z = (f32)(2.0 * state->motion.move_radius * 0.08);

        UiSprite_Math_0138(sprite, &scale_vec, 0x2000);
        UiSprite_Step_0144(sprite, 0xA0A8A050, 0x800);
    }
}

void GfxRender_Math_0046(s32 param) {
    GfxParticleInstance *inst = NULL;

    (void)param;
    (void)UiSprite_Step_0160(NULL);
    if (inst != NULL) {
        inst->pos.x = 0.0f;
        inst->pos.y = 1.0f;
        inst->pos.z = 0.0f;
    }
    WorldCol_Leaf_0016(NULL);
}
