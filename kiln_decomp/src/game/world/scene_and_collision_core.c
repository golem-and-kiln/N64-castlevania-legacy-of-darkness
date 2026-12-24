/* World scene and collision visual effect handlers and phase dispatchers. */

#include <string.h>

#include "game_api.h"
#include "world/scene_and_collision_core.h"

static const f32 sWorldColScaleStep = 0.2f;
static const f32 sWorldColFadeDuration = 0.3f;
static const f32 sWorldColFlagClearDelay = 0.15f;
static const f32 sWorldColStage2Delay = 0.1f;
static const f32 sWorldColStage2AltDelay = 0.1f;
static const f32 sWorldColLateScaleMul = 1.05f;

static f64 WorldCol_ReadF64Global(const void *raw) {
    const f64 *ptr = raw;
    return *ptr;
}

static u32 WorldCol_GlobalSegOffset(const void *ptr) {
    u32 addr = 0;
    memcpy(&addr, &ptr, sizeof(addr));
    return addr & 0x00FFFFFFU;
}

static SceneAndCollisionWorldColSeg06Header *WorldCol_GetSeg06Header(u32 seg_offset) {
    u8 *base = gWorkMem_0429;
    void *hdr_ptr = &base[seg_offset & 0x00FFFFFFU];
    return hdr_ptr;
}

void WorldCol_Leaf_0001(void *node_ptr) {
    WorldColEffectNode *node = node_ptr;
    void *sprite = NULL;
    SceneAndCollisionWorldColFigure *fig = UiSprite_Step_0160(node);
    void *raw_zero_vec = &gStaticData_0335;
    const Vec3f *zero_vec = raw_zero_vec;
    Vec3f unused_pos = *zero_vec;
    f32 target_frame;
    f32 timer_f;

    (void)unused_pos;

    target_frame = 1.0f + (kFloatConst_0276 * gStaticData_0988);
    timer_f = (f32)node->timer;
    if (target_frame == timer_f) {
        if (fig != NULL) {
            sprite = UiSprite_Step_0114(0, 0x2E, 0x2E, &fig->pos, NULL, 0x20000000);
        }
        if (sprite != NULL) {
            Vec3f half_scale;
            u32 color_ref = 0;
            void *cb_ptr = WorldCol_Leaf_0002;

            half_scale.x = fig->scale.x * 0.5f;
            half_scale.y = fig->scale.y * 0.5f;
            half_scale.z = fig->scale.z * 0.5f;

            UiSprite_Step_0151(sprite, 0x4008, 0x40);
            UiSprite_Math_0138(sprite, &half_scale, 0x8000);
            UiSprite_Math_0138(sprite, &half_scale, 0x2000);

            memcpy(&color_ref, &gStaticData_0327, sizeof(color_ref));
            if (fig->color0.rgba == color_ref) {
                UiSprite_Step_0144(sprite, 0xEEEFEFFF, 0x800);
                UiSprite_Step_0144(sprite, 0x5D4DDDFF, 0x400);
            } else {
                UiSprite_Step_0144(sprite, 0xFEFFFFFF, 0x800);
                UiSprite_Step_0144(sprite, 0xFD9D00FF, 0x400);
            }

            UiSprite_Step_0152(sprite, cb_ptr);
        }
    }
}

void WorldCol_Leaf_0002(void *node_ptr, s32 unused_arg) {
    WorldColEffectNode *node = node_ptr;
    SceneAndCollisionWorldColFigure *fig = node->figure;
    f32 duration = kFloatConst_0276 * gStaticData_0989;
    f32 scale_factor = 1.0f;
    u16 angle_step = (u16)(0x3BE0 / (s32)(u16)(u32)duration);
    f32 start_frame = 1.0f + (kFloatConst_0276 * gStaticData_0990);
    f32 timer_f = (f32)node->timer;

    (void)unused_arg;

    if (start_frame < timer_f) {
        u16 angle;
        s16 sin_val;
        s16 cos_val;
        u32 elapsed;

        if ((start_frame + duration) <= timer_f) {
            UiSprite_Step_0153(node);
            return;
        }

        elapsed = (u32)(timer_f - start_frame);
        angle = (u16)(0x3BE0 - (u32)angle_step * elapsed);
        sin_val = sins(angle);
        cos_val = coss(angle);
        scale_factor = (((f32)sin_val / 32768.0f) / ((f32)cos_val / 32768.0f)) / 10.0f;
        fig->color1.ch.a = (u8)(s32)(255.0f * scale_factor);
    }

    fig->scale.x += gStaticData_0991 * scale_factor;
    fig->scale.z = fig->scale.x;
    fig->scale.y = fig->scale.x;
}

