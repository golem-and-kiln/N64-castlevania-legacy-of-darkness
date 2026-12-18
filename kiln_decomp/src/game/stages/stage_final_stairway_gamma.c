/* Final stairway boss camera controller: computes eye and camera positions relative to boss and player. */
#include "game_api.h"
#include "stages/stage_final_stairway_gamma.h"

#define STAIRWAY_BOSS_OBJ_ID        0x20AF
#define STAIRWAY_CORNER_COUNT       4
#define STAIRWAY_CAM_HEIGHT         1546.0f
#define STAIRWAY_ARENA_CENTER_X     504.0f
#define STAIRWAY_ARENA_CENTER_Z     (-1940.0f)
#define STAIRWAY_PROBE_RADIUS       80.0f
#define STAIRWAY_TRIG_SCALE         32768.0f
#define STAIRWAY_INIT_BEST_DIST     65565.0f
#define STAIRWAY_FLAG_SIDE          0x80000000U
#define STAIRWAY_FLAG_LOCK_CORNER   0x40000000U

static Vec3f sStairwayCameraCorners[STAIRWAY_CORNER_COUNT] = {
    { 418.0f, 1546.0f, -1850.0f },
    { 583.0f, 1546.0f, -1850.0f },
    { 583.0f, 1546.0f, -2023.0f },
    { 418.0f, 1546.0f, -2023.0f },
};

