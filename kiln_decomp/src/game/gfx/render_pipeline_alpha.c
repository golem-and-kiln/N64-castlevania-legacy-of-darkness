/* Alpha actor state machine, steering, and target-tracking render pipeline callbacks. */

#include "game_api.h"
#include "gfx/render_pipeline_alpha.h"

static AlphaStateFn const *get_fn_table(void *raw) {
    AlphaStateFn const *table = raw;
    return table;
}

static AlphaStateFn const *get_indirect_fn_table(void *raw) {
    AlphaStateFn *const *table_ptr = raw;
    return *table_ptr;
}

static const s32 *get_s32_table(void *raw) {
    const s32 *table = raw;
    return table;
}

static const AlphaCameraWork *get_camera_work(void) {
    void *raw = &gWorkMem_0110;
    const AlphaCameraWork *cam = raw;
    return cam;
}

static AlphaEnemyObj *get_target_obj(void) {
    void *raw = &gStaticData_0187;
    AlphaEnemyObj *const *target_ptr = raw;
    return *target_ptr;
}

static void dispatch_current_state(AlphaEnemyObj *obj, AlphaStateFn const *table) {
    AlphaStateSlot *slot = &obj->state_slots[obj->state_depth];
    slot->counter++;
    table[slot->step](obj);
}

static void push_and_dispatch(AlphaEnemyObj *obj, AlphaStateFn const *table, s16 cmd) {
    CoreObj_Leaf_0044(&obj->state_slots, &obj->state_depth, cmd);
    dispatch_current_state(obj, table);
}

static void pop_and_dispatch(AlphaEnemyObj *obj, AlphaStateFn const *table) {
    CoreObj_Leaf_0039(&obj->state_slots, &obj->state_depth);
    dispatch_current_state(obj, table);
}

static void update_figure_yaw(AlphaFigureRef *fig, s16 target_yaw, f64 blend) {
    s16 cur_yaw = fig->rot.y;
    s16 delta = (s16)(target_yaw - cur_yaw);
    fig->rot.y = (s16)(cur_yaw + (s32)((f64)delta * blend));
}

void GfxRender_Math_0015(void *obj_ptr, s32 unused_arg) {
    AlphaEnemyObj *obj = obj_ptr;
    AlphaActorData *actor = obj->actor;
    AlphaFigureRef *fig = obj->figure;
    AlphaPhysicsBlock *phys;
    const AlphaCameraWork *cam;
    AlphaStateFn const *tbl_primary;
    const s32 *tbl_mode;
    u32 phys_flags;
    f32 check_dist;

    (void)unused_arg;

    if (GfxRender_Math_0042(obj) != 0) {
        actor->phys.next_cmd_10 = 0xB;
        actor->phys.flags_04 = actor->phys.flags_04 | 0x80000000U;
        return;
    }

    phys = &actor->phys;
    phys_flags = phys->flags_00;
    tbl_primary = get_fn_table(&gStaticData_0178);
    cam = get_camera_work();

    if ((phys_flags & 0x40000000U) != 0) {
        push_and_dispatch(obj, tbl_primary, 1);
        return;
    }

    if ((cam->state_04 != 0) && ((cam->flags_08 & 0x2000U) != 0)) {
        push_and_dispatch(obj, tbl_primary, 0xB);
        return;
    }

    if ((phys_flags & 0x08000000U) != 0) {
        f32 angle_diff = (f32)(s16)(cam->yaw_22 - phys->yaw_DE);
        if ((angle_diff > -8192.0f) && (angle_diff < 8192.0f) && (0.9 <= (f64)cam->weight_34)) {
            phys->counter_D8++;
        }
        phys->counter_DA++;
        if (phys->counter_DA >= 4) {
            phys->flags_00 &= 0xF7FFFFFFU;
            push_and_dispatch(obj, tbl_primary, (phys->counter_D8 < 3) ? 7 : 9);
            return;
        }
        phys->vel_x = (f32)((f64)phys->vel_x * 0.97);
        phys->vel_z = (f32)((f64)phys->vel_z * 0.97);
    } else {
        phys->counter_D8++;
        if (phys->counter_D8 >= 5) {
            s16 cur_yaw = phys->yaw_DC;
            f32 yaw_diff = (f32)(s16)(cam->yaw_22 - cur_yaw);
            if (((f64)cam->weight_34 < 0.35) || (yaw_diff < -20024.8887f) || (yaw_diff > 20024.8887f)) {
                phys->counter_DA = 0;
                phys->flags_00 |= 0x08000000U;
                phys->yaw_DE = (s16)(cur_yaw + 0x8000);
                phys->counter_D8 = phys->counter_DA;
            }
        }

        actor->flags_00 |= 1U;
        check_dist = GfxModel_Leaf_0017(obj, GfxModel_Leaf_0016(obj), phys->param_298);
        if (((phys->flags_00 & 0x08000000U) == 0) && (check_dist < phys->param_294)) {
            CoreObj_Leaf_0044(&obj->state_slots, &obj->state_depth, 4);
        }

        phys->yaw_DC = CoreObj_Math_0111(-phys->vel_z, phys->vel_x);
        update_figure_yaw(fig, phys->yaw_DC, 0.4);
    }

    tbl_mode = get_s32_table(&gStaticData_0173);
    GfxModel_Math_0008(&phys->model_sub, fig, &gStaticData_0056, tbl_mode[gGameState.state_field_2876], gGameState.state_field_000C);
    if (GfxModel_Step_0023(obj) == 0xFE) {
        void *raw_w142 = &gWorkMem_0142;
        void *raw_w436 = &gWorkMem_0436;
        const s16 *w142 = raw_w142;
        const s16 *w436 = raw_w436;
        GfxRender_Step_0106(*w142, *w436, &fig->pos);
    }
    GfxModel_Math_0033(obj);
}