void WorldCol_Leaf_0003(void *node_ptr) {
    WorldColEffectNode *node = node_ptr;
    void *raw_table = &gStaticData_0336;
    WorldColPhaseFn *phase_table = raw_table;

    if (node->figure == NULL) {
        UiSprite_Step_0153(node);
        return;
    }

    phase_table[node->phase](node);
}

void WorldCol_Leaf_0004(void *node_ptr) {
    WorldColEffectNode *node = node_ptr;
    void *raw_table = &gStaticData_0337;
    WorldColPhaseFn *phase_table = raw_table;

    if (node->figure == NULL) {
        UiSprite_Step_0153(node);
        return;
    }

    phase_table[node->phase](node);
}

void WorldCol_Math_0005(void *node_ptr) {
    WorldColEffectNode *node = node_ptr;
    SceneAndCollisionWorldColFigure *fig = node->figure;
    void *raw_zero_vec = &gStaticData_0338;
    const Vec3f *zero_vec = raw_zero_vec;
    Vec3f unused_pos = *zero_vec;
    s16 is_alt_palette = 0;
    u32 palette_ref = 0;
    WorldColEffectWork *work;
    void *raw_cam_ptr;
    SceneAndCollisionWorldColFigure * const *cam_ptr_slot;
    SceneAndCollisionWorldColFigure *cam_fig;
    Vec3f cam_vec;
    Vec3f target_vec;
    s16 yaw = 0;
    SceneAndCollisionWorldColFigure *fig0;
    SceneAndCollisionWorldColFigure *child0;
    SceneAndCollisionWorldColFigure *fig1;
    SceneAndCollisionWorldColFigure *child1;
    SceneAndCollisionWorldColFigure *fig2;
    SceneAndCollisionWorldColFigure *fig3;
    SceneAndCollisionWorldColFigure *fig4;
    SceneAndCollisionWorldColFigure *fig5;
    u32 dl_off_0304;
    u32 dl_off_0305;
    SceneAndCollisionWorldColSeg06Header *seg6_hdr;

    (void)unused_pos;

    memcpy(&palette_ref, &gStaticData_0330, sizeof(palette_ref));
    if (fig->color0.rgba == palette_ref) {
        is_alt_palette = 1;
    }

    fig->flags0 |= 0x0200;
    fig->flags2 |= 0x1000;

    UiSprite_Step_0103(node);
    work = UiSprite_Step_0162(node);
    if (work == NULL) {
        UiSprite_Step_0153(node);
        return;
    }

    UiSprite_Step_0140(node, 0x60, 0x80);
    UiSprite_Step_0147(node, (u16)(u32)(kFloatConst_0276 * 0.5f));

    raw_cam_ptr = &gStaticData_1622;
    cam_ptr_slot = raw_cam_ptr;
    cam_fig = *cam_ptr_slot;

    Archive_Leaf_0096(&cam_vec, &cam_fig->scale, &cam_fig->pos);
    Archive_Math_0094(&cam_vec, &cam_vec, 10.0f);
    Archive_Leaf_0096(&target_vec, &fig->pos, &cam_fig->pos);
    Archive_Math_0094(&target_vec, &target_vec, 10.0f);

    if (!(Archive_Step_0092(&cam_vec, &target_vec) < gStaticData_0992)) {
        s32 rnd = CoreObj_Leaf_0102(0x4E20);
        s16 delta = (s16)((f64)(rnd - 0x2710) * WorldCol_ReadF64Global(&gStaticData_0993) * 512.0);
        if (delta >= 0) {
            yaw = (s16)(delta + 0x200);
        } else {
            yaw = (s16)(delta - 0x200);
        }
    }
    yaw = (s16)(yaw + 0x4000);

    fig0 = CoreObj_Math_0132(0x10, fig);
    work->figs[0] = fig0;
    if (fig0 == NULL) {
        UiSprite_Step_0153(node);
        return;
    }

    SpriteEntity_InitFromTables(fig0, 0x22, 0x22000200);
    fig0->flags0 &= (s16)0xFDFF;
    fig0->flags2 &= (u16)0xEFFF;
    if (is_alt_palette != 0) {
        fig0->color0.rgba = 0xEEEFEFFF;
        fig0->color1.rgba = 0x5D4DDDFF;
    }
    dl_off_0304 = WorldCol_GlobalSegOffset(&gStaticData_0304);
    fig0->dl_offset_34 = dl_off_0304;
    fig0->flags2 |= 0x0300;
    fig0->color3.rgba = 0xFF;
    fig0->color2.rgba = 1;
    fig0->rot.x = yaw;
    fig0->rot.z = (s16)((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * WorldCol_ReadF64Global(&gStaticData_0994) * 1024.0 + 4096.0);
    work->scales[0] = (f32)((f64)(f32)(u32)CoreObj_Leaf_0102(0x2710) * WorldCol_ReadF64Global(&gStaticData_0995) * 1.0 + 2.5);
    work->delays[0] = (s16)((f64)(f32)(u32)CoreObj_Leaf_0102(0x2710) * WorldCol_ReadF64Global(&gStaticData_0996) * (f64)(kFloatConst_0276 * gStaticData_0997) + (f64)(s16)(kFloatConst_0276 * gStaticData_0998));

    child0 = CoreObj_Math_0132(0x10, fig0);
    if (child0 == NULL) {
        UiSprite_Step_0153(node);
        return;
    }
    dl_off_0305 = WorldCol_GlobalSegOffset(&gStaticData_0305);
    child0->dl_offset_3C = dl_off_0305;

    fig1 = CoreObj_Math_0132(0x10, fig);
    work->figs[1] = fig1;
    if (fig1 == NULL) {
        UiSprite_Step_0153(node);
        return;
    }

    SpriteEntity_InitFromTables(fig1, 0x22, 0x22000200);
    fig1->flags0 &= (s16)0xFDFF;
    fig1->flags2 &= (u16)0xEFFF;
    if (is_alt_palette != 0) {
        fig1->color0.rgba = 0xEEEFEFFF;
        fig1->color1.rgba = 0x5D4DDDFF;
    }
    fig1->color3.rgba = 0xFF;
    fig1->color2.rgba = 1;
    fig1->flags2 |= 0x0300;
    fig1->dl_offset_34 = dl_off_0304;
    fig1->rot.x = yaw;
    fig1->rot.z = (s16)((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * WorldCol_ReadF64Global(&gStaticData_0999) * 1024.0 + 61440.0);
    work->scales[1] = (f32)((f64)(f32)(u32)CoreObj_Leaf_0102(0x2710) * WorldCol_ReadF64Global(&gStaticData_1000) * 1.0 + 2.5);
    work->delays[1] = (s16)((f64)(f32)(u32)CoreObj_Leaf_0102(0x2710) * WorldCol_ReadF64Global(&gStaticData_1001) * (f64)(kFloatConst_0276 * gStaticData_1002) + (f64)(s16)(kFloatConst_0276 * gStaticData_1003));

    child1 = CoreObj_Math_0132(0x10, fig1);
    if (child1 == NULL) {
        UiSprite_Step_0153(node);
        return;
    }
    child1->dl_offset_3C = dl_off_0305;

    fig2 = CoreObj_Math_0132(0x10, fig);
    work->figs[2] = fig2;
    if (fig2 == NULL) {
        UiSprite_Step_0153(node);
        return;
    }

    fig2->frame_idx = 0;
    SpriteEntity_InitFromTables(fig2, 0x2E, 0x22000200);
    fig2->flags0 &= (s16)0xFDFF;
    fig2->flags2 &= (u16)0xEFFF;
    fig2->flags0 |= (s16)0x8000;
    fig2->scale.z = 0.5f;
    fig2->scale.y = 0.5f;
    fig2->scale.x = 0.5f;
    if (is_alt_palette != 0) {
        fig2->color0.rgba = 0xEEEFEFFF;
        fig2->color1.rgba = 0x5D4DDDFF;
    } else {
        fig2->color0.rgba = 0xFEFFFFFF;
        fig2->color1.rgba = 0xFD9D00FF;
    }
    fig2->color1.ch.a = 0xFF;

    seg6_hdr = WorldCol_GetSeg06Header(CVL_SEG06_OFF_03D9F8);

    fig3 = CoreObj_Math_0132(0x10, fig);
    work->figs[3] = fig3;
    if (fig3 == NULL) {
        UiSprite_Step_0153(node);
        return;
    }

    SpriteEntity_InitFromTables(fig3, 0x23, 0x22000200);
    fig3->flags0 &= (s16)0xFDFF;
    fig3->flags2 &= (u16)0xEFFF;
    fig3->frame_idx = (u16)(s16)(CoreObj_Leaf_0102((u16)(seg6_hdr->frame_count - 2)) / 2);
    fig3->flags0 |= (s16)0x8000;
    work->delays[2] = (s16)((f64)(f32)(u32)CoreObj_Leaf_0102(0x2710) * WorldCol_ReadF64Global(&gStaticData_1004) * (f64)(kFloatConst_0276 * gStaticData_1005) + 0.0);

    fig4 = CoreObj_Math_0132(0x10, fig);
    work->figs[4] = fig4;
    if (fig4 == NULL) {
        UiSprite_Step_0153(node);
        return;
    }

    SpriteEntity_InitFromTables(fig4, 0x23, 0x22000200);
    fig4->flags0 &= (s16)0xFDFF;
    fig4->flags2 &= (u16)0xEFFF;
    fig4->frame_idx = (u16)(s16)(CoreObj_Leaf_0102((u16)(seg6_hdr->frame_count - 2)) / 2);
    fig4->flags0 |= (s16)0x8000;
    work->delays[3] = (s16)((f64)(f32)(u32)CoreObj_Leaf_0102(0x2710) * WorldCol_ReadF64Global(&gStaticData_1006) * (f64)(kFloatConst_0276 * gStaticData_1007) + 0.0);
    fig4->rot.z = (s16)-0x8000;

    fig5 = CoreObj_Math_0132(0x10, fig);
    work->figs[5] = fig5;
    if (fig5 == NULL) {
        UiSprite_Step_0153(node);
        return;
    }

    SpriteEntity_InitFromTables(fig5, 0x2A, 0x42000200);
    fig5->flags0 &= (s16)0xFDFF;
    fig5->flags2 &= (u16)0xEFFF;
    fig5->frame_idx = 0;
    fig5->dl_offset_34 = WorldCol_GlobalSegOffset(&gStaticData_0298);
    if (is_alt_palette != 0) {
        fig5->color0.rgba = 0xD3FFFFFF;
        fig5->color1.rgba = 0x6139FFFF;
    } else {
        fig5->color0.rgba = 0xFFFFFFFF;
        fig5->color1.rgba = 0xFF00FFFF;
    }
    fig5->color0.ch.a = 0xFF;
    fig5->scale.z = gStaticData_1008;
    fig5->scale.y = gStaticData_1008;
    fig5->scale.x = gStaticData_1008;
    fig5->pos.z -= 10.0f;

    node->phase += 1;
}

void WorldCol_Math_0006(void *node_ptr) {
    WorldColEffectNode *node = node_ptr;
    WorldColEffectWork *work = UiSprite_Step_0162(node);
    s32 all_cleared = 1;
    s32 idx;

    for (idx = WORLD_COL_SLOT_0; idx < WORLD_COL_SLOT_COUNT; idx++) {
        f32 fade_dur = kFloatConst_0276 * sWorldColFadeDuration;
        u16 angle_step = (u16)(0x3BE0 / (s32)(u16)(u32)fade_dur);
        SceneAndCollisionWorldColFigure *fig = work->figs[idx];
        f32 ratio = 1.0f;

        if (fig == NULL) {
            continue;
        }

        all_cleared = 0;

        switch (idx) {
            case WORLD_COL_SLOT_0:
            case WORLD_COL_SLOT_1: {
                s16 delay = work->delays[idx];
                u16 timer = node->timer;
                u16 angle1;
                u16 angle2;
                s16 sin1;
                s16 sin2;

                if (delay < (s32)timer) {
                    CoreObj_Step_0117(fig, 0);
                    work->figs[idx] = NULL;
                    break;
                }

                ratio = (f32)timer / (f32)delay;
                if (1.0f < ratio) {
                    ratio = 1.0f;
                }

                angle1 = (u16)(u32)(16384.0f * ratio);
                sin1 = sins(angle1);
                fig->scale.x = ((f32)sin1 / 32768.0f) * work->scales[idx];
                fig->scale.z = fig->scale.x;
                fig->scale.y = fig->scale.x;
                fig->color2.ch.a = (u8)(s32)(136.0f * ratio);

                angle2 = (u16)(u32)((14336.0f * ratio) + 2048.0f);
                sin2 = sins(angle2);
                fig->color3.ch.a = (u8)(s32)((1.0f - ((f32)sin2 / 32768.0f)) * 255.0f);
                break;
            }

            case WORLD_COL_SLOT_2: {
                f32 start_frame;
                f32 frame_f;

                if ((fig->flags0 & (s16)0x8000) != 0) {
                    f32 clear_delay = kFloatConst_0276 * sWorldColFlagClearDelay;
                    if (!(clear_delay < (f32)node->timer)) {
                        break;
                    }
                    fig->flags0 &= 0x7FFF;
                }

                start_frame = kFloatConst_0276 * sWorldColStage2Delay;
                frame_f = (f32)fig->frame_idx;
                if (start_frame < frame_f) {
                    u32 elapsed;
                    u16 angle;
                    s16 sin_val;
                    s16 cos_val;

                    if ((start_frame + fade_dur) <= frame_f) {
                        CoreObj_Step_0117(fig, 0);
                        work->figs[idx] = NULL;
                        start_frame = kFloatConst_0276 * sWorldColStage2AltDelay;
                        frame_f = (f32)fig->frame_idx;
                    }

                    elapsed = (u32)(frame_f - start_frame);
                    angle = (u16)(0x3BE0 - (u32)angle_step * elapsed);
                    sin_val = sins(angle);
                    cos_val = coss(angle);
                    ratio = (((f32)sin_val / 32768.0f) / ((f32)cos_val / 32768.0f)) / 10.0f;
                    fig->color1.ch.a = (u8)(s32)(255.0f * ratio);
                }

                fig->frame_idx += 1;
                fig->scale.x += sWorldColScaleStep * ratio;
                fig->scale.z = fig->scale.x;
                fig->scale.y = fig->scale.x;
                break;
            }

            case WORLD_COL_SLOT_3:
            case WORLD_COL_SLOT_4: {
                if (fig->flags0 >= 0) {
                    SceneAndCollisionWorldColSeg06Header *hdr = WorldCol_GetSeg06Header(CVL_SEG06_OFF_03D9F8);
                    fig->frame_idx += 1;
                    if ((s32)fig->frame_idx < (s32)(hdr->frame_count - 1)) {
                        break;
                    }
                    CoreObj_Step_0117(fig, 0);
                    work->figs[idx] = NULL;
                } else {
                    s16 delay = work->delays[idx - 1];
                    if (delay >= (s32)node->timer) {
                        break;
                    }
                    fig->flags0 &= 0x7FFF;
                    Archive_Math_0176(0x349, fig->extra_a8);
                }
                break;
            }

            case WORLD_COL_SLOT_5: {
                SceneAndCollisionWorldColSeg06Header *hdr = WorldCol_GetSeg06Header(WORLD_COL_SEG06_OFF_03DFB8);
                f32 fade_step = kFloatConst_0276 * sWorldColScaleStep;
                u8 alpha1 = fig->color1.ch.a;
                f32 fade_amount = 255.0f / fade_step;

                fig->scale.x = 1.0f;
                fig->scale.y = 1.0f;
                fig->scale.z = 1.0f;

                if (alpha1 == 0xFF) {
                    u8 alpha0 = fig->color0.ch.a;
                    if ((s32)alpha0 >= 0x81) {
                        fig->color0.ch.a = (u8)(alpha0 - 0x80);
                        break;
                    }
                    if ((s32)fig->frame_idx < (s32)(hdr->frame_count - 2)) {
                        fig->frame_idx += 1;
                        fig->color0.ch.a = 0xFF;
                        break;
                    }
                    fig->color1.ch.a = (u8)(s32)((f32)alpha1 - fade_amount);
                    fig->color0.ch.a = 0;
                    if (idx == WORLD_COL_SLOT_2) {
                        fig->scale.x *= sWorldColLateScaleMul;
                        fig->scale.z = fig->scale.x;
                        fig->scale.y = fig->scale.x;
                    }
                } else if (fade_amount < (f32)alpha1) {
                    fig->color1.ch.a = (u8)(s32)((f32)alpha1 - fade_amount);
                } else {
                    CoreObj_Step_0117(fig, 0);
                    work->figs[idx] = NULL;
                }
                break;
            }
        }
    }

    if (all_cleared != 0) {
        UiSprite_Step_0153(node);
    }
}
