/* Scene-graph matrix, lighting, scissor/letterbox, and display-list traversal helpers. */

#include <string.h>
#include "game_api.h"
#include "core/math_and_lists_core.h"

static void CoreMath_EmitCmd(u32 w0, u32 w1) {
    void *raw_slot = gWorkMem_0059;
    CoreGfxCmd **dl_slot = raw_slot;
    CoreGfxCmd *cmd = *dl_slot;

    cmd->w0 = w0;
    cmd->w1 = w1;
    *dl_slot = cmd + 1;
}

static void CoreMath_PushLightNode(CoreLightNode *light_node) {
    void *prev_light = NULL;

    memcpy(&prev_light, &gWorkMem_0018, sizeof(gWorkMem_0018));
    light_node->next_light_node = prev_light;
    memcpy(&gWorkMem_0018, &light_node, sizeof(gWorkMem_0018));
}

static void CoreMath_EmitPtrCmd(u32 w0, const void *ptr) {
    u32 addr = 0;

    memcpy(&addr, &ptr, sizeof(addr));
    CoreMath_EmitCmd(w0, addr);
}

static u32 CoreMath_PackColor(const u8 rgba[4]) {
    return ((u32)rgba[0] << 24) | ((u32)rgba[1] << 16) | ((u32)rgba[2] << 8) | (u32)rgba[3];
}

static u32 CoreMath_PackScissorCoords(s16 x, s16 y) {
    u32 x_fixed = (u32)(s32)((f32)x * 4.0f) & 0xFFFU;
    u32 y_fixed = (u32)(s32)((f32)y * 4.0f) & 0xFFFU;

    return (x_fixed << 12) | y_fixed;
}

static void CoreMath_EmitNodeDisplay(CoreSceneNode *scene_node, const CoreGameStateView *state) {
    if ((scene_node->kind_flags & 0x1000) != 0) {
        gWorkMem_0020 = 0;
        gWorkMem_0019 = 0;
    }

    CoreMath_EmitCmd(0xE7000000U, 0U);

    if ((scene_node->flags & 0x0800U) != 0U) {
        CoreMath_EmitCmd(0xFA000000U, CoreMath_PackColor(scene_node->prim_rgba));
    }
    if ((scene_node->flags & 0x0400U) != 0U) {
        CoreMath_EmitCmd(0xFB000000U, CoreMath_PackColor(scene_node->env_rgba));
    }
    if ((scene_node->flags & 0x0200U) != 0U) {
        CoreMath_EmitCmd(0xF9000000U, CoreMath_PackColor(scene_node->blend_rgba));
    }
    if ((scene_node->flags & 0x0100U) != 0U) {
        CoreMath_EmitCmd(0xF8000000U, CoreMath_PackColor(scene_node->fog_rgba));
    }

    if (scene_node->main_dl != 0) {
        CoreMath_Step_0010(scene_node);
    }

    if ((scene_node->flags & 0x0100U) != 0U) {
        CoreMath_EmitCmd(0xF8000000U, CoreMath_PackColor(state->fog_rgba));
    }
}

void CoreMath_Math_0001(void *node, s16 mode, f32 rot_x, f32 rot_y, f32 rot_z) {
    CoreSceneNode *scene_node = node;

    CoreObj_Math_0093(scene_node->matrix, (u16)mode, rot_x, rot_y, rot_z, &scene_node->pos,
                      &scene_node->scale);
    CoreMath_Leaf_0100(scene_node->matrix, scene_node->mtx_buffers[gWorkMem_0414]);
    scene_node->flags |= 0x2000U;
}

void CoreMath_Math_0002(void *node, s16 mode, void *rot_x_raw, u16 rot_y_raw, void *rot_z_raw) {
    CoreSceneNode *scene_node = node;
    f32 rot_x = 0.0f;
    f32 rot_y = (f32)rot_y_raw;
    f32 rot_z = 0.0f;

    memcpy(&rot_x, &rot_x_raw, sizeof(rot_x));
    memcpy(&rot_z, &rot_z_raw, sizeof(rot_z));

    CoreObj_Math_0093(&gWorkMem_0415, (u16)mode, rot_x, rot_y, rot_z, &scene_node->pos,
                      &scene_node->scale);
    CoreMath_Leaf_0100(&gWorkMem_0415, scene_node->mtx_buffers[gWorkMem_0414]);
    scene_node->flags |= 0x2000U;
}

