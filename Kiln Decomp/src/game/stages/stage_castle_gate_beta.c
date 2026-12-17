/* Castle Gate stage camera tracking and boundary ray-clipping helpers. */

#include "game_api.h"
#include "stages/stage_castle_gate_beta.h"

static CastleGateCamState sCamState = {
    0,
    0,
    0,
    0.0f,
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f }
};

static f32 sLookYOffset = 15.0f;
static s32 sCamActiveFlag = 1;

static const Vec3f sClipBoxVerts[16] = {
    { 258.0f, 343.0f, 5.0f },
    { 180.0f, 343.0f, 5.0f },
    { 180.0f, 306.0f, 5.0f },
    { 258.0f, 306.0f, 5.0f },
    { 258.0f, 343.0f, -33.0f },
    { 258.0f, 343.0f, 5.0f },
    { 258.0f, 306.0f, 5.0f },
    { 258.0f, 306.0f, -33.0f },
    { 180.0f, 343.0f, -33.0f },
    { 258.0f, 343.0f, -33.0f },
    { 258.0f, 306.0f, -33.0f },
    { 180.0f, 306.0f, -33.0f },
    { 180.0f, 343.0f, 5.0f },
    { 180.0f, 343.0f, -33.0f },
    { 180.0f, 306.0f, -33.0f },
    { 180.0f, 306.0f, 5.0f }
};

static const s16 sClipBoxFaceIndices[4][4] = {
    { 0, 1, 2, 3 },
    { 4, 5, 6, 7 },
    { 8, 9, 10, 11 },
    { 12, 13, 14, 15 }
};

static const Vec4f sClipBoxPlanes[4] = {
    { 0.0f, 0.0f, -1.0f, 5.0f },
    { -1.0f, 0.0f, 0.0f, 258.0f },
    { 0.0f, 0.0f, 1.0f, 33.0f },
    { 1.0f, 0.0f, 0.0f, -180.0f }
};

static const Vec4f sWallClipPlanes[6] = {
    { 0.0f, 0.0f, 1.0f, -239.0f },
    { 0.865031f, 0.0f, 0.501718f, -435.647f },
    { 0.862084f, 0.0f, -0.506766f, -344.56f },
    { 0.0f, 0.0f, -1.0f, -59.0f },
    { -0.863569f, 0.0f, -0.504231f, 137.783f },
    { -0.863569f, 0.0f, 0.504231f, 47.021f }
};

