/*
 * Pickup and key-item interaction controller state machine, visual setup, and prompt handling.
 */

#include <string.h>
#include "game_api.h"
#include "camera/camera_controller_delta.h"

static s16 sCameraPickupRenderMode = 0;

void * Camera_Leaf_0105(void *node_ptr) {
    CameraDeltaNode *node = node_ptr;
    void *table_raw = &gStaticData_1680;
    CameraDeltaCallback *callbacks = table_raw;
    s16 depth = (s16)(node->state_depth + 1);
    CameraDeltaStateSlot *slot = &node->state_stack[depth];

    node->state_depth = depth;
    slot->substate++;
    callbacks[slot->state](node);
    node->state_depth = (s16)(node->state_depth - 1);
    return NULL;
}

void * Camera_Math_0106(s32 node_handle) {
    void *node_ptr = NULL;
    CameraDeltaNode *node;
    CameraPickupSource *source;
    void *pickup_raw = &gStaticData_1675;
    const CameraPickupTableEntry *pickup_table = pickup_raw;
    void *key_raw = &gStaticData_1652;
    const CameraKeyTableEntry *key_table = key_raw;
    void *heap_arg = NULL;
    CameraPickupFigure *fig;
    CameraPickupMenuDesc *menu_desc;
    u16 idx;
    u16 item_type;

    memcpy(&node_ptr, &node_handle, sizeof(node_handle));
    node = node_ptr;

    source = node->source;
    WorldGen_Leaf_0039(node);

    if (source != NULL) {
        idx = (u16)(source->item_index - 1);
        node->item_index = idx;
        node->param_58 = source->flag_id;
        node->spawn_flags = source->spawn_flags;

        if ((s32)(idx + 1) < 0x31 &&
            pickup_table[idx].type != 1 &&
            source->flag_id != 0 &&
            CoreObj_Leaf_0106(&gWorkMem_0431, source->flag_id) != 0) {
            node->callback(node);
            return NULL;
        }
    } else {
        node->item_index = (u16)(node->item_index - 1);
    }

    if (gWorkMem_0462 == 0) {
        return NULL;
    }

    if ((s32)(node->item_index + 1) < 0x31) {
        memcpy(&heap_arg, gWorkMem_0321, sizeof(u32));
        fig = CoreObj_Math_0131(0x210, heap_arg);
        node->figure = fig;
        if (fig == NULL) {
            return NULL;
        }

        if (source != NULL) {
            WorldGen_Leaf_0035(node, fig);
            node->pos_x = fig->pos.x;
            node->pos_y = fig->pos.y;
            node->slot_40.pos_z = fig->pos.z;
        } else {
            fig->pos.x = node->pos_x;
            fig->pos.y = node->pos_y;
            fig->pos.z = node->slot_40.pos_z;
        }

        memcpy(&fig->work_ref, &gWorkMem_0474, sizeof(fig->work_ref));
        menu_desc = UiMenu_Leaf_0051(pickup_table[node->item_index].type);
        node->menu_flags = menu_desc->flags;

        if (menu_desc->anim_index == 0xFFU) {
            fig->display_id = menu_desc->model_id;
        } else {
            fig->display_id = menu_desc->model_id | 0x40000000U;
            fig->anim_index = menu_desc->anim_index;
            fig->palette_index = menu_desc->palette_index;
        }

        if (pickup_table[node->item_index].type != 0x11 &&
            !(node->spawn_flags & 0x1000) &&
            !(node->spawn_flags & 0x800)) {
            fig->model_data = CVL_SEG06_OFF_008BD8;
        }

        if (node->spawn_flags & 0x800) {
            fig->flags_00 |= 0x8000U;
        }

        if ((node->menu_flags & 1) || (node->menu_flags & 0x80)) {
            fig->flags_02 |= 0x800U;
        } else {
            fig->flags_02 |= 0x840U;
        }

        fig->rgba = -1;
        if (pickup_table[node->item_index].type == 1 && sCameraPickupRenderMode < 0) {
            fig->rgba = -0xC0;
        }

        fig->rgba = (s32)(((u32)fig->rgba & ~0xFFU) | (u32)menu_desc->alpha);
        fig->scale.x *= menu_desc->scale;
        fig->scale.y *= menu_desc->scale;
        fig->scale.z *= menu_desc->scale;

        item_type = pickup_table[node->item_index].type;
        switch (item_type) {
        case CAMERA_PICKUP_KIND_0F:
        case CAMERA_PICKUP_KIND_10:
            fig->pos.y = (f32)(fig->pos.y + 3.2);
            node->pos_y = (f32)(node->pos_y + 3.2);
            node->slot_34.target_y = (f32)(node->slot_34.target_y + 3.2);
            fig->rot.z = (s16)(fig->rot.z + 0x1000);
            break;
        case CAMERA_PICKUP_KIND_16:
            fig->rot.z = (s16)(fig->rot.z + 0x1800);
            fig->pos.y = (f32)(fig->pos.y + 1.7);
            node->pos_y = (f32)(node->pos_y + 1.7);
            node->slot_34.target_y = (f32)(node->slot_34.target_y + 1.7);
            break;
        case CAMERA_PICKUP_KIND_18:
        case CAMERA_PICKUP_KIND_19:
            fig->pos.y = (f32)(fig->pos.y + 3.5);
            node->pos_y = (f32)(node->pos_y + 3.5);
            node->slot_34.target_y = (f32)(node->slot_34.target_y + 3.2);
            break;
        case CAMERA_PICKUP_KIND_1A:
            fig->rot.z = (s16)(fig->rot.z + 0x1000);
            fig->pos.y = (f32)(fig->pos.y + 1.5);
            node->pos_y = (f32)(node->pos_y + 1.5);
            node->slot_34.target_y = (f32)(node->slot_34.target_y + 1.5);
            break;
        default:
            break;
        }

        fig->pos.y = (f32)(fig->pos.y + 0.1);
        node->param_5C = pickup_table[node->item_index].param_10;
        if (!(node->spawn_flags & 0x400)) {
            node->respawn_delay = (u16)CoreObj_Leaf_0102(0x96);
            node->respawn_duration = (u16)(u32)(kFloatConst_0276 * 0.800000012f);
        } else {
            node->sprite_handle = NULL;
        }
    } else {
        u16 key_flags;

        if (source != NULL) {
            node->pos_x = source->pos.x;
            node->pos_y = source->pos.y;
            node->slot_40.pos_z = source->pos.z;
            node->param_5C = source->flag_id;
            node->param_5E = source->spawn_flags;
        }

        key_flags = key_table[node->item_index].flags;
        if (key_flags & 0x100) {
            CameraDeltaNode *parent = node->parent;

            if (parent == NULL || parent->source == NULL ||
                parent->source->item_index != key_table[node->item_index].sub_id) {
                node->callback(node);
                return NULL;
            }
            node->slot_34.owner = parent;
        }

        if (key_flags & 0x8000) {
            node->key_sub_id = key_table[node->item_index - 1].prev_sub_id;
        }
    }

    node->fade_timer = 0;
    node->drop_timer = 0;
    CoreObj_Leaf_0039(&node->state_stack, &node->state_depth);
    return NULL;
}

