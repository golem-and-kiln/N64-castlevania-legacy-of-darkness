/* Scene-node motion interpolation, sprite hierarchy updates, and angle/circle math helpers. */

#include <string.h>
#include "game_api.h"
#include "ui/sprite_and_hud_core.h"

#define UI_MOTION_FLAG_USE_WORLD_POS 0x40000000U
#define UI_MOTION_FLAG_LOCKED        0x00020000U
#define UI_MOTION_FLAG_FREEZE_ROT    0x00010000U
#define UI_MOTION_FLAG_HIDE_ON_STOP  0x00008000U
#define UI_MOTION_FLAG_FORCE_HIDE    0x00004000U
#define UI_MOTION_FLAG_NO_DURATION   0x04000000U
#define UI_MOTION_FLAG_ROT_FLIP      0x00000008U
#define UI_MOTION_FLAG_ROT_Z_BIAS    0x00000004U
#define UI_MOTION_FLAG_ROT_X_BIAS    0x00000002U
#define UI_MOTION_FLAG_ROT_BIAS_MASK (UI_MOTION_FLAG_ROT_X_BIAS | UI_MOTION_FLAG_ROT_Z_BIAS)

#define UI_STATE_FLAG_BIT28 0x10000000U
#define UI_STATE_FLAG_BIT27 0x08000000U

#define UI_SCENE_FLAG_STOP_SIBLINGS 0x0800
#define UI_SPRITE_NODE_TYPE_MOTION  0x0101
#define UI_SPRITE_NODE_FLAG_ACTIVE  0x1000U

#define UI_MOTION_DEFAULT_STEPS     30
#define UI_MOTION_DEFAULT_GRAVITY   (-0.112643674f)
#define UI_MOTION_DEFAULT_SPEED     2.0f
#define UI_ROT_BIAS_QUARTER_TURN    0x4000

static s32 UiSprite_CircleIntersect(f32 x1, f32 y1, f32 r1, f32 x2, f32 y2, f32 r2,
                                    s32 far_ret, s32 inside_ret, s32 *out_status, s16 *out_angle) {
    f32 dx = x1 - x2;
    f32 dy = y1 - y2;
    f32 dist = __osSdkHelper_118((dx * dx) + (dy * dy));
    f32 r1_sq;
    f32 x_proj;
    f32 y_proj;

    if ((r1 + r2) < dist) {
        *out_status = far_ret;
        return 0;
    }
    if (r1 <= r2) {
        if ((r1 + dist) <= r2) {
            *out_status = inside_ret;
            return 0;
        }
    } else if ((r2 + dist) < r1) {
        *out_status = -1;
        return 0;
    }

    r1_sq = r1 * r1;
    x_proj = ((((r2 * r2) - r1_sq) - (dist * dist)) / ((2.0f * r1) * dist)) * r1;
    y_proj = __osSdkHelper_118(r1_sq - (x_proj * x_proj));
    *out_angle = CoreObj_Math_0112(y_proj, x_proj);
    return 1;
}

static s32 UiSprite_StepAngleToward(u16 cur_angle, u16 max_step, s16 target_angle) {
    s32 wrapped = ((target_angle - (s32)cur_angle) + 0x8000) & 0xFFFF;
    s32 delta = wrapped - 0x8000;
    s32 step = delta;

    if ((u32)(max_step * 2U) < (u32)((s32)max_step + delta)) {
        s32 sign = (delta >= 0) ? 1 : -1;
        step = sign * (s32)max_step;
    }
    return ((s32)cur_angle + step) & 0xFFFF;
}

static s32 UiSprite_IsAngleWithinTolerance(u16 cur_angle, u16 tolerance, s16 target_angle) {
    s32 diff = ((target_angle - (s32)cur_angle) + (s32)tolerance) & 0xFFFF;
    return ((s32)(tolerance * 2U) >= diff) & 0xFF;
}

