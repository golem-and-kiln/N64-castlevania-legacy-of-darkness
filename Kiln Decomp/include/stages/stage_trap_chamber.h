#ifndef STAGE_TRAP_CHAMBER_H
#define STAGE_TRAP_CHAMBER_H

#include "common.h"
#include "types/cvl_math.h"

/* Trap chamber state dispatch handler IDs */
typedef enum StageTrapHandlerId {
    STAGE_TRAP_HANDLER_INIT = 0,
    STAGE_TRAP_HANDLER_UPDATE = 1,
    STAGE_TRAP_HANDLER_WAIT_TRIGGER = 2,
    STAGE_TRAP_HANDLER_FIRE = 3,
    STAGE_TRAP_HANDLER_COOLDOWN = 4
} StageTrapHandlerId;

/* Hierarchical state stack slot for the trap chamber object */
typedef struct StageTrapStateEntry {
    u8 step_count;
    u8 handler_id;
} StageTrapStateEntry;

/* Rectangular floor trigger zone and initial fire mode */
typedef struct StageTrapZone {
    s16 min_x;
    s16 min_z;
    s16 max_x;
    s16 max_z;
    u16 mode;
} StageTrapZone;

/* Stage placement configuration block attached to a trap chamber object */
typedef struct StageTrapConfig {
    u32 flags;
    Vec3f pos;
    s16 reserved_10[3];
    u16 angle;
    u16 zone_index;
} StageTrapConfig;

/* Per-instance runtime trap state nested at offset 0x34 */
typedef struct StageTrapWork {
    const StageTrapZone *zone;
    u16 frame_timer;
    u16 fire_timer;
    u16 zone_mode;
    u16 pad_0A;
} StageTrapWork;

/* Trap chamber actor/object instance */
typedef struct StageTrapChamberObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageTrapStateEntry state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    struct StageTrapChamberObject *parent;
    struct StageTrapChamberObject *first_child;
    struct StageTrapChamberObject *next_sibling;
    void *prev_sibling;
    s32 work_param;
    s16 state_index;
    s16 timer;
    void *figure;
    f32 pos_x;
    StageTrapWork trap;
    u8 pad_40[0x30];
    StageTrapConfig *config;
} StageTrapChamberObject;

/* Active player position block referenced by gWorkMem_0460 */
typedef struct StageTrapPlayerState {
    u8 pad_00[0x50];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
} StageTrapPlayerState;

/* Projectile sprite initialization descriptor (0x9C bytes) */
typedef struct StageTrapSpriteDesc {
    u16 kind;
    s16 type;
    s16 reserved_04;
    s16 duration;
    u16 reserved_08;
    u16 flags;
    u8 pad_0C[0x54];
    f32 radius;
    u8 pad_64[0x38];
} StageTrapSpriteDesc;

#endif /* STAGE_TRAP_CHAMBER_H */
