#ifndef WORLD_SCENE_AND_COLLISION_DELTA_H
#define WORLD_SCENE_AND_COLLISION_DELTA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*SceneStateHandler)(void *node);

typedef enum SceneScalePhase {
    SCENE_SCALE_PHASE_0 = 0,
    SCENE_SCALE_PHASE_1 = 1,
    SCENE_SCALE_PHASE_2 = 2,
    SCENE_SCALE_PHASE_3 = 3,
    SCENE_SCALE_PHASE_4 = 4
} SceneScalePhase;

typedef struct SceneColProbeResult {
    u32 hit_flags;
    u32 pad_04[2];
    f32 dy_primary;
    s16 *surface_primary;
    u32 pad_14[22];
    f32 dy_secondary;
    s16 *surface_secondary;
    u32 pad_74[70];
} SceneColProbeResult;

typedef struct SceneSeg06Entry {
    u16 type_id;
    u16 flags;
    u16 reserved_04;
    u16 frame_count;
} SceneSeg06Entry;

typedef struct SceneBeamElement {
    u32 pad_00[20];
    s16 rot_x;
    s16 rot_y;
    f32 pad_54;
    f32 length;
    f32 pad_5C;
    f32 width;
    f32 scale_z;
} SceneBeamElement;

typedef struct SceneFigureNode {
    s16 flags_hi;
    u16 flags_lo;
    u32 attr_flags;
    struct SceneFigureNode *parent;
    void *owner_link;
    struct SceneFigureNode *next_sibling;
    struct SceneFigureNode *first_child;
    u8 prim_r;
    u8 prim_g;
    u8 prim_b;
    u8 prim_a;
    u8 sec_r;
    u8 sec_g;
    u8 sec_b;
    u8 sec_a;
    u8 pad_20;
    u8 phase;
    u8 delay_counter;
    u8 anim_reset;
    u8 inactive;
    u8 pad_25[3];
    u16 frame_counter;
    u16 pad_2A;
    u32 pad_2C;
    u32 pad_30;
    u32 draw_list_off;
    u32 anim_ptr_a;
    u32 anim_ptr_b;
    u32 pad_40[4];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    f32 extra_val;
    Vec3f scale;
    u8 col_check_flag;
    u8 pad_75[3];
    u32 pad_78[5];
    u32 anim_tick;
    f32 target_scale;
    u16 shrink_frames;
    u16 grow_frames;
    u32 pad_98;
    f32 secondary_scale;
    u16 hold_frames;
    u16 pad_A2;
    u32 pad_A4;
    Vec3f world_pos;
    f32 ground_height;
} SceneFigureNode;

typedef struct SceneDeltaConfig {
    u32 header_00;
    s32 active_flag;
    f32 base_scale;
    f32 pad_0C;
    f32 pad_10;
    f32 target_scale;
    f32 min_scale;
    u32 pad_1C;
    u16 pad_20;
    u16 delay_frames;
    s16 anim_speed;
    s16 pad_26;
    u32 pad_28[2];
    SceneBeamElement *secondary_fig;
    SceneBeamElement *primary_fig;
} SceneDeltaConfig;

typedef struct SceneSpriteHandle {
    u32 pad_00[13];
    SceneDeltaConfig *config;
} SceneSpriteHandle;

typedef struct SceneSpriteVecBlock {
    u32 header;
    Vec3f pos;
} SceneSpriteVecBlock;

typedef struct SceneAttachTarget {
    u16 flags_hi;
    u16 flags_lo;
    u32 pad_04[27];
    SceneSpriteVecBlock *pos_block;
} SceneAttachTarget;

typedef struct SceneSpriteWork {
    u32 pad_00;
    u32 flags;
    u32 pad_08[3];
    SceneFigureNode *base_fig;
    SceneFigureNode *target_fig;
    SceneAttachTarget *attach_target;
    u32 pad_20[2];
    u16 pad_28;
    u8 alpha_byte;
} SceneSpriteWork;

typedef struct SceneDeltaOwnerSub {
    f32 val_00;
    f32 val_04;
    f32 val_08;
    f32 vel_x;
    f32 vel_y;
} SceneDeltaOwnerSub;

typedef struct SceneDeltaOwner {
    u32 pad_00[13];
    SceneDeltaOwnerSub motion;
} SceneDeltaOwner;

typedef struct SceneDeltaObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u32 pad_08;
    u16 frame_timer;
    s16 state_depth;
    void (*callback)(void *node);
    void *parent;
    SceneDeltaOwner *owner;
    SceneFigureNode *root_fig;
    u32 pad_20[12];
    s16 radius_param;
    s16 angle_offset;
    u32 pad_54[5];
    s16 phase_tick;
    s16 pad_6A;
    s16 angle;
    s16 pad_6E;
    u32 pad_70;
    u8 step_index;
} SceneDeltaObj;

typedef struct SceneGameStateView {
    u32 pad_00[2];
    f32 frame_scale;
    u32 pad_0C[523];
    u8 *seg6_base;
    u32 pad_83C[2121];
    SceneFigureNode *player_root;
    u32 pad_2964[96];
    s16 pad_2AE4;
    s16 pause_flag_a;
    s16 pause_flag_b;
} SceneGameStateView;

#endif /* WORLD_SCENE_AND_COLLISION_DELTA_H */
