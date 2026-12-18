/* Cornell (beast form) claw/hitbox slot positioning and sprite setup. */

#include "game_api.h"
#include "characters/char_cornell_b_eta.h"
#include <string.h>

s32 CharCornellB_Leaf_0129(void *obj_raw) {
    CornellStateObj *state_obj = obj_raw;
    s16 slot_idx;
    CornellHitboxGroup *slot_group;
    CornellFigureNode *primary_node;
    CornellFigureNode *secondary_node;
    s16 primary_angle;
    s16 secondary_angle;
    s16 min_angle;
    u16 trig_angle;
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    s32 updated;

    memcpy(&slot_idx, &gWorkMem_0400, sizeof(slot_idx));
    slot_group = state_obj->hitbox_owner->hitbox_table->groups[slot_idx];

    UiSprite_Leaf_0091(0, 1, slot_group, 0, 100.0f);
    UiSprite_Leaf_0091(0, 1, slot_group, 1, 100.0f);
    UiSprite_Leaf_0091(0, 1, slot_group, 4, 180.0f);
    UiSprite_Leaf_0091(0, 1, slot_group, 7, 190.0f);

    primary_node = state_obj->root_figure->first_child->first_child->next_sibling;
    secondary_node = primary_node->next_sibling;

    memcpy(&slot_idx, &gWorkMem_0400, sizeof(slot_idx));
    slot_group = state_obj->hitbox_owner->hitbox_table->groups[slot_idx];

    primary_angle = primary_node->joint_angle;
    secondary_angle = secondary_node->joint_angle;
    min_angle = (primary_angle < secondary_angle) ? primary_angle : secondary_angle;
    trig_angle = (u16)min_angle;

    offset_x = -(coss(trig_angle) / 32768.0f) * 220.0f;
    offset_y = -(sins(trig_angle) / 32768.0f) * 220.0f;
    offset_z = 0.0f;
    updated = 0;

    if (min_angle < 0) {
        if (min_angle >= -0x445B) {
            offset_x += 10.0f;
            offset_y += 100.0f;
            offset_z += -70.0f;

            if (slot_group->slots[4].pos.x < slot_group->slots[0].pos.x) {
                if (min_angle >= -0x1FFF) {
                    if ((f32)slot_group->slots[4].pos.y < offset_y) {
                        updated = 1;
                        slot_group->slots[4].pos.y = (s16)offset_y;
                    }
                } else if ((f32)slot_group->slots[4].pos.x < offset_x) {
                    updated = 1;
                    slot_group->slots[4].pos.x = (s16)offset_x;
                    slot_group->slots[4].pos.y = (s16)offset_y;
                }
            }
        } else {
            offset_x += 30.0f;
            updated = 1;
            offset_z += -70.0f;

            slot_group->slots[4].pos.x = (s16)offset_x;
            slot_group->slots[4].pos.y = (s16)offset_y;
            slot_group->slots[0].pos.x += 0x14;
            slot_group->slots[0].pos.y += 0x32;
            slot_group->slots[1].pos.x += 0x14;
            slot_group->slots[0].pos.z += 0;
            slot_group->slots[4].pos.z = (s16)offset_z;
            slot_group->slots[1].pos.z += 0;
            slot_group->slots[1].pos.y += 0x32;
        }
    }

    if (updated != 0) {
        slot_group->slots[7].pos.z = slot_group->slots[4].pos.z - 0x50;
        slot_group->slots[7].pos.x = slot_group->slots[4].pos.x;
        slot_group->slots[7].pos.y = slot_group->slots[4].pos.y;
    }

    return 0;
}