void CoreMath_Math_0003(void *node, s16 mode, f32 rot_x, f32 rot_y, f32 rot_z) {
    CoreSceneNode *scene_node = node;

    CoreObj_Math_0095(scene_node->matrix, mode, rot_x, rot_y, rot_z, &scene_node->pos,
                      &scene_node->scale);
    CoreMath_Leaf_0100(scene_node->matrix, scene_node->mtx_buffers[gWorkMem_0414]);
    scene_node->flags |= 0x2000U;
}

void CoreMath_Math_0004(void *node, s16 mode, f32 rot_x, f32 rot_y, f32 rot_z) {
    CoreSceneNode *scene_node = node;

    CoreObj_Math_0095(&gWorkMem_0415, mode, rot_x, rot_y, rot_z, &scene_node->pos,
                      &scene_node->scale);
    CoreMath_Leaf_0100(&gWorkMem_0415, scene_node->mtx_buffers[gWorkMem_0414]);
    scene_node->flags |= 0x2000U;
}

void CoreMath_Leaf_0005(void) {
    void *raw_state = &gGameState;
    CoreGameStateView *state = raw_state;
    s16 slot;
    s16 sum_left = 0;
    s16 sum_top = 0;
    s16 sum_right = 0;
    s16 sum_bottom = 0;
    s32 i;

    if (state->frame_mode >= 3) {
        slot = state->buf_slot;
    } else {
        slot = state->alt_buf_slot;
    }

    state->scissor_adj_left[slot] = (s16)(state->scissor_adj_left[slot] + state->pending_left);
    state->scissor_adj_top[slot] = (s16)(state->scissor_adj_top[slot] + state->pending_top);
    state->scissor_adj_right[slot] = (s16)(state->scissor_adj_right[slot] + state->pending_right);
    state->scissor_adj_bottom[slot] = (s16)(state->scissor_adj_bottom[slot] + state->pending_bottom);

    state->pending_left = 0;
    state->pending_top = 0;
    state->pending_right = 0;
    state->pending_bottom = 0;

    for (i = 0; i < 3; i++) {
        sum_left = (s16)(sum_left + state->scissor_adj_left[i]);
        sum_top = (s16)(sum_top + state->scissor_adj_top[i]);
        sum_right = (s16)(sum_right + state->scissor_adj_right[i]);
        sum_bottom = (s16)(sum_bottom + state->scissor_adj_bottom[i]);
    }

    if (sum_top != 0 || sum_bottom != 0) {
        CoreMath_EmitCmd(0xE3000A01U, 0x00300000U);
        CoreMath_EmitCmd(0xF7000000U, 0x00010001U);

        if (sum_top > 0) {
            u32 r_mask = (u32)(state->scissor_right & 0x3FF);
            u32 l_mask = (u32)(state->scissor_left & 0x3FF);
            u32 t0_mask = (u32)(state->scissor_top & 0x3FF);
            u32 t1_mask = (u32)((state->scissor_top + sum_top) & 0x3FF);

            CoreMath_EmitCmd((r_mask << 14) | 0xF6000000U | (t1_mask * 4U),
                             (l_mask << 14) | (t0_mask * 4U));
        }

        if (sum_bottom < 0) {
            u32 r_mask = (u32)(state->scissor_right & 0x3FF);
            u32 l_mask = (u32)(state->scissor_left & 0x3FF);
            u32 b0_mask = (u32)(state->scissor_bottom & 0x3FF);
            u32 b1_mask = (u32)((state->scissor_bottom + sum_bottom) & 0x3FF);

            CoreMath_EmitCmd((r_mask << 14) | 0xF6000000U | (b0_mask * 4U),
                             (l_mask << 14) | (b1_mask * 4U));
        }
    }

    state->scissor_left = (s16)(state->scissor_left + sum_left);
    state->scissor_right = (s16)(state->scissor_right + sum_right);
    state->scissor_top = (s16)(state->scissor_top + sum_top);
    state->scissor_bottom = (s16)(state->scissor_bottom + sum_bottom);

    CoreMath_EmitCmd(
        0xED000000U | CoreMath_PackScissorCoords(state->scissor_left, state->scissor_top),
        CoreMath_PackScissorCoords(state->scissor_right, state->scissor_bottom));

    CoreMath_EmitPtrCmd(0xDC08000AU, &gWorkMem_0043);
    CoreMath_EmitPtrCmd(0xDC08030AU, &gWorkMem_0044);
    CoreMath_EmitPtrCmd(0xDE000000U, &gStaticData_0012);
    CoreMath_EmitCmd(0xDB080000U, 0x1900E800U);
    CoreMath_EmitCmd(0xF8000000U, 0x000000FFU);
}

