/* Hierarchical UI sprite node pool allocation, lifecycle traversal, and figure setup helpers. */

#include "game_api.h"
#include "ui/sprite_and_hud_epsilon.h"

void UiSprite_Step_0099(void *node_ptr) {
    SpriteAndHudUiSpriteNode *node = node_ptr;

    while (node != NULL) {
        s32 traverse_children = 0;

        if (node->flags & 0x40000000U) {
            if (UiSprite_Leaf_0108(node) == NULL) {
                SpriteAndHudUiSpriteNode *next = node->next_sibling;

                UiSprite_Step_0110(node);
                node = next;
                continue;
            }
            traverse_children = 1;
        } else if (UiSprite_Step_0101(node) == NULL) {
            UiSprite_Step_0104(node);
        } else {
            traverse_children = 1;
        }

        if (traverse_children) {
            SpriteAndHudUiSpriteNode *child = node->first_child;

            while (child != NULL) {
                if (child->next_sibling != NULL) {
                    UiSprite_Step_0099(child->next_sibling);
                }
                if (child->flags & 0x40000000U) {
                    if (UiSprite_Leaf_0108(child) == NULL) {
                        UiSprite_Step_0110(child);
                    }
                } else if (UiSprite_Step_0101(child) == NULL) {
                    UiSprite_Step_0104(child);
                }
                child = child->first_child;
            }
        }

        node = node->next_sibling;
    }
}

void UiSprite_Leaf_0100(void *obj_ptr) {
    CvlObjectNode *obj = obj_ptr;

    gPoolObjectCountPtr = NULL;
    gWorkMem_0202 = NULL;
    gPoolObjectBasePtr = NULL;
    obj->callback(obj);
}

void *UiSprite_Step_0101(void *node_ptr) {
    SpriteAndHudUiSpriteNode *node = node_ptr;
    u32 flags;
    CvlObjectNode *owner;

    if (PoolObject_ValidateActive(node) == 0) {
        return NULL;
    }

    flags = node->flags;
    if ((flags & 2U) && (node->active_flag == 0)) {
        node->figure = NULL;
        return NULL;
    }

    owner = node->owner_obj;
    if ((owner != NULL) && (owner->flags & 0x8000U)) {
        return NULL;
    }

    node->frame_counter++;
    if (flags & 0x20000000U) {
        if (node->extra_obj != NULL) {
            UiSprite_Math_0132(node);
        }
        if (node->attr_flags & 0x01000000U) {
            UiSprite_Step_0130(node);
        }
        if (node->attr_flags & 0x20U) {
            UiSprite_Leaf_0133(node);
        }
        UiSprite_Leaf_0129(node);
    }

    if (!(node->attr_flags & 4U)) {
        if (node->step_cb != NULL) {
            node->step_cb(node);
        }
    }

    if (UiSprite_Math_0135(node) != 0) {
        return NULL;
    }
    return node;
}

void *UiSprite_Step_0102(s32 active_flag, s16 sprite_id, void *param_data, s32 node_flags, s32 attr_flags, void *parent_ptr, s32 init_param) {
    SpriteAndHudUiSpriteNode *node = UiSprite_Leaf_0107();
    UiSpriteFigure *fig;

    if (node == NULL) {
        return NULL;
    }
    if ((parent_ptr != NULL) && (PoolObject_ValidateActive(parent_ptr) == 0)) {
        return NULL;
    }

    fig = UiSprite_Step_0127(active_flag, attr_flags);
    node->figure = fig;
    if (fig == NULL) {
        return NULL;
    }

    node->flags |= (u32)node_flags;
    if (active_flag != 0) {
        node->flags |= 2U;
    } else {
        node->flags |= 4U;
    }

    node->attr_flags = (u32)attr_flags;
    if (node->flags & 0x10000000U) {
        node->attr_flags = (u32)attr_flags & ~0x10U;
    }

    SpriteEntity_InitFromTables(node->figure, sprite_id, (s32)node->attr_flags);
    UiSprite_Math_0126(node, param_data);

    if (init_param != 0) {
        void *init_ptr = NULL;

        memcpy(&init_ptr, &init_param, sizeof(init_param));
        UiSprite_Step_0152(node, init_ptr);
    }

    if (sprite_id == 2) {
        void *vec_raw = gStaticData_0309;
        const Vec3f *src_vec = vec_raw;
        Vec3f scale_vec = *src_vec;
        UiSpriteFigure *fig_entry = node->figure;

        fig_entry->seg_offset = CVL_SEG06_OFF_008A58;
        fig_entry->draw_flags = 0;
        fig_entry->work_mem = gWorkMem_0474;
        UiSprite_Math_0138(node, &scale_vec, 0x2000U);
    }

    UiSprite_Step_0128(parent_ptr, node);
    if (node->attr_flags & 0x10U) {
        UiSprite_Math_0131(node);
    }
    return node;
}

