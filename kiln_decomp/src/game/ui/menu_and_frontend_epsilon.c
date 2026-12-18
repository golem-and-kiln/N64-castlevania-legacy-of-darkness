/* UI menu ripple distortion effects, item catalog queries, inventory updates, and HUD state helpers. */

#include "game_api.h"
#include "ui/menu_and_frontend_epsilon.h"

s32 UiMenu_Leaf_0040(void *mesh_ptr, void *effect_ptr) {
    UiDistortMesh *mesh = mesh_ptr;
    UiWaveEffect *effect = effect_ptr;
    void *buf_idx_raw = &gWorkMem_0400;
    s16 *buf_idx_ptr = buf_idx_raw;
    void *eps_raw = &gStaticData_1338;
    f32 *eps_ptr = eps_raw;
    f32 amp_x = effect->amp_x;
    f32 amp_y = effect->amp_y;
    s16 angle = (s16)(effect->angle + effect->angle_step);
    u16 *indices = effect->vertex_indices;
    UiDistortVertex *dst_verts = mesh->frame_buffers[*buf_idx_ptr + 1];
    u16 vert_idx = *indices;

    effect->angle = angle;
    if (vert_idx != 0x8000) {
        s16 phase_scale = effect->phase_scale;
        f32 center_x = effect->center_x;
        f32 center_y = effect->center_y;
        UiDistortVertex *src_verts = mesh->src_verts;

        do {
            UiDistortVertex *src = &src_verts[vert_idx];
            UiDistortVertex *dst = &dst_verts[vert_idx];
            f32 dx = (f32)src->x - center_x;
            f32 dy = (f32)src->y - center_y;
            f32 dist = __osSdkHelper_118((dx * dx) + (dy * dy));
            f32 norm_dist;
            s16 theta;
            f32 sin_val;
            f32 cos_val;
            f32 scale;

            if (dist == 0.0f) {
                dist = *eps_ptr;
            }
            norm_dist = (f32)((f64)dist / 100.0);
            theta = (s16)(angle + (s32)((f32)phase_scale * norm_dist));
            sin_val = (f32)sins((u16)theta) / 32768.0f;
            cos_val = (f32)sins((u16)(theta + 0x4000)) / 32768.0f;
            scale = (f32)((f64)norm_dist + 1.0);
            dst->x = (s16)((f32)src->x + ((dx / dist) * (scale * amp_x) * cos_val));
            dst->y = (s16)((f32)src->y + ((dy / dist) * (scale * amp_y) * sin_val));
            if ((effect->flags & 0x10) != 0) {
                f32 abs_cos = (cos_val < 0.0f) ? -cos_val : cos_val;

                dst->alpha = (u8)((u32)(abs_cos * 127.0f) + 0x7F);
            }
            indices++;
            vert_idx = *indices;
        } while (vert_idx != 0x8000);
    }
    return 0;
}