void StageCastleGate_Math_0048(void *actor_ptr) {
    CastleGateCamActor *actor = actor_ptr;
    CastleGateCamRig *rig = actor->rig;
    CastleGateModuleStatus *status;
    void *player_raw;
    CastleGatePlayerState *player;
    Vec3f *player_pos;
    Vec3f anchor_pos;
    Vec3f cam_eye = { 0.0f, 0.0f, 0.0f };
    Vec3f cam_target = { 0.0f, 0.0f, 0.0f };
    Vec3f offset;
    Vec3f ray_start;
    Vec3f ray_end;
    Vec3f wall_hit;
    Vec3f pt_a;
    Vec3f pt_b;
    Vec3f shift_offset;
    Vec3f tmp_a;
    Vec3f tmp_b;
    Vec3f tmp_c;
    Vec3f box_hit;
    Vec3f clip_hit;
    Vec3f target_vec;
    s32 override_yaw = 0;
    s32 hit_face;
    s32 clip_face;

    if (GfxVfx_Leaf_0107() == 0) {
        sLookYOffset = 15.0f;
    } else {
        sLookYOffset = 12.5f;
    }

    status = CoreObj_Step_0056(0x20CC);
    if ((status == NULL) || (gGameState.state_field_2968 == 0) || (status->stage_phase < 2) || (status->active == 0)) {
        return;
    }

    anchor_pos.x = 278.0f;
    anchor_pos.y = 326.0f;
    anchor_pos.z = 104.5f;

    player_raw = gGameState.state_field_2960;
    player = player_raw;
    player_pos = &player->pos;

    if (sCamState.mode == 0) {
        s16 max_turn = (sCamActiveFlag == 0) ? 0x1000 : 0x100;
        u16 target_yaw = (u16)GfxVfx_Math_0128(player_pos, &anchor_pos);
        s16 yaw_delta = (s16)((target_yaw - (u16)sCamState.yaw) & 0xFFFF);
        s32 abs_delta = (yaw_delta < 0) ? -(s32)yaw_delta : (s32)yaw_delta;
        f32 dist;
        u16 yaw_player_to_eye;
        u16 yaw_anchor_to_eye;
        s16 yaw_diff;
        s32 abs_yaw_diff;
        f32 dist_player_to_eye;

        if (max_turn < abs_delta) {
            if (yaw_delta < 0) {
                sCamState.yaw = (s16)(target_yaw + max_turn);
            } else {
                sCamState.yaw = (s16)(target_yaw - max_turn);
            }
        }

        if (sCamActiveFlag == 0) {
            sCamState.dist = 190.0f;
            dist = sCamState.dist;
        } else {
            sCamState.dist = GfxVfx_Math_0133(player_pos, &anchor_pos) + 40.0f;
            dist = sCamState.dist;
            if (dist < 150.0f) {
                dist = 150.0f;
                sCamState.dist = 150.0f;
            }
        }

        GfxVfx_Math_0131(&offset, sCamState.yaw, dist);
        offset.y = 0.0f;

        cam_eye.x = offset.x + anchor_pos.x;
        cam_eye.z = offset.z + anchor_pos.z;
        if (player_pos->y < 330.0f) {
            cam_eye.y = 306.0f + sLookYOffset;
        } else {
            f32 max_eye_y = 343.0f + 160.0f;
            cam_eye.y = player_pos->y + 160.0f;
            if (max_eye_y < cam_eye.y) {
                cam_eye.y = max_eye_y;
            }
        }

        if (sCamActiveFlag == 0) {
            GfxVfx_Math_0131(&ray_start, sCamState.yaw, 150.0f);
            ray_start.x += anchor_pos.x;
            ray_start.z += anchor_pos.z;
            ray_start.y = 381.0f;
            GfxVfx_Math_0131(&offset, sCamState.yaw, 150.0f);
            offset.y = 0.0f;
        } else {
            ray_start.x = anchor_pos.x;
            ray_start.z = anchor_pos.z;
            ray_start.y = 381.0f;
            GfxVfx_Math_0131(&offset, sCamState.yaw, sCamState.dist);
            offset.y = 0.0f;
        }

        GfxVfx_Leaf_0137(&ray_end, &offset);
        ray_end.x += ray_start.x;
        ray_end.y += ray_start.y;
        ray_end.z += ray_start.z;

        if (StageCastleGate_Math_0051(&ray_start, &ray_end, &wall_hit) == 1) {
            cam_eye.x = wall_hit.x;
            cam_eye.z = wall_hit.z;
        }

        yaw_player_to_eye = (u16)GfxVfx_Math_0128(player_pos, &cam_eye);
        yaw_anchor_to_eye = (u16)GfxVfx_Math_0128(&anchor_pos, &cam_eye);
        dist_player_to_eye = GfxVfx_Math_0133(player_pos, &cam_eye);

        yaw_diff = (s16)((yaw_player_to_eye - yaw_anchor_to_eye) & 0xFFFF);
        abs_yaw_diff = (yaw_diff < 0) ? -(s32)yaw_diff : (s32)yaw_diff;
        if (abs_yaw_diff >= 0x2401) {
            if (yaw_diff < 0) {
                yaw_anchor_to_eye = (u16)((yaw_player_to_eye + 0x2400) & 0xFFFF);
            } else {
                yaw_anchor_to_eye = (u16)((yaw_player_to_eye - 0x2400) & 0xFFFF);
            }
        }

        GfxVfx_Math_0131(&pt_a, (s16)yaw_player_to_eye, dist_player_to_eye);
        GfxVfx_Math_0131(&pt_b, (s16)yaw_anchor_to_eye, dist_player_to_eye);
        pt_a.y = 0.0f;
        pt_b.y = 0.0f;

        pt_a.x += cam_eye.x;
        pt_a.y += cam_eye.y;
        pt_a.z += cam_eye.z;
        pt_b.x += cam_eye.x;
        pt_b.y += cam_eye.y;
        pt_b.z += cam_eye.z;

        cam_target.x = (pt_b.x + pt_a.x) * 0.5f;
        cam_target.z = (pt_b.z + pt_a.z) * 0.5f;

        if ((sCamActiveFlag != 0) || (player_pos->y < 330.0f)) {
            if (sCamActiveFlag == 0) {
                cam_target.y = cam_eye.y;
            } else {
                f32 dist_p_a;
                cam_eye.y = 306.0f + sLookYOffset;
                cam_target.y = cam_eye.y + 10.0f;
                dist_p_a = GfxVfx_Math_0133(player_pos, &anchor_pos);
                if (dist_p_a < 90.0f) {
                    dist_p_a = 90.0f;
                }
                if (70.0f < dist_p_a) {
                    f32 excess = dist_p_a - 70.0f;
                    cam_eye.y += excess * 2.2f;
                    GfxVfx_Math_0131(&shift_offset, (s16)yaw_anchor_to_eye, excess * 0.8f);
                    cam_target.x += shift_offset.x;
                    cam_target.z += shift_offset.z;
                }
            }
        } else {
            cam_target.y = 406.0f;
        }

        sCamState.eye = cam_eye;
        sCamState.target = cam_target;

        if ((player_pos->x <= 258.0f) && (player_pos->y < 343.0f)) {
            if (player_pos->z <= -33.0f) {
                sCamState.yaw = GfxVfx_Leaf_0125(0x3000, sCamState.yaw, 0x400);
                override_yaw = 1;
            } else if ((player_pos->x <= 180.0f) && (player_pos->z < 5.0f)) {
                sCamState.yaw = GfxVfx_Leaf_0125(0x6900, sCamState.yaw, 0x400);
                override_yaw = 1;
            }
        }

        if (override_yaw == 0) {
            GfxVfx_Leaf_0137(&tmp_a, &pt_a);
            GfxVfx_Leaf_0137(&tmp_b, &pt_b);
            GfxVfx_Leaf_0137(&tmp_c, &pt_b);
            if ((StageCastleGate_Math_0049(&cam_eye, &tmp_c, &box_hit, &hit_face) == 1) ||
                (StageCastleGate_Math_0049(&cam_eye, &tmp_a, &box_hit, &hit_face) == 1)) {
                if ((player_pos->z < 5.0f) || (player_pos->x > 298.0f)) {
                    sCamState.yaw = GfxVfx_Leaf_0125(0x4528, sCamState.yaw, 0x400);
                    if (StageCastleGate_Math_0049(player_pos, &cam_eye, &clip_hit, &clip_face) == 1) {
                        cam_eye = clip_hit;
                        cam_eye.y = 306.0f + sLookYOffset;
                    }
                } else if (player_pos->z >= 5.0f) {
                    sCamState.yaw = GfxVfx_Leaf_0125(0x6928, sCamState.yaw, 0x400);
                    if (player_pos->z < 0.0f) {
                        if (StageCastleGate_Math_0049(player_pos, &cam_eye, &clip_hit, &clip_face) == 1) {
                            cam_eye = clip_hit;
                            cam_eye.y = 306.0f + sLookYOffset;
                        }
                    }
                }
            }
        }
    }

    GfxVfx_Leaf_0136(&cam_eye, &cam_eye, &rig->eye_offset);
    GfxVfx_Math_0123(&cam_eye, 8.0f);
    Archive_Step_0107(&cam_eye);
    PlayerCore_Step_0095(actor, &cam_eye);

    GfxVfx_Leaf_0136(&target_vec, &cam_target, &rig->target_offset);
    GfxVfx_Math_0123(&target_vec, 4.0f);
    Archive_Step_0107(&target_vec);
    target_vec.x += rig->target_offset.x;
    target_vec.y += rig->target_offset.y;
    target_vec.z += rig->target_offset.z;
    PlayerCore_Step_0043(actor, &target_vec);
}

