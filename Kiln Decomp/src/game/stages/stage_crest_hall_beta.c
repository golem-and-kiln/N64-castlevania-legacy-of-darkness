/* Crest Hall Beta stage camera tracking and cutscene framing logic. */

#include "game_api.h"
#include "stages/stage_crest_hall_beta.h"

static s16 s_crest_stage = 0;
static s16 s_crest_timer = 0;
static f32 s_follow_dist = 50.0f;

void StageCrestHall_Math_0044(void *node) {
    StageCrestObject *cam = node;
    StageCrestCamExt *cam_ext = cam->ext;
    StageCrestObject *obj_a;
    StageCrestObject *obj_b;
    StageCrestModelNode *model_a;
    StageCrestModelNode *model_b;
    StageCrestActorExt *actor_ext;
    Vec3f *pos_a;
    Vec3f *pos_b;
    Vec3f cam_pos;
    Vec3f look_target;
    Vec3f offset_vec;
    Vec3f alt_target;
    s32 col_flags;
    s16 angle;

    s_crest_timer++;
    if (s_crest_timer >= 1001) {
        s_crest_timer = 1000;
    }

    if (gGameState.state_field_2968 == 0 || gGameState.state_field_2960 == NULL) {
        return;
    }

    obj_a = CoreObj_Step_0056(0x20CF);
    if (obj_a == NULL || obj_a->model == NULL) {
        return;
    }

    obj_b = CoreObj_Step_0056(0x20F2);
    if (obj_b == NULL || obj_b->model == NULL) {
        return;
    }

    model_a = obj_a->model;
    model_b = obj_b->model;
    pos_a = &model_a->first_child->first_child->first_child->world_pos;
    pos_b = &model_b->first_child->first_child->first_child->world_pos;

    if (s_crest_stage < 2) {
        actor_ext = obj_b->ext;
        if (actor_ext->action_state < 0x12) {
            cam_pos.x = -308.899994f;
            cam_pos.y = 75.0999985f;
            cam_pos.z = -34.4000015f;
            look_target.x = -244.800003f;
            look_target.y = 66.0f;
            look_target.z = -40.0999985f;
            PlayerCore_Step_0043(cam, &look_target);
            GfxVfx_Leaf_0136(&cam_pos, &cam_pos, &cam_ext->pos_a);
            Archive_Step_0107(&cam_pos);
            PlayerCore_Step_0095(cam, &cam_pos);
            return;
        }
    }

    look_target = *pos_b;
    GfxVfx_Math_0131(&offset_vec, model_b->yaw, 40.0f);
    cam_pos.x = offset_vec.x + look_target.x;
    cam_pos.y = look_target.y;
    cam_pos.z = offset_vec.z + look_target.z;

    if (GfxVfx_Step_0132(pos_b, pos_a) < 70.0f) {
        cam_pos = *pos_a;
    }

    offset_vec.x = pos_b->x - pos_a->x;
    offset_vec.y = pos_b->y - pos_a->y;
    offset_vec.z = pos_b->z - pos_a->z;

    GfxRender_Math_0095(pos_a, &offset_vec, 0, 0, &col_flags);
    if ((col_flags & 0x20000000) == 0) {
        GfxVfx_Leaf_0136(&offset_vec, pos_a, pos_b);
        GfxVfx_Math_0124(&offset_vec, 50.0f);
        alt_target.x = offset_vec.x + pos_b->x;
        alt_target.y = offset_vec.y + pos_b->y;
        alt_target.z = offset_vec.z + pos_b->z;

        cam_pos = *pos_b;
        angle = GfxVfx_Math_0128(pos_b, pos_a);
        GfxVfx_Math_0131(&offset_vec, angle, 40.0f);
        cam_pos.x += offset_vec.x;
        cam_pos.z += offset_vec.z;
        cam_pos.y = (f32)((f64)cam_pos.y - 4.0);
        look_target = alt_target;
    }

    if (obj_a->mode == 2 || obj_b->mode == 7) {
        if (s_crest_stage >= 2) {
            cam_pos = model_a->base_pos;
            if (GfxVfx_Step_0132(pos_b, pos_a) < 30.0f) {
                GfxVfx_Math_0131(&offset_vec, GfxVfx_Math_0128(pos_a, pos_b), 20.0f);
                cam_pos.x = offset_vec.x + pos_b->x;
                cam_pos.z = offset_vec.z + pos_b->z;
            }
            GfxVfx_Math_0131(&offset_vec, GfxVfx_Math_0128(pos_b, pos_a), s_follow_dist);
            cam_pos.x += offset_vec.x;
            cam_pos.z += offset_vec.z;
            cam_pos.y += 11.0f;
            look_target = model_a->base_pos;
            look_target.y += 12.0f;
        }
    }

    PlayerCore_Step_0043(cam, &look_target);
    GfxVfx_Leaf_0136(&cam_pos, &cam_pos, &cam_ext->pos_a);
    if (s_crest_timer >= 3) {
        cam_pos.x *= 0.125f;
        cam_pos.z *= 0.125f;
    }
    Archive_Step_0107(&cam_pos);

    GfxVfx_Leaf_0136(&offset_vec, &look_target, &cam_ext->pos_b);
    Archive_Step_0107(&offset_vec);
    offset_vec.x += cam_ext->pos_b.x;
    offset_vec.y += cam_ext->pos_b.y;
    offset_vec.z += cam_ext->pos_b.z;

    PlayerCore_Step_0095(cam, &cam_pos);
}
