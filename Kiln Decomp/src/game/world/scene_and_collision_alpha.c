/* Scene effect, particle, and collision-alpha state machine handlers. */

#include <string.h>

#include "game_api.h"
#include "world/scene_and_collision_alpha.h"

/* Read a 32-bit color channel's lowest byte (alpha on N64 big-endian). */
static u8 world_col_get_low_byte(u32 word) {
    return (u8)(word & 0xFFU);
}

/* Replace a 32-bit word's lowest byte while preserving upper 24 bits. */
static u32 world_col_set_low_byte(u32 word, u8 value) {
    return (word & ~0xFFU) | (u32)value;
}

/* Read the current frame delta float at offset 0x08 of gGameState. */
static f32 world_col_get_frame_time(void) {
    void *raw = &gGameState;
    const WorldColGameStateHeader *gs = raw;
    return gs->frame_time;
}

void WorldCol_Math_0007(void *ctx) {
    WorldColEffect *eff = ctx;
    WorldColFigure *fig = eff->figure;
    WorldColBladeWork *work;
    WorldColFigure *part_c;
    WorldColFigure *part_10;
    WorldColFigure *part_14;
    WorldColFigure *part_18;
    void *ref_raw = &gStaticData_0330;
    const u32 *ref_ptr = ref_raw;
    u8 *seg_base = NULL;
    void *seg_hdr_raw;
    const WorldColSeg06Header *seg_hdr;
    f32 time_scale = 0.0f;
    u16 is_alt = 0;
    f32 uniform_scale;
    s16 limit_val;

    if (fig->color_18 == *ref_ptr) {
        is_alt = 1;
    }

    fig->flags_00 |= 0x200U;
    fig->flags_02 |= 0x1000U;
    UiSprite_Step_0103(eff);

    work = UiSprite_Step_0162(eff);
    if (work == NULL) {
        UiSprite_Step_0154(eff);
        return;
    }

    fig->scale.x *= 0.899999976f;
    uniform_scale = fig->scale.x;
    fig->scale.z = uniform_scale;
    fig->scale.y = uniform_scale;

    UiSprite_Step_0140(eff, 0x60U, 0x80U);
    memcpy(&time_scale, &kFloatConst_0276, sizeof(time_scale));
    UiSprite_Step_0147(eff, (u16)(u32)(time_scale * 0.5f));

    work->aux_04 = NULL;
    work->aux_08 = NULL;

    part_c = CoreObj_Math_0132(0x10, fig);
    work->part_0C = part_c;
    if (part_c == NULL) {
        UiSprite_Step_0154(eff);
        return;
    }

    part_c->frame_28 = 0;
    SpriteEntity_InitFromTables(part_c, 0x2E, 0x22000200);
    part_c->flags_00 &= 0xFDFFU;
    part_c->flags_02 &= 0xEFFFU;
    part_c->flags_00 |= 0x8000U;
    part_c->scale.z = 0.5f;
    part_c->scale.y = 0.5f;
    part_c->scale.x = 0.5f;
    if (is_alt != 0) {
        part_c->color_18 = 0xEEEFEFFFU;
        part_c->color_1C = 0x5D4DDDFFU;
    } else {
        part_c->color_18 = 0xFEFFFFFFU;
        part_c->color_1C = 0xFD9D00FFU;
    }
    part_c->color_1C = world_col_set_low_byte(part_c->color_1C, 0xFFU);

    memcpy(&seg_base, &gWorkMem_0429, sizeof(gWorkMem_0429));
    seg_hdr_raw = &seg_base[CVL_SEG06_OFF_03D9F8 & 0x00FFFFFFU];
    seg_hdr = seg_hdr_raw;

    part_10 = CoreObj_Math_0132(0x10, fig);
    work->part_10 = part_10;
    if (part_10 == NULL) {
        UiSprite_Step_0154(eff);
        return;
    }

    SpriteEntity_InitFromTables(part_10, 0x23, 0x22000200);
    part_10->flags_00 &= 0xFDFFU;
    part_10->flags_02 &= 0xEFFFU;
    part_10->frame_28 = (s16)(CoreObj_Leaf_0102((u16)(seg_hdr->count - 2)) / 2);
    part_10->flags_00 |= 0x8000U;
    limit_val = (s16)4.0f;
    work->count_28 = limit_val;
    part_10->color_18 = 0xFEAAFDFFU;
    part_10->color_1C = 0xFD03FCFFU;
    part_10->scale.x *= 0.899999976f;
    uniform_scale = part_10->scale.x;
    part_10->scale.z = uniform_scale;
    part_10->scale.y = uniform_scale;

    part_14 = CoreObj_Math_0132(0x10, fig);
    work->part_14 = part_14;
    if (part_14 == NULL) {
        UiSprite_Step_0154(eff);
        return;
    }

    SpriteEntity_InitFromTables(part_14, 0x23, 0x22000200);
    part_14->flags_00 &= 0xFDFFU;
    part_14->flags_02 &= 0xEFFFU;
    part_14->frame_28 = (s16)CoreObj_Leaf_0102((u16)(seg_hdr->count - 2));
    part_14->flags_00 |= 0x8000U;
    part_14->color_18 = 0xFEAAFDFFU;
    part_14->color_1C = 0xFD03FCFFU;
    work->count_2A = limit_val;
    part_14->rot.z = (s16)(-0x8000);
    part_14->scale.x *= 0.899999976f;
    uniform_scale = part_14->scale.x;
    part_14->scale.z = uniform_scale;
    part_14->scale.y = uniform_scale;

    part_18 = CoreObj_Math_0132(0x10, fig);
    work->part_18 = part_18;
    if (part_18 == NULL) {
        UiSprite_Step_0154(eff);
        return;
    }

    SpriteEntity_InitFromTables(part_18, 0x2A, 0x42000200);
    part_18->frame_28 = 0;
    part_18->flags_00 &= 0xFDFFU;
    part_18->flags_02 &= 0xEFFFU;
    if (is_alt != 0) {
        part_18->color_18 = 0xEEEFEEFFU;
        part_18->color_1C = 0x4E20E2FFU;
    } else {
        part_18->color_18 = 0xFEFFFEFFU;
        part_18->color_1C = 0xFE0002FFU;
    }
    part_18->pos.z -= 10.0f;
    eff->state += 1;
}

