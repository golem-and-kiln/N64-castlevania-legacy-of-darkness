#ifndef ENEMY_AI_CORE_THETA_H
#define ENEMY_AI_CORE_THETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*EnemyThetaStepFn)(void *arg);

typedef enum EnemyThetaMode {
    ENEMY_THETA_MODE_33 = 33,
    ENEMY_THETA_MODE_34 = 34,
    ENEMY_THETA_MODE_37 = 37,
    ENEMY_THETA_MODE_40 = 40,
    ENEMY_THETA_MODE_41 = 41
} EnemyThetaMode;

typedef enum EnemyThetaCmd {
    ENEMY_THETA_CMD_1 = 1,
    ENEMY_THETA_CMD_2 = 2,
    ENEMY_THETA_CMD_3 = 3,
    ENEMY_THETA_CMD_4 = 4,
    ENEMY_THETA_CMD_5 = 5
} EnemyThetaCmd;

typedef struct EnemyThetaStateSlot {
    u8 count;
    u8 step_id;
} EnemyThetaStateSlot;

typedef struct EnemyThetaScriptEntry {
    u8 cmd;
    u8 reserved_01;
    u16 delay;
    u16 reserved_04;
    u16 sound_id;
} EnemyThetaScriptEntry;

typedef struct EnemyThetaEffect {
    u16 status_flags;
    s16 kind;
    u8 pad_04[2];
    s16 angle;
    u8 pad_08[2];
    u16 render_flags;
    u8 pad_0C[0x42];
    Vec3s rot;
    Vec3f offset;
    f32 speed;
    f32 range;
} EnemyThetaEffect;

typedef struct EnemyThetaActor {
    u32 header;
    Vec3f pos;
    u32 pad_10;
    s16 yaw;
    s16 pitch;
    u16 script_index;
} EnemyThetaActor;

typedef struct EnemyThetaParticleData {
    u32 pad_00[2];
    Vec3f vel;
} EnemyThetaParticleData;

typedef struct EnemyThetaState {
    u32 pad_00[2];
    const EnemyThetaScriptEntry *script;
    u8 phase;
    u8 pad_0D[3];
    u32 timer;
    void (*saved_callback)(void *);
    s32 sound_handle;
    EnemyThetaEffect *effect;
} EnemyThetaState;

typedef struct EnemyThetaObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    EnemyThetaStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    void *alloc_ptr;
    s16 state_index;
    s16 timer;
    void *figure;
    u32 pad_30;
    EnemyThetaState *state;
    u32 pad_38[14];
    EnemyThetaActor *actor;
} EnemyThetaObject;

#endif /* ENEMY_AI_CORE_THETA_H */
