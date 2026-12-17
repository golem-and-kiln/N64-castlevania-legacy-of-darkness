/* Particle, lightning bolt, and trail effect behaviors for actors. */

#include "game_api.h"
#include "actor/entity_behavior_beta.h"

static f32 ReadStaticF32(const void *ptr) {
    const f32 *fp = ptr;
    return *fp;
}

static f64 ReadStaticF64(const void *ptr) {
    const f64 *fp = ptr;
    return *fp;
}

static Vec3f ReadStaticVec3f(const void *ptr) {
    const Vec3f *vp = ptr;
    return *vp;
}

static void CopySpriteColorsFromParent(EffectObject *dst, EffectObject *src) {
    s32 primary = UiSprite_Step_0143(src, 0x800);
    s32 secondary;

    if (primary == 0) {
        UiSprite_Step_0144(dst, -1, 0x800);
    } else {
        UiSprite_Step_0144(dst, primary, 0x800);
    }

    secondary = UiSprite_Step_0143(src, 0x400);
    if (secondary == 0) {
        UiSprite_Step_0144(dst, 0xFF70, 0x400);
    } else {
        UiSprite_Step_0144(dst, secondary, 0x400);
    }
}

void ActorCore_Math_0031(void *node) {
    TrailEffectWork *work = UiSprite_Step_0162(node);
    Vec3f pos = ReadStaticVec3f(&gStaticData_0389);
    Vec3f scale = ReadStaticVec3f(&gStaticData_0390);
    Vec3f dir = ReadStaticVec3f(&gStaticData_0391);
    EffectFigure *fig = UiSprite_Step_0160(node);
    Vec3f cur_xz;
    Vec3f prev_xz;
    f32 dist;
    f32 dx;
    s16 yaw;
    void *trail;
    f32 scale_add;
    EffectFigure *trail_fig;
    s16 rand_sign;
    s16 dir_sign;
    f32 r1;
    f32 r2;
    f32 spread_y;
    s16 cos_y;
    s16 sin_y;
    s32 primary_col;
    s32 secondary_col;

    CoreMath_Step_0098(fig);
    pos.x = fig->ext.world.world_pos.x;
    pos.y = fig->ext.world.world_pos.y - work->y_offset;
    pos.z = fig->ext.world.world_pos.z;

    prev_xz.y = ReadStaticF32(&gStaticData_1191);
    prev_xz.x = work->prev_x;
    cur_xz.y = ReadStaticF32(&gStaticData_1191);
    cur_xz.x = pos.x;
    cur_xz.z = pos.z;
    prev_xz.z = work->prev_z;

    work->prev_x = pos.x;
    work->prev_z = pos.z;

    if (CoreObj_Leaf_0102(3) != 0) {
        return;
    }

    dist = Archive_Step_0092(&cur_xz, &prev_xz);
    if (dist < 0.5) {
        return;
    }

    dx = cur_xz.x - prev_xz.x;
    if ((dx == 0.0) && ((cur_xz.z - prev_xz.z) == 0.0)) {
        yaw = 0;
    } else {
        yaw = CoreObj_Math_0112(cur_xz.z - prev_xz.z, dx);
    }

    trail = ActorCore_Leaf_0024(work->trail_id, &pos, work->param_20, work->param_24 * dist);

    primary_col = UiSprite_Step_0143(node, 0x800);
    if (primary_col == 0) {
        UiSprite_Step_0144(trail, (s32)0xDDDDDDFFU, 0x800);
    } else {
        UiSprite_Step_0144(trail, primary_col, 0x800);
    }

    secondary_col = UiSprite_Step_0143(node, 0x400);
    if (secondary_col == 0) {
        UiSprite_Step_0144(trail, (s32)0xDDDDDD70U, 0x400);
    } else {
        UiSprite_Step_0144(trail, secondary_col, 0x400);
    }

    if (trail == NULL) {
        return;
    }

    scale_add = dist / 15.0f;
    scale.x = work->base_scale + scale_add;
    scale.y = work->base_scale + scale_add;
    scale.z = work->base_scale + scale_add;
    UiSprite_Math_0138(trail, &scale, 0x8000);

    trail_fig = UiSprite_Step_0160(trail);
    rand_sign = (s16)((CoreObj_Leaf_0102(2) * 2) - 1);
    dir_sign = rand_sign;

    if ((f32)rand_sign == work->prev_dir_sign) {
        work->same_dir_count += 1.0f;
    } else {
        work->same_dir_count = 0.0f;
    }

    if (work->same_dir_count == 2.0f) {
        dir_sign = (s16)(-rand_sign);
        work->same_dir_count = 0.0f;
    }
    work->prev_dir_sign = (f32)dir_sign;

    r1 = (f32)(u32)CoreObj_Leaf_0102(0x2710);
    spread_y = work->spread_y;
    trail_fig->rot.y = (s16)(yaw + (s16)(((f64)r1 * ReadStaticF64(&gStaticData_1192) * (f64)spread_y * 256.0) - (f64)((spread_y * 256.0f) / 2.0f)) + (s32)((f32)(dir_sign << 8) * work->angle_bias));

    r2 = (f32)(u32)CoreObj_Leaf_0102(0x2710);
    trail_fig->rot.x = (s16)((f64)r2 * ReadStaticF64(&gStaticData_1193) * (f64)work->spread_x * 256.0);

    cos_y = (s16)coss((u16)trail_fig->rot.y);
    dir.x = ((f32)coss((u16)trail_fig->rot.x) / 32768.0f) * ((f32)cos_y / 32768.0f);
    dir.y = (f32)sins((u16)trail_fig->rot.x) / 32768.0f;
    sin_y = (s16)sins((u16)trail_fig->rot.y);
    dir.z = ((f32)coss((u16)trail_fig->rot.x) / 32768.0f) * ((f32)sin_y / 32768.0f);

    ActorCore_Leaf_0028(trail, &dir);
    ActorCore_Leaf_0027(trail, 0.2f);
}