s32 UiSprite_Step_0001(void *node_ptr) {
    UiSpriteNode *node = node_ptr;
    UiMotionCtrl *ctrl = node->ctrl;
    UiSceneNode *scene = ctrl->scene_node;
    s32 i;
    s32 bias;

    if (!(ctrl->flags & UI_MOTION_FLAG_USE_WORLD_POS)) {
        scene->world_rot.x = ctrl->rot[0];
        scene->world_rot.y = ctrl->rot[1];
        scene->world_rot.z = ctrl->rot[2];
        if (GfxVfx_Math_0191(ctrl, scene) == 0) {
            node->callback(node);
        }
    } else {
        Archive_Leaf_0097(&scene->world_pos, &ctrl->offset_60);
        scene->world_rot.x = ctrl->rot[0];
        scene->world_rot.y = ctrl->rot[1];
        scene->world_rot.z = ctrl->rot[2];
        if (!(ctrl->flags & UI_MOTION_FLAG_LOCKED)) {
            if (GfxVfx_Math_0191(ctrl, scene) == 0) {
                ctrl->flags |= UI_MOTION_FLAG_LOCKED;
                if (ctrl->lock_flag != NULL) {
                    Flags_SetHighBit16(ctrl->lock_flag);
                    ctrl->lock_flag = NULL;
                }
                if (ctrl->flags & UI_MOTION_FLAG_HIDE_ON_STOP) {
                    scene->flags = (s16)((u16)scene->flags | CVL_FLAG_HIGH_BIT16);
                }
            }
        }
        if (ctrl->flags & UI_MOTION_FLAG_FORCE_HIDE) {
            scene->flags = (s16)((u16)scene->flags | CVL_FLAG_HIGH_BIT16);
        }
        Archive_Leaf_0097(&ctrl->offset_60, &scene->world_pos);
        ctrl->rot[0] = scene->world_rot.x;
        ctrl->rot[1] = scene->world_rot.y;
        ctrl->rot[2] = scene->world_rot.z;
    }

    if (!(ctrl->flags & UI_MOTION_FLAG_FREEZE_ROT)) {
        if ((ctrl->state_flags & UI_STATE_FLAG_BIT28) && (ctrl->state_flags & UI_STATE_FLAG_BIT27)) {
            ctrl->rot_vel[2] = 0;
            ctrl->rot_vel[1] = 0;
            ctrl->rot_vel[0] = 0;
        }
    }

    ctrl->rot[0] += ctrl->rot_vel[0];
    ctrl->rot[1] += ctrl->rot_vel[1];
    ctrl->rot[2] += ctrl->rot_vel[2];

    for (i = 0; i < 3; i++) {
        s16 target = ctrl->rot_target[i];
        if (target != 0) {
            s16 vel = ctrl->rot_vel[i];
            if (vel != 0) {
                s32 dist = ctrl->rot[i] - target;
                s32 abs_vel = vel;
                if (dist < 0) {
                    dist = -dist;
                }
                if (abs_vel < 0) {
                    abs_vel = -abs_vel;
                }
                if (abs_vel >= dist) {
                    ctrl->rot_vel[i] = 0;
                    ctrl->rot_target[i] = 0;
                }
            }
        }
    }

    if (ctrl->flags & UI_MOTION_FLAG_ROT_BIAS_MASK) {
        bias = (ctrl->flags & UI_MOTION_FLAG_ROT_FLIP) ? -UI_ROT_BIAS_QUARTER_TURN : UI_ROT_BIAS_QUARTER_TURN;
        if (ctrl->flags & UI_MOTION_FLAG_ROT_X_BIAS) {
            scene->world_rot.x += (s16)bias;
        }
        if (ctrl->flags & UI_MOTION_FLAG_ROT_Z_BIAS) {
            scene->world_rot.z += (s16)bias;
        }
    }

    return 0;
}