void UiMenu_Leaf_0041(void *effect_ptr) {
    UiWaveEffect *effect = effect_ptr;
    u16 mode = effect->mode & 0xFF;
    s16 ang_s;
    u16 ang;

    switch (mode) {
    case UI_WAVE_MODE_0:
        effect->phase_acc += 0x100;
        ang = (u16)effect->phase_acc;
        effect->amp_x = (f32)((f64)((f32)sins(ang) / 32768.0f) * 2.0);
        effect->flags = 1;
        effect->center_x = 0.0f;
        effect->center_y = 0.0f;
        effect->amp_y = (f32)((f64)((f32)sins(ang) / 32768.0f) * 2.0);
        break;
    case UI_WAVE_MODE_1:
        effect->phase_acc += 0x100;
        ang = (u16)effect->phase_acc;
        effect->amp_x = (f32)((f64)((f32)sins(ang) / 32768.0f) * 2.0);
        effect->amp_y = (f32)((f64)((f32)coss(ang) / 32768.0f) * 2.0);
        effect->center_x = ((f32)sins(ang) / 32768.0f) * 100.0f;
        effect->flags = 1;
        effect->center_y = ((f32)coss(ang) / 32768.0f) * 100.0f;
        break;
    case UI_WAVE_MODE_2:
        effect->phase_acc += 0x80;
        ang = (u16)effect->phase_acc;
        effect->amp_x = 2.0f;
        effect->amp_y = 2.0f;
        effect->center_x = ((f32)sins(ang) / 32768.0f) * 50.0f;
        effect->flags = 1;
        effect->center_y = ((f32)coss(ang) / 32768.0f) * 50.0f;
        break;
    case UI_WAVE_MODE_3:
        effect->phase_acc += 0x300;
        ang_s = effect->phase_acc;
        ang = (u16)ang_s;
        effect->amp_x = (f32)((f64)((f32)sins(ang) / 32768.0f) * 15.0);
        effect->amp_y = (f32)((f64)((f32)sins((u16)(ang_s + 0x1800)) / 32768.0f) * 15.0);
        effect->center_x = ((f32)sins(ang) / 32768.0f) * 120.0f;
        effect->flags = 1;
        effect->center_y = ((f32)coss(ang) / 32768.0f) * 120.0f;
        break;
    case UI_WAVE_MODE_4:
        effect->phase_acc += 0x100;
        ang = (u16)effect->phase_acc;
        effect->amp_x = (f32)((f64)((f32)sins(ang) / 32768.0f) * 2.5);
        effect->flags = 0x11;
        effect->center_x = 0.0f;
        effect->center_y = 0.0f;
        effect->amp_y = (f32)((f64)((f32)coss(ang) / 32768.0f) * 2.5);
        break;
    case UI_WAVE_MODE_5:
        effect->phase_acc += 0x100;
        ang = (u16)effect->phase_acc;
        effect->amp_x = 1.0f;
        effect->amp_y = 1.0f;
        effect->center_x = ((f32)sins(ang) / 32768.0f) * 50.0f;
        effect->flags = 0x11;
        effect->center_y = ((f32)coss(ang) / 32768.0f) * 50.0f;
        break;
    case UI_WAVE_MODE_6:
        effect->phase_acc += 0x100;
        ang = (u16)effect->phase_acc;
        effect->amp_x = (f32)((f64)((f32)sins(ang) / 32768.0f) * 1.5);
        effect->amp_y = (f32)((f64)((f32)coss(ang) / 32768.0f) * 1.5);
        effect->center_x = ((f32)sins(ang) / 32768.0f) * 100.0f;
        effect->flags = 0x11;
        effect->center_y = ((f32)coss(ang) / 32768.0f) * 100.0f;
        break;
    case UI_WAVE_MODE_7:
        effect->phase_acc += 0x100;
        ang = (u16)effect->phase_acc;
        effect->amp_x = (f32)((f64)((f32)sins(ang) / 32768.0f) * 3.0);
        effect->amp_y = (f32)((f64)((f32)coss(ang) / 32768.0f) * 3.0);
        effect->center_x = ((f32)sins(ang) / 32768.0f) * 100.0f;
        effect->flags = 0x11;
        effect->center_y = ((f32)coss(ang) / 32768.0f) * 100.0f;
        break;
    default:
        break;
    }
}

void UiMenu_Leaf_0042(void *config_ptr, void *node_ptr) {
    UiWaveEffect *config = config_ptr;
    UiMenuIconNode *node = node_ptr;
    void *raw_pos = &gStaticData_0439;
    const UiVec2fEntry *pos_table = raw_pos;
    void *raw_scale = &gStaticData_0440;
    const UiVec2fEntry *scale_table = raw_scale;
    void *raw_pal = &gStaticData_0441;
    const s16 *pal_table = raw_pal;
    void *raw_bias = &gStaticData_1339;
    const f64 *bias = raw_bias;
    u16 mode = config->mode;
    const UiVec2fEntry *scale_entry = &scale_table[(mode >> 13) & 3];
    const UiVec2fEntry *pos_entry = &pos_table[(mode >> 8) & 7];

    node->scale_x = (f32)((f64)scale_entry->x + *bias);
    node->pos_x = (f32)((f64)pos_entry->x - 0.5);
    node->scale_y = (f32)((f64)scale_entry->y + *bias);
    node->palette_id = pal_table[(mode >> 11) & 3];
    node->pos_y = (f32)((f64)pos_entry->y + 0.5);
}

void * UiMenu_Leaf_0043(void *parent, s32 owner_param, s32 unused) {
    UiEffectNode *node = CoreObj_Step_0054(parent, 0x218D);

    (void)unused;
    node->flags = 0;
    node->mode = 1;
    node->scale_x = 1.0f;
    node->scale_y = 1.0f;
    node->scale_z = 1.0f;
    node->color_r = 0.0f;
    node->color_g = 0.0f;
    node->intensity = 20.0f;
    if (owner_param != 0) {
        node->owner_param = owner_param;
    } else {
        node->owner_param = 0;
    }
    return node;
}

