/* Warped menu texture-grid builder and gameplay HUD controller routines. */

#include "game_api.h"
#include "ui/menu_and_frontend_alpha.h"

typedef void (*UiMenuStateHandler)(void *node);

static f32 UiMenu_ReadF32Global(const u32 *word_ptr) {
    f32 value = 0.0f;

    memcpy(&value, word_ptr, sizeof(value));
    return value;
}

static f64 UiMenu_ReadF64Global(const u32 *word_ptr) {
    const void *raw = word_ptr;
    const f64 *dbl_ptr = raw;

    return *dbl_ptr;
}

static void *UiMenu_ReadPtrGlobal(const u32 *word_ptr) {
    const void *raw = word_ptr;
    void *const *ptr_ref = raw;

    return *ptr_ref;
}

static s16 UiMenu_ReadS16Global(const u32 *word_ptr) {
    const void *raw = word_ptr;
    const s16 *val_ptr = raw;

    return *val_ptr;
}

static s8 UiMenu_ReadS8Global(const u32 *word_ptr) {
    const void *raw = word_ptr;
    const s8 *val_ptr = raw;

    return *val_ptr;
}

static void *UiMenu_CallbackPtr(void (*fn)(void *, s32, s32)) {
    void *ptr = NULL;

    memcpy(&ptr, &fn, sizeof(fn));
    return ptr;
}

static UiMenuSprite *UiMenu_CreateHudSprite(
    s32 kind, void *parent, u32 gfx_offset, u32 color,
    f32 pos_x, f32 pos_y, f32 pos_z,
    f32 scale_x, f32 scale_y, f32 scale_z,
    s32 reset_frames
) {
    void *raw_sprite = (parent == NULL)
        ? CoreObj_Math_0131(kind, UiMenu_ReadPtrGlobal(&gStaticData_1628))
        : CoreObj_Math_0132(kind, parent);
    UiMenuSprite *sprite = raw_sprite;

    sprite->gfx_offset = gfx_offset;
    sprite->render_layer = 0xC6U;
    sprite->flags |= 0x800U;
    sprite->color = color;
    if (reset_frames != 0) {
        sprite->frame_a = 0;
        sprite->frame_b = 0;
    }
    UiMenu_Leaf_0024(sprite, pos_x, pos_y, pos_z, scale_x, scale_y, scale_z);
    return sprite;
}