void *UiSprite_Step_0103(void *node_ptr) {
    SpriteAndHudUiSpritePoolHeader *pool = gPoolObjectCountPtr;
    SpriteAndHudUiSpriteNode *node = node_ptr;
    SpriteAndHudUiSpriteNode *sub_node;

    if (PoolObject_ValidateActive(node) == 0) {
        return NULL;
    }
    if (node->sub_node != NULL) {
        return NULL;
    }

    sub_node = UiSprite_Leaf_0107();
    if (sub_node == NULL) {
        return NULL;
    }

    node->sub_node = sub_node;
    CoreObj_Leaf_0010(sub_node, 0x78U);
    sub_node->flags |= 0x80000000U;
    sub_node->flags |= 0x00080000U;
    node->flags |= 0x00800000U;
    pool->active_count++;
    return node;
}

void *UiSprite_Step_0104(void *node_ptr) {
    SpriteAndHudUiSpriteNode *node = node_ptr;

    if (node == NULL) {
        return node;
    }
    if (node->first_child != NULL) {
        UiSprite_Step_0105(node->first_child);
    }
    UiSprite_Step_0106(node);
    return node;
}

void *UiSprite_Step_0105(void *node_ptr) {
    SpriteAndHudUiSpriteNode *node = node_ptr;

    if (node == NULL) {
        return node;
    }
    if (node->next_sibling != NULL) {
        UiSprite_Step_0105(node->next_sibling);
    }
    if (node->first_child != NULL) {
        UiSprite_Step_0105(node->first_child);
    }
    UiSprite_Step_0106(node);
    return node;
}

void *UiSprite_Step_0106(void *node_ptr) {
    SpriteAndHudUiSpritePoolHeader *pool = gPoolObjectCountPtr;
    SpriteAndHudUiSpriteNode *node = node_ptr;
    CvlObjectNode *extra_obj;

    if (PoolObject_ValidateActive(node) == 0) {
        return NULL;
    }

    if ((node->flags & 2U) && (node->active_flag == 0) && (node->figure != NULL)) {
        node->figure = NULL;
    }

    if (node->cleanup_cb != NULL) {
        node->cleanup_cb(node);
    }

    extra_obj = node->extra_obj;
    if ((extra_obj != NULL) && ((extra_obj->kind_id & 0x7FFU) == 0x8CU)) {
        extra_obj->callback(extra_obj);
    }

    UiSprite_Step_0111(node);

    if (node->flags & 0x10U) {
        UiSpriteAuxObj *aux = node->aux_obj;

        if ((aux != NULL) && (aux->flags & 0x8000)) {
            aux->callback(aux);
        }
    }

    if (node->first_child != NULL) {
        UiSprite_Step_0106(node->first_child);
    }

    if (node->figure != NULL) {
        CoreObj_Step_0117(node->figure, 0U);
    }

    if (node->flags & 0x00800000U) {
        SpriteAndHudUiSpriteNode *sub_node = node->sub_node;

        if (sub_node != NULL) {
            CoreObj_Leaf_0010(sub_node, 0x78U);
            node->sub_node = NULL;
            node->flags &= ~0x00800000U;
            pool->active_count--;
        }
    }

    node->flags &= ~0x80000000U;
    node->flags |= 0x40000000U;
    pool->active_count--;
    return node;
}

void *UiSprite_Leaf_0107(void) {
    SpriteAndHudUiSpriteNode *nodes = gPoolObjectBasePtr;
    SpriteAndHudUiSpritePoolHeader *pool = gPoolObjectCountPtr;
    u32 max_count = pool->max_count;
    u32 idx = 0;

    while ((idx < max_count) && (nodes[idx].flags & (0x80000000U | 0x40000000U))) {
        idx++;
    }

    if (idx < pool->max_count) {
        return &nodes[idx];
    }
    return NULL;
}

void *UiSprite_Leaf_0108(void *node_ptr) {
    SpriteAndHudUiSpriteNode *node = node_ptr;
    u16 count = (u16)(node->state_counter + 1U);

    node->state_counter = count;
    if (count > 0U) {
        return NULL;
    }
    return node;
}

void *UiSprite_Step_0109(void *node_ptr, s32 flag_mask, u16 mode) {
    SpriteAndHudUiSpriteNode *node = node_ptr;

    if (PoolObject_ValidateActive(node) == 0) {
        return NULL;
    }

    if (mode != 0x40U) {
        node->flags |= (u32)flag_mask;
    } else {
        node->flags &= ~(u32)flag_mask;
    }
    return node;
}

