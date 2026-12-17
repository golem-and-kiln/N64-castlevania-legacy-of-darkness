/* Scene graph frustum culling, depth sorting, render dispatch, and packed scale decoding. */

#include "game_api.h"
#include "core/math_and_lists_alpha.h"

static void *CvlCull_NodeFromSlot(u32 addr) {
    CvlArgPtr conv;

    conv.ptr = NULL;
    conv.u32_val = addr;
    return conv.ptr;
}

static u32 CvlCull_SlotFromNode(void *ptr) {
    CvlArgPtr conv;

    conv.ptr = ptr;
    return conv.u32_val;
}

static f32 Cvl_Sqrtf(f32 value) {
    return (f32)__osSdkHelper_118(value);
}

static s32 CvlCull_ShouldRenderItem(CvlCullEntry *group, CvlCullEntry *item, f32 group_dist, f64 min_extra) {
    u32 flags;
    CvlRenderNode *item_node;
    f32 item_dist;

    if (group->node->type_flags & CVL_NODE_FLAG_CAMERA_ALT) {
        return 1;
    }

    flags = item->cull_flags;
    if (flags & CVL_CULL_VISIBLE) {
        return 1;
    }
    if (flags & CVL_CULL_CULLED) {
        return 0;
    }

    item_node = item->node;
    if (!(item_node->type_flags & CVL_NODE_FLAG_USE_TARGET)) {
        item_dist = item->dist;
        if ((item_dist < -group_dist) || ((f32)(2.0 * group_dist) < item_dist)) {
            return 0;
        }
    }

    if (item_node->draw_flags & CVL_DRAW_FLAG_FORCE_VISIBLE) {
        return 1;
    }

    item_dist = item->dist;
    if ((item_dist < 0.0f) || ((f64)item->dist_extra < min_extra) || (group_dist < item_dist)) {
        return 0;
    }
    return 1;
}

static void CvlCull_TestScreenFrustum(CvlCullEntry *entry, f32 pos_x, f32 pos_y, f32 pos_z,
                                      f32 height, f32 radius, f32 plane_dist) {
    f32 view_x0;
    f32 view_y0;
    f32 view_z0;
    f32 view_x1;
    f32 view_y1;
    f32 view_z1;
    f32 z0_clamped;
    f32 z1_clamped;
    f32 proj0;
    f32 proj1;
    f32 max_proj;
    f64 pad;
    f32 min_x;
    f32 max_x;
    f32 min_y;
    f32 max_y;
    f32 horiz_dist;
    f32 dx;
    f32 dz;
    CvlCullEntry *group;
    CvlRenderNode *cam_node;
    f32 box_min_x;
    f32 box_max_x;
    f32 box_min_y;
    f32 box_max_y;
    s32 cross_count;

    view_x0 = gGameState.state_field_2BA8 + ((pos_x * gGameState.state_field_2B78) +
                                           (pos_y * gGameState.state_field_2B88) +
                                           (pos_z * gGameState.state_field_2B98));
    view_y0 = gGameState.state_field_2BAC + ((pos_x * gGameState.state_field_2B7C) +
                                           (pos_y * gGameState.state_field_2B8C) +
                                           (pos_z * gGameState.state_field_2B9C));
    view_z0 = gGameState.state_field_2BB0 + ((pos_x * gGameState.state_field_2B80) +
                                           (pos_y * gGameState.state_field_2B90) +
                                           (pos_z * gGameState.state_field_2BA0));

    view_x1 = (gGameState.state_field_2B88 * height) + view_x0;
    view_y1 = (gGameState.state_field_2B8C * height) + view_y0;
    view_z1 = (gGameState.state_field_2B90 * height) + view_z0;

    if ((view_z0 > 0.0) && (view_z1 > 0.0) && ((plane_dist + radius) < 0.0)) {
        entry->cull_flags |= CVL_CULL_CULLED;
    }

    if (entry->cull_flags != 0) {
        return;
    }

    z0_clamped = (view_z0 > 0.0) ? -view_z0 : view_z0;
    z1_clamped = (view_z1 > 0.0) ? -view_z1 : view_z1;

    proj0 = (z0_clamped != 0.0f) ? (f32)(gStaticData_0547 / z0_clamped) : 0.0f;
    view_x0 *= proj0;
    view_y0 *= proj0;

    proj1 = (z1_clamped != 0.0f) ? (f32)(gStaticData_0548 / z1_clamped) : 0.0f;
    view_x1 *= proj1;
    view_y1 *= proj1;

    max_proj = (proj0 < proj1) ? proj1 : proj0;
    pad = max_proj * radius;
    min_x = (f32)(-160.0 - pad);
    max_x = (f32)(pad + 160.0);
    min_y = (f32)(-120.0 - pad);
    max_y = (f32)(pad + 120.0);

    if (((min_x < view_x0) && (view_x0 < max_x) && (min_y < view_y0) && (view_y0 < max_y)) ||
        ((min_x < view_x1) && (view_x1 < max_x) && (min_y < view_y1) && (view_y1 < max_y))) {
        entry->cull_flags |= CVL_CULL_VISIBLE;
    } else {
        group = CvlCull_NodeFromSlot(gWorkMem_0022);
        cam_node = group->node;
        dx = pos_x - cam_node->pos.x;
        dz = pos_z - cam_node->pos.z;
        horiz_dist = Cvl_Sqrtf((dx * dx) + (dz * dz));

        if ((z0_clamped > -5.0) && (z0_clamped < 5.0)) {
            if (horiz_dist < (radius * 1.5)) {
                entry->cull_flags |= CVL_CULL_VISIBLE;
            } else {
                entry->cull_flags |= CVL_CULL_CULLED;
            }
        } else if ((z1_clamped > -5.0) && (z1_clamped < 5.0)) {
            if (horiz_dist < (radius * 1.5)) {
                entry->cull_flags |= CVL_CULL_VISIBLE;
            } else {
                entry->cull_flags |= CVL_CULL_CULLED;
            }
        } else {
            if (view_x0 < view_x1) {
                box_min_x = view_x0;
                box_max_x = view_x1;
            } else {
                box_min_x = view_x1;
                box_max_x = view_x0;
            }

            if (view_y0 < view_y1) {
                box_min_y = view_y0;
                box_max_y = view_y1;
            } else {
                box_min_y = view_y1;
                box_max_y = view_y0;
            }

            cross_count = 0;
            if ((box_min_x < min_x) && (min_x < box_max_x)) {
                cross_count++;
            }
            if ((box_min_x < max_x) && (max_x < box_max_x)) {
                cross_count++;
            }
            if ((box_min_y < min_y) && (min_y < box_max_y)) {
                cross_count++;
            }
            if ((box_min_y < max_y) && (max_y < box_max_y)) {
                cross_count++;
            }

            if (cross_count >= 2) {
                entry->cull_flags |= CVL_CULL_VISIBLE;
            }
        }
    }

    if (entry->cull_flags == 0) {
        entry->cull_flags |= CVL_CULL_CULLED;
    }
}

