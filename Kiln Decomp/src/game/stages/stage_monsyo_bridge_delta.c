/* Bridge stage boss camera tracking, player bounds checks, and fade-out helpers. */

#include "game_api.h"
#include "stages/stage_monsyo_bridge_delta.h"

static void *sBridgeCamObj = NULL;
static s32 sBridgeCamMode = 0;
static Vec3f sSavedCamFocus = { 0.0f, 0.0f, 0.0f };
static Vec3f sSavedCamEye = { 0.0f, 0.0f, 0.0f };
static Vec3f sBossTargetPos = { 0.0f, 0.0f, 0.0f };
static Vec3f sPlayerPos = { 0.0f, 0.0f, 0.0f };

static const Vec3f sBridgeCamOffsets[2] = {
    { -194.0f, 20.0f, -995.0f },
    { -132.0f, 10.0f, -1052.0f },
};

void StageMonsyoBridge_Leaf_0102(void *node) {
    StageMonsyoFadeNode *fade_node = node;
    StageMonsyoFadeCtrl *fade_ctrl = UiSprite_Step_0162(node);
    StageMonsyoFlagEntry *target = fade_node->target;
    f32 rate = 0.0f;

    memcpy(&rate, &kFloatConst_0276, sizeof(rate));
    fade_ctrl->alpha = (f32)((f64)fade_ctrl->alpha - (1.0 / ((f64)rate * 10.0)));
    if ((f64)fade_ctrl->alpha < 0.0) {
        fade_ctrl->alpha = 0.0f;
        target->flags |= (s16)CVL_FLAG_HIGH_BIT16;
        fade_ctrl->step_count = (s16)(fade_ctrl->step_count + 1);
        UiSprite_Step_0153(node);
    }
}

void StageMonsyoBridge_Leaf_0103(s32 param) {
    (void)param;
}

s32 StageMonsyoBridge_Leaf_0104(void *node_a, void *node_b, f32 max_dist) {
    StageMonsyoFigPart *part_a = node_a;
    StageMonsyoFigPart *part_b = node_b;
    f32 dx;
    f32 dz;

    dx = part_b->pos.x - part_a->pos.x;
    if ((f64)dx < 0.0) {
        dx = -dx;
    }
    if (max_dist < dx) {
        return 0;
    }

    dz = part_b->pos.z - part_a->pos.z;
    if ((f64)dz < 0.0) {
        dz = -dz;
    }
    if (max_dist < dz) {
        return 0;
    }

    return 1;
}

s32 StageMonsyoBridge_Leaf_0105(s32 param) {
    void *raw_player = gGameState.state_field_2960;
    const StageMonsyoFigPart *player = raw_player;
    f32 x;
    f32 z;

    (void)param;

    x = player->pos.x;
    if ((x <= -61.0f) && (x >= -182.0f)) {
        z = player->pos.z;
        if ((z <= -980.0f) && (-1140.0f <= z) && (player->pos.y <= -40.0f) &&
            (gGameState.state_field_2B38 != 0x20E9)) {
            return 1;
        }
    }

    return 0;
}

void StageMonsyoBridge_Step_0106(void *node) {
    StageMonsyoBridge_Step_0108(node);
}

void StageMonsyoBridge_Leaf_0107(void) {
}

void StageMonsyoBridge_Step_0108(void *node) {
    if (StageMonsyoBridge_Step_0112(node) != 0) {
        StageMonsyoBridge_Step_0109(sBridgeCamMode);
    }
}

void StageMonsyoBridge_Step_0109(s32 mode) {
    /* Modes 0 and 1 both drive the bridge boss camera update step */
    if ((mode == 0) || (mode == 1)) {
        StageMonsyoBridge_Step_0110();
    }
}

void StageMonsyoBridge_Step_0110(void) {
    Vec3f focus_pos;

    StageMonsyoBridge_Math_0113(&focus_pos);
    StageMonsyoBridge_Step_0115(&focus_pos);
    StageMonsyoBridge_Math_0114(&focus_pos);
    StageMonsyoBridge_Step_0116(&focus_pos);
}

void StageMonsyoBridge_Leaf_0111(void) {
}