void WorldCol_Math_0008(void *ctx) {
    WorldColEffect *eff = ctx;
    WorldColFigure *fig;
    void *sprite;
    f32 ratio;
    Vec3f spawn_pos;

    if ((eff->timer_0E % 3) != 0) {
        return;
    }

    fig = eff->figure;
    if (fig == NULL) {
        return;
    }

    sprite = UiSprite_Step_0114(0, 0x1B, 0x1B, &fig->world_pos, NULL, 0x20000000);
    if (sprite == NULL) {
        return;
    }

    ratio = 1.0f - ((f32)eff->timer_0E / (f32)eff->duration_54);
    Archive_Math_0094(&spawn_pos, &fig->pos, 5.0f * ratio);
    spawn_pos.y = 3.0f * ratio;
    UiSprite_Math_0179(sprite, 0x40000000, 9.8f, 0.03f, &spawn_pos, 0.0f);
    UiSprite_Step_0144(sprite, (s32)0xFF0000FFU, 0x800U);
    UiSprite_Step_0144(sprite, 0xFF, 0x400U);
}

void WorldCol_Math_0009(void *ctx) {
    WorldColEffect *eff = ctx;
    WorldColMotionWork *work = eff->work_data;
    Vec3f delta;

    if ((work->flags & 0x20000000U) != 0U) {
        Archive_Leaf_0099(&work->pos, &work->pos, work->speed);
    }
    if ((work->flags & 0x40000000U) != 0U) {
        delta.x = 0.0f;
        delta.y = -work->gravity * work->step_scale;
        delta.z = 0.0f;
        Archive_Leaf_0095(&work->pos, &work->pos, &delta);
    }
    if ((work->flags & 0x80000000U) == 0U) {
        UiSprite_Math_0136(eff, &work->pos, 0x4000U);
    }
}

void WorldCol_Leaf_0010(void *ctx) {
    WorldColEffect *eff = ctx;
    void *raw = &gStaticData_0340;
    WorldColStateFn const *handlers = raw;

    if (eff->figure == NULL) {
        UiSprite_Step_0153(eff);
        return;
    }
    handlers[eff->state](eff);
}

