#ifndef STAGE_ART_TOWER_ALPHA_H
#define STAGE_ART_TOWER_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void *(*ArtTowerCallbackFn)(void *node);

/* Dispatch table state indices for Art Tower door/gate */
typedef enum ArtTowerStateIndex {
    ART_TOWER_STATE_INIT = 0,
    ART_TOWER_STATE_STEP_MAIN = 1,
    ART_TOWER_STATE_STEP_CHECK = 2,
    ART_TOWER_STATE_RAISE_DOOR = 3,
    ART_TOWER_STATE_DOOR_WAIT = 4,
    ART_TOWER_STATE_CHECK_TARGET_MATCH = 5,
    ART_TOWER_STATE_CHECK_TARGET_CLEAR = 6,
    ART_TOWER_STATE_SET_EVENT_CODE = 7,
    ART_TOWER_STATE_DOOR_IDLE_0 = 8,
    ART_TOWER_STATE_DOOR_IDLE_1 = 9,
    ART_TOWER_STATE_DOOR_IDLE_2 = 10,
    ART_TOWER_STATE_PLAY_OPEN_SFX = 11
} ArtTowerStateIndex;

/* Door target height and persistent bitflag configuration */
typedef struct ArtTowerDoorConfig {
    f32 target_y;
    u16 bit_index;
    u16 pad_06;
} ArtTowerDoorConfig;

/* State machine stack slot (step counter + table function index) */
typedef struct ArtTowerStateSlot {
    u8 step_count;
    u8 func_index;
} ArtTowerStateSlot;

/* Registry lookup entry in gLookupRecordTable */
typedef struct ArtTowerLookupEntry {
    u8 data[0x18];
    s16 *target_id;
} ArtTowerLookupEntry;

/* Sprite sub-data returned by UiSprite_Step_0160 */
typedef struct ArtTowerSpriteSubData {
    u8 data[0x54];
    f32 fade_val;
} ArtTowerSpriteSubData;

/* Spawn parameters referenced from object field 0x70 */
typedef struct ArtTowerSpawnParams {
    u8 pad_00[0x18];
    u16 door_id;
} ArtTowerSpawnParams;

/* Figure/model instance allocated via CoreObj_Math_0131 */
typedef struct ArtTowerFigure {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x14];
    u32 state_2b0c;
    u8 pad_1c[0x08];
    u32 state_007c;
    u8 pad_28[0x14];
    void *seg_ptr;
    s32 work_handle;
    u8 pad_44[0x0C];
    f32 offset_y;
    u8 pad_54[0x20];
    void *model_info;
} ArtTowerFigure;

/* Art Tower door/gate actor object */
typedef struct ArtTowerObject {
    u16 flags;
    u8 pad_02[6];
    ArtTowerStateSlot state_stack[3];
    s16 state_depth;
    s32 (*step_fn)(void *);
    u8 pad_14[0x10];
    ArtTowerFigure *figure;
    u8 pad_28[0x0C];
    const ArtTowerDoorConfig *door_cfg;
    u8 is_open;
    u8 pad_39[3];
    s32 (*saved_step_fn)(void *);
    Vec3f pos;
    u8 pad_4C[0x14];
    s32 (*render_fn)(void *, void *);
    u8 pad_64[4];
    void *collision_data;
    u8 pad_6C[4];
    ArtTowerSpawnParams *spawn_params;
} ArtTowerObject;

#endif /* STAGE_ART_TOWER_ALPHA_H */
