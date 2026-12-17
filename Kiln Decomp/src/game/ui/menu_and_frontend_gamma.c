/* Menu and frontend screen-warp / framebuffer strip effect setup and update. */

#include "game_api.h"
#include "ui/menu_and_frontend_gamma.h"

static void UiGamma_InitStripVertex(UiGammaVtx *vtx, s16 x, s16 y, s16 u, s16 v) {
    vtx->x = x;
    vtx->y = y;
    vtx->z = 0;
    vtx->flag = 0;
    vtx->u = u;
    vtx->v = v;
    vtx->r = 0;
    vtx->g = 0;
    vtx->b = 0x7E;
    vtx->a = 0xFF;
}

void UiMenu_Math_0028(void *obj) {
    UiGammaObj *node = obj;
    UiGammaSpritePair *sprite_pair = node->sprite_pair;
    UiGammaWork *work = node->work;
    UiGammaDrawNode *draw_node;
    UiGammaXformNode *xform;
    UiGammaVtx *vtx;
    s16 grid_h;
    s16 u0 = 0;
    s16 u1 = 0;
    s16 i;

    if (gWorkMem_0402 != 0) {
        work->max_strips = 0x100;
        work->width = 0x280;
        work->height = 0x1E0;
        work->origin_x = -0x140;
        work->origin_y = 0xF0;
        grid_h = 0x1E0;
        work->dlist_size = (s16)((work->max_strips * 0x50) + 0xB8);
        work->default_strip_h = 3;
        work->default_x1 = 0x280;
        work->default_y1 = -3;
        work->default_u1 = 0x280;
        work->default_dy = 3;
        work->grid_cols = 8;
        work->grid_rows = 0x20;
        work->grid_w = 0x280;
    } else {
        work->max_strips = 0x40;
        work->width = 0x140;
        work->height = 0xF0;
        work->origin_x = -0xA0;
        work->origin_y = 0x78;
        grid_h = 0xF0;
        work->dlist_size = (s16)((work->max_strips * 0x50) + 0xB8);
        work->default_strip_h = 6;
        work->default_x1 = 0x140;
        work->default_y1 = -6;
        work->default_u1 = 0x140;
        work->default_dy = 6;
        work->grid_cols = 8;
        work->grid_rows = 8;
        work->grid_w = 0x140;
    }
    work->grid_h = grid_h;

    work->dlist_slots = CoreObj_Step_0068(obj, 0U, work->dlist_size, 4);
    work->dlist_slots->slots[gGameState.state_field_002C]->hi = 0xDF000000U;
    work->dlist_slots->slots[gGameState.state_field_002C]->lo = 0;
    work->dlist_slots->slots[gGameState.state_field_002E]->hi = 0xDF000000U;
    work->dlist_slots->slots[gGameState.state_field_002E]->lo = 0;
    if (gGameState.state_field_0024 == 3) {
        work->dlist_slots->slots[gGameState.state_field_0030]->hi = 0xDF000000U;
        work->dlist_slots->slots[gGameState.state_field_0030]->lo = 0;
    }

    if (work->flags & 0x100) {
        UiMenu_Leaf_0034(obj);
    } else {
        UiMenu_Step_0032(obj, 0, 0);
    }

    if (work->flags & 0x2000) {
        xform = CoreObj_Step_0124(0x40, 0xA);
    } else {
        xform = CoreObj_Step_0124(0x40, 9);
    }
    work->xform_node = xform;
    node->root_xform = xform;

    {
        void *init_arg = NULL;
        memcpy(&init_arg, gStaticData_1622, sizeof(u32));
        CoreObj_Leaf_0126(work->xform_node, init_arg);
    }

    work->xform_node->pos_y = 0.0f;
    work->xform_node->pos_x = work->xform_node->pos_y;
    work->xform_node->pos_z = 100.0f;
    node->child_xform = CoreObj_Math_0131(0x400, work->xform_node);

    if (work->flags & 0x800) {
        draw_node = CoreObj_Math_0132(4, node->child_xform);
    } else {
        draw_node = CoreObj_Math_0131(4, work->xform_node);
    }
    node->draw_node = draw_node;
    draw_node->phys_addr = osVirtualToPhysical(&gStaticData_0442);
    draw_node->flags |= 0x200U;
    if (work->flags & 0x80) {
        draw_node->flags |= 0x8000U;
    }

    if (gWorkMem_0402 != 0) {
        draw_node->scale_x = gStaticData_1334;
        draw_node->scale_y = gStaticData_1335;
        draw_node->pos_x = (f32)(-work->origin_x) - 274.0f;
        draw_node->pos_y = (f32)(-work->origin_y) + gStaticData_1336;
    } else {
        draw_node->scale_x = gStaticData_1337;
        draw_node->scale_y = gStaticData_1337;
        draw_node->pos_x = (f32)(-0.5 - ((f64)work->origin_x + 160.0));
        draw_node->pos_y = (f32)(0.5 - ((f64)work->origin_y - 120.0));
    }

    work->phys_addr = osVirtualToPhysical(&gStaticData_0442);
    work->tex_buf_copy = work->tex_buf;

    if (work->flags & 8) {
        s16 abs_y1;
        s32 span_y;

        draw_node->pos_y -= (f32)work->src_y;
        work->y0 = 0;
        work->strip_h = (s16)(0x780 / (work->x1 - work->x0));
        work->y1 = (s16)(-work->strip_h);
        abs_y1 = (work->y1 < 0) ? (s16)(-work->y1) : work->y1;
        span_y = ((s32)work->height - work->src_h) + work->src_y;
        if (gWorkMem_0402 != 0) {
            work->num_strips = (u16)(s32)((160.0 / ((f32)abs_y1 / 3.0)) - (f64)(span_y / work->strip_h));
        } else {
            work->num_strips = (u16)(s32)((40.0 / ((f32)abs_y1 / 6.0)) - (f64)(span_y / work->strip_h));
        }
        u0 = (s16)(work->x0 << 6);
        u1 = (s16)(work->x1 << 6);
        if (work->flags & 0x10) {
            work->grid.cols = 8;
            work->grid.rows = 8;
            work->grid.param_40 = 0x23;
            work->grid.param_42 = 0x19;
            work->grid.param_44 = 0x14;
            work->grid.param_46 = 0x14;
            work->num_strips = (u16)(work->grid.cols * work->grid.rows);
        }
    } else if (work->flags & 0x10) {
        work->num_strips = (u16)(((work->grid_cols + 1) * (work->grid_rows + 1)) / 2);
    } else {
        work->src_y = 0;
        work->src_h = (gWorkMem_0402 != 0) ? 0x1E0 : 0xF0;
        work->x0 = 0;
        work->y0 = 0;
        work->x1 = work->default_x1;
        work->y1 = work->default_y1;
        work->strip_h = work->default_strip_h;
        work->num_strips = (gWorkMem_0402 != 0) ? 0xA0U : 0x28U;
        u0 = 0;
        u1 = (s16)(work->default_u1 << 6);
    }

    work->counter_30 = 0;
    work->counter_2E = 0;
    work->counter_2C = 0;
    if (work->flags & 0x20) {
        work->timer = 0;
    }
    if (!(work->flags & 0x40)) {
        work->timer = 0xFFU;
    }

    vtx = CoreObj_Step_0067(obj, 0, (u32)((work->num_strips * 2 * 0x10) + 0x20), 1);
    work->vtx_buf = vtx;

    if (work->flags & 0x10) {
        work->grid.vtx_buf = vtx;
        if (work->flags & 8) {
            UiMenu_Leaf_0038(&work->grid);
        } else {
            s16 row;
            s32 row_count = work->grid_rows + 1;
            s32 col_count = work->grid_cols + 1;

            for (row = 0; row < row_count; row++) {
                s16 col;
                for (col = 0; col < col_count; col++) {
                    s32 idx = (row * (work->grid_rows + 1)) + col;
                    s16 vx = (s16)(((work->grid_w / work->grid_cols) * col) + work->origin_x);
                    s16 vy = (s16)((-(work->grid_h / work->grid_rows) * row) + work->origin_y);
                    s16 vu = (s16)(((work->grid_w / work->grid_cols) * col) << 6);
                    s16 vv = (s16)(((work->grid_h / work->grid_rows) * row) << 6);

                    UiGamma_InitStripVertex(&vtx[idx], vx, vy, vu, vv);
                }
                row_count = work->grid_rows + 1;
            }
        }
    } else {
        s16 x_left = (s16)(work->x0 + work->origin_x);
        s16 x_right = (s16)(work->x1 + work->origin_x);

        for (i = 0; i < (s32)work->num_strips; i += 2) {
            s32 base = i * 2;
            s16 y_top = (s16)((work->y0 - (work->strip_h * i)) + work->origin_y);
            s16 y_bot = (s16)((work->y1 - (work->strip_h * i)) + work->origin_y);
            s16 v_top = (s16)(((work->strip_h * i) + work->src_y) << 6);
            s16 v_bot = (s16)(((work->strip_h * i) + work->strip_h + work->src_y) << 6);

            UiGamma_InitStripVertex(&vtx[base + 0], x_left, y_top, u0, v_top);
            UiGamma_InitStripVertex(&vtx[base + 1], x_right, y_top, u1, v_top);
            UiGamma_InitStripVertex(&vtx[base + 2], x_left, y_bot, u0, v_bot);
            UiGamma_InitStripVertex(&vtx[base + 3], x_right, y_bot, u1, v_bot);
        }
        if ((work->num_strips % 2) == 0) {
            s32 base = i * 2;
            s16 y_top = (s16)((work->y0 - (work->strip_h * i)) + work->origin_y);
            s16 v_top = (s16)(((work->strip_h * i) + work->src_y) << 6);

            UiGamma_InitStripVertex(&vtx[base + 0], x_left, y_top, u0, v_top);
            UiGamma_InitStripVertex(&vtx[base + 1], x_right, y_top, u1, v_top);
        }
    }

    if (work->flags & 0x200) {
        UiGammaSpriteEx *sprite_ex = &sprite_pair->ex;
        void *raw_tbl = &gStaticData_0438;
        void * const *pal_table = raw_tbl;

        sprite_pair->head.reserved_04 = 0;
        sprite_pair->head.reserved_08 = 0;
        sprite_pair->head.vtx_ptr = work->vtx_buf;
        UiSprite_Step_0067(obj, sprite_pair, work->vtx_buf, 0x510);

        sprite_ex->angle = 0;
        sprite_ex->scale = 0x1000;
        sprite_ex->flags = -0x8000;
        sprite_ex->palette_ptr = &gStaticData_0437;
        sprite_ex->vel_y = 5.0f;
        sprite_ex->vel_x = 5.0f;
        sprite_ex->pos_y = 0.0f;
        sprite_ex->pos_x = 0.0f;
        sprite_ex->palette_ptr = pal_table[node->palette_index & 3];
    }

    draw_node->vtx_ptr = UiMenu_Step_0039(work, sprite_pair, &sprite_pair->ex);
    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
}