s32 StageCastleGate_Math_0049(void *seg_start_ptr, void *seg_end_ptr, void *out_hit_ptr, void *out_face_ptr) {
    Vec3f *out_hit = out_hit_ptr;
    s32 *out_face = out_face_ptr;
    Vec4f planes[4];
    f32 start_dists[4];
    f32 end_dists[4];
    s32 start_inside[4];
    s32 end_inside[4];
    s32 result = 0;
    s32 face;
    s32 idx;

    for (idx = 0; idx < 4; idx++) {
        planes[idx] = sClipBoxPlanes[idx];
        start_dists[idx] = GfxVfx_Leaf_0147(seg_start_ptr, &planes[idx]);
        start_inside[idx] = (start_dists[idx] < 0.0f) ? 0 : 1;
        end_dists[idx] = GfxVfx_Leaf_0147(seg_end_ptr, &planes[idx]);
        end_inside[idx] = (end_dists[idx] < 0.0f) ? 0 : 1;
    }

    for (face = 0; face < 4; face++) {
        if ((start_inside[face] == 0) && (end_inside[face] != 0)) {
            s32 edge;
            StageCastleGate_Leaf_0050(&planes[face], seg_start_ptr, seg_end_ptr, out_hit);

            for (edge = 0; edge < 4; edge++) {
                s32 next_edge = (edge == 3) ? 0 : (edge + 1);
                const Vec3f *v_cur = &sClipBoxVerts[sClipBoxFaceIndices[face][edge]];
                const Vec3f *v_next = &sClipBoxVerts[sClipBoxFaceIndices[face][next_edge]];
                Vec3f edge_vec;
                Vec3f rel_vec;
                f32 cross_x;
                f32 cross_y;
                f32 cross_z;

                edge_vec.x = v_next->x - v_cur->x;
                edge_vec.y = v_next->y - v_cur->y;
                edge_vec.z = v_next->z - v_cur->z;

                rel_vec.x = out_hit->x - v_cur->x;
                rel_vec.y = out_hit->y - v_cur->y;
                rel_vec.z = out_hit->z - v_cur->z;

                cross_x = (edge_vec.y * rel_vec.z) - (rel_vec.y * edge_vec.z);
                cross_y = (edge_vec.z * rel_vec.x) - (rel_vec.z * edge_vec.x);
                cross_z = (edge_vec.x * rel_vec.y) - (rel_vec.x * edge_vec.y);

                if (face < 2) {
                    if ((cross_x < -0.0076f) || (cross_y < -0.0076f) || (cross_z < -0.0076f)) {
                        break;
                    }
                } else {
                    if ((0.0076f < cross_x) || (0.0076f < cross_y) || (0.0076f < cross_z)) {
                        break;
                    }
                }
            }

            if (edge == 4) {
                *out_face = face;
                result = 1;
            }
        }
    }

    return result;
}

