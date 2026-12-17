#ifndef STAGE_GONDOLA_ALPHA_H
#define STAGE_GONDOLA_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

#define STAGE_GONDOLA_DOOR_MAX_SPEED 0.933333337f
#define STAGE_GONDOLA_DOOR_ACCEL     0.0311111119f
#define STAGE_GONDOLA_DOOR_OPEN_DIST 28.0f

#define STAGE_GONDOLA_FLAG_WRAP      0x01U
#define STAGE_GONDOLA_FLAG_EVENT     0x02U
#define STAGE_GONDOLA_FLAG_REVERSE   0x08U
#define STAGE_GONDOLA_FLAG_LOOPED    0x20U
#define STAGE_GONDOLA_FLAG_HALTED    0x40U
#define STAGE_GONDOLA_FLAG_ENDED     0x80U

#define STAGE_GONDOLA_KEY16_EVENT    0x1000
#define STAGE_GONDOLA_KEY16_LOOP     0x2000
#define STAGE_GONDOLA_KEY16_STOP     0x4000
#define STAGE_GONDOLA_KEY16_END_MASK 0x6000

#define STAGE_GONDOLA_KEY32_EVENT    0x10000000
#define STAGE_GONDOLA_KEY32_LOOP     0x20000000
#define STAGE_GONDOLA_KEY32_STOP     0x40000000
#define STAGE_GONDOLA_KEY32_END_MASK 0x60000000

/* Door state machine indices used in StageGondola_Step_0042 */
typedef enum StageGondolaDoorState {
    STAGE_GONDOLA_DOOR_STATE_01 = 1,
    STAGE_GONDOLA_DOOR_STATE_02 = 2,
    STAGE_GONDOLA_DOOR_STATE_03 = 3,
    STAGE_GONDOLA_DOOR_STATE_04 = 4,
    STAGE_GONDOLA_DOOR_STATE_10 = 10,
    STAGE_GONDOLA_DOOR_STATE_11 = 11,
    STAGE_GONDOLA_DOOR_STATE_12 = 12,
    STAGE_GONDOLA_DOOR_STATE_13 = 13
} StageGondolaDoorState;

/* Substate table slots across the five gondola dispatch slices */
typedef enum StageGondolaSubSlot {
    STAGE_GONDOLA_SUB_SLOT_00 = 0,
    STAGE_GONDOLA_SUB_SLOT_01 = 1,
    STAGE_GONDOLA_SUB_SLOT_02 = 2,
    STAGE_GONDOLA_SUB_SLOT_03 = 3,
    STAGE_GONDOLA_SUB_SLOT_04 = 4,
    STAGE_GONDOLA_SUB_SLOT_05 = 5,
    STAGE_GONDOLA_SUB_SLOT_06 = 6,
    STAGE_GONDOLA_SUB_SLOT_07 = 7,
    STAGE_GONDOLA_SUB_SLOT_08 = 8,
    STAGE_GONDOLA_SUB_SLOT_09 = 9,
    STAGE_GONDOLA_SUB_SLOT_10 = 10,
    STAGE_GONDOLA_SUB_SLOT_11 = 11,
    STAGE_GONDOLA_SUB_SLOT_12 = 12,
    STAGE_GONDOLA_SUB_SLOT_13 = 13,
    STAGE_GONDOLA_SUB_SLOT_14 = 14,
    STAGE_GONDOLA_SUB_SLOT_15 = 15,
    STAGE_GONDOLA_SUB_SLOT_16 = 16,
    STAGE_GONDOLA_SUB_SLOT_17 = 17
} StageGondolaSubSlot;

/* Keyframe track state for 16-bit and 32-bit gondola animations */
typedef struct StageGondolaAnimTrack {
    u8 flags;
    u8 reserved_01;
    u16 speed;
    u16 keyframe_index;
    u16 step_timer;
    u16 step_duration;
    u8 channel_count;
    u8 mode;
    void *data16;
    void *data32;
    s32 extra_data;
} StageGondolaAnimTrack;

/* Four-channel 16-bit keyframe entry */
typedef struct StageGondolaKey16 {
    s16 values[3];
    u16 ctrl;
} StageGondolaKey16;

/* Door trigger bitset config */
typedef struct StageGondolaDoorConfig {
    u8 reserved_00[0x10];
    u16 flag_id;
} StageGondolaDoorConfig;

/* Embedded door/gate motion substate */
typedef struct StageGondolaDoorSub {
    StageGondolaDoorConfig *cfg;
    u8 reserved_04[0x12];
    u8 reached_flag;
    u8 state;
    u8 prev_state;
    u8 reserved_19[0x0F];
    f32 position;
    u8 reserved_2C[0x04];
    f32 velocity;
} StageGondolaDoorSub;

/* Gondola door controller payload */
typedef struct StageGondolaData {
    u8 reserved_00[0x08];
    StageGondolaDoorSub sub;
} StageGondolaData;

/* Reference height block */
typedef struct StageGondolaRef {
    u8 reserved_00[0x08];
    f32 base_height;
} StageGondolaRef;

/* Actor work block holding vertical offset */
typedef struct StageGondolaWork {
    u8 reserved_00[0x54];
    f32 height;
} StageGondolaWork;

/* Hierarchical state stack slot */
typedef struct StageGondolaStateSlot {
    u8 counter;
    u8 phase;
} StageGondolaStateSlot;

/* Gondola stage actor object */
typedef struct StageGondolaObj {
    u8 reserved_00[0x08];
    StageGondolaStateSlot state_stack[3];
    s16 state_depth;
    u8 reserved_10[0x14];
    StageGondolaWork *work;
    u8 reserved_28[0x0C];
    StageGondolaData *data;
    u8 reserved_38[0x18];
    Vec3f interp_pos;
    u8 reserved_5C[0x14];
    StageGondolaRef *ref;
} StageGondolaObj;

#endif /* STAGE_GONDOLA_ALPHA_H */
