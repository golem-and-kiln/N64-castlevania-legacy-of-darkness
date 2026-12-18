/* HUD pickup detection, interaction proximity checks, cutscene triggers, and zone dispatchers. */

#include <string.h>
#include "game_api.h"
#include "ui/hud_and_pause_core.h"

static const HudPickupDesc *hud_get_pickup_descs(void) {
    void *raw = gStaticData_1675;
    return raw;
}

static const HudObjDesc *hud_get_obj_descs(void) {
    void *raw = gStaticData_1652;
    return raw;
}

static const HudCutsceneDesc *hud_get_cutscene_descs(void) {
    void *raw = gStaticData_1685;
    return raw;
}

static HudTriggerDesc *hud_get_trigger_descs(void) {
    void *raw = gStaticData_1686;
    return raw;
}

static HudPlayerPos *hud_get_player_pos(void) {
    void *raw = &gWorkMem_0460;
    HudPlayerPos * const *slot = raw;
    return *slot;
}

void UiHud_Step_0001(void *arg) {
    HudSwitchNode *node = arg;
    const HudPickupDesc *pickup_descs = hud_get_pickup_descs();
    const HudObjDesc *obj_descs = hud_get_obj_descs();
    u16 pickup_idx = node->pickup_index;
    s32 next_idx = (s32)pickup_idx + 1;

    if (next_idx < 0x31) {
        if (pickup_descs[pickup_idx].item_id == 1) {
            if (CoreObj_Step_0056(0x219B) == NULL) {
                CombatCore_Math_0094(0);
                UiHud_Leaf_0003(node);
                CoreObj_Leaf_0044(node->state_slots, &node->state_depth, 1);
            }
            next_idx = (s32)node->pickup_index + 1;
        } else {
            if (node->sprite_status == -1) {
                UiHud_Leaf_0003(node);
                CoreObj_Leaf_0044(node->state_slots, &node->state_depth, 1);
                return;
            }
            CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
            next_idx = (s32)node->pickup_index + 1;
        }
    }

    if (next_idx >= 0x31) {
        s32 combat_state = CombatCore_Step_0090();

        switch (combat_state) {
        case HUD_COMBAT_STATE_0:
            CombatCore_Step_0092();
            CombatCore_Math_0094(0);
            if (obj_descs[node->pickup_index].flags & 2) {
                CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
            } else {
                UiHud_Leaf_0003(node);
                CoreObj_Leaf_0044(node->state_slots, &node->state_depth, 1);
            }
            break;
        case HUD_COMBAT_STATE_2: {
            void *raw = gWorkMem_0424;
            const u16 *status_flags = raw;
            u16 flags = *status_flags;

            if ((flags & 0x8000U) || (flags & 1U)) {
                CombatCore_Step_0091();
            }
            break;
        }
        }
    }
}

s32 UiHud_Step_0002(void *arg) {
    HudPickupNode *node = arg;
    const HudPickupDesc *pickup_descs = hud_get_pickup_descs();
    u16 pickup_idx = node->pickup_index;

    if ((s32)(pickup_idx + 1) < 0x31) {
        if (pickup_descs[pickup_idx].item_id == 0x11) {
            UiMenu_Leaf_0058(0x11, 1);
            if (CoreObj_Step_0056(0x219D) == NULL) {
                UiHud_Leaf_0003(node);
                CoreObj_Leaf_0044(node->state_slots, &node->state_depth, 1);
            }
            return 0;
        }
        if (node->bit_index != 0) {
            u16 item_id;

            Bitset_SetBit(gWorkMem_0431, node->bit_index);
            item_id = pickup_descs[node->pickup_index].item_id;
            if (item_id == 4) {
                gGameState.state_field_2858 |= 0x100;
                item_id = pickup_descs[node->pickup_index].item_id;
            }
            if (item_id == 5) {
                gGameState.state_field_2858 |= 0x200;
                item_id = pickup_descs[node->pickup_index].item_id;
            }
            if (item_id == 6) {
                gGameState.state_field_2858 |= 0x400;
            }
        }
    }

    node->callback(node);
    return 0;
}

