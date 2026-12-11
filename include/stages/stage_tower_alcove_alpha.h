#ifndef STAGE_TOWER_ALCOVE_ALPHA_H
#define STAGE_TOWER_ALCOVE_ALPHA_H

#include "common.h"

typedef s32 (*TowerAlcoveStepFn)(void *);

typedef enum TowerAlcoveStateId {
    TOWER_ALCOVE_STATE_GATE_INIT = 0,
    TOWER_ALCOVE_STATE_GATE_UPDATE,
    TOWER_ALCOVE_STATE_GATE_DESTROY,
    TOWER_ALCOVE_STATE_GATE_WAIT_TRIGGER,
    TOWER_ALCOVE_STATE_GATE_OPEN,
    TOWER_ALCOVE_STATE_GATE_HOLD,
    TOWER_ALCOVE_STATE_GATE_CLOSE,
    TOWER_ALCOVE_STATE_GATE_WAIT_LEAVE,
    TOWER_ALCOVE_STATE_BEAM_INIT,
    TOWER_ALCOVE_STATE_BEAM_UPDATE,
    TOWER_ALCOVE_STATE_BEAM_DESTROY,
    TOWER_ALCOVE_STATE_BEAM_WAIT_EVENT,
    TOWER_ALCOVE_STATE_BEAM_SHRINK,
    TOWER_ALCOVE_STATE_BEAM_WAIT_CLEAR,
    TOWER_ALCOVE_STATE_BEAM_CHECK_ACTIVE,
    TOWER_ALCOVE_STATE_BEAM_EXPAND,
    TOWER_ALCOVE_STATE_BEAM_WAIT_GATE_CLOSE
} TowerAlcoveStateId;

typedef struct TowerAlcoveStateSlot {
    u8 substate;
    u8 mode;
} TowerAlcoveStateSlot;

typedef struct TowerAlcoveBounds {
    f32 min_x;
    f32 min_y;
    f32 min_z;
    f32 max_x;
    f32 max_y;
    f32 max_z;
} TowerAlcoveBounds;

typedef struct TowerAlcoveSpawnDesc {
    u32 header;
    u32 info;
} TowerAlcoveSpawnDesc;

typedef struct TowerAlcoveFigure {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x14];
    u32 stage_flags;
    u8 pad_1C[0x08];
    u32 game_flags;
    u8 pad_28[0x14];
    void *asset_offset;
    s32 palette_index;
    u8 pad_44[0x0C];
    Vec3f pos;
    u8 pad_5C[0x14];
    f32 beam_alpha;
    void *model_handle;
} TowerAlcoveFigure;

typedef struct TowerAlcoveVfxGroup {
    u16 flags;
    u8 pad_02[0x08];
    u16 draw_flags;
} TowerAlcoveVfxGroup;

typedef struct TowerAlcoveVfxSegment {
    u8 pad_00[0x12];
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    f32 scale_x;
    f32 scale_y;
} TowerAlcoveVfxSegment;

typedef struct TowerAlcoveGate {
    s16 flags;
    u8 pad_02[0x06];
    TowerAlcoveStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x10];
    TowerAlcoveFigure *figure;
    u8 pad_28[0x0C];
    void (*saved_callback)(void *);
    Vec3f base_pos;
    f32 offset_y;
    f32 vel_y;
    f32 base_y;
    s16 in_range;
    s16 wait_timer;
    s32 sound_handle;
    u8 pad_58[0x08];
    s32 (*col_callback)(void *, void *);
    u8 pad_64[0x04];
    void *col_handle;
    u8 pad_6C[0x04];
    TowerAlcoveSpawnDesc *spawn_desc;
} TowerAlcoveGate;

typedef struct TowerAlcoveBeam {
    s16 flags;
    u8 pad_02[0x06];
    TowerAlcoveStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x10];
    TowerAlcoveFigure *figure;
    u8 pad_28[0x0C];
    TowerAlcoveVfxGroup *vfx_group;
    void (*saved_callback)(void *);
    f32 beam_scale;
    f32 beam_speed;
    s16 wait_timer;
    s16 active_flag;
    u8 pad_48[0x20];
    void *col_handle;
    u8 pad_6C[0x04];
    TowerAlcoveSpawnDesc *spawn_desc;
} TowerAlcoveBeam;

#endif /* STAGE_TOWER_ALCOVE_ALPHA_H */