void * Camera_Math_0107(void *node_ptr, s32 unused1, void *unused2) {
    CameraDeltaNode *node = node_ptr;
    void *pickup_raw = &gStaticData_1675;
    const CameraPickupTableEntry *pickup_table = pickup_raw;
    void *key_raw = &gStaticData_1652;
    const CameraKeyTableEntry *key_table = key_raw;

    (void)unused1;
    (void)unused2;

    if ((s32)(node->item_index + 1) < 0x31) {
        CameraPickupFigure *fig = node->figure;

        if (WorldGen_Step_0034(&fig->pos, fig) != 0) {
            fig->flags_00 |= 0x8000U;
            if (node->prompt_state != 0 && !(node->spawn_flags & 0x400)) {
                UiSprite_Step_0153(node->sprite_handle);
                node->prompt_state = 0;
                node->sprite_handle = NULL;
                node->respawn_delay = (u16)CoreObj_Leaf_0102(0x96);
            }
            node->callback(node);
            return NULL;
        }

        if (!(node->spawn_flags & 0x800)) {
            fig->flags_00 &= 0x7FFFU;
        }

        if (!(node->spawn_flags & 0x400)) {
            u16 timer = node->prompt_timer;

            if (node->respawn_delay < timer && node->prompt_state == 0) {
                if (!(gGameState.state_field_2BD0 & 1)) {
                    if (UiHud_Math_0004(node) != 0) {
                        node->prompt_state = 2;
                        node->prompt_timer = 0;
                    }
                }
            } else if (node->respawn_duration < timer && node->prompt_state == 2) {
                UiSprite_Step_0153(node->sprite_handle);
                node->prompt_state = 0;
                node->sprite_handle = NULL;
                node->respawn_delay = (u16)CoreObj_Leaf_0102(0x96);
                node->prompt_timer = 0;
            } else if ((gGameState.state_field_2BD0 & 1) && node->prompt_state != 0) {
                UiSprite_Step_0153(node->sprite_handle);
                node->prompt_state = 0;
                node->sprite_handle = NULL;
                node->respawn_delay = (u16)CoreObj_Leaf_0102(0x96);
                node->prompt_timer = 0;
            } else {
                node->prompt_timer = (u16)(timer + 1);
            }
        }

        if (node->menu_flags & 1) {
            u16 item_type = pickup_table[node->item_index].type;
            if (item_type > 0 && item_type < 7) {
                fig->rot.y = (s16)(fig->rot.y + 0x400);
            } else {
                fig->rot.y = (s16)(fig->rot.y + 0x800);
            }
        }

        if ((node->spawn_flags & 1) && node->fade_hold == 0) {
            u16 prev_fade = node->fade_timer;
            u32 fade_limit = (u32)(kFloatConst_0276 * 10.0f);

            node->fade_timer = (u16)(prev_fade + 1);
            if (fade_limit < prev_fade) {
                f32 cur_alpha = (f32)(u8)(fig->rgba & 0xFF);
                f32 fade_step = 255.0f / (kFloatConst_0276 * 1.0f);

                if (cur_alpha < fade_step) {
                    fig->rgba = (s32)((u32)fig->rgba & ~0xFFU);
                    node->callback(node);
                    return NULL;
                }
                fig->rgba = (s32)(((u32)fig->rgba & ~0xFFU) |
                                  ((u32)(cur_alpha - fade_step) & 0xFFU));
            }
        }

        if (node->spawn_flags & 0x4000) {
            f32 cur_y = node->pos_y;
            f32 target_y = node->slot_34.target_y;

            if (cur_y != target_y) {
                u16 drop_t = (u16)(node->drop_timer + 1);
                f32 next_y = (f32)(cur_y - ((f64)drop_t * 1.96));

                node->drop_timer = drop_t;
                if (next_y < target_y) {
                    node->pos_y = target_y;
                    node->drop_timer = 0;
                } else {
                    node->pos_y = next_y;
                }
            }
        }

        fig->pos.x = node->pos_x;
        fig->pos.y = node->pos_y;
        fig->pos.z = node->slot_40.pos_z;

        if (pickup_table[node->item_index].type == 1) {
            if (gGameState.state_field_2B5C < 0) {
                fig->rgba = -0xC0;
            } else {
                fig->rgba = -1;
            }
        }
    }

    if (node->active_state == 1) {
        u16 idx = node->item_index;

        if ((s32)(idx + 1) < 0x31) {
            if (node->sprite_handle != NULL) {
                UiSprite_Step_0153(node->sprite_handle);
                node->prompt_state = 0;
                node->prompt_timer = 0;
                node->respawn_delay = (u16)CoreObj_Leaf_0102(0x96);
            }
        } else {
            void *player = NULL;

            if ((s32)(idx - 0x30) >= 0x28) {
                if (key_table[idx].flags & 4) {
                    s32 bit = key_table[idx].bit_index;
                    s32 found = (bit != 0) ? CoreObj_Leaf_0106(&gWorkMem_0431, bit) : 0;

                    if (found != 0) {
                        node->callback(node);
                        return NULL;
                    }
                }

                if (key_table[node->item_index].flags & 8) {
                    s32 bit = key_table[node->item_index].bit_index;
                    s32 found = (bit != 0) ? CoreObj_Leaf_0106(&gWorkMem_0431, bit) : 0;

                    if (found == 0) {
                        UiHud_Leaf_0003(node);
                        CoreObj_Leaf_0044(&node->state_stack, &node->state_depth, 1);
                        return NULL;
                    }
                }
            }

            if (key_table[node->item_index].flags & 0x8000) {
                gGameState.state_field_2908 |= 0x40;
            } else {
                gGameState.state_field_2908 |= 0x40 | 0x8 | 0x10;
            }
            memcpy(&player, &gGameState.state_field_2B6C, sizeof(gGameState.state_field_2B6C));
            PlayerCore_Leaf_0089(player, 1);
        }

        node->sprite_handle = NULL;
        CoreObj_Leaf_0039(&node->state_stack, &node->state_depth);
    }

    return NULL;
}

