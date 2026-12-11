#ifndef STAGE_DRACULA_COFFIN_ALPHA_H
#define STAGE_DRACULA_COFFIN_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* Actor position and facing record for player and coffin target */
typedef struct DraculaCoffinActor {
    u8 reserved_00[0x50];
    Vec3f pos;
    s16 reserved_5c;
    s16 yaw;
} DraculaCoffinActor;

/* Target figure buffer carrying extra data at 0xDC */
typedef struct DraculaCoffinTargetFigure {
    u8 reserved_00[0xDC];
    u8 data_dc;
} DraculaCoffinTargetFigure;

/* Camera offset pair stored on the stage camera owner figure */
typedef struct DraculaCoffinCameraData {
    u8 reserved_00[0x18];
    Vec3f eye_offset;
    Vec3f look_offset;
} DraculaCoffinCameraData;

/* Stage or target object node used by the coffin camera controller */
typedef struct DraculaCoffinObject {
    u8 reserved_00[0x24];
    DraculaCoffinActor *actor;
    u8 reserved_28[0x0C];
    void *figure;
} DraculaCoffinObject;

/* Controller input state overlaid on gWorkMem_0110 */
typedef struct DraculaCoffinInputState {
    u16 reserved_00;
    u16 reserved_02;
    u16 buttons_held;
    u16 buttons_pressed;
} DraculaCoffinInputState;

/* Camera controller initialization mode */
typedef enum DraculaCoffinMode {
    DRACULA_COFFIN_MODE_0 = 0, /* Spawns object 0x20F4, sets figure_data, enters phase 2 */
    DRACULA_COFFIN_MODE_1 = 1, /* Spawns object 0x20B2, enters phase 2 */
    DRACULA_COFFIN_MODE_2 = 2  /* Spawns object 0x20F3, enters phase 4 */
} DraculaCoffinMode;

/* Camera controller state machine phase */
typedef enum DraculaCoffinPhase {
    DRACULA_COFFIN_PHASE_0 = 0,
    DRACULA_COFFIN_PHASE_1 = 1,
    DRACULA_COFFIN_PHASE_2 = 2,
    DRACULA_COFFIN_PHASE_3 = 3,
    DRACULA_COFFIN_PHASE_4 = 4,
    DRACULA_COFFIN_PHASE_5 = 5
} DraculaCoffinPhase;

/* Persistent state for the Dracula coffin camera controller */
typedef struct DraculaCoffinState {
    s16 mode;
    s16 phase;
    s16 timer;
    s16 angle;
    s32 turn_dir;
    s32 reserved_0c;
    s32 reserved_10;
    s32 reserved_14;
    DraculaCoffinObject *target_obj;
    void *figure_data;
} DraculaCoffinState;

#endif /* STAGE_DRACULA_COFFIN_ALPHA_H */
