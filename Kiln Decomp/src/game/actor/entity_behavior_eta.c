/* Actor visual effects, particle emitters, orientation math, and hierarchical state stepping. */

#include "game_api.h"
#include "actor/entity_behavior_eta.h"
#include <string.h>

s32 ActorCore_Math_0079(void *actor_ptr, s32 total_frames, s32 repeat_count) {
    EtaActorNode *actor = actor_ptr;
    void *raw_pos = &gStaticData_0413;
    const Vec3f *default_pos = raw_pos;
    Vec3f unused_pos = *default_pos;
    void *raw_desc = &gStaticData_0316;
    const EtaSpriteSpawnDesc *desc_tmpl = raw_desc;
    EtaSpriteSpawnDesc spawn_desc = *desc_tmpl;
    EtaEffectSprite *sprite;
    EtaSpriteUserData *user_data;
    EtaFigureNode *root_fig;
    void *raw_scale = &gStaticData_1293;
    const f32 *scale_ptr = raw_scale;
    f32 child_scale;
    void *cb_ptr = NULL;
    EtaPhaseCallback phase_fn = ActorCore_Leaf_0080;
    s32 ret = 0;
    s32 i;

    (void)unused_pos;
    spawn_desc.flags |= 0x100000U;
    sprite = UiSprite_Step_0115(0, 0, &actor->figure->pos, NULL, &spawn_desc, 0x20800000);
    if (sprite == NULL) {
        return 0;
    }

    user_data = UiSprite_Step_0162(sprite);
    UiSprite_Step_0151(sprite, 2, 0x40);
    user_data->total_frames = total_frames;
    user_data->repeat_count = repeat_count;
    if (user_data == NULL) {
        UiSprite_Step_0154(sprite);
        return 0;
    }

    sprite->figure->scale.z = 1.0f;
    sprite->figure->scale.y = sprite->figure->scale.z;
    sprite->figure->scale.x = sprite->figure->scale.z;

    memcpy(&cb_ptr, &phase_fn, sizeof(cb_ptr));
    UiSprite_Step_0152(sprite, cb_ptr);

    root_fig = CoreObj_Math_0131(0x1000, sprite->figure);
    user_data->root_figure = root_fig;
    if (root_fig == NULL) {
        UiSprite_Step_0154(sprite);
        return 0;
    }

    child_scale = *scale_ptr;
    for (i = 0; i < 15; i++) {
        EtaFigureNode *child = CoreObj_Math_0131(0x10, user_data->root_figure);
        if (child != NULL) {
            void *asset_ptr = &gStaticData_0296;
            u32 asset_addr = 0;

            memcpy(&asset_addr, &asset_ptr, sizeof(asset_addr));
            child->type_id |= 0x200U;
            child->flags |= 0x10E0U;
            child->display_list = CVL_SEG06_OFF_03C998;
            child->param_40 = 0xB2;
            child->asset_addr = asset_addr & 0xFFFFFFU;
            CoreMath_Leaf_0187(child, 0, -0x7F01);
            CoreMath_Leaf_0187(child, 1, -0x100);
            CoreMath_Leaf_0187(child, 2, 1);
            child->scale.z = child_scale;
            child->scale.y = child_scale;
            child->scale.x = child_scale;
        }
    }

    memcpy(&ret, &sprite, sizeof(ret));
    return ret;
}

void *ActorCore_Leaf_0080(void *sprite_ptr) {
    EtaEffectSprite *sprite = sprite_ptr;
    void *raw_table = &gStaticData_0414;
    const EtaPhaseCallback *handlers = raw_table;

    UiSprite_Step_0162(sprite);
    return handlers[sprite->phase](sprite);
}

s32 ActorCore_Math_0081(void *sprite_ptr, f32 unused_dt) {
    EtaEffectSprite *sprite = sprite_ptr;
    EtaSpriteUserData *user_data = UiSprite_Step_0162(sprite);
    s32 period = user_data->total_frames / user_data->repeat_count;
    s32 phase_tick = (s32)(sprite->frame_timer % period);
    s32 half_period = (s32)((f64)period * 0.5);
    EtaFigureNode *child;
    s32 idx;

    (void)unused_dt;
    ActorCore_Leaf_0076(sprite);

    idx = 0;
    child = user_data->root_figure->first_child;
    while (idx < 15 && child != NULL) {
        idx++;
        if (phase_tick < half_period) {
            child->alpha = (u8)(((f32)phase_tick / (f32)half_period) * 48.0f);
        } else {
            child->alpha = (u8)((1.0 - ((f64)((f32)(phase_tick - half_period) / (f32)half_period))) * 48.0);
        }
        child = child->next_sibling;
    }

    sprite->frame_timer++;
    if ((s32)sprite->frame_timer >= user_data->total_frames) {
        sprite->frame_timer = 0;
        sprite->phase++;
    }

    return 0;
}

