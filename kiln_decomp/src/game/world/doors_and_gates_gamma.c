/*
 * Door and gate interaction, lock/key evaluation, audio triggers, and state transitions.
 */
#include "game_api.h"
#include "world/doors_and_gates_gamma.h"
#include <string.h>

static u8 WorldDoor_SetActionType(void *node, u8 action_type) {
    WorldDoorObj *obj = node;
    DoorsAndGatesWorldDoorWork *work;

    if (obj == NULL) {
        return 0;
    }

    work = obj->door_work;
    work->locked_or_active = 0;
    work->action_type = action_type;
    return work->desc->state_id;
}

s32 WorldDoor_Step_0079(void *node) {
    WorldDoorObj *obj = node;
    DoorsAndGatesWorldDoorWork *work = obj->door_work;

    if (CombatCore_Math_0088(work->door_id) != 0) {
        void *player_ptr = NULL;

        gGameState.state_field_2908 |= 0x40;
        gGameState.state_field_2908 |= 0x08;
        gGameState.state_field_2908 |= 0x10;
        memcpy(&player_ptr, &gGameState.state_field_2B6C, sizeof(gGameState.state_field_2B6C));
        PlayerCore_Leaf_0089(player_ptr, 1);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }

    return 0;
}

void WorldDoor_Step_0080(s32 node_addr) {
    WorldDoorObj *obj = NULL;
    void *raw_flags = gWorkMem_0424;
    const u16 *input_flags = raw_flags;
    s32 status;

    memcpy(&obj, &node_addr, sizeof(node_addr));
    status = CombatCore_Step_0090();
    if (status == 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        return;
    }

    if ((status == 2) && (((*input_flags & 0x8000U) != 0U) || ((*input_flags & 1U) != 0U))) {
        CombatCore_Step_0091();
    }
}

s32 WorldDoor_Step_0081(s32 node_addr) {
    WorldDoorObj *obj = NULL;
    void *player_ptr = NULL;

    memcpy(&obj, &node_addr, sizeof(node_addr));
    CombatCore_Step_0092();
    gGameState.state_field_2908 &= ~0x40;
    gGameState.state_field_2908 &= ~0x08;
    gGameState.state_field_2908 &= ~0x10;
    memcpy(&player_ptr, &gGameState.state_field_2B6C, sizeof(gGameState.state_field_2B6C));
    PlayerCore_Leaf_0089(player_ptr, 0);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    return 0;
}

s32 WorldDoor_Leaf_0082(void *node) {
    WorldDoorObj *obj = node;

    obj->door_work->door_id = 0x80;
    obj->state_stack[(obj->state_depth - 1) * 2] = 0;
    CoreObj_Leaf_0037(obj->state_stack, &obj->state_depth);
    return 0;
}

s32 WorldDoor_Step_0083(void *node, void *asset_ptr) {
    WorldDoorObj *obj = node;
    DoorAssetRef *asset = asset_ptr;
    DoorsAndGatesWorldDoorWork *work = obj->door_work;
    CvlObjectNode *owner = obj->owner;
    u16 asset_id = asset->asset_id;
    s32 sound_handle;

    if (asset_id == 0) {
        return 0;
    }

    switch (asset->flags & 0xF) {
    case DOOR_ASSET_KIND_1:
        Archive_Step_0184(asset_id);
        break;
    case DOOR_ASSET_KIND_2:
        Archive_Math_0176(asset_id, &owner->extra_data);
        break;
    case DOOR_ASSET_KIND_3:
        sound_handle = Archive_Step_0209(asset_id, &owner->extra_data);
        work->sound_handle = sound_handle;
        if (Archive_Step_0220(sound_handle) == 0) {
            return 0;
        }
        Archive_Math_0215(work->sound_handle, 1.0f, 0.0f);
        break;
    default:
        break;
    }

    return 1;
}

s32 WorldDoor_Step_0084(void *node, void *asset_ptr) {
    WorldDoorObj *obj = node;
    DoorAssetRef *asset = asset_ptr;
    DoorsAndGatesWorldDoorWork *work = obj->door_work;
    u16 asset_id = asset->asset_id;

    if (asset_id == 0) {
        return 0;
    }

    switch (asset->flags & 0xF) {
    case DOOR_ASSET_KIND_1:
    case DOOR_ASSET_KIND_2:
        Archive_Step_0184(asset_id | 0x8000U);
        break;
    case DOOR_ASSET_KIND_3:
        if (Archive_Step_0220(work->sound_handle) != 0) {
            Archive_Step_0211(work->sound_handle);
            work->sound_handle = 0;
        }
        break;
    default:
        break;
    }

    return 1;
}