void WorldCol_Math_0011(void *ctx) {
    WorldColEffect *eff = ctx;
    WorldColFigure *fig = eff->figure;
    void *init_pos_raw = &gStaticData_0341;
    const Vec3f *init_pos_src = init_pos_raw;
    Vec3f init_pos = *init_pos_src;
    WorldColFigure *child;
    void *dlist_raw = &gStaticData_0298;
    u32 dlist_addr = 0;
    u32 seg_flags = 0;

    child = CoreObj_Math_0132(0x210, fig);
    if (child == NULL) {
        eff->callback = NULL;
        return;
    }

    child->flags_02 |= 0x1C60U;
    memcpy(&seg_flags, &gStaticData_0315, sizeof(seg_flags));
    child->flags_3C = seg_flags | 0x40000000U;
    memcpy(&dlist_addr, &dlist_raw, sizeof(dlist_addr));
    child->dlist_34 = dlist_addr & 0x00FFFFFFU;
    child->param_40 = 0xB2;

    UiSprite_Leaf_0124(fig, child);
    child->pos = init_pos;
    eff->state += 1;
}

void WorldCol_Step_0012(void *ctx) {
    WorldColEffect *eff = ctx;
    WorldColFigure *fig = eff->figure;
    WorldColFigure *child = fig->first_child;

    if (child == NULL) {
        eff->callback = NULL;
        return;
    }
    UiSprite_Leaf_0124(fig, child);
}

void WorldCol_Leaf_0013(void *ctx) {
    WorldColEffect *eff = ctx;
    void *raw = &gStaticData_0342;
    WorldColStateFn const *handlers = raw;

    if (eff->figure == NULL) {
        UiSprite_Step_0153(eff);
        return;
    }
    handlers[eff->state](eff);
}

void WorldCol_Math_0014(void *ctx) {
    WorldColEffect *eff = ctx;
    WorldColFigure *fig = eff->figure;
    void *init_pos_raw = &gStaticData_0343;
    const Vec3f *init_pos_src = init_pos_raw;
    Vec3f init_pos = *init_pos_src;
    WorldColFigure *child;
    void *dlist_raw = &gStaticData_0298;
    u32 dlist_addr = 0;
    u32 seg_flags = 0;

    child = CoreObj_Math_0132(0x210, fig);
    if (child == NULL) {
        eff->callback = NULL;
        return;
    }

    child->flags_02 |= 0x1C40U;
    memcpy(&seg_flags, &gStaticData_0315, sizeof(seg_flags));
    child->flags_3C = seg_flags | 0x40000000U;
    memcpy(&dlist_addr, &dlist_raw, sizeof(dlist_addr));
    child->dlist_34 = dlist_addr & 0x00FFFFFFU;
    child->param_40 = 0xB2;

    UiSprite_Leaf_0124(fig, child);
    child->pos = init_pos;
    child->scale.x = (f32)((f64)child->scale.x * 0.5);
    child->scale.z = (f32)((f64)child->scale.z * 0.5);
    eff->state += 1;
}

void WorldCol_Leaf_0015(void *ctx) {
    WorldColEffect *eff = ctx;
    void *pos_raw = &gStaticData_0344;
    const Vec3f *pos_src = pos_raw;
    Vec3f spawn_pos = *pos_src;
    WorldColFigure *fig = eff->figure;
    s32 fig_arg = 0;

    if (fig == NULL) {
        UiSprite_Step_0153(eff);
        return;
    }

    memcpy(&fig_arg, &fig, sizeof(fig_arg));
    UiSprite_Step_0114(fig_arg, 0xD, 0xD, &spawn_pos, eff, 0x20000000);
    eff->callback = NULL;
}

void WorldCol_Leaf_0016(void *ctx) {
    WorldColEffect *eff = ctx;
    void *raw = &gStaticData_0345;
    WorldColStateFn const *handlers = raw;

    if (eff->figure == NULL) {
        UiSprite_Step_0153(eff);
        eff->callback = NULL;
        return;
    }
    handlers[eff->state](eff);
}

