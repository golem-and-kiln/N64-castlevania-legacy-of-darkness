/* Beta door and gate animation, state dispatch, and multi-part model setup. */

#include "game_api.h"
#include "world/doors_and_gates_beta.h"

#define DOOR_BETA_VEL_MAX 1.55555558f
#define DOOR_BETA_VEL_ACCEL 0.0864197537f
#define DOOR_BETA_SLIDE_STEP 0.600000024f
#define DOOR_BETA_SLIDE_DOUBLE_STEP 1.20000004768

static void WorldDoor_DispatchStep(DoorBetaObj *obj, void *table_raw) {
    const DoorBetaStateFunc *funcs = table_raw;
    DoorBetaStateSlot *slot;

    obj->state_depth++;
    slot = &obj->state_stack[obj->state_depth];
    slot->step++;
    funcs[slot->mode](obj);
    obj->state_depth--;
}

static void WorldDoor_InitModelPart(DoorBetaObj *obj, DoorBetaModelNode *part, void *asset_data) {
    part->level_id = gGameState.state_field_2B14;
    part->flags |= 0x800;
    part->flags |= 0x100;
    part->asset_data = asset_data;
    part->anim_data = WorldGen_Step_0104(asset_data, gGameState.state_field_2B14, 1);

    part->bytes_18[0] = gGameState.state_field_2B0C;
    part->bytes_18[1] = gGameState.state_field_2B0D;
    part->bytes_18[2] = gGameState.state_field_2B0E;
    part->bytes_18[3] = gGameState.pad_gs_2B0F[0];

    part->bytes_24[0] = gGameState.state_field_007C;
    part->bytes_24[1] = gGameState.state_field_007D;
    part->bytes_24[2] = gGameState.state_field_007E;
    part->bytes_24[3] = gGameState.state_field_007F;

    WorldGen_Leaf_0036(obj, part);
}