void *UiSprite_Math_0002(void *pos_ptr, void *vel_ptr, f32 duration, s32 flags, s32 mode, f32 speed, void *scene_ptr, void *parent_ptr) {
    Vec3f *pos = pos_ptr;
    Vec3f *vel = vel_ptr;
    UiSpriteNode *parent = parent_ptr;
    UiSpriteNode *node;
    UiMotionCtrl *ctrl;

    node = ObjectNode_CreateChild(parent, UI_SPRITE_NODE_TYPE_MOTION);
    if (node == NULL) {
        return NULL;
    }

    ctrl = CoreObj_Step_0067(node, 0, sizeof(UiMotionCtrl), 0);
    if (ctrl == NULL) {
        parent->callback(parent);
        return NULL;
    }

    ctrl->flags |= CVL_FLAG_HIGH_BIT32;
    ctrl->owner_node = node;
    if (duration != 0.0f) {
        ctrl->duration = duration;
        ctrl->prev_callback = node->callback;
        node->callback = UiSprite_Step_0003;
    } else {
        ctrl->lock_flag = NULL;
        ctrl->flags |= UI_MOTION_FLAG_NO_DURATION;
    }

    ctrl->flags |= (u32)flags;
    ctrl->mode = (u8)mode;
    ctrl->speed = speed;
    Archive_Leaf_0097(&ctrl->cur_pos, vel);
    ctrl->step_mask = (u8)(u32)(pos->x + vel->y + vel->z);
    Archive_Leaf_0097(&ctrl->start_pos, pos);
    Archive_Leaf_0097(&ctrl->target_pos, pos);
    Archive_Leaf_0097(&ctrl->vel, pos);
    ctrl->axis_count = 3;
    ctrl->scene_node = scene_ptr;
    node->target = scene_ptr;
    node->flags |= UI_SPRITE_NODE_FLAG_ACTIVE;
    return node;
}

s32 UiSprite_Step_0003(void *node_ptr) {
    UiSpriteNode *node = node_ptr;
    UiMotionCtrl *ctrl = node->ctrl;

    if (ctrl->lock_flag != NULL) {
        Flags_SetHighBit16(ctrl->lock_flag);
    }
    return ctrl->prev_callback(node);
}

s32 UiSprite_Math_0004(void *vel_ptr, s32 duration_bits, s32 flags, s32 mode, f32 speed, void *scene_ptr, void *parent_ptr) {
    UiSceneNode *scene = scene_ptr;
    Vec3f local_pos;
    Vec3s local_rot;
    f32 duration = 0.0f;
    f32 scale_factor = 0.0f;
    UiSpriteNode *node;
    s32 result = 0;

    CoreObj_Math_0089(&scene->local_vec, &local_pos, &local_rot);
    memcpy(&duration, &duration_bits, sizeof(duration));
    node = UiSprite_Math_0002(&local_pos, vel_ptr, duration, flags, mode, speed, scene, parent_ptr);
    if (node != NULL) {
        UiMotionCtrl *ctrl = node->ctrl;
        memcpy(&scale_factor, &gStaticData_0976, sizeof(scale_factor));
        node->target = NULL;
        scene->owner_link = NULL;
        scene->scale.x *= scale_factor;
        scene->scale.y *= scale_factor;
        scene->scale.z *= scale_factor;
        ctrl->flags |= UI_MOTION_FLAG_USE_WORLD_POS;
        Archive_Leaf_0097(&ctrl->offset_60, &local_pos);
        ctrl->rot[0] = local_rot.x;
        ctrl->rot[1] = local_rot.y;
        ctrl->rot[2] = local_rot.z;
    }

    memcpy(&result, &node, sizeof(result));
    return result;
}

void UiSprite_Step_0005(void *node_ptr, s32 speed_bits, s32 flags, void *parent_ptr) {
    Vec3f dir_vec;
    f32 speed = 0.0f;

    GfxVfx_Leaf_0192(&dir_vec, parent_ptr);
    memcpy(&speed, &speed_bits, sizeof(speed));
    UiSprite_Step_0006(node_ptr, &dir_vec, speed, flags, parent_ptr);
}