s32 StageMonsyoBridge_Step_0112(void *node) {
    StageMonsyoBridgeObj *cam_obj = node;
    StageMonsyoCamData *cam_data = cam_obj->extra_data;
    void *raw_player = gGameState.state_field_2960;
    StageMonsyoFigPart *player = raw_player;

    if (gGameState.state_field_295C == 0) {
        return 0;
    }

    Archive_Leaf_0097(&sPlayerPos, &player->pos);
    if (StageMonsyoBridge_Math_0117(&sBossTargetPos) == 0) {
        return 0;
    }

    Archive_Leaf_0097(&sSavedCamFocus, &cam_data->focus_pos);
    Archive_Leaf_0097(&sSavedCamEye, &cam_data->eye_pos);
    sBridgeCamObj = node;
    return 1;
}

void StageMonsyoBridge_Math_0113(void *out_vec) {
    f32 dist = Archive_Step_0092(&sBossTargetPos, &sPlayerPos);
    f32 ratio = Archive_Leaf_0117(dist, 40.0f, 160.0f);
    f32 blend = (ratio * -0.450000018f) + 0.550000012f;

    Archive_Math_0108(out_vec, &sPlayerPos, &sBossTargetPos, blend);
}

void StageMonsyoBridge_Math_0114(void *out_vec) {
    Vec3f offset;

    Archive_Leaf_0096(&offset, &sPlayerPos, &sBossTargetPos);
    offset.y = 0.0f;
    Archive_Math_0094(&offset, &offset, 50.0f);
    Archive_Leaf_0095(&offset, &offset, &sPlayerPos);
    offset.y = (f32)((f64)offset.y + 13.0);
    Archive_Leaf_0097(out_vec, &offset);
}

void StageMonsyoBridge_Step_0115(void *target_pos) {
    Vec3f delta;

    Archive_Leaf_0096(&delta, target_pos, &sSavedCamFocus);
    Archive_Leaf_0099(&delta, &delta, 0.25f);
    Archive_Step_0107(&delta);
    Archive_Leaf_0095(&delta, &sSavedCamFocus, &delta);
    PlayerCore_Step_0043(sBridgeCamObj, &delta);
}

void StageMonsyoBridge_Step_0116(void *target_pos) {
    Vec3f delta;

    Archive_Leaf_0096(&delta, target_pos, &sSavedCamEye);
    Archive_Leaf_0099(&delta, &delta, 0.100000001f);
    Archive_Step_0107(&delta);
    PlayerCore_Step_0095(sBridgeCamObj, &delta);
}

s32 StageMonsyoBridge_Math_0117(void *out_vec) {
    StageMonsyoBridgeObj *obj = CoreObj_Step_0056(0x20E9);
    StageMonsyoFigPart *body;
    StageMonsyoFigPart *part;
    Vec3f *target_pos = out_vec;

    if (obj == NULL) {
        obj = CoreObj_Step_0056(0x20D6);
    }

    if ((obj != NULL) && (obj->flags & 0x1000U)) {
        body = obj->body;
        if (body != NULL) {
            if (obj->kind_id & 0x20E9) {
                part = body->child->child->child;
            } else {
                part = body->child->child->child->child->child->child->child;
            }

            if (part != NULL) {
                target_pos->x = body->pos.x;
                target_pos->y = part->y_offset + 10.0f;
                target_pos->z = body->pos.z;
                return 1;
            }
        }
    }

    return 0;
}

void StageMonsyoBridge_Step_0118(s32 active) {
    void *work_ptr = NULL;

    memcpy(&work_ptr, &gWorkMem_0490, sizeof(work_ptr));
    if (active != 0) {
        PlayerCore_Leaf_0109(work_ptr);
        PlayerCore_Leaf_0088(work_ptr, 0x11);
        StageMonsyoBridge_Leaf_0119(0);
        return;
    }

    PlayerCore_Step_0110(work_ptr);
}

void StageMonsyoBridge_Leaf_0119(s32 mode) {
    sBridgeCamMode = mode;
}

f32 StageMonsyoBridge_Leaf_0120(f32 dist, f32 prev_dist, u32 prev_flag) {
    void *raw_player = gGameState.state_field_2960;
    const StageMonsyoFigPart *player = raw_player;
    void *raw_anchors = gGameState.pad_gs_2974;
    const Vec3f *cam_anchors = raw_anchors;
    const Vec3f *anchor = &cam_anchors[gGameState.state_field_2972];
    f32 player_z = player->pos.z;
    f32 anchor_z = anchor->z;
    f32 player_x;
    f32 anchor_x;
    s32 state = 1;

    if (((player_z <= anchor_z) && (player_z <= -1075.0f)) ||
        ((anchor_z < player_z) && (player_z <= -1105.0f))) {
        return 1.0f;
    }

    player_x = player->pos.x;
    anchor_x = anchor->x;
    if (((anchor_x <= player_x) && (player_x >= -75.0f)) ||
        ((player_x < anchor_x) && (player_x >= -45.0f))) {
        state = 2;
    }

    if (dist <= prev_dist) {
        if (((prev_flag == 0U) && (dist >= 60.0f)) ||
            ((prev_flag != 0U) && (dist >= 75.0f))) {
            state = 1;
        }
    } else {
        if (((prev_flag != 0U) && (dist >= 90.0f)) ||
            ((prev_flag == 0U) && (dist >= 75.0f))) {
            state = 1;
        }
    }

    if (state == 2) {
        return 1.0f;
    }
    if (state == 0) {
        return (f32)prev_flag;
    }
    return 0.0f;
}

