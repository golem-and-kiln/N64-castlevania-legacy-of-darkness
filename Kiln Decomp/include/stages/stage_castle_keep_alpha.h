#ifndef STAGE_CASTLE_KEEP_ALPHA_H
#define STAGE_CASTLE_KEEP_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* Castle Keep alpha overlay typed structures for sound triggers, spawners, and rolling projectiles. */

/* Standard 3-phase object lifecycle states */
#define CASTLE_KEEP_STATE_INIT        0
#define CASTLE_KEEP_STATE_UPDATE      1
#define CASTLE_KEEP_STATE_DESTROY     2

/* Projectile sub-state machine indices */
#define CASTLE_KEEP_PROJ_SUB_SELECT   0
#define CASTLE_KEEP_PROJ_SUB_ROLL     1
#define CASTLE_KEEP_PROJ_SUB_FALL     2
#define CASTLE_KEEP_PROJ_SUB_IMPACT   3

/* Projectile rolling/falling motion sub-states */
#define CASTLE_KEEP_MOTION_LAUNCH       0
#define CASTLE_KEEP_MOTION_SEEK_FLOOR   1
#define CASTLE_KEEP_MOTION_FOLLOW_FLOOR 2
#define CASTLE_KEEP_MOTION_AIRBORNE     3

/* Projectile behavior modes dispatched by StageCastleKeep_Leaf_0041 */
#define CASTLE_KEEP_PROJ_MODE_ROLL    0
#define CASTLE_KEEP_PROJ_MODE_FALL    1

/* Spawner pattern indices with custom player bounding checks */
#define CASTLE_KEEP_PATTERN_ID_06     6
#define CASTLE_KEEP_PATTERN_ID_08     8
#define CASTLE_KEEP_PATTERN_ID_10     10

/* Cardinal yaw angles checked against player axis position */
#define CASTLE_KEEP_YAW_POS_X         0
#define CASTLE_KEEP_YAW_NEG_Z         (-16384)
#define CASTLE_KEEP_YAW_POS_Z         16384

typedef s32 (*CastleKeepDestroyFn)(void *);

typedef struct CastleKeepStateEntry {
    u8 step;
    u8 state_idx;
} CastleKeepStateEntry;

typedef struct CastleKeepFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    void *prev_link;
    struct CastleKeepFigure *parent;
    struct CastleKeepFigure *next_sibling;
    struct CastleKeepFigure *first_child;
    u32 lighting_param;
    u32 reserved_1C;
    u32 reserved_20;
    u32 render_env;
    u32 reserved_28[5];
    u32 model_dlist;
    u32 texture_bank;
    u32 reserved_44[3];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    Vec3f scale;
    u32 reserved_70;
    void *anim_data;
} CastleKeepFigure;

typedef struct CastleKeepCollisionBox {
    u16 status_flags;
    u16 shape_flags;
    s16 hit_type;
    s16 damage_primary;
    s16 damage_secondary;
    u16 mask_flags;
    u8 reserved_0C[0x42];
    s16 pitch_offset;
    s16 yaw_offset;
    s16 roll_offset;
    Vec3f offset;
    f32 radius;
    f32 height;
} CastleKeepCollisionBox;

typedef struct CastleKeepStageParams {
    u32 header_word;
    Vec3f spawn_pos;
    u8 reserved_10[6];
    u16 orientation;
    u16 pattern_id;
} CastleKeepStageParams;

typedef struct CastleKeepTriggerTarget {
    u8 reserved_00[0x54];
    s16 active_flag;
    u8 reserved_56[0x10];
    s16 destroyed_flag;
} CastleKeepTriggerTarget;

typedef struct CastleKeepTriggerWork {
    CastleKeepCollisionBox *collider;
    CastleKeepDestroyFn saved_callback;
    CastleKeepTriggerTarget *target;
    u8 reserved_0C[6];
    s16 cooldown;
    s16 active_count;
    s16 max_count;
    u8 reserved_18[8];
    s32 sound_handle;
} CastleKeepTriggerWork;

typedef struct CastleKeepTriggerObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    CastleKeepStateEntry state_entries[3];
    s16 state_depth;
    CastleKeepDestroyFn callback;
    void *tree_links[4];
    CastleKeepFigure *figure;
    u32 reserved_28[3];
    CastleKeepTriggerWork work;
    u8 reserved_58[0x18];
    CastleKeepStageParams *stage_params;
} CastleKeepTriggerObj;

typedef struct CastleKeepSpawnPattern {
    u32 pattern_bits;
    s16 interval;
    u16 child_kind_id;
    s16 yaw_angle;
    u16 mode;
} CastleKeepSpawnPattern;

typedef struct CastleKeepSpawnerWork {
    const CastleKeepSpawnPattern *pattern;
    s16 timer;
    u16 bit_index;
    u16 bit_mask;
    u16 reserved_0A;
} CastleKeepSpawnerWork;

typedef struct CastleKeepSpawnerObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    CastleKeepStateEntry state_entries[3];
    s16 state_depth;
    CastleKeepDestroyFn callback;
    void *tree_links[4];
    CastleKeepFigure *figure;
    u32 reserved_28[3];
    CastleKeepSpawnerWork spawner;
    u8 reserved_40[0x30];
    CastleKeepStageParams *stage_params;
} CastleKeepSpawnerObj;

typedef struct CastleKeepProjectileWork {
    u32 status_flags;
    CastleKeepCollisionBox *collider;
    CastleKeepDestroyFn saved_callback;
    Vec3f vel;
    u8 reserved_18[0x10];
    f32 motion_acc;
    u32 reserved_2C;
    u16 heading_angle;
    u16 reserved_32[2];
    u16 behavior_mode;
    s16 hit_timer;
    s16 reserved_3A;
} CastleKeepProjectileWork;

typedef struct CastleKeepProjectileObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    CastleKeepStateEntry state_entries[3];
    s16 state_depth;
    CastleKeepDestroyFn callback;
    void *tree_links[4];
    CastleKeepFigure *figure;
    u32 reserved_28[3];
    CastleKeepProjectileWork *work;
    Vec3f spawn_pos;
    s32 spawn_yaw;
    s32 spawn_mode;
    u8 reserved_4C[0x24];
    CastleKeepStageParams *stage_params;
} CastleKeepProjectileObj;

typedef struct CastleKeepFloorHit {
    u32 surface_data[16];
    f32 hit_y;
    u32 extra_data[81];
} CastleKeepFloorHit;

#endif /* STAGE_CASTLE_KEEP_ALPHA_H */
