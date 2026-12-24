/* Player collision ray helpers, HUD panel animation states, and camera-zone tracking routines. */

#include "game_api.h"
#include "player/player_common_zeta.h"

#define PLAYER_CAM_SCALE_1_12TH 0.0833333358f
#define PLAYER_CAM_SCALE_1_6TH 0.16666667f
#define PLAYER_CAM_SCALE_2_7THS 0.2857143f
#define PLAYER_CAM_SCALE_1_16TH 0.0625f
#define PLAYER_CAM_SCALE_1_8TH 0.125f
#define PLAYER_CAM_DEG_TO_PARAM 0.00999999978f
#define PLAYER_CAM_RAD_PER_SHORT 9.58738019e-05f
#define PLAYER_CAM_PI 3.14159265359
#define PLAYER_CAM_HALF_CIRCLE_DEG 180.0
#define PLAYER_PANEL_SCALE_STEP_X 0.13333337f
#define PLAYER_PANEL_SCALE_STEP_Y 0.666666687f
#define PLAYER_PANEL_SCALE_MAX_X 2.4000001f

static s32 player_f32_to_bits(f32 value) {
    s32 bits;

    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static f32 player_zone_dist_from_packed(u32 packed_params) {
    return (f32)(packed_params & 0xFFFFU) * PLAYER_CAM_DEG_TO_PARAM;
}

static f32 player_zone_pitch_from_packed(u32 packed_params) {
    s16 raw_deg = (s16)(packed_params >> 16);
    f64 deg = (f64)((f32)raw_deg * PLAYER_CAM_DEG_TO_PARAM);

    return (f32)((deg * PLAYER_CAM_PI) / PLAYER_CAM_HALF_CIRCLE_DEG);
}

static PlayerTargetActor *player_get_target_actor(void) {
    void *actor_raw = NULL;

    memcpy(&actor_raw, &gWorkMem_0460, sizeof(gWorkMem_0460));
    return actor_raw;
}

s32 PlayerCore_Math_0157(void *start_pos, void *end_pos) {
    PlayerRayHitPair hit_pair;
    Vec3f delta;
    f32 seg_len;
    s32 result;

    if ((GfxVfx_Math_0004(start_pos, end_pos, player_f32_to_bits(0.01f),
                          player_f32_to_bits(-0.01f), &hit_pair) & 0x40000000) != 0) {
        return 0;
    }
    if (PlayerCore_Step_0158(hit_pair.primary.surface, hit_pair.primary.object) == 0) {
        return 0;
    }
    seg_len = Archive_Step_0092(start_pos, &delta);
    result = 1;
    if (Archive_Math_0093(end_pos) < seg_len) {
        result = 0;
    }
    return result;
}

s32 PlayerCore_Step_0158(void *surface, void *object) {
    u16 *surface_flags = surface;

    if (surface_flags != NULL) {
        u32 surface_kind = *surface_flags & 0xFFU;

        if ((surface_kind == 4U) || (surface_kind == 0x29U) ||
            (surface_kind == 0x2AU) || (surface_kind == 0x2BU)) {
            return 0;
        }
        Memory_IsInArenaBounds(object);
        return 1;
    }
    return 0;
}

s32 PlayerCore_Math_0159(void *out_pos, void *ray_origin, f32 probe_dist) {
    PlayerRayHitPair hit_pair;
    Vec3f offset;
    void *zero_raw = &gStaticData_1639;
    const Vec3f *zero_vec = zero_raw;
    s32 eps_bits = player_f32_to_bits(PLAYER_CAM_DEG_TO_PARAM);
    s32 dist_bits = player_f32_to_bits(probe_dist);

    if ((GfxVfx_Math_0006(ray_origin, eps_bits, eps_bits, dist_bits, &hit_pair) & 0x40000000) == 0) {
        offset = *zero_vec;
        if (PlayerCore_Step_0158(hit_pair.primary.surface, hit_pair.primary.object) != 0) {
            f32 pen_primary = probe_dist - hit_pair.primary.dist;

            offset.x += hit_pair.primary.normal.x * pen_primary;
            offset.z += hit_pair.primary.normal.y * pen_primary;
            if (PlayerCore_Step_0158(hit_pair.secondary.surface, hit_pair.secondary.object) != 0) {
                f32 pen_secondary = probe_dist - hit_pair.secondary.dist;

                offset.x += hit_pair.secondary.normal.x * pen_secondary;
                offset.z += hit_pair.secondary.normal.y * pen_secondary;
            }
            Archive_Leaf_0097(out_pos, &offset);
            return 1;
        }
    }
    return 0;
}

void PlayerCore_Step_0160(void *node) {
    PlayerPanelNode *panel = node;
    s32 state = panel->state;

    if (state == 1) {
        PlayerCore_Leaf_0161(panel);
    } else if (state == 2) {
        PlayerCore_Leaf_0162(panel);
    } else if (state == 3) {
        PlayerCore_Step_0163(panel);
    }
}

void PlayerCore_Leaf_0161(void *node) {
    PlayerPanelNode *panel = node;

    panel->scale.x -= PLAYER_PANEL_SCALE_STEP_X;
    if (panel->scale.x < 2.0f) {
        panel->scale.x = 2.0f;
    }
    panel->scale.y += PLAYER_PANEL_SCALE_STEP_Y;
    if (panel->scale.y > 2.0f) {
        panel->scale.y = 2.0f;
    }
}

void PlayerCore_Leaf_0162(void *node) {
    PlayerPanelNode *panel = node;

    panel->scale.x += PLAYER_PANEL_SCALE_STEP_X;
    if (panel->scale.x > PLAYER_PANEL_SCALE_MAX_X) {
        panel->scale.x = PLAYER_PANEL_SCALE_MAX_X;
    }
    panel->scale.y -= PLAYER_PANEL_SCALE_STEP_Y;
    if (panel->scale.y < 0.0f) {
        panel->scale.y = 0.0f;
    }
}

void PlayerCore_Step_0163(void *node) {
    PlayerPanelNode *panel = node;

    switch (panel->step) {
    case PLAYER_PANEL_STEP_SHRINK:
        if (PlayerCore_Leaf_0172(panel) != 0) {
            panel->step += 1;
        } else {
            PlayerCore_Leaf_0162(panel);
        }
        break;
    case PLAYER_PANEL_STEP_SET_ASSET:
        PlayerCore_Leaf_0164(panel, panel->target_index);
        panel->step += 1;
        break;
    case PLAYER_PANEL_STEP_EXPAND:
        if (PlayerCore_Leaf_0171(panel) != 0) {
            panel->step += 1;
        } else {
            PlayerCore_Leaf_0161(panel);
        }
        break;
    case PLAYER_PANEL_STEP_FINISH:
        panel->state = 0;
        break;
    }
}

void PlayerCore_Leaf_0164(void *node, s32 index) {
    PlayerPanelNode *panel = node;
    void *table_raw = &gStaticData_1640;
    const u32 *asset_table = table_raw;

    panel->asset_offset = asset_table[index] & 0x0FFFFFFFU;
}

void *PlayerCore_Math_0165(void) {
    void *parent_obj = NULL;
    PlayerPanelNode *panel;

    memcpy(&parent_obj, gStaticData_1624, sizeof(u32));
    panel = CoreObj_Math_0131(0x10, parent_obj);
    if (panel != NULL) {
        panel->flags |= 0x0800U;
        panel->slot_id = -1;
        panel->pos.x = -95.0f;
        panel->pos.y = -95.0f;
        panel->scale.x = 2.0f;
        panel->scale.y = 2.0f;
        panel->pos.z = 0.0f;
        panel->scale.z = 1.0f;
        PlayerCore_Leaf_0166(panel, 1);
        PlayerCore_Leaf_0168(panel);
    }
    return panel;
}

void PlayerCore_Leaf_0166(void *node, s32 visible) {
    PlayerPanelNode *panel = node;

    if (visible != 0) {
        panel->kind_flags &= 0x7FFFU;
    } else {
        panel->kind_flags |= 0x8000U;
    }
}

s32 PlayerCore_Leaf_0167(void *node) {
    PlayerPanelNode *panel = node;

    return panel->state;
}

void PlayerCore_Leaf_0168(void *node) {
    PlayerPanelNode *panel = node;

    panel->state = 1;
}

void PlayerCore_Leaf_0169(void *node) {
    PlayerPanelNode *panel = node;

    panel->state = 2;
}

void PlayerCore_Leaf_0170(void *node, s32 target_index) {
    PlayerPanelNode *panel = node;

    panel->state = 3;
    panel->target_index = target_index;
    panel->step = 0;
}

s32 PlayerCore_Leaf_0171(void *node) {
    PlayerPanelNode *panel = node;
    s32 done = 0;

    if (panel->scale.x <= 2.0f) {
        done = 1;
    }
    if (done != 0) {
        done = 0;
        if (panel->scale.y >= 2.0f) {
            done = 1;
        }
    }
    return done;
}

s32 PlayerCore_Leaf_0172(void *node) {
    PlayerPanelNode *panel = node;
    s32 done = 0;

    if (panel->scale.x >= PLAYER_PANEL_SCALE_MAX_X) {
        done = 1;
    }
    if (done != 0) {
        done = 0;
        if (panel->scale.y <= 0.0f) {
            done = 1;
        }
    }
    return done;
}

void PlayerCore_Step_0173(void *node) {
    PlayerCommonZetaPlayerCamNode *cam_node = node;
    PlayerCommonZetaPlayerCamState *cam_state = cam_node->cam_state;
    Vec3f eye_step;

    if (Camera_Step_0015() != 0) {
        Camera_Math_0016(cam_node);
        Camera_Math_0019(cam_node);
    } else {
        if (Camera_Step_0012(cam_node, 0) != 0) {
            Camera_Leaf_0017(cam_node);
        }
        if (Camera_Leaf_0018(cam_node) != 0) {
            Camera_Math_0019(cam_node);
        }
    }
    Camera_Math_0013(cam_node, 0);
    Camera_Math_0100(cam_node, &gWorkMem_0375, 1);
    if (Camera_Math_0031() == 1) {
        Camera_Math_0032(cam_node, &gWorkMem_0375);
        Camera_Math_0033(cam_node, &gWorkMem_0375);
    } else {
        Camera_Math_0008(cam_node, player_f32_to_bits(PLAYER_CAM_SCALE_1_12TH),
                         player_f32_to_bits(PLAYER_CAM_SCALE_1_6TH));
    }
    Camera_Math_0034(cam_node, &gWorkMem_0375);
    PlayerCore_Math_0206(&cam_state->rot, &cam_state->offset, &cam_state->rot,
                         &cam_state->extra_vec, &gWorkMem_0375);
    if (Camera_Math_0031() == 0) {
        Camera_Math_0009(cam_node, PLAYER_CAM_SCALE_1_12TH, PLAYER_CAM_SCALE_1_6TH);
    }
    Archive_Leaf_0096(&eye_step, &cam_state->offset, &cam_state->eye);
    Archive_Step_0107(&eye_step);
    PlayerCore_Step_0095(cam_node, &eye_step);
}

void PlayerCore_Step_0174(void *node) {
    PlayerCommonZetaPlayerCamNode *cam_node = node;
    PlayerCommonZetaPlayerCamState *cam_state = cam_node->cam_state;
    Vec3f eye_step;

    if (PlayerCore_Leaf_0046(cam_node) != 0U) {
        Camera_Math_0006(&gWorkMem_0376);
    }
    if (Camera_Leaf_0088(cam_node, 7) == 0) {
        Camera_Math_0025(cam_node);
    }
    if (Camera_Step_0015() != 0) {
        Camera_Math_0016(cam_node);
        Camera_Math_0019(cam_node);
    } else {
        if (Camera_Step_0012(cam_node, 0) != 0) {
            Camera_Leaf_0017(cam_node);
        } else {
            Camera_Math_0029(cam_node);
            Camera_Math_0010(cam_node, player_f32_to_bits(0.4f));
        }
        if (Camera_Leaf_0018(cam_node) != 0) {
            Camera_Math_0019(cam_node);
        }
    }
    Camera_Math_0013(cam_node, 0);
    Camera_Math_0100(cam_node, &gWorkMem_0376, 0);
    if (Camera_Math_0031() == 1) {
        Camera_Math_0032(cam_node, &gWorkMem_0376);
        Camera_Math_0033(cam_node, &gWorkMem_0376);
    } else {
        Camera_Math_0008(cam_node, player_f32_to_bits(PLAYER_CAM_SCALE_1_12TH),
                         player_f32_to_bits(PLAYER_CAM_SCALE_1_6TH));
    }
    Camera_Math_0034(cam_node, &gWorkMem_0376);
    PlayerCore_Math_0206(&cam_state->rot, &cam_state->offset, &cam_state->rot,
                         &cam_state->extra_vec, &gWorkMem_0376);
    if (Camera_Math_0031() == 0) {
        Camera_Math_0009(cam_node, PLAYER_CAM_SCALE_1_12TH, PLAYER_CAM_SCALE_1_6TH);
    }
    Archive_Leaf_0096(&eye_step, &cam_state->offset, &cam_state->eye);
    Archive_Step_0107(&eye_step);
    PlayerCore_Step_0095(cam_node, &eye_step);
}

void PlayerCore_Math_0175(void *node) {
    PlayerCommonZetaPlayerCamNode *cam_node = node;
    PlayerCommonZetaPlayerCamState *cam_state = cam_node->cam_state;
    PlayerCamTarget *cam_target = cam_state->target;

    if (cam_target != NULL) {
        PlayerCamZone *zone = &cam_state->zones[cam_target->zone_index];
        Vec3f origin = zone->origin;
        Vec3f eye_step;

        Archive_Leaf_0096(&eye_step, &origin, &cam_state->eye);
        Archive_Leaf_0099(&eye_step, &eye_step, 0.045454547f);
        Archive_Step_0107(&eye_step);
        PlayerCore_Step_0095(cam_node, &eye_step);
        Camera_Math_0024(cam_node);
        Camera_Math_0025(cam_node);
        Camera_Math_0026(cam_node);
    }
}

void PlayerCore_Math_0176(void *node) {
    PlayerCommonZetaPlayerCamNode *cam_node = node;
    PlayerCommonZetaPlayerCamState *cam_state = cam_node->cam_state;
    PlayerCamTarget *cam_target = cam_state->target;

    if (cam_target != NULL) {
        PlayerCamZone *zone = &cam_state->zones[cam_target->zone_index];
        Vec3f origin = zone->origin;
        Vec3f target = zone->target;
        Vec3f step_vec;

        Archive_Leaf_0096(&step_vec, &origin, &cam_state->eye);
        Archive_Leaf_0099(&step_vec, &step_vec, PLAYER_CAM_SCALE_1_16TH);
        Archive_Leaf_0095(&cam_state->eye, &cam_state->eye, &step_vec);
        Archive_Leaf_0096(&step_vec, &target, &cam_state->look_at);
        Archive_Leaf_0099(&step_vec, &step_vec, PLAYER_CAM_SCALE_1_16TH);
        Archive_Leaf_0095(&step_vec, &cam_state->look_at, &step_vec);
        PlayerCore_Step_0043(cam_node, &step_vec);
        Camera_Math_0024(cam_node);
        Camera_Math_0025(cam_node);
        Camera_Math_0026(cam_node);
    }
}

void PlayerCore_Math_0177(void *node) {
    PlayerCommonZetaPlayerCamNode *cam_node = node;
    PlayerCommonZetaPlayerCamState *cam_state = cam_node->cam_state;
    PlayerCamTarget *cam_target = cam_state->target;

    if (cam_target != NULL) {
        PlayerCamZone *zone = &cam_state->zones[cam_target->zone_index];
        PlayerTargetActor *actor = player_get_target_actor();
        void *mode_raw = &gWorkMem_0445;
        const s16 *mode_flag = mode_raw;
        Vec3f origin = zone->origin;
        Vec3f target = zone->target;
        Vec3f actor_pos;
        Vec3f eye_delta;
        Vec3f look_delta;
        f32 height_offset = origin.y - target.y;

        Archive_Leaf_0097(&actor_pos, &actor->pos);
        actor_pos.y = (f32)((f64)actor_pos.y + 2.5);
        Archive_Leaf_0096(&eye_delta, &origin, &cam_state->eye);
        eye_delta.y = (actor_pos.y + height_offset) - cam_state->eye.y;
        if (*mode_flag == 0x14) {
            eye_delta.x *= PLAYER_CAM_SCALE_1_12TH;
            eye_delta.y *= 0.25f;
            eye_delta.z *= PLAYER_CAM_SCALE_1_12TH;
        } else {
            Archive_Leaf_0099(&eye_delta, &eye_delta, PLAYER_CAM_SCALE_1_6TH);
        }
        Archive_Leaf_0095(&cam_state->eye, &cam_state->eye, &eye_delta);
        Archive_Leaf_0096(&look_delta, &target, &cam_state->look_at);
        look_delta.y = actor_pos.y - cam_state->look_at.y;
        if (*mode_flag == 0x14) {
            look_delta.x *= PLAYER_CAM_SCALE_1_12TH;
            look_delta.y *= 0.25f;
            look_delta.z *= PLAYER_CAM_SCALE_1_12TH;
        } else {
            Archive_Leaf_0099(&look_delta, &look_delta, PLAYER_CAM_SCALE_1_6TH);
        }
        Archive_Leaf_0095(&look_delta, &cam_state->look_at, &look_delta);
        PlayerCore_Step_0043(cam_node, &look_delta);
        Camera_Math_0024(cam_node);
        Camera_Math_0025(cam_node);
        Camera_Math_0026(cam_node);
    }
}

void PlayerCore_Math_0178(void *node) {
    PlayerCommonZetaPlayerCamNode *cam_node = node;
    PlayerCommonZetaPlayerCamState *cam_state = cam_node->cam_state;
    PlayerCamTarget *cam_target = cam_state->target;

    if (cam_target != NULL) {
        PlayerCamZone *zone = &cam_state->zones[cam_target->zone_index];
        PlayerTargetActor *actor = player_get_target_actor();
        u32 packed = zone->packed_params;
        f32 dist = player_zone_dist_from_packed(packed);
        f32 pitch = player_zone_pitch_from_packed(packed);
        f32 yaw;
        Vec3f look_at;
        Vec3f eye_step;

        Archive_Leaf_0097(&look_at, &cam_state->look_at);
        PlayerCore_Leaf_0225(&cam_state->rot, dist);
        PlayerCore_Leaf_0217(&cam_state->rot, pitch);
        yaw = ((f32)actor->rot_y + 32768.0f) * PLAYER_CAM_RAD_PER_SHORT;
        PlayerCore_Leaf_0212(&cam_state->rot, yaw);
        PlayerCore_Math_0206(&look_at, &eye_step, &cam_state->rot, NULL, NULL);
        Archive_Leaf_0096(&eye_step, &eye_step, &cam_state->eye);
        Archive_Leaf_0099(&eye_step, &eye_step, 0.8333333f);
        Archive_Step_0107(&eye_step);
        PlayerCore_Step_0095(cam_node, &eye_step);
    }
}

void PlayerCore_Math_0179(void *node) {
    PlayerCommonZetaPlayerCamNode *cam_node = node;
    PlayerCommonZetaPlayerCamState *cam_state = cam_node->cam_state;
    PlayerCamTarget *cam_target = cam_state->target;

    if (cam_target != NULL) {
        PlayerCamZone *zone = &cam_state->zones[cam_target->zone_index];
        f32 dist = 0.0f;
        f32 pitch = 0.0f;
        f32 yaw;
        Vec3f origin;
        Vec3f target;
        Vec3f zone_dir;
        Vec3f cam_dir;
        Vec3f look_at;
        Vec3f eye_step;

        switch (zone->mode) {
        case PLAYER_CAM_ZONE_MODE_07:
            dist = player_zone_dist_from_packed(zone->packed_params);
            pitch = player_zone_pitch_from_packed(zone->packed_params);
            break;
        case PLAYER_CAM_ZONE_MODE_15:
            dist = 20.0f;
            pitch = 0.0f;
            break;
        }
        Archive_Leaf_0097(&origin, &zone->origin);
        Archive_Leaf_0097(&target, &zone->target);
        Archive_Leaf_0096(&zone_dir, &target, &origin);
        Archive_Leaf_0096(&cam_dir, &cam_state->look_at, &cam_state->eye);
        if (((cam_dir.z * zone_dir.z) + (zone_dir.x * cam_dir.x)) >= 0.0f) {
            s16 angle = CoreObj_Math_0112(-zone_dir.z, zone_dir.x);
            yaw = (f32)((f64)((f32)angle * PLAYER_CAM_RAD_PER_SHORT) + PLAYER_CAM_PI);
        } else {
            s16 angle = CoreObj_Math_0112(-zone_dir.z, zone_dir.x);
            yaw = (f32)angle * PLAYER_CAM_RAD_PER_SHORT;
        }
        Archive_Leaf_0097(&look_at, &cam_state->look_at);
        if (dist != 0.0f) {
            PlayerCore_Math_0231(&cam_state->rot, dist, PLAYER_CAM_SCALE_1_6TH);
        }
        PlayerCore_Math_0221(&cam_state->rot, pitch, PLAYER_CAM_SCALE_1_6TH);
        PlayerCore_Math_0216(&cam_state->rot, yaw, PLAYER_CAM_SCALE_1_6TH);
        PlayerCore_Math_0206(&look_at, &eye_step, &cam_state->rot, NULL, NULL);
        Archive_Leaf_0096(&eye_step, &eye_step, &cam_state->eye);
        Archive_Leaf_0099(&eye_step, &eye_step, PLAYER_CAM_SCALE_2_7THS);
        Archive_Step_0107(&eye_step);
        PlayerCore_Step_0095(cam_node, &eye_step);
    }
}

void PlayerCore_Math_0180(void *node) {
    PlayerCommonZetaPlayerCamNode *cam_node = node;
    PlayerCommonZetaPlayerCamState *cam_state = cam_node->cam_state;
    PlayerCamTarget *cam_target = cam_state->target;

    if (cam_target != NULL) {
        s32 zone_idx = cam_target->zone_index;
        PlayerCamZone *zone = &cam_state->zones[zone_idx];
        Vec3f track_pos;
        Vec3f eye_step;
        s32 seg_idx;
        f32 track_t;
        u32 packed;
        f32 dist;
        f32 pitch;
        f32 yaw;

        Archive_Leaf_0097(&track_pos, &cam_state->look_at);
        if ((zone->mode == 3) || (zone->mode != 4)) {
            track_t = Camera_Math_0066(cam_node, zone_idx, track_pos.x, track_pos.z, &seg_idx);
            Camera_Math_0062(cam_node, zone_idx, track_t, seg_idx, &track_pos.x, &track_pos.z);
        } else {
            track_t = Camera_Math_0067(cam_node, zone_idx, track_pos.x, track_pos.y,
                                       track_pos.z, &seg_idx);
            Camera_Math_0063(cam_node, zone_idx, track_t, seg_idx, &track_pos.x,
                             &track_pos.y, &track_pos.z);
        }
        packed = zone->packed_params;
        dist = player_zone_dist_from_packed(packed);
        pitch = player_zone_pitch_from_packed(packed);
        PlayerCore_Math_0231(&cam_state->rot, dist, PLAYER_CAM_SCALE_1_16TH);
        PlayerCore_Math_0221(&cam_state->rot, pitch, PLAYER_CAM_SCALE_1_16TH);
        yaw = (f32)((f64)Camera_Math_0064(cam_node, zone_idx, track_t) - PLAYER_CAM_PI);
        PlayerCore_Math_0216(&cam_state->rot, yaw, PLAYER_CAM_SCALE_1_16TH);
        PlayerCore_Math_0206(&track_pos, &eye_step, &cam_state->rot, NULL, NULL);
        Archive_Leaf_0096(&eye_step, &eye_step, &cam_state->eye);
        Archive_Leaf_0099(&eye_step, &eye_step, PLAYER_CAM_SCALE_2_7THS);
        Archive_Step_0107(&eye_step);
        PlayerCore_Step_0095(cam_node, &eye_step);
    }
}

void PlayerCore_Math_0181(void *node) {
    PlayerCommonZetaPlayerCamNode *cam_node = node;
    PlayerCommonZetaPlayerCamState *cam_state = cam_node->cam_state;
    PlayerCamTarget *cam_target = cam_state->target;

    if (cam_target != NULL) {
        s32 zone_idx = cam_target->zone_index;
        PlayerCamZone *zone = &cam_state->zones[zone_idx];
        Vec3f look_pos;
        Vec3f eye_pos = {0.0f, 0.0f, 0.0f};
        s32 seg_look;
        s32 seg_eye;
        f32 t_look;
        f32 t_eye;
        f32 diff;
        f32 abs_diff;
        f32 t_next;
        f32 saved_y;

        switch (zone->mode) {
        case PLAYER_CAM_ZONE_MODE_08: {
            f32 thresh = player_zone_dist_from_packed(zone->packed_params);

            Archive_Leaf_0097(&look_pos, &cam_state->look_at);
            Archive_Leaf_0097(&eye_pos, &cam_state->eye);
            saved_y = eye_pos.y;
            t_look = Camera_Math_0067(cam_node, zone_idx, look_pos.x, look_pos.y,
                                      look_pos.z, &seg_look);
            t_eye = Camera_Math_0067(cam_node, zone_idx, eye_pos.x, eye_pos.y,
                                     eye_pos.z, &seg_eye);
            diff = t_look - t_eye;
            abs_diff = (t_look < t_eye) ? -diff : diff;
            t_next = t_eye + ((abs_diff > thresh) ? (diff * PLAYER_CAM_SCALE_1_8TH) : 0.0f);
            Camera_Math_0063(cam_node, zone_idx, t_next, 0, &eye_pos.x, &eye_pos.y,
                             &eye_pos.z);
            eye_pos.y = saved_y + ((eye_pos.y - saved_y) * PLAYER_CAM_SCALE_1_8TH);
            Archive_Leaf_0096(&eye_pos, &eye_pos, &cam_state->eye);
            Archive_Leaf_0099(&eye_pos, &eye_pos, PLAYER_CAM_SCALE_1_8TH);
            break;
        }
        case PLAYER_CAM_ZONE_MODE_09:
            PlayerCore_Math_0183(cam_node, zone_idx, &eye_pos, 60.0f, 60.0f,
                                 -0.17453292f, 0.52359879f);
            break;
        case PLAYER_CAM_ZONE_MODE_10:
            PlayerCore_Math_0183(cam_node, zone_idx, &eye_pos, 60.0f, 65.0f,
                                 0.17453292f, 0.610865235f);
            break;
        case PLAYER_CAM_ZONE_MODE_13:
        case PLAYER_CAM_ZONE_MODE_14:
            PlayerCore_Math_0183(cam_node, zone_idx, &eye_pos, 45.0f, 45.0f,
                                 0.17453292f, 0.17453292f);
            break;
        case PLAYER_CAM_ZONE_MODE_17:
        case PLAYER_CAM_ZONE_MODE_19:
            Archive_Leaf_0097(&look_pos, &cam_state->look_at);
            saved_y = (f32)((f64)look_pos.y + 25.0);
            Archive_Leaf_0097(&eye_pos, &cam_state->eye);
            t_look = Camera_Math_0067(cam_node, zone_idx, look_pos.x, look_pos.y,
                                      look_pos.z, &seg_look);
            t_eye = Camera_Math_0067(cam_node, zone_idx, eye_pos.x, eye_pos.y,
                                     eye_pos.z, &seg_eye);
            diff = t_look - t_eye;
            abs_diff = (t_look < t_eye) ? -diff : diff;
            t_next = t_eye + (((f64)abs_diff > 30.0) ? (diff * PLAYER_CAM_SCALE_1_12TH) : 0.0f);
            Camera_Math_0063(cam_node, zone_idx, t_next, 0, &eye_pos.x, &eye_pos.y,
                             &eye_pos.z);
            eye_pos.y = saved_y;
            Archive_Leaf_0096(&eye_pos, &eye_pos, &cam_state->eye);
            Archive_Leaf_0099(&eye_pos, &eye_pos, PLAYER_CAM_SCALE_2_7THS);
            break;
        case PLAYER_CAM_ZONE_MODE_20:
            Archive_Leaf_0097(&look_pos, &cam_state->look_at);
            Archive_Leaf_0097(&eye_pos, &cam_state->eye);
            t_look = Camera_Math_0067(cam_node, zone_idx, look_pos.x, look_pos.y,
                                      look_pos.z, &seg_look);
            t_eye = Camera_Math_0067(cam_node, zone_idx, eye_pos.x, eye_pos.y,
                                     eye_pos.z, &seg_eye);
            diff = t_look - t_eye;
            abs_diff = (t_look < t_eye) ? -diff : diff;
            t_next = t_eye + (((f64)abs_diff > 45.0) ? (diff * PLAYER_CAM_SCALE_1_12TH) : 0.0f);
            Camera_Math_0063(cam_node, zone_idx, t_next, 0, &eye_pos.x, &eye_pos.y,
                             &eye_pos.z);
            Archive_Leaf_0096(&eye_pos, &eye_pos, &cam_state->eye);
            Archive_Leaf_0099(&eye_pos, &eye_pos, PLAYER_CAM_SCALE_2_7THS);
            break;
        default:
            break;
        }
        Archive_Step_0107(&eye_pos);
        PlayerCore_Step_0095(cam_node, &eye_pos);
    }
}

void PlayerCore_Leaf_0182(void) {
}