void * CoreMath_Math_0015(void *node_arg) {
    CvlRenderNode *node = node_arg;
    CvlCullEntry *entries = CvlCull_NodeFromSlot(gWorkMem_0013);
    CvlCullEntry *cur_group;
    CvlCullEntry *entry;
    CvlCullEntry *tail;
    CvlRenderNode *cam_node;
    CvlNodeTargetInfo *target_info;
    CvlNodeBoundsInfo *bounds_info;
    f32 inv_len;
    f32 height;
    f32 radius;
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    f32 horiz_dist;
    f32 plane_dist;
    f32 dx;
    f32 dz;
    s16 min_y;

    if (node == NULL) {
        gWorkMem_0023 = 0;
        gWorkMem_0024 = 0;
        cur_group = entries;
        gWorkMem_0022 = CvlCull_SlotFromNode(cur_group);
        gWorkMem_0021 = 1;
        cur_group->node = NULL;
        cur_group->dist = 0.0f;
        cur_group->link.next_group = NULL;
        cur_group->next_item = NULL;
        return entries;
    }

    while (node != NULL) {
        if (node->type_flags > 0) {
            if (gWorkMem_0021 >= gWorkMem_0015) {
                return NULL;
            }

            if (node->type_flags & CVL_NODE_FLAG_CAMERA_MASK) {
                gWorkMem_0023 = 0;
                entry = &entries[gWorkMem_0021];
                cur_group = CvlCull_NodeFromSlot(gWorkMem_0022);
                cur_group->link.next_group = entry;
                gWorkMem_0022 = CvlCull_SlotFromNode(entry);
                gWorkMem_0021 += 1;

                entry->node = node;
                if (node->type_flags & CVL_NODE_FLAG_CAMERA_ALT) {
                    entry->dist = node->clip_info->far_dist;
                } else {
                    entry->dist = node->clip_info->near_dist;
                }
                entry->link.next_group = NULL;
                entry->next_item = NULL;

                gWorkMem_0025 = node->target_or_scale.x - node->pos.x;
                gWorkMem_0026 = node->target_or_scale.y - node->pos.y;
                gWorkMem_0027 = node->target_or_scale.z - node->pos.z;
                inv_len = 1.0 / Cvl_Sqrtf((gWorkMem_0025 * gWorkMem_0025) +
                                          (gWorkMem_0026 * gWorkMem_0026) +
                                          (gWorkMem_0027 * gWorkMem_0027));
                gWorkMem_0028 = inv_len;
                gWorkMem_0025 *= inv_len;
                gWorkMem_0026 *= inv_len;
                gWorkMem_0027 *= inv_len;
                gWorkMem_0028 = -((node->pos.x * gWorkMem_0025) +
                                  (gWorkMem_0026 * node->pos.y) +
                                  (gWorkMem_0027 * node->pos.z));
            } else if (node->type_flags & CVL_NODE_FLAG_LIGHT_GROUP) {
                if (node->light_index >= 0) {
                    node->prev_light = CvlCull_NodeFromSlot(gWorkMem_0024);
                    gWorkMem_0024 = CvlCull_SlotFromNode(node);
                }
            } else if (node->draw_flags & CVL_DRAW_FLAG_RENDERABLE) {
                height = 20.0f;
                radius = 5.0f;
                entry = &entries[gWorkMem_0021];
                tail = CvlCull_NodeFromSlot(gWorkMem_0023);
                if (tail != NULL) {
                    tail->next_item = entry;
                    gWorkMem_0023 = CvlCull_SlotFromNode(entry);
                } else {
                    cur_group = CvlCull_NodeFromSlot(gWorkMem_0022);
                    cur_group->next_item = entry;
                    gWorkMem_0023 = CvlCull_SlotFromNode(entry);
                }
                gWorkMem_0021 += 1;

                entry->cull_flags = 0;
                entry->node = node;
                entry->next_item = NULL;
                entry->link.light_node = CvlCull_NodeFromSlot(gWorkMem_0024);

                if (node->type_flags & CVL_NODE_FLAG_USE_TARGET) {
                    target_info = node->target_info;
                    height = gStaticData_0545;
                    pos_y = target_info->pos.y - gStaticData_0544;
                    pos_x = target_info->pos.x;
                    pos_z = target_info->pos.z;

                    cur_group = CvlCull_NodeFromSlot(gWorkMem_0022);
                    radius = cur_group->node->clip_info->near_dist * gStaticData_0546;
                    horiz_dist = (gWorkMem_0025 * pos_x) + (gWorkMem_0027 * pos_z) + gWorkMem_0028;
                    entry->dist = horiz_dist;

                    cam_node = cur_group->node;
                    dx = pos_x - cam_node->pos.x;
                    dz = pos_z - cam_node->pos.z;
                    plane_dist = horiz_dist + (gWorkMem_0026 * pos_y);
                    if (Cvl_Sqrtf((dx * dx) + (dz * dz)) < radius) {
                        entry->cull_flags |= CVL_CULL_VISIBLE;
                    }
                    gWorkMem_0029 += 1;
                } else {
                    if (node->draw_flags & CVL_DRAW_FLAG_USE_ALT_POS) {
                        pos_x = node->alt_pos.x;
                        pos_y = node->alt_pos.y;
                        pos_z = node->alt_pos.z;
                    } else {
                        pos_x = node->pos.x;
                        pos_y = node->pos.y;
                        pos_z = node->pos.z;
                    }

                    plane_dist = (gWorkMem_0025 * pos_x) + (gWorkMem_0026 * pos_y) +
                                 (gWorkMem_0027 * pos_z) + gWorkMem_0028;
                    entry->dist = plane_dist;

                    if (node->type_flags & CVL_NODE_FLAG_USE_BOUNDS) {
                        bounds_info = node->bounds_info;
                        if (bounds_info != NULL) {
                            min_y = bounds_info->min_y;
                            cur_group = CvlCull_NodeFromSlot(gWorkMem_0022);
                            cam_node = cur_group->node;
                            dx = pos_x - cam_node->pos.x;
                            pos_y += min_y;
                            height = bounds_info->max_y - min_y;
                            dz = pos_z - cam_node->pos.z;
                            radius = bounds_info->radius;
                            if (Cvl_Sqrtf((dx * dx) + (dz * dz)) < radius) {
                                entry->cull_flags |= CVL_CULL_VISIBLE;
                            }
                            gWorkMem_0029 += 1;
                        }
                    } else if (node->draw_flags & CVL_DRAW_FLAG_FORCE_VISIBLE) {
                        entry->cull_flags |= CVL_CULL_VISIBLE;
                    }
                }

                if (entry->cull_flags == 0) {
                    CvlCull_TestScreenFrustum(entry, pos_x, pos_y, pos_z, height, radius, plane_dist);
                }
            }

            if ((node->first_child != NULL) && (CoreMath_Math_0015(node->first_child) == NULL)) {
                return NULL;
            }
            if ((node->type_flags & CVL_NODE_FLAG_LIGHT_GROUP) && (node->prev_light != NULL)) {
                gWorkMem_0024 = CvlCull_SlotFromNode(node->prev_light);
            }
        }
        node = node->next_sibling;
    }

    return entries;
}