s32 StageMonsyoBridge_Step_0121(void) {
    void *work_ptr = NULL;

    memcpy(&work_ptr, &gWorkMem_0490, sizeof(work_ptr));
    PlayerCore_Leaf_0109(work_ptr);
    return PlayerCore_Leaf_0088(work_ptr, 0x21);
}

s32 StageMonsyoBridge_Step_0122(void) {
    void *work_ptr = NULL;

    memcpy(&work_ptr, &gWorkMem_0490, sizeof(work_ptr));
    return PlayerCore_Step_0110(work_ptr);
}

void StageMonsyoBridge_Math_0123(void *node) {
    StageMonsyoBridgeObj *cam_obj = node;
    StageMonsyoCamData *cam_data = cam_obj->extra_data;
    StageMonsyoBridgeObj *boss_obj = CoreObj_Step_0056(0x20EF);
    StageMonsyoBossWork *boss_work;
    StageMonsyoFigPart *boss_body;
    void *raw_player;
    StageMonsyoFigPart *player;
    Vec3f boss_vec;
    Vec3f work_vec;
    Vec3f eye_vec;
    Vec3f focus_vec;
    f32 boss_dist;
    u32 offset_idx;

    if ((boss_obj == NULL) || (gGameState.state_field_2968 == 0)) {
        return;
    }

    boss_work = boss_obj->extra_data;
    boss_body = boss_obj->body;
    if (boss_body == NULL) {
        return;
    }

    raw_player = gGameState.state_field_2960;
    player = raw_player;
    GfxVfx_Leaf_0137(&boss_vec, &boss_body->pos);

    if ((cam_obj->state_stack[cam_obj->state_depth * 2] % 5) == 1) {
        u32 prev_flag = (boss_work->cam_flags >> 31) & 1U;
        if (StageMonsyoBridge_Leaf_0120(boss_work->dist, boss_work->prev_dist, prev_flag) != 0.0f) {
            boss_work->cam_flags |= CVL_FLAG_HIGH_BIT32;
        } else {
            boss_work->cam_flags &= ~CVL_FLAG_HIGH_BIT32;
        }
    }

    boss_dist = boss_work->dist;
    boss_work->prev_dist = boss_dist;

    GfxVfx_Leaf_0136(&work_vec, &player->pos, &boss_vec);
    work_vec.y += 5.0f;
    if (boss_dist <= 65.0f) {
        work_vec.x /= 2.0f;
        work_vec.z /= 2.0f;
    } else {
        work_vec.x /= 4.0f;
        work_vec.z /= 4.0f;
    }

    GfxVfx_Leaf_0136(&focus_vec, &player->pos, &work_vec);
    GfxVfx_Leaf_0136(&work_vec, &player->pos, &work_vec);
    GfxVfx_Leaf_0136(&focus_vec, &work_vec, &cam_data->focus_pos);
    GfxVfx_Math_0123(&focus_vec, 2.0f);

    focus_vec.x += cam_data->focus_pos.x;
    focus_vec.y += cam_data->focus_pos.y;
    focus_vec.z += cam_data->focus_pos.z;
    Archive_Step_0107(&focus_vec);

    offset_idx = (boss_work->cam_flags >> 31) & 1U;
    {
        Vec3f cam_offset = sBridgeCamOffsets[offset_idx];
        GfxVfx_Leaf_0137(&work_vec, &cam_offset);
    }
    GfxVfx_Leaf_0136(&eye_vec, &work_vec, &cam_data->eye_pos);
    GfxVfx_Math_0123(&eye_vec, 1.5f);
    Archive_Step_0107(&eye_vec);

    PlayerCore_Step_0095(node, &eye_vec);
    PlayerCore_Step_0043(node, &focus_vec);
}
