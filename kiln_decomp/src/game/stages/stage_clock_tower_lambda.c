/*
 * Clock tower spiral-tower camera controller and boss-gate cutscene transitions.
 */
#include "game_api.h"
#include "stages/stage_clock_tower_lambda.h"

static ClockTowerStageCamState sClockTowerCamState;

static void *StageClockTower_CopyPtrFromS32(s32 raw_bits) {
    void *ptr = NULL;
    size_t copy_size = sizeof(ptr) < sizeof(raw_bits) ? sizeof(ptr) : sizeof(raw_bits);

    memcpy(&ptr, &raw_bits, copy_size);
    return ptr;
}

static void StageClockTower_InitEntities(void) {
    s32 i;

    for (i = 0; i < 6; i++) {
        if (sClockTowerCamState.targets[i] == NULL) {
            void *raw_target = WorldGen_Step_0137(0x254, 0);
            ClockTowerTargetObject *target = raw_target;

            sClockTowerCamState.targets[i] = target;
            if (target != NULL) {
                if (target->spatial != NULL) {
                    sClockTowerCamState.target_states[i] = &target->extra->state;
                } else {
                    sClockTowerCamState.targets[i] = NULL;
                }
            }
        }
    }

    if (sClockTowerCamState.gate_obj == NULL) {
        void *raw_gate = WorldGen_Step_0137(0x256, 0);
        ClockTowerGateObject *gate = raw_gate;

        sClockTowerCamState.gate_obj = gate;
        sClockTowerCamState.gate_state = &gate->state;
    }
}

static void StageClockTower_UpdateMode(f32 dist, const ClockTowerPlayer *player) {
    static const s16 kTargetSlots[] = { 0, 1, 2, 5 };
    s32 i;

    if (sClockTowerCamState.mode == CT_CAM_CUTSCENE_START ||
        sClockTowerCamState.mode == CT_CAM_CUTSCENE_HOLD ||
        sClockTowerCamState.mode == CT_CAM_GATE_ORBIT) {
        if (sClockTowerCamState.gate_state != NULL &&
            sClockTowerCamState.gate_state->trigger_cutscene == 1) {
            sClockTowerCamState.mode = CT_CAM_GATE_ORBIT;
            sClockTowerCamState.timer = 45;
        }
        return;
    }

    if ((f64)dist < 70.0) {
        for (i = 0; i < (s32)(sizeof(kTargetSlots) / sizeof(kTargetSlots[0])); i++) {
            s16 slot = kTargetSlots[i];
            ClockTowerTargetState *state = sClockTowerCamState.target_states[slot];

            if (state != NULL && state->active_flag == 1) {
                sClockTowerCamState.mode = CT_CAM_TARGET_FOCUS;
                sClockTowerCamState.target_idx = slot;
                sClockTowerCamState.timer = 75;
            }
        }
        if (sClockTowerCamState.mode != CT_CAM_TARGET_FOCUS) {
            sClockTowerCamState.mode = CT_CAM_INNER_CLOSE;
        }
    } else {
        if ((f64)player->pos.x > 420.0 && (f64)player->pos.x < 500.0 &&
            (f64)player->pos.z > -340.0 && (f64)player->pos.z < -320.0) {
            sClockTowerCamState.mode = CT_CAM_ENTRY_LEDGE;
        } else if (sClockTowerCamState.gate_state != NULL &&
                   sClockTowerCamState.gate_state->trigger_zoom == 1) {
            sClockTowerCamState.mode = CT_CAM_GATE_ZOOM;
        } else {
            sClockTowerCamState.mode = CT_CAM_ORBIT_DEFAULT;
        }
    }

    if (sClockTowerCamState.gate_state != NULL &&
        sClockTowerCamState.gate_state->trigger_cutscene == 1) {
        sClockTowerCamState.mode = CT_CAM_GATE_ORBIT;
        sClockTowerCamState.timer = 45;
    }
}