s32 UiMenu_Math_0010(void *node, u16 origin_x, u16 origin_y) {
    UiMenuMeshNode *mesh = node;
    UiMenuMeshDesc *desc = mesh->desc;
    s16 width = desc->width;
    s16 height = desc->height;
    f32 half_w = (f32)width / 2.0f;
    f32 half_h = (f32)height / 2.0f;
    s32 step_x = (width / (desc->cols - 1)) & 0xFFFF;
    s32 step_y = (height / (desc->rows - 1)) & 0xFFFF;
    s16 buf_idx;
    u8 *vtx_pool;
    void *vtx_raw;
    UiMenuGridVtx *vtx;
    f32 neg_half_w;
    f32 pos_half_h;
    s16 row;
    s16 col;

    (void)__osSdkHelper_118((half_w * half_w) + (half_h * half_h) + (0.0f * 0.0f));

    buf_idx = UiMenu_ReadS16Global(&gWorkMem_0400);
    vtx_pool = mesh->buffers->vtx_pools[buf_idx];
    vtx_raw = &vtx_pool[desc->vtx_offset];
    vtx = vtx_raw;

    neg_half_w = (f32)(-(desc->width * 0.5));
    pos_half_h = (f32)(desc->height * 0.5);

    row = 0;
    if (desc->rows > 0) {
        do {
            col = 0;
            if (desc->cols > 0) {
                f32 f_row = (f32)row;
                f32 f_orig_x = (f32)origin_x;
                f32 f_orig_y = (f32)origin_y;

                do {
                    f32 f_col = (f32)col;
                    f32 rel_x;
                    f32 rel_y;
                    f32 dx;
                    f32 dy;
                    f32 sq_dx;
                    f32 sq_dy;
                    f32 warp_pos_x;
                    f32 warp_uv_x;
                    f32 warp_pos_y;
                    f32 warp_uv_y;
                    s32 last_row;

                    vtx->x = (s16)((desc->width * (f_col / (desc->cols - 1))) + neg_half_w);
                    vtx->z = 0;
                    vtx->flag = 0;
                    vtx->y = (s16)(pos_half_h - (desc->height * (f_row / (desc->rows - 1))));
                    vtx->s = (s16)((s32)(f_orig_x + (desc->width * (f_col / (desc->cols - 1)))) << 6);
                    vtx->r = 0;
                    vtx->g = 0;
                    vtx->b = 0x80U;
                    vtx->a = 0xFFU;
                    vtx->t = (s16)((s32)(f_orig_y + (desc->height * (f_row / (desc->rows - 1)))) << 6);

                    last_row = desc->rows - 1;
                    if (((row == 0) && (col == 0)) ||
                        ((row == 0) && ((col + 1) == desc->cols)) ||
                        ((row == last_row) && (col == 0)) ||
                        ((row == last_row) && ((col + 1) == desc->cols))) {
                        vtx->a = 0;
                    }

                    rel_x = (f32)(vtx->s >> 6) - f_orig_x;
                    rel_y = (f32)(vtx->t >> 6) - f_orig_y;

                    dx = rel_x - half_w;
                    sq_dx = dx * dx;
                    warp_pos_x = (f32)(((1.0 - (__osSdkHelper_118(sq_dx) / half_w)) / 2.0) * desc->warp_pos);
                    warp_uv_x = (f32)(((1.0 - (__osSdkHelper_118(sq_dx) / half_w)) / 2.0) * desc->warp_uv);

                    if ((col > 0) && (col < (desc->cols - 1))) {
                        f32 f_step_x = (f32)(u32)step_x;

                        if (rel_x < half_w) {
                            vtx->x = (s16)(vtx->x - (s32)(f_step_x * warp_pos_x));
                            vtx->s = (s16)(vtx->s - ((s32)(f_step_x * warp_uv_x) << 6));
                        } else if (half_w < rel_x) {
                            vtx->x = (s16)(vtx->x + (s32)(f_step_x * warp_pos_x));
                            vtx->s = (s16)(vtx->s + ((s32)(f_step_x * warp_uv_x) << 6));
                        }
                    }

                    dy = rel_y - half_h;
                    sq_dy = dy * dy;
                    warp_pos_y = (f32)(((1.0 - (__osSdkHelper_118(sq_dy) / half_h)) / 2.0) * desc->warp_pos);
                    warp_uv_y = (f32)(((1.0 - (__osSdkHelper_118(sq_dy) / half_h)) / 2.0) * desc->warp_uv);

                    if ((row > 0) && (row < (desc->rows - 1))) {
                        f32 f_step_y = (f32)(u32)step_y;

                        if (rel_y < half_h) {
                            vtx->y = (s16)(vtx->y + (s32)(f_step_y * warp_pos_y));
                            vtx->t = (s16)(vtx->t - ((s32)(f_step_y * warp_uv_y) << 6));
                        } else if (half_h < rel_y) {
                            vtx->y = (s16)(vtx->y - (s32)(f_step_y * warp_pos_y));
                            vtx->t = (s16)(vtx->t + ((s32)(f_step_y * warp_uv_y) << 6));
                        }
                    }

                    col++;
                    vtx++;
                } while (col < desc->cols);
            }
            row++;
        } while (row < desc->rows);
    }

    return 0;
}