s32 ActorCore_Leaf_0082(s32 flags, void *node_ptr, f32 radius, f32 height, f32 dt, void *state_ptr) {
    EtaFigureNode *fig = node_ptr;
    u32 *state_word = state_ptr;
    u32 packed = *state_word;
    u16 primary_timer = (u16)((packed >> 16) & 0xFFFFU);
    u16 secondary_timer = (u16)(packed & 0xFFFFU);
    f32 work_speed = 0.0f;
    f32 base_rate = 0.0f;
    f32 floor_ref = 0.0f;
    u32 work_flags = 0;
    f32 step_scale;
    s32 result = 0;

    memcpy(&work_speed, &gWorkMem_0392, sizeof(work_speed));
    memcpy(&base_rate, &kFloatConst_0276, sizeof(base_rate));
    memcpy(&floor_ref, &kFloatConst_0002, sizeof(floor_ref));
    memcpy(&work_flags, &gWorkMem_0124, sizeof(work_flags));

    step_scale = dt / (work_speed / base_rate);
    if ((f64)step_scale > 2.0) {
        step_scale = 2.0f;
    }

    if (work_flags & 0x10U) {
        f32 dist_from_ref = (radius < floor_ref) ? -(radius - floor_ref) : (radius - floor_ref);

        if ((f64)dist_from_ref > 1.0) {
            f32 half_scale = step_scale * 0.5f;
            u16 rate_a = (u16)(half_scale * 10.0f);
            u16 rate_b;

            if (rate_a != 0) {
                u16 limit_a = (u16)(base_rate / (f32)rate_a);
                result = limit_a;
                if (limit_a < primary_timer) {
                    if (flags & 0x10000) {
                        ActorCore_Leaf_0083(&fig->pos, radius, height);
                    }
                    primary_timer = 0;
                }
            } else {
                f64 half_base = (f64)base_rate * 0.5;
                if (half_base < (f64)primary_timer) {
                    if (CoreObj_Leaf_0102((u16)half_base) == 0) {
                        if (flags & 0x10000) {
                            ActorCore_Leaf_0083(&fig->pos, radius, height);
                        }
                        primary_timer = 0;
                    }
                }
            }

            rate_b = (u16)(half_scale * 4.0f);
            result = rate_b;
            if (rate_b != 0) {
                u16 limit_b = (u16)(base_rate / (f32)rate_b);
                result = limit_b;
                if (limit_b < secondary_timer) {
                    if (flags & 0x20000) {
                        result = ActorCore_Leaf_0084(0x20000, fig, radius, height, CoreObj_Leaf_0102(2) + 1);
                    }
                    if (flags & 0x40000) {
                        result = ActorCore_Leaf_0084(0x40000, fig, radius, height, CoreObj_Leaf_0102(2) + 1);
                    }
                    secondary_timer = 0;
                }
            } else {
                secondary_timer = 0;
            }
        } else {
            f32 scaled_height = height / 3.0f;
            u16 rate_low = (u16)(step_scale * 0.5f * 10.0f);

            result = rate_low;
            if (rate_low != 0) {
                u16 limit_low = (u16)(base_rate / (f32)rate_low);
                result = limit_low;
                if (limit_low < primary_timer) {
                    if (flags & 0x10000) {
                        EtaFigureNode *branch_root = fig->first_child->first_child->next_sibling;
                        EtaFigureNode *leaf_a = branch_root->first_child->first_child;
                        f32 y_check_a = leaf_a->extra.alt_pos.y;
                        f32 y_check_b = leaf_a->extra.alt_pos.y;

                        if (y_check_a < y_check_b) {
                            ActorCore_Leaf_0083(&leaf_a->extra.alt_pos, radius, scaled_height);
                        } else {
                            EtaFigureNode *leaf_b = branch_root->next_sibling->first_child->first_child;
                            ActorCore_Leaf_0083(&leaf_b->extra.alt_pos, radius, scaled_height);
                        }
                    }
                    primary_timer = 0;
                }
            }
        }
    }

    *state_word = (((u32)(primary_timer + 1)) << 16) | ((u32)((secondary_timer + 1) & 0xFFFFU));
    return result;
}

