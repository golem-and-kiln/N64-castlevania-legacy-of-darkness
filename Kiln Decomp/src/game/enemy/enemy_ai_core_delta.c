/* Spatial BVH collision queries and bounding-volume traversal for enemy hit detection. */

#include <string.h>
#include "game_api.h"
#include "enemy/enemy_ai_core_delta.h"

static s32 EnemyCore_BoxesOverlap(const EnemyBvhBox *a, const EnemyBvhBox *b) {
    if ((b->max[1] < a->min[1]) || (a->max[1] < b->min[1]) ||
        (b->max[0] < a->min[0]) || (a->max[0] < b->min[0]) ||
        (b->max[2] < a->min[2]) || (a->max[2] < b->min[2])) {
        return 0;
    }
    return 1;
}

static void EnemyCore_ScaleHitResult(EnemyHitResult *result, f32 scale) {
    s32 axis;

    if (result->active != 0) {
        result->distance *= scale;
        for (axis = 0; axis < 3; axis++) {
            result->pos[axis] *= scale;
        }
    }
}

static void EnemyCore_SortHitPair(EnemyHitResult *pair) {
    EnemyHitResult scratch;

    if ((pair[0].active != 0) && (pair[1].active != 0) &&
        (pair[1].distance < pair[0].distance)) {
        CoreObj_Leaf_0011(&pair[0], &scratch, sizeof(EnemyHitResult));
        CoreObj_Leaf_0011(&pair[1], &pair[0], sizeof(EnemyHitResult));
        CoreObj_Leaf_0011(&scratch, &pair[1], sizeof(EnemyHitResult));
    }
}

void * EnemyCore_Math_0045(void *pos_ptr, f32 min_y, f32 max_y, f32 radius) {
    EnemySceneContext *scene_ctx = NULL;
    EnemyHitObjectListNode *list_node = NULL;
    EnemyHitState *hit_state = NULL;
    f32 *in_pos = pos_ptr;
    f32 scaled_pos[3];
    f32 scaled_min_y;
    f32 scaled_max_y;
    f32 upper_y;
    f32 lower_y;
    s32 i;
    s32 obj_index;

    memcpy(&scene_ctx, &gWorkMem_0337, sizeof(scene_ctx));
    EnemyCore_Leaf_0059(&gWorkMem_0347, scene_ctx->context_id);
    if (radius == 0.0f) {
        return NULL;
    }

    for (i = 0; i < 3; i++) {
        scaled_pos[i] = in_pos[i] * 10.0f;
    }

    scaled_min_y = min_y * 10.0f;
    scaled_max_y = max_y * 10.0f;
    if (scaled_min_y < scaled_max_y) {
        upper_y = scaled_max_y;
        lower_y = scaled_min_y;
    } else {
        upper_y = scaled_min_y;
        lower_y = scaled_max_y;
    }

    EnemyCore_Leaf_0060(scaled_pos, upper_y, lower_y, radius * 10.0f);
    EnemyCore_Math_0050(scene_ctx->bvh_a, scene_ctx->param_a);
    EnemyCore_Math_0050(scene_ctx->bvh_b, scene_ctx->param_b);
    EnemyCore_Math_0050(scene_ctx->bvh_c, scene_ctx->param_c);

    for (i = 0; i < scene_ctx->extra_count; i++) {
        EnemyCore_Math_0050(scene_ctx->extra_bvhs[i], scene_ctx->extra_params[i]);
    }

    memcpy(&list_node, &gWorkMem_0318, sizeof(list_node));
    memcpy(&hit_state, &gWorkMem_0348, sizeof(hit_state));
    obj_index = 0;
    while (list_node != NULL) {
        EnemyHitObject *obj = list_node->obj;
        if (obj != NULL) {
            EnemyHitFigureNode *fig = obj->hit_fig;
            if (fig != NULL) {
                s32 kind = obj->kind_id & 0x7FF;
                s32 use_rot = 1;
                s32 obj_handle = 0;

                memcpy(&obj_handle, &obj, sizeof(obj_handle));
                hit_state->current_index = obj_index;
                hit_state->current_obj = obj_handle;
                if ((kind >= 0x282) && (kind < 0x285)) {
                    use_rot = 0;
                }

                EnemyCore_Math_0048(fig, 0, use_rot);
                if (fig->first_child != NULL) {
                    if (fig->flags & CVL_FLAG_HIGH_BIT16) {
                        EnemyCore_Step_0046(fig->first_child, use_rot);
                    } else {
                        EnemyCore_Step_0047(fig->first_child, use_rot);
                    }
                }
            }
        }
        list_node = list_node->next;
        obj_index++;
    }

    for (i = 0; i < 2; i++) {
        EnemyCore_ScaleHitResult(&hit_state->group1[i], kFloatConst_0107);
        EnemyCore_ScaleHitResult(&hit_state->group2[i], kFloatConst_0107);
    }

    EnemyCore_SortHitPair(hit_state->group1);
    EnemyCore_SortHitPair(hit_state->group2);
    return hit_state;
}