void UiHud_Leaf_0003(void *arg) {
    HudSwitchNode *node = arg;

    node->sprite_status = 0;
    node->state_flags = 0;
    node->pickup_state = 0;
    node->active = 0;
}

s32 UiHud_Math_0004(void *arg) {
    HudPickupNode *node = arg;
    const HudPickupDesc *pickup_descs = hud_get_pickup_descs();
    s32 work_param = node->work_param;
    void *visual_raw = UiMenu_Leaf_0051(pickup_descs[node->pickup_index].item_id);
    const HudPickupVisual *visual = visual_raw;
    Vec3f sprite_pos;
    void *sprite;

    sprite_pos.x = 0.0f;
    sprite_pos.y = (f32)pickup_descs[node->pickup_index].model_id;
    sprite_pos.z = 0.0f;
    sprite = UiSprite_Step_0114(work_param, 0x15, 0x15, &sprite_pos, NULL, 0x20000000);
    node->sprite = sprite;

    if (sprite != NULL) {
        f64 visual_scale = (f64)visual->scale;

        if (visual_scale != 1.0) {
            f32 inv_scale = (f32)(10.0 / (visual_scale * 10.0));
            Vec3f scale_vec;

            scale_vec.x = inv_scale;
            scale_vec.y = inv_scale;
            scale_vec.z = inv_scale;
            UiSprite_Math_0138(node->sprite, &scale_vec, 0x2000);
        }
        UiSprite_Step_0142(node->sprite, 0, 0, 0);
        UiSprite_Step_0151(node->sprite, 2, 0x40);
        return 1;
    }

    return 0;
}

void * UiHud_Math_0005(void) {
    void *arena_start_raw = gArenaStartAddr;
    HudPickupNode * const *arena_start_ptr = arena_start_raw;
    void *arena_end_raw = &gWorkMem_0001;
    HudPickupNode * const *arena_end_ptr = arena_end_raw;
    void *kinds_raw = gStaticData_1673;
    const HudInteractKindEntry *interact_kinds = kinds_raw;
    const HudPickupDesc *pickup_descs = hud_get_pickup_descs();
    const HudObjDesc *obj_descs = hud_get_obj_descs();
    HudPickupNode *cur = *arena_start_ptr;
    HudPickupNode *end = *arena_end_ptr;
    HudPickupNode *best_item = NULL;
    HudPickupNode *best_obj = NULL;
    HudPickupNode *best_interact = NULL;
    s32 any_hit = 0;

    while (cur < end) {
        s16 kind = cur->kind_id;
        s32 masked_kind = kind & 0x7FF;

        if (kind == 0x27) {
            s32 hit = UiHud_Math_0007(cur->pos_x, cur->pos_y, cur->pos_z, cur);

            if (hit != 0) {
                u16 pickup_idx = cur->pickup_index;

                any_hit = hit;
                if ((s32)(pickup_idx + 1) >= 0x31) {
                    if (best_obj == NULL) {
                        best_obj = cur;
                    } else {
                        u16 prev_idx = best_obj->pickup_index;

                        if (((s32)(prev_idx - 0x30) >= 0x28) && ((s32)(pickup_idx - 0x30) >= 0x28)) {
                            if (obj_descs[pickup_idx].tag == obj_descs[prev_idx].tag) {
                                if (obj_descs[pickup_idx].flags & 4) {
                                    best_obj = cur;
                                }
                            } else {
                                best_obj = cur;
                            }
                        } else {
                            best_obj = cur;
                        }
                    }
                } else {
                    u16 item_id = pickup_descs[pickup_idx].item_id;

                    if ((item_id == 1) && (gGameState.state_field_2B5C < 0)) {
                        any_hit = 0;
                    } else {
                        if (UiMenu_Leaf_0060(item_id) != 0) {
                            return cur;
                        }
                        best_item = cur;
                    }
                }
            }
            end = *arena_end_ptr;
        } else if ((masked_kind >= 0x16) && (masked_kind < 0x88)) {
            s16 idx;

            for (idx = 0; idx < 6; idx++) {
                if ((cur->kind_id == interact_kinds[idx].kind_id) &&
                    (UiHud_Math_0006(cur, gGameState.state_field_2960) != NULL)) {
                    best_interact = cur;
                }
            }
            end = *arena_end_ptr;
        }

        cur++;
    }

    if (best_item != NULL) {
        return best_item;
    }
    if (best_obj != NULL) {
        return best_obj;
    }
    if (best_interact != NULL) {
        return best_interact;
    }

    if (gGameState.stage_overlay_index == 0xD) {
        void *special_raw = CoreObj_Step_0056(0x2026);
        HudPickupNode *special = special_raw;

        if (special != NULL) {
            void *player_raw = gGameState.state_field_2960;
            const HudPlayerPos *player = player_raw;
            f32 sx = special->pos_x;
            f32 px = player->pos_x;

            if (((sx - 15.0f) <= px) && (px <= (sx + 15.0f))) {
                f32 sy = special->pos_y;
                f32 py = player->pos_y;

                if (((sy - 4.0f) <= py) && (py <= (sy + 4.0f))) {
                    f32 sz = special->pos_z;
                    f32 pz = player->pos_z;

                    if (((sz - 16.0f) <= pz) && (pz <= (sz + 16.0f))) {
                        return special;
                    }
                }
            }
        }
    }

    if (any_hit == 0) {
        return NULL;
    }

    return NULL;
}