s32 GfxRender_Leaf_0016(void *obj_ptr) {
    AlphaEnemyObj *obj = obj_ptr;
    Archive_Math_0176(0x276, &obj->figure->pos);
    pop_and_dispatch(obj, get_fn_table(&gStaticData_0178));
    return 0;
}

void GfxRender_Leaf_0017(void *obj_ptr) {
    AlphaEnemyObj *obj = obj_ptr;
    AlphaActorData *actor = obj->actor;
    AlphaPhysicsBlock *phys;
    const s32 *tbl_mode;
    f32 scale;
    u8 counter;
    void *raw_w114 = &gWorkMem_0114;
    const f32 *w114 = raw_w114;

    if ((f64)(*w114) > 0.5) {
        push_and_dispatch(obj, get_fn_table(&gStaticData_0178), 4);
        return;
    }

    phys = &actor->phys;
    phys->flags_04 |= 0x10000000U;
    tbl_mode = get_s32_table(&gStaticData_0174);
    GfxModel_Math_0008(&phys->model_sub, obj->figure, &gStaticData_0056, tbl_mode[gGameState.state_field_2876], gGameState.state_field_000C);

    if (GfxModel_Step_0023(obj) != 0) {
        phys->vel_z = 0.0f;
        phys->flags_00 |= 0x20000000U;
        phys->vel_x = 0.0f;
    }

    counter = obj->state_slots[obj->state_depth].counter;
    scale = (f32)(1.0 - ((f64)counter * 0.03));
    phys->vel_x *= scale;
    phys->vel_z *= scale;
    GfxModel_Math_0033(obj);
}

s32 GfxRender_Leaf_0018(void *obj_ptr) {
    AlphaEnemyObj *obj = obj_ptr;
    Archive_Math_0176(0x276, &obj->figure->pos);
    pop_and_dispatch(obj, get_fn_table(&gStaticData_0178));
    return 0;
}

