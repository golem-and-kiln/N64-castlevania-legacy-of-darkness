#ifndef STAGE_CRYSTAL_PUZZLE_ALPHA_H
#define STAGE_CRYSTAL_PUZZLE_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* RGBA color quadruple used by crystal render figures */
typedef struct CrystalColor {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} CrystalColor;

/* State-machine stack slot embedded in stage actor headers */
typedef struct CrystalStateSlot {
    u8 timer;
    u8 state_id;
} CrystalStateSlot;

/* Stage spawn parameters attached to crystal actors */
typedef struct CrystalSpawnParams {
    u8 header_data[24];
    u16 crystal_id;
    u16 reserved_1A;
} CrystalSpawnParams;

/* Render figure node used by crystal entities and shards */
typedef struct CrystalFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    void *parent;
    void *owner_link;
    void *next_sibling;
    void *first_child;
    CrystalColor prim_color;
    s32 fog_color;
    void *matrix_ptr;
    CrystalColor env_color;
    u8 style_data[20];
    u32 display_list;
    s32 segment_base;
    u8 transform_pad[12];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    u32 scale_pad;
    Vec3f scale;
    void *collision_data;
} CrystalFigure;

/* Hitbox and health collider attached to destructible crystals */
typedef struct CrystalCollider {
    u16 flags;
    u16 reserved_02;
    s16 team_id;
    s16 reserved_06;
    s16 hp;
    u16 attr_flags;
    u8 reserved_0C;
    u8 mode_byte;
    u8 body_pad[56];
    s16 last_damage;
    u16 reserved_48;
    u8 hit_flag;
    u8 hit_pad[9];
    Vec3f offset;
    f32 radius;
    f32 height;
} CrystalCollider;

/* Projectile work state owned by crystal attack projectiles */
typedef struct CrystalProjectileWork {
    u8 header_data[64];
    f32 speed;
} CrystalProjectileWork;

/* Projectile actor node spawned by active crystals */
typedef struct CrystalProjectileNode {
    u16 kind_id;
    u16 flags;
    u8 header_pad[48];
    CrystalProjectileWork *work;
    u32 status_flags;
} CrystalProjectileNode;

/* Per-instance work block allocated for crystal entities */
typedef struct CrystalWorkData {
    u32 reserved_00;
    CrystalCollider *collider;
    void (*prev_destroy_cb)(void *);
    s16 random_seed;
    s16 pad_0E;
    u32 reserved_10[4];
    CrystalProjectileNode *projectile;
    s32 hit_cooldown;
} CrystalWorkData;

/* Orbiting ring crystal actor node */
typedef struct CrystalOrbitNode {
    u16 kind_id;
    u16 flags;
    u32 frame_counter;
    CrystalStateSlot state_stack[3];
    s16 state_depth;
    void (*destroy_cb)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    CrystalFigure *figure;
    u8 link_pad[12];
    u32 orbit_header;
    u16 orbit_tick;
    u16 orbit_pad;
    u8 motion_ctx[52];
    CrystalSpawnParams *spawn_params;
} CrystalOrbitNode;

/* Callback wrapper actor node for stage crystal hooks */
typedef struct CrystalCallbackNode {
    u16 kind_id;
    u16 flags;
    u8 header_pad[48];
    s32 (*step_cb)(void *);
} CrystalCallbackNode;

/* Destructible crystal and central seal actor node */
typedef struct CrystalEntityNode {
    u16 kind_id;
    u16 flags;
    u32 frame_counter;
    CrystalStateSlot state_stack[3];
    s16 state_depth;
    void (*destroy_cb)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    CrystalFigure *figures[2];
    u32 reserved_2C;
    u32 reserved_30;
    CrystalWorkData *work_data;
    u8 body_pad[48];
    void *collision_handle;
    u32 reserved_6C;
    CrystalSpawnParams *spawn_params;
} CrystalEntityNode;

/* Inline physics payload for crystal shatter shard actors */
typedef struct CrystalShardPayload {
    Vec3f init_pos;
    f32 init_scale_x;
    f32 init_scale_y;
    s16 init_rot_x;
    s16 init_rot_y;
    f32 max_lifetime;
    f32 vel_x;
    f32 vel_y;
    f32 vel_z;
    u32 tint_rgba;
} CrystalShardPayload;

/* Crystal shatter shard actor node */
typedef struct CrystalShardNode {
    u16 kind_id;
    u16 flags;
    u32 frame_counter;
    CrystalStateSlot state_stack[3];
    s16 state_depth;
    void (*destroy_cb)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    CrystalFigure *figures[2];
    u32 reserved_2C;
    u32 reserved_30;
    CrystalShardPayload shard;
} CrystalShardNode;

/* Player velocity state referenced for predictive crystal targeting */
typedef struct CrystalPlayerState {
    u8 header_pad[44];
    f32 vel_x;
    f32 vel_y;
    f32 vel_z;
    u8 body_pad[612];
    f32 move_scale;
} CrystalPlayerState;

#endif /* STAGE_CRYSTAL_PUZZLE_ALPHA_H */