void *ActorCore_Leaf_0032(void *pos, s16 count, f32 scale, s16 dir_y, s16 branch_count) {
    EffectObject *obj = UiSprite_Step_0114(0, 0, 0, pos, NULL, 0x20000000);
    EffectFigure *fig;
    const Vec3f *src_pos = pos;

    if (obj == NULL) {
        return NULL;
    }

    UiSprite_Step_0152(obj, ActorCore_Leaf_0033);

    fig = obj->fig;
    fig->ext.bolt.pos = *src_pos;
    fig->ext.bolt.count = count;
    fig->ext.bolt.scale = scale;
    fig->ext.bolt.scale_decay = ReadStaticF32(&gStaticData_1194);
    fig->ext.bolt.branch_count = branch_count;
    fig->ext.bolt.spread_xz = 10.0f;
    fig->ext.bolt.spread_y = 7.0f;
    fig->ext.bolt.dir_y = dir_y;
    fig->ext.bolt.duration = 0.0f;
    fig->ext.bolt.age = 0.0f;

    if (fig->ext.bolt.count == 0) {
        fig->ext.bolt.count = 10;
    }
    if (fig->ext.bolt.scale == 0.0f) {
        fig->ext.bolt.scale = ReadStaticF32(&gStaticData_1195);
    }
    if (fig->ext.bolt.dir_y == 0) {
        fig->ext.bolt.dir_y = -1;
    }

    UiSprite_Step_0144(obj, 0, 0x800);
    UiSprite_Step_0144(obj, 0, 0x400);
    UiSprite_Step_0151(obj, 8, 0x40);
    UiSprite_Step_0151(obj, 0x1000, 0x40);

    return obj;
}