void GfxRender_Math_0019(void *obj_ptr) {
    AlphaEnemyObj *obj = obj_ptr;
    AlphaActorData *actor = obj->actor;
    AlphaFigureRef *fig = obj->figure;
    AlphaPhysicsBlock *phys = &actor->phys;
    const s32 *tbl_mode;
    u8 counter = obj->state_slots[obj->state_depth].counter;
    f32 scale = (f32)(1.0 - ((f64)counter * 0.02));

    phys->flags_04 |= 0x08000000U;
    phys->vel_x *= scale;
    phys->vel_z *= scale;

    tbl_mode = get_s32_table(&gStaticData_0175);
    GfxModel_Math_0008(&phys->model_sub, fig, &gStaticData_0056, tbl_mode[gGameState.state_field_2876], gGameState.state_field_000C);
    GfxModel_Step_0023(obj);

    switch (phys->contact_E2) {
        case ALPHA_CONTACT_CODE_NEG2:
            phys->flags_00 |= 0x80000000U;
            CoreMath_Step_0087(&phys->model_sub);
            break;
        case ALPHA_CONTACT_CODE_255:
            phys->flags_00 &= 0x7FFFFFFFU;
            fig->rot.y = (s16)(fig->rot.y + 0x8000);
            break;
        case ALPHA_CONTACT_CODE_NONE:
            phys->vel_x = (f32)((f64)(((f32)coss((u16)phys->yaw_DE) / 32767.0f) * phys->param_29C) * 0.92);
            phys->vel_z = (f32)((f64)((-((f32)sins((u16)phys->yaw_DE) / 32767.0f)) * phys->param_29C) * 0.92);
            CoreObj_Leaf_0044(&obj->state_slots, &obj->state_depth, 5);
            break;
        default:
            break;
    }

    GfxModel_Math_0033(obj);
}

s32 GfxRender_Leaf_0020(void *obj_ptr) {
    AlphaEnemyObj *obj = obj_ptr;
    AlphaActorData *actor = obj->actor;
    AlphaPhysicsBlock *phys = &actor->phys;

    phys->flags_00 |= 0x80000000U;
    Archive_Math_0176(0x275, &obj->figure->pos);
    phys->vel_x = (f32)((f64)phys->vel_x * 1.6);
    phys->vel_z = (f32)((f64)phys->vel_z * 1.6);
    pop_and_dispatch(obj, get_fn_table(&gStaticData_0178));
    return 0;
}