s32 WorldDoor_Step_0085(void *node) {
    WorldDoorObj *obj = node;

    WorldDoor_Step_0083(obj, &obj->door_work->desc->primary_asset);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    return 0;
}

s32 WorldDoor_Step_0086(void *node) {
    WorldDoorObj *obj = node;

    WorldDoor_Step_0084(obj, &obj->door_work->desc->primary_asset);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    return 0;
}

s32 WorldDoor_Step_0087(void *node) {
    WorldDoorObj *obj = node;

    WorldDoor_Step_0083(obj, &obj->door_work->desc->secondary_asset);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    return 0;
}

s32 WorldDoor_Step_0088(void *node) {
    WorldDoorObj *obj = node;
    DoorsAndGatesWorldDoorWork *work = obj->door_work;

    WorldDoor_Step_0084(obj, &work->desc->secondary_asset);
    WorldDoor_Step_0084(obj, &work->desc->primary_asset);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    return 0;
}

s32 WorldDoor_Step_0089(void *node) {
    WorldDoorObj *obj = node;

    WorldDoor_Step_0083(obj, &obj->door_work->desc->tertiary_asset);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    return 0;
}

void *WorldDoor_Leaf_0090(void *node) {
    WorldDoorObj *obj = node;
    DoorsAndGatesWorldDoorWork *work = obj->door_work;
    void *raw_table;
    const DoorStateCallback *table;
    s16 depth;
    u8 idx;
    void *result;

    if (work->action_type == 0xA) {
        raw_table = &gStaticData_1451;
    } else {
        raw_table = &gStaticData_1452;
    }
    table = raw_table;

    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    obj->state_stack[depth * 2] += 1;
    idx = obj->state_stack[depth * 2 + 1];
    result = table[idx](obj);
    obj->state_depth -= 1;

    return result;
}

s32 WorldDoor_Step_0091(void *node) {
    WorldDoorObj *obj = node;
    DoorsAndGatesWorldDoorWork *work = obj->door_work;
    void *raw_target_slot = &gWorkMem_0460;
    void *raw_target = NULL;
    u8 room_id;

    memcpy(&raw_target, raw_target_slot, sizeof(u32));
    if (WorldGen_Math_0147(obj->owner, raw_target) != 0) {
        room_id = work->desc->side_a_room;
    } else {
        room_id = work->desc->side_b_room;
    }

    if (room_id != 0x80) {
        void *room_ctrl = WorldGen_Step_0030(room_id);
        if (room_ctrl != NULL) {
            WorldGen_Leaf_0026(room_ctrl);
            work->room_ctrl = room_ctrl;
        }
    }

    work->timer = 0xA;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    return 0;
}

s32 WorldDoor_Step_0092(void *node) {
    WorldDoorObj *obj = node;
    DoorsAndGatesWorldDoorWork *work = obj->door_work;

    if (work->room_ctrl != NULL) {
        gGameState.state_field_2908 |= 0x40;
        if (WorldGen_Leaf_0023(work->room_ctrl) == 0) {
            if (work->timer > 0) {
                work->timer -= 1;
                return 0;
            }
        }
        gGameState.state_field_2908 &= ~0x40;
    }

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    return 0;
}

s32 WorldDoor_Step_0093(void *node) {
    WorldDoorObj *obj = node;
    DoorsAndGatesWorldDoorWork *work = obj->door_work;
    void *raw_target_slot = &gWorkMem_0460;
    void *raw_target = NULL;
    u8 room_id;

    memcpy(&raw_target, raw_target_slot, sizeof(u32));
    if (WorldGen_Math_0147(obj->owner, raw_target) != 0) {
        room_id = work->desc->side_a_room;
    } else {
        room_id = work->desc->side_b_room;
    }

    if (room_id != 0x80) {
        void *room_ctrl = WorldGen_Step_0030(room_id);
        if (room_ctrl != NULL) {
            WorldGen_Leaf_0027(room_ctrl);
        }
    }

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    return 0;
}

void WorldDoor_Leaf_0094(void *node) {
    WorldDoorObj *obj = node;
    DoorsAndGatesWorldDoorWork *work = obj->door_work;
    u8 action_type = work->action_type;

    if ((action_type == 0xB) || (action_type == 2) || (action_type == 4)) {
        void *raw_focus = &gWorkMem_0309;
        DoorFocusState *focus = raw_focus;

        if (obj == focus->active_door) {
            focus->active_door = NULL;
        }
    }

    work->locked_or_active = 1;
    work->action_type = 0;
    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 0);
}