void ActorCore_Leaf_0033(void *node) {
    EffectObject *obj = node;
    const void *raw = &gStaticData_0392;
    const EffectPhaseHandler *handlers = raw;

    if (obj->fig == NULL) {
        UiSprite_Step_0153(obj);
        return;
    }

    handlers[obj->step_phase](obj);
}

void ActorCore_Leaf_0034(void *node) {
    EffectObject *obj = node;
    s16 can_branch = 1;
    EffectFigure *fig = obj->fig;

    if (fig->ext.bolt.count > 0) {
        f64 scale_factor = ReadStaticF64(&gStaticData_1196);
        f64 rand_step = ReadStaticF64(&gStaticData_1197);

        do {
            Vec3f start = obj->fig->ext.bolt.pos;
            Vec3f end;
            Vec3f mid;
            f32 r_x;
            f32 r_y;
            f32 r_z;
            f32 spread_xz;
            EffectFigure *seg;

            r_x = (f32)(u32)CoreObj_Leaf_0102(0x2710);
            spread_xz = obj->fig->ext.bolt.spread_xz;
            end.x = (f32)(((f64)r_x * rand_step * (f64)spread_xz) - (f64)(spread_xz / 2.0f) + (f64)start.x);

            r_y = (f32)(u32)CoreObj_Leaf_0102(0x2710);
            fig = obj->fig;
            end.y = (f32)(((f64)fig->ext.bolt.dir_y * (((f64)r_y * rand_step * (f64)fig->ext.bolt.spread_y) + 5.0)) + (f64)start.y);

            r_z = (f32)(u32)CoreObj_Leaf_0102(0x2710);
            spread_xz = obj->fig->ext.bolt.spread_xz;
            end.z = (f32)(((f64)r_z * rand_step * (f64)spread_xz) - (f64)(spread_xz / 2.0f) + (f64)start.z);

            if (CoreObj_Leaf_0102(0xF) == 0) {
                f32 r_y2 = (f32)(u32)CoreObj_Leaf_0102(0x2710);
                fig = obj->fig;
                end.y = (f32)((f64)end.y + ((((f64)r_y2 * rand_step * (f64)fig->ext.bolt.spread_y) + 5.0) * (f64)fig->ext.bolt.dir_y * 2.0));
            }

            mid.x = (end.x + start.x) / 2.0f;
            mid.y = (end.y + start.y) / 2.0f;
            mid.z = (end.z + start.z) / 2.0f;

            seg = CoreObj_Math_0131(0x10, obj->fig);
            obj->fig->ext.bolt.count--;

            if (seg == NULL) {
                obj->fig->ext.bolt.count = -1;
            } else {
                const void *pal_ptr = &gStaticData_0296;
                u32 pal_addr = 0;
                f32 dz;
                f32 dx;
                Vec3f p_end;
                Vec3f p_start;
                f64 seg_len;
                s32 col_prim;
                s32 col_sec;

                memcpy(&pal_addr, &pal_ptr, sizeof(pal_addr));

                seg->model_seg_addr = CVL_SEG06_OFF_03E3E8;
                seg->param_40 = 0xB2;
                seg->palette_offset = pal_addr & 0xFFFFFFU;
                seg->type_id |= 0x200;
                seg->flags |= 0x1080;
                seg->param_28 = 0;
                seg->pos = mid;

                col_prim = UiSprite_Step_0143(obj, 0x800);
                if (col_prim == 0) {
                    CoreMath_Leaf_0187(seg, 0, -1);
                } else {
                    CoreMath_Leaf_0187(seg, 0, col_prim);
                }

                col_sec = UiSprite_Step_0143(obj, 0x400);
                if (col_sec == 0) {
                    CoreMath_Leaf_0187(seg, 1, 0xFF70);
                } else {
                    CoreMath_Leaf_0187(seg, 1, col_sec);
                }

                dz = end.z - start.z;
                dx = end.x - start.x;
                if (dz == dx) {
                    end.z = (f32)((f64)end.z + rand_step);
                    dz = end.z - start.z;
                }
                seg->rot.y = ActorCore_Leaf_0038(dx, dz);

                p_end.x = end.x;
                p_end.y = 0.0f;
                p_end.z = end.z;
                p_start.x = start.x;
                p_start.y = 0.0f;
                p_start.z = start.z;
                seg->rot.x = ActorCore_Leaf_0038(start.y - end.y, Archive_Step_0092(&p_end, &p_start));

                seg_len = (f64)Archive_Step_0092(&end, &start) * scale_factor;
                seg->scale.x = obj->fig->ext.bolt.scale;
                seg->scale.y = obj->fig->ext.bolt.scale;
                seg->scale.z = (f32)seg_len;

                obj->fig->ext.bolt.pos = end;
                obj->fig->ext.bolt.scale *= obj->fig->ext.bolt.scale_decay;
            }

            if ((CoreObj_Leaf_0102(0) % 10) == 1) {
                fig = obj->fig;
                if ((fig->ext.bolt.branch_count > 0) && (can_branch == 1) && (fig->ext.bolt.count > 0)) {
                    EffectObject *branch;

                    fig->ext.bolt.branch_count--;
                    can_branch = 0;
                    branch = ActorCore_Leaf_0032(
                        &start,
                        (s16)fig->ext.bolt.count,
                        fig->ext.bolt.scale,
                        (s16)fig->ext.bolt.dir_y,
                        (s16)fig->ext.bolt.branch_count
                    );
                    if (branch != NULL) {
                        CopySpriteColorsFromParent(branch, obj);
                        fig = obj->fig;
                        ActorCore_Leaf_0036(
                            branch,
                            fig->ext.bolt.scale_decay,
                            fig->ext.bolt.spread_xz,
                            fig->ext.bolt.spread_y
                        );
                        ActorCore_Leaf_0037(branch, obj->fig->ext.bolt.duration);
                    }
                }
            }
        } while (obj->fig->ext.bolt.count > 0);
    }

    obj->step_phase++;
}