void GfxRender_Math_0021(void *obj_ptr) {
    AlphaEnemyObj *obj = obj_ptr;
    AlphaFigureRef *fig = obj->figure;
    AlphaActorData *actor = obj->actor;
    AlphaPhysicsBlock *phys = &actor->phys;
    const s32 *tbl_mode;
    u32 actor_flags = actor->flags_00;
    s16 mode_idx;
    s32 gs_0c_bits = 0;
    s16 contact;
    f32 vel_scale;
    f64 cam_val;
    void *raw_w113 = &gWorkMem_0113;
    void *raw_w114 = &gWorkMem_0114;
    const s16 *w113 = raw_w113;
    const f32 *w114 = raw_w114;

    if (((actor_flags & 0x3C000U) != 0) || (gGameState.state_field_2AEA > 0)) {
        phys->flags_04 |= 0xC0000000U;
        return;
    }

    actor->flags_00 = actor_flags | 9U;
    mode_idx = gGameState.state_field_2876;
    tbl_mode = get_s32_table(&gStaticData_0176);
    memcpy(&gs_0c_bits, &gGameState.state_field_000C, sizeof(gs_0c_bits));

    if (mode_idx == 0) {
        InputSave_Step_0069(&phys->model_sub, &gStaticData_0056, tbl_mode[mode_idx], gs_0c_bits);
    } else if ((mode_idx == 2) || (mode_idx == 4)) {
        if ((phys->flags_154 >> 29) != 0) {
            if (phys->anim_select_174 < 0) {
                InputSave_Step_0069(&phys->model_sub, &gStaticData_0056, tbl_mode[mode_idx], gs_0c_bits);
            } else {
                InputSave_Step_0076(&phys->model_sub, &gStaticData_0056, tbl_mode[mode_idx], gs_0c_bits);
            }
        } else {
            GfxModel_Math_0008(&phys->model_sub, fig, &gStaticData_0056, tbl_mode[mode_idx], gGameState.state_field_000C);
        }
    } else if (mode_idx == 3) {
        InputSave_Step_0076(&phys->model_sub, &gStaticData_0056, tbl_mode[mode_idx], gs_0c_bits);
    } else {
        GfxModel_Math_0008(&phys->model_sub, fig, &gStaticData_0056, tbl_mode[mode_idx], gGameState.state_field_000C);
    }

    GfxModel_Step_0023(obj);
    contact = phys->contact_E2;

    if (contact == -2) {
        u8 counter = obj->state_slots[obj->state_depth].counter;
        phys->flags_08 |= 0x800U;
        vel_scale = (f32)(1.0 - ((f64)counter * 0.001));
        if ((f64)vel_scale < 0.98) {
            CoreMath_Step_0087(&phys->model_sub);
        }
        cam_val = (f64)(*w114);
    } else if (contact == -1) {
        vel_scale = 0.0f;
        phys->flags_00 |= 0x20000000U;
        cam_val = (f64)(*w114);
    } else {
        u32 pflags = phys->flags_00;
        if ((pflags & 0x80000000U) != 0) {
            u8 counter = obj->state_slots[obj->state_depth].counter;
            phys->flags_08 |= 0x800U;
            vel_scale = (f32)(1.0 - ((f64)counter * 0.001));
            if (contact != 0) {
                phys->flags_00 &= 0x7FFFFFFFU;
            }
            cam_val = (f64)(*w114);
        } else {
            u8 counter = obj->state_slots[obj->state_depth].counter;
            vel_scale = (f32)(1.0 - ((f64)counter * 0.003));
            cam_val = (f64)(*w114);
            if (cam_val > 0.7) {
                phys->flags_00 = pflags | 0x20000000U;
            }
        }
    }

    if (cam_val > 0.5) {
        f64 ang_diff = (f64)(s16)((*w113) - fig->rot.y);
        if ((ang_diff < (-65536.0 / 3.0)) || (ang_diff > (65536.0 / 3.0))) {
            s16 abs_back = (s16)(ang_diff - 32768.0);
            f32 blend;
            if (abs_back < 0) {
                abs_back = (s16)(-abs_back);
            }
            blend = (f32)(((1.0 - ((f64)abs_back / (32768.0 / 3.0))) * 0.4) + (0.6 * ((cam_val - 0.5) * 14.0)));
            vel_scale = (f32)(1.0 - ((1.0 - (f64)vel_scale) * (f64)blend));
        }
    }

    phys->vel_x *= vel_scale;
    phys->vel_z *= vel_scale;
    if (vel_scale != 0.0f) {
        phys->yaw_DC = CoreObj_Math_0111(-phys->vel_z, phys->vel_x);
    }

    update_figure_yaw(fig, phys->yaw_DC, 1.0 / 3.0);
    GfxModel_Math_0033(obj);

    if ((phys->flags_00 & 0x20000000U) != 0) {
        phys->vel_z = 0.0f;
        phys->vel_x = 0.0f;
    }
}

s32 GfxRender_Leaf_0022(void *obj_ptr) {
    AlphaEnemyObj *obj = obj_ptr;
    AlphaActorData *actor = obj->actor;
    AlphaPhysicsBlock *phys = &actor->phys;
    AlphaStateFn const *vtbl_118 = get_indirect_fn_table(&gWorkMem_0118);
    u32 f04;

    if ((phys->flags_00 & 0x80000000U) == 0) {
        const AlphaCameraWork *cam = get_camera_work();
        u32 pflags = phys->flags_00;

        if ((actor->flags_00 & 0x3C000U) != 0) {
            push_and_dispatch(obj, vtbl_118, 3);
            return 0;
        }
        if ((pflags & 0x10000000U) != 0) {
            push_and_dispatch(obj, vtbl_118, 5);
            return 0;
        }
        if (((pflags & 0x40000000U) == 0) && (phys->status_F0 == 0) && (cam->state_04 != 0) &&
            ((cam->flags_08 & 0x8000U) != 0) && ((pflags & 0x02000000U) == 0)) {
            push_and_dispatch(obj, vtbl_118, 7);
            return 0;
        }
        if (((pflags & 0x04000000U) == 0) || ((pflags & 0x20000000U) != 0)) {
            push_and_dispatch(obj, vtbl_118, 1);
            return 0;
        }
    }

    obj->state_depth++;
    dispatch_current_state(obj, get_fn_table(&gStaticData_0179));
    obj->state_depth--;

    f04 = phys->flags_04;
    if ((f04 & 0x80000000U) != 0) {
        u32 cleared = f04 & 0x7FFFFFFFU;
        phys->flags_04 = cleared;
        phys->flags_00 &= 0x7FFFFFFFU;
        if ((cleared >> 30) != 0) {
            phys->next_cmd_10 = 1;
        }
        push_and_dispatch(obj, vtbl_118, (s16)phys->next_cmd_10);
    }

    return 0;
}

