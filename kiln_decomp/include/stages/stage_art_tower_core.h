#ifndef STAGES_STAGE_ART_TOWER_CORE_H
#define STAGES_STAGE_ART_TOWER_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* Barrel top-level and nested update state indices */
typedef enum ArtTowerBarrelPhase {
    ART_TOWER_BARREL_PHASE_INIT = 0,
    ART_TOWER_BARREL_PHASE_UPDATE = 1
} ArtTowerBarrelPhase;

typedef enum ArtTowerBarrelSubState {
    ART_TOWER_BARREL_WAIT_HIT = 0,
    ART_TOWER_BARREL_BREAK = 1,
    ART_TOWER_BARREL_FADE_OUT = 2
} ArtTowerBarrelSubState;

/* Barrel debris fragment state indices */
typedef enum ArtTowerDebrisState {
    ART_TOWER_DEBRIS_WAIT_READY = 0,
    ART_TOWER_DEBRIS_INIT_MODEL = 1,
    ART_TOWER_DEBRIS_ANIMATE = 2
} ArtTowerDebrisState;

/* Swinging gate top-level, nested, and variant indices */
typedef enum ArtTowerGatePhase {
    ART_TOWER_GATE_PHASE_ALLOC = 0,
    ART_TOWER_GATE_PHASE_INIT = 1,
    ART_TOWER_GATE_PHASE_UPDATE = 2
} ArtTowerGatePhase;

typedef enum ArtTowerGateClosedSubState {
    ART_TOWER_GATE_WAIT_TRIGGER = 0,
    ART_TOWER_GATE_SWING_OPEN = 1,
    ART_TOWER_GATE_SPAWN_DUST = 2,
    ART_TOWER_GATE_IDLE_OPEN = 3
} ArtTowerGateClosedSubState;

typedef enum ArtTowerGateOpenedSubState {
    ART_TOWER_GATE_SNAP_OPEN = 0,
    ART_TOWER_GATE_ALREADY_OPEN_IDLE = 1
} ArtTowerGateOpenedSubState;

typedef enum ArtTowerGateVariant {
    ART_TOWER_GATE_VARIANT_LEFT = 0,
    ART_TOWER_GATE_VARIANT_RIGHT = 1
} ArtTowerGateVariant;

/* Two-byte nested state slot (invocation counter + active state index) */
typedef struct StageArtTowerArtTowerStateSlot {
    u8 counter;
    u8 state;
} StageArtTowerArtTowerStateSlot;

/* Stage actor spawn descriptor referenced by Art Tower props */
typedef struct ArtTowerActorInfo {
    u32 header_flags;
    Vec3f spawn_pos;
    u16 pad_10[3];
    u16 base_yaw;
    u16 variant_id;
} ArtTowerActorInfo;

/* Extended scene-graph model node used by Art Tower barrels, debris, and gates */
typedef struct ArtTowerModel {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    void *parent;
    void *owner_link;
    void *next_sibling;
    void *first_child;
    u8 color_rgba[4];
    u32 pad_1C[2];
    u8 env_rgba[4];
    u32 pad_28[4];
    u32 texture_phys;
    void *dlist_seg;
    s32 asset_base;
    u32 pad_44[3];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    Vec3f scale;
    u32 pad_70;
    void *model_handle;
} ArtTowerModel;

/* Barrel hit-volume descriptor allocated by GfxVfx_Step_0012 */
typedef struct ArtTowerHitbox {
    u16 flags_00;
    u16 pad_02;
    s16 active;
    s16 pad_06;
    s16 damage_type;
    u16 attr_flags;
    u8 pad_0C[0x3E];
    u8 hit_state;
    u8 pad_4B[3];
    Vec3s offset_rot;
    Vec3f offset_pos;
    f32 radius;
    f32 height;
} ArtTowerHitbox;

/* Barrel item-drop table entry */
typedef struct ArtTowerBarrelDrop {
    u16 reserved_00;
    u16 item_id;
    s32 event_flag;
    u16 item_param;
    u16 reserved_0A;
} ArtTowerBarrelDrop;

/* Barrel runtime work block */
typedef struct ArtTowerBarrelWork {
    u32 alloc_hdr[2];
    const ArtTowerBarrelDrop *drop_cfg;
    u8 alpha;
    u8 pad_0D[3];
    ArtTowerHitbox *hitbox;
    s32 (*orig_destroy)(void *);
} ArtTowerBarrelWork;

/* Destructible barrel object */
typedef struct ArtTowerBarrelObject {
    u16 flags;
    u16 type_id;
    u32 attributes;
    StageArtTowerArtTowerStateSlot state_slots[3];
    s16 state_depth;
    s32 (*destroy)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    ArtTowerModel *figure;
    u32 reserved_28[3];
    ArtTowerBarrelWork *work;
    u32 reserved_38[14];
    ArtTowerActorInfo *actor_info;
} ArtTowerBarrelObject;

/* Barrel debris fragment object */
typedef struct ArtTowerDebrisObject {
    u16 flags;
    u16 type_id;
    u32 attributes;
    StageArtTowerArtTowerStateSlot state_slots[3];
    s16 state_depth;
    void (*destroy)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    ArtTowerModel *figure;
    u32 reserved_28[3];
    Vec3f vel;
    Vec3f start_pos;
    Vec3s rot_vel;
    s16 pad_52;
    u32 frame_count;
    u32 max_frames;
    u8 initialized;
    u8 pad_5D[3];
} ArtTowerDebrisObject;

/* Swinging gate static configuration entry */
typedef struct ArtTowerGateConfig {
    u32 dlist_seg;
    s16 dir_sign;
    u16 event_flag;
    u32 reserved_08;
} ArtTowerGateConfig;

/* Swinging gate runtime work block */
typedef struct ArtTowerGateWork {
    u32 alloc_hdr[2];
    const ArtTowerGateConfig *config;
    u16 angular_speed;
    u16 open_angle;
    u16 already_open;
    u16 pad_12;
    void (*orig_destroy)(void *);
    u32 move_state[5];
    s32 sound_handle;
    s16 player_contact;
    s16 pad_32;
} ArtTowerGateWork;

/* Swinging gate object */
typedef struct ArtTowerGateObject {
    u16 flags;
    u16 type_id;
    u32 attributes;
    StageArtTowerArtTowerStateSlot state_slots[3];
    s16 state_depth;
    void (*destroy)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    ArtTowerModel *figure;
    u32 reserved_28[3];
    ArtTowerGateWork *work;
    u32 reserved_38[10];
    s32 (*collision_cb)(void *, void *);
    u32 pad_64;
    void *collision_mesh;
    u32 pad_6C;
    ArtTowerActorInfo *actor_info;
} ArtTowerGateObject;

/* Smoke particle auxiliary motion block */
typedef struct ArtTowerSmokeData {
    u32 header[2];
    f32 vel_x;
    f32 vel_y;
    f32 vel_z;
} ArtTowerSmokeData;

#endif /* STAGES_STAGE_ART_TOWER_CORE_H */
