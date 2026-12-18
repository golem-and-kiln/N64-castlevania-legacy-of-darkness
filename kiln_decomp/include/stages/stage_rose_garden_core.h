#ifndef STAGE_ROSE_GARDEN_CORE_H
#define STAGE_ROSE_GARDEN_CORE_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*RoseCallbackFn)(void *arg);

typedef enum RoseMainState {
    ROSE_MAIN_STATE_INIT = 0,
    ROSE_MAIN_STATE_UPDATE = 1
} RoseMainState;

typedef enum RoseObjectState {
    ROSE_OBJ_STATE_INIT = 0,
    ROSE_OBJ_STATE_BLOOM = 1,
    ROSE_OBJ_STATE_WITHER = 2,
    ROSE_OBJ_STATE_CLEANUP = 3
} RoseObjectState;

typedef enum RoseCoverState {
    ROSE_COVER_STATE_INIT = 0,
    ROSE_COVER_STATE_UPDATE = 1
} RoseCoverState;

typedef enum RoseWatchState {
    ROSE_WATCH_STATE_INIT = 0,
    ROSE_WATCH_STATE_UPDATE = 1
} RoseWatchState;

typedef enum RoseSkyState {
    ROSE_SKY_STATE_SELECT = 0,
    ROSE_SKY_STATE_PHASE = 1
} RoseSkyState;

typedef enum RoseSkyPhase {
    ROSE_SKY_PHASE_DAY = 0,
    ROSE_SKY_PHASE_EVENING = 1,
    ROSE_SKY_PHASE_NIGHT = 2,
    ROSE_SKY_PHASE_DAWN = 3
} RoseSkyPhase;

typedef enum RoseWatcherSubState {
    ROSE_WATCHER_SUB_0 = 0,
    ROSE_WATCHER_SUB_1 = 1,
    ROSE_WATCHER_SUB_2 = 2,
    ROSE_WATCHER_SUB_3 = 3,
    ROSE_WATCHER_SUB_4 = 4,
    ROSE_WATCHER_SUB_5 = 5,
    ROSE_WATCHER_SUB_6 = 6
} RoseWatcherSubState;

typedef struct RoseStateSlot {
    u8 sub_step;
    u8 state_id;
} RoseStateSlot;

typedef struct RoseColorRgba {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} RoseColorRgba;

typedef struct RoseInstanceData {
    u8 pad_00[24];
    u16 variant;
} RoseInstanceData;

typedef struct RoseFigure {
    u16 vis_flags;
    u16 flags;
    u8 pad_04[20];
    RoseColorRgba lighting;
    u8 pad_1c[8];
    RoseColorRgba fog;
    s16 anim_mode;
    s16 anim_variant;
    u8 pad_2c[16];
    u32 model_addr;
    s32 env_param;
    u8 pad_44[12];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[18];
    void *col_handle;
} RoseFigure;

typedef struct RoseTrigger {
    u8 pad_00[4];
    Vec3f pos;
    s16 kind;
    s16 pad_12;
    s16 radius_x;
    s16 radius_z;
    s16 flags;
} RoseTrigger;

typedef struct RoseSpriteWork {
    u8 pad_00[8];
    u16 yaw;
    u16 pitch;
    u16 timer;
} RoseSpriteWork;

typedef struct RoseGardenObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    RoseStateSlot state_stack[3];
    s16 state_depth;
    RoseCallbackFn destroy;
    void *parent;
    void *first_child;
    struct RoseGardenObj *child_obj;
    void *prev_sibling;
    RoseFigure *fig;
    u8 pad_28[12];
    union {
        struct {
            u16 flags;
            u16 pad_36;
            RoseFigure *figs[5];
        } rose;
        struct {
            void *rooms[5];
            void *handle;
        } watch;
        s32 time_score;
    } state;
    u8 pad_4c[16];
    void *spawn_data;
    u8 pad_60[16];
    RoseInstanceData *inst_data;
} RoseGardenObj;

#endif /* STAGE_ROSE_GARDEN_CORE_H */
