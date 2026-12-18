#ifndef UI_HUD_AND_PAUSE_CORE_H
#define UI_HUD_AND_PAUSE_CORE_H

#include "common.h"

typedef void (*HudStateHandler)(void *node);

typedef enum HudCombatState {
    HUD_COMBAT_STATE_0 = 0,
    HUD_COMBAT_STATE_2 = 2
} HudCombatState;

typedef enum HudTriggerShape {
    HUD_TRIGGER_SHAPE_BOX_3D = 0,
    HUD_TRIGGER_SHAPE_BOX_XZ = 1
} HudTriggerShape;

typedef enum HudTriggerType {
    HUD_TRIGGER_TYPE_00 = 0x00,
    HUD_TRIGGER_TYPE_01 = 0x01,
    HUD_TRIGGER_TYPE_02 = 0x02,
    HUD_TRIGGER_TYPE_04 = 0x04,
    HUD_TRIGGER_TYPE_10 = 0x10,
    HUD_TRIGGER_TYPE_20 = 0x20,
    HUD_TRIGGER_TYPE_40 = 0x40,
    HUD_TRIGGER_TYPE_80 = 0x80
} HudTriggerType;

/* Two-byte coroutine/state slot in the object header (0x08..0x0D) */
typedef struct HudStateSlot {
    u8 counter;
    u8 state;
} HudStateSlot;

/* Pickup item table entry (0x14 bytes, starting at gStaticData_1675) */
typedef struct HudPickupDesc {
    u16 kind;
    u16 item_id;
    u8 data_04[8];
    u16 model_id;
    u16 pad_0E;
    u16 pickup_radius;
    u16 pad_12;
} HudPickupDesc;

/* Extended object descriptor entry (0x14 bytes, indexed >= 0x30 from gStaticData_1652) */
typedef struct HudObjDesc {
    u16 flags;
    u16 pad_02;
    s32 tag;
    u8 data_08[12];
} HudObjDesc;

/* Interactable object kind entry (0x04 bytes, gStaticData_1673 / gStaticData_1674) */
typedef struct HudInteractKindEntry {
    s16 kind_id;
    s16 pad_02;
} HudInteractKindEntry;

/* Visual scale metadata returned by UiMenu_Leaf_0051 */
typedef struct HudPickupVisual {
    u32 header;
    f32 scale;
} HudPickupVisual;

/* Cutscene / event descriptor entry (0x0A bytes, starting at gStaticData_1685) */
typedef struct HudCutsceneDesc {
    u16 object_id;
    u16 trigger_id;
    u16 flags;
    u8 pad_06;
    u8 clear_flag;
    u8 pad_08[2];
} HudCutsceneDesc;

/* Trigger zone descriptor entry (0x2C bytes, starting at gStaticData_1686) */
typedef struct HudTriggerDesc {
    u8 stage_id;
    u8 pad_01[3];
    s32 req_bit;
    s32 alt_bit;
    u16 target_id;
    u16 shape_kind;
    u16 trigger_type;
    u8 pad_12[4];
    s16 min_x;
    s16 min_y;
    s16 min_z;
    s16 max_x;
    s16 max_y;
    s16 max_z;
    u8 pad_22[2];
    u32 mask;
    s16 req_char;
    u8 pad_2A[2];
} HudTriggerDesc;

/* Player position & facing struct (referenced by gWorkMem_0460 / state_field_2960) */
typedef struct HudPlayerPos {
    u8 pad_00[0x50];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    s16 pad_5C;
    u16 yaw;
} HudPlayerPos;

/* Child/spawned object headers accessed by cutscene & trigger helpers */
typedef struct HudChildNode {
    u8 pad_00[0x18];
    u16 trigger_id;
    u8 pad_1A[0x56];
    u8 cutscene_active;
} HudChildNode;

/* Pickup / switch object node layout (0x74 bytes) */
typedef struct HudPickupNode {
    s16 kind_id;
    u16 flags;
    u16 state_flags;
    u16 pad_06;
    HudStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x10];
    s32 work_param;
    u8 pad_28[0x0C];
    void *child_ref;
    u16 pickup_index;
    s16 subtype;
    s32 active;
    f32 pos_z;
    u8 pad_44[0x0E];
    s16 pickup_state;
    u8 pad_54[4];
    s32 bit_index;
    s16 range_x;
    s16 range_z;
    void *sprite;
    f32 pos_x;
    f32 pos_y;
    u8 pad_6C[8];
} HudPickupNode;

/* Switch/status variant of HudPickupNode where offset 0x60 is an integer status */
typedef struct HudSwitchNode {
    s16 kind_id;
    u16 flags;
    u16 state_flags;
    u16 pad_06;
    HudStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x10];
    s32 work_param;
    u8 pad_28[0x0C];
    void *child_ref;
    u16 pickup_index;
    s16 subtype;
    s32 active;
    f32 pos_z;
    u8 pad_44[0x0E];
    s16 pickup_state;
    u8 pad_54[4];
    s32 bit_index;
    s16 range_x;
    s16 range_z;
    s32 sprite_status;
    f32 pos_x;
    f32 pos_y;
    u8 pad_6C[8];
} HudSwitchNode;

/* Interactable bounding-box node layout (0x74 bytes) */
typedef struct HudInteractNode {
    s16 kind_id;
    u16 flags;
    u16 state_flags;
    u16 pad_06;
    HudStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x2C];
    f32 pos_z;
    u8 pad_44[0x14];
    f32 half_x;
    f32 half_z;
    s32 sub_kind_idx;
    f32 pos_x;
    f32 pos_y;
    u8 pad_6C[8];
} HudInteractNode;

/* Cutscene / event controller node layout (0x74 bytes) */
typedef struct HudCutsceneNode {
    s16 kind_id;
    u16 flags;
    u16 state_flags;
    u16 pad_06;
    HudStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x30];
    s32 entry_index;
    HudChildNode *child_obj;
    u8 pad_4C[0x28];
} HudCutsceneNode;

/* Trigger zone controller node layout (0x74 bytes) */
typedef struct HudTriggerNode {
    s16 kind_id;
    u16 flags;
    u16 state_flags;
    u16 pad_06;
    HudStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x30];
    s32 state_flag;
    u8 pad_48[8];
    s32 trigger_id;
    u8 pad_54[0x1C];
    void *trigger_param;
} HudTriggerNode;

STATIC_ASSERT(sizeof(HudStateSlot) == 2, "HudStateSlot size");
STATIC_ASSERT(sizeof(HudPickupDesc) == 20, "HudPickupDesc size");
STATIC_ASSERT(sizeof(HudObjDesc) == 20, "HudObjDesc size");
STATIC_ASSERT(sizeof(HudInteractKindEntry) == 4, "HudInteractKindEntry size");
STATIC_ASSERT(sizeof(HudPickupVisual) == 8, "HudPickupVisual size");
STATIC_ASSERT(sizeof(HudCutsceneDesc) == 10, "HudCutsceneDesc size");
STATIC_ASSERT(sizeof(HudTriggerDesc) == 44, "HudTriggerDesc size");

#endif /* UI_HUD_AND_PAUSE_CORE_H */
