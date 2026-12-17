/*
 * Controller analog stick processing, skeleton pose mirroring, and buffered spatial save-slot helpers.
 */

#include "game_api.h"
#include "input/controller_and_save_beta.h"
#include <math.h>

#define INPUT_STICK_RANGE        75.0f
#define INPUT_TRIG_SCALE         32768.0f
#define INPUT_FLAG_STICK_ACTIVE  CVL_FLAG_HIGH_BIT32
#define INPUT_FLAG_STICK_PRESSED 0x40000000U

static void InputSave_NegateChildRotations(InputSaveSkelNode *cur, s32 depth) {
    s32 step;

    for (step = 0; step < depth; step++) {
        cur->rot_x = -cur->rot_x;
        cur->rot_y = -cur->rot_y;
        cur = cur->first_child;
    }
}

static void InputSave_SwapPairChain(InputSaveSkelNode *left, InputSaveSkelNode *right, s32 swap_pos) {
    s32 step;

    for (step = 0; step < 3; step++) {
        if (swap_pos != 0) {
            InputSave_Leaf_0056(left, right);
        } else {
            InputSave_Leaf_0055(left, right);
        }
        left = left->first_child;
        right = right->first_child;
    }
}

static void InputSave_MirrorSkeleton(void *root_raw, s32 include_upper, s32 swap_pos) {
    InputSaveSkelNode *root = root_raw;
    InputSaveSkelNode *branch;
    InputSaveSkelNode *left;
    InputSaveSkelNode *right;

    if (include_upper != 0) {
        InputSave_NegateChildRotations(root->first_child, 3);
    } else {
        InputSave_NegateChildRotations(root->first_child->first_child, 2);
    }

    branch = root->first_child->first_child;
    left = branch->first_child->next_sibling;
    right = left->next_sibling;
    InputSave_SwapPairChain(left, right, swap_pos);

    if (include_upper != 0) {
        left = branch->next_sibling;
        right = left->next_sibling;
        InputSave_SwapPairChain(left, right, swap_pos);
    }
}

static void *InputSave_UpdateAndDispatchSlot(
    void *grid_raw,
    void *coord_x,
    s32 coord_y,
    s32 param,
    s32 check_flag,
    s32 use_alt,
    void *callback
) {
    InputSaveGridEntry *entries = grid_raw;
    InputSaveGridSlot *active_slot = &entries[0].slots[entries[0].flags & 1];
    s32 cell_x = 0;
    s32 cell_y = 0;
    s16 sector_idx;
    InputSaveGridSlot *result_slot = NULL;
    s32 query_y = coord_y;

    CoreMath_Math_0089(&active_slot->coord_x, active_slot->coord_y, &active_slot->cell_x, &active_slot->cell_y);
    sector_idx = CoreMath_Math_0089(coord_x, query_y, &cell_x, &cell_y);

    if ((check_flag == 0) || ((entries[0].flags & 2) == 0)) {
        void *selected_entry = &entries[sector_idx];

        if (use_alt == 2) {
            (void)CoreMath_Step_0079(selected_entry, &cell_x, &cell_y, (f32)param);
            (void)callback;
        } else if (use_alt == 1) {
            (void)CoreMath_Step_0082(selected_entry, cell_x, &cell_y, (f32)param, callback);
        } else {
            (void)CoreMath_Step_0081(selected_entry, &cell_x, &cell_y, (f32)param, callback);
        }
    }

    if (result_slot != NULL) {
        memcpy(&result_slot->coord_x, &coord_x, sizeof(result_slot->coord_x));
        result_slot->coord_y = coord_y;
    }

    return result_slot;
}

s32 InputSave_Leaf_0051(void *key, void *owner, s32 mode) {
    InputSaveWatchRoot *root = CoreObj_Step_0056(0xA);
    InputSaveActiveWatchList *list = (root != NULL) ? root->list : NULL;
    s32 result = 0;
    s32 i;

    if (list == NULL) {
        return 0;
    }

    switch ((u32)mode) {
    case 0U:
        if (list->count < 20) {
            s32 idx = list->count;
            list->entries[idx].key = key;
            list->entries[idx].owner = owner;
            list->entries[idx].state_flag = 0U;
            list->count = idx + 1;
            list->entries[idx + 1].trailing_tag = 0U;
        }
        break;
    case 1U:
        for (i = 0; i < list->count; i++) {
            if (list->entries[i].key == key) {
                InputSaveWatchedOwner *matched = list->entries[i].owner;

                if ((matched != NULL) && (list->entries[i].state_flag == 0U)) {
                    InputSaveOwnerCounter *counter = matched->counter;

                    if (counter != NULL) {
                        counter->hit_count++;
                    }
                }
                list->entries[i].key = NULL;
                break;
            }
        }
        break;
    case 2U:
        for (i = 0; i < list->count; i++) {
            if (list->entries[i].key == key) {
                list->entries[i].key = NULL;
                break;
            }
        }
        break;
    case 4U:
        if (list->count < 20) {
            s32 idx = list->count;
            list->entries[idx].key = key;
            list->entries[idx].owner = owner;
            list->entries[idx].state_flag = 1U;
            list->count = idx + 1;
            list->entries[idx + 1].trailing_tag = 0U;
        }
        break;
    case 8U:
        for (i = 0; i < list->count; i++) {
            if (list->entries[i].owner == owner) {
                result++;
            }
        }
        break;
    default:
        break;
    }

    return result;
}