void WorldCol_Leaf_0017(void *ctx) {
    WorldColEffect *eff = ctx;
    WorldColFigure *fig = eff->figure;
    void *scale_raw = &gStaticData_0346;
    const Vec3f *scale_src = scale_raw;
    Vec3f scale_vec = *scale_src;
    void *rot_raw = &gStaticData_0347;
    const Vec3s *rot_src = rot_raw;
    Vec3s rot_vec = *rot_src;
    void *cfg_raw = &gStaticData_0322;
    const WorldColEmitterConfig *cfg_src = cfg_raw;
    WorldColEmitterConfig cfg;
    WorldColScaleWork *work;
    void *sprite;
    f32 time_scale = 0.0f;
    f32 scale_x;
    f32 factor;
    f32 emit_scale;

    if (UiSprite_Step_0103(eff) == NULL) {
        UiSprite_Step_0154(eff);
        return;
    }

    work = eff->work_data;
    work->base_scale.x = fig->scale.x;
    work->base_scale.y = fig->scale.y;
    work->base_scale.z = fig->scale.z;
    work->scaled_delta.x = work->base_scale.x * 0.699999988f;
    work->scaled_delta.y = work->base_scale.y * 7.0f;
    work->scaled_delta.z = work->base_scale.z * 0.699999988f;
    work->alpha = world_col_get_low_byte(fig->color_1C);

    scale_x = fig->scale.x;
    factor = 1.0f;
    if (scale_x != 0.0f) {
        factor = scale_x / 0.100000001f;
    }
    if (factor < 1.0f) {
        factor += (1.0f - factor) * 7.0f;
    }

    cfg = *cfg_src;
    cfg.flags = 0x2812420AU;
    emit_scale = 2.0f * fig->scale.x * factor;
    cfg.scale.x = emit_scale;
    cfg.scale.y = emit_scale;
    cfg.scale.z = emit_scale;

    memcpy(&time_scale, &kFloatConst_0276, sizeof(time_scale));
    cfg.life = (s16)(u32)(time_scale * 1.5f);

    sprite = UiSprite_Step_0115(0, 0x22, &fig->pos, NULL, &cfg, 0x20000000);
    UiSprite_Step_0137(sprite, &rot_vec, 0x8000U);

    scale_vec.x = fig->scale.x;
    scale_vec.y = fig->scale.x;
    scale_vec.z = fig->scale.x;
    UiSprite_Math_0138(sprite, &scale_vec, 0x8000U);

    eff->timer_0C = 0;
    eff->state += 1;
}

s32 WorldCol_Leaf_0018(void *ctx) {
    WorldColEffect *eff = ctx;
    WorldColFigure *fig = eff->figure;
    WorldColScaleWork *work = eff->work_data;
    f32 dt = world_col_get_frame_time();

    eff->timer_0C += 1;
    fig->scale.y += work->scaled_delta.y / (dt * 0.0500000007f);
    if ((dt * 0.0500000007f) <= (f32)eff->timer_0C) {
        eff->timer_0C = 0;
        eff->state += 1;
    }
    return 0;
}

s32 WorldCol_Leaf_0019(void *ctx) {
    WorldColEffect *eff = ctx;
    WorldColScaleWork *work = eff->work_data;
    WorldColFigure *fig = eff->figure;
    f32 dt = world_col_get_frame_time();
    f32 half_dt = dt * 0.5f;
    u8 cur_alpha;
    u8 next_alpha;
    u8 alpha_step;

    fig->scale.y -= work->scaled_delta.y / half_dt;
    fig->scale.x += work->scaled_delta.x / half_dt;
    fig->scale.z += work->scaled_delta.z / half_dt;

    cur_alpha = world_col_get_low_byte(fig->color_1C);
    next_alpha = (u8)(cur_alpha - (u8)(u32)((f32)work->alpha / half_dt));
    fig->color_1C = world_col_set_low_byte(fig->color_1C, next_alpha);

    alpha_step = (u8)(u32)((f32)work->alpha / (world_col_get_frame_time() * 0.5f));
    if (next_alpha < alpha_step) {
        UiSprite_Step_0154(eff);
        eff->callback = NULL;
    }
    return 0;
}

void * WorldCol_Leaf_0020(void *ctx) {
    WorldColEffect *eff = ctx;
    f32 time_scale = 0.0f;

    memcpy(&time_scale, &kFloatConst_0276, sizeof(time_scale));
    UiSprite_Step_0142(eff, (s16)(time_scale * 0.5f), (s16)(2.0f * time_scale), 0);
    eff->callback = NULL;
    return NULL;
}

void * WorldCol_Leaf_0021(void *ctx) {
    WorldColEffect *eff = ctx;
    f32 time_scale = 0.0f;

    memcpy(&time_scale, &kFloatConst_0276, sizeof(time_scale));
    UiSprite_Step_0142(eff, (s16)(2.0f * time_scale), (s16)0.0f, 1);
    eff->callback = NULL;
    return NULL;
}