void GfxRender_Leaf_0023(void *obj_ptr) {
    push_and_dispatch(obj_ptr, get_fn_table(&gStaticData_0179), 1);
}

void GfxRender_Leaf_0024(void *obj_ptr) {
    AlphaEnemyObj *obj = obj_ptr;
    AlphaActorData *actor = obj->actor;
    AlphaFigureRef *fig = obj->figure;
    s16 cur_yaw = fig->rot.y;
    f64 yaw_diff = (f64)(s16)(CoreObj_Math_0111(-actor->phys.vel_z, actor->phys.vel_x) - cur_yaw);
    const s32 *tbl_mode;

    if ((yaw_diff < -16384.0) || (yaw_diff > 16384.0)) {
        push_and_dispatch(obj, get_fn_table(&gStaticData_0179), 2);
        return;
    }

    fig->rot.y = (s16)(cur_yaw + (s32)(yaw_diff * (1.0 / 6.0)));
    tbl_mode = get_s32_table(&gStaticData_0177);
    GfxModel_Math_0008(&actor->phys.model_sub, fig, &gStaticData_0056, tbl_mode[gGameState.state_field_2876], gGameState.state_field_000C);
    GfxModel_Step_0023(obj);
    GfxModel_Math_0033(obj);
}

void GfxRender_Leaf_0025(void *obj_ptr, s32 unused1, s32 unused2, s32 unused3) {
    AlphaEnemyObj *obj = obj_ptr;
    AlphaActorData *actor = obj->actor;
    AlphaFigureRef *fig = obj->figure;
    s16 cur_yaw = fig->rot.y;
    s16 yaw_diff = (s16)(CoreObj_Math_0111(-actor->phys.vel_z, actor->phys.vel_x) - cur_yaw);
    const s32 *tbl_mode;

    (void)unused1;
    (void)unused2;
    (void)unused3;

    if (((f64)yaw_diff >= -16384.0) && ((f64)yaw_diff <= 16384.0)) {
        push_and_dispatch(obj, get_fn_table(&gStaticData_0179), 1);
        return;
    }

    fig->rot.y = (s16)(cur_yaw + (s32)((f64)(s16)(yaw_diff + 0x8000) * (1.0 / 6.0)));
    tbl_mode = get_s32_table(&gStaticData_0177);
    GfxModel_Math_0008(&actor->phys.model_sub, fig, &gStaticData_0056, tbl_mode[gGameState.state_field_2876], gGameState.state_field_000C);
    GfxModel_Step_0023(obj);
    GfxModel_Math_0033(obj);
}

s32 GfxRender_Leaf_0026(void *obj_ptr) {
    AlphaEnemyObj *obj = obj_ptr;
    AlphaActorData *actor = obj->actor;
    AlphaPhysicsBlock *phys = &actor->phys;

    if (((phys->flags_00 & 0x80000000U) == 0) && ((phys->flags_00 & 0x20000000U) != 0)) {
        actor->flags_00 &= 0xFFC3FFFFU;
        phys->vel_x = 0.0f;
        phys->vel_z = 0.0f;
        push_and_dispatch(obj, get_indirect_fn_table(&gWorkMem_0118), 1);
        return 0;
    }

    obj->state_depth++;
    dispatch_current_state(obj, get_fn_table(&gStaticData_0202));
    obj->state_depth--;
    return 0;
}

s32 GfxRender_Leaf_0027(void *obj_ptr) {
    AlphaEnemyObj *obj = obj_ptr;
    AlphaStateFn const *tbl_202 = get_fn_table(&gStaticData_0202);
    void *raw_mode = &gStaticData_0188;
    const s32 *mode_ptr = raw_mode;

    if (get_target_obj() != NULL) {
        switch (*mode_ptr) {
            case ALPHA_TARGET_MODE_1:
                push_and_dispatch(obj, tbl_202, 1);
                break;
            case ALPHA_TARGET_MODE_2:
                push_and_dispatch(obj, tbl_202, 0xA);
                break;
            default:
                push_and_dispatch(obj, tbl_202, 3);
                break;
        }
    } else {
        push_and_dispatch(obj, tbl_202, 5);
    }

    return 0;
}