s32 InputSave_Leaf_0052(s32 flags) {
    if (flags == 0) {
        return 0;
    }
    if (flags >= 0) {
        return 0;
    }
    return 1;
}

void InputSave_Math_0053(void *stick_raw, void *out_input_raw) {
    InputSaveStickState *stick = stick_raw;
    void *deadzone_raw = &gStaticData_0613;
    const f64 *deadzone = deadzone_raw;
    void *camera_slot_raw = gStaticData_1622;
    InputSaveCameraRef **camera_ptr = camera_slot_raw;
    InputSaveCameraRef *camera = *camera_ptr;
    u32 prev_flags;
    u32 flags;
    f32 stick_x_f;
    f32 stick_y_f;
    f32 stick_mag;
    f32 prev_dir_x;
    f32 prev_dir_y;
    s16 cam_yaw = 0;

    CoreObj_Leaf_0011(&stick->cur, &stick->prev, 0xE);
    CoreObj_Leaf_0011(out_input_raw, &stick->cur, 0xE);

    flags = 0;
    prev_flags = stick->flags;
    if (stick->cur.button_b != 0) {
        flags = 2;
    }
    if (stick->cur.button_c != 0) {
        flags |= 1;
    }

    stick->angle_raw = (s16)CoreObj_Leaf_0110(stick->cur.stick_y, stick->cur.stick_x);

    stick_x_f = (f32)stick->cur.stick_x;
    stick_y_f = (f32)stick->cur.stick_y;
    stick_mag = sqrtf((stick_x_f * stick_x_f) + (stick_y_f * stick_y_f)) / INPUT_STICK_RANGE;
    stick->stick_mag = stick_mag;

    if ((f64)stick_mag < *deadzone) {
        stick->stick_mag = 0.0f;
    } else {
        if ((f64)stick->stick_mag > 1.0) {
            stick->stick_mag = 1.0f;
        }
        flags |= INPUT_FLAG_STICK_ACTIVE;
        if ((prev_flags & INPUT_FLAG_STICK_ACTIVE) == 0) {
            flags |= INPUT_FLAG_STICK_PRESSED;
        }
    }

    stick->cos_raw = (f32)coss((u16)(-stick->angle_raw)) / INPUT_TRIG_SCALE;
    stick->sin_raw = (f32)sins((u16)(-stick->angle_raw)) / INPUT_TRIG_SCALE;

    prev_dir_x = stick->dir_x;
    prev_dir_y = stick->dir_y;
    stick->dir_x = stick->stick_mag * stick->cos_raw;
    stick->delta_x = stick->dir_x - prev_dir_x;
    stick->dir_y = stick->stick_mag * stick->sin_raw;
    stick->delta_y = stick->dir_y - prev_dir_y;

    if (camera != NULL) {
        cam_yaw = camera->yaw;
    }

    stick->angle_cam = cam_yaw + stick->angle_raw;
    stick->cos_cam = (f32)coss((u16)(-stick->angle_cam)) / INPUT_TRIG_SCALE;
    stick->sin_cam = (f32)sins((u16)(-stick->angle_cam)) / INPUT_TRIG_SCALE;
    stick->flags = flags;
    stick->world_x = stick->stick_mag * stick->cos_cam;
    stick->accum_x += stick->world_x;
    stick->world_y = stick->stick_mag * stick->sin_cam;
    stick->accum_y += stick->world_y;
}

void InputSave_Leaf_0054(s32 unused_param) {
    (void)unused_param;
}

void InputSave_Leaf_0055(void *first_raw, void *second_raw) {
    InputSaveSkelNode *first = first_raw;
    InputSaveSkelNode *second = second_raw;
    s16 saved_x;
    s16 saved_y;
    s16 saved_z;

    saved_x = first->rot_x;
    first->rot_x = -second->rot_x;
    second->rot_x = -saved_x;

    saved_y = first->rot_y;
    first->rot_y = -second->rot_y;
    second->rot_y = -saved_y;

    saved_z = first->rot_z;
    first->rot_z = second->rot_z;
    second->rot_z = saved_z;
}

