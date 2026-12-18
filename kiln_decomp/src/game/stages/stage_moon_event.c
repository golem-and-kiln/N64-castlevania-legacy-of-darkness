/* Moon event stage overlay: initializes, updates, and toggles the moon F3D display object. */

#include "game_api.h"
#include "stages/stage_moon_event.h"

#define MOON_RENDER_FLAG_A 0x0800U
#define MOON_RENDER_FLAG_B 0x0100U
#define MOON_RENDER_FLAG_C 0x0040U

static u8 sMoonDispEnabled = 1;

static void StageMoonEvent_SyncColors(StageMoonF3dModel *model) {
    memcpy(&model->fog_color, &gGameState.state_field_2B0C, sizeof(model->fog_color));
    memcpy(&model->light_color, &gGameState.state_field_007C, sizeof(model->light_color));
}

static void StageMoonEvent_SyncDisplayFlag(StageMoonF3dModel *model) {
    if (sMoonDispEnabled == 1) {
        model->display_flags &= (u16)(~CVL_FLAG_HIGH_BIT16);
    } else {
        model->display_flags |= CVL_FLAG_HIGH_BIT16;
    }
}

void *StageMoonEvent_Leaf_0001(void *node) {
    StageMoonEventObj *obj = node;
    s16 depth;
    s32 slot_base;
    u8 handler_index;

    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    slot_base = depth * 2;
    obj->state_stack[slot_base]++;
    handler_index = obj->state_stack[slot_base + 1];

    switch (handler_index) {
        case STAGE_MOON_STEP_INIT:
            StageMoonEvent_Step_0002(obj);
            break;
        case STAGE_MOON_STEP_UPDATE:
            StageMoonEvent_Step_0003(obj);
            break;
        default:
            break;
    }

    obj->state_depth--;
    return NULL;
}

void StageMoonEvent_Step_0002(void *node) {
    StageMoonEventObj *obj = node;
    StageMoonF3dModel *model;
    void *dlist_ptr = NULL;
    u32 dlist_off = CVL_SEG06_OFF_00ED30;
    s32 work_mem = 0;

    model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->model = model;
    if (model == NULL) {
        obj->callback(obj);
        return;
    }

    model->render_flags |= MOON_RENDER_FLAG_A;
    model->render_flags |= MOON_RENDER_FLAG_B;
    model->dlist_offset = CVL_SEG06_OFF_00ED30;
    model->render_flags |= MOON_RENDER_FLAG_C;

    memcpy(&work_mem, &gWorkMem_0473, sizeof(work_mem) < sizeof(gWorkMem_0473) ? sizeof(work_mem) : sizeof(gWorkMem_0473));
    model->work_mem_value = work_mem;

    memcpy(&dlist_ptr, &dlist_off, sizeof(dlist_off) < sizeof(dlist_ptr) ? sizeof(dlist_off) : sizeof(dlist_ptr));
    model->alloc_handle = WorldGen_Step_0104(dlist_ptr, work_mem, 8);

    StageMoonEvent_SyncColors(model);
    WorldGen_Leaf_0036(obj, model);
    StageMoonEvent_SyncDisplayFlag(model);

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

s32 StageMoonEvent_Step_0003(void *node) {
    StageMoonEventObj *obj = node;
    StageMoonF3dModel *model = obj->model;

    if (WorldGen_Step_0034(obj, obj->stage_data + 4) != 0) {
        obj->callback(obj);
        return 0;
    }

    StageMoonEvent_SyncColors(model);
    StageMoonEvent_SyncDisplayFlag(model);
    return 0;
}

void StageMoonEvent_Leaf_0004(void) {
    sMoonDispEnabled = 1;
}

void StageMoonEvent_Leaf_0005(void) {
    sMoonDispEnabled = 0;
}