s32 CoreMath_Leaf_0016(void *lhs_arg, void *rhs_arg) {
    CvlCullEntry *lhs = lhs_arg;
    CvlCullEntry *rhs = rhs_arg;

    if (lhs->node->type_flags & CVL_NODE_FLAG_SORT_PRIORITY) {
        if (rhs->node->type_flags & CVL_NODE_FLAG_SORT_PRIORITY) {
            return (s32)(rhs->dist - lhs->dist);
        }
        return 1;
    }
    if (rhs->node->type_flags & CVL_NODE_FLAG_SORT_PRIORITY) {
        return -1;
    }
    return (s32)(lhs->dist - rhs->dist);
}

void CoreMath_Step_0017(void *head_arg) {
    CvlCullEntry *head = head_arg;
    CvlCullEntry *group = head->link.next_group;
    CvlCullEntry *cur;
    CvlCullEntry *next;
    CvlCullEntry *prev;
    CvlCullEntry *scan;

    while (group != NULL) {
        cur = group->next_item;
        while (cur != NULL) {
            next = cur->next_item;
            if (next == NULL) {
                break;
            }
            if (CoreMath_Leaf_0016(next, cur) < 0) {
                prev = group;
                cur->next_item = next->next_item;
                scan = group->next_item;
                while (CoreMath_Leaf_0016(scan, next) <= 0) {
                    prev = scan;
                    scan = scan->next_item;
                }
                next->next_item = scan;
                prev->next_item = next;
            } else {
                cur = cur->next_item;
            }
        }
        group = group->link.next_group;
    }
}

