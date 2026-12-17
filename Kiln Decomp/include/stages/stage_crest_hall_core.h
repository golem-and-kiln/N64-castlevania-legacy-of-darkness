#ifndef STAGE_CREST_HALL_CORE_H
#define STAGE_CREST_HALL_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* Object state dispatch IDs */
typedef enum CrestHallStateId {
    CREST_HALL_STATE_SPAWN_DOOR = 0,
    CREST_HALL_STATE_INIT_CRESTS = 1,
    CREST_HALL_STATE_UPDATE_CRESTS = 2,
    CREST_HALL_STATE_SYNC_TIME_PHASE = 3,
    CREST_HALL_STATE_DISPATCH_CHIME = 4,
    CREST_HALL_STATE_CHIME_DAWN = 5,
    CREST_HALL_STATE_CHIME_MORNING = 6,
    CREST_HALL_STATE_CHIME_DUSK = 7,
    CREST_HALL_STATE_CHIME_NIGHT = 8
} CrestHallStateId;

/* Main BSP leaf IDs that recurse into a secondary sub-BSP tree */
typedef enum CrestHallBspLeafId {
    CREST_HALL_LEAF_SUB_A = 9,
    CREST_HALL_LEAF_SUB_C = 30,
    CREST_HALL_LEAF_SUB_B = 34
} CrestHallBspLeafId;

/* Dual-byte object state stack slot */
typedef struct CrestHallStateSlot {
    u8 step;
    u8 state;
} CrestHallStateSlot;

/* Single crest model and event flag descriptor */
typedef struct CrestHallCrestSide {
    u32 model_offset;
    u16 text_id;
    u16 flag_id;
} CrestHallCrestSide;

/* Left and right crest descriptor pair */
typedef struct CrestHallCrestPair {
    CrestHallCrestSide left;
    CrestHallCrestSide right;
} CrestHallCrestPair;

/* Renderable 3D figure node allocated via CoreObj_Math_0131 */
typedef struct CrestHallFigureNode {
    u16 type_flags;
    u16 render_flags;
    u8 reserved_04[0x14];
    u32 ambient_color;
    u8 reserved_1C[0x08];
    u32 fog_color;
    u8 reserved_28[0x14];
    u32 model_offset;
    s32 segment_base;
    u8 reserved_44[0x1A];
    s16 frame_id;
    u8 reserved_60[0x14];
    void *model_data;
} CrestHallFigureNode;

/* Spawn result returned by WorldGen_Step_0137 for the crest door */
typedef struct CrestHallDoorSpawnData {
    u8 reserved_00[0x24];
    CrestHallFigureNode *door_fig;
} CrestHallDoorSpawnData;

/* Door interaction parameter block */
typedef struct CrestHallDoorParam {
    u8 reserved_00[0x1F];
    u8 door_mode;
    u8 reserved_20[4];
    u8 door_state;
} CrestHallDoorParam;

/* Extra state block attached to the crest hall controller */
typedef struct CrestHallDoorExtra {
    u32 header_00;
    u32 state_bytes;
} CrestHallDoorExtra;

/* Actor/player block exposing world position at offset 0x50 */
typedef struct CrestHallActorPos {
    u8 reserved_00[0x50];
    Vec3f pos;
} CrestHallActorPos;

/* Crest hall door controller object */
typedef struct CrestHallCtrlObj {
    u8 header_00[8];
    CrestHallStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 reserved_14[0x10];
    CrestHallFigureNode *left_fig;
    CrestHallFigureNode *right_fig;
    u8 reserved_2C[8];
    const CrestHallCrestPair *crest_pair;
    CrestHallFigureNode *door_fig;
    void (*saved_callback)(void *);
    u8 reserved_40[0x30];
    CrestHallDoorExtra *door_extra;
} CrestHallCtrlObj;

/* Time-of-day chime/sky controller object */
typedef struct CrestHallClockObj {
    u8 header_00[8];
    CrestHallStateSlot state_slots[3];
    s16 state_depth;
    u8 reserved_10[0x24];
    s32 time_value;
    s32 delay_timer;
} CrestHallClockObj;

/* Door trigger object referencing CrestHallDoorParam */
typedef struct CrestHallDoorObj {
    u8 header_00[0x34];
    CrestHallDoorParam *door_param;
} CrestHallDoorObj;

/* Target object referencing an actor position block */
typedef struct CrestHallTargetObj {
    u8 header_00[0x24];
    CrestHallActorPos *actor_pos;
} CrestHallTargetObj;

/* 2D XZ BSP tree node used for crest hall zone lookups */
typedef struct CrestHallBspNode {
    u8 axis;
    u8 left_child;
    u8 right_child;
    u8 pad_03;
    s16 threshold;
} CrestHallBspNode;

#endif /* STAGE_CREST_HALL_CORE_H */
