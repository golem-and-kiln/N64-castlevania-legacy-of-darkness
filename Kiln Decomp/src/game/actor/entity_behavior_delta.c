/* Impact burst, spark ring, and debris particle effect spawners and updaters. */

#include "game_api.h"
#include "actor/entity_behavior_delta.h"

s32 ActorCore_Math_0053(s32 flags, void *pos, void *dir_a, void *dir_b, f32 scale, f32 speed_scale, s32 color_primary, s32 color_secondary) {
    Vec3f axis_a;
    Vec3f cross;
    Vec3f vel;
    Vec3f scale_vec;
    Vec3f mid_pos;
    void *gs_raw = &gGameState;
    const CvlGameStateFloatHeader *gs = gs_raw;
    CvlDeltaObj *ring_obj;
    f32 abs_dot;
    f32 one_minus_dot;
    s32 i;
    s32 result = 0;

    Archive_Math_0102(dir_a, dir_a);
    Archive_Math_0102(dir_b, dir_b);
    Archive_Math_0109(&axis_a, dir_a, dir_b);
    Archive_Math_0112(&cross, dir_a, dir_b);

    if (Archive_Leaf_0103(dir_a, dir_b) < 0.0f) {
        abs_dot = -Archive_Leaf_0103(dir_a, dir_b);
    } else {
        abs_dot = Archive_Leaf_0103(dir_a, dir_b);
    }
    one_minus_dot = 1.0f - abs_dot;

    if (Archive_Math_0093(&cross) == 0.0f) {
        cross.y = 9.99999975e-06f;
    }

    if (!(flags & 1)) {
        for (i = 0; i < 3; i++) {
            CvlDeltaObj *spark_obj = UiSprite_Step_0114(0, 0x1E, 0x1E, pos, NULL, 0x20000000);
            if (spark_obj != NULL) {
                CvlDeltaFigNode *fig = spark_obj->figure;
                void *work_raw = fig->work;
                CvlSparkWork *spark = work_raw;
                f32 dt = gs->frame_delta / gs->frame_scale;
                f32 spark_scale = (f32)((((f64)(u32)CoreObj_Leaf_0102(10000) * 0.0001 * 0.2) + 0.8) * (0.07f * scale));
                f32 rand_speed;

                scale_vec.x = spark_scale;
                scale_vec.y = spark_scale;
                scale_vec.z = spark_scale;
                UiSprite_Math_0138(spark_obj, &scale_vec, 0x8000);
                UiSprite_Step_0150(spark_obj, 0);
                UiSprite_Step_0144(spark_obj, (s32)0x505050FFU, 0x800);
                UiSprite_Step_0144(spark_obj, 0x60, 0x400);
                UiSprite_Step_0145(spark_obj, 1);
                spark_obj->lifetime = (s16)(u32)(gs->frame_scale * 0.3f);

                rand_speed = (f32)((((f64)(u32)CoreObj_Leaf_0102(10000) * 0.0001 * 0.8) + 0.6) * (f64)(3.0f * dt) * (f64)speed_scale);
                ActorCore_Leaf_0085(&axis_a, 0x1000, rand_speed, &vel);
                UiSprite_Step_0152(spark_obj, ActorCore_Leaf_0040);

                if (spark_obj->flags & 0x20) {
                    UiSprite_Step_0151(spark_obj, 0x20, 0x40);
                    UiSprite_Step_0142(spark_obj, (s16)gs->frame_scale, 0, 0);
                }

                spark->vel_decay = 0.0f;
                spark->scale_rate = dt * 0.02f;
                spark->drag = (f32)(((f64)dt * (-0.35)) + 1.0);
                CoreObj_Leaf_0011(&vel, &spark->vel, sizeof(Vec3f));
            }
        }
    }

    if (!(flags & 4)) {
        for (i = 0; i < 3; i++) {
            CvlDeltaObj *spark_obj = UiSprite_Step_0114(0, 0x15, 0x15, pos, NULL, 0x20000000);
            if (spark_obj != NULL) {
                CvlDeltaFigNode *fig = spark_obj->figure;
                void *work_raw = fig->work;
                CvlSparkWork *spark = work_raw;
                f32 dt = gs->frame_delta / gs->frame_scale;
                f32 spark_scale = (f32)((((f64)(u32)CoreObj_Leaf_0102(10000) * 0.0001 * 0.4) + 0.6) * (0.02f * scale));
                f32 rand_speed;

                scale_vec.x = spark_scale;
                scale_vec.y = spark_scale;
                scale_vec.z = spark_scale;
                UiSprite_Math_0138(spark_obj, &scale_vec, 0x8000);
                UiSprite_Step_0150(spark_obj, (u16)(u32)((f64)gs->frame_scale * 0.2));
                UiSprite_Step_0151(spark_obj, 0x20, 0x40);
                UiSprite_Step_0142(spark_obj, 0x1E, 0, 0);
                UiSprite_Step_0144(spark_obj, color_primary, 0x800);
                UiSprite_Step_0144(spark_obj, color_secondary, 0x400);
                UiSprite_Step_0145(spark_obj, 1);
                spark_obj->lifetime = (s16)(u32)(gs->frame_scale * 0.3f);

                rand_speed = (f32)((((f64)(u32)CoreObj_Leaf_0102(10000) * 0.0001 * 0.8) + 0.6) * (f64)(3.0f * dt) * (f64)speed_scale);
                ActorCore_Leaf_0085(&axis_a, 0x1000, rand_speed, &vel);
                UiSprite_Step_0152(spark_obj, ActorCore_Leaf_0040);

                if (spark_obj->flags & 0x20) {
                    UiSprite_Step_0151(spark_obj, 0x20, 0x40);
                    UiSprite_Step_0142(spark_obj, (s16)gs->frame_scale, 0, 0);
                }

                spark->vel_decay = 0.0f;
                spark->scale_rate = dt * (-0.02f);
                spark->drag = (f32)(((f64)dt * (-0.35)) + 1.0);
                CoreObj_Leaf_0011(&vel, &spark->vel, sizeof(Vec3f));
            }
        }
    }

    Archive_Math_0094(&mid_pos, dir_b, 0.5f);
    Archive_Leaf_0095(&mid_pos, &mid_pos, pos);

    ring_obj = NULL;
    if (!(flags & 2)) {
        ring_obj = UiSprite_Step_0114(0, 0x20, 0xF, &mid_pos, NULL, 0x20000000);
        if (ring_obj != NULL) {
            f32 ring_xy = (1.0f - (one_minus_dot / 4.0f)) * 0.01f * scale;

            scale_vec.x = ring_xy;
            scale_vec.y = ring_xy;
            scale_vec.z = ((one_minus_dot * 2.0f) + 1.0f) * 0.01f * scale;
            UiSprite_Math_0138(ring_obj, &scale_vec, 0x8000);
            UiSprite_Step_0153(ring_obj);
            UiSprite_Step_0147(ring_obj, (u16)(u32)((f64)gs->frame_scale * 1.5));
            ActorCore_Leaf_0052(ring_obj, dir_b, &cross);
            UiSprite_Step_0144(ring_obj, 0x20050590, 0x800);
            UiSprite_Step_0144(ring_obj, 0x60, 0x400);
        }
    }

    if (!(flags & 4)) {
        CvlDeltaObj *ring2_obj = UiSprite_Step_0114(0, 0x18, 0xF, &mid_pos, NULL, 0x30000000);
        if (ring2_obj != NULL) {
            f32 ring_xz = (1.0f - (one_minus_dot / 3.0f)) * 0.015f * scale;

            scale_vec.x = ring_xz;
            scale_vec.z = ring_xz;
            scale_vec.y = (f32)((((f64)one_minus_dot * 1.5) + 1.0) * 0.015 * (f64)scale);
            UiSprite_Math_0138(ring2_obj, &scale_vec, 0x8000);
            UiSprite_Step_0150(ring2_obj, (u16)(u32)((f64)gs->frame_scale * 0.07));
            UiSprite_Step_0147(ring2_obj, 0);
            ActorCore_Leaf_0052(ring2_obj, &cross, dir_b);
            UiSprite_Step_0144(ring2_obj, color_primary, 0x800);
            UiSprite_Step_0144(ring2_obj, color_secondary, 0x400);
        }
    }

    memcpy(&result, &ring_obj, sizeof(result));
    return result;
}