s32 EnemyCore_Step_0046(void *node_ptr, s32 use_rot) {
    EnemyHitFigureNode *node = node_ptr;

    while (node != NULL) {
        EnemyCore_Math_0048(node, 1, use_rot);
        if (node->first_child != NULL) {
            EnemyCore_Step_0046(node->first_child, use_rot);
        }
        if ((node->next_sibling == NULL) || (node->type_id & 0x800)) {
            break;
        }
        node = node->next_sibling;
    }
    return 0;
}

s32 EnemyCore_Step_0047(void *node_ptr, s32 use_rot) {
    EnemyHitFigureNode *node = node_ptr;

    while (node != NULL) {
        EnemyCore_Math_0048(node, 0, use_rot);
        if (node->first_child != NULL) {
            EnemyCore_Step_0047(node->first_child, use_rot);
        }
        if ((node->next_sibling == NULL) || (node->type_id & 0x800)) {
            break;
        }
        node = node->next_sibling;
    }
    return 0;
}

void EnemyCore_Math_0048(void *node_ptr, s32 use_world_xform, s32 use_rot) {
    EnemyHitFigureNode *node = node_ptr;
    EnemySceneContext *scene_ctx = NULL;
    EnemyHitState *hit_state = NULL;
    EnemyHitObjectMeta *meta = node->meta;
    EnemyHitTarget *target;
    EnemyHitQuery query;
    f32 pos_f[3];
    Vec3f scratch_vec;
    u16 part_id;
    u16 slot_id;
    s32 i;

    memcpy(&scene_ctx, &gWorkMem_0337, sizeof(scene_ctx));
    if ((meta == NULL) || !(node->type_id & 1)) {
        return;
    }

    part_id = meta->part_id;
    if (part_id == 0) {
        return;
    }

    slot_id = scene_ctx->slot_map[part_id - 1].mapped_id;
    if (slot_id == CVL_ID_NONE) {
        return;
    }

    memcpy(&hit_state, &gWorkMem_0348, sizeof(hit_state));
    target = &hit_state->targets[slot_id];

    if (use_world_xform == 0) {
        pos_f[0] = node->pos.x;
        pos_f[1] = node->pos.y;
        pos_f[2] = node->pos.z;
        query.rot.x = node->rot.x;
        query.rot.y = node->rot.y;
        query.rot.z = node->rot.z;
    } else {
        WorldMech_Math_0179(node->xform_data, pos_f, &query.rot, &scratch_vec);
    }

    if (use_rot == 0) {
        query.rot.z = 0;
        query.rot.x = 0;
    }

    query.pos.x = (s16)(pos_f[0] * 10.0f);
    query.pos.y = (s16)(pos_f[1] * 10.0f);
    query.pos.z = (s16)(pos_f[2] * 10.0f);
    query.slot_id = slot_id;
    query.active_flag = 1;

    if ((query.rot.x == 0) && (query.rot.z == 0)) {
        if (target->info != NULL) {
            EnemyCore_Math_0061(&query, hit_state->current_obj);
            if (EnemyCore_BoxesOverlap(&target->bounds, &hit_state->sub_bounds)) {
                EnemyCore_Math_0052(&query, target);
            }
        }
    } else {
        EnemyHitEntrySlot *slots = NULL;
        EnemyHitQuery *entry_query = NULL;
        s32 slot_count = 0;

        memcpy(&slot_count, &gWorkMem_0338, sizeof(slot_count));
        memcpy(&slots, &gWorkMem_0340, sizeof(slots));
        for (i = 0; i < slot_count; i++) {
            if (hit_state->current_index == slots[i].index) {
                entry_query = &slots[i].entry->query;
                target = &slots[i].entry->target;
                break;
            }
        }

        if ((i != slot_count) && (target->info != NULL)) {
            EnemyCore_Math_0061(entry_query, hit_state->current_obj);
            if (EnemyCore_BoxesOverlap(&target->bounds, &hit_state->sub_bounds)) {
                EnemyCore_Math_0053(entry_query, target);
            }
        }
    }
}