u8 WorldDoor_Leaf_0095(void *node) {
    WorldDoorObj *obj = node;

    if (obj == NULL) {
        return 0;
    }
    return obj->door_work->desc->state_id;
}

u8 WorldDoor_Leaf_0096(void *node) {
    WorldDoorObj *obj = node;

    if (obj == NULL) {
        return 0;
    }
    return obj->door_work->mode_1e;
}

s32 WorldDoor_Leaf_0097(void *node) {
    WorldDoorObj *obj = node;

    if (obj == NULL) {
        return 0;
    }
    if (obj->door_work->locked_or_active == 1) {
        return 1;
    }
    return 0;
}

u8 WorldDoor_Step_0098(void *node) {
    WorldDoorObj *obj = node;
    DoorsAndGatesWorldDoorWork *work;
    s32 result;

    if (obj == NULL) {
        return 0;
    }

    work = obj->door_work;
    if ((work->desc->flags & 0x200U) != 0U) {
        result = work->desc->check_fn(obj);
    } else {
        result = WorldDoor_Step_0099(obj);
    }

    if (gWorkMem_0481 != 0) {
        work->override_flag = 1;
        result = 1;
    }

    if (result == 1) {
        return 0;
    }
    return work->desc->state_id;
}

s32 WorldDoor_Step_0099(void *node) {
    WorldDoorObj *obj = node;
    CvlObjectNode *owner;
    DoorsAndGatesWorldDoorWork *work;
    DoorsAndGatesWorldDoorDesc *desc;
    void *raw_target_slot = &gWorkMem_0460;
    void *raw_target = NULL;
    s32 blocked = 0;
    s32 result = 0;
    u16 flags;

    if (obj == NULL) {
        return 0;
    }

    owner = obj->owner;
    work = obj->door_work;
    memcpy(&raw_target, raw_target_slot, sizeof(u32));

    desc = work->desc;
    flags = desc->flags;
    if ((flags & 0x1000U) != 0U) {
        u16 key_id = desc->key_id;
        s32 has_key = 0;

        if (key_id != 0U) {
            has_key = CoreObj_Leaf_0106(&gWorkMem_0431, key_id);
        }
        if (has_key != 0) {
            blocked = 1;
        }
    }

    desc = work->desc;
    flags = desc->flags;
    if ((flags & 0x2000U) != 0U) {
        u16 key_id = desc->key_id;
        s32 has_key = 0;

        if (key_id != 0U) {
            has_key = CoreObj_Leaf_0106(&gWorkMem_0431, key_id);
            desc = work->desc;
            flags = desc->flags;
        }
        if (has_key == 0) {
            blocked = 1;
        }
    }

    if (((flags & 0x100U) != 0U) && (blocked == 0)) {
        if (UiMenu_Leaf_0059(desc->prompt_id) != 0) {
            work->side_result = 1;
        } else {
            result = 1;
        }
        flags = work->desc->flags;
    }

    if (((flags & 1U) != 0U) && (blocked == 0)) {
        result = 1;
    }

    if ((flags & 0x10U) != 0U) {
        if ((WorldGen_Step_0145() != 0) && (blocked == 0)) {
            result = 1;
        }
    }

    if ((work->desc->flags & 0x20U) != 0U) {
        if ((WorldGen_Leaf_0146() != 0) && (blocked == 0)) {
            result = 1;
        }
    }

    if ((work->desc->flags & 0x40U) != 0U) {
        if ((WorldGen_Math_0147(owner, raw_target) != 0) && (blocked == 0)) {
            result = 1;
        }
    }

    if ((work->desc->flags & 0x80U) != 0U) {
        if ((WorldGen_Math_0147(owner, raw_target) == 0) && (blocked == 0)) {
            result = 1;
        }
    }

    return result & 0xFF;
}

u8 WorldDoor_Leaf_0100(void *node) {
    return WorldDoor_SetActionType(node, 1);
}

u8 WorldDoor_Leaf_0101(void *node) {
    return WorldDoor_SetActionType(node, 2);
}

u8 WorldDoor_Leaf_0102(void *node) {
    return WorldDoor_SetActionType(node, 3);
}

u8 WorldDoor_Leaf_0103(void *node) {
    return WorldDoor_SetActionType(node, 4);
}

u8 WorldDoor_Leaf_0104(void *node) {
    return WorldDoor_SetActionType(node, 8);
}