void WorldDoor_Leaf_0053(void *node) {
    DoorBetaObj *obj = node;
    DoorBetaData *data = obj->data;

    if (DOOR_BETA_VEL_MAX <= data->velocity) {
        data->velocity = DOOR_BETA_VEL_MAX;
    } else {
        data->velocity += DOOR_BETA_VEL_ACCEL;
    }

    data->open_pos += data->velocity;
    if (data->open_pos >= 28.0f) {
        data->open_pos = 28.0f;
        data->door_state = 1;
        data->velocity = 0.0f;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

s32 WorldDoor_Leaf_0054(void *node) {
    DoorBetaObj *obj = node;
    DoorBetaData *data = obj->data;

    data->door_state = 1;
    data->open_pos = 28.0f;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    return 0;
}

void WorldDoor_Leaf_0055(void) {
}

void WorldDoor_Leaf_0056(void *node) {
    DoorBetaObj *obj = node;
    DoorBetaData *data = obj->data;

    if (DOOR_BETA_VEL_MAX <= data->velocity) {
        data->velocity = DOOR_BETA_VEL_MAX;
    } else {
        data->velocity += DOOR_BETA_VEL_ACCEL;
    }

    data->open_pos -= data->velocity;
    if (data->open_pos <= 0.0f) {
        data->open_pos = 0.0f;
        data->door_state = 2;
        data->velocity = 0.0f;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

s32 WorldDoor_Leaf_0057(void *node) {
    DoorBetaObj *obj = node;
    DoorBetaData *data = obj->data;

    data->door_state = 2;
    data->open_pos = 0.0f;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    return 0;
}

void WorldDoor_Leaf_0058(void *node) {
    DoorBetaObj *obj = node;
    DoorBetaData *data = obj->data;

    if (DOOR_BETA_VEL_MAX <= data->velocity) {
        data->velocity = DOOR_BETA_VEL_MAX;
    } else {
        data->velocity += DOOR_BETA_VEL_ACCEL;
    }

    data->open_pos -= data->velocity * 4.0;
    if (data->open_pos <= 0.0f) {
        data->open_pos = 0.0f;
        data->door_state = 2;
        data->velocity = 0.0f;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void *WorldDoor_Step_0059(void *node) {
    DoorBetaObj *obj = node;
    DoorBetaData *data = obj->data;
    void *asset_table_raw = NULL;
    const DoorBetaModelAssetGroup *asset_groups;
    const DoorBetaModelAssetGroup *group;
    DoorBetaModelNode *root_model;
    DoorBetaModelNode *left_model;
    DoorBetaModelNode *right_model;
    s32 variant = 0;
    u32 ok_status = 1;
    void *ok_ptr = NULL;

    switch (gGameState.stage_overlay_index) {
        case DOOR_BETA_STAGE_23:
            asset_table_raw = gStaticData_1440;
            break;
        case DOOR_BETA_STAGE_40:
            asset_table_raw = gStaticData_1441;
            break;
        case DOOR_BETA_STAGE_41:
            asset_table_raw = gStaticData_1442;
            break;
        default:
            break;
    }

    if ((data->config->flags & 0x100) != 0) {
        variant = 1;
    }

    root_model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->model = root_model;
    if (root_model == NULL || asset_table_raw == NULL) {
        return NULL;
    }

    asset_groups = asset_table_raw;
    group = &asset_groups[variant];
    WorldDoor_InitModelPart(obj, root_model, group->root_asset);

    left_model = CoreObj_Math_0131(1, root_model);
    if (left_model == NULL) {
        CoreObj_Step_0117(root_model, 0);
        return NULL;
    }
    WorldDoor_InitModelPart(obj, left_model, group->left_asset);

    right_model = CoreObj_Math_0131(1, root_model);
    if (right_model == NULL) {
        CoreObj_Step_0117(root_model, 0);
        CoreObj_Step_0117(left_model, 0);
        return NULL;
    }
    WorldDoor_InitModelPart(obj, right_model, group->right_asset);

    obj->flags |= 0x1000;
    obj->collision_handle = WorldGen_Step_0103(root_model->asset_data, root_model->level_id);
    WorldGen_Step_0123(obj);

    data->active = 1;
    data->saved_callback = obj->callback;
    obj->callback = WorldDoor_Step_0015;

    memcpy(&ok_ptr, &ok_status, sizeof(ok_status));
    return ok_ptr;
}

s32 WorldDoor_Step_0060(void *node) {
    DoorBetaObj *obj = node;
    DoorBetaData *data = obj->data;

    if (data->current_action != 0 && data->current_action != data->prev_action) {
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 0);
    }

    switch (data->current_action) {
        case DOOR_BETA_ACTION_1:
        case DOOR_BETA_ACTION_10:
            WorldDoor_Step_0061(obj);
            break;
        case DOOR_BETA_ACTION_2:
            WorldDoor_Step_0062(obj);
            break;
        case DOOR_BETA_ACTION_3:
            WorldDoor_Step_0063(obj);
            break;
        case DOOR_BETA_ACTION_4:
            WorldDoor_Step_0064(obj);
            break;
        case DOOR_BETA_ACTION_11:
            WorldDoor_Step_0065(obj);
            break;
        case DOOR_BETA_ACTION_12:
            WorldDoor_Leaf_0074(obj);
            break;
        case DOOR_BETA_ACTION_13:
            WorldDoor_Leaf_0075(obj);
            break;
        default:
            break;
    }

    data->prev_action = data->current_action;
    return data->current_action;
}

void *WorldDoor_Step_0061(void *node) {
    DoorBetaObj *obj = node;

    WorldDoor_DispatchStep(obj, gStaticData_1443);
    WorldDoor_Math_0066(obj);
    return NULL;
}

void *WorldDoor_Step_0062(void *node) {
    DoorBetaObj *obj = node;

    WorldDoor_DispatchStep(obj, gStaticData_1444);
    WorldDoor_Math_0066(obj);
    return NULL;
}

void *WorldDoor_Step_0063(void *node) {
    DoorBetaObj *obj = node;

    WorldDoor_DispatchStep(obj, gStaticData_1445);
    WorldDoor_Math_0066(obj);
    return NULL;
}

void *WorldDoor_Step_0064(void *node) {
    DoorBetaObj *obj = node;

    WorldDoor_DispatchStep(obj, gStaticData_1446);
    WorldDoor_Math_0066(obj);
    return NULL;
}

void *WorldDoor_Step_0065(void *node) {
    DoorBetaObj *obj = node;

    WorldDoor_DispatchStep(obj, gStaticData_1447);
    WorldDoor_Math_0066(obj);
    return NULL;
}

void WorldDoor_Math_0066(void *node) {
    DoorBetaObj *obj = node;
    DoorBetaData *data = obj->data;
    DoorBetaModelNode *root_model = obj->model;
    DoorBetaSpawnData *spawn = obj->spawn_data;
    DoorBetaModelNode *left_model = root_model->first_child;
    DoorBetaModelNode *right_model = left_model->next_sibling;
    f32 sin_val = (f32)sins(spawn->yaw) / 32768.0f;
    f32 cos_val = (f32)coss(spawn->yaw) / 32768.0f;
    f32 half_open = data->open_pos / 2.0f;
    f32 neg_half_open = -data->open_pos / 2.0f;

    root_model->pos.y = spawn->pos.y + data->open_pos;

    left_model->pos.x = spawn->pos.x + (half_open * cos_val);
    left_model->pos.z = spawn->pos.z + (neg_half_open * sin_val);
    left_model->pos.y = spawn->pos.y + neg_half_open;

    right_model->pos.x = spawn->pos.x + (neg_half_open * cos_val);
    right_model->pos.z = spawn->pos.z + (half_open * sin_val);
    right_model->pos.y = spawn->pos.y + neg_half_open;
}

void WorldDoor_Leaf_0067(void) {
}

void WorldDoor_Leaf_0068(void *node) {
    DoorBetaObj *obj = node;
    DoorBetaData *data = obj->data;

    data->open_pos += DOOR_BETA_SLIDE_STEP;
    if (data->open_pos >= 20.0f) {
        data->open_pos = 20.0f;
        data->door_state = 1;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

s32 WorldDoor_Leaf_0069(void *node) {
    DoorBetaObj *obj = node;
    DoorBetaData *data = obj->data;

    data->door_state = 1;
    data->open_pos = 20.0f;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    return 0;
}

void WorldDoor_Leaf_0070(void) {
}

void WorldDoor_Leaf_0071(void *node) {
    DoorBetaObj *obj = node;
    DoorBetaData *data = obj->data;

    data->open_pos -= DOOR_BETA_SLIDE_STEP;
    if (data->open_pos <= 0.0f) {
        data->open_pos = 0.0f;
        data->door_state = 2;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

s32 WorldDoor_Leaf_0072(void *node) {
    DoorBetaObj *obj = node;
    DoorBetaData *data = obj->data;

    data->door_state = 2;
    data->open_pos = 0.0f;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    return 0;
}

void WorldDoor_Leaf_0073(void *node) {
    DoorBetaObj *obj = node;
    DoorBetaData *data = obj->data;

    data->open_pos = (f32)(data->open_pos - DOOR_BETA_SLIDE_DOUBLE_STEP);
    if (data->open_pos <= 0.0f) {
        data->open_pos = 0.0f;
        data->door_state = 2;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void *WorldDoor_Leaf_0074(void *node) {
    DoorBetaObj *obj = node;

    WorldDoor_DispatchStep(obj, gStaticData_1448);
    return NULL;
}

void *WorldDoor_Leaf_0075(void *node) {
    DoorBetaObj *obj = node;

    WorldDoor_DispatchStep(obj, gStaticData_1449);
    return NULL;
}

s32 WorldDoor_Leaf_0076(void *node) {
    DoorBetaObj *obj = node;

    Archive_Math_0176(0x2A8, &obj->model->pos);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    return 0;
}

s32 WorldDoor_Leaf_0077(void *node) {
    DoorBetaObj *obj = node;
    void *active_door_raw = gWorkMem_0312;
    void **active_door_slot = active_door_raw;

    obj->data->current_action = 0xA;
    *active_door_slot = obj;
    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 0);
    return 0;
}

void *WorldDoor_Leaf_0078(void *node) {
    DoorBetaObj *obj = node;

    if (obj->data->mode_flag != 0x80) {
        WorldDoor_DispatchStep(obj, gStaticData_1450);
        return NULL;
    }

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    return NULL;
}