void EnemyCore_Leaf_0049(s32 unused) {
    (void)unused;
}

void EnemyCore_Math_0050(void *bvh_ptr, s32 node_array) {
    EnemyBvhRoot *bvh = bvh_ptr;
    EnemyHitState *hit_state = NULL;
    void *box_raw = &kFloatConst_0273;
    void *buf_ptr = &gWorkMem_0335;
    s32 zero = 0;
    s32 count = 0;
    s32 i;

    if (bvh == NULL) {
        return;
    }

    memcpy(&hit_state, &gWorkMem_0348, sizeof(hit_state));
    if (!EnemyCore_BoxesOverlap(&bvh->bounds, &hit_state->query_bounds)) {
        return;
    }

    EnemyCore_Leaf_0006(box_raw, &bvh->bounds);
    memcpy(&gWorkMem_0343, &zero, sizeof(gWorkMem_0343));
    memcpy(&gStaticData_1584, &buf_ptr, sizeof(gStaticData_1584));
    CoreObj_Leaf_0010(&gWorkMem_0349, (u32)bvh->clear_size);
    memcpy(&gWorkMem_0345, &node_array, sizeof(gWorkMem_0345));
    EnemyCore_Math_0051(0);

    memcpy(&count, &gWorkMem_0343, sizeof(count));
    for (i = 0; i < count; i++) {
        s16 *idx_list = NULL;
        EnemyHitQuery *query;
        EnemyHitTarget *target;

        memcpy(&idx_list, &gStaticData_1584, sizeof(idx_list));
        query = &bvh->queries[idx_list[i]];
        if (query->active_flag == 0) {
            target = &hit_state->targets[query->slot_id];
            if ((target->info != NULL) &&
                EnemyCore_BoxesOverlap(&query->bounds, &hit_state->query_bounds)) {
                EnemyCore_Math_0061(query, 0);
                EnemyCore_Math_0052(query, target);
            }
        }
        memcpy(&count, &gWorkMem_0343, sizeof(count));
    }

    memcpy(&gStaticData_1584, &buf_ptr, sizeof(gStaticData_1584));
}

void * EnemyCore_Math_0051(s16 node_idx) {
    EnemyHitState *hit_state = NULL;
    void *box_raw = &kFloatConst_0273;
    EnemyBvhBox *box = box_raw;
    EnemyBvhNode *nodes = NULL;
    EnemyBvhNode *node;

    memcpy(&hit_state, &gWorkMem_0348, sizeof(hit_state));
    if (!EnemyCore_BoxesOverlap(box, &hit_state->query_bounds)) {
        return NULL;
    }

    memcpy(&nodes, &gWorkMem_0345, sizeof(nodes));
    node = &nodes[node_idx];

    if (node->axis == -1) {
        void *visited_raw = &gWorkMem_0349;
        u8 *visited = visited_raw;
        s16 *out_list = NULL;
        s16 *indices = node->data.indices;
        s32 out_count = 0;
        s32 i;

        memcpy(&out_list, &gStaticData_1584, sizeof(out_list));
        for (i = 0; i < node->value; i++) {
            s16 idx = indices[i];

            if (visited[idx] == 0) {
                visited[idx] = 1;
                memcpy(&out_count, &gWorkMem_0343, sizeof(out_count));
                out_list[out_count] = idx;
                out_count++;
                memcpy(&gWorkMem_0343, &out_count, sizeof(gWorkMem_0343));
            }
        }
    } else {
        s32 axis = node->axis;
        f32 split = (f32)node->value;
        f32 saved_min = box->min[axis];
        f32 saved_max;

        box->min[axis] = split;
        EnemyCore_Math_0051(node->data.children.left);
        box->min[axis] = saved_min;

        saved_max = box->max[axis];
        box->max[axis] = split;
        EnemyCore_Math_0051(node->data.children.right);
        box->max[axis] = saved_max;
    }

    return NULL;
}

