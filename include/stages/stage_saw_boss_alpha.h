#ifndef STAGE_SAW_BOSS_ALPHA_H
#define STAGE_SAW_BOSS_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*StageSawBossCallback)(void *);
typedef void *(*StageSawBossVoidPtrFn)(void *);
typedef s32 (*StageSawBossS32Fn)(void *);
typedef s32 (*StageSawBossHitFn)(void *, void *);

typedef enum StageSawRockState {
    STAGE_SAW_ROCK_STATE_0 = 0,
    STAGE_SAW_ROCK_STATE_1 = 1,
    STAGE_SAW_ROCK_STATE_2 = 2,
    STAGE_SAW_ROCK_STATE_3 = 3,
    STAGE_SAW_ROCK_STATE_4 = 4,
    STAGE_SAW_ROCK_STATE_5 = 5,
    STAGE_SAW_ROCK_STATE_6 = 6,
    STAGE_SAW_ROCK_STATE_7 = 7,
    STAGE_SAW_ROCK_STATE_8 = 8
} StageSawRockState;

typedef enum StageSawCtrlState {
    STAGE_SAW_CTRL_STATE_0 = 0,
    STAGE_SAW_CTRL_STATE_1 = 1,
    STAGE_SAW_CTRL_STATE_2 = 2
} StageSawCtrlState;

typedef enum StageSawSpawnSubstate {
    STAGE_SAW_SPAWN_WAIT = 0,
    STAGE_SAW_SPAWN_ROCK = 1
} StageSawSpawnSubstate;

typedef enum StageSawActorInitState {
    STAGE_SAW_ACTOR_STATE_0 = 0,
    STAGE_SAW_ACTOR_STATE_1 = 1
} StageSawActorInitState;

typedef enum StageSawBossSubstate {
    STAGE_SAW_BOSS_STEP_0 = 0,
    STAGE_SAW_BOSS_STEP_1 = 1,
    STAGE_SAW_BOSS_STEP_2 = 2,
    STAGE_SAW_BOSS_STEP_3 = 3
} StageSawBossSubstate;

typedef struct StageSawBossStateSlot {
    u8 step;
    u8 state;
} StageSawBossStateSlot;

typedef struct StageSawBossInstData {
    s32 header;
    s32 body;
} StageSawBossInstData;

typedef struct StageSawBossFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    void *parent;
    void *owner_link;
    void *next_sibling;
    struct StageSawBossFigure *first_child;
    u32 state_word_18;
    void *draw_list;
    f32 field_20;
    u32 state_word_24;
    u8 pad_28[20];
    void *seg_data;
    s32 anim_bank;
    u8 pad_44[12];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    u8 pad_64[16];
    void *anim_state;
    f32 mtx_78[16];
} StageSawBossFigure;

typedef struct StageSawBossVfx {
    s16 flags;
    s16 kind;
    s16 pad_04;
    s16 damage;
    s16 pad_08;
    u16 attr_flags;
    u8 pad_0C[66];
    Vec3s rot;
    Vec3f offset;
    f32 scale_x;
    f32 scale_y;
} StageSawBossVfx;

typedef struct StageSawBossSprite {
    u8 pad_00[28];
    void *render_node;
} StageSawBossSprite;

struct StageSawBossController;

typedef struct StageSawBossRock {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    StageSawBossStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    struct StageSawBossController *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageSawBossFigure *figure;
    u8 pad_28[12];
    void (*saved_callback)(void *);
    StageSawBossVfx *vfx;
    s32 pad_3C;
    StageSawBossSprite *sprite;
    s32 sfx_handle;
    u16 timer;
    u16 pad_4A;
    f32 step_dx;
} StageSawBossRock;

typedef struct StageSawBossController {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    StageSawBossStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    void *figure;
    u8 pad_28[12];
    void (*saved_callback)(void *);
    StageSawBossRock *children[5];
    u16 spawn_timer;
    u8 pad_4E[34];
    StageSawBossInstData *inst_data;
} StageSawBossController;

typedef struct StageSawBossActor {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    StageSawBossStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageSawBossFigure *figure;
    u8 pad_28[12];
    void (*saved_callback)(void *);
    s32 pad_38;
    Vec3f prev_pos;
    s32 pad_48;
    u16 phase_4C;
    u16 hit_flags;
    s32 knockback_timer;
    u8 pad_54[12];
    s32 (*hit_handler)(void *, void *);
    s32 pad_64;
    void *col_data;
    s32 pad_6C;
    StageSawBossInstData *inst_data;
} StageSawBossActor;

typedef struct StageSawBossPlayerFlags {
    u32 flags;
} StageSawBossPlayerFlags;

typedef struct StageSawBossPlayerPos {
    u8 pad_00[44];
    f32 x;
    f32 y;
    f32 z;
} StageSawBossPlayerPos;

#endif /* STAGE_SAW_BOSS_ALPHA_H */
