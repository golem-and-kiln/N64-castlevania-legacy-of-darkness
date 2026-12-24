/*
 * Menu and frontend UI mesh generation, effect state helpers, and display-list builder.
 */
#include "game_api.h"
#include "ui/menu_and_frontend_delta.h"

static MenuAndFrontendUiMenuGfxCmd *UiMenu_EmitTileLoad(
    MenuAndFrontendUiMenuGfxCmd *dl,
    u32 tex_addr,
    u16 tex_width,
    s32 uls,
    s32 ult,
    s32 lrs_end,
    s32 lrt_end
) {
    u32 line = (u32)(((((lrs_end - uls) * 2) + 7) >> 3) & 0x1FF);
    u32 uls_coord = ((u32)(uls * 4) & 0xFFFU) << 12;
    u32 ult_coord = (u32)(ult * 4) & 0xFFFU;
    u32 lrs_coord = ((u32)((lrs_end - 1) * 4) & 0xFFFU) << 12;
    u32 lrt_coord = (u32)((lrt_end - 1) * 4) & 0xFFFU;

    dl[0].w0 = 0xFD100000U | (((u32)tex_width - 1U) & 0xFFFU);
    dl[0].w1 = tex_addr;
    dl[1].w0 = 0xF5100000U | (line << 9);
    dl[1].w1 = 0x07080200U;
    dl[2].w0 = 0xE6000000U;
    dl[2].w1 = 0U;
    dl[3].w0 = 0xF4000000U | uls_coord | ult_coord;
    dl[3].w1 = 0x07000000U | lrs_coord | lrt_coord;
    dl[4].w0 = 0xE7000000U;
    dl[4].w1 = 0U;
    dl[5].w0 = 0xF5100000U | (line << 9);
    dl[5].w1 = 0x00080200U;
    dl[6].w0 = 0xF2000000U | uls_coord | ult_coord;
    dl[6].w1 = lrs_coord | lrt_coord;
    return &dl[7];
}

void UiMenu_Leaf_0034(void *node_ptr) {
    UiMenuEffectNode *node = node_ptr;
    UiMenuDisplayWork *work = node->display_work;
    s32 *frame_slots = &gGameState.state_field_003C;
    s16 slot_index = (s16)(gGameState.state_field_0078 - 2);
    u32 masked_addr;

    if (slot_index == -1) {
        slot_index = 2;
    }
    if (slot_index == -2) {
        slot_index = 1;
    }
    masked_addr = (u32)frame_slots[slot_index] & 0x00FFFFFFU;
    work->addr_a = masked_addr;
    work->addr_b = masked_addr;
}

void UiMenu_Leaf_0035(void *node_ptr) {
    UiMenuEffectNode *node = node_ptr;

    node->mesh_data->grid_size = 0x400;
    node->display_work->active_flag = 0;
}

void UiMenu_Leaf_0036(void *node_ptr) {
    UiMenuEffectNode *node = node_ptr;
    UiMenuDisplayWork *work = node->display_work;
    UiMenuMeshData *mesh = node->mesh_data;

    mesh->offset_x += work->step;
    mesh->offset_y += work->step;
    work->active_flag = 0;
}

void UiMenu_Leaf_0037(void *node_ptr) {
    UiMenuEffectNode *node = node_ptr;
    UiMenuRenderTarget *target = node->render_target;

    target->mode_flags = 0;
    target->mode_flags &= 7;
    node->display_work->active_flag = 0;
}

void UiMenu_Leaf_0038(void *grid_ptr) {
    UiMenuGridSpec *grid = grid_ptr;
    s32 row_limit = (s32)grid->rows + 1;
    s32 row = 0;

    if (row_limit > 0) {
        s32 col_limit = (s32)grid->cols + 1;

        do {
            s32 col = 0;

            if (col_limit > 0) {
                do {
                    s32 row_stride = (s32)grid->rows + 1;
                    UiMenuVertex *vtx = &grid->vertices[(row * row_stride) + col];
                    s16 cell_w = grid->cell_w;
                    s16 cell_h = grid->cell_h;
                    u16 rows = grid->rows;

                    vtx->x = (s16)((cell_w * col) - (((s32)grid->cols * cell_w) / 2));
                    vtx->y = (s16)((((s32)rows * cell_h) / 2) - (cell_h * row));
                    vtx->z = 0;
                    vtx->flag = 0;
                    vtx->u = (s16)(((cell_w * col) + grid->tex_u0) << 6);
                    vtx->v = (s16)(((cell_h * row) + grid->tex_v0) << 6);
                    vtx->r = 0;
                    vtx->g = 0;
                    vtx->b = 0x7E;
                    vtx->a = 0xFF;

                    col += 1;
                    col_limit = (s32)grid->cols + 1;
                } while (col < col_limit);
                row_limit = (s32)grid->rows + 1;
            }
            row += 1;
        } while (row < row_limit);
    }
}