void *UiMenu_Leaf_0011(void *node, void *dl_buf, void *vtx_buf) {
    UiMenuMeshNode *mesh = node;
    UiMenuMeshDesc *desc = mesh->desc;
    u32 *dl = dl_buf;
    UiMenuGridVtx *vtx_base = vtx_buf;
    u16 row = 0;

    if ((desc->rows - 1) > 0) {
        do {
            u32 cols = desc->cols;
            u32 vtx_pair_count = cols * 2U;
            UiMenuGridVtx *row_vtx = &vtx_base[(u32)row * cols];
            void *row_ptr = row_vtx;
            u32 row_addr = 0;
            s32 col = 0;

            memcpy(&row_addr, &row_ptr, sizeof(row_addr));
            dl[0] = ((vtx_pair_count & 0xFFU) << 12) | 0x01000000U | ((vtx_pair_count & 0x7FU) * 2U);
            dl[1] = row_addr;
            dl += 2;

            if ((s32)(cols - 1U) > 0) {
                do {
                    UiMenuGridVtx *cur_vtx = &row_vtx[col];
                    UiMenuGridVtx *next_vtx = &row_vtx[(u32)col + cols + 1U];
                    s32 s_max = (next_vtx->s >> 6) - 1;
                    s32 s_min = cur_vtx->s >> 6;
                    s32 t_max = (next_vtx->t >> 6) - 1;
                    s32 t_min = cur_vtx->t >> 6;
                    u32 line_words = (u32)((((s_max - s_min) * 2) + 9) >> 3) & 0x1FFU;
                    u32 tile_cmd0 = (line_words << 9) | 0xF5100000U;
                    u32 ul_s = ((u32)(s_min * 4) & 0xFFFU) << 12;
                    u32 ul_t = (u32)(t_min * 4) & 0xFFFU;
                    u32 lr_s = ((u32)(s_max * 4) & 0xFFFU) << 12;
                    u32 lr_t = (u32)(t_max * 4) & 0xFFFU;
                    u32 v00 = (u32)col * 2U;
                    u32 v01 = v00 + 2U;
                    u32 v10 = ((u32)col + cols) * 2U;
                    u32 v11 = v10 + 2U;

                    dl[0] = 0xE7000000U;
                    dl[1] = 0U;
                    dl[2] = 0xFD10013FU;
                    dl[3] = desc->texture_addr;
                    dl[4] = tile_cmd0;
                    dl[5] = 0x07080200U;
                    dl[6] = 0xE6000000U;
                    dl[7] = 0U;
                    dl[8] = ul_s | 0xF4000000U | ul_t;
                    dl[9] = lr_s | 0x07000000U | lr_t;
                    dl[10] = 0xE7000000U;
                    dl[11] = 0U;
                    dl[12] = tile_cmd0;
                    dl[13] = 0x00080200U;
                    dl[14] = ul_s | 0xF2000000U | ul_t;
                    dl[15] = lr_s | lr_t;
                    dl += 16;

                    if ((cur_vtx->x < 0) == (cur_vtx->y < 0)) {
                        dl[0] = ((v00 & 0xFFU) << 16) | ((v11 & 0xFFU) << 8) | (v01 & 0xFFU) | 0x06000000U;
                        dl[1] = ((v00 & 0xFFU) << 16) | ((v10 & 0xFFU) << 8) | (v11 & 0xFFU);
                    } else {
                        dl[0] = ((v10 & 0xFFU) << 16) | ((v01 & 0xFFU) << 8) | (v00 & 0xFFU) | 0x06000000U;
                        dl[1] = ((v10 & 0xFFU) << 16) | ((v11 & 0xFFU) << 8) | (v01 & 0xFFU);
                    }
                    dl += 2;

                    col = (col + 1) & 0xFFFF;
                } while (col < (s32)(desc->cols - 1U));
            }
            row = (u16)((row + 1U) & 0xFFFFU);
        } while ((s32)row < (desc->rows - 1));
    }

    return dl;
}