void UiSprite_Step_0110(void *node_ptr) {
    SpriteAndHudUiSpritePoolHeader *pool = gPoolObjectCountPtr;
    SpriteAndHudUiSpriteNode *node = node_ptr;
    SpriteAndHudUiSpriteNode *child = node->first_child;

    do {
        if (child != NULL) {
            UiSprite_Step_0110(child);
        }
        if (node == pool->head) {
            pool->head = node->next_sibling;
        }
        if (node == pool->tail) {
            pool->tail = node->prev_sibling;
        }

        if (node->flags & 0x00200000U) {
            SpriteAndHudUiSpriteNode *next = node->next_sibling;

            if (next != NULL) {
                node->prev_sibling->first_child = next;
                next->prev_sibling = node->prev_sibling;
                next->flags |= 0x00200000U;
                node->flags &= ~0x00100000U;
            } else if (node->prev_sibling != NULL) {
                node->prev_sibling->first_child = NULL;
            }
        } else if ((node->prev_sibling != NULL) && (node->next_sibling != NULL)) {
            node->next_sibling->prev_sibling = node->prev_sibling;
            node->prev_sibling->next_sibling = node->next_sibling;
        } else if (node->prev_sibling != NULL) {
            node->prev_sibling->next_sibling = NULL;
        } else if (node->next_sibling != NULL) {
            node->next_sibling->prev_sibling = NULL;
        }

        child = node->first_child;
    } while (child != NULL);

    CoreObj_Leaf_0010(node, 0x78U);
    node->state_counter = 0U;
}

void UiSprite_Step_0111(void *node_ptr) {
    SpriteAndHudUiSpriteNode *node = node_ptr;

    UiSprite_Step_0169(node);
    if (node->flags & 0xE0U) {
        UiSpriteAuxObj *aux = node->aux_obj;

        if (aux != NULL) {
            UiSpriteAuxTarget *target = aux->target;

            aux->figure_ref = NULL;
            if (target->target_obj != NULL) {
                Flags_SetHighBit16(target->target_obj);
            }
            target->target_obj = NULL;
            node->flags &= ~0xE0U;
        }
    }
}

void *UiSprite_Step_0112(s16 sprite_id, s16 template_id) {
    void *tbl_raw = gStaticData_0316;
    UiSpriteTemplateEntry *table = tbl_raw;
    UiSpriteTemplateEntry *entry = &table[template_id];

    return UiSprite_Step_0102(0, sprite_id, entry, 0x20000000, entry->flags, NULL, entry->init_param);
}

void *UiSprite_Step_0113(s32 sprite_id, s16 template_id, void *param_data, s32 node_flags) {
    void *tbl_raw = gStaticData_0316;
    UiSpriteTemplateEntry *table = tbl_raw;
    UiSpriteTemplateEntry *entry = &table[template_id];
    void *node = UiSprite_Step_0102(0, (s16)sprite_id, entry, node_flags, entry->flags, NULL, entry->init_param);

    if (node == NULL) {
        return NULL;
    }
    UiSprite_Math_0136(node, param_data, 0x8000U);
    if (UiSprite_Leaf_0119(node) == NULL) {
        UiSprite_Step_0154(node);
        return NULL;
    }
    return node;
}

void *UiSprite_Step_0114(s32 active_flag, s16 sprite_id, s16 template_id, void *param_data, void *parent_ptr, s32 node_flags) {
    void *tbl_raw = gStaticData_0316;
    UiSpriteTemplateEntry *table = tbl_raw;
    UiSpriteTemplateEntry *entry = &table[template_id];
    void *node = UiSprite_Step_0102(active_flag, sprite_id, entry, node_flags, entry->flags, parent_ptr, entry->init_param);

    if (node == NULL) {
        return NULL;
    }
    UiSprite_Math_0136(node, param_data, 0x8000U);
    if (UiSprite_Leaf_0119(node) == NULL) {
        UiSprite_Step_0154(node);
        return NULL;
    }
    return node;
}

void *UiSprite_Step_0115(s32 active_flag, s16 sprite_id, void *param_data, void *parent_ptr, void *template_ptr, s32 node_flags) {
    UiSpriteTemplateEntry *entry = template_ptr;
    void *node = UiSprite_Step_0102(active_flag, sprite_id, entry, node_flags, entry->flags, parent_ptr, entry->init_param);

    if (node == NULL) {
        return NULL;
    }
    UiSprite_Math_0136(node, param_data, 0x8000U);
    if (UiSprite_Leaf_0119(node) == NULL) {
        UiSprite_Step_0154(node);
        return NULL;
    }
    return node;
}