void WorldCol_Leaf_0022(void *ctx) {
    WorldColEffect *eff = ctx;
    void *raw = &gStaticData_0348;
    WorldColStateFn const *handlers = raw;

    if (eff->figure == NULL) {
        UiSprite_Step_0153(eff);
        return;
    }
    handlers[eff->state](eff);
}

void WorldCol_Math_0023(void *ctx) {
    WorldColEffect *eff = ctx;
    WorldColFigure *fig = eff->figure;
    WorldColTrailConfig *trail;
    s32 i;

    for (i = 0; i < 8; i++) {
        WorldColFigure *child = CoreObj_Math_0132(0x10, fig);
        if (child == NULL) {
            UiSprite_Step_0154(eff);
            return;
        }

        SpriteEntity_InitFromTables(child, 0x1C, 0x22000200);
        if ((fig->flags_00 & 8U) != 0U) {
            child->flags_00 |= 8U;
        }
        child->flags_02 &= (u16)~0xC00U;

        if ((i & 3) != 0) {
            child->rot.y = (s16)(CoreObj_Leaf_0102(0x6000) - 0x3000);
        } else {
            child->rot.y = (s16)(CoreObj_Leaf_0102(0x6000) + 0x5000);
        }
        child->rot.x = (s16)(CoreObj_Leaf_0102(0x4000) + 0x6000);
        child->rot.z = (s16)CoreObj_Leaf_0102(0x2000);
    }

    trail = UiSprite_Step_0159(eff);
    if (trail != NULL) {
        trail->min_radius = 40.0f;
        trail->max_radius = 80.0f;
    }
    eff->state += 1;
}

s32 WorldCol_Leaf_0024(void *ctx) {
    WorldColEffect *eff = ctx;
    WorldColFigure *child = eff->figure->first_child;

    while (child != NULL) {
        child->rot.y += (s16)CoreObj_Leaf_0102(0x100);
        child = child->next_sibling;
    }
    return 0;
}

void WorldCol_Leaf_0025(void *ctx) {
    WorldColEffect *eff = ctx;
    void *raw = &gStaticData_0349;
    WorldColStateFn const *handlers = raw;

    if (eff->figure == NULL) {
        UiSprite_Step_0153(eff);
        return;
    }
    handlers[eff->state](eff);
}

void WorldCol_Math_0026(void *ctx) {
    WorldColEffect *eff = ctx;
    WorldColFigure *fig = eff->figure;
    WorldColTrailConfig *trail;
    s32 i;

    for (i = 0; i < 16; i++) {
        WorldColFigure *child = CoreObj_Math_0132(0x10, fig);
        u8 alpha;

        if (child == NULL) {
            UiSprite_Step_0154(eff);
            return;
        }

        SpriteEntity_InitFromTables(child, 0x1C, 0x22000200);
        child->color_18 = fig->color_18;
        child->color_1C = fig->color_1C;
        alpha = world_col_get_low_byte(child->color_1C);
        child->counter_20 = world_col_set_low_byte(child->counter_20, alpha);
        if ((fig->flags_00 & 8U) != 0U) {
            child->flags_00 |= 8U;
        }
        WorldCol_Leaf_0028(child);
    }

    trail = UiSprite_Step_0159(eff);
    if (trail != NULL) {
        trail->min_radius = 40.0f;
        trail->max_radius = 80.0f;
    }
    eff->state += 1;
}

s32 WorldCol_Math_0027(void *ctx) {
    WorldColEffect *eff = ctx;
    WorldColFigure *fig = eff->figure;
    WorldColFigure *child = fig->first_child;

    fig->rot.y += 0xB0;
    while (child != NULL) {
        if (child->delay_24 != 0) {
            child->delay_24 -= 1;
        } else {
            f32 dt = world_col_get_frame_time();
            f32 grow = 1.5f / (dt * 1.5f);

            child->scale.z += grow;
            child->scale.x += grow / 5.0f;
            if (child->scale.z > 1.5f) {
                f32 base_alpha = (f32)world_col_get_low_byte(child->counter_20);
                f32 half_dt = world_col_get_frame_time() * 0.5f;
                f32 cur_alpha = (f32)world_col_get_low_byte(child->color_1C);
                u32 new_alpha = (u32)(cur_alpha - (base_alpha / half_dt));
                u8 clamped_alpha = (u8)new_alpha;

                child->color_1C = world_col_set_low_byte(child->color_1C, clamped_alpha);
                if ((f32)clamped_alpha < (base_alpha / half_dt)) {
                    WorldCol_Leaf_0028(child);
                }
            }
            if ((eff->flags_04 & 8U) != 0U) {
                child->flags_02 &= (u16)~0xC00U;
            }
        }
        child = child->next_sibling;
    }
    return 0;
}