void Camera_Step_0108(void *node_ptr) {
    CameraDeltaNode *node = node_ptr;
    void *pickup_raw = &gStaticData_1675;
    const CameraPickupTableEntry *pickup_table = pickup_raw;
    void *key_raw = &gStaticData_1652;
    const CameraKeyTableEntry *key_table = key_raw;
    u16 idx = node->item_index;

    if ((s32)(idx + 1) < 0x31) {
        CameraPickupMenuDesc *desc = UiMenu_Leaf_0051(pickup_table[idx].type);
        s32 raw_handle = CombatCore_Math_0087(desc->prompt_id);
        void *sprite_ptr = NULL;
        u16 item_type;

        memcpy(&sprite_ptr, &raw_handle, sizeof(raw_handle));
        node->sprite_handle = sprite_ptr;
        if (sprite_ptr == NULL) {
            return;
        }

        item_type = pickup_table[node->item_index].type;
        if (item_type == 0x11) {
            CameraDeltaNode *child = ObjectNode_CreateChild(node, 0x219D);
            child->slot_34.owner = node;
            item_type = pickup_table[node->item_index].type;
        }

        if (item_type == 1) {
            void *player = NULL;

            gGameState.state_field_2908 |= 0x40 | 0x8 | 0x10;
            memcpy(&player, &gGameState.state_field_2B6C, sizeof(gGameState.state_field_2B6C));
            PlayerCore_Leaf_0089(player, 1);
            node->fade_timer = 0;
        }

        idx = node->item_index;
    }

    if ((s32)(idx + 1) >= 0x31) {
        s32 rel = (s32)idx - 0x30;
        s32 raw_handle;
        void *sprite_ptr = NULL;

        if (rel >= 0x28) {
            if (key_table[idx].flags & 0x8000) {
                raw_handle = CombatCore_Math_0088(node->key_sub_id);
            } else {
                raw_handle = CombatCore_Math_0088(key_table[idx - 1].prev_sub_id);
            }
        } else {
            raw_handle = CombatCore_Math_0088((u16)rel);
        }

        memcpy(&sprite_ptr, &raw_handle, sizeof(raw_handle));
        node->sprite_handle = sprite_ptr;
        if (sprite_ptr == NULL) {
            return;
        }
        node->fade_timer = 0;
    }

    CoreObj_Leaf_0039(&node->state_stack, &node->state_depth);
}