void * UiHud_Math_0006(void *node_ptr, void *player_ptr) {
    HudInteractNode *node = node_ptr;
    const HudPlayerPos *player = player_ptr;
    f32 half_x = node->half_x;
    f32 nx = node->pos_x;
    f32 px = player->pos_x;

    if (((nx - half_x) <= px) && (px <= (half_x + nx))) {
        f32 ny = node->pos_y;
        f32 py = player->pos_y;

        if (((ny - 6.0f) <= py) && (py <= (ny + 6.0f))) {
            f32 nz = node->pos_z;
            f32 half_z = node->half_z;
            f32 pz = player->pos_z;

            if (((nz - half_z) <= pz) && (pz <= (half_z + nz))) {
                u16 facing = (u16)(player->yaw + 0x2000U);
                s16 angle = UiSprite_Math_0019(px, pz, nx, nz);

                if ((u16)((angle - facing) + 0x4000) < 0x9001U) {
                    return node;
                }
            }
        }
    }

    return NULL;
}

s32 UiHud_Math_0007(f32 x, f32 y, f32 z, void *node_ptr) {
    HudPickupNode *node = node_ptr;
    const HudPickupDesc *pickup_descs = hud_get_pickup_descs();
    const HudPlayerPos *player = hud_get_player_pos();
    u16 pickup_idx = node->pickup_index;

    if ((s32)(pickup_idx + 1) >= 0x31) {
        f32 range_x = (f32)node->range_x;
        f32 px = player->pos_x;

        if (((x - range_x) <= px) && (px <= (range_x + x))) {
            f32 py = player->pos_y;

            if (((y - 5.0f) <= py) && (py <= (y + 8.0f))) {
                f32 range_z = (f32)node->range_z;
                f32 pz = player->pos_z;

                if (((z - range_z) <= pz) && (pz <= (range_z + z))) {
                    u16 facing = (u16)(player->yaw + 0x2000U);
                    s16 angle = UiSprite_Math_0019(px, pz, x, z);

                    if ((u16)((angle - facing) + 0x4000) < 0x9001U) {
                        return 1;
                    }
                }
            }
        }
    } else {
        f32 radius = (f32)pickup_descs[pickup_idx].pickup_radius;
        f32 px = player->pos_x;

        if (((x - radius) <= px) && (px <= (radius + x))) {
            f32 py = player->pos_y;

            if (((y - radius) <= py) && (py <= (radius + y))) {
                f32 pz = player->pos_z;

                if (((z - radius) <= pz) && (pz <= (radius + z))) {
                    u16 facing = (u16)(player->yaw + 0x2000U);
                    f32 offset_x = (f32)(((f64)(sins(facing) / 32768.0f) * -2.0) * 1.0);
                    f32 offset_z = (f32)(((f64)(coss(facing) / 32768.0f) * -2.0) * 1.0);
                    s16 angle = UiSprite_Math_0019(player->pos_x + offset_x, player->pos_z + offset_z, x, z);

                    if ((u16)((angle - facing) + 0x4000) < 0x8001U) {
                        return 1;
                    }
                }
            }
        }
    }

    return 0;
}