void *ActorCore_Leaf_0083(void *pos_ptr, f32 target_y, f32 scale_base) {
    Vec3f spawn_pos;
    void *raw_desc = &gStaticData_0325;
    const EtaSpriteSpawnDesc *desc_tmpl = raw_desc;
    EtaSpriteSpawnDesc spawn_desc = *desc_tmpl;
    EtaEffectSprite *sprite;

    Archive_Leaf_0097(&spawn_pos, pos_ptr);
    spawn_pos.y = target_y;
    spawn_desc.flags |= 0x100000U;
    sprite = UiSprite_Step_0115(0, 0x27, &spawn_pos, NULL, &spawn_desc, 0x20000000);
    if (sprite != NULL) {
        void *raw_fig_scale = &gStaticData_1294;
        void *raw_spr_scale = &gStaticData_1295;
        const f64 *fig_scale_mul = raw_fig_scale;
        const f64 *spr_scale_mul = raw_spr_scale;
        f64 base_d = (f64)scale_base;
        f32 fig_scale = (f32)(base_d * (*fig_scale_mul));
        f32 spr_scale = (f32)(base_d * (*spr_scale_mul));
        u16 prev_angle;

        UiSprite_Step_0151(sprite, 2, 0x40);
        sprite->figure->scale.z = fig_scale;
        sprite->figure->scale.y = fig_scale;
        sprite->figure->scale.x = fig_scale;
        prev_angle = sprite->angle_52;
        sprite->scale_5C.z = spr_scale;
        sprite->scale_5C.y = spr_scale;
        sprite->scale_5C.x = spr_scale;
        sprite->angle_52 = (u16)((f64)prev_angle);
    }

    return sprite;
}