void UiMenu_Leaf_0044(void *node_ptr, f32 red, f32 green, f32 blue) {
    UiEffectNode *node = node_ptr;

    node->color_r = red;
    node->color_g = green;
    node->color_b = blue;
}

void UiMenu_Leaf_0045(void *node_ptr, f32 intensity, s32 mode) {
    UiEffectNode *node = node_ptr;

    node->mode = mode;
    node->intensity = intensity;
}

void UiMenu_Leaf_0046(void *node_ptr, f32 scale_x, f32 scale_y, f32 scale_z) {
    UiEffectNode *node = node_ptr;

    node->scale_x = scale_x;
    node->scale_y = scale_y;
    node->scale_z = scale_z;
}

s32 UiMenu_Leaf_0047(void *node_ptr) {
    UiEffectNode *node = node_ptr;

    return node->param_24;
}

void UiMenu_Leaf_0048(void *node_ptr, s32 low_flags) {
    UiEffectNode *node = node_ptr;

    node->flags |= (low_flags & 0xF);
}

void UiMenu_Leaf_0049(void *node_ptr, s32 mask, s32 enable) {
    UiEffectNode *node = node_ptr;

    if (enable != 0) {
        node->flags |= mask;
    } else {
        node->flags &= ~mask;
    }
}

s32 UiMenu_Leaf_0050(void *node_ptr, s32 mask) {
    UiEffectNode *node = node_ptr;

    return node->flags & mask;
}

void * UiMenu_Leaf_0051(s32 item_id) {
    void *raw = &gStaticData_1679;
    UiItemCatalogEntry *table = raw;
    s32 idx = 0;

    if (item_id != table[0].item_id) {
        while (idx < 0x31) {
            idx++;
            if (item_id == table[idx].item_id) {
                return &table[idx];
            }
        }
        return NULL;
    }
    return &table[idx];
}

void * UiMenu_Leaf_0052(void *cursor_ptr) {
    void *raw = &gStaticData_1679;
    UiItemCatalogEntry *table = raw;
    s32 *cursor = cursor_ptr;
    s32 idx = *cursor;
    u8 item_id = table[idx].item_id;

    if ((item_id < 0xC) || (item_id >= 0x11)) {
        while (idx < 0x31) {
            idx++;
            *cursor = idx;
            item_id = table[idx].item_id;
            if ((item_id >= 0xC) && (item_id < 0x11)) {
                return &table[idx];
            }
        }
        return NULL;
    }
    return &table[idx];
}

void * UiMenu_Leaf_0053(void *cursor_ptr) {
    void *raw = &gStaticData_1679;
    UiItemCatalogEntry *table = raw;
    s32 *cursor = cursor_ptr;
    s32 idx = *cursor;
    u8 item_id = table[idx].item_id;

    if ((item_id < 7) || (item_id >= 0xD)) {
        while (idx < 0x31) {
            idx++;
            *cursor = idx;
            item_id = table[idx].item_id;
            if ((item_id >= 7) && (item_id < 0xD)) {
                return &table[idx];
            }
        }
        return NULL;
    }
    return &table[idx];
}

void * UiMenu_Leaf_0054(void *cursor_ptr) {
    void *raw = &gStaticData_1679;
    UiItemCatalogEntry *table = raw;
    s32 *cursor = cursor_ptr;
    s32 idx = *cursor;
    u8 item_id = table[idx].item_id;

    if ((item_id < 0x11) || (item_id >= 0x2E)) {
        while (idx < 0x31) {
            idx++;
            *cursor = idx;
            item_id = table[idx].item_id;
            if ((item_id >= 0x11) && (item_id < 0x2E)) {
                return &table[idx];
            }
        }
        return NULL;
    }
    return &table[idx];
}

void * UiMenu_Leaf_0055(void *cursor_ptr) {
    void *raw = &gStaticData_1679;
    UiItemCatalogEntry *table = raw;
    s32 *cursor = cursor_ptr;

    while (*cursor < 0x32) {
        s32 idx = *cursor;
        u8 item_id = table[idx].item_id;

        if ((item_id >= 4) && (item_id < 7)) {
            return &table[idx];
        }
        if ((item_id >= 7) && (item_id < 0xD)) {
            return &table[idx];
        }
        *cursor = idx + 1;
    }
    return NULL;
}