void *ActorCore_Leaf_0054(s32 kind_id, void *dir, s32 count, f32 speed) {
    void *raw_spawn_pos = &gStaticData_0395;
    const Vec3f *default_spawn_pos = raw_spawn_pos;
    Vec3f spawn_pos = *default_spawn_pos;
    CvlDeltaObj *emitter = UiSprite_Step_0114(kind_id, 0, 0, &spawn_pos, NULL, 0x20800000);

    if (emitter != NULL) {
        CvlDeltaFigNode *fig = emitter->figure;
        CvlDeltaFigNode *group_fig = CoreObj_Math_0131(0x10, fig);
        CvlDebrisConfig *cfg;
        s32 i;

        if (group_fig != NULL) {
            group_fig->flags |= 0x60;
            for (i = 0; i < 3; i++) {
                CvlDeltaFigNode *sub_fig = CoreObj_Math_0132(0x1000, emitter->figure->first_child);
                if (sub_fig != NULL) {
                    void *data_ptr = &gStaticData_0296;
                    u32 data_addr = 0;

                    memcpy(&data_addr, &data_ptr, sizeof(data_addr));
                    sub_fig->type_id |= 0x200;
                    sub_fig->flags |= 0x1080;
                    sub_fig->dlist_addr = CVL_SEG06_OFF_03D038 | 0x40000000U;
                    sub_fig->dlist_param = 0xB2;
                    sub_fig->data_addr = data_addr & 0x00FFFFFFU;
                    CoreMath_Leaf_0187(sub_fig, 0, (s32)0xF5A04FFFU);
                    CoreMath_Leaf_0187(sub_fig, 1, (s32)0xF5333380U);
                    CoreMath_Leaf_0187(sub_fig, 2, 1);
                    sub_fig->angle_z = (s16)(s32)((f64)(u32)CoreObj_Leaf_0102(10000) * 0.0001 * 65536.0);
                }
            }
        }

        UiSprite_Step_0152(emitter, ActorCore_Leaf_0055);
        cfg = UiSprite_Step_0162(emitter);
        if (cfg != NULL) {
            void *gs_raw = &gGameState;
            const CvlGameStateFloatHeader *gs = gs_raw;
            void *raw_default_dir = &gStaticData_0396;
            const Vec3f *default_dir = raw_default_dir;
            Vec3f fallback_dir = *default_dir;
            f32 dt = gs->frame_delta / gs->frame_scale;

            cfg->lifetime = (s32)(u32)(gs->frame_scale * 0.3f);
            cfg->gravity = (f32)((f64)dt * (-0.13));
            cfg->drag = (f32)(((f64)dt * 0.0) + 1.0);
            cfg->count = 1;
            cfg->emit_param_14 = 5;
            cfg->emit_param_16 = 5;
            cfg->color_primary = (s32)0xFFA000FFU;
            cfg->color_secondary = (s32)0xFF0000FFU;
            cfg->emit_param_10 = 0x12;
            CoreObj_Leaf_0011((dir != NULL) ? dir : &fallback_dir, &cfg->dir, sizeof(Vec3f));
            cfg->spread_angle = (count != 0) ? count : 1;
            cfg->speed = (speed != 0.0f) ? speed : (f32)((f64)dt * 1.5);
            return emitter;
        }

        UiSprite_Step_0154(emitter);
        return NULL;
    }

    return NULL;
}