void UiSprite_Step_0006(void *scene_ptr, void *dir_ptr, f32 speed, s32 flags, void *parent_ptr) {
    UiSceneNode *cur = scene_ptr;
    s32 parent_bits = 0;

    if ((cur == NULL) || (cur->flags < 0)) {
        return;
    }

    memcpy(&parent_bits, &parent_ptr, sizeof(parent_bits));
    do {
        UiSprite_Math_0008(cur, dir_ptr, speed, flags, parent_bits);
        if (cur->first_child != NULL) {
            UiSprite_Step_0006(cur->first_child, dir_ptr, speed, flags, parent_ptr);
        }
        if (cur->flags & UI_SCENE_FLAG_STOP_SIBLINGS) {
            break;
        }
        cur = cur->next_sibling;
    } while ((cur != NULL) && (((u16)cur->flags & CVL_FLAG_HIGH_BIT16) == 0));
}

s32 UiSprite_Math_0007(void *scene_ptr, void *dir_ptr, f32 speed, f32 gravity, f32 duration, s32 flags, s32 mode, void *parent_ptr) {
    UiSceneNode *scene = scene_ptr;
    Vec3f vel;
    s32 gravity_bits = 0;

    Archive_Leaf_0096(&vel, &scene->offset_pos, dir_ptr);
    Archive_Math_0102(&vel, &vel);
    Archive_Leaf_0099(&vel, &vel, speed);
    memcpy(&gravity_bits, &gravity, sizeof(gravity_bits));
    return UiSprite_Math_0004(&vel, gravity_bits, flags, mode, duration, scene, parent_ptr);
}

s32 UiSprite_Math_0008(void *scene_ptr, void *dir_ptr, f32 duration, s32 flags, s32 parent_bits) {
    UiSceneNode *scene = scene_ptr;
    void *parent = NULL;

    if ((scene == NULL) || (scene->owner_link == NULL) || (scene->flags < 0)) {
        return 0;
    }

    memcpy(&parent, &parent_bits, sizeof(parent));
    return UiSprite_Math_0007(scene, dir_ptr, UI_MOTION_DEFAULT_SPEED, UI_MOTION_DEFAULT_GRAVITY, duration, flags, UI_MOTION_DEFAULT_STEPS, parent);
}

s32 UiSprite_Math_0009(void *scene_ptr, void *dir_ptr, f32 speed, f32 gravity, f32 duration, s32 flags, s32 mode, void *parent_ptr) {
    UiSceneNode *scene = scene_ptr;

    if ((scene == NULL) || (scene->owner_link == NULL) || (scene->flags < 0)) {
        return 0;
    }
    return UiSprite_Math_0007(scene, dir_ptr, speed, gravity, duration, flags, mode, parent_ptr);
}

s32 UiSprite_Math_0010(void *scene_ptr, void *dir_ptr, f32 speed, f32 gravity, f32 duration, s32 flags, s32 parent_bits) {
    void *parent = NULL;

    memcpy(&parent, &parent_bits, sizeof(parent));
    return UiSprite_Math_0009(scene_ptr, dir_ptr, speed, gravity, duration, flags, UI_MOTION_DEFAULT_STEPS, parent);
}

s32 UiSprite_Math_0011(void *scene_ptr, void *dir_ptr, f32 speed, f32 duration, s32 flags, void *parent_ptr) {
    UiSceneNode *scene = scene_ptr;

    if ((scene == NULL) || (scene->owner_link == NULL) || (scene->flags < 0)) {
        return 0;
    }
    return UiSprite_Math_0007(scene, dir_ptr, speed, UI_MOTION_DEFAULT_GRAVITY, duration, flags, UI_MOTION_DEFAULT_STEPS, parent_ptr);
}

void UiSprite_Leaf_0012(s32 unused) {
    (void)unused;
}

void UiSprite_Leaf_0013(s32 unused) {
    (void)unused;
}

void UiSprite_Leaf_0014(s32 unused) {
    (void)unused;
}