void CoreMath_Step_0006(void) {
    s32 root_node = 0;

    CoreMath_Leaf_0005();
    memcpy(&root_node, &gWorkMem_0042, sizeof(root_node));
    CoreMath_Step_0019(root_node);
}

void CoreMath_Leaf_0007(void *node) {
    CoreSpecialNode *special_node = node;

    CoreMath_EmitPtrCmd(0xDC080008U, special_node->light_ptr);

    if ((special_node->kind_flags & 0x40) == 0) {
        CoreMath_EmitCmd(0xDB0E0000U, (u32)special_node->light_count);
    }

    CoreMath_EmitPtrCmd(0xDA380007U, special_node->mtx_buffers[gWorkMem_0414]);
}

void CoreMath_Step_0008(void *node) {
    CoreLightNode *light_node = node;
    void *raw_buf = light_node->light_buf_desc->buffers[gWorkMem_0400];
    CoreLightBuffer *light_buf = raw_buf;
    s32 count = light_node->light_count;
    s32 idx;

    if (count == 0) {
        count = 1;
        CoreObj_Leaf_0011(&light_node->lights[0], &light_buf->lights[0], 0x0CU);
    } else {
        for (idx = count - 1; idx >= 0; idx--) {
            light_buf->lights[idx].col = light_node->lights[idx].color;
            light_buf->lights[idx].colc = light_node->lights[idx].color;
            light_buf->lights[idx].dir = light_node->lights[idx].dir;
        }
    }

    light_buf->ambient.col = light_node->ambient_color;
    light_buf->ambient.colc = light_node->ambient_color;

    CoreMath_EmitCmd(0xDB020000U, (u32)(count * 0x18));

    idx = 0;
    if (count > 0) {
        for (idx = 0; idx < count; idx++) {
            u32 offset = (u32)((idx * 0x18) + 0x30);
            u32 cmd_w0 = (((offset / 8U) & 0xFFU) << 8) | 0xDC08000AU;

            CoreMath_EmitPtrCmd(cmd_w0, &light_buf->lights[idx]);
        }
    }

    {
        u32 final_off = (u32)((idx * 0x18) + 0x30);
        u32 final_w0 = (((final_off / 8U) & 0xFFU) << 8) | 0xDC08000AU;

        CoreMath_EmitPtrCmd(final_w0, &light_buf->ambient);
    }
}

