/* Art Tower door/gate state machine, opening animation, and smoke particle effects. */

#include "game_api.h"
#include "stages/stage_art_tower_alpha.h"

static const ArtTowerDoorConfig sDoorConfigTable[] = {
    { -254.0f, 0x013EU, 0U },
};

static const s16 sSignChoices[2] = { 1, -1 };

static void StageArtTower_DispatchState(void *node, u8 index) {
    switch (index) {
        case ART_TOWER_STATE_INIT:
            StageArtTower_Math_0028(node);
            break;
        case ART_TOWER_STATE_STEP_MAIN:
            StageArtTower_Step_0029(node);
            break;
        case ART_TOWER_STATE_STEP_CHECK:
            StageArtTower_Leaf_0030(node);
            break;
        case ART_TOWER_STATE_RAISE_DOOR:
            StageArtTower_Leaf_0035(node);
            break;
        case ART_TOWER_STATE_DOOR_WAIT: {
            s32 arg_bits = 0;
            memcpy(&arg_bits, &node,
                   sizeof(arg_bits) < sizeof(node) ? sizeof(arg_bits) : sizeof(node));
            WorldDoor_Leaf_0004(arg_bits);
            break;
        }
        case ART_TOWER_STATE_CHECK_TARGET_MATCH:
            StageArtTower_Leaf_0031(node);
            break;
        case ART_TOWER_STATE_CHECK_TARGET_CLEAR:
            StageArtTower_Leaf_0032(node, 0, NULL);
            break;
        case ART_TOWER_STATE_SET_EVENT_CODE:
            StageArtTower_Leaf_0033(node);
            break;
        case ART_TOWER_STATE_DOOR_IDLE_0:
        case ART_TOWER_STATE_DOOR_IDLE_1:
        case ART_TOWER_STATE_DOOR_IDLE_2:
            WorldDoor_Leaf_0006(node);
            break;
        case ART_TOWER_STATE_PLAY_OPEN_SFX:
            StageArtTower_Leaf_0034(node);
            break;
        default:
            break;
    }
}

static void StageArtTower_StepStateTable(ArtTowerObject *obj, u8 base_offset) {
    ArtTowerStateSlot *slot;

    obj->state_depth++;
    slot = &obj->state_stack[obj->state_depth];
    slot->step_count++;
    StageArtTower_DispatchState(obj, (u8)(base_offset + slot->func_index));
    obj->state_depth--;
}

void *StageArtTower_Leaf_0027(void *node) {
    ArtTowerObject *obj = node;

    StageArtTower_StepStateTable(obj, 0U);
    return NULL;
}