s32 ActorCore_Leaf_0035(void *node) {
    EffectObject *obj = node;
    EffectFigure *fig = obj->fig;
    f32 frame_rate = ReadStaticF32(&kFloatConst_0276);
    u32 max_age = (u32)(frame_rate * fig->ext.bolt.duration);
    f32 age = fig->ext.bolt.age;

    if (age < (f32)max_age) {
        fig->ext.bolt.age = age + 1.0f;
        return 0;
    }

    return UiSprite_Step_0153(obj);
}

s32 ActorCore_Leaf_0036(void *node, f32 scale_decay, f32 spread_xz, f32 spread_y) {
    EffectObject *obj = node;

    if (obj != NULL) {
        EffectFigure *fig = obj->fig;
        fig->ext.bolt.scale_decay = scale_decay;
        fig->ext.bolt.spread_xz = spread_xz;
        fig->ext.bolt.spread_y = spread_y;

        if (fig->ext.bolt.scale_decay == 0.0f) {
            fig->ext.bolt.scale_decay = ReadStaticF32(&gStaticData_1198);
        }
        if (fig->ext.bolt.spread_xz == 0.0f) {
            fig->ext.bolt.spread_xz = 10.0f;
        }
        if (fig->ext.bolt.spread_y == 0.0f) {
            fig->ext.bolt.spread_y = 7.0f;
        }
    }

    return 0;
}

s32 ActorCore_Leaf_0037(void *node, f32 duration) {
    EffectObject *obj = node;

    if (obj != NULL) {
        EffectFigure *fig = obj->fig;
        fig->ext.bolt.duration = duration;
        if (fig->ext.bolt.duration == 0.0f) {
            fig->ext.bolt.duration = 0.0f;
        }
    }

    return 0;
}