void * UiMenu_Leaf_0056(void *cursor_ptr) {
    void *raw = &gStaticData_1679;
    UiItemCatalogEntry *table = raw;
    s32 *cursor = cursor_ptr;
    s32 idx = *cursor;

    if ((table[idx].flags & 0x40) == 0) {
        while (idx < 0x31) {
            idx++;
            *cursor = idx;
            if ((table[idx].flags & 0x40) != 0) {
                return &table[idx];
            }
        }
        return NULL;
    }
    return &table[idx];
}

s8 UiMenu_Leaf_0057(s32 item_id, s32 delta) {
    void *inv_raw = &gWorkMem_0441;
    s8 *inventory = inv_raw;
    s32 max_val = 0;

    if ((item_id > 0) && (item_id < 7)) {
        s32 heal_amount = 0;
        s32 next_hp;
        UiHudController *hud_ctrl;
        UiHudState *hud;

        if (item_id == 1) {
            return (s8)delta;
        }
        if (item_id == 4) {
            gGameState.state_field_2887 = 1;
            return (s8)delta;
        }
        if (item_id == 5) {
            gGameState.state_field_2888 = 1;
            return (s8)delta;
        }
        if (item_id == 6) {
            gGameState.state_field_2889 = 1;
            return (s8)delta;
        }
        if (item_id == 2) {
            heal_amount = 5;
        } else if (item_id == 3) {
            heal_amount = 10;
        }
        next_hp = gGameState.state_field_2885 + heal_amount;
        if (next_hp < 0x64) {
            gGameState.state_field_2885 = (s8)next_hp;
        } else {
            gGameState.state_field_2885 = 0x63;
        }
        hud_ctrl = CoreObj_Step_0056(0x187);
        hud = (hud_ctrl != NULL) ? hud_ctrl->hud_state : NULL;
        hud->flags |= 8;
        return (s8)delta;
    }

    if ((item_id >= 7) && (item_id < 0xD)) {
        if (item_id == 0xC) {
            s16 jewel_count = gGameState.state_field_2B62;

            if (jewel_count < 2) {
                WorldCol_Leaf_0108(gGameState.state_field_2960, (u8)((jewel_count + 1) & 0xFF));
                Archive_Step_0184(0x1C3);
                Archive_Step_0184(0x382);
            }
            gGameState.state_field_2B62 = jewel_count + 1;
            return (s8)delta;
        }
        max_val = 0xA;
    } else if ((item_id >= 0xD) && (item_id < 0x11)) {
        s32 subweapon_id = item_id - 0xC;
        void *ctrl_raw = gGameState.state_field_294C;
        UiHudController *sub_ctrl = ctrl_raw;

        if (subweapon_id == gGameState.state_field_287E) {
            if (gGameState.state_field_2B66 < 2) {
                gGameState.state_field_2B66++;
            }
        } else {
            gGameState.state_field_2B66 = 0;
        }
        Archive_Step_0184(0x1F5);
        gGameState.state_field_287E = (s16)subweapon_id;
        sub_ctrl->sub_state->flags |= 8;
        return (s8)delta;
    } else if ((item_id >= 0x11) && (item_id < 0x2E)) {
        if (item_id == 0x13) {
            if (gGameState.state_field_2895 != 0) {
                return 0;
            }
            if (gGameState.state_field_2896 != 0) {
                return -1;
            }
            gGameState.state_field_2896 = 1;
            return (s8)delta;
        }
        if (item_id == 0x12) {
            if (gGameState.state_field_2896 != 0) {
                return 0;
            }
            if (gGameState.state_field_2895 != 0) {
                return -1;
            }
            gGameState.state_field_2895 = 1;
            return (s8)delta;
        }
        max_val = ((item_id == 0x14) || (item_id == 0x15)) ? 0xA : 1;
    } else if ((item_id >= 0x2E) && (item_id < 0x31)) {
        UiHudController *hud_ctrl;
        UiHudState *hud;

        switch (item_id) {
        case UI_BONUS_ITEM_46:
            gGameState.state_field_2880 += 0x1F4;
            break;
        case UI_BONUS_ITEM_47:
            gGameState.state_field_2880 += 0x12C;
            break;
        case UI_BONUS_ITEM_48:
            gGameState.state_field_2880 += 0x64;
            break;
        default:
            break;
        }
        if (gGameState.state_field_2880 > 0x1869F) {
            gWorkMem_0440 = 0x1869F;
        }
        hud_ctrl = CoreObj_Step_0056(0x187);
        hud = (hud_ctrl != NULL) ? hud_ctrl->hud_state : NULL;
        hud->flags |= 8;
        return (s8)delta;
    }

    {
        s32 next_count = inventory[item_id] + delta;

        if (max_val >= next_count) {
            inventory[item_id] = (s8)next_count;
            return (s8)delta;
        }
        inventory[item_id] = (s8)max_val;
        return (s8)((max_val - inventory[item_id]) - delta);
    }
}

