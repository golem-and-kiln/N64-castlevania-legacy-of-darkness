/* Villa mirror reflection rendering, matrix reflection, and mirrored scene graph management. */

#include "game_api.h"
#include "stages/stage_villa_mirror_beta.h"

static u32 s_villa_mirror_zero_bounds[4] = { 0, 0, 0, 0 };

static void stage_villa_mirror_dispatch_substate(VillaMirrorObj *obj, u8 fn_idx) {
    switch (fn_idx) {
    case VILLA_MIRROR_STATE_SETUP_PLANE:
        StageVillaMirror_Math_0062(obj);
        break;
    case VILLA_MIRROR_STATE_ALLOC_ROOT:
        StageVillaMirror_Step_0063(obj);
        break;
    case VILLA_MIRROR_STATE_BUILD_SCENE:
        StageVillaMirror_Step_0064(obj);
        break;
    case VILLA_MIRROR_STATE_CLEANUP: {
        s32 obj_bits = 0;
        memcpy(&obj_bits, &obj, sizeof(obj_bits) < sizeof(obj) ? sizeof(obj_bits) : sizeof(obj));
        Archive_Leaf_0014(obj_bits);
        break;
    }
    default:
        break;
    }
}

static void stage_villa_mirror_link_special_child(VillaMirrorFigNode *mirrored_fig,
                                                  VillaMirrorFigNode *ref_fig,
                                                  s32 use_two_siblings) {
    VillaMirrorFigNode *node;

    mirrored_fig->flags = (u16)(mirrored_fig->flags & 0xDFFFU);
    node = ref_fig->first_child->first_child->first_child->next_sibling;
    if (use_two_siblings) {
        node = node->next_sibling;
    }
    mirrored_fig->owner_link = node->first_child->first_child;
}

static void stage_villa_mirror_attach_child_list(VillaMirrorObj *mirror_obj,
                                                   VillaMirrorFigNode *src_fig,
                                                   VillaMirrorFigNode *mirrored_fig) {
    StageVillaMirror_Step_0069(&mirror_obj->plane, src_fig, mirrored_fig);
    if (mirrored_fig->first_child != NULL) {
        void (*cb_fn)(void *, s32, s32) = CoreObj_Leaf_0140;
        void *cb_ptr = NULL;

        memcpy(&cb_ptr, &cb_fn, sizeof(cb_ptr) < sizeof(cb_fn) ? sizeof(cb_ptr) : sizeof(cb_fn));
        CoreObj_Leaf_0115(mirrored_fig->first_child, cb_ptr, 0, 0);
    }
    CoreObj_Leaf_0127(mirrored_fig, mirror_obj->mirror_root);
}