s32 UiHud_Leaf_0008(void *arg) {
    HudInteractNode *node = arg;
    const HudObjDesc *obj_descs = hud_get_obj_descs();
    void *kinds_raw = gStaticData_1673;
    const HudInteractKindEntry *interact_kinds = kinds_raw;
    void *subkinds_raw = gStaticData_1674;
    const HudInteractKindEntry *sub_kinds = subkinds_raw;
    s16 kind = node->kind_id;
    s16 idx;

    if (kind == 0x27) {
        HudPickupNode *pickup = arg;
        u16 pickup_idx = pickup->pickup_index;

        if ((s32)(pickup_idx + 1) >= 0x31) {
            if (obj_descs[pickup_idx].flags & 0x100) {
                return 2;
            }
            return 3;
        }
        pickup->state_flags = 0;
        return 1;
    }

    if (kind == 0x2026) {
        return 3;
    }

    for (idx = 0; idx < 6; idx++) {
        if (kind == interact_kinds[idx].kind_id) {
            if (kind == 0x2018) {
                if (sub_kinds[node->sub_kind_idx].kind_id == 0x2021) {
                    return 2;
                }
                return 3;
            }
            return 3;
        }
    }

    return 0;
}

void UiHud_Leaf_0009(void *arg) {
    HudPickupNode *node = arg;

    node->active = 1;
}

void * UiHud_Step_0010(void *parent, void *trigger_param) {
    HudTriggerNode *node = ObjectNode_CreateChild(parent, 0x27);

    if (node == NULL) {
        return NULL;
    }
    node->trigger_param = trigger_param;
    return node;
}

void UiHud_Leaf_0011(void *arg, f32 x, f32 y, f32 z) {
    HudPickupNode *node = arg;

    if (node != NULL) {
        node->pos_x = x;
        node->pos_y = y;
        node->pos_z = z;
    }
}

void UiHud_Leaf_0012(void *arg, f32 range_x, f32 range_z) {
    HudPickupNode *node = arg;

    if (node != NULL) {
        node->range_x = (s16)range_x;
        node->range_z = (s16)range_z;
    }
}

void UiHud_Leaf_0013(void *arg, s16 subtype) {
    HudPickupNode *node = arg;

    if (node != NULL) {
        node->subtype = subtype;
    }
}

void * UiHud_Leaf_0014(void *arg) {
    HudPickupNode *node = arg;

    if (node != NULL) {
        return node->child_ref;
    }
    return NULL;
}

void UiHud_Leaf_0015(void *arg) {
    HudCutsceneNode *node = arg;
    void *raw = gStaticData_1681;
    const HudStateHandler *handlers = raw;
    s16 depth = (s16)(node->state_depth + 1);

    node->state_depth = depth;
    node->state_slots[depth].counter++;
    handlers[node->state_slots[depth].state](node);
    node->state_depth--;
}

s32 UiHud_Leaf_0016(void *arg) {
    HudCutsceneNode *node = arg;

    if (gGameState.state_field_2BC8 != 0) {
        if ((u32)gGameState.state_field_2BC8 < 3U) {
            CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
            return 0;
        }
        if (gGameState.state_field_2960 != NULL) {
            u32 *flags_2964 = NULL;

            memcpy(&flags_2964, &gGameState.state_field_2964, sizeof(gGameState.state_field_2964));
            if (((s32)*flags_2964 < 0) || ((gGameState.state_field_28C4 & 0x80000000U) != 0)) {
                gGameState.state_field_2BCC = 0;
                gGameState.state_field_2BC8 = 0;
                return 0;
            }
            CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
        }
    }

    return 0;
}