s16 ActorCore_Leaf_0038(f32 a, f32 b) {
    f32 adjusted = a;

    if ((f64)(adjusted - b) == 0.0) {
        adjusted = (f32)((f64)adjusted + ReadStaticF64(&gStaticData_1199));
    }

    return (s16)(CoreObj_Math_0112(adjusted, b) & 0xFFFF);
}

void ActorCore_Leaf_0039(void *out_vec, void *pos_a, void *pos_b, s32 unused) {
    Vec3f *out = out_vec;
    Vec3f *a = pos_a;
    Vec3f *b = pos_b;
    f32 dx = a->x - b->x;
    s16 angle;

    (void)unused;

    if (((f64)dx == 0.0) && ((f64)(a->z - b->z) == 0.0)) {
        a->x = (f32)((f64)a->x + ReadStaticF64(&gStaticData_1200));
        dx = a->x - b->x;
    }

    angle = CoreObj_Math_0112(a->z - b->z, dx);
    out->y = 0.0f;
    out->x = (f32)coss((u16)angle) / 32768.0f;
    out->z = (f32)sins((u16)angle) / 32768.0f;
}

s32 ActorCore_Leaf_0040(void *node) {
    EffectObject *obj = node;
    EffectFigure *fig = obj->fig;
    f32 drag = fig->ext.particle.drag;

    fig->ext.particle.y_accel += fig->ext.particle.gravity;
    fig->ext.particle.vel.x *= drag;
    fig->ext.particle.vel.y *= drag;
    fig->ext.particle.vel.z *= drag;

    fig->pos.x += fig->ext.particle.vel.x;
    fig->pos.y += fig->ext.particle.vel.y + fig->ext.particle.y_accel;
    fig->pos.z += fig->ext.particle.vel.z;

    if (fig->ext.particle.flags & 1) {
        f32 floor_y = fig->ext.particle.min_y;
        if (fig->pos.y < floor_y) {
            fig->pos.y = floor_y;
            if (fig->ext.particle.flags & 3) {
                UiSprite_Step_0153(obj);
            }
        }
    }

    fig->scale.x += fig->ext.particle.scale_vel.x;
    fig->scale.y += fig->ext.particle.scale_vel.y;
    fig->scale.z += fig->ext.particle.scale_vel.z;

    fig->rot.x += fig->ext.particle.rot_vel.x;
    fig->rot.y += fig->ext.particle.rot_vel.y;
    fig->rot.z += fig->ext.particle.rot_vel.z;

    return 0;
}

void *ActorCore_Leaf_0041(s32 unused, s16 spawn_a, s16 spawn_b, s32 count, void *scale_ptr) {
    Vec3f pos = ReadStaticVec3f(&gStaticData_0393);
    Vec3f default_scale = ReadStaticVec3f(&gStaticData_0394);
    EffectObject *obj = UiSprite_Step_0114(0, 0, 0, &pos, NULL, 0x20800000);
    BurstEmitterWork *work;

    (void)unused;

    if (obj == NULL) {
        return NULL;
    }

    UiSprite_Step_0152(obj, ActorCore_Leaf_0044);

    if (scale_ptr != NULL) {
        UiSprite_Math_0138(obj, scale_ptr, 0x8000);
    } else {
        UiSprite_Math_0138(obj, &default_scale, 0x8000);
    }

    UiSprite_Step_0144(obj, 0, 0x800);
    UiSprite_Step_0144(obj, 0, 0x400);
    obj->alpha_param = 0;
    obj->palette_param = 0xFFFF;
    UiSprite_Step_0151(obj, 0x4000, 0x40);

    work = UiSprite_Step_0162(obj);
    if (work != NULL) {
        const void *gs_raw = &gGameState;
        const EffectGameStateView *gs = gs_raw;
        f32 ratio = gs->scale_num / gs->scale_den;

        work->spawn_a = spawn_a;
        work->spawn_b = spawn_b;
        work->scale_rate = (f32)((f64)ratio * ReadStaticF64(&gStaticData_1201));
        work->duration = 0.5f;
        work->count = count;
        work->speed = 2.0f * (gs->scale_num / gs->scale_den);
        work->mode = 0;
        work->gravity = (f32)(((f64)(gs->scale_num / gs->scale_den) * ReadStaticF64(&gStaticData_1202)) + 1.0);
        return obj;
    }

    UiSprite_Step_0153(obj);
    return NULL;
}

