/* Bell Alcove stage prop lifecycle, spinning bell model animation, and cleanup. */

#include "game_api.h"
#include "stages/stage_bell_alcove.h"

static void StageBellAlcove_DispatchState(u8 state_id, void *node) {
    switch (state_id) {
        case BELL_ALCOVE_STATE_INIT:
            StageBellAlcove_Step_0002(node);
            break;
        case BELL_ALCOVE_STATE_SPIN:
            StageBellAlcove_Leaf_0003(node);
            break;
        case BELL_ALCOVE_STATE_DESTROY:
            StageBellAlcove_Leaf_0004(node);
            break;
        default:
            break;
    }
}

static void StageBellAlcove_AdvanceState(StageBellAlcoveObj *obj) {
    u8 *slot = &obj->state_stack[obj->state_depth * 2];

    slot[0]++;
    StageBellAlcove_DispatchState(slot[1], obj);
}

static void StageBellAlcove_SyncModelColors(StageBellAlcoveModel *model) {
    model->fog_color_18[0] = gGameState.state_field_2B0C;
    model->fog_color_18[1] = gGameState.state_field_2B0D;
    model->fog_color_18[2] = gGameState.state_field_2B0E;
    model->fog_color_18[3] = gGameState.pad_gs_2B0F[0];
    model->env_color_24[0] = gGameState.state_field_007C;
    model->env_color_24[1] = gGameState.state_field_007D;
    model->env_color_24[2] = gGameState.state_field_007E;
    model->env_color_24[3] = gGameState.state_field_007F;
}

void *StageBellAlcove_Leaf_0001(void *node) {
    StageBellAlcoveObj *obj = node;

    obj->state_depth++;
    StageBellAlcove_AdvanceState(obj);
    obj->state_depth--;
    return NULL;
}

void *StageBellAlcove_Step_0002(void *node) {
    StageBellAlcoveObj *obj = node;
    StageBellAlcoveModel *model;
    u32 dlist_seg_addr = CVL_SEG06_OFF_0046F0;
    void *dlist_ptr = NULL;
    s32 speed;

    model = CoreObj_Math_0131(1, gWorkMem_0319);
    obj->model = model;
    if (model == NULL) {
        obj->destroy_cb(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, model);
    model->dlist_addr = CVL_SEG06_OFF_0046F0;
    model->flags |= 0x900U;
    model->env_param_40 = gGameState.state_field_2B14;
    StageBellAlcove_SyncModelColors(model);
    memcpy(&dlist_ptr, &dlist_seg_addr, sizeof(dlist_seg_addr));
    model->render_handle = WorldGen_Step_0104(dlist_ptr, gGameState.state_field_2B14, 8);

    speed = (CoreObj_Leaf_0102(0) & 0xFFF) + 0x10;
    obj->target_spin_speed = speed;
    obj->spin_speed = speed;
    obj->spin_timer = (CoreObj_Leaf_0102(0) & 0x1FF) + 0x1E;
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    StageBellAlcove_AdvanceState(obj);
    return NULL;
}

void *StageBellAlcove_Leaf_0003(void *node) {
    StageBellAlcoveObj *obj = node;
    StageBellAlcoveModel *model = obj->model;

    if (WorldGen_Step_0034(obj, obj->stage_data + 1) != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        StageBellAlcove_AdvanceState(obj);
        return NULL;
    }

    StageBellAlcove_SyncModelColors(model);
    model->rot_x -= obj->spin_speed;
    if (obj->spin_speed < obj->target_spin_speed) {
        obj->spin_speed += 0x1B;
    } else if (obj->target_spin_speed < obj->spin_speed) {
        obj->spin_speed -= 0x1B;
    }

    obj->spin_timer--;
    if (obj->spin_timer == 0) {
        obj->target_spin_speed = (CoreObj_Leaf_0102(0) & 0xFFF) + 0x10;
        obj->spin_timer = (CoreObj_Leaf_0102(0) & 0x1FF) + 0x1E;
    }
    return NULL;
}

void StageBellAlcove_Leaf_0004(void *node) {
    StageBellAlcoveObj *obj = node;

    obj->destroy_cb(obj);
}