s32 ActorCore_Leaf_0055(void *obj) {
    CvlDeltaObj *emitter = obj;
    CvlDeltaFigNode *fig = emitter->figure;
    CvlDebrisConfig *cfg = UiSprite_Step_0162(emitter);
    Vec3f base_pos;
    Vec3f base_dir;
    CvlDeltaFigNode *debris_fig;
    s32 i;

    if (fig->flags & 0x8000) {
        f32 mat[16];
        void *pwork_raw = fig->work;
        const CvlParentFigWork *pwork = pwork_raw;

        CoreMath_Step_0098(fig);
        base_pos = pwork->world_pos;
        CoreObj_Leaf_0011(&cfg->dir, &base_dir, sizeof(Vec3f));
        CoreObj_Leaf_0011(fig->work, mat, 0x40);
        Archive_Leaf_0110(&base_dir, &base_dir, mat);
        base_dir.x -= base_pos.x;
        base_dir.y -= base_pos.y;
        base_dir.z -= base_pos.z;
    } else {
        base_pos = fig->pos;
        CoreObj_Leaf_0011(&cfg->dir, &base_dir, sizeof(Vec3f));
    }

    Archive_Leaf_0097(&fig->first_child->pos, &base_pos);

    debris_fig = fig->first_child->first_child;
    while (debris_fig != NULL) {
        debris_fig->rot_f.x = (f32)((f64)(u32)CoreObj_Leaf_0102(10000) * 0.0001 * 3.0);
        debris_fig->rot_f.y = (f32)((f64)(u32)CoreObj_Leaf_0102(10000) * 0.0001 * 1.5);
        debris_fig->rot_f.z = (f32)((f64)(u32)CoreObj_Leaf_0102(10000) * 0.0001 * 1.5);
        debris_fig = debris_fig->next_sibling;
    }

    for (i = 0; i < cfg->count; i++) {
        CvlDeltaObj *child = UiSprite_Step_0114(0, 0x2E, 0xF, &base_pos, NULL, 0x20000000);
        if (child != NULL) {
            CvlDeltaFigNode *child_fig;
            void *cwork_raw;
            CvlDebrisWork *debris;
            Vec3f vel;
            Vec3f scale_vec;
            f32 speed_rand;
            f32 vel_speed;
            f32 rot_scale;
            f32 child_scale;

            UiSprite_Step_0160(child);
            UiSprite_Step_0152(child, ActorCore_Leaf_0056);

            if (CoreObj_Leaf_0102(3) != 0) {
                UiSprite_Step_0144(child, cfg->color_primary, 0x800);
                UiSprite_Step_0144(child, cfg->color_secondary, 0x400);
            } else {
                UiSprite_Step_0144(child, (s32)0xFFA055FFU, 0x800);
                UiSprite_Step_0144(child, cfg->color_secondary, 0x400);
            }

            child_fig = child->figure;
            cwork_raw = child_fig->work;
            debris = cwork_raw;
            debris->gravity = cfg->gravity;
            debris->drag = cfg->drag;
            debris->max_frames = (u32)((((f64)(u32)CoreObj_Leaf_0102(10000) * 0.0001 * 0.2) + 0.9) * (f64)(u32)cfg->lifetime);

            speed_rand = (f32)((f64)(u32)CoreObj_Leaf_0102(10000) * 0.0001 * (f64)cfg->speed);
            ActorCore_Leaf_0085(&base_dir, cfg->spread_angle, speed_rand, &vel);
            UiSprite_Math_0136(child, &vel, 0x4000);

            debris->mode = 0;
            vel_speed = (f32)((((f64)(CoreObj_Leaf_0102(20000) - 10000) * 0.0001 * 0.25) + 1.0) * (f64)cfg->speed);
            ActorCore_Leaf_0085(&base_dir, cfg->spread_angle, vel_speed, &debris->vel);
            debris->rand_range = 4;

            rot_scale = (f32)((((f64)(u32)CoreObj_Leaf_0102(10000) * 0.0001 * 0.6) + 0.7) * (f64)0.006f);
            debris->ang_vel.x = rot_scale;
            debris->ang_vel.y = rot_scale;
            debris->ang_vel.z = rot_scale;

            child_scale = (rot_scale * speed_rand) / cfg->speed;
            scale_vec.x = child_scale;
            scale_vec.y = child_scale;
            scale_vec.z = child_scale;
            UiSprite_Math_0138(child, &scale_vec, 0x8000);
        }
    }

    return 0;
}

