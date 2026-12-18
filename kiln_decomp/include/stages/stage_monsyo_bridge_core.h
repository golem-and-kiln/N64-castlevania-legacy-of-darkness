#ifndef STAGE_MONSYO_BRIDGE_CORE_H
#define STAGE_MONSYO_BRIDGE_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* Segment 0x06 display list offsets for sliding crest-bridge gates */
#define MONSYO_GATE_DL_MAIN 0x06034E10U
#define MONSYO_GATE_DL_ALT  0x06034A90U

/* Breakable crest seal top-level states */
typedef enum MonsyoSealState {
    MONSYO_SEAL_STATE_ALLOC_WORK = 0,
    MONSYO_SEAL_STATE_INIT       = 1,
    MONSYO_SEAL_STATE_ACTIVE     = 2,
    MONSYO_SEAL_STATE_SHAKE      = 3,
    MONSYO_SEAL_STATE_SHATTER    = 4,
    MONSYO_SEAL_STATE_CLEANUP    = 5
} MonsyoSealState;

/* Breakable crest seal active sub-states */
typedef enum MonsyoSealSubState {
    MONSYO_SEAL_SUB_IDLE  = 0,
    MONSYO_SEAL_SUB_SHAKE = 1
} MonsyoSealSubState;

/* Sliding gate top-level states */
typedef enum MonsyoGateState {
    MONSYO_GATE_STATE_ALLOC_WORK = 0,
    MONSYO_GATE_STATE_INIT       = 1,
    MONSYO_GATE_STATE_ACTIVE     = 2
} MonsyoGateState;

/* Sliding gate active sub-states */
typedef enum MonsyoGateSubState {
    MONSYO_GATE_SUB_WAIT   = 0,
    MONSYO_GATE_SUB_RUMBLE = 1,
    MONSYO_GATE_SUB_MOVE   = 2,
    MONSYO_GATE_SUB_DONE   = 3
} MonsyoGateSubState;

/* Drawbridge top-level states */
typedef enum MonsyoBridgeState {
    MONSYO_BRIDGE_STATE_INIT   = 0,
    MONSYO_BRIDGE_STATE_ACTIVE = 1
} MonsyoBridgeState;

/* Drawbridge active sub-states */
typedef enum MonsyoBridgeSubState {
    MONSYO_BRIDGE_SUB_WAIT  = 0,
    MONSYO_BRIDGE_SUB_LOWER = 1,
    MONSYO_BRIDGE_SUB_DUST  = 2,
    MONSYO_BRIDGE_SUB_DONE  = 3
} MonsyoBridgeSubState;

/* Common state-machine stack entry (2 bytes: step counter + active state ID) */
typedef struct MonsyoStateSlot {
    u8 step_count;
    u8 state_id;
} MonsyoStateSlot;

/* Extended scene figure instance used by crest seal, gate, and drawbridge actors */
typedef struct MonsyoFigure {
    u16 flags;
    u16 draw_flags;
    u8 pad_04[0x14];
    u8 prim_rgba[4];
    u8 pad_1C[0x08];
    u32 env_color;
    u8 pad_28[0x14];
    void *dlist;
    s32 segment_base;
    u8 pad_44[0x0C];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[0x12];
    void *collision_handle;
} MonsyoFigure;

/* Individual hitbox volume attached to a crest seal hit group */
typedef struct MonsyoHitBox {
    u8 pad_00[0x08];
    s16 hp;
    u8 pad_0A[0x08];
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    f32 half_width;
    f32 half_height;
} MonsyoHitBox;

/* Parent damage/hit group owning multiple hitboxes */
typedef struct MonsyoHitGroup {
    u16 flags;
    s16 group_type;
    s16 active_flag;
    s16 pad_06;
    s16 hp;
    u16 state_flags;
    u8 pad_0C;
    u8 hit_layer;
    u8 pad_0E[0x3C];
    s16 damage_taken;
    s32 hit_event;
} MonsyoHitGroup;

/* Spawn descriptor attached to sliding gate actors */
typedef struct MonsyoSpawnInfo {
    u8 pad_00[0x18];
    u16 variant;
} MonsyoSpawnInfo;

/* Work buffer for the breakable crest seal actor (0x1C bytes) */
typedef struct MonsyoSealWork {
    u32 reserved;
    MonsyoHitGroup *hit_group;
    s32 alpha_fade;
    s32 shake_timer;
    f32 base_x;
    f32 base_y;
    s32 (*prev_destroy_cb)(void *);
} MonsyoSealWork;

/* Breakable crest seal actor */
typedef struct MonsyoSealActor {
    u16 flags;
    u8 pad_02[0x06];
    MonsyoStateSlot state_stack[3];
    s16 state_depth;
    s32 (*destroy_cb)(void *);
    u8 pad_14[0x10];
    MonsyoFigure *figure;
    u8 pad_28[0x0C];
    MonsyoSealWork *work;
    u8 pad_38[0x30];
    void *collision_handle;
} MonsyoSealActor;

/* Static configuration entry for each sliding gate variant */
typedef struct MonsyoGateConfig {
    u32 dlist_seg;
    f32 travel_dist;
    s16 move_dir;
    s16 delay_sec;
    s32 trigger_bit;
} MonsyoGateConfig;

/* Work buffer for sliding gate actors (0x4C bytes) */
typedef struct MonsyoGateWork {
    u8 pad_00[0x18];
    void (*prev_destroy_cb)(void *);
    s32 sfx_handle;
    Vec3f bounds;
    Vec3f origin;
    f32 target_dist;
    f32 current_dist;
    f32 move_speed;
    s16 move_dir;
    s16 shake_timer;
    s32 contact_flag;
} MonsyoGateWork;

/* Sliding gate actor */
typedef struct MonsyoGateActor {
    u16 flags;
    u8 pad_02[0x06];
    MonsyoStateSlot state_stack[3];
    s16 state_depth;
    void (*destroy_cb)(void *);
    u8 pad_14[0x10];
    MonsyoFigure *figure;
    u8 pad_28[0x0C];
    MonsyoGateWork *work;
    u8 pad_38[0x28];
    s32 (*contact_cb)(void *, void *);
    u8 pad_64[0x04];
    void *collision_handle;
    u8 pad_6C[0x04];
    MonsyoSpawnInfo *spawn_info;
} MonsyoGateActor;

/* Drawbridge actor with inline animation fields */
typedef struct MonsyoBridgeActor {
    u16 flags;
    u8 pad_02[0x06];
    MonsyoStateSlot state_stack[3];
    s16 state_depth;
    s32 (*destroy_cb)(void *);
    u8 pad_14[0x10];
    MonsyoFigure *main_figure;
    MonsyoFigure *sub_figure;
    u8 pad_2C[0x08];
    s32 (*prev_destroy_cb)(void *);
    s32 pitch_accum;
    s32 pitch_speed;
    s32 fx_timer;
    u8 pad_44[0x20];
    s32 trigger_state;
    void *collision_handle;
} MonsyoBridgeActor;

#endif /* STAGE_MONSYO_BRIDGE_CORE_H */