s16 UiSprite_Math_0015(void *scene_ptr, s32 unused1, s32 unused2, s32 unused3) {
    UiSceneNode *src = scene_ptr;
    UiSceneNode *target = NULL;

    (void)unused1;
    (void)unused2;
    (void)unused3;
    memcpy(&target, &gWorkMem_0460, sizeof(target));
    return CoreObj_Math_0112(target->world_pos.x - src->world_pos.x, target->world_pos.z - src->world_pos.z);
}

s16 UiSprite_Math_0016(void *scene_ptr) {
    UiSceneNode *src = scene_ptr;
    UiSceneNode *target = NULL;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 horiz_dist;

    memcpy(&target, &gWorkMem_0460, sizeof(target));
    dx = target->world_pos.x - src->world_pos.x;
    dz = target->world_pos.z - src->world_pos.z;
    dy = target->world_pos.y - src->world_pos.y;
    horiz_dist = __osSdkHelper_118((dx * dx) + (dz * dz));
    return CoreObj_Math_0112(horiz_dist, dy);
}

s16 UiSprite_Math_0017(f32 x1, f32 y1, f32 r1, f32 x2, f32 y2, f32 r2) {
    s32 status = 0;
    s16 angle = 0;

    if (!UiSprite_CircleIntersect(x1, y1, r1, x2, y2, r2, -1, 0x10000, &status, &angle)) {
        return (s16)status;
    }
    return angle;
}

s32 UiSprite_Math_0018(f32 x1, f32 y1, f32 r1, f32 x2, f32 y2, f32 r2) {
    s32 status = 0;
    s16 angle = 0;

    if (!UiSprite_CircleIntersect(x1, y1, r1, x2, y2, r2, 0x10000, -1, &status, &angle)) {
        return status;
    }
    return (-angle) & 0xFFFF;
}

s16 UiSprite_Math_0019(f32 x1, f32 y1, f32 x2, f32 y2) {
    return CoreObj_Math_0112(x2 - x1, y2 - y1);
}

s16 UiSprite_Math_0020(f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2) {
    f32 dx = x2 - x1;
    f32 dz = z2 - z1;
    f32 horiz_dist = __osSdkHelper_118((dx * dx) + (dz * dz));

    return CoreObj_Math_0112(horiz_dist, y2 - y1);
}

s16 UiSprite_Math_0021(f32 x1, f32 y1, f32 x2, f32 y2) {
    return CoreObj_Math_0112(x1 - x2, y1 - y2);
}

s32 UiSprite_Step_0022(u16 cur_angle, u16 max_step, f32 x1, f32 y1, f32 x2, f32 y2) {
    return UiSprite_StepAngleToward(cur_angle, max_step, UiSprite_Math_0019(x1, y1, x2, y2));
}

s32 UiSprite_Math_0023(u16 cur_angle, u16 max_step, f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2) {
    return UiSprite_StepAngleToward(cur_angle, max_step, UiSprite_Math_0020(x1, y1, z1, x2, y2, z2));
}

s32 UiSprite_Step_0024(u16 cur_angle, u16 tolerance, f32 x1, f32 y1, f32 x2, f32 y2) {
    return UiSprite_IsAngleWithinTolerance(cur_angle, tolerance, UiSprite_Math_0019(x1, y1, x2, y2));
}

s32 UiSprite_Math_0025(u16 cur_angle, u16 tolerance, f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2) {
    return UiSprite_IsAngleWithinTolerance(cur_angle, tolerance, UiSprite_Math_0020(x1, y1, z1, x2, y2, z2));
}

void UiSprite_Leaf_0026(void *block_ptr) {
    UiDualBufferBlock *block = block_ptr;
    u32 cur_slot = block->slot_index & 1U;
    u32 other_slot = cur_slot ^ 1U;

    block->slots[cur_slot].data[0] = block->slots[other_slot].data[0];
    block->slots[cur_slot].data[1] = block->slots[other_slot].data[1];
    block->slots[cur_slot].data[2] = block->slots[other_slot].data[2];
}