s32 ActorCore_Leaf_0056(void *obj) {
    CvlDeltaObj *child = obj;
    CvlDeltaFigNode *fig = child->figure;
    void *cwork_raw = fig->work;
    CvlDebrisWork *debris = cwork_raw;

    fig->rand_param = (s16)CoreObj_Leaf_0102((u16)debris->rand_range);

    if (child->state >= 2) {
        f32 drag;

        debris->gravity_vel += debris->gravity;
        fig->pos.x += debris->vel.x;
        fig->pos.y += debris->vel.y + debris->gravity_vel;
        fig->pos.z += debris->vel.z;

        drag = debris->drag;
        debris->vel.x *= drag;
        debris->vel.y *= drag;
        debris->vel.z *= drag;

        if ((u32)child->frame_timer < debris->max_frames) {
            fig->rot_f.x += debris->ang_vel.x;
            fig->rot_f.y += debris->ang_vel.y;
            fig->rot_f.z += debris->ang_vel.z;
        }

        fig->alpha = (u8)(u32)(255.0f * (f32)(1.0 - (f64)((f32)(u32)child->frame_timer / (f32)debris->max_frames)));
        child->frame_timer++;
        if ((u32)child->frame_timer >= debris->max_frames) {
            UiSprite_Step_0154(child);
        }
    }

    return 0;
}
