/* Rose Garden alpha fade controller object for visibility and collision toggling. */

#include "game_api.h"
#include "stages/stage_rose_garden_alpha.h"

#define ROSE_GARDEN_RENDER_FLAGS      0x08E0U
#define ROSE_GARDEN_SEG06_FLAG        0x40000000U
#define ROSE_GARDEN_ALPHA_STEP        1.7f
#define ROSE_GARDEN_ALPHA_MAX         255.0f
#define ROSE_GARDEN_ALPHA_SCALE       0.06f
#define ROSE_GARDEN_VISUAL_TYPE       4
#define ROSE_GARDEN_ACTIVE_STATE      1

static void StageRoseGarden_DispatchState(StageRoseGardenObject *obj, u8 state_id) {
    switch (state_id) {
        case ROSE_GARDEN_STATE_FADE_IN:
            StageRoseGarden_Leaf_0029(obj);
            break;
        case ROSE_GARDEN_STATE_HOLD_VISIBLE:
            StageRoseGarden_Leaf_0030(obj);
            break;
        case ROSE_GARDEN_STATE_FADE_OUT:
            StageRoseGarden_Leaf_0031(obj);
            break;
        case ROSE_GARDEN_STATE_WAIT_REACTIVATE:
            StageRoseGarden_Leaf_0032(obj);
            break;
        case ROSE_GARDEN_STATE_DESTROY:
            StageRoseGarden_Leaf_0033(obj);
            break;
        default:
            break;
    }
}

void StageRoseGarden_Math_0027(void *node) {
    StageRoseGardenObject *obj = node;
    StageRoseGardenParams *params = obj->params;
    StageRoseGardenVisual *visual;
    void *model_arg = NULL;

    memcpy(&model_arg, gStaticData_1621, sizeof(u32));
    visual = CoreObj_Math_0131(ROSE_GARDEN_VISUAL_TYPE, model_arg);
    obj->visual = visual;
    if (visual == NULL) {
        obj->callback(obj);
        return;
    }

    visual->render_flags |= ROSE_GARDEN_RENDER_FLAGS;
    visual->pos.x = params->pos.x;
    visual->pos.y = params->pos.y;
    visual->scale.x = ROSE_GARDEN_ALPHA_SCALE;
    visual->scale.y = ROSE_GARDEN_ALPHA_SCALE;
    visual->scale.z = ROSE_GARDEN_ALPHA_SCALE;
    visual->pos.z = params->pos.z;
    visual->color_r = 0xFFU;
    visual->color_g = 0xFFU;
    visual->color_b = 0xFFU;
    visual->color_a = 0xFFU;
    visual->display_list = CVL_SEG06_OFF_003AC8 | ROSE_GARDEN_SEG06_FLAG;
    visual->work_mem = gWorkMem_0475;
    obj->alpha = ROSE_GARDEN_ALPHA_MAX;
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void *StageRoseGarden_Leaf_0028(void *node) {
    StageRoseGardenObject *obj = node;
    StageRoseGardenVisual *visual = obj->visual;
    s16 depth = (s16)(obj->state_depth + 1);
    s16 col_result;

    obj->state_depth = depth;
    obj->state_stack[depth].counter++;
    StageRoseGarden_DispatchState(obj, obj->state_stack[depth].state_id);
    obj->state_depth--;

    visual->color_a = (u8)(s32)obj->alpha;
    if (gWorkMem_0480 != ROSE_GARDEN_ACTIVE_STATE) {
        visual->flags |= CVL_FLAG_HIGH_BIT16;
        return NULL;
    }

    col_result = WorldMech_Leaf_0039();
    if (col_result >= 0) {
        visual->flags &= (u16)~CVL_FLAG_HIGH_BIT16;
    } else {
        col_result = 0;
        visual->flags |= CVL_FLAG_HIGH_BIT16;
    }
    visual->collision_result = col_result;
    return NULL;
}

void StageRoseGarden_Leaf_0029(void *node) {
    StageRoseGardenObject *obj = node;

    obj->alpha += ROSE_GARDEN_ALPHA_STEP;
    if ((f64)obj->alpha > 255.0) {
        obj->alpha = ROSE_GARDEN_ALPHA_MAX;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageRoseGarden_Leaf_0030(void *node) {
    StageRoseGardenObject *obj = node;

    if (gWorkMem_0480 != ROSE_GARDEN_ACTIVE_STATE) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageRoseGarden_Leaf_0031(void *node) {
    StageRoseGardenObject *obj = node;

    obj->alpha -= ROSE_GARDEN_ALPHA_STEP;
    if ((f64)obj->alpha < 0.0) {
        obj->alpha = 0.0f;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageRoseGarden_Leaf_0032(void *node) {
    StageRoseGardenObject *obj = node;

    if (gWorkMem_0480 == ROSE_GARDEN_ACTIVE_STATE) {
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 0);
    }
}

void StageRoseGarden_Leaf_0033(void *node) {
    StageRoseGardenObject *obj = node;

    obj->callback(obj);
}