void StageClockTower_Math_0221(void *node) {
    ClockTowerCamHost *host = node;
    ClockTowerTransformBlock *host_xform = host->xform;
    void *player_raw = gGameState.state_field_2960;
    ClockTowerPlayer *player = player_raw;
    void *cam_raw = StageClockTower_CopyPtrFromS32(gGameState.state_field_2968);
    ClockTowerCamRef *cam_ref = cam_raw;
    Vec3f rel_pos;
    Vec3f norm_dir;
    Vec3f ref_dir;
    Vec3f cross_vec;
    Vec3f diff_vec;
    Vec3f eye_pos;
    Vec3f look_at;
    f32 dist;
    f32 perp_x;
    f32 perp_z;
    f32 cam_speed;
    s16 desired_side;

    StageClockTower_InitEntities();

    rel_pos.x = (f32)((f64)player->pos.x - 371.0);
    rel_pos.y = 0.0f;
    rel_pos.z = (f32)((f64)player->pos.z - (-330.0));
    dist = Archive_Math_0093(&rel_pos);
    if ((f64)dist > 190.0) {
        Archive_Math_0094(&rel_pos, &rel_pos, 190.0f);
    }
    Archive_Math_0102(&norm_dir, &rel_pos);

    if (cam_ref->heading_x == 0.0f && cam_ref->heading_z == 0.0f) {
        ref_dir.x = (f32)coss(player->yaw) / 32768.0f;
        ref_dir.y = 0.0f;
        ref_dir.z = -((f32)sins(player->yaw) / 32768.0f);
    } else {
        ref_dir.x = cam_ref->heading_x;
        ref_dir.y = 0.0f;
        ref_dir.z = cam_ref->heading_z;
        Archive_Math_0102(&ref_dir, &ref_dir);
    }

    Archive_Leaf_0104(&cross_vec, &rel_pos, &ref_dir);
    desired_side = ((f64)cross_vec.y > 0.0) ? 0 : 1;

    if (desired_side == sClockTowerCamState.side) {
        sClockTowerCamState.side_timer = 30;
    } else {
        sClockTowerCamState.side_timer--;
        if (sClockTowerCamState.side_timer <= 0) {
            sClockTowerCamState.side = desired_side;
            sClockTowerCamState.side_timer = 30;
        }
    }

    if (sClockTowerCamState.side == 0) {
        perp_x = -norm_dir.z;
        perp_z = norm_dir.x;
    } else {
        perp_x = norm_dir.z;
        perp_z = -norm_dir.x;
    }

    StageClockTower_UpdateMode(dist, player);

    cam_speed = 5.0f;
    switch (sClockTowerCamState.mode) {
        case CT_CAM_ORBIT_DEFAULT:
            look_at.x = (f32)((f64)rel_pos.x + 371.0);
            look_at.y = (f32)(((f64)rel_pos.y + 830.0) + 10.0);
            look_at.z = (f32)((f64)rel_pos.z + (-330.0));
            eye_pos.x = (f32)(((f64)perp_x * 80.0) + (371.0 + ((f64)norm_dir.x * 80.0)));
            eye_pos.y = (f32)(((f64)norm_dir.y + 830.0) + 50.0);
            eye_pos.z = (f32)(((f64)perp_z * 80.0) + (-330.0 + ((f64)norm_dir.z * 80.0)));
            break;

        case CT_CAM_CUTSCENE_START:
            sClockTowerCamState.timer = 120;
            look_at.x = 371.0f;
            look_at.y = 850.0f;
            look_at.z = -330.0f;
            eye_pos.x = (f32)((f64)371.0f - 250.0);
            eye_pos.y = (f32)((f64)850.0f - 10.0);
            eye_pos.z = -330.0f;
            break;

        case CT_CAM_ENTRY_LEDGE:
        case CT_CAM_INNER_CLOSE:
            look_at.x = (f32)((f64)rel_pos.x + 371.0);
            look_at.y = (f32)(((f64)rel_pos.y + 830.0) + 10.0);
            look_at.z = (f32)((f64)rel_pos.z + (-330.0));
            eye_pos.x = (f32)((f64)look_at.x + 60.0);
            eye_pos.y = (f32)((f64)look_at.y + 25.0);
            eye_pos.z = look_at.z;
            break;

        case CT_CAM_CUTSCENE_HOLD:
            look_at.x = 371.0f;
            look_at.y = 860.0f;
            look_at.z = -330.0f;
            eye_pos.x = (f32)((f64)371.0f - 80.0);
            eye_pos.y = (f32)((f64)860.0f - 10.0);
            eye_pos.z = -330.0f;
            if (sClockTowerCamState.timer == 1) {
                Bitset_SetBit(&gWorkMem_0431, 0x1DF);
            }
            sClockTowerCamState.timer--;
            if (sClockTowerCamState.timer < 0) {
                void *door_obj;

                sClockTowerCamState.mode = CT_CAM_ORBIT_DEFAULT;
                door_obj = WorldGen_Step_0137(0x1B9, 0);
                if (door_obj != NULL) {
                    WorldDoor_Leaf_0174(door_obj);
                }
                player->pos.x = 180.0f;
                cam_ref->synced_pos.x = player->pos.x;
                player->pos.y = 820.0f;
                cam_ref->synced_pos.y = player->pos.y;
                player->pos.z = -330.0f;
                cam_ref->synced_pos.z = player->pos.z;
                gGameState.state_field_2908 &= ~0x40;
            }
            break;

        case CT_CAM_GATE_ORBIT: {
            f32 delta_len;
            f64 orbit_dist;

            diff_vec.x = (f32)((f64)player->pos.x - 371.0);
            diff_vec.y = (f32)((f64)player->pos.y - 830.0);
            diff_vec.z = (f32)((f64)player->pos.z - (-330.0));
            delta_len = Archive_Math_0093(&diff_vec);
            Archive_Math_0102(&diff_vec, &diff_vec);

            orbit_dist = (f64)delta_len + 60.0;
            look_at.x = 371.0f;
            look_at.y = 830.0f;
            look_at.z = -330.0f;
            eye_pos.x = (f32)(((f64)diff_vec.x * orbit_dist) + (f64)371.0f);
            eye_pos.y = (f32)(((f64)diff_vec.y * orbit_dist) + (f64)830.0f);
            eye_pos.z = (f32)(((f64)diff_vec.z * orbit_dist) + (f64)(-330.0f));
            if ((f64)eye_pos.y < 830.0) {
                eye_pos.y = 830.0f;
            }
            sClockTowerCamState.timer--;
            if (sClockTowerCamState.timer < 0) {
                sClockTowerCamState.mode = CT_CAM_ORBIT_DEFAULT;
            }
            break;
        }

        case CT_CAM_TARGET_FOCUS: {
            ClockTowerTargetObject *target = sClockTowerCamState.targets[sClockTowerCamState.target_idx];
            ClockTowerEntitySpatial *spatial = target->spatial;
            Vec3f target_delta;
            f32 delta_len;
            f64 follow_dist;

            cam_speed = 3.0f;
            target_delta.x = spatial->pos.x - player->pos.x;
            target_delta.y = spatial->pos.y - player->pos.y;
            target_delta.z = spatial->pos.z - player->pos.z;
            delta_len = Archive_Math_0093(&target_delta);
            Archive_Math_0102(&target_delta, &target_delta);

            follow_dist = (f64)delta_len + 60.0;
            look_at.x = player->pos.x;
            look_at.y = player->pos.y;
            look_at.z = player->pos.z;
            eye_pos.x = (f32)(((f64)target_delta.x * follow_dist) + (f64)look_at.x);
            eye_pos.y = (f32)((((f64)target_delta.y * follow_dist) + (f64)look_at.y) + 20.0);
            eye_pos.z = (f32)(((f64)target_delta.z * follow_dist) + (f64)look_at.z);
            sClockTowerCamState.timer--;
            if (sClockTowerCamState.timer < 0) {
                sClockTowerCamState.mode = CT_CAM_INNER_CLOSE;
            }
            break;
        }

        case CT_CAM_GATE_ZOOM:
            look_at.x = (f32)((f64)rel_pos.x + 371.0);
            look_at.y = (f32)(((f64)rel_pos.y + 830.0) + 10.0);
            look_at.z = (f32)((f64)rel_pos.z + (-330.0));
            eye_pos.x = (f32)(((f64)perp_x * 40.0) + (371.0 - ((f64)norm_dir.x * 120.0)));
            eye_pos.y = (f32)(((f64)norm_dir.y + 830.0) + 60.0);
            eye_pos.z = (f32)(((f64)perp_z * 40.0) + (-330.0 - ((f64)norm_dir.z * 120.0)));
            break;

        default:
            break;
    }

    Archive_Leaf_0096(&eye_pos, &eye_pos, &host_xform->base_pos);
    if (sClockTowerCamState.mode != CT_CAM_CUTSCENE_START &&
        sClockTowerCamState.mode != CT_CAM_GATE_ORBIT) {
        GfxVfx_Math_0123(&eye_pos, cam_speed);
        Archive_Step_0107(&eye_pos);
    } else if (sClockTowerCamState.mode == CT_CAM_CUTSCENE_START) {
        sClockTowerCamState.mode = CT_CAM_CUTSCENE_HOLD;
    }
    PlayerCore_Step_0095(node, &eye_pos);
    PlayerCore_Step_0043(node, &look_at);
}
