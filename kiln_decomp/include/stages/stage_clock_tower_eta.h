#ifndef STAGES_STAGE_CLOCK_TOWER_ETA_H
#define STAGES_STAGE_CLOCK_TOWER_ETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Packed RGBA color helper for sprite and effect tint calls */
#define CLOCK_TOWER_RGBA(r, g, b, a) \
    ((s32)((((u32)(r)) << 24) | (((u32)(g)) << 16) | (((u32)(b)) << 8) | ((u32)(a))))

/* Difficulty flag bits in gWorkMem_0432 */
#define CLOCK_TOWER_DIFF_EASY_BIT  0x10U
#define CLOCK_TOWER_DIFF_HARD_BIT  0x40U

/* Callback typedefs for sprite update hooks */
typedef void (*ClockTowerVoidCallback)(void *ctx);
typedef void *(*ClockTowerPtrCallback)(void *ctx);

/* Phase states for Clock Tower energy bolt projectiles */
typedef enum ClockTowerBoltPhase {
    CLOCK_TOWER_BOLT_CHARGE = 0,
    CLOCK_TOWER_BOLT_FLY = 1,
    CLOCK_TOWER_BOLT_DETONATE = 2
} ClockTowerBoltPhase;

/* Phase states for Clock Tower explosion sprites */
typedef enum ClockTowerExplosionPhase {
    CLOCK_TOWER_EXPLOSION_EXPAND = 0,
    CLOCK_TOWER_EXPLOSION_FINISH = 1
} ClockTowerExplosionPhase;

/* Outer state machine states for Clock Tower stage props */
typedef enum ClockTowerPropState {
    CLOCK_TOWER_PROP_INIT = 0,
    CLOCK_TOWER_PROP_UPDATE = 1,
    CLOCK_TOWER_PROP_CLEANUP = 2
} ClockTowerPropState;

/* Inner sub-states dispatched while Clock Tower stage prop is active */
typedef enum ClockTowerPropSubState {
    CLOCK_TOWER_PROP_SUB_0 = 0,
    CLOCK_TOWER_PROP_SUB_1 = 1,
    CLOCK_TOWER_PROP_SUB_2 = 2,
    CLOCK_TOWER_PROP_SUB_3 = 3
} ClockTowerPropSubState;

/* Sprite phase container (phase byte at offset 0x74) */
typedef struct ClockTowerSpriteObj {
    u8 header[0x74];
    u8 phase;
} ClockTowerSpriteObj;

/* Sprite collision hit status record (flag at offset 0x4B) */
typedef struct ClockTowerHitInfo {
    u8 header[0x4B];
    u8 hit_flag;
} ClockTowerHitInfo;

/* Raycast result buffer passed to StageClockTower_Math_0205 */
typedef struct ClockTowerRaycastHit {
    u8 header[0x08];
    f32 distance;
    u8 pad_0c[0x04];
    Vec3f normal;
    u8 pad_1c[0x20];
    Vec3f hit_pos;
    u8 tail[0x18];
} ClockTowerRaycastHit;

/* Per-projectile work block for Clock Tower energy bolts */
typedef struct ClockTowerProjectileWork {
    u8 header[0x08];
    Vec3f ray_origin;
    Vec3f hit_pos;
    Vec3f hit_normal;
    Vec3f velocity;
    s16 impact_steps;
    s16 check_timer;
    s16 has_hit;
    s16 pad_3e;
    Vec3f start_pos;
    s16 step_count;
    s16 pad_4e;
    f32 scale_factor;
} ClockTowerProjectileWork;

/* Explosion sphere work block */
typedef struct ClockTowerExplosionWork {
    u8 header[0x08];
    Vec3f base_pos;
    f32 progress;
} ClockTowerExplosionWork;

/* Expanding shockwave ring work block */
typedef struct ClockTowerRingWork {
    u8 header[0x08];
    f32 scale;
} ClockTowerRingWork;

/* Continuous beam sprite work block */
typedef struct ClockTowerBeamWork {
    u8 header[0x08];
    Vec3f origin;
    Vec3f prev_hit_pos;
    Vec3f dir;
    Vec3f hit_pos;
    s16 stop_flag;
    s16 pad_3a;
} ClockTowerBeamWork;

/* Attack hitbox descriptor (0x9C bytes, zero-initialized via CoreObj_Leaf_0010) */
typedef struct ClockTowerAttackDesc {
    s16 header_00;
    s16 kind_flags;
    s16 header_04;
    s16 damage;
    s16 header_08;
    u16 attr_flags;
    u8 body_0c[0x50];
    f32 size_a;
    f32 size_b;
    f32 size_c;
    u8 tail_68[0x34];
} ClockTowerAttackDesc;

/* Beam visual configuration copied from gStaticData_0317 (0x28 bytes) */
typedef struct ClockTowerBeamConfig {
    u32 flags;
    u32 words[9];
} ClockTowerBeamConfig;

/* Scene model node used by Clock Tower projectiles, beams, decals, and props */
typedef struct StageClockTowerClockTowerModelNodeV3 {
    u16 type_flags;
    u16 flags;
    u8 pad_04[0x14];
    u32 fog_color;
    u8 pad_1c[0x08];
    u32 ambient_color;
    u8 pad_28[0x14];
    u32 display_list;
    s32 segment_base;
    u8 pad_44[0x0C];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[0x06];
    Vec3f scale;
    void *render_handle;
    CvlMtx4f matrix;
} StageClockTowerClockTowerModelNodeV3;

/* Actor extra data referencing aim vector and active beam sprite */
typedef struct ClockTowerActorExtra {
    u8 header[0x10];
    Vec3f aim_dir;
    u8 pad_1c[0x34];
    void *beam_sprite;
} ClockTowerActorExtra;

/* Actor object owning a model and projectile/beam extra state */
typedef struct ClockTowerActorObj {
    u8 header[0x24];
    StageClockTowerClockTowerModelNodeV3 *model;
    u8 pad_28[0x0C];
    ClockTowerActorExtra *extra;
} ClockTowerActorObj;

/* Hierarchical state-machine slot pair (step counter + state index) */
typedef struct StageClockTowerClockTowerStateSlotV4 {
    u8 step_count;
    u8 state_id;
} StageClockTowerClockTowerStateSlotV4;

/* Stage prop spawn parameters */
typedef struct ClockTowerPropParam {
    u8 header[0x04];
    u8 bounds[0x14];
    u16 variant_id;
    u16 pad_1a;
} ClockTowerPropParam;

/* Clock Tower stage prop object with dual models and nested state stack */
typedef struct ClockTowerPropObj {
    u8 header[0x08];
    StageClockTowerClockTowerStateSlotV4 state_stack[3];
    s16 state_depth;
    ClockTowerVoidCallback destroy_cb;
    u8 links[0x10];
    StageClockTowerClockTowerModelNodeV3 *primary_model;
    StageClockTowerClockTowerModelNodeV3 *secondary_model;
    u8 pad_2c[0x08];
    Vec3s local_rot;
    u8 pad_3a[0x36];
    ClockTowerPropParam *spawn_param;
} ClockTowerPropObj;

STATIC_ASSERT(sizeof(ClockTowerRaycastHit) == 0x60, "ClockTowerRaycastHit size");
STATIC_ASSERT(sizeof(ClockTowerAttackDesc) == 0x9C, "ClockTowerAttackDesc size");
STATIC_ASSERT(sizeof(ClockTowerBeamConfig) == 0x28, "ClockTowerBeamConfig size");

#endif /* STAGES_STAGE_CLOCK_TOWER_ETA_H */