void * UiMenu_Step_0039(void *desc_ptr, void *ctx_ptr, void *param) {
    UiMenuSpriteDesc *desc = desc_ptr;
    UiMenuRenderCtx *ctx = ctx_ptr;
    MenuAndFrontendUiMenuGfxCmd *dl_start = desc->dl_table->dl_ptrs[gGameState.state_field_002C];
    MenuAndFrontendUiMenuGfxCmd *dl = dl_start;
    u32 dynamic_vtx_addr = 0U;

    if ((desc->flags & 0x200U) != 0U) {
        UiMenu_Leaf_0040(ctx, param);
        dynamic_vtx_addr = ctx->vtx_table->addrs[gGameState.state_field_002C];
    }

    dl[0].w0 = 0xE7000000U;
    dl[0].w1 = 0U;
    dl[1].w0 = 0xDE000000U;
    dl[1].w1 = desc->setup_dl;
    dl[2].w0 = 0xD7000002U;
    dl[2].w1 = 0x80008000U;
    if ((desc->flags & 0x400U) != 0U) {
        dl[3].w0 = 0xFCFFC7FFU;
        dl[3].w1 = 0xFF8CFE7FU;
    } else {
        dl[3].w0 = 0xFC61FEC3U;
        dl[3].w1 = 0x11FCF67BU;
    }
    dl[4].w0 = 0xFA000000U;
    dl[4].w1 = ((u32)desc->color_r << 24)
             | (((u32)desc->color_g & 0xFFU) << 16)
             | (((u32)desc->color_b & 0xFFU) << 8)
             | ((u32)desc->color_a & 0xFFU);
    dl[5].w0 = 0xE3001201U;
    dl[5].w1 = 0U;
    dl = &dl[6];

    if ((desc->flags & 0x10U) != 0U) {
        s32 row = 0;

        if (desc->rows > 0) {
            do {
                s32 col = 0;
                s32 v0_idx = 0;
                s32 v1_idx = 0x12;
                s32 v2_idx = 2;

                dl->w0 = 0x01012024U;
                if ((desc->flags & 0x200U) != 0U) {
                    dl->w1 = dynamic_vtx_addr + (u32)((((s32)desc->rows + 1) * row) * 0x10);
                } else {
                    dl->w1 = desc->vtx_addr + (u32)((row * ((s32)desc->rows + 1)) * 0x10);
                }
                dl = &dl[1];

                if (desc->rows > 0) {
                    s32 v3_idx = 0x14;

                    do {
                        s32 uls;
                        s32 ult;
                        s32 lrs_end;
                        s32 lrt_end;
                        u32 i0;
                        u32 i1;
                        u32 i2;
                        u32 i3;

                        dl->w0 = 0xE7000000U;
                        dl->w1 = 0U;
                        dl = &dl[1];

                        if ((desc->flags & 8U) != 0U) {
                            uls = (s32)desc->tile_w * col;
                            ult = (s32)desc->tile_h * row;
                            lrs_end = uls + (s32)desc->tile_w + (s32)desc->pad_w;
                            lrt_end = ult + (s32)desc->tile_h + (s32)desc->pad_h;
                        } else {
                            s32 step_u = (s32)desc->total_w / (s32)desc->cols;
                            s32 step_v = (s32)desc->total_h / (s32)desc->rows;

                            uls = step_u * col;
                            ult = step_v * row;
                            lrs_end = uls + step_u;
                            lrt_end = ult + step_v;
                        }

                        dl = UiMenu_EmitTileLoad(
                            dl,
                            desc->tex_addr,
                            desc->tex_width,
                            uls,
                            ult,
                            lrs_end,
                            lrt_end
                        );

                        i0 = (u32)v0_idx & 0xFFU;
                        i1 = (u32)v1_idx & 0xFFU;
                        i2 = (u32)v2_idx & 0xFFU;
                        i3 = (u32)v3_idx & 0xFFU;

                        if (((row == 0) && ((col + 1) == (s32)desc->cols))
                            || (((row + 1) == (s32)desc->rows) && (col == 0))) {
                            dl->w0 = 0x06000000U | (i0 << 16) | (i1 << 8) | i2;
                            dl->w1 = (i1 << 16) | (i3 << 8) | i2;
                        } else {
                            dl->w0 = 0x06000000U | (i0 << 16) | (i3 << 8) | i2;
                            dl->w1 = (i1 << 16) | (i3 << 8) | i0;
                        }
                        dl = &dl[1];

                        col += 1;
                        v0_idx += 2;
                        v1_idx += 2;
                        v2_idx += 2;
                        v3_idx += 2;
                    } while (col < (s32)desc->rows);
                }
                row += 1;
            } while (row < (s32)desc->rows);
        }
    } else {
        s32 slice = 0;
        u32 vtx_offset = 0U;

        if (desc->slice_count > 0U) {
            do {
                s32 abs_h = (desc->height < 0) ? -desc->height : desc->height;
                s32 slice_v = ((s32)desc->v_step * slice) + (s32)desc->v_offset;

                dl->w0 = 0xE7000000U;
                dl->w1 = 0U;
                dl = &dl[1];

                dl = UiMenu_EmitTileLoad(
                    dl,
                    desc->tex_addr,
                    desc->tex_width,
                    (s32)desc->u0,
                    (s32)desc->v0 + slice_v,
                    (s32)desc->u1,
                    abs_h + slice_v
                );

                dl[0].w0 = 0x01004008U;
                dl[0].w1 = desc->vtx_addr + vtx_offset;
                dl[1].w0 = 0x06000602U;
                dl[1].w1 = 0x00040600U;
                dl = &dl[2];

                slice += 1;
                vtx_offset += 0x20U;
            } while (slice < (s32)desc->slice_count);
        }
    }

    dl->w0 = 0xDF000000U;
    dl->w1 = 0U;
    osVirtualToPhysical(dl_start);
    return dl_start;
}
