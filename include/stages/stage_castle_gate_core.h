#ifndef STAGE_CASTLE_GATE_CORE_H
#define STAGE_CASTLE_GATE_CORE_H

#include "types/cvl_math.h"

#define CASTLE_GATE_SEG06_BANNER_A 0x06017948U
#define CASTLE_GATE_SEG06_BANNER_B 0x060176C8U

typedef enum CastleGateBannerState {
    CASTLE_GATE_BANNER_STATE_INIT = 0,
    CASTLE_GATE_BANNER_STATE_UPDATE = 1,
    CASTLE_GATE_BANNER_STATE_EXIT = 2
} CastleGateBannerState;

typedef enum CastleGateBannerSubState {
    CASTLE_GATE_BANNER_SUB_WAIT = 0,
    CASTLE_GATE_BANNER_SUB_ACCEL = 1,
    CASTLE_GATE_BANNER_SUB_HOLD = 2,
    CASTLE_GATE_BANNER_SUB_DECEL = 3,
    CASTLE_GATE_BANNER_SUB_IDLE = 4
} CastleGateBannerSubState;

typedef enum CastleGateArchState {
    CASTLE_GATE_ARCH_STATE_INIT = 0,
    CASTLE_GATE_ARCH_STATE_UPDATE = 1,
    CASTLE_GATE_ARCH_STATE_EXIT = 2
} CastleGateArchState;

typedef enum CastleGatePortcullisState {
    CASTLE_GATE_PORTCULLIS_STATE_INIT = 0,
    CASTLE_GATE_PORTCULLIS_STATE_UPDATE = 1,
    CASTLE_GATE_PORTCULLIS_STATE_EXIT = 2
} CastleGatePortcullisState;

typedef enum CastleGatePortcullisSubState {
    CASTLE_GATE_PORTCULLIS_SUB_WAIT = 0,
    CASTLE_GATE_PORTCULLIS_SUB_RAISE = 1,
    CASTLE_GATE_PORTCULLIS_SUB_IDLE = 2
} CastleGatePortcullisSubState;

typedef enum CastleGateDoorMode {
    CASTLE_GATE_DOOR_MODE_1 = 1,
    CASTLE_GATE_DOOR_MODE_3 = 3
} CastleGateDoorMode;

typedef enum CastleGateDoorStep {
    CASTLE_GATE_DOOR_STEP_00 = 0,
    CASTLE_GATE_DOOR_STEP_01 = 1,
    CASTLE_GATE_DOOR_STEP_02 = 2,
    CASTLE_GATE_DOOR_STEP_03 = 3,
    CASTLE_GATE_DOOR_STEP_04 = 4,
    CASTLE_GATE_DOOR_STEP_05 = 5,
    CASTLE_GATE_DOOR_STEP_06 = 6,
    CASTLE_GATE_DOOR_STEP_07 = 7,
    CASTLE_GATE_DOOR_STEP_08 = 8,
    CASTLE_GATE_DOOR_STEP_09 = 9,
    CASTLE_GATE_DOOR_STEP_10 = 10,
    CASTLE_GATE_DOOR_STEP_11 = 11,
    CASTLE_GATE_DOOR_STEP_12 = 12,
    CASTLE_GATE_DOOR_STEP_13 = 13,
    CASTLE_GATE_DOOR_STEP_14 = 14,
    CASTLE_GATE_DOOR_STEP_15 = 15
} CastleGateDoorStep;

/* Nested state-machine slot inside a castle gate actor */
typedef struct CastleGateStateSlot {
    u8 step;
    u8 state;
} CastleGateStateSlot;

/* Variant table entry for castle gate banner geometry and swing direction */
typedef struct CastleGateBannerVariant {
    u32 dlist_offset;
    s32 step_dir;
} CastleGateBannerVariant;

/* Stage spawn descriptor referenced by castle gate actors */
typedef struct CastleGateSpawnData {
    u32 header;
    Vec3f pos;
    u8 pad_10[8];
    u16 variant;
    u16 pad_1A;
} CastleGateSpawnData;

/* Renderable 3D figure/model node allocated via CoreObj_Math_0131 */
typedef struct CastleGateModelNode {
    u16 kind_flags;
    u16 draw_flags;
    u8 pad_04[0x14];
    u32 lighting_slot;
    u8 pad_1C[0x08];
    u32 render_env;
    u8 pad_28[0x14];
    void *dlist;
    s32 asset_base;
    u8 pad_44[0x0C];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[0x06];
    Vec3f scale;
    void *collision;
} CastleGateModelNode;

/* Common castle gate actor header */
typedef struct CastleGateBaseActor {
    u16 object_flags;
    u16 flags;
    u32 attributes;
    CastleGateStateSlot state_slots[3];
    s16 state_depth;
    s32 (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    CastleGateModelNode *primary_model;
} CastleGateBaseActor;

/* Swinging castle gate banner actor */
typedef struct CastleGateBannerActor {
    u16 object_flags;
    u16 flags;
    u32 attributes;
    CastleGateStateSlot state_slots[3];
    s16 state_depth;
    s32 (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    CastleGateModelNode *primary_model;
    void *secondary_model;
    u8 pad_2C[8];
    s32 speed;
    s32 accum;
    s32 step_dir;
    u8 pad_40[0x24];
    s32 state_timer;
    u8 pad_68[8];
    CastleGateSpawnData *spawn_data;
} CastleGateBannerActor;

/* Drawbridge / portcullis winch and chain actor */
typedef struct CastleGatePortcullisActor {
    u16 object_flags;
    u16 flags;
    u32 attributes;
    CastleGateStateSlot state_slots[3];
    s16 state_depth;
    s32 (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    CastleGateModelNode *primary_model;
    CastleGateModelNode *secondary_model;
    u8 pad_2C[8];
    s32 (*saved_callback)(void *);
    s32 lift_height;
    s32 lift_speed;
    u8 pad_40[0x24];
    s32 state_timer;
    void *collision_obj;
    u8 pad_6C[4];
    CastleGateSpawnData *spawn_data;
} CastleGatePortcullisActor;

/* Vertically sliding castle gate door actor */
typedef struct CastleGateDoorActor {
    u16 object_flags;
    u16 flags;
    u32 attributes;
    CastleGateStateSlot state_slots[3];
    s16 state_depth;
    s32 (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    CastleGateModelNode *primary_model;
    void *secondary_model;
    u8 pad_2C[8];
    u8 pad_34[6];
    u8 door_mode;
    u8 door_prev_mode;
    u8 pad_3C[0x0C];
    f32 y_offset;
    u8 pad_4C[0x24];
    CastleGateSpawnData *spawn_data;
} CastleGateDoorActor;

STATIC_ASSERT(sizeof(CastleGateStateSlot) == 2, "CastleGateStateSlot size");
STATIC_ASSERT(sizeof(CastleGateBannerVariant) == 8, "CastleGateBannerVariant size");
STATIC_ASSERT(sizeof(CastleGateSpawnData) == 0x1C, "CastleGateSpawnData size");

#endif /* STAGE_CASTLE_GATE_CORE_H */