void * Camera_Step_0109(void *node_ptr) {
    CameraDeltaNode *node = node_ptr;
    void *pickup_raw = &gStaticData_1675;
    const CameraPickupTableEntry *pickup_table = pickup_raw;
    void *key_raw = &gStaticData_1652;
    const CameraKeyTableEntry *key_table = key_raw;
    void *input_raw = gWorkMem_0424;
    const u16 *input_flags = input_raw;
    u16 idx = node->item_index;

    if ((s32)(idx + 1) < 0x31 && pickup_table[idx].type == 1) {
        switch (CombatCore_Step_0090()) {
        case CAMERA_DIALOG_STATE_CHOICE:
            if (CombatCore_Leaf_0083(0x400) != 0) {
                if (node->menu_cursor == 0) {
                    node->menu_cursor++;
                    CombatCore_Step_0093((u8)node->menu_cursor);
                }
                return NULL;
            }
            if (CombatCore_Leaf_0083(0x800) != 0) {
                if (node->menu_cursor == 1) {
                    node->menu_cursor--;
                    CombatCore_Step_0093((u8)node->menu_cursor);
                }
                return NULL;
            }
            if ((*input_flags & 0x8000) || (*input_flags & 1)) {
                if (node->menu_cursor == 0) {
                    CameraDeltaNode *child;

                    CombatCore_Step_0089();
                    child = ObjectNode_CreateChild(node, 0x219B);
                    child->slot_40.child_param = (s16)node->param_58;
                    CoreObj_Leaf_0039(&node->state_stack, &node->state_depth);
                } else {
                    CombatCore_Step_0092();
                    CombatCore_Math_0094(0);
                    UiHud_Leaf_0003(node);
                    CoreObj_Leaf_0044(&node->state_stack, &node->state_depth, 1);
                }
                return NULL;
            }
            break;
        case CAMERA_DIALOG_STATE_ADVANCE:
            if ((*input_flags & 0x8000) || (*input_flags & 1)) {
                CombatCore_Step_0091();
                return NULL;
            }
            break;
        default:
            break;
        }
    } else if ((s32)(idx + 1) >= 0x31 &&
               (s32)(idx - 0x30) >= 0x28 &&
               (key_table[idx].flags & 0x10)) {
        switch (CombatCore_Step_0090()) {
        case CAMERA_DIALOG_STATE_CHOICE:
            if (CombatCore_Leaf_0083(0x400) != 0) {
                if (node->menu_cursor == 0) {
                    node->menu_cursor++;
                    CombatCore_Step_0093((u8)node->menu_cursor);
                }
                return NULL;
            }
            if (CombatCore_Leaf_0083(0x800) != 0) {
                if (node->menu_cursor == 1) {
                    node->menu_cursor--;
                    CombatCore_Step_0093((u8)node->menu_cursor);
                }
                return NULL;
            }
            if ((*input_flags & 0x8000) || (*input_flags & 1)) {
                if (node->menu_cursor == 0) {
                    u16 kflags = key_table[node->item_index].flags;

                    if (kflags & 0x20) {
                        CombatCore_Math_0094(0);
                        gWorkMem_0494 = (u16)key_table[node->item_index].item_id;
                        kflags = key_table[node->item_index].flags;
                    }
                    if (kflags & 0x80) {
                        Bitset_SetBit(&gWorkMem_0431, key_table[node->item_index].bit_index);
                        kflags = key_table[node->item_index].flags;
                    }
                    if (kflags & 0x40) {
                        UiHud_Step_0032(key_table[node->item_index].item_id,
                                        key_table[node->item_index].sub_id, 6);
                        kflags = key_table[node->item_index].flags;
                    }
                    if (kflags & 0x100) {
                        gWorkMem_0470 |= 1;
                    }
                }
                CoreObj_Leaf_0039(&node->state_stack, &node->state_depth);
                return NULL;
            }
            if (*input_flags & 0x4000) {
                CoreObj_Leaf_0039(&node->state_stack, &node->state_depth);
                return NULL;
            }
            break;
        case CAMERA_DIALOG_STATE_ADVANCE:
            if ((*input_flags & 0x8000) || (*input_flags & 1)) {
                CombatCore_Step_0091();
                return NULL;
            }
            break;
        default:
            break;
        }
    } else {
        CoreObj_Leaf_0039(&node->state_stack, &node->state_depth);
    }

    return NULL;
}