void UiHud_Math_0017(void *arg) {
    HudCutsceneNode *node = arg;
    const HudCutsceneDesc *descs = hud_get_cutscene_descs();
    s16 i;

    node->entry_index = 0;
    for (i = 0; i < 0x5D; i++) {
        if (gGameState.state_field_2BC8 == (s32)descs[i].trigger_id) {
            node->entry_index = (s32)i + 1;
        }
    }

    if (node->entry_index == 0) {
        if (gGameState.state_field_2BC8 != 0x64) {
            gGameState.state_field_2BC8 = 0;
        }
        CoreObj_Leaf_0044(node->state_slots, &node->state_depth, 0);
        return;
    }

    if (descs[node->entry_index - 1].flags & 8) {
        f32 gs_time = 0.0f;
        u32 fade_val;

        memcpy(&gs_time, &gGameState.state_field_0008, sizeof(gs_time));
        fade_val = (u32)(gs_time * kFloatConst_0260);
        Archive_Leaf_0011(-0x8000, (s32)(fade_val & 0xFFFFU), 0, 0, 0);
    }

    node->child_obj = ObjectNode_CreateChild(node, descs[node->entry_index - 1].object_id);
    gGameState.state_field_2BD0 |= 1;
    CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
}

void UiHud_Step_0018(void *arg) {
    HudCutsceneNode *node = arg;
    const HudCutsceneDesc *descs = hud_get_cutscene_descs();

    if (gGameState.state_field_2968 != 0) {
        if ((gGameState.char_overlay_index == 2) && (gGameState.state_field_2876 == 4)) {
            u32 *flags_2968 = NULL;

            memcpy(&flags_2968, &gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
            if ((*flags_2968 & 0x01000000U) == 0) {
                *flags_2968 |= 0x01000000U;
            }
        }

        if (descs[node->entry_index - 1].flags & 2) {
            if (gGameState.state_field_2BD0 & 8) {
                UiHud_Leaf_0039(1);
                CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
            }
        } else {
            CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
        }
    }
}

s32 UiHud_Step_0019(void *arg) {
    HudCutsceneNode *node = arg;
    const HudCutsceneDesc *descs = hud_get_cutscene_descs();

    if ((gGameState.char_overlay_index == 2) && (gGameState.state_field_2876 == 4)) {
        u32 *flags_2968 = NULL;

        memcpy(&flags_2968, &gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
        if ((*flags_2968 & 0x01000000U) == 0) {
            *flags_2968 |= 0x01000000U;
        }
    }

    if (CoreObj_Step_0056(descs[node->entry_index - 1].object_id) == NULL) {
        CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
        return 0;
    }

    if ((gGameState.state_field_0538 & 0x1080U) && ((u32)gGameState.state_field_2BC8 >= 3U)) {
        node->child_obj->cutscene_active = 1;
    }

    return 0;
}

s32 UiHud_Step_0020(void *arg) {
    HudCutsceneNode *node = arg;
    const HudCutsceneDesc *descs = hud_get_cutscene_descs();
    s32 bd0 = gGameState.state_field_2BD0;

    if (!(bd0 & 0x10) && (descs[node->entry_index - 1].flags & 2)) {
        UiHud_Leaf_0039(0);
        bd0 = gGameState.state_field_2BD0;
    }

    if ((gGameState.state_field_2BC8 != 0) &&
        (gGameState.state_field_2BC8 == (s32)descs[node->entry_index - 1].trigger_id)) {
        gGameState.state_field_2BC8 = 0;
    }

    if (!(bd0 & 0x20)) {
        bd0 &= ~1;
        gGameState.state_field_2BD0 = bd0;
        if (!(bd0 & 0x10)) {
            gGameState.state_field_2BD0 = bd0 & ~8;
        }
    }

    if (descs[node->entry_index - 1].flags & 8) {
        Archive_Leaf_0011(0x4000, 9, 0, 0, 0);
    }

    if (descs[node->entry_index - 1].clear_flag != 0) {
        HudCutsceneNode *gs_node = NULL;

        memcpy(&gs_node, &gGameState.state_field_295C, sizeof(gGameState.state_field_295C));
        CoreObj_Leaf_0045(gs_node->state_slots, &gs_node->state_depth, 0, 1);
    }

    CoreObj_Leaf_0044(node->state_slots, &node->state_depth, 0);
    return 0;
}

void UiHud_Leaf_0021(void *arg) {
    HudTriggerNode *node = arg;
    void *raw = gStaticData_1682;
    const HudStateHandler *handlers = raw;
    s16 depth = (s16)(node->state_depth + 1);

    node->state_depth = depth;
    node->state_slots[depth].counter++;
    handlers[node->state_slots[depth].state](node);
    node->state_depth--;
}

s32 UiHud_Step_0022(void *arg) {
    HudTriggerNode *node = arg;
    const HudTriggerDesc *descs = hud_get_trigger_descs();
    HudChildNode *trigger_ref = node->trigger_param;
    node->trigger_id = (s32)trigger_ref->trigger_id;

    if (gGameState.state_field_2968 != 0) {
        WorldGen_Leaf_0039(node);
        if (gGameState.state_field_2B10 != 0) {
            const HudTriggerDesc *desc;
            s32 req_set;

            if (gGameState.state_field_2BD0 < 0) {
                node->callback(node);
            }
            if (gGameState.state_field_2BD4 & 1) {
                node->callback(node);
                return 0;
            }
            desc = &descs[node->trigger_id];
            if (gGameState.stage_overlay_index != (s16)desc->stage_id) {
                node->callback(node);
                return 0;
            }
            if ((desc->trigger_type != 0x20) && (desc->trigger_type != 0x40)) {
                req_set = (desc->req_bit != 0) ? CoreObj_Leaf_0106(gWorkMem_0431, desc->req_bit) : 0;
                if (req_set != 0) {
                    node->callback(node);
                    return 0;
                }
            }
            CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
        }
    }

    return 0;
}

void UiHud_Leaf_0023(void *arg) {
    HudTriggerNode *node = arg;
    const HudTriggerDesc *descs = hud_get_trigger_descs();
    const HudTriggerDesc *desc = &descs[node->trigger_id];
    const HudPlayerPos *player = hud_get_player_pos();

    switch (desc->shape_kind) {
    case HUD_TRIGGER_SHAPE_BOX_3D: {
        f32 px = player->pos_x;

        if (((f32)desc->min_x <= px) && (px <= (f32)desc->max_x)) {
            f32 py = player->pos_y;

            if (((f32)desc->min_y <= py) && (py <= (f32)desc->max_y)) {
                f32 pz = player->pos_z;

                if (((f32)desc->min_z <= pz) && (pz <= (f32)desc->max_z)) {
                    node->state_flag = 1;
                }
            }
        }
        break;
    }
    case HUD_TRIGGER_SHAPE_BOX_XZ: {
        f32 px = player->pos_x;

        if (((f32)desc->min_x <= px) && (px <= (f32)desc->max_x)) {
            f32 pz = player->pos_z;

            if (((f32)desc->min_z <= pz) && (pz <= (f32)desc->max_z)) {
                node->state_flag = 1;
            }
        }
        break;
    }
    }

    if (node->state_flag != 0) {
        CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
    }
}

void UiHud_Step_0024(void *arg) {
    HudTriggerNode *node = arg;
    HudTriggerDesc *descs = hud_get_trigger_descs();
    HudTriggerDesc *desc = &descs[node->trigger_id];

    switch (desc->trigger_type) {
    case HUD_TRIGGER_TYPE_00:
    case HUD_TRIGGER_TYPE_01:
    case HUD_TRIGGER_TYPE_80: {
        s32 req_set = (desc->req_bit != 0) ? CoreObj_Leaf_0106(gWorkMem_0431, desc->req_bit) : 0;

        if (req_set == 0) {
            if (UiHud_Leaf_0027(&descs[node->trigger_id]) != 0) {
                s32 alt_set;

                desc = &descs[node->trigger_id];
                alt_set = (desc->alt_bit != 0) ? CoreObj_Leaf_0106(gWorkMem_0431, desc->alt_bit) : 0;
                if (alt_set != 0) {
                    node->state_flag = 2;
                } else if (desc->trigger_type == 0x80) {
                    s16 progress = (s16)((gGameState.state_field_285C * 7) + gGameState.state_field_285E);

                    if ((progress >= 0x10) && (CoreObj_Leaf_0106(gWorkMem_0431, 0x17D) == 0)) {
                        Bitset_SetBit(gWorkMem_0431, 0x1A8);
                        node->state_flag = 2;
                    }
                } else {
                    node->state_flag = 2;
                }
            }
        }
        break;
    }
    case HUD_TRIGGER_TYPE_02:
    case HUD_TRIGGER_TYPE_04: {
        s32 req_set = (desc->req_bit != 0) ? CoreObj_Leaf_0106(gWorkMem_0431, desc->req_bit) : 0;

        if (req_set == 0) {
            if (UiHud_Leaf_0027(&descs[node->trigger_id]) != 0) {
                u32 *flags_2964 = NULL;

                desc = &descs[node->trigger_id];
                memcpy(&flags_2964, &gGameState.state_field_2964, sizeof(gGameState.state_field_2964));
                if ((desc->mask & *flags_2964) != 0) {
                    if ((desc->alt_bit == 0) || (CoreObj_Leaf_0106(gWorkMem_0431, desc->alt_bit) != 0)) {
                        node->state_flag = 2;
                    }
                }
            }
        }
        break;
    }
    case HUD_TRIGGER_TYPE_10: {
        s32 req_set = (desc->req_bit != 0) ? CoreObj_Leaf_0106(gWorkMem_0431, desc->req_bit) : 0;

        if (req_set == 0) {
            if (CoreObj_Step_0056(descs[node->trigger_id].target_id) == NULL) {
                UiHud_Step_0028(descs[node->trigger_id].target_id);
                node->callback(node);
            }
        }
        break;
    }
    case HUD_TRIGGER_TYPE_20: {
        s32 req_set = (desc->req_bit != 0) ? CoreObj_Leaf_0106(gWorkMem_0431, desc->req_bit) : 0;

        if (req_set == 0) {
            Bitset_SetBit(gWorkMem_0431, descs[node->trigger_id].req_bit);
        }
        break;
    }
    case HUD_TRIGGER_TYPE_40: {
        s32 req_set = (desc->req_bit != 0) ? CoreObj_Leaf_0106(gWorkMem_0431, desc->req_bit) : 0;

        if (req_set != 0) {
            Bitset_ClearBit(gWorkMem_0431, descs[node->trigger_id].req_bit);
        }
        break;
    }
    }

    if (node->state_flag == 2) {
        u32 *flags_2964 = NULL;
        s16 req_char;

        memcpy(&flags_2964, &gGameState.state_field_2964, sizeof(gGameState.state_field_2964));
        if (((s32)*flags_2964 < 0) || ((gGameState.state_field_28C4 & 0x80000000U) != 0)) {
            node->state_flag = 1;
        }
        req_char = descs[node->trigger_id].req_char;
        if ((req_char != 0) && ((gGameState.char_overlay_index + 1) != req_char)) {
            node->state_flag = 1;
        }
        if (gGameState.state_field_2BC8 != 0) {
            node->state_flag = 1;
        }
    }

    if (node->state_flag == 2) {
        u16 trigger_type = descs[node->trigger_id].trigger_type;

        gGameState.state_field_2BD0 |= 1;
        gGameState.state_field_2BC8 = (s32)descs[node->trigger_id].target_id;
        if ((trigger_type == 0) || (trigger_type == 2)) {
            Bitset_SetBit(gWorkMem_0431, descs[node->trigger_id].req_bit);
        }
        CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
    } else {
        node->state_flag = 0;
        CoreObj_Leaf_0044(node->state_slots, &node->state_depth, 1);
    }
}

void UiHud_Leaf_0025(void *arg) {
    HudTriggerNode *node = arg;

    node->state_flag = 0;
    CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
}

void UiHud_Leaf_0026(void *arg) {
    HudTriggerNode *node = arg;

    node->callback(node);
}