s32 ActorCore_Leaf_0084(s32 flags, void *node_ptr, f32 vel_y, f32 radius, s32 count) {
    EtaFigureNode *fig = node_ptr;
    void *raw_a = &gStaticData_0415;
    void *raw_b = &gStaticData_0416;
    void *raw_desc = &gStaticData_0319;
    const Vec3f *init_a = raw_a;
    const Vec3f *init_b = raw_b;
    const EtaSpriteSpawnDesc *desc_tmpl = raw_desc;
    Vec3f unused_a = *init_a;
    Vec3f unused_b = *init_b;
    EtaSpriteSpawnDesc spawn_desc = *desc_tmpl;
    void *raw_1296 = &gStaticData_1296;
    void *raw_1297 = &gStaticData_1297;
    void *raw_1298 = &gStaticData_1298;
    void *raw_1299 = &gStaticData_1299;
    void *raw_1300 = &gStaticData_1300;
    void *raw_1301 = &gStaticData_1301;
    const f64 *p_speed = raw_1296;
    const f64 *p_min = raw_1297;
    const f64 *p_span = raw_1298;
    const f64 *p_rand = raw_1299;
    const f64 *p_size = raw_1300;
    const f64 *p_damp = raw_1301;
    f64 k_speed = *p_speed;
    f64 k_min = *p_min;
    f64 k_span = *p_span;
    f64 k_rand = *p_rand;
    f64 k_size = *p_size;
    f64 k_damp = *p_damp;
    f32 base_rate = 0.0f;
    f32 work_speed = 0.0f;
    s32 side;

    (void)unused_a;
    (void)unused_b;
    memcpy(&base_rate, &kFloatConst_0276, sizeof(base_rate));
    memcpy(&work_speed, &gWorkMem_0392, sizeof(work_speed));

    spawn_desc.flags |= 0x100000U;
    for (side = 0; side < 2; side++) {
        if (flags & (0x20000 << side)) {
            Vec3f spawn_pos;
            Vec3f vel_dir;
            u16 yaw = fig->rot.y;
            s32 i;

            spawn_pos.y = 0.0f;
            if (side == 0) {
                spawn_pos.x = ((f32)sins(yaw) / 32768.0f) * 2.0f * radius;
                spawn_pos.z = ((f32)coss(yaw) / 32768.0f) * 2.0f * radius;
                Archive_Leaf_0095(&spawn_pos, &fig->pos, &spawn_pos);
                vel_dir.y = 0.0f;
                spawn_pos.y = vel_y;
                vel_dir.x = (f32)sins(yaw) / 32768.0f;
                vel_dir.z = (f32)coss(yaw) / 32768.0f;
            } else {
                spawn_pos.x = -((f32)sins(yaw) / 32768.0f) * 2.0f * radius;
                spawn_pos.z = -((f32)coss(yaw) / 32768.0f) * 2.0f * radius;
                Archive_Leaf_0095(&spawn_pos, &fig->pos, &spawn_pos);
                vel_dir.y = 0.0f;
                spawn_pos.y = vel_y;
                vel_dir.x = -(f32)sins(yaw) / 32768.0f;
                vel_dir.z = -(f32)coss(yaw) / 32768.0f;
            }

            for (i = 0; i < count; i++) {
                EtaEffectSprite *sprite = UiSprite_Step_0115(0, 0x1D, &spawn_pos, NULL, &spawn_desc, 0x20000000);
                if (sprite != NULL) {
                    f64 scale_factor = k_size * (f64)radius;
                    f32 spr_scale;
                    f32 speed;
                    EtaFigureExtra *ext;

                    UiSprite_Step_0151(sprite, 2, 0x40);
                    spr_scale = (f32)((((f64)(u16)CoreObj_Leaf_0102(10000) * k_rand * k_span) + k_min) * scale_factor);
                    sprite->figure->scale.z = spr_scale;
                    sprite->figure->scale.y = spr_scale;
                    sprite->figure->scale.x = spr_scale;

                    UiSprite_Step_0150(sprite, (u16)base_rate);
                    UiSprite_Step_0144(sprite, -1, 0x800);
                    UiSprite_Step_0144(sprite, (s32)0xA0A0A0FFU, 0x400);
                    UiSprite_Step_0145(sprite, (u8)(CoreObj_Leaf_0102(3) + 1));
                    sprite->figure->render_mode = 2;
                    UiSprite_Step_0147(sprite, 0);

                    speed = (f32)((((f64)(u16)CoreObj_Leaf_0102(10000) * k_rand * k_span) + k_min) * k_speed);
                    ActorCore_Leaf_0085(&vel_dir, 0x2000, speed, &vel_dir);
                    if (vel_dir.y < 0.0f) {
                        vel_dir.y = -vel_dir.y;
                    }

                    ext = &sprite->figure->extra;
                    UiSprite_Step_0152(sprite, ActorCore_Leaf_0040);
                    if (sprite->flags & 0x20U) {
                        UiSprite_Step_0151(sprite, 0x20, 0x40);
                        UiSprite_Step_0142(sprite, (s16)base_rate, 0, 0);
                    }

                    ext->spin_x = 0.0f;
                    ext->spin_y = 0.0f;
                    ext->alt_pos.x = (f32)(((f64)(work_speed / base_rate) * k_damp) + 1.0);
                    CoreObj_Leaf_0011(&vel_dir, &ext->velocity, sizeof(Vec3f));
                }
            }
        }
    }

    return side;
}

s32 ActorCore_Leaf_0085(void *in_vec_ptr, s32 angle_range, f32 speed, void *out_vec_ptr) {
    Vec3f *in_vec = in_vec_ptr;
    Vec3f *out_vec = out_vec_ptr;
    Vec3f axis;
    Vec3f local_vec;
    EtaMtxF rot_mtx;
    void *raw_eps = &gStaticData_1302;
    void *raw_rand_scale = &gStaticData_1303;
    const f32 *eps_ptr = raw_eps;
    const f64 *rand_scale_ptr = raw_rand_scale;
    s32 rand_angle;
    u16 spin_angle;

    axis = *in_vec;
    if (axis.x == 0.0f && axis.z == 0.0f) {
        axis.x = *eps_ptr;
    }

    rand_angle = CoreObj_Leaf_0102((angle_range * 2) & 0xFFFF) - angle_range;
    local_vec.x = ((f32)coss((u16)rand_angle) / 32768.0f) * speed;
    local_vec.y = ((f32)sins((u16)rand_angle) / 32768.0f) * speed;
    local_vec.z = 0.0f;

    spin_angle = (u16)(s16)((f64)CoreObj_Leaf_0102(10000) * (*rand_scale_ptr) * 65536.0);
    CoreObj_Math_0092(&rot_mtx, spin_angle, axis.x, axis.y, axis.z);
    Archive_Leaf_0110(&local_vec, &local_vec, &rot_mtx);
    *out_vec = local_vec;

    return 0;
}