s32 StageCastleGate_Leaf_0050(void *plane_ptr, void *seg_start_ptr, void *seg_end_ptr, void *out_hit_ptr) {
    const Vec4f *plane = plane_ptr;
    const Vec3f *seg_start = seg_start_ptr;
    const Vec3f *seg_end = seg_end_ptr;
    Vec3f *out_hit = out_hit_ptr;
    f32 start_x = seg_start->x;
    f32 start_y = seg_start->y;
    f32 start_z = seg_start->z;
    f32 dx = seg_end->x - start_x;
    f32 dy = seg_end->y - start_y;
    f32 dz = seg_end->z - start_z;
    f32 nx = plane->x;
    f32 ny = plane->y;
    f32 nz = plane->z;
    f32 denom = (nz * dz) + ((nx * dx) + (ny * dy));
    s32 valid = 1;
    f32 t;

    if (denom == 0.0f) {
        denom = 1.0f;
        valid = 0;
    }

    t = -(plane->w + ((nx * start_x) + (ny * start_y) + (nz * start_z))) / denom;
    out_hit->x = (dx * t) + start_x;
    out_hit->y = (dy * t) + start_y;
    out_hit->z = (dz * t) + start_z;
    return valid;
}

s32 StageCastleGate_Math_0051(void *start_pos, void *end_pos, void *out_hit) {
    f32 best_dist = 500.0f;
    s32 hit = 0;
    s32 hit_count = 0;
    s32 i;

    for (i = 0; i < 6; i++) {
        Vec4f plane = sWallClipPlanes[i];
        Vec3f hit_pos;

        if (GfxVfx_Leaf_0147(end_pos, &plane) >= 0.0f) {
            f32 dist;
            hit = 1;
            StageCastleGate_Leaf_0050(&plane, start_pos, end_pos, &hit_pos);
            dist = GfxVfx_Step_0132(&hit_pos, start_pos);
            if ((hit_count == 0) || (dist < best_dist)) {
                best_dist = dist;
                GfxVfx_Leaf_0137(out_hit, &hit_pos);
                hit_count++;
            }
        }
    }

    return hit;
}