void *StageVillaMirror_Leaf_0053(void *obj_ptr) {
    VillaMirrorObj *obj = obj_ptr;
    s16 depth = (s16)(obj->state_depth + 1);
    u8 *state_pair;

    obj->state_depth = depth;
    state_pair = &obj->state_stack[depth * 2];
    state_pair[0] = (u8)(state_pair[0] + 1);
    switch (state_pair[1]) {
    case VILLA_MIRROR_BACKDROP_INIT:
        StageVillaMirror_Step_0054(obj);
        break;
    case VILLA_MIRROR_BACKDROP_UPDATE:
        StageVillaMirror_Step_0055(obj);
        break;
    default:
        break;
    }
    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void StageVillaMirror_Step_0054(void *obj_ptr) {
    VillaMirrorObj *obj = obj_ptr;
    void *work_ptr = NULL;
    VillaMirrorBackdrop *backdrop;
    CvlGameState *gs = &gGameState;
    u32 env_word_2b0c = 0;
    u32 env_word_007c = 0;
    u16 flags;

    memcpy(&work_ptr, gWorkMem_0321, sizeof(work_ptr));
    backdrop = CoreObj_Math_0131(0x10, work_ptr);
    obj->figure = backdrop;
    if (backdrop == NULL) {
        obj->callback(obj);
        return;
    }

    flags = (u16)(backdrop->flags | 0x800U);
    backdrop->flags = flags;
    backdrop->draw_list = CVL_SEG06_OFF_005950;
    backdrop->flags = (u16)(flags | 0x100U);
    backdrop->env_param_40 = gs->state_field_2B18;
    memcpy(&env_word_2b0c, &gs->state_field_2B0C, sizeof(env_word_2b0c));
    memcpy(&env_word_007c, &gs->state_field_007C, sizeof(env_word_007c));
    backdrop->env_word_18 = env_word_2b0c;
    backdrop->env_word_24 = env_word_007c;

    WorldGen_Leaf_0036(obj, backdrop);
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

s32 StageVillaMirror_Step_0055(void *obj_ptr) {
    VillaMirrorObj *obj = obj_ptr;
    VillaMirrorBackdrop *backdrop = obj->figure;
    CvlGameState *gs = &gGameState;
    u32 env_word_2b0c = 0;
    u32 env_word_007c = 0;

    if (WorldGen_Step_0034(obj, &obj->params->anchor) != 0) {
        obj->callback(obj);
        return 0;
    }
    memcpy(&env_word_2b0c, &gs->state_field_2B0C, sizeof(env_word_2b0c));
    memcpy(&env_word_007c, &gs->state_field_007C, sizeof(env_word_007c));
    backdrop->env_word_18 = env_word_2b0c;
    backdrop->env_word_24 = env_word_007c;
    return 0;
}

void StageVillaMirror_Leaf_0056(void *plane_ptr, void *src_ptr, void *dst_ptr) {
    const VillaMirrorPlane *plane = plane_ptr;
    const Vec3f *src = src_ptr;
    Vec3f *dst = dst_ptr;
    f32 scale = (f32)((plane->d + ((plane->nx * src->x) + (plane->ny * src->y) + (plane->nz * src->z))) * -2.0);

    dst->x = (plane->nx * scale) + src->x;
    dst->y = (plane->ny * scale) + src->y;
    dst->z = (plane->nz * scale) + src->z;
}

void StageVillaMirror_Leaf_0057(void *plane_ptr, void *src_ptr, void *dst_ptr) {
    const VillaMirrorPlane *plane = plane_ptr;
    const Vec3f *src = src_ptr;
    Vec3f *dst = dst_ptr;
    f32 scale = (f32)(((src->z * plane->nz) + ((plane->nx * src->x) + (plane->ny * src->y))) * -2.0);

    dst->x = (plane->nx * scale) + src->x;
    dst->y = (plane->ny * scale) + src->y;
    dst->z = (plane->nz * scale) + src->z;
}

void StageVillaMirror_Math_0058(void *plane_ptr, void *src_ptr, void *dst_ptr) {
    VillaMirrorFigNode *src_fig = src_ptr;
    VillaMirrorFigNode *dst_fig = dst_ptr;
    VillaMirrorMatrix local_dst;
    VillaMirrorMatrix *src_mtx;
    VillaMirrorMatrix *dst_mtx;
    s16 mtx_idx = 0;
    u16 src_flags = src_fig->flags;

    memcpy(&mtx_idx, &gWorkMem_0414, sizeof(mtx_idx));

    if (src_flags & 0x8000U) {
        src_mtx = &src_fig->matrix;
        dst_mtx = &dst_fig->matrix;
    } else {
        void *scratch_mtx = &gWorkMem_0415;

        if (src_flags & 0x2000U) {
            s32 (*copy_fn)(void *, void *) = __osSdkHelper_057;
            copy_fn(scratch_mtx, src_fig->matrix_slots[mtx_idx]);
        } else {
            CoreMath_Step_0098(src_fig);
            src_fig->flags = (u16)(src_fig->flags & 0xDFFFU);
        }
        src_mtx = scratch_mtx;
        dst_mtx = &local_dst;
    }

    StageVillaMirror_Leaf_0057(plane_ptr, src_mtx->rows[0], dst_mtx->rows[0]);
    StageVillaMirror_Leaf_0057(plane_ptr, src_mtx->rows[1], dst_mtx->rows[1]);
    StageVillaMirror_Leaf_0057(plane_ptr, src_mtx->rows[2], dst_mtx->rows[2]);
    StageVillaMirror_Leaf_0056(plane_ptr, src_mtx->rows[3], dst_mtx->rows[3]);

    dst_mtx->rows[2][3] = 0.0f;
    dst_mtx->rows[1][3] = 0.0f;
    dst_mtx->rows[0][3] = 0.0f;
    dst_mtx->rows[3][3] = 1.0f;

    CoreMath_Leaf_0100(dst_mtx, dst_fig->matrix_slots[mtx_idx]);
    dst_fig->flags = (u16)(dst_fig->flags | 0x2000U);
    if (!(src_fig->flags & 0x8000U)) {
        dst_fig->world_pos.x = dst_mtx->rows[3][0];
        dst_fig->world_pos.y = dst_mtx->rows[3][1];
        dst_fig->world_pos.z = dst_mtx->rows[3][2];
    }
}

void *StageVillaMirror_Step_0059(void *mirror_ptr, void *target_ptr) {
    VillaMirrorObj *mirror_obj = mirror_ptr;
    VillaMirrorObj *target_obj = target_ptr;
    VillaMirrorFigNode *src_fig = target_obj->figure;
    s16 kind = (s16)(target_obj->kind_id & 0x7FF);
    u32 *flag_ptr = NULL;
    void *mirrored;
    VillaMirrorFigNode *mirrored_fig;
    u32 mirrored_addr = 0;

    memcpy(&flag_ptr, &gWorkMem_0462, sizeof(flag_ptr) < sizeof(gWorkMem_0462) ? sizeof(flag_ptr) : sizeof(gWorkMem_0462));

    if (kind == 0x8D || kind == 0x90 || kind == 0x96 ||
        (kind == 0x93 && ((*flag_ptr & 0x800000U) == 0))) {
        if (src_fig->type_id < 0) {
            src_fig->type_id = (s16)(src_fig->type_id & 0x7FFF);
        }
    }

    mirrored = StageVillaMirror_Step_0067(src_fig);
    memcpy(&mirrored_addr, &mirrored, sizeof(mirrored_addr) < sizeof(mirrored) ? sizeof(mirrored_addr) : sizeof(mirrored));
    if ((mirrored_addr >> 28) != 8) {
        return mirrored;
    }

    mirrored_fig = mirrored;
    stage_villa_mirror_attach_child_list(mirror_obj, src_fig, mirrored_fig);

    if (kind == 0x8D || kind == 0x90 || kind == 0x93 || kind == 0x96 || kind == 0xF7) {
        void *static_ptr = &gStaticData_0055;
        u32 static_addr = 0;

        memcpy(&static_addr, &static_ptr, sizeof(static_addr) < sizeof(static_ptr) ? sizeof(static_addr) : sizeof(static_ptr));
        mirrored_fig->asset_offset = static_addr & 0xFFFFFFU;
    }
    return mirrored_fig;
}

s32 StageVillaMirror_Step_0060(void *mirror_ptr, void *root_ptr) {
    VillaMirrorObj *mirror_obj = mirror_ptr;
    VillaMirrorObj *root = root_ptr;
    VillaMirrorObj *cur = root;
    VillaMirrorObj *next;
    VillaMirrorFigNode *ref_fig = NULL;
    void *player_obj = NULL;

    if (root->next_sibling == NULL) {
        return 0;
    }

    memcpy(&player_obj, &gGameState.state_field_295C,
           sizeof(player_obj) < sizeof(gGameState.state_field_295C) ? sizeof(player_obj) : sizeof(gGameState.state_field_295C));

    next = cur->next_sibling;
    while (1) {
        s32 from_child = 0;
        VillaMirrorFigNode *fig;
        s16 kind;
        void *res = NULL;
        u32 res_addr = 0;

        if (next == NULL) {
            next = cur->first_child;
            if (next == NULL) {
                while (cur != root) {
                    VillaMirrorObj *parent = cur->parent;
                    if (parent == NULL) {
                        return 0;
                    }
                    cur = parent;
                    if (parent == root) {
                        return 0;
                    }
                    next = cur->first_child;
                    if (next != NULL) {
                        break;
                    }
                }
                if (next == NULL) {
                    return 0;
                }
            }
            from_child = 1;
        }

        cur = next;
        fig = cur->figure;
        if (fig == NULL || (fig->type_id & 0x1C) == 0) {
            next = cur->next_sibling;
            continue;
        }

        kind = (s16)(cur->kind_id & 0x7FF);
        if (kind >= 0x98 && kind <= 0xA2) {
            next = cur->next_sibling;
            continue;
        }

        if (!from_child) {
            if (kind == 0x90) {
                VillaMirrorActorWork *actor_work = NULL;
                s32 i;

                memcpy(&actor_work, &gGameState.state_field_2968,
                       sizeof(actor_work) < sizeof(gGameState.state_field_2968) ? sizeof(actor_work) : sizeof(gGameState.state_field_2968));
                res = StageVillaMirror_Step_0059(mirror_obj, cur);
                for (i = 0; res != NULL && i < 2; i++) {
                    res = StageVillaMirror_Step_0059(mirror_obj, actor_work->extra_slots[i].obj);
                }
            } else {
                res = StageVillaMirror_Step_0059(mirror_obj, cur);
                memcpy(&res_addr, &res, sizeof(res_addr) < sizeof(res) ? sizeof(res_addr) : sizeof(res));
                if ((res_addr >> 28) == 8 && cur == player_obj) {
                    ref_fig = res;
                }
            }
        } else if (kind == 0x8E) {
            res = StageVillaMirror_Step_0059(mirror_obj, cur);
            memcpy(&res_addr, &res, sizeof(res_addr) < sizeof(res) ? sizeof(res_addr) : sizeof(res));
            if (cur->state_stack[1] == 1 && (res_addr >> 28) == 8 && ref_fig != NULL) {
                stage_villa_mirror_link_special_child(res, ref_fig, 1);
            }
        } else if (kind == 0x97) {
            res = StageVillaMirror_Step_0059(mirror_obj, cur);
            memcpy(&res_addr, &res, sizeof(res_addr) < sizeof(res) ? sizeof(res_addr) : sizeof(res));
            if (cur->state_stack[1] == 0 && (res_addr >> 28) == 8 && ref_fig != NULL) {
                stage_villa_mirror_link_special_child(res, ref_fig, 1);
            } else if (cur->state_stack[1] == 1 && (res_addr >> 28) == 8 && ref_fig != NULL) {
                stage_villa_mirror_link_special_child(res, ref_fig, 0);
            }
        } else {
            res = StageVillaMirror_Step_0059(mirror_obj, cur);
            memcpy(&res_addr, &res, sizeof(res_addr) < sizeof(res) ? sizeof(res_addr) : sizeof(res));
            if ((res_addr >> 28) == 8 && cur == player_obj) {
                ref_fig = res;
            }
        }

        if (res == NULL) {
            break;
        }
        next = cur->next_sibling;
    }
    return 0;
}

void *StageVillaMirror_Step_0061(void *obj_ptr) {
    VillaMirrorObj *obj = obj_ptr;
    s16 depth = (s16)(obj->state_depth + 1);
    u8 *state_pair;

    obj->state_depth = depth;
    state_pair = &obj->state_stack[depth * 2];
    state_pair[0] = (u8)(state_pair[0] + 1);
    stage_villa_mirror_dispatch_substate(obj, state_pair[1]);
    obj->state_depth = (s16)(obj->state_depth - 1);

    if (WorldGen_Step_0034(obj, s_villa_mirror_zero_bounds) != 0) {
        obj->callback(obj);
    }
    return NULL;
}

void *StageVillaMirror_Math_0062(void *obj_ptr) {
    VillaMirrorObj *obj = obj_ptr;
    VillaMirrorParams *params = obj->params;
    u8 *state_pair;

    if (params != NULL) {
        obj->plane.ny = 0.0f;
        obj->plane.nx = (f32)params->nx / 32768.0f;
        obj->plane.nz = (f32)params->nz / 32768.0f;
        obj->plane.d = (f32)params->dist;
    } else {
        obj->plane.nx = 1.0f;
    }

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    state_pair = &obj->state_stack[obj->state_depth * 2];
    state_pair[0] = (u8)(state_pair[0] + 1);
    stage_villa_mirror_dispatch_substate(obj, state_pair[1]);
    return NULL;
}

void *StageVillaMirror_Step_0063(void *obj_ptr) {
    VillaMirrorObj *obj = obj_ptr;
    void *pool_data = NULL;

    if (obj->mirror_root != NULL) {
        CoreObj_Step_0117(obj->mirror_root, 0);
        obj->mirror_root = NULL;
    }

    memcpy(&pool_data, gStaticData_1622, sizeof(pool_data));
    obj->mirror_root = CoreObj_Math_0131(0x400, pool_data);
    if (obj->mirror_root != NULL) {
        u8 *state_pair;

        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        state_pair = &obj->state_stack[obj->state_depth * 2];
        state_pair[0] = (u8)(state_pair[0] + 1);
        stage_villa_mirror_dispatch_substate(obj, state_pair[1]);
    }
    return NULL;
}

void StageVillaMirror_Step_0064(void *obj_ptr) {
    VillaMirrorObj *obj = obj_ptr;
    VillaMirrorObj list_root;
    void *head_obj = NULL;
    VillaMirrorObj *cur_obj = NULL;
    VillaMirrorObj *arena_end = NULL;
    void *player_obj = NULL;
    s32 *pool_count = NULL;
    VillaMirrorPoolEntry *pool_entries = NULL;
    s32 i;

    memcpy(&head_obj, &gWorkMem_0451, sizeof(head_obj) < sizeof(gWorkMem_0451) ? sizeof(head_obj) : sizeof(gWorkMem_0451));
    list_root.first_child = NULL;
    list_root.parent = NULL;
    list_root.next_sibling = head_obj;
    StageVillaMirror_Step_0060(obj, &list_root);

    memcpy(&cur_obj, gArenaStartAddr, sizeof(cur_obj));
    memcpy(&arena_end, &gWorkMem_0001, sizeof(arena_end) < sizeof(gWorkMem_0001) ? sizeof(arena_end) : sizeof(gWorkMem_0001));
    while (cur_obj < arena_end) {
        if (cur_obj->kind_id != 0) {
            s16 kind = (s16)(cur_obj->kind_id & 0x7FF);

            if (cur_obj->figure != NULL && (kind == 0x27 || kind == 0xF7 || kind == 0x1D9)) {
                if (StageVillaMirror_Step_0059(obj, cur_obj) == NULL) {
                    break;
                }
            }
        }
        cur_obj++;
        memcpy(&arena_end, &gWorkMem_0001, sizeof(arena_end) < sizeof(gWorkMem_0001) ? sizeof(arena_end) : sizeof(gWorkMem_0001));
    }

    memcpy(&player_obj, &gWorkMem_0456, sizeof(player_obj) < sizeof(gWorkMem_0456) ? sizeof(player_obj) : sizeof(gWorkMem_0456));
    StageVillaMirror_Step_0059(obj, player_obj);

    memcpy(&pool_count, &gPoolObjectCountPtr, sizeof(pool_count) < sizeof(gPoolObjectCountPtr) ? sizeof(pool_count) : sizeof(gPoolObjectCountPtr));
    memcpy(&pool_entries, &gPoolObjectBasePtr, sizeof(pool_entries) < sizeof(gPoolObjectBasePtr) ? sizeof(pool_entries) : sizeof(gPoolObjectBasePtr));
    for (i = 0; i < *pool_count; i++) {
        VillaMirrorPoolEntry *entry = &pool_entries[i];

        if ((entry->flags & 0x80000000U) != 0 &&
            (entry->flags & 0x80000U) == 0 &&
            (entry->attributes & 0x100000U) != 0) {
            void *src_fig = UiSprite_Step_0160(entry);

            if (src_fig != NULL) {
                void *mirrored = StageVillaMirror_Step_0067(src_fig);
                u32 mirrored_addr = 0;

                memcpy(&mirrored_addr, &mirrored, sizeof(mirrored_addr) < sizeof(mirrored) ? sizeof(mirrored_addr) : sizeof(mirrored));
                if ((mirrored_addr >> 28) == 8) {
                    stage_villa_mirror_attach_child_list(obj, src_fig, mirrored);
                }
            }
        }
    }

    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
}

void *StageVillaMirror_Step_0065(void *fig_ptr) {
    VillaMirrorFigNode *src = fig_ptr;
    VillaMirrorFigNode *dst = CoreObj_Step_0122((s32)(src->type_id | 0x2000));
    void *saved_slots[3];
    s16 saved_type_id;

    if (dst == NULL) {
        return NULL;
    }

    saved_type_id = dst->type_id;
    CoreObj_Leaf_0011(dst->matrix_slots, saved_slots, sizeof(saved_slots));
    CoreObj_Leaf_0011(src, dst, sizeof(VillaMirrorFigNode));
    dst->flags = (u16)(dst->flags & 0xFFEFU);
    dst->type_id = saved_type_id;
    CoreObj_Leaf_0011(saved_slots, dst->matrix_slots, sizeof(saved_slots));
    dst->draw_data = NULL;
    dst->first_child = NULL;
    dst->next_sibling = NULL;
    dst->owner_link = NULL;
    dst->parent = NULL;
    dst->source_fig = src;
    return dst;
}

s32 StageVillaMirror_Step_0066(void *fig_ptr, void *err_ptr) {
    VillaMirrorFigNode *src_root = fig_ptr;
    s32 *err_out = err_ptr;
    VillaMirrorFigNode *clone_root;
    VillaMirrorFigNode *src_cur;
    VillaMirrorFigNode *dst_cur;
    s32 ret = 0;

    if (src_root->type_id <= 0) {
        return -1;
    }

    clone_root = StageVillaMirror_Step_0065(src_root);
    if (clone_root == NULL || src_root->first_child == NULL) {
        memcpy(&ret, &clone_root, sizeof(ret) < sizeof(clone_root) ? sizeof(ret) : sizeof(clone_root));
        return ret;
    }

    src_cur = src_root;
    dst_cur = clone_root;
    while (1) {
        VillaMirrorFigNode *next_src = src_cur->first_child;
        s32 attach_to_parent = 0;
        VillaMirrorFigNode *new_node;
        VillaMirrorFigNode *attach_target;

        if (next_src == NULL) {
            next_src = src_cur->next_sibling;
            if (next_src == NULL) {
                while (src_cur != src_root) {
                    VillaMirrorFigNode *parent = src_cur->parent;

                    src_cur = parent;
                    if (parent == NULL) {
                        next_src = NULL;
                        break;
                    }
                    dst_cur = dst_cur->parent;
                    if (parent == src_root) {
                        next_src = NULL;
                        break;
                    }
                    next_src = src_cur->next_sibling;
                    if (next_src != NULL) {
                        break;
                    }
                }
            }
            if (next_src == NULL) {
                break;
            }
            attach_to_parent = 1;
        }

        src_cur = next_src;
        new_node = StageVillaMirror_Step_0065(next_src);
        if (new_node == NULL) {
            *err_out = -1;
            break;
        }

        attach_target = attach_to_parent ? dst_cur->parent : dst_cur;
        if (src_cur->flags & 0x8000U) {
            CoreObj_Leaf_0128(new_node, attach_target);
        } else {
            CoreObj_Leaf_0127(new_node, attach_target);
        }
        dst_cur = new_node;
    }

    memcpy(&ret, &clone_root, sizeof(ret) < sizeof(clone_root) ? sizeof(ret) : sizeof(clone_root));
    return ret;
}

void *StageVillaMirror_Step_0067(void *fig_ptr) {
    s32 err = 0;
    s32 clone_bits = StageVillaMirror_Step_0066(fig_ptr, &err);
    void *clone_ptr = NULL;

    memcpy(&clone_ptr, &clone_bits, sizeof(clone_ptr) < sizeof(clone_bits) ? sizeof(clone_ptr) : sizeof(clone_bits));
    if (err != 0) {
        if (clone_ptr != NULL) {
            CoreObj_Step_0117(clone_ptr, 0);
        }
        return NULL;
    }
    return clone_ptr;
}

void StageVillaMirror_Leaf_0068(void) {
}

s32 StageVillaMirror_Step_0069(void *plane_ptr, void *src_ptr, void *dst_ptr) {
    VillaMirrorFigNode *src_root = src_ptr;
    VillaMirrorFigNode *dst_root = dst_ptr;
    VillaMirrorFigNode *src_cur = src_root;
    VillaMirrorFigNode *dst_cur = dst_root;

    if (src_root->owner_link == NULL) {
        StageVillaMirror_Math_0058(plane_ptr, src_root, dst_root);
    }
    if (src_root->first_child == NULL) {
        return 0;
    }

    while (1) {
        VillaMirrorFigNode *next_src = src_cur->first_child;

        if (next_src != NULL) {
            src_cur = next_src;
            dst_cur = dst_cur->first_child;
            if (next_src->owner_link == NULL) {
                StageVillaMirror_Math_0058(plane_ptr, next_src, dst_cur);
            }
            continue;
        }

        next_src = src_cur->next_sibling;
        if (next_src == NULL) {
            while (src_cur != src_root) {
                VillaMirrorFigNode *parent = src_cur->parent;

                src_cur = parent;
                if (parent == NULL) {
                    break;
                }
                dst_cur = dst_cur->parent;
                if (parent == src_root) {
                    break;
                }
                next_src = parent->next_sibling;
                if (next_src != NULL) {
                    break;
                }
            }
        }
        if (next_src == NULL) {
            break;
        }
        src_cur = next_src;
        dst_cur = dst_cur->next_sibling;
        if (next_src->owner_link == NULL) {
            StageVillaMirror_Math_0058(plane_ptr, next_src, dst_cur);
        }
    }
    return 0;
}