void UiMenu_Leaf_0012(void *node) {
    UiMenuHudNode *menu = node;
    s16 depth = (s16)(menu->state_depth + 1);
    void *raw_table = gStaticData_0436;
    UiMenuStateHandler const *handlers = raw_table;
    s32 slot = depth * 2;
    u8 handler_idx;

    menu->state_depth = depth;
    menu->state_stack[slot] = (u8)(menu->state_stack[slot] + 1U);
    handler_idx = menu->state_stack[slot + 1];
    handlers[handler_idx](node);
    menu->state_depth = (s16)(menu->state_depth - 1);
}

void UiMenu_Leaf_0013(void *node) {
    UiMenuHudNode *menu = node;
    void *raw_hud = CoreObj_Step_0067(node, 0, 0x40, 0xF);
    UiMenuHudState *hud = raw_hud;
    void *raw_slot_a;
    void *raw_slot_b;
    void *raw_slot_c;
    void *raw_panel;
    UiMenuTextSlot *slot_a;
    UiMenuTextSlot *slot_b;
    UiMenuTextSlot *slot_c;
    UiMenuPanelNode *panel;

    menu->active_subweapon = UiMenu_ReadS16Global(&gWorkMem_0444);

    raw_slot_a = CombatCore_Leaf_0020(node);
    slot_a = raw_slot_a;
    hud->counter_a = slot_a;
    slot_a->slot_kind = 2;

    raw_slot_b = CombatCore_Leaf_0020(node);
    slot_b = raw_slot_b;
    hud->counter_b = slot_b;
    slot_b->slot_kind = 3;

    raw_slot_c = CombatCore_Leaf_0020(node);
    slot_c = raw_slot_c;
    hud->counter_c = slot_c;
    slot_c->slot_kind = 4;

    raw_panel = ObjectNode_CreateChild(node, 0x1A8);
    panel = raw_panel;
    hud->panel = panel;
    panel->panel_flags |= 8U;
    panel->pos_x = 113.0f;
    panel->pos_y = 70.0f;
    panel->scale_x = UiMenu_ReadF32Global(&gStaticData_1315);
    panel->scale_y = UiMenu_ReadF32Global(&gStaticData_1316);
    panel->visible = 1;

    CoreObj_Leaf_0039(menu->state_stack, &menu->state_depth);
}