void UiMenu_Math_0029(void *obj) {
    UiGammaObj *node = obj;
    UiGammaSpritePair *sprite_pair = node->sprite_pair;
    UiGammaWork *work = node->work;
    UiGammaDrawNode *draw_node = node->draw_node;
    u16 flags;

    switch (work->mode) {
    case UI_GAMMA_MODE_1:
        UiMenu_Leaf_0035(obj);
        break;
    case UI_GAMMA_MODE_2:
        UiMenu_Leaf_0036(obj);
        break;
    case UI_GAMMA_MODE_3:
        UiMenu_Leaf_0037(obj);
        break;
    }

    if (work->flags & 0x80) {
        draw_node->flags |= 0x8000U;
    } else if (draw_node->flags & 0x8000U) {
        draw_node->flags &= 0x7FFFU;
    }

    if (work->flags & 0x100) {
        UiMenu_Leaf_0034(obj);
    }

    if (work->flags & 4) {
        work->timer--;
        if (work->timer == 0) {
            work->flags |= 1;
            work->flags &= 0xFFFBU;
        }
    }

    flags = work->flags;
    if (!(flags & 0x100) && (flags & 0x1000)) {
        UiMenu_Step_0033(obj, 0, 0);
        work->flags &= 0xEFFFU;
        flags = work->flags;
    }

    if (flags & 0x200) {
        UiGammaSpriteEx *sprite_ex = &sprite_pair->ex;
        UiMenu_Leaf_0041(sprite_ex);
        if (work->flags & 0x4000) {
            sprite_ex->vel_y = 0.0f;
            sprite_ex->vel_x = 0.0f;
        }
        if (work->flags & 0x100) {
            UiMenu_Leaf_0042(sprite_ex, draw_node);
        }
        draw_node->vtx_ptr = UiMenu_Step_0039(work, sprite_pair, sprite_ex);
    } else {
        draw_node->vtx_ptr = UiMenu_Step_0039(work, sprite_pair, &sprite_pair->ex);
    }

    if (work->flags & 1) {
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    }
}