void CoreMath_Leaf_0009(void *node, s32 dl_desc) {
    CoreSceneNode *scene_node = node;
    void *raw_state = &gGameState;
    CoreGameStateView *state = raw_state;
    u8 *seg_base = state->seg_bases[scene_node->seg_index];

    if ((dl_desc & 0x40000000) != 0) {
        void *raw_entry = &seg_base[dl_desc & 0x00FFFFFF];
        CoreDlistEntry *entry = raw_entry;
        u32 off_a = (u32)scene_node->mtx_idx_a * (u32)entry->stride_a;
        u32 off_b = (u32)scene_node->mtx_idx_b * (u32)entry->stride_b;
        u32 anim_bits = 0;

        if (entry->dl_addr != 0U) {
            CoreMath_EmitPtrCmd(0xDB060014U,
                                &seg_base[(u32)gWorkMem_0019 + entry->base_off + off_a]);
        } else {
            gWorkMem_0019 = (s32)off_a;
            CoreMath_EmitPtrCmd(0xDB060020U, &seg_base[entry->base_off + off_a]);
        }

        if (scene_node->anim_ptr != NULL) {
            u32 val;

            memcpy(&anim_bits, &scene_node->anim_ptr, sizeof(anim_bits));
            if ((anim_bits & CVL_FLAG_HIGH_BIT32) != 0U) {
                u32 *anim_val_ptr = scene_node->anim_ptr;

                val = *anim_val_ptr;
            } else {
                val = anim_bits;
            }

            CoreMath_EmitCmd(0xDB060024U, (val - entry->base_off) + off_b);
        } else if (entry->dl_addr != 0U) {
            CoreMath_EmitPtrCmd(0xDB060024U,
                                &seg_base[(u32)gWorkMem_0020 + entry->base_off + off_b]);
        } else {
            gWorkMem_0020 = (s32)off_b;
            CoreMath_EmitPtrCmd(0xDB060028U, &seg_base[entry->base_off + off_b]);
        }

        CoreMath_EmitPtrCmd(0xDB060018U, seg_base);
        if (entry->dl_addr != 0U) {
            CoreMath_EmitCmd(0xDE000000U, entry->dl_addr);
        }
        return;
    }

    if (((u32)dl_desc & CVL_FLAG_HIGH_BIT32) != 0U) {
        void *raw_tbl = NULL;
        CoreSegmentGfxTable *tbl;
        u32 dl_addr;

        memcpy(&raw_tbl, &dl_desc, sizeof(dl_desc));
        tbl = raw_tbl;
        dl_addr = tbl->display_lists[state->buf_slot];

        CoreMath_EmitPtrCmd(0xDB060018U, seg_base);
        CoreMath_EmitCmd(0xDB06001CU, dl_addr);
        CoreMath_EmitCmd(0xDE000000U, dl_addr);
        return;
    }

    if ((dl_desc & 0x20000000) != 0) {
        void *raw_mesh = &seg_base[dl_desc & 0x00FFFFFF];
        CoreSegmentedMesh *mesh = raw_mesh;
        s32 remaining = mesh->part_count - 1;
        s32 i;

        CoreMath_EmitPtrCmd(0xDB060018U, seg_base);
        CoreMath_EmitCmd(0xDE000000U, mesh->base_dl);

        if (remaining >= 2) {
            void *mtx_ptr = scene_node->mtx_buffers[state->mtx_slot];

            CoreMath_EmitCmd(0xDA380002U, mesh->parts[0].mtx_addr);
            CoreMath_EmitPtrCmd(0xDA380001U, mtx_ptr);
            CoreMath_EmitCmd(0xDE000000U, mesh->parts[0].dl_addr);

            for (i = 1; i < remaining; i++) {
                CoreMath_EmitCmd(0xDA380003U, mesh->parts[i].mtx_addr);
                CoreMath_EmitPtrCmd(0xDA380001U, mtx_ptr);
                CoreMath_EmitCmd(0xDE000000U, mesh->parts[i].dl_addr);
            }

            CoreMath_EmitCmd(0xD8380002U, 0x00000040U);
        }
        return;
    }

    CoreMath_EmitPtrCmd(0xDB060018U, seg_base);
    CoreMath_EmitCmd(0xDE000000U, (u32)dl_desc);
}

void CoreMath_Step_0010(void *node) {
    CoreSceneNode *scene_node = node;

    if (scene_node->pre_dl != 0) {
        CoreSceneNode *target = scene_node->override_target;

        if (target == NULL) {
            target = scene_node->owner_target;
        }

        CoreMath_EmitPtrCmd(0xDA380003U, target->mtx_buffers[gWorkMem_0414]);
        CoreMath_Leaf_0009(scene_node, scene_node->pre_dl);
    }

    CoreMath_EmitPtrCmd(0xDA380003U, scene_node->mtx_buffers[gWorkMem_0414]);

    if (scene_node->mid_dl != 0) {
        CoreMath_Leaf_0009(scene_node, scene_node->mid_dl);
    }

    CoreMath_Leaf_0009(scene_node, scene_node->main_dl);
}