void WorldCol_Leaf_0028(void *ctx) {
    WorldColFigure *child = ctx;
    f32 time_scale = 0.0f;
    u8 base_alpha;

    child->scale.x = 0.00999999978f;
    child->scale.y = 0.00999999978f;
    child->scale.z = 0.00999999978f;
    child->rot.x = (s16)CoreObj_Leaf_0102(0xFFFF);
    child->rot.y = (s16)CoreObj_Leaf_0102(0xFFFF);
    child->rot.z = (s16)CoreObj_Leaf_0102(0xFFFF);

    base_alpha = world_col_get_low_byte(child->counter_20);
    child->color_1C = world_col_set_low_byte(child->color_1C, base_alpha);

    memcpy(&time_scale, &kFloatConst_0276, sizeof(time_scale));
    child->delay_24 = CoreObj_Leaf_0102((u16)(u32)((f64)time_scale * 0.7));
}

void WorldCol_Leaf_0029(void *ctx) {
    WorldColEffect *eff = ctx;
    void *raw = &gStaticData_0350;
    WorldColStateFn const *handlers = raw;

    if (eff->figure == NULL) {
        UiSprite_Step_0153(eff);
        return;
    }
    handlers[eff->state](eff);
}

void WorldCol_Math_0030(void *ctx) {
    WorldColEffect *eff = ctx;
    WorldColFigure *fig = eff->figure;
    s32 i;

    for (i = 0; i < 8; i++) {
        WorldColFigure *child = CoreObj_Math_0132(0x10, fig);
        s32 angle_offset = i * 0x37FF;
        f32 rand_val;

        if (child == NULL) {
            UiSprite_Step_0154(eff);
            return;
        }

        SpriteEntity_InitFromTables(child, 0x1C, 0x22000200);
        if ((fig->flags_00 & 8U) != 0U) {
            child->flags_00 |= 8U;
        }
        child->flags_02 &= (u16)~0xC00U;

        rand_val = (f32)(u32)CoreObj_Leaf_0102(0x2710);
        child->scale.z = 0.00100000005f;
        child->scale.y = 1.0f;
        child->rot.y = 0;
        child->scale.x = (f32)(((f64)rand_val * 0.0001 * 1.0) + 0.7);
        child->rot.x = (s16)(CoreObj_Leaf_0102(0x2000) + 0xC000);
        child->rot.z = (s16)(CoreObj_Leaf_0102(0x800) + angle_offset);
    }

    eff->state += 1;
}

s32 WorldCol_Leaf_0031(void *ctx) {
    WorldColEffect *eff = ctx;
    WorldColFigure *fig = eff->figure;
    WorldColFigure *child = fig->first_child;
    s32 idx = 0;

    while (child != NULL) {
        if ((idx & 1) != 0) {
            child->rot.z += 0xB0;
        } else {
            child->rot.z -= 0xB0;
        }
        if ((f64)child->scale.z < 1.5) {
            f32 dt = world_col_get_frame_time();
            child->scale.z = (f32)((f64)child->scale.z + (1.5 / (f64)(dt * 0.333000004f)));
        }
        child = child->next_sibling;
        idx += 1;
    }

    if ((eff->flags_04 & 8U) != 0U) {
        fig->counter_20 = 0U;
        eff->state += 1;
    }
    return 0;
}

s32 WorldCol_Leaf_0032(void *ctx) {
    WorldColEffect *eff = ctx;
    WorldColFigure *fig = eff->figure;
    WorldColFigure *child = fig->first_child;
    s32 idx = 0;

    fig->counter_20 += 1U;
    while (child != NULL) {
        f64 shrink;

        if ((idx & 1) != 0) {
            child->rot.z += 0xB0;
        } else {
            child->rot.z -= 0xB0;
        }
        if (child->rot.x != 0) {
            child->rot.x += (s16)(fig->counter_20 * 0x60U);
            if ((f64)child->rot.x > 0.0) {
                child->rot.x = 0;
            }
        }
        shrink = 0.7 / (f64)eff->decay_52;
        if (shrink < (f64)child->scale.x) {
            child->scale.x = (f32)((f64)child->scale.x - shrink);
        }
        child = child->next_sibling;
        idx += 1;
    }
    return 0;
}