void InputSave_Leaf_0056(void *first_raw, void *second_raw) {
    InputSaveSkelNode *first = first_raw;
    InputSaveSkelNode *second = second_raw;
    f32 saved_x;
    f32 saved_y;
    f32 saved_z;

    saved_x = first->pos_x;
    first->pos_x = second->pos_x;
    second->pos_x = saved_x;

    saved_y = first->pos_y;
    first->pos_y = second->pos_y;
    second->pos_y = saved_y;

    saved_z = first->pos_z;
    first->pos_z = second->pos_z;
    second->pos_z = saved_z;
}

void InputSave_Leaf_0057(s32 unused_param) {
    (void)unused_param;
}

void InputSave_Step_0058(void *root_raw) {
    InputSave_MirrorSkeleton(root_raw, 1, 0);
}

void InputSave_Step_0059(void *root_raw) {
    InputSave_MirrorSkeleton(root_raw, 1, 1);
}

void InputSave_Step_0060(s32 mode) {
    switch (mode) {
    case INPUT_SAVE_MIRROR_NONE:
        InputSave_Leaf_0057(0);
        break;
    case INPUT_SAVE_MIRROR_ROT:
        InputSave_Step_0058(NULL);
        break;
    case INPUT_SAVE_MIRROR_POS:
        InputSave_Step_0059(NULL);
        break;
    default:
        break;
    }
}

void InputSave_Leaf_0061(s32 unused_param) {
    (void)unused_param;
}

void InputSave_Step_0062(void *root_raw) {
    InputSave_MirrorSkeleton(root_raw, 0, 0);
}

void InputSave_Step_0063(void *root_raw) {
    InputSave_MirrorSkeleton(root_raw, 0, 1);
}

void InputSave_Step_0064(s32 mode) {
    switch (mode) {
    case INPUT_SAVE_MIRROR_NONE:
        InputSave_Leaf_0061(0);
        break;
    case INPUT_SAVE_MIRROR_ROT:
        InputSave_Step_0062(NULL);
        break;
    case INPUT_SAVE_MIRROR_POS:
        InputSave_Step_0063(NULL);
        break;
    default:
        break;
    }
}

void InputSave_Step_0065(s32 kind, u16 param) {
    CoreMath_Step_0055(NULL, 0x10, (s8)kind, 0, param);
}

void *InputSave_Step_0066(void *grid_raw, void *coord_x, s32 coord_y, s32 param) {
    return InputSave_UpdateAndDispatchSlot(grid_raw, coord_x, coord_y, param, 0, 0, CoreMath_Leaf_0066);
}

void *InputSave_Step_0067(void *grid_raw, void *coord_x, s32 coord_y, s32 param) {
    return InputSave_UpdateAndDispatchSlot(grid_raw, coord_x, coord_y, param, 0, 0, CoreMath_Step_0076);
}

void *InputSave_Step_0068(void *grid_raw, void *coord_x, s32 coord_y, s32 param) {
    return InputSave_UpdateAndDispatchSlot(grid_raw, coord_x, coord_y, param, 0, 0, CoreMath_Step_0078);
}

void *InputSave_Step_0069(void *grid_raw, void *coord_x, s32 coord_y, s32 param) {
    return InputSave_UpdateAndDispatchSlot(grid_raw, coord_x, coord_y, param, 1, 0, CoreMath_Leaf_0066);
}

void *InputSave_Step_0070(void *grid_raw, void *coord_x, s32 coord_y, s32 param) {
    return InputSave_UpdateAndDispatchSlot(grid_raw, coord_x, coord_y, param, 1, 0, CoreMath_Step_0076);
}

void *InputSave_Step_0071(void *grid_raw, void *coord_x, s32 coord_y, s32 param) {
    return InputSave_UpdateAndDispatchSlot(grid_raw, coord_x, coord_y, param, 1, 0, CoreMath_Step_0078);
}

void *InputSave_Step_0072(void *grid_raw, void *coord_x, s32 coord_y, s32 param) {
    return InputSave_UpdateAndDispatchSlot(grid_raw, coord_x, coord_y, param, 1, 2, NULL);
}

void *InputSave_Step_0073(void *grid_raw, void *coord_x, s32 coord_y, s32 param) {
    return InputSave_UpdateAndDispatchSlot(grid_raw, coord_x, coord_y, param, 0, 1, CoreMath_Leaf_0066);
}

void *InputSave_Step_0074(void *grid_raw, void *coord_x, s32 coord_y, s32 param) {
    return InputSave_UpdateAndDispatchSlot(grid_raw, coord_x, coord_y, param, 0, 1, CoreMath_Step_0077);
}

void *InputSave_Step_0075(void *grid_raw, void *coord_x, s32 coord_y, s32 param) {
    return InputSave_UpdateAndDispatchSlot(grid_raw, coord_x, coord_y, param, 0, 1, CoreMath_Step_0078);
}

void *InputSave_Step_0076(void *grid_raw, void *coord_x, s32 coord_y, s32 param) {
    return InputSave_UpdateAndDispatchSlot(grid_raw, coord_x, coord_y, param, 1, 1, CoreMath_Leaf_0066);
}