void * EnemyCore_Math_0052(void *query_ptr, void *target_ptr) {
    EnemyHitTarget *target = target_ptr;
    EnemyHitState *hit_state = NULL;
    void *buf_ptr = &gWorkMem_0336;
    s32 zero = 0;

    (void)query_ptr;
    memcpy(&hit_state, &gWorkMem_0348, sizeof(hit_state));
    hit_state->cur_bounds = target->bounds;
    hit_state->cur_hit_data = target->info->hit_data;

    memcpy(&gWorkMem_0344, &zero, sizeof(gWorkMem_0344));
    memcpy(gStaticData_1585, &buf_ptr, sizeof(buf_ptr));
    CoreObj_Leaf_0010(&gWorkMem_0350, (u32)(s32)target->info->clear_size);
    memcpy(&gWorkMem_0346, &target->bvh_nodes, sizeof(gWorkMem_0346));
    EnemyCore_Math_0054(0);
    EnemyCore_Math_0055();
    memcpy(gStaticData_1585, &buf_ptr, sizeof(buf_ptr));
    return NULL;
}

void EnemyCore_Math_0053(void *query_ptr, void *target_ptr) {
    EnemyHitTarget *target = target_ptr;
    EnemyHitState *hit_state = NULL;
    s32 count;

    (void)query_ptr;
    memcpy(&hit_state, &gWorkMem_0348, sizeof(hit_state));
    hit_state->cur_bounds = target->bounds;
    hit_state->cur_hit_data = target->info->hit_data;

    count = (s32)target->info->clear_size;
    if (count != 0) {
        void *alt_buf = &gWorkMem_0351;
        void *default_buf = &gWorkMem_0336;

        memcpy(&gWorkMem_0344, &count, sizeof(gWorkMem_0344));
        memcpy(gStaticData_1585, &alt_buf, sizeof(alt_buf));
        EnemyCore_Math_0055();
        memcpy(gStaticData_1585, &default_buf, sizeof(default_buf));
    }
}

void EnemyCore_Math_0054(s16 node_idx) {
    EnemyHitState *hit_state = NULL;
    EnemyBvhNode *nodes = NULL;
    EnemyBvhNode *node;

    memcpy(&hit_state, &gWorkMem_0348, sizeof(hit_state));
    if (!EnemyCore_BoxesOverlap(&hit_state->cur_bounds, &hit_state->sub_bounds)) {
        return;
    }

    memcpy(&nodes, &gWorkMem_0346, sizeof(nodes));
    node = &nodes[node_idx];

    if (node->axis == -1) {
        void *visited_raw = &gWorkMem_0350;
        u8 *visited = visited_raw;
        s16 *out_list = NULL;
        s16 *indices = node->data.indices;
        s32 out_count = 0;
        s32 i;

        memcpy(&out_list, gStaticData_1585, sizeof(out_list));
        for (i = 0; i < node->value; i++) {
            s16 idx = indices[i];

            if (visited[idx] == 0) {
                visited[idx] = 1;
                memcpy(&out_count, &gWorkMem_0344, sizeof(out_count));
                out_list[out_count] = idx;
                out_count++;
                memcpy(&gWorkMem_0344, &out_count, sizeof(gWorkMem_0344));
            }
        }
    } else {
        s32 axis = node->axis;
        f32 split = (f32)node->value;
        f32 saved_min = hit_state->cur_bounds.min[axis];
        f32 saved_max;

        hit_state->cur_bounds.min[axis] = split;
        EnemyCore_Math_0054(node->data.children.left);
        hit_state->cur_bounds.min[axis] = saved_min;

        saved_max = hit_state->cur_bounds.max[axis];
        hit_state->cur_bounds.max[axis] = split;
        EnemyCore_Math_0054(node->data.children.right);
        hit_state->cur_bounds.max[axis] = saved_max;
    }
}
