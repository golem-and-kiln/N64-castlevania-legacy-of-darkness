#ifndef WORLD_DOORS_AND_GATES_KAPPA_H
#define WORLD_DOORS_AND_GATES_KAPPA_H

#include "common.h"
#include "types/cvl_math.h"

struct WorldDoorTrackObject;

/* Scene model / figure node with extended world position at 0xA8 */
typedef struct WorldDoorModel {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    struct WorldDoorModel *parent;
    void *owner_link;
    struct WorldDoorModel *next_sibling;
    struct WorldDoorModel *first_child;
    u32 render_layer;
    void *draw_list;
    u8 pad_20[4];
    u32 state_tag;
    u8 pad_28[20];
    u32 asset_id;
    s32 palette_param;
    u8 pad_44[12];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    u8 pad_64[4];
    Vec3f scale;
    u8 pad_74[52];
    Vec3f world_pos;
} WorldDoorModel;

/* 18-byte door VFX preset table entry */
typedef struct WorldDoorVfxPreset {
    s16 size_x;
    s16 size_y;
    s16 offset_x;
    s16 offset_y;
    s16 offset_z;
    u16 param_a;
    u16 param_b;
    u16 param_c;
    u16 trigger_dist;
} WorldDoorVfxPreset;

/* Door / gate VFX instance */
typedef struct WorldDoorVfx {
    s16 active_flags;
    s16 mode;
    s16 reserved_04;
    s16 duration;
    u16 reserved_08;
    u16 render_flags;
    u8 pad_0C[66];
    u16 param_a;
    u16 param_b;
    u16 param_c;
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    f32 size_x;
    f32 size_y;
} WorldDoorVfx;

/* Door / gate collision hitbox part */
typedef struct WorldDoorVfxPart {
    s16 type_00;
    s16 kind;
    s16 reserved_04;
    s16 flags;
    u8 pad_08[10];
    Vec3s rot;
    Vec3f offset;
    f32 width;
    f32 height;
} WorldDoorVfxPart;

/* Door path segment endpoints and state bytes */
typedef struct WorldDoorSegment {
    u32 flags_00;
    Vec3f pos_a;
    Vec3f pos_b;
    u8 pad_1C[6];
    u8 endpoint_state[2];
} WorldDoorSegment;

/* Spawn placement metadata */
typedef struct WorldDoorSpawnInfo {
    u32 flags_00;
    Vec3f pos;
    u8 pad_10[6];
    s16 yaw;
    u16 variant;
} WorldDoorSpawnInfo;

/* Tracked moving door state block (node + 0x34 pointer) */
typedef struct WorldDoorTrackState {
    u8 pad_00[12];
    WorldDoorVfx *vfx;
    WorldDoorSegment *segment;
    Vec3f anchor_pos;
    u8 pad_20[24];
    u8 cur_state;
    u8 pad_39[3];
    s32 sfx_handle;
    struct WorldDoorTrackObject *endpoints[2];
    f32 cur_progress;
    f32 total_length;
    u16 flags;
    u16 sfx_id;
    u8 prev_state;
    u8 pad_55[3];
} WorldDoorTrackState;

/* Door track controller object */
typedef struct WorldDoorTrackObject {
    u8 header_00[36];
    WorldDoorModel *model;
    u8 pad_28[12];
    WorldDoorTrackState *track;
    u8 pad_38[56];
    WorldDoorSpawnInfo *spawn_info;
} WorldDoorTrackObject;

/* 16-byte gate / torch configuration table entry */
typedef struct DoorsAndGatesWorldDoorConfig {
    u32 primary_dlist;
    u32 secondary_dlist;
    u16 flags;
    u16 timer;
    u16 speed_or_scale;
    u16 reserved_0E;
} DoorsAndGatesWorldDoorConfig;

/* Object state stack entry */
typedef struct DoorsAndGatesWorldDoorStateEntry {
    u8 sub_state;
    u8 phase;
} DoorsAndGatesWorldDoorStateEntry;

/* Embedded gate state block inside WorldDoorGateObject */
typedef struct WorldDoorGateState {
    s32 (*prev_callback)(void *);
    WorldDoorVfx *vfx;
    const DoorsAndGatesWorldDoorConfig *config;
    void *particle_vfx;
    u32 reserved_10;
    u32 reserved_14;
    u16 flags;
    u16 timer;
    f32 dist;
    u16 sfx_id;
    u16 reserved_22;
} WorldDoorGateState;

/* Gate / brazier object node */
typedef struct WorldDoorGateObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    DoorsAndGatesWorldDoorStateEntry state_stack[3];
    s16 state_depth;
    s32 (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    WorldDoorModel *model;
    u8 pad_28[12];
    WorldDoorGateState gate;
    u8 pad_58[24];
    WorldDoorSpawnInfo *spawn_info;
} WorldDoorGateObject;

/* Coordinator node managing up to 4 gate objects */
typedef struct WorldDoorManagerObject {
    u8 header_00[52];
    WorldDoorGateObject *slots[4];
    u16 init_done;
    u8 pad_46[42];
    WorldDoorSpawnInfo *spawn_info;
} WorldDoorManagerObject;

/* Sprite particle attachment user data */
typedef struct WorldDoorParticleData {
    WorldDoorModel *primary_model;
    WorldDoorModel *child_model;
    f32 anchor_y;
    u16 state_flags;
    u16 pad_0E;
} WorldDoorParticleData;

/* Sprite entity header with animation data pointer at 0x1C */
typedef struct WorldDoorSprite {
    u8 header_00[28];
    void *anim_data;
} WorldDoorSprite;

/* Ground raycast output buffer */
typedef struct WorldDoorRayHit {
    s32 hit_flags;
    u8 pad_04[104];
    f32 hit_offset_y;
    u8 pad_70[8];
    f32 normal_y;
    f32 normal_x;
    u8 pad_80[256];
} WorldDoorRayHit;

/* Mode values observed in gWorkMem_0445 for particle spawning */
enum {
    DOOR_WORK_MODE_32 = 32,
    DOOR_WORK_MODE_36 = 36,
    DOOR_WORK_MODE_42 = 42
};

/* Door audio state values mapping to SFX IDs 0x29E..0x2A1 */
enum {
    DOOR_SFX_STATE_0 = 0,
    DOOR_SFX_STATE_1 = 1,
    DOOR_SFX_STATE_2 = 2,
    DOOR_SFX_STATE_3 = 3
};

/* Stage overlay indices mapping to door config tables */
enum {
    DOOR_STAGE_OVL_1E = 0x1E,
    DOOR_STAGE_OVL_1F = 0x1F,
    DOOR_STAGE_OVL_20 = 0x20
};

typedef struct WorldDoorChildBoxSpec {
    f32 offset_y;
    f32 offset_z;
    f32 height;
} WorldDoorChildBoxSpec;

typedef void (*WorldDoorStateFn)(void *);

#endif /* WORLD_DOORS_AND_GATES_KAPPA_H */