void ActorCore_Leaf_0086(void *dst_ptr, void *src_ptr, void *offset_ptr) {
    EtaFigureNode *dst = dst_ptr;
    EtaFigureNode *src = src_ptr;
    Vec3f *offset = offset_ptr;
    EtaMtxF mtx;
    Vec3f pos_work;
    Vec3f unused_vec;
    Vec3s rot_work;

    if (dst == NULL || src == NULL) {
        return;
    }

    CoreObj_Leaf_0010(&mtx, sizeof(mtx));
    CoreObj_Leaf_0010(&pos_work, sizeof(pos_work));
    CoreObj_Leaf_0010(&unused_vec, sizeof(unused_vec));
    CoreObj_Leaf_0010(&rot_work, sizeof(rot_work));

    if (src->flags & 0x8000U) {
        CoreMath_Step_0098(src);
        CoreObj_Math_0089(&src->extra, &pos_work, &rot_work);
        CoreObj_Leaf_0011(&src->extra, &mtx, sizeof(mtx));
    } else {
        CoreObj_Math_0086(&mtx, &src->rot, &src->pos, &src->scale);
        rot_work = src->rot;
    }

    pos_work = *offset;
    Archive_Leaf_0110(&pos_work, &pos_work, &mtx);
    dst->pos = pos_work;
    dst->rot = rot_work;
}

void ActorCore_Math_0087(void *out_mtx_ptr, void *up_vec_ptr, void *dir_ptr) {
    void *raw_ref = &gStaticData_0417;
    const Vec3f *ref_init = raw_ref;
    Vec3f ref_vec = *ref_init;
    Vec3f dir;
    Vec3f transformed;
    EtaMtxF basis;
    void *raw_eps_x = &gStaticData_1304;
    void *raw_eps_yz = &gStaticData_1305;
    const f32 *p_eps_x = raw_eps_x;
    const f32 *p_eps_yz = raw_eps_yz;
    f32 eps_x = *p_eps_x;
    f32 eps_yz = *p_eps_yz;
    f32 xz_len;
    f32 total_len;
    f32 nx;
    f32 nz;
    f32 horiz_cos;
    f32 pitch_sin;
    f32 neg_nx;
    f32 pos_nx;
    f32 neg_pitch_sin;
    s32 angle_units;
    f32 angle_deg;

    CoreObj_Leaf_0011(dir_ptr, &dir, sizeof(dir));
    if (dir.x == 0.0f) {
        dir.x = eps_x;
    }
    if (dir.y == 0.0f) {
        dir.y = eps_yz;
    }
    if (dir.z == 0.0f) {
        dir.z = eps_yz;
    }

    xz_len = __osSdkHelper_118((dir.x * dir.x) + (dir.z * dir.z));
    nz = dir.z / xz_len;
    nx = dir.x / xz_len;
    total_len = __osSdkHelper_118((dir.y * dir.y) + (xz_len * xz_len));
    pitch_sin = dir.y / total_len;
    horiz_cos = xz_len / total_len;
    neg_nx = -nx;
    pos_nx = -neg_nx;
    neg_pitch_sin = -pitch_sin;

    basis.mf[0][0] = nz;
    basis.mf[0][1] = neg_pitch_sin * pos_nx;
    basis.mf[0][2] = pos_nx * horiz_cos;
    basis.mf[0][3] = 0.0f;

    basis.mf[1][0] = 0.0f;
    basis.mf[1][1] = horiz_cos;
    basis.mf[1][2] = pitch_sin;
    basis.mf[1][3] = 0.0f;

    basis.mf[2][0] = neg_nx;
    basis.mf[2][1] = neg_pitch_sin * nz;
    basis.mf[2][2] = horiz_cos * nz;
    basis.mf[2][3] = 0.0f;

    basis.mf[3][0] = 0.0f;
    basis.mf[3][1] = 0.0f;
    basis.mf[3][2] = 0.0f;
    basis.mf[3][3] = 1.0f;

    Archive_Leaf_0110(&transformed, up_vec_ptr, &basis);
    angle_units = Archive_Math_0105(&transformed, &ref_vec);
    if (transformed.x > 0.0f) {
        angle_units = -angle_units;
    }

    angle_deg = (f32)angle_units * 0.005493164f;
    __osSdkHelper_034(out_mtx_ptr, angle_deg, -dir.x, -dir.y, -dir.z);
}