void UiMenu_Math_0014(void *node) {
    UiMenuHudNode *menu = node;
    UiMenuHudState *hud = menu->hud;
    void *raw_colors = gStaticData_0432;
    const u32 *colors = raw_colors;
    UiMenuSprite *sprite;
    UiMenuSprite *bar_bg;
    f32 scale_x;

    UiMenu_Leaf_0021(node);

    menu->hud_root = UiMenu_CreateHudSprite(
        4, NULL, CVL_SEG06_OFF_0015A8 | 0x40000000U, 0xFFFFFFFFU,
        -125.0f, 90.0f, 30.0f, 1.0f, 1.0f, 1.0f, 1
    );

    menu->status_frame = UiMenu_CreateHudSprite(
        4, menu->hud_root, CVL_SEG06_OFF_001830 | 0x40000000U, 0xFFFFFFFFU,
        8.0f, 10.0f, 5.0f, 1.0f, 1.0f, 1.0f, 1
    );

    sprite = UiMenu_CreateHudSprite(
        4, menu->hud_root, CVL_SEG06_OFF_0068E0, 0xFFFFFFFFU,
        0.0f, 0.0f, 5.0f, 1.0f, 1.0f, 1.0f, 0
    );
    menu->count_icon_a = sprite;
    sprite->item_id = hud->count_b_init;

    sprite = UiMenu_CreateHudSprite(
        4, menu->hud_root, CVL_SEG06_OFF_006880, 0xFFFFFFFFU,
        0.0f, 0.0f, 7.0f, 1.0f, 1.0f, 1.0f, 0
    );
    menu->count_icon_b = sprite;
    sprite->item_id = hud->count_a_init;

    menu->hp_frame = UiMenu_CreateHudSprite(
        4, menu->hud_root, CVL_SEG06_OFF_006340, 0xFFFFFFFFU,
        75.0f, 0.0f, 20.0f, 1.0f, 1.0f, 1.0f, 0
    );

    scale_x = (f32)UiMenu_ReadS16Global(&gWorkMem_0438) / UiMenu_ReadF32Global(&gStaticData_1317);
    bar_bg = UiMenu_CreateHudSprite(
        4, menu->hud_root, CVL_SEG06_OFF_006710, colors[0],
        27.0f, 5.0f, 5.0f, scale_x, 1.0f, 1.0f, 0
    );
    menu->hp_bar_bg = bar_bg;

    menu->hp_bar_trail = UiMenu_CreateHudSprite(
        4, menu->hud_root, CVL_SEG06_OFF_006710, gStaticData_0433,
        bar_bg->pos_x + (bar_bg->scale_x * 99.0f), bar_bg->pos_y, 5.0f,
        hud->trail_val / UiMenu_ReadF32Global(&gStaticData_1318), 1.0f, 1.0f, 0
    );

    menu->boss_root = UiMenu_CreateHudSprite(
        4, NULL, CVL_SEG06_OFF_001CA0, 0xA0A0A0F0U,
        75.0f, -100.0f, 10.0f, 1.0f, 1.0f, 1.0f, 0
    );

    bar_bg = UiMenu_CreateHudSprite(
        4, menu->boss_root, CVL_SEG06_OFF_0067C8, gStaticData_0434,
        -51.0f, 2.0f, 5.0f, 1.0f, 1.0f, 1.0f, 0
    );
    menu->boss_bar_bg = bar_bg;

    menu->boss_bar_trail = UiMenu_CreateHudSprite(
        4, menu->boss_root, CVL_SEG06_OFF_0067C8, gStaticData_0433,
        bar_bg->pos_x + (bar_bg->scale_x * 99.0f), bar_bg->pos_y, 5.0f,
        hud->trail_val / UiMenu_ReadF32Global(&gStaticData_1319), 1.0f, 1.0f, 0
    );

    menu->sub_root = UiMenu_CreateHudSprite(
        4, NULL, CVL_SEG06_OFF_006618, 0xFFFFFFFFU,
        40.0f, 100.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0
    );

    menu->sub_icon = UiMenu_CreateHudSprite(
        4, menu->sub_root, CVL_SEG06_OFF_001020 | 0x40000000U, 0xFFFFFFFFU,
        43.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0
    );
    menu->sub_icon->frame_a = 0;

    {
        f32 card_scale = UiMenu_ReadF32Global(&gStaticData_1320);

        sprite = UiMenu_CreateHudSprite(
            4, menu->sub_root, CVL_SEG06_OFF_000BC8 | 0x40000000U, 0xFFFFFFFFU,
            80.0f, -10.0f, 0.0f, card_scale, card_scale, card_scale, 0
        );
        menu->card_icon = sprite;
        sprite->frame_a = gGameState.state_field_287E;
        sprite->frame_b = gGameState.state_field_287E;
    }

    sprite = UiMenu_CreateHudSprite(
        4, menu->card_icon, CVL_SEG06_OFF_006438, 0xFFFFFFFFU,
        0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0
    );
    menu->card_overlay = sprite;
    sprite->frame_a = 0;

    menu->item_root = UiMenu_CreateHudSprite(
        4, NULL, CVL_SEG06_OFF_006530, 0xFFFFFFFFU,
        33.0f, 86.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0
    );

    CombatCore_Math_0023(hud->counter_a, gWorkMem_0440, 0U, 68.0f, 94.0f, 5U, 0U);
    CombatCore_Math_0023(
        hud->counter_b, (u32)(s32)UiMenu_ReadS8Global(&gWorkMem_0442), 0U, 120.0f, 79.0f, 2U, 0U
    );
    CombatCore_Math_0023(
        hud->counter_c, (u32)(UiMenu_ReadS16Global(&gWorkMem_0489) + 1), 0U, 124.0f, 103.0f, 1U, 0U
    );

    hud->cached_subweapon = UiMenu_ReadS16Global(&gWorkMem_0439);
    if (hud->cached_subweapon == 0) {
        CombatCore_Leaf_0032(hud->counter_c, 0);
    }

    *hud->panel->display_flags &= 0x7FFFU;
    menu->sub_state_id = 0xBU;
    UiMenu_Math_0023(node, 1);
    UiMenu_Leaf_0022(node, 1);
    CoreObj_Leaf_0039(menu->state_stack, &menu->state_depth);
}