void StageArtTower_Math_0028(void *node) {
    ArtTowerObject *obj = node;
    ArtTowerFigure *fig;
    u32 seg_off = CVL_SEG06_OFF_013FD8;
    void *seg_ptr = NULL;
    s32 work_handle = 0;
    u32 val_2b0c = 0;
    u32 val_007c = 0;
    s32 flag_set = 0;
    u16 bit_index;

    obj->door_cfg = &sDoorConfigTable[obj->spawn_params->door_id];
    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->figure = fig;
    if (fig == NULL) {
        obj->step_fn(obj);
        return;
    }

    fig->flags |= 0x800U;
    memcpy(&seg_ptr, &seg_off,
           sizeof(seg_off) < sizeof(seg_ptr) ? sizeof(seg_off) : sizeof(seg_ptr));
    fig->seg_ptr = seg_ptr;
    fig->flags |= 0x100U;
    memcpy(&work_handle, &gWorkMem_0473, sizeof(work_handle));
    fig->work_handle = work_handle;
    fig->model_info = WorldGen_Step_0104(seg_ptr, work_handle, 1);

    memcpy(&val_2b0c, &gGameState.state_field_2B0C, sizeof(val_2b0c));
    memcpy(&val_007c, &gGameState.state_field_007C, sizeof(val_007c));
    fig->state_2b0c = val_2b0c;
    fig->state_007c = val_007c;

    WorldGen_Leaf_0036(obj, fig);
    fig->offset_y = -282.0f;
    WorldGen_Step_0123(obj);

    obj->saved_step_fn = obj->step_fn;
    obj->flags |= 0x800U;
    obj->step_fn = StageArtTower_Step_0038;
    obj->render_fn = StageArtTower_Step_0037;
    obj->flags |= 0x1000U;
    obj->collision_data = WorldGen_Step_0103(fig->seg_ptr, fig->work_handle);

    bit_index = obj->door_cfg->bit_index;
    if (bit_index != 0U) {
        flag_set = CoreObj_Leaf_0106(gWorkMem_0431, bit_index);
    }
    if (flag_set != 0) {
        fig->offset_y = obj->door_cfg->target_y;
        obj->is_open = 1U;
    }

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

void *StageArtTower_Step_0029(void *node) {
    ArtTowerObject *obj = node;
    ArtTowerFigure *fig = obj->figure;
    u32 val_2b0c = 0;
    u32 val_007c = 0;

    memcpy(&val_2b0c, &gGameState.state_field_2B0C, sizeof(val_2b0c));
    memcpy(&val_007c, &gGameState.state_field_007C, sizeof(val_007c));
    fig->state_2b0c = val_2b0c;
    fig->state_007c = val_007c;

    WorldGen_Leaf_0159(fig, &obj->pos);
    if (obj->is_open == 0U) {
        StageArtTower_StepStateTable(obj, 2U);
    }
    return NULL;
}

void *StageArtTower_Leaf_0030(void *node) {
    ArtTowerObject *obj = node;

    StageArtTower_StepStateTable(obj, 5U);
    return NULL;
}

void StageArtTower_Leaf_0031(void *node) {
    ArtTowerObject *obj = node;
    void *raw_table = gLookupRecordTable;
    const ArtTowerLookupEntry *entries = raw_table;
    u32 count = 0;
    u32 i;

    memcpy(&count, gLookupRecordCount, sizeof(count));
    for (i = 0; i < count; i++) {
        const s16 *target_id = entries[i].target_id;
        if (target_id != NULL && *target_id == 0x20EA) {
            CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
            return;
        }
    }
}

void StageArtTower_Leaf_0032(void *node, s32 unused_param, void *unused_ctx) {
    ArtTowerObject *obj = node;
    void *raw_table = gLookupRecordTable;
    const ArtTowerLookupEntry *entries = raw_table;
    u32 count = 0;
    u32 i;

    (void)unused_param;
    (void)unused_ctx;

    memcpy(&count, gLookupRecordCount, sizeof(count));
    for (i = 0; i < count; i++) {
        const s16 *target_id = entries[i].target_id;
        if (target_id != NULL && *target_id == 0x20EA) {
            return;
        }
    }
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

void StageArtTower_Leaf_0033(void *node) {
    ArtTowerObject *obj = node;

    gWorkMem_0494 = 0x3AU;
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

void StageArtTower_Leaf_0034(void *node) {
    ArtTowerObject *obj = node;

    Archive_Math_0176(0x187U, &obj->figure->offset_y);
    obj->state_stack[obj->state_depth - 1].step_count = 0U;
    CoreObj_Leaf_0037(&obj->state_stack[0], &obj->state_depth);
}

void StageArtTower_Leaf_0035(void *node) {
    ArtTowerObject *obj = node;
    ArtTowerFigure *fig = obj->figure;
    const f32 step_y = 0.200000003f;

    fig->offset_y += step_y;
    if (obj->door_cfg->target_y <= fig->offset_y) {
        fig->offset_y = obj->door_cfg->target_y;
        Bitset_SetBit(gWorkMem_0431, obj->door_cfg->bit_index);
        Archive_Step_0184(0x8187);
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }

    if ((gWorkMem_0421 & 3U) == 0U) {
        Vec3f spawn_pos;
        Vec3f velocity;
        f64 rand_norm;
        f32 lateral_mag;
        s32 sign_idx;
        void *sprite;

        rand_norm = (f64)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001;
        lateral_mag = (f32)(rand_norm * 19.0);
        spawn_pos.x = -264.0f;
        sign_idx = CoreObj_Leaf_0102(2);
        spawn_pos.z = ((f32)sSignChoices[sign_idx] * lateral_mag) + -104.0f;

        if ((f64)lateral_mag >= 15.0) {
            f64 y_rand = (f64)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001;
            spawn_pos.y = (f32)(117.0 - (y_rand * 10.0));
        } else {
            spawn_pos.y = 117.0f;
        }

        sprite = UiSprite_Step_0114(0, 0x1E, 0x1E, &spawn_pos, NULL, 0x20000000);
        if (sprite != NULL) {
            ArtTowerCallbackFn callback = StageArtTower_Leaf_0036;
            void *callback_ptr = NULL;

            velocity.x = (f32)(((f64)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * 0.1) + 0.1);
            velocity.y = (f32)(((f64)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * 0.1) + 0.1);
            velocity.z = (f32)(((f64)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * 0.1) + 0.1);
            UiSprite_Math_0138(sprite, &velocity, 0x8000U);
            memcpy(&callback_ptr, &callback,
                   sizeof(callback) < sizeof(callback_ptr) ? sizeof(callback) : sizeof(callback_ptr));
            UiSprite_Step_0152(sprite, callback_ptr);
        }
    }
}

void *StageArtTower_Leaf_0036(void *node) {
    ArtTowerSpriteSubData *sub = UiSprite_Step_0160(node);

    sub->fade_val = (f32)((f64)sub->fade_val - 0.1);
    return NULL;
}

s32 StageArtTower_Step_0037(void *node, void *ctx) {
    ArtTowerObject *obj = node;

    WorldGen_Leaf_0157(obj->figure, ctx, &obj->pos);
    return 0;
}

s32 StageArtTower_Step_0038(void *node) {
    ArtTowerObject *obj = node;

    WorldGen_Leaf_0125(obj);
    return obj->saved_step_fn(obj);
}

void StageArtTower_Leaf_0039(void *node) {
    ArtTowerObject *obj = node;

    obj->step_fn(obj);
}

void StageArtTower_Leaf_0040(void) {
}

void StageArtTower_Leaf_0041(void) {
}

void StageArtTower_Leaf_0042(void) {
}

void StageArtTower_Leaf_0043(void) {
}