void *UiSprite_Leaf_0116(s16 preset_id, void *param_data) {
    void *tbl_raw = gStaticData_0332;
    const UiSpritePresetEntry *table = tbl_raw;
    const UiSpritePresetEntry *preset = &table[preset_id];
    void *node = UiSprite_Step_0113(preset->sprite_id, preset->template_id, param_data, 0x20000000);

    if (node == NULL) {
        return NULL;
    }
    UiSprite_Step_0144(node, preset->param_a, 0x800U);
    UiSprite_Step_0144(node, preset->param_b, 0x400U);
    return node;
}

void *UiSprite_Leaf_0117(s32 active_flag, s16 sprite_id, s16 template_id, void *param_data, void *parent_ptr, void *math_param, u16 mode_mask, s16 param_s16, s32 vfx_a, s32 vfx_b, void *vfx_ptr, f32 vfx_scale) {
    void *node = UiSprite_Step_0114(active_flag, sprite_id, template_id, param_data, parent_ptr, 0x20000000);
    f32 vfx_a_f = 0.0f;
    f32 vfx_b_f = 0.0f;

    if (node == NULL) {
        return NULL;
    }

    switch (mode_mask) {
        case 0x4000U:
            node = UiSprite_Math_0120(node, math_param, 0x4000U, param_s16);
            break;
        case 0x2000U:
            node = UiSprite_Math_0120(node, math_param, 0x2000U, param_s16);
            break;
        case 0x8000U:
        default:
            node = UiSprite_Math_0120(node, math_param, 0x8000U, param_s16);
            break;
    }

    if (node == NULL) {
        UiSprite_Step_0154(node);
        return NULL;
    }

    memcpy(&vfx_a_f, &vfx_a, sizeof(vfx_a_f));
    memcpy(&vfx_b_f, &vfx_b, sizeof(vfx_b_f));
    if (UiSprite_Math_0179(node, 0x60000000, vfx_a_f, vfx_b_f, vfx_ptr, vfx_scale) == NULL) {
        UiSprite_Step_0154(node);
        return NULL;
    }

    return node;
}

void *UiSprite_Step_0118(s32 active_flag, s16 sprite_id, s16 template_id, void *param_data, void *math_param, u16 mode_mask, s16 param_s16, void *parent_ptr, s32 unused_flags) {
    void *tbl_raw = gStaticData_0316;
    UiSpriteTemplateEntry *table = tbl_raw;
    UiSpriteTemplateEntry *entry = &table[template_id];
    void *node;

    (void)unused_flags;
    node = UiSprite_Step_0102(active_flag, sprite_id, entry, 0x20000000, entry->flags, parent_ptr, entry->init_param);
    if (node == NULL) {
        return NULL;
    }

    UiSprite_Math_0136(node, param_data, 0x8000U);
    node = UiSprite_Math_0120(node, math_param, mode_mask, param_s16);
    if (node == NULL) {
        UiSprite_Step_0154(node);
    }
    return node;
}

void *UiSprite_Leaf_0119(void *node_ptr) {
    SpriteAndHudUiSpriteNode *node = node_ptr;

    if ((node->flags & 0x00800000U) && (UiSprite_Step_0103(node) == NULL)) {
        UiSprite_Step_0154(node);
        return NULL;
    }
    if ((node->flags & 0x10U) && (UiSprite_Step_0134(node) == NULL)) {
        UiSprite_Step_0154(node);
        return NULL;
    }
    return node;
}