void CoreMath_Math_0018(void *head_arg) {
    CvlCullEntry *head = head_arg;
    CvlCullEntry *group = head->link.next_group;
    void *active_light = NULL;
    f64 min_extra;
    CvlCullEntry *item;
    f32 group_dist;
    void *item_light;

    if (group == NULL) {
        return;
    }

    min_extra = gStaticData_0549;
    do {
        if (group->node->first_child != NULL) {
            CoreMath_Leaf_0007(group->node);
        }

        item = group->next_item;
        group_dist = group->dist;
        while (item != NULL) {
            if (CvlCull_ShouldRenderItem(group, item, group_dist, min_extra)) {
                item_light = item->link.light_node;
                if (active_light != item_light) {
                    active_light = item_light;
                    CoreMath_Step_0008(item_light);
                }
                CoreMath_Step_0014(item->node, NULL);
            }
            item = item->next_item;
        }
        group = group->link.next_group;
    } while (group != NULL);
}

void CoreMath_Step_0019(s32 root_arg) {
    CvlArgPtr root;
    void *cull_head;

    root.ptr = NULL;
    root.s32_val = root_arg;
    cull_head = CoreMath_Math_0015(NULL);
    if (CoreMath_Math_0015(root.ptr) != NULL) {
        CoreMath_Step_0017(cull_head);
        CoreMath_Math_0018(cull_head);
        return;
    }
    CoreMath_Step_0011(root.ptr);
}

void * CoreMath_Math_0020(void *node_arg, void *stream_arg, s32 mask_arg, void *count_arg) {
    CvlRenderNode *node = node_arg;
    CvlScaleKeyFrame *frame = stream_arg;
    s32 *repeat_count = count_arg;
    u32 mask = mask_arg & 0xFFFF;
    f64 scale_unit;
    s32 remaining;
    s32 y_signed;
    f32 y_float;
    u32 word1;

    if (node != NULL) {
        scale_unit = gStaticData_0550;
        do {
            if (!(node->type_flags & CVL_NODE_FLAG_SKIP_SCALE) &&
                ((mask == 0) || (node->draw_flags & mask))) {
                remaining = *repeat_count;
                *repeat_count = remaining - 1;
                if (remaining == 0) {
                    node->target_or_scale.x = (f32)(frame->word0 >> 12) * scale_unit;
                    y_signed = ((s32)((u32)frame->word0 << 20) >> 12) | (frame->word1 >> 24);
                    y_float = (f32)y_signed;
                    if (y_signed < 0) {
                        y_float += 4294967296.0f;
                    }
                    word1 = frame->word1;
                    frame++;
                    node->target_or_scale.y = y_float * scale_unit;
                    node->target_or_scale.z = (f32)((s32)(word1 << 8) >> 12) * scale_unit;
                    *repeat_count = word1 & 0xF;
                } else {
                    node->target_or_scale.z = 1.0f;
                    node->target_or_scale.y = 1.0f;
                    node->target_or_scale.x = 1.0f;
                }
            }
            if (node->first_child != NULL) {
                frame = CoreMath_Math_0020(node->first_child, frame, mask & 0xFFFF, repeat_count);
            }
            if (node->type_flags & CVL_NODE_FLAG_STOP_SIBLINGS) {
                break;
            }
            node = node->next_sibling;
        } while (node != NULL);
    }
    return frame;
}