s32 GfxRender_Math_0028(void *obj_ptr) {
    AlphaEnemyObj *obj = obj_ptr;
    AlphaEnemyObj *target = get_target_obj();
    AlphaFigureRef *target_fig = target->figure;
    AlphaFigureRef *fig = obj->figure;
    AlphaActorData *actor = obj->actor;
    AlphaPhysicsBlock *phys = &actor->phys;

    if (target_fig == NULL) {
        phys->flags_00 |= 0x20000000U;
        GfxModel_Step_0023(obj);
        GfxModel_Math_0033(obj);
        phys->vel_z = 0.0f;
        phys->vel_x = 0.0f;
    } else {
        f32 dx = target_fig->pos.x - phys->pos.x;
        f32 dy = target_fig->pos.y - phys->pos.y;
        f32 dz = target_fig->pos.z - phys->pos.z;
        f64 dist;

        if ((f64)dy < 5.0) {
            const s32 *tbl_184 = get_s32_table(&gStaticData_0184);
            GfxModel_Math_0008(&phys->model_sub, fig, &gStaticData_0056, tbl_184[gGameState.state_field_2876], gGameState.state_field_000C);
        } else {
            const s32 *tbl_185 = get_s32_table(&gStaticData_0185);
            void *raw_w436 = &gWorkMem_0436;
            void *raw_w394 = &gWorkMem_0394;
            const s16 *w436 = raw_w436;
            const f32 *w394 = raw_w394;
            GfxModel_Math_0008(&phys->model_sub, fig, &gStaticData_0056, tbl_185[*w436], *w394);
        }

        GfxModel_Step_0023(obj);

        if (phys->contact_E2 != 0) {
            UiHud_Leaf_0009(target);
            Audio_TriggerIndexedEntry(&gStaticData_0203, 0);
            CoreObj_Leaf_0039(&obj->state_slots, &obj->state_depth);
        }

        update_figure_yaw(fig, CoreObj_Math_0111(-dz, dx), 0.25);
        dist = (f64)__osSdkHelper_118((dz * dz) + (dx * dx));
        if (dist > 5.0) {
            f32 ratio = (f32)((dist - 5.0) / dist);
            void *raw_gs08 = &gGameState.state_field_0008;
            const f32 *gs08_f = raw_gs08;
            u32 denom_u = (u32)((*gs08_f) * 0.4f);
            f64 inv_denom = 1.0 / (f64)denom_u;
            phys->vel_x = (f32)((f64)phys->vel_x + ((f64)(dx * ratio) * inv_denom));
            phys->vel_z = (f32)((f64)phys->vel_z + ((f64)(dz * ratio) * inv_denom));
        }

        GfxModel_Math_0033(obj);
        phys->vel_z = 0.0f;
        phys->vel_x = 0.0f;
    }

    phys->vel_x = 0.0f;
    return 0;
}

void GfxRender_Leaf_0029(void *obj_ptr) {
    AlphaEnemyObj *obj = obj_ptr;
    AlphaPhysicsBlock *phys = &obj->actor->phys;

    if (GfxModel_Step_0023(obj) != 0) {
        phys->flags_00 |= 0x20000000U;
    }

    phys->vel_z = 0.0f;
    phys->vel_x = 0.0f;
    GfxModel_Math_0033(obj);
}

s32 GfxRender_Leaf_0030(void *obj_ptr, s32 unused1, s32 unused2, s32 unused3) {
    AlphaEnemyObj *obj = obj_ptr;
    AlphaEnemyObj *target = get_target_obj();
    AlphaActorData *actor = obj->actor;
    void *raw_189 = &gStaticData_0189;
    s16 *angle_189 = raw_189;

    (void)unused1;
    (void)unused2;
    (void)unused3;

    actor->flags_00 |= 0x00100000U;
    *angle_189 = CoreObj_Math_0111(-(target->target_pos_40 - actor->phys.pos.z), target->target_pos_64 - actor->phys.pos.x);
    pop_and_dispatch(obj, get_fn_table(&gStaticData_0202));
    return 0;
}