void *UiSprite_Math_0120(void *node_ptr, void *params_ptr, u16 mode_mask, s16 param_s16) {
    SpriteAndHudUiSpriteNode *node = node_ptr;
    UiSpriteRenderParams *src = params_ptr;
    UiSpriteFigure *fig;
    UiSpriteWorkEntry *work;
    UiSpriteRenderParams *dst;
    s32 vfx_param;

    if (PoolObject_ValidateActive(node) == 0) {
        return NULL;
    }

    fig = node->figure;
    if (fig == NULL) {
        return NULL;
    }

    if ((!(node->flags & 0x10U) || (node->aux_obj == NULL)) && (UiSprite_Step_0134(node) == NULL)) {
        return NULL;
    }

    work = CoreObj_Step_0067(node->aux_obj, 0, 8U, 0);
    if (work == NULL) {
        return NULL;
    }

    vfx_param = (s32)(((u32)(s32)param_s16 << 8) & 0xFFFFU);
    switch (mode_mask) {
        case 0x4000U:
            work->params = GfxVfx_Step_0012(fig, 1, vfx_param);
            node->flags |= 0x40U;
            break;
        case 0x2000U:
            work->params = GfxVfx_Step_0012(fig, 2, vfx_param);
            node->flags |= 0x20U;
            break;
        case 0x8000U:
        default:
            work->params = GfxVfx_Step_0012(fig, 0, vfx_param);
            node->flags |= 0x80U;
            break;
    }

    dst = work->params;
    if (dst == NULL) {
        return NULL;
    }

    node->aux_obj->figure_ref = node->figure;
    dst->flags_00 |= (s16)(src->flags_00 & 3);
    dst->flags_0A |= (u16)(src->flags_0A & 0x600U);
    dst->hit_type = src->hit_type;
    dst->param_04 = src->param_04;
    dst->damage = src->damage;
    dst->param_08 = src->param_08;
    dst->draw_mode_0D = src->draw_mode_0D;
    dst->angle_x = src->angle_x;
    dst->angle_y = src->angle_y;
    dst->angle_z = src->angle_z;
    dst->offset_x = src->offset_x;
    dst->offset_y = src->offset_y;
    dst->offset_z = src->offset_z;
    dst->half_width = src->half_width;
    dst->half_length = src->half_length;
    return node;
}

void *UiSprite_Leaf_0121(s32 entity_id, void *desc_ptr, void *extra_ctx) {
    UiSpriteAssetDesc *desc = desc_ptr;
    void *lut_raw = gStaticData_0333;
    const s16 *lut = lut_raw;
    void *vec_raw = gStaticData_0310;
    const Vec3f *init_vec = vec_raw;
    void *scale_raw = &gStaticData_0983;
    const f64 *coord_scale = scale_raw;
    s16 idx;
    s16 preset_id;
    Vec3f scale_vec;
    SpriteAndHudUiSpriteNode *node;
    u32 raw_x;
    u32 raw_y;

    (void)entity_id;

    if (desc == NULL) {
        return NULL;
    }

    idx = (s16)((desc->type_code & 0x7FF) - 0x112);
    preset_id = lut[idx];
    if (preset_id >= 0x15) {
        return NULL;
    }

    scale_vec = *init_vec;
    node = UiSprite_Leaf_0116(preset_id, desc->payload);
    if (node == NULL) {
        return NULL;
    }

    desc->flags |= 0x8000U;
    desc->flags |= 1U;
    desc->flags |= 0x4000U;

    raw_x = desc->packed_dims & 0x7FFFU;
    raw_y = (desc->packed_dims >> 16) & 0x7FFFU;
    scale_vec.x = (f32)((f64)raw_x * (*coord_scale));
    scale_vec.y = (f32)((f64)raw_y * (*coord_scale));

    UiSprite_Math_0138(node, &scale_vec, 0x8000U);
    UiSprite_Step_0144(node, desc->param_18, 0x800U);
    UiSprite_Step_0144(node, desc->param_1C, 0x400U);

    if (node->figure != NULL) {
        node->figure->asset_desc = desc;
        node->cleanup_cb = UiSprite_Leaf_0122;
        node->flags |= 0x200U;
        if (extra_ctx != NULL) {
            node->figure->extra_ctx = extra_ctx;
            node->flags |= 0x100U;
        }
    }
    return node;
}

void UiSprite_Leaf_0122(void *node_ptr) {
    SpriteAndHudUiSpriteNode *node = node_ptr;
    UiSpriteFigure *fig = node->figure;
    UiSpriteAssetDesc *desc = NULL;
    void *mgr_raw = &kFloatConst_0270;
    UiSpriteManagerState *mgr = mgr_raw;

    if (fig != NULL) {
        desc = fig->asset_desc;
        fig->asset_desc = NULL;
        fig->extra_ctx = NULL;
    }
    if (desc != NULL) {
        desc->flags &= (u16)~0xC000U;
    }
    mgr->active_attached_count--;
}

void UiSprite_Leaf_0123(void *src_ptr, void *dst_ptr) {
    const UiSpriteSlotInfo *src = src_ptr;
    UiSpriteSlotInfo *dst = dst_ptr;

    dst->fig_param_28 = src->fig_param_28;
    dst->primary_alpha = src->primary_alpha;
}

void UiSprite_Leaf_0124(void *src_ptr, void *dst_ptr) {
    const UiSpriteLinkInfo *src = src_ptr;
    UiSpriteLinkInfo *dst = dst_ptr;

    dst->fig_param_28 = src->fig_param_28;
    dst->primary_color = src->primary_color;
    dst->secondary_color = src->secondary_color;
}