void ActorCore_Leaf_0088(void *sprite_ptr) {
    EtaEffectSprite *sprite = sprite_ptr;
    EtaFigureNode *fig = sprite->figure;
    EtaFigureExtra *ext = &fig->extra;
    void *raw_damp = &gStaticData_1306;
    const f32 *damp_ptr = raw_damp;

    ext->vertical_accum += ext->gravity;
    if ((ext->floor_y + 5.0f) < fig->pos.y) {
        fig->pos.x += ext->velocity.x;
        fig->pos.y += ext->velocity.y + ext->vertical_accum;
        fig->pos.z += ext->velocity.z;
        fig->scale.z += ext->scale_step;
        fig->scale.y = fig->scale.z;
        fig->scale.x = fig->scale.z;
        return;
    }

    fig->pos.x += ext->velocity.x * (*damp_ptr);
    fig->pos.z += ext->velocity.z * (*damp_ptr);
    fig->scale.z += ext->scale_step * 3.0f;
    fig->scale.y = fig->scale.z;
    fig->scale.x = fig->scale.z;
    UiSprite_Step_0145(sprite, 1);
}

s32 ActorCore_Leaf_0089(void *parent_ptr, void *pos_ptr, void *dir_ptr) {
    void *node;
    EtaBeamWork *work;
    f32 base_rate = 0.0f;
    s32 ret = 0;

    node = ObjectNode_CreateChild(parent_ptr, 0x2182);
    if (node == NULL) {
        return 0;
    }

    work = CoreObj_Step_0067(node, 0, sizeof(EtaBeamWork), 0);
    if (work == NULL) {
        CvlObjectNode *obj = node;
        obj->callback(node);
        return 0;
    }

    memcpy(&base_rate, &kFloatConst_0276, sizeof(base_rate));
    CoreObj_Leaf_0011(pos_ptr, &work->origin, sizeof(Vec3f));
    CoreObj_Leaf_0011(dir_ptr, &work->dir, sizeof(Vec3f));
    Archive_Math_0102(&work->dir, &work->dir);
    work->range = 500.0f;
    work->owner_id = -1;
    work->color_rgba = 0x52FEFFFFU;
    work->radius = 10.0f;
    work->speed = 300.0f / base_rate;

    memcpy(&ret, &node, sizeof(ret));
    return ret;
}

void *ActorCore_Leaf_0090(void *parent_ptr, void *pos_ptr, f32 val_4c, f32 val_50, f32 val_48) {
    EtaPointEffectNode *node = CoreObj_Step_0054(parent_ptr, 0x215F);

    if (node != NULL) {
        Archive_Leaf_0097(&node->pos, pos_ptr);
        node->val_4C = val_4c;
        node->val_50 = val_50;
        node->flags |= 2U;
        node->val_48 = val_48;
    }

    return node;
}

void *ActorCore_Leaf_0091(void *parent_ptr, void *pos_ptr, f32 val_4c, f32 val_48) {
    Vec3f *src_pos = pos_ptr;
    EtaPointEffectNode *node = ObjectNode_CreateChild(parent_ptr, 0x215F);

    if (node != NULL) {
        node->pos = *src_pos;
        node->val_48 = val_48;
        node->flags |= 1U;
        node->val_4C = val_4c;
    }

    return node;
}

void *ActorCore_Leaf_0092(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    void *raw_table = &gStaticData_0420;
    const EtaStateStepCallback *handlers = raw_table;
    s16 depth = (s16)(node->state_depth + 1);
    s32 slot_base = (s32)depth * 2;

    node->state_depth = depth;
    node->state_stack[slot_base]++;
    handlers[node->state_stack[slot_base + 1]](node);
    node->state_depth = (s16)(node->state_depth - 1);

    return node;
}