void UiMenu_Step_0015(void *node) {
    UiMenuHudNode *menu = node;
    UiMenuHudState *hud = menu->hud;
    u32 lock_flag = (u32)gGameState.state_field_2BD0 & 1U;
    s32 stage_match = (gGameState.state_field_2BB8 == gGameState.stage_overlay_index);
    UiMenuSprite *hud_root;
    u8 hud_flags;

    if (((lock_flag != 0U) || !stage_match) && ((hud->flags & 0x40U) == 0U)) {
        hud_flags = (u8)(hud->flags | 0x40U);
        hud->flags = hud_flags;
        hud->paused_hidden = 1U;
    } else {
        hud_flags = hud->flags;
        if ((lock_flag == 0U) && stage_match && (hud->paused_hidden != 0U)) {
            hud_flags = (u8)(hud_flags & 0xBFU);
            hud->flags = hud_flags;
            hud->paused_hidden = 0U;
        }
    }

    hud_root = menu->hud_root;
    if (((hud_flags & 0x40U) != 0U) && (hud_root->active_flag >= 0)) {
        void *hide_cb = UiMenu_CallbackPtr(CoreObj_Leaf_0136);

        CoreObj_Leaf_0115(hud_root, hide_cb, 0, 0);
        CoreObj_Leaf_0115(menu->sub_root, hide_cb, 0, 0);
        CoreObj_Leaf_0115(menu->item_root, hide_cb, 0, 0);
        CombatCore_Leaf_0032(hud->counter_a, 0);
        CombatCore_Leaf_0032(hud->counter_b, 0);
        CombatCore_Leaf_0032(hud->counter_c, 0);
        *hud->panel->display_flags |= 0x8000U;
        hud_flags = hud->flags;
    } else if (((hud_flags & 0x40U) == 0U) && (hud_root->active_flag < 0)) {
        void *show_cb = UiMenu_CallbackPtr(CoreObj_Leaf_0138);

        CoreObj_Leaf_0115(hud_root, show_cb, 0, 0);
        CoreObj_Leaf_0115(menu->sub_root, show_cb, 0, 0);
        CoreObj_Leaf_0115(menu->item_root, show_cb, 0, 0);
        CombatCore_Leaf_0032(hud->counter_a, 1);
        CombatCore_Leaf_0032(hud->counter_b, 1);
        if (UiMenu_ReadS16Global(&gWorkMem_0439) != 0) {
            CombatCore_Leaf_0032(hud->counter_c, 1);
        }
        *hud->panel->display_flags &= 0x7FFFU;
        hud_flags = hud->flags;
    }

    if (hud_flags & 0x08U) {
        s16 subweapon;

        CombatCore_Step_0026(hud->counter_a, gGameState.state_field_2880);
        CombatCore_Step_0026(hud->counter_b, UiMenu_ReadS8Global(&gWorkMem_0442));
        CombatCore_Step_0026(hud->counter_c, UiMenu_ReadS16Global(&gWorkMem_0489) + 1);

        subweapon = UiMenu_ReadS16Global(&gWorkMem_0439);
        if (subweapon != 0) {
            if (hud->cached_subweapon != subweapon) {
                CombatCore_Leaf_0032(hud->counter_c, 1);
                hud->cached_subweapon = UiMenu_ReadS16Global(&gWorkMem_0439);
            }
        } else {
            CombatCore_Leaf_0032(hud->counter_c, 0);
            hud->cached_subweapon = UiMenu_ReadS16Global(&gWorkMem_0439);
        }
        hud->flags = (u8)(hud->flags & 0xF7U);
    }

    UiMenu_Math_0023(node, 0);
    UiMenu_Leaf_0022(node, 0);
    UiMenu_Step_0020(node);
    UiMenu_Leaf_0017(node);
    UiMenu_Leaf_0018(node);

    if (hud->flags & 0x04U) {
        UiMenu_Leaf_0019(node);
    } else if (menu->boss_root->active_flag >= 0) {
        CoreObj_Leaf_0115(menu->boss_root, UiMenu_CallbackPtr(CoreObj_Leaf_0136), 0, 0);
    }

    if (hud->flags & 0x80U) {
        CombatCore_Leaf_0028(hud->counter_a);
        CombatCore_Leaf_0028(hud->counter_b);
        CombatCore_Leaf_0028(hud->counter_c);
        CoreObj_Leaf_0039(menu->state_stack, &menu->state_depth);
    }
}