s32 UiMenu_Leaf_0058(s32 item_id, s32 amount) {
    void *inv_raw = &gWorkMem_0441;
    s8 *inventory = inv_raw;
    s32 remaining = inventory[item_id] - amount;

    if (remaining >= 0) {
        inventory[item_id] = (s8)remaining;
        if (item_id == 2) {
            UiHudController *hud_ctrl = CoreObj_Step_0056(0x187);
            UiHudState *hud = (hud_ctrl != NULL) ? hud_ctrl->hud_state : NULL;

            hud->flags |= 8;
        }
        return (s8)amount;
    }
    return (s8)remaining;
}

s8 UiMenu_Leaf_0059(s32 item_id) {
    void *inv_raw = &gWorkMem_0441;
    s8 *inventory = inv_raw;

    return inventory[item_id];
}

s8 UiMenu_Leaf_0060(s32 item_id) {
    void *inv_raw = &gWorkMem_0441;
    s8 *inventory = inv_raw;
    s32 max_val = 0;

    if ((item_id > 0) && (item_id < 7)) {
        max_val = 0x63;
    } else if ((item_id >= 7) && (item_id < 0xD)) {
        max_val = 0xA;
    } else if ((item_id >= 0xD) && (item_id < 0x11)) {
        return 1;
    } else if ((item_id >= 0x11) && (item_id < 0x2E)) {
        max_val = ((item_id == 0x14) || (item_id == 0x15)) ? 0xA : 1;
    } else if ((item_id >= 0x2E) && (item_id < 0x31)) {
        max_val = 0x1869F;
    }
    return (s8)(max_val - inventory[item_id]);
}

void * UiMenu_Math_0061(s32 item_id, void *parent) {
    UiItemCatalogEntry *entry = UiMenu_Leaf_0051(item_id);
    UiMenuIconNode *node;

    if (entry == NULL) {
        return NULL;
    }
    node = CoreObj_Math_0131(0x210, parent);
    node->model_data = gWorkMem_0474;
    if (entry->tex_page == 0xFF) {
        node->tex_page = 0;
        node->tex_sub_id = 0;
        node->attr_flags = entry->asset_id;
    } else {
        node->attr_flags = entry->asset_id | 0x40000000;
        node->tex_page = entry->tex_page;
        node->tex_sub_id = entry->tex_sub_id;
    }
    node->slot.word = -1;
    node->flags |= 0x800;
    node->pos_x = 0.0f;
    node->pos_y = 0.0f;
    node->pos_z = 0.0f;
    node->slot.bytes.kind = entry->kind;
    node->scale_x = entry->scale;
    node->scale_z = 1.0f;
    node->scale_y = entry->scale;
    return node;
}

void UiMenu_Math_0062(u8 mode, s32 param, s16 duration) {
    UiHudController *hud_ctrl = CoreObj_Step_0056(0x187);
    UiHudState *hud = hud_ctrl->hud_state;

    hud->flags |= 4;
    hud_ctrl->active = 1;
    hud->mode = mode;
    hud->step_count = 0;
    hud->cur_duration = duration;
    hud->init_duration = duration;
    hud->progress = 0.0f;
    hud->param = param;
}

void * UiMenu_Step_0063(void) {
    UiHudController *hud_ctrl = CoreObj_Step_0056(0x187);
    UiHudState *hud = hud_ctrl->hud_state;

    hud->param = 0;
    return NULL;
}

void * UiMenu_Step_0064(s16 delta, s32 flag_mask) {
    UiHudController *hud_ctrl = CoreObj_Step_0056(0x187);
    UiHudState *hud = hud_ctrl->hud_state;

    hud->counter_02 += delta;
    gGameState.state_field_28C4 |= flag_mask;
    return NULL;
}

void * UiMenu_Math_0065(void) {
    UiHudController *hud_ctrl = CoreObj_Step_0056(0x187);
    UiHudState *hud = hud_ctrl->hud_state;

    gGameState.state_field_28C4 = 0;
    gGameState.state_field_287A = 0x2710;
    hud->counter_02 = 0;
    hud->float_04 = 0.0f;
    return NULL;
}