void StageFinalStairway_Math_0049(void *cam_obj_ptr) {
    StageFinalStairwayObject *cam_obj = cam_obj_ptr;
    StageFinalStairwayCameraData *cam_data = cam_obj->data;
    StageFinalStairwayObject *boss_obj;
    StageFinalStairwaySpatial *boss_spatial;
    StageFinalStairwayBossWork *boss_work;
    StageFinalStairwayBossSubWork *ctrl;
    StageFinalStairwaySpatial *player_spatial;
    void *raw_player;
    Vec3f boss_pos;
    Vec3f eye_pos;
    Vec3f cam_pos;
    Vec3f cand_a;
    Vec3f cand_b;
    f32 y_jitter;
    f32 dist_a;
    f32 dist_b;
    f32 min_dist;
    f32 corner_dist;
    s16 best_corner;
    s16 prev_corner;
    s32 corner_diff;
    s32 rand_offset;
    s32 i;
    u32 side_bit;
    u16 angle_a;
    u16 angle_b;

    boss_obj = CoreObj_Step_0056(STAIRWAY_BOSS_OBJ_ID);
    if ((boss_obj == NULL) || (gGameState.state_field_2968 == 0)) {
        return;
    }

    boss_spatial = boss_obj->spatial;
    boss_work = boss_obj->data;
    if (boss_spatial == NULL) {
        return;
    }

    raw_player = gGameState.state_field_2960;
    player_spatial = raw_player;

    GfxVfx_Leaf_0137(&boss_pos, &boss_spatial->pos);
    ctrl = &boss_work->cam_ctrl;

    rand_offset = CoreObj_Leaf_0102(0x4E20) - 0x2710;
    y_jitter = (f32)(((f64)rand_offset * 0.0001) * (f64)ctrl->jitter_amp);

    side_bit = (u32)StageFinalStairway_Leaf_0046(ctrl->bound_x, ctrl->bound_z, ctrl->flags >> 31);
    ctrl->flags = (ctrl->flags & ~STAIRWAY_FLAG_SIDE) | ((side_bit & 1U) << 31);

    GfxVfx_Leaf_0137(&eye_pos, &player_spatial->pos);
    if ((ctrl->flags >> 31) == 0) {
        GfxVfx_Leaf_0136(&eye_pos, &player_spatial->pos, &boss_pos);
        eye_pos.y += 5.0f;
        eye_pos.x /= 2.0f;
        eye_pos.z /= 2.0f;
        GfxVfx_Leaf_0136(&eye_pos, &player_spatial->pos, &eye_pos);
    } else {
        GfxVfx_Leaf_0136(&eye_pos, &player_spatial->pos, &boss_pos);
        eye_pos.y += 5.0f;
        eye_pos.x /= 3.0f;
        eye_pos.z /= 3.0f;
        GfxVfx_Leaf_0136(&eye_pos, &player_spatial->pos, &eye_pos);
    }
    Archive_Step_0107(&eye_pos);
    eye_pos.y += y_jitter + 5.0f;

    if ((((cam_obj->state_values[cam_obj->state_depth * 2] % 51) == 0) ||
         (ctrl->corner_idx == -1)) &&
        ((ctrl->flags & STAIRWAY_FLAG_LOCK_CORNER) == 0)) {
        angle_a = (u16)(ctrl->angle & 0xFFFFU);
        cand_a.x = (((f32)sins(angle_a) / STAIRWAY_TRIG_SCALE) * STAIRWAY_PROBE_RADIUS) + STAIRWAY_ARENA_CENTER_X;
        cand_a.z = (((f32)coss(angle_a) / STAIRWAY_TRIG_SCALE) * STAIRWAY_PROBE_RADIUS) + STAIRWAY_ARENA_CENTER_Z;
        cand_a.y = player_spatial->pos.y;
        dist_a = Archive_Step_0092(&cand_a, &player_spatial->pos);
        cand_a.y = STAIRWAY_CAM_HEIGHT;

        angle_b = (u16)((ctrl->angle - 0x8000U) & 0xFFFFU);
        cand_b.x = (((f32)sins(angle_b) / STAIRWAY_TRIG_SCALE) * STAIRWAY_PROBE_RADIUS) + STAIRWAY_ARENA_CENTER_X;
        cand_b.z = (((f32)coss(angle_b) / STAIRWAY_TRIG_SCALE) * STAIRWAY_PROBE_RADIUS) + STAIRWAY_ARENA_CENTER_Z;
        cand_b.y = player_spatial->pos.y;
        dist_b = Archive_Step_0092(&cand_b, &player_spatial->pos);
        cand_b.y = STAIRWAY_CAM_HEIGHT;

        if ((dist_a < dist_b) || (dist_b < dist_a)) {
            GfxVfx_Leaf_0137(&cand_a, &cand_b);
        }

        min_dist = STAIRWAY_INIT_BEST_DIST;
        best_corner = -1;
        for (i = 0; i < STAIRWAY_CORNER_COUNT; i++) {
            sStairwayCameraCorners[i].y = STAIRWAY_CAM_HEIGHT;
            corner_dist = Archive_Step_0092(&sStairwayCameraCorners[i], &cand_a);
            if (corner_dist < min_dist) {
                min_dist = corner_dist;
                best_corner = (s16)i;
            }
        }

        prev_corner = ctrl->corner_idx;
        corner_diff = prev_corner - best_corner;
        if (corner_diff < 0) {
            corner_diff = -corner_diff;
        }
        if ((corner_diff != 2) || (prev_corner == -1)) {
            ctrl->corner_idx = best_corner;
        }
    }

    sStairwayCameraCorners[ctrl->corner_idx].y = STAIRWAY_CAM_HEIGHT;
    GfxVfx_Leaf_0137(&cand_a, &sStairwayCameraCorners[ctrl->corner_idx]);
    if ((ctrl->flags >> 31) == 0) {
        GfxVfx_Leaf_0136(&cand_b, &cand_a, &eye_pos);
        cand_b.x /= 3.0f;
        cand_a.x -= cand_b.x;
        cand_b.z /= 3.0f;
        cand_a.z -= cand_b.z;
        cand_b.y /= 3.0f;
        cand_a.y -= cand_b.y;
    }

    GfxVfx_Leaf_0136(&cam_pos, &cand_a, &cam_data->ref_pos);
    GfxVfx_Math_0123(&cam_pos, 6.5f);
    Archive_Step_0107(&cam_pos);
    cam_pos.y += y_jitter;
    PlayerCore_Step_0095(cam_obj_ptr, &cam_pos);
    PlayerCore_Step_0043(cam_obj_ptr, &eye_pos);
}