void UiMenu_Leaf_0030(void *obj) {
    UiGammaObj *node = obj;
    node->callback();
}

s32 UiMenu_Leaf_0031(void) {
    switch (gGameState.state_field_0078) {
    case UI_GAMMA_FB_SLOT_0:
        return gGameState.state_field_003C;
    case UI_GAMMA_FB_SLOT_1:
        return gGameState.state_field_0040;
    case UI_GAMMA_FB_SLOT_2:
        return gGameState.state_field_0044;
    default:
        return gGameState.state_field_003C;
    }
}

s32 UiMenu_Step_0032(void *obj, s32 unused1, s32 unused2) {
    UiGammaObj *node = obj;
    UiGammaWork *work = node->work;
    u32 size = (u32)work->width * 2U * (u32)work->height;
    s32 src_fb;
    void *src_ptr = NULL;
    void *buf;
    s32 ret = 0;

    (void)unused1;
    (void)unused2;

    src_fb = UiMenu_Leaf_0031();
    memcpy(&src_ptr, &src_fb, sizeof(src_fb));
    buf = CoreObj_Step_0066(obj, 0, size, 5);
    CoreObj_Leaf_0011(src_ptr, buf, size);
    work->tex_buf = buf;
    memcpy(&ret, &buf, sizeof(ret));
    return ret;
}

s32 UiMenu_Step_0033(void *obj, s32 unused1, s32 unused2) {
    UiGammaObj *node = obj;
    UiGammaWork *work = node->work;
    u32 size = (u32)work->width * 2U * (u32)work->height;
    s32 src_fb;
    void *src_ptr = NULL;
    s32 ret = 0;

    (void)unused1;
    (void)unused2;

    src_fb = UiMenu_Leaf_0031();
    memcpy(&src_ptr, &src_fb, sizeof(src_fb));
    CoreObj_Leaf_0011(src_ptr, work->tex_buf, size);
    memcpy(&ret, &work->tex_buf, sizeof(ret));
    return ret;
}
