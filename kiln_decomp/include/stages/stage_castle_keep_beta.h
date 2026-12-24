#ifndef STAGE_CASTLE_KEEP_BETA_H
#define STAGE_CASTLE_KEEP_BETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Main state-machine dispatch table indices */
typedef enum CastleKeepStateId {
    CASTLE_KEEP_STATE_INIT = 0,
    CASTLE_KEEP_STATE_UPDATE = 1,
    CASTLE_KEEP_STATE_DESTROY = 2,
    CASTLE_KEEP_STATE_SELECT_SPEED = 3,
    CASTLE_KEEP_STATE_PROBE_REAR = 4,
    CASTLE_KEEP_STATE_MOVE_DECEL = 5,
    CASTLE_KEEP_STATE_MOVE_SLIDE = 6,
    CASTLE_KEEP_STATE_FALL = 7,
    CASTLE_KEEP_STATE_SPAWN_FX = 8,
    CASTLE_KEEP_STATE_EXT_9 = 9,
    CASTLE_KEEP_STATE_EXT_10 = 10
} CastleKeepStateId;

/* Speed randomization profiles selected during initial launch */
typedef enum CastleKeepSpeedProfile {
    CASTLE_KEEP_PROFILE_0 = 0,
    CASTLE_KEEP_PROFILE_1 = 1,
    CASTLE_KEEP_PROFILE_2 = 2,
    CASTLE_KEEP_PROFILE_3 = 3,
    CASTLE_KEEP_PROFILE_4 = 4,
    CASTLE_KEEP_PROFILE_5 = 5,
    CASTLE_KEEP_PROFILE_6 = 6
} CastleKeepSpeedProfile;

/* Ground surface classification returned by surface probe query */
typedef enum CastleKeepSurfaceKind {
    CASTLE_KEEP_SURFACE_NONE = 0,
    CASTLE_KEEP_SURFACE_DYNAMIC = 1,
    CASTLE_KEEP_SURFACE_FLAT = 2,
    CASTLE_KEEP_SURFACE_SLOPE = 3
} CastleKeepSurfaceKind;

/* Two-byte hierarchical state slot (step counter + handler index) */
typedef struct CastleKeepStateSlot {
    u8 step;
    u8 state_id;
} CastleKeepStateSlot;

/* Renderable model/figure instance referenced by Castle Keep moving objects */
typedef struct StageCastleKeepCastleKeepFigure {
    u16 type_id;
    u16 flags;
    u8 pad_04[20];
    u32 env_color;
    u8 pad_1C[8];
    u32 fog_color;
    u8 pad_28[20];
    u32 dlist_addr;
    s32 asset_id;
    u8 pad_44[12];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    u8 pad_64[4];
    Vec3f scale;
    void *col_data;
} StageCastleKeepCastleKeepFigure;

/* Combat/damage hitbox descriptor attached to the object */
typedef struct CastleKeepHitbox {
    u16 flags;
    u16 type_flags;
    s16 active;
    s16 damage_a;
    s16 damage_b;
    u16 mode_flags;
    u8 pad_0C[66];
    s16 offset_x;
    s16 offset_y;
    s16 offset_z;
    f32 bound_min_x;
    f32 bound_radius;
    f32 bound_min_z;
    f32 bound_height;
} CastleKeepHitbox;

/* Dynamic surface metadata providing flow direction angle */
typedef struct CastleKeepSurfaceInfo {
    u8 pad_00[22];
    s16 flow_angle;
} CastleKeepSurfaceInfo;

/* Dynamic collision surface object with contact callback */
typedef struct CastleKeepSurfaceObj {
    u8 pad_00[96];
    void (*on_contact)(void *, void *);
    u8 pad_64[12];
    CastleKeepSurfaceInfo *info;
} CastleKeepSurfaceObj;

/* Surface ray/probe hit record returned by Castle Keep collision queries */
typedef struct CastleKeepSurfaceHit {
    u8 pad_00[8];
    f32 rel_height;
    CastleKeepSurfaceObj *surface_obj;
    f32 normal_x;
    f32 normal_y;
    f32 normal_z;
    u8 pad_1C[36];
    f32 surface_y;
} CastleKeepSurfaceHit;

/* Scratch buffer passed to Castle Keep collision probe queries */
typedef struct CastleKeepProbeScratch {
    u32 words[98];
} CastleKeepProbeScratch;

/* Per-actor motion and lifecycle work block */
typedef struct CastleKeepWork {
    u32 status_flags;
    CastleKeepHitbox *hitbox;
    void (*orig_destroy_cb)(void *);
    f32 vel_x;
    f32 vel_y;
    f32 vel_z;
    f32 delta_x;
    f32 delta_z;
    f32 prev_x;
    f32 prev_z;
    f32 speed;
    f32 bounce_scale;
    s16 move_angle;
    s16 target_angle;
    s16 tilt_target;
    u16 speed_profile;
    s16 life_timer;
    s16 pad_3A;
} CastleKeepWork;

/* Castle Keep sliding/falling stage object actor node */
typedef struct CastleKeepActor {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    CastleKeepStateSlot state_stack[3];
    s16 state_depth;
    void (*destroy_cb)(void *);
    u8 pad_14[16];
    StageCastleKeepCastleKeepFigure *figure;
    u8 pad_28[12];
    CastleKeepWork *work;
    Vec3f spawn_pos;
    s32 init_angle;
    s32 init_profile;
} CastleKeepActor;

#endif /* STAGE_CASTLE_KEEP_BETA_H */