void *ActorCore_Leaf_0042(void *node, f32 scale_rate, f32 duration, f32 speed, f32 gravity) {
    BurstEmitterWork *work = UiSprite_Step_0162(node);

    work->scale_rate = scale_rate;
    work->duration = duration;
    work->speed = speed;
    work->gravity = gravity;

    return work;
}

void ActorCore_Math_0043(void *node, void *dir_vec, f32 angle_range) {
    BurstEmitterWork *work = UiSprite_Step_0162(node);

    work->mode = 1;
    work->angle_range = (s32)angle_range;
    CoreObj_Leaf_0011(dir_vec, &work->dir, 0x0C);
}

void ActorCore_Leaf_0044(void *node) {
    EffectObject *obj = node;
    BurstEmitterWork *work = UiSprite_Step_0162(obj);
    EffectFigure *fig = obj->fig;
    Vec3f spawn_pos;
    u32 idx = 0;

    if (fig->flags & 0x8000) {
        CoreMath_Step_0098(fig);
        spawn_pos = obj->fig->ext.world.world_pos;
    } else {
        spawn_pos = fig->pos;
    }

    if (work->count != 0) {
        f64 k_scale_range = ReadStaticF64(&gStaticData_1203);
        f64 k_0001 = ReadStaticF64(&gStaticData_1204);
        f32 rot_mtx[16];

        do {
            EffectObject *part = UiSprite_Step_0114(0, work->spawn_a, work->spawn_b, &spawn_pos, NULL, 0x20000000);

            if (part != NULL) {
                f32 r_s = (f32)(u32)CoreObj_Leaf_0102(0x2710);
                f32 s_mul = (f32)(((f64)r_s * k_0001 * k_scale_range) + ReadStaticF64(&gStaticData_1205));
                Vec3f part_scale;
                f32 base_dur;
                f32 r_d;
                f32 dur;
                f32 r_v;
                f32 speed;
                Vec3f vel;
                EffectFigure *src_fig;
                EffectFigure *part_fig;

                part_scale.x = obj->fig->scale.x * s_mul;
                part_scale.y = obj->fig->scale.y * s_mul;
                part_scale.z = obj->fig->scale.z * s_mul;
                UiSprite_Math_0138(part, &part_scale, 0x8000);

                base_dur = work->duration;
                r_d = (f32)(u32)CoreObj_Leaf_0102(0x2710);
                dur = (f32)((f64)base_dur + ((f64)work->duration * (((f64)r_d * k_0001 * ReadStaticF64(&gStaticData_1206)) - ReadStaticF64(&gStaticData_1207))));
                UiSprite_Step_0150(part, (u16)(u32)(ReadStaticF32(&kFloatConst_0276) * dur));

                src_fig = obj->fig;
                if ((src_fig->color_primary | src_fig->color_secondary) != 0) {
                    UiSprite_Step_0144(part, (s32)src_fig->color_primary, 0x800);
                    UiSprite_Step_0144(part, (s32)obj->fig->color_secondary, 0x400);
                }

                if (obj->alpha_param != 0) {
                    UiSprite_Step_0145(part, (u8)(obj->alpha_param & 0xFF));
                }

                if (part->flags & 0x20) {
                    UiSprite_Step_0151(part, 0x20, 0x40);
                    UiSprite_Step_0142(part, 0x1E, 0, 0);
                }

                if (obj->palette_param != 0xFFFF) {
                    UiSprite_Step_0147(part, obj->palette_param);
                }

                r_v = (f32)(u32)CoreObj_Leaf_0102(0x2710);
                speed = (f32)((((f64)r_v * k_0001 * ReadStaticF64(&gStaticData_1208)) + ReadStaticF64(&gStaticData_1209)) * (f64)work->speed);

                if (work->mode != 0) {
                    if ((work->dir.x != 0.0f) || (work->dir.z != 0.0f)) {
                        s16 ang1 = (s16)(CoreObj_Leaf_0102((u16)(work->angle_range * 2)) - work->angle_range);
                        f32 r_ang2;
                        s32 ang2;
                        f32 c2;
                        f32 s2;
                        f32 vy;
                        f32 vz;

                        vel.x = ((f32)coss((u16)ang1) / 32768.0f) * speed;
                        vel.z = 0.0f;
                        vel.y = ((f32)sins((u16)ang1) / 32768.0f) * speed;

                        r_ang2 = (f32)(u32)CoreObj_Leaf_0102(0x2710);
                        ang2 = (s32)((f64)r_ang2 * k_0001 * ReadStaticF64(&gStaticData_1210));
                        c2 = (f32)coss((u16)ang2) / 32768.0f;
                        s2 = (f32)sins((u16)ang2) / 32768.0f;
                        vy = vel.y;
                        vz = vel.z;
                        vel.y = (vy * c2) - (vz * s2);
                        vel.z = (vz * c2) + (vy * s2);

                        if (idx == 0) {
                            CoreObj_Math_0092(rot_mtx, 0, work->dir.x, work->dir.y, work->dir.z);
                        }
                        Archive_Leaf_0110(&vel, &vel, rot_mtx);
                    } else {
                        s16 ang1 = (s16)(CoreObj_Leaf_0102((u16)(work->angle_range * 2)) - work->angle_range);
                        f32 c1 = (f32)(s16)coss((u16)ang1) / 32768.0f;
                        s32 y_sign = (work->dir.y > 0.0f) ? 1 : -1;
                        f32 r_ang2;
                        s32 ang2;
                        f32 c2;
                        f32 s2;
                        f32 vx;
                        f32 vz;

                        vel.x = 0.0f;
                        vel.y = (f32)y_sign * (c1 * speed);
                        vel.z = ((f32)sins((u16)ang1) / 32768.0f) * speed;

                        r_ang2 = (f32)(u32)CoreObj_Leaf_0102(0x2710);
                        ang2 = (s32)((f64)r_ang2 * k_0001 * 65536.0);
                        c2 = (f32)coss((u16)ang2) / 32768.0f;
                        s2 = (f32)sins((u16)ang2) / 32768.0f;
                        vx = vel.x;
                        vz = vel.z;
                        vel.x = (vx * c2) - (vz * s2);
                        vel.z = (vz * c2) + (vx * s2);
                    }
                } else {
                    vel.x = (f32)((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * k_0001 * 1.0);
                    vel.y = (f32)((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * k_0001 * 1.0);
                    vel.z = (f32)((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * k_0001 * 1.0);
                    Archive_Math_0094(&vel, &vel, speed);
                }

                UiSprite_Step_0152(part, ActorCore_Leaf_0040);

                if (part->flags & 0x20) {
                    UiSprite_Step_0151(part, 0x20, 0x40);
                    UiSprite_Step_0142(part, (s16)ReadStaticF32(&kFloatConst_0276), 0, 0);
                }

                part_fig = part->fig;
                part_fig->ext.particle.y_accel = 0.0f;
                part_fig->ext.particle.gravity = work->scale_rate;
                part_fig->ext.particle.drag = work->gravity;
                CoreObj_Leaf_0011(&vel, &part_fig->ext.particle.vel, 0x0C);
            }

            idx++;
        } while (idx < (u32)work->count);
    }

    UiSprite_Step_0153(obj);
}