void CoreMath_Step_0011(void *node) {
    CoreSceneNode *cur = node;
    void *raw_state = &gGameState;
    const CoreGameStateView *state = raw_state;

    while (cur != NULL) {
        s16 kind_flags = cur->kind_flags;

        if (kind_flags > 0) {
            if ((kind_flags & 0xC0) != 0) {
                CoreMath_Leaf_0007(cur);
            } else if ((kind_flags & 0x20) != 0) {
                void *raw_light = cur;
                CoreLightNode *light_node = raw_light;

                if (light_node->light_count >= 0) {
                    CoreMath_PushLightNode(light_node);
                    CoreMath_Step_0008(light_node);
                }
            } else {
                CoreMath_EmitNodeDisplay(cur, state);
            }

            if (cur->first_child != NULL) {
                CoreMath_Step_0011(cur->first_child);
            } else {
                gWorkMem_0020 = 0;
                gWorkMem_0019 = 0;
            }

            if ((cur->kind_flags & 0x20) != 0) {
                void *raw_light = cur;
                CoreLightNode *light_node = raw_light;

                if (light_node->next_light_node != NULL) {
                    CoreMath_Step_0008(light_node->next_light_node);
                }
            }
        }

        cur = cur->next_sibling;
    }
}

void CoreMath_Step_0012(void *node) {
    CoreSceneNode *scene_node = node;
    void *raw_state = &gGameState;
    const CoreGameStateView *state = raw_state;
    s16 kind_flags = scene_node->kind_flags;

    if (kind_flags > 0) {
        if ((kind_flags & 0xC0) != 0) {
            CoreMath_Leaf_0007(scene_node);
        } else if ((kind_flags & 0x20) != 0) {
            CoreLightNode *light_node = node;

            if (light_node->light_count >= 0) {
                CoreMath_PushLightNode(light_node);
                CoreMath_Step_0008(light_node);
            }
        } else {
            CoreMath_EmitNodeDisplay(scene_node, state);
        }

        if (scene_node->first_child != NULL) {
            CoreMath_Step_0011(scene_node->first_child);
        }

        if ((scene_node->kind_flags & 0x20) != 0) {
            CoreLightNode *light_node = node;

            if (light_node->next_light_node != NULL) {
                CoreMath_Step_0008(light_node->next_light_node);
            }
        }
    }
}

void CoreMath_Step_0013(void *node) {
    CoreSceneNode *cur = node;
    void *raw_state = &gGameState;
    const CoreGameStateView *state = raw_state;

    while (cur != NULL) {
        if ((cur->flags & 0x1000U) == 0U) {
            s16 kind_flags = cur->kind_flags;

            if (kind_flags > 0) {
                if ((kind_flags & 0xC0) == 0 && (kind_flags & 0x20) == 0) {
                    CoreMath_EmitNodeDisplay(cur, state);
                }

                if (cur->first_child != NULL &&
                    (cur->first_child->flags & 0x1000U) == 0U &&
                    (cur->kind_flags & 0xC0) == 0) {
                    CoreMath_Step_0013(cur->first_child);
                }
            }
        }

        cur = cur->next_sibling;
    }
}

void CoreMath_Step_0014(void *node, void *unused_ctx) {
    CoreSceneNode *scene_node = node;
    void *raw_state = &gGameState;
    const CoreGameStateView *state = raw_state;
    s16 kind_flags = scene_node->kind_flags;

    (void)unused_ctx;

    if (kind_flags > 0) {
        if ((kind_flags & 0xC0) == 0 && (kind_flags & 0x20) == 0) {
            CoreMath_EmitNodeDisplay(scene_node, state);
        }

        if (scene_node->first_child != NULL && (scene_node->kind_flags & 0xC0) == 0) {
            CoreMath_Step_0013(scene_node->first_child);
        }
    }
}