s32 UiMenu_Leaf_0016(void *node) {
    UiMenuHudNode *menu = node;
    u8 *close_flags = menu->hud->panel->close_flags;

    *close_flags |= 1U;
    menu->callback(node);
    return 0;
}

s32 UiMenu_Leaf_0017(void *node) {
    UiMenuHudNode *menu = node;
    UiMenuHudState *hud = menu->hud;
    UiMenuSprite *bar_bg = menu->hp_bar_bg;
    UiMenuSprite *bar_trail = menu->hp_bar_trail;
    UiMenuSprite *sub_icon;
    void *raw_flag_430 = &gStaticData_0430;
    u8 *flag_430 = raw_flag_430;
    void *raw_flag_431 = &gStaticData_0431;
    u8 *flag_431 = raw_flag_431;
    void *raw_colors = gStaticData_0432;
    const u32 *colors = raw_colors;
    f32 max_hp;
    s16 cur_hp;
    s32 status_flags;
    s32 has_flag;

    if (!(gGameState.state_field_28C4 & 0x08000000) || (hud->flags & 1U)) {
        gGameState.state_field_28C4 &= (s32)0xFFEFFFFFU;
    }

    if (hud->damage_pending != 0) {
        f32 max_hp_div = UiMenu_ReadF32Global(&gStaticData_1321);
        f64 scale_factor = UiMenu_ReadF64Global(&gStaticData_1322);

        if (hud->damage_pending >= gGameState.state_field_287A) {
            hud->trail_val += (f32)gGameState.state_field_287A;
            gGameState.state_field_287A = 0;
            gGameState.state_field_28C4 |= (s32)0x80000000U;
        } else {
            hud->trail_val += (f32)hud->damage_pending;
            gGameState.state_field_287A = (s16)(gGameState.state_field_287A - hud->damage_pending);
        }
        bar_bg->scale_x = (f32)(((f64)((f32)gGameState.state_field_287A / max_hp_div)) * scale_factor);
        hud->damage_pending = 0;
        *flag_430 = 0U;
    }

    max_hp = UiMenu_ReadF32Global(&gStaticData_1323);
    if (hud->trail_val != 0.0f) {
        void *raw_gs_08 = &gGameState.state_field_0008;
        const f32 *gs_rate = raw_gs_08;
        f64 trail = (f64)hud->trail_val;
        f64 scale_factor = UiMenu_ReadF64Global(&gStaticData_1324);

        hud->trail_val = (f32)(trail - (trail / ((f64)(*gs_rate) * 0.5)));
        if ((f64)hud->trail_val < 0.0) {
            hud->trail_val = 0.0f;
        }
        bar_trail->pos_x = bar_bg->pos_x + (bar_bg->scale_x * 99.0f);
        bar_trail->scale_x = (f32)(((f64)(hud->trail_val / max_hp)) * scale_factor);
    }

    if (hud->heal_pending != 0) {
        f32 remaining = max_hp - ((f32)gGameState.state_field_287A + hud->heal_val);

        if (remaining < (f32)hud->heal_pending) {
            hud->heal_val += remaining;
        } else {
            hud->heal_val += (f32)hud->heal_pending;
        }
        hud->heal_pending = 0;
        if (hud->full_heal_flag != 0) {
            hud->heal_val = UiMenu_ReadF32Global(&gStaticData_1325);
        }
        *flag_430 = 0U;
    }

    if (hud->heal_val != 0.0f) {
        gGameState.state_field_287A = (s16)(gGameState.state_field_287A + 0x64);
        hud->heal_val -= 100.0f;
        if (gGameState.state_field_287A >= 0x2710) {
            gGameState.state_field_287A = 0x2710;
            hud->heal_pending = 0;
            hud->heal_val = 0.0f;
            bar_trail->scale_x = 0.0f;
            hud->full_heal_flag = 0;
            *flag_430 = 1U;
        }
        if (hud->heal_val == 0.0f) {
            if (*flag_431 == 0U) {
                if (gGameState.char_overlay_index == 1) {
                    Archive_Step_0184(0x259);
                    max_hp = UiMenu_ReadF32Global(&gStaticData_1326);
                } else {
                    Archive_Step_0184(0x258);
                    max_hp = UiMenu_ReadF32Global(&gStaticData_1327);
                }
            }
            *flag_431 = 0U;
        }
        cur_hp = gGameState.state_field_287A;
    } else {
        cur_hp = gGameState.state_field_287A;
        if (cur_hp >= 0x2710) {
            *flag_430 = 1U;
        }
    }

    bar_bg->scale_x = (f32)(((f64)((f32)cur_hp / max_hp)) * UiMenu_ReadF64Global(&gStaticData_1328));
    if ((f64)bar_bg->scale_x <= UiMenu_ReadF64Global(&gStaticData_1329)) {
        gGameState.state_field_28C4 |= 0x10000000;
    } else {
        gGameState.state_field_28C4 &= (s32)0xEFFFFFFFU;
    }

    if (gGameState.state_field_28C4 & 0x10000000) {
        bar_bg->color = colors[1];
    } else {
        bar_bg->color = colors[0];
    }

    sub_icon = menu->sub_icon;
    sub_icon->frame_b = 0;
    sub_icon->frame_a = 0;
    if (gGameState.state_field_28C4 & 0x08000000) {
        sub_icon->frame_b = 2;
        sub_icon->frame_a = 2;
        sub_icon->color = colors[2];
    } else {
        menu->active_subweapon = gGameState.state_field_28C8;
    }

    status_flags = gGameState.state_field_28C4;
    has_flag = status_flags & 0x04000000;
    if (has_flag != 0) {
        sub_icon->frame_b = 1;
        sub_icon->frame_a = 1;
        sub_icon->color = colors[3];
        status_flags = (s32)gWorkMem_0443;
        has_flag = status_flags & 0x04000000;
    }
    if (has_flag != 0) {
        if (status_flags & 0x08000000) {
            sub_icon->frame_b = 4;
            sub_icon->frame_a = 4;
        } else {
            sub_icon->frame_b = 3;
            sub_icon->frame_a = 3;
        }
        menu->hp_bar_bg->color = colors[4];
    }

    return 0;
}

s32 UiMenu_Leaf_0018(void *node) {
    UiMenuHudNode *menu = node;
    UiMenuSprite *card = menu->card_icon;
    s16 subweapon = UiMenu_ReadS16Global(&gWorkMem_0439);

    if (subweapon != 0) {
        s16 frame = (s16)(subweapon - 1);

        card->frame_a = frame;
        card->frame_b = frame;
    } else {
        card->frame_a = 4;
        card->frame_b = 4;
    }

    return 0;
}
