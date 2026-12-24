#ifndef ACTOR_ENTITY_BEHAVIOR_CORE_H
#define ACTOR_ENTITY_BEHAVIOR_CORE_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*ActorBehaviorCallback)(void *);

/* Trail behavior mode values used by ActorCore_Leaf_0012 and ActorCore_Leaf_0014 */
typedef enum ActorTrailMode {
    ACTOR_TRAIL_MODE_0 = 0,
    ACTOR_TRAIL_MODE_1 = 1,
    ACTOR_TRAIL_MODE_2 = 2
} ActorTrailMode;

/* Big-endian 4-byte RGBA channel layout */
typedef struct ActorRgbaBytes {
    u8 r;
    u8 g;
    u8 b;
    s8 a;
} ActorRgbaBytes;

/* Extended figure/model scene node used by particle and trail behaviors */
typedef struct ActorFigNode {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    struct ActorFigNode *parent;
    void *owner_link;
    struct ActorFigNode *next_sibling;
    struct ActorFigNode *first_child;
    u32 color0;
    union {
        u32 rgba;
        ActorRgbaBytes ch;
    } color1;
    u8 pad_20[8];
    u16 frame_cur;
    u16 frame_prev;
    u8 pad_2c[8];
    u32 tex_offset;
    u32 pad_38;
    u32 dlist_offset;
    u32 material_id;
    u8 pad_44[12];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    u32 pad_64;
    Vec3f scale;
    u8 pad_74[52];
    f32 world_x;
    f32 world_y;
    union {
        f32 world_z;
        struct {
            u16 max_frames;
            u8 end_alpha;
            u8 start_alpha;
        } fade;
    } z_or_fade;
    struct ActorFigNode *target_fig;
} ActorFigNode;

/* Sprite frame-step animation state embedded in behavior objects */
typedef struct ActorAnimState {
    u8 flags;
    u8 pad_01[3];
    u8 frame_counter;
    u8 frame_duration;
    u8 pad_06[4];
    u16 ctrl;
} ActorAnimState;

/* Particle/effect sprite behavior object */
typedef struct ActorBehaviorObj {
    u32 flags;
    u32 state_flags;
    u8 pad_08[6];
    u16 timer;
    u8 pad_10[12];
    ActorFigNode *fig;
    u8 pad_20[20];
    ActorAnimState anim;
    u8 pad_40[52];
    u8 step_index;
} ActorBehaviorObj;

/* Auxiliary sprite payload returned by UiSprite_Step_0159 */
typedef struct ActorSpriteExtra {
    u8 pad_00[12];
    f32 extra_val_c;
    f32 extra_val_10;
    void *target;
    u8 pad_18[16];
    void *linked_sprite;
} ActorSpriteExtra;

/* Trail emitter state returned by UiSprite_Step_0162 */
typedef struct ActorTrailState {
    u32 pad_00;
    f32 prev_x;
    f32 prev_z;
    f32 elapsed;
    u32 pad_10;
    f32 spawn_interval;
    s16 mode;
    s16 pad_1a;
    ActorFigNode *target_fig;
    ActorFigNode *particles[7];
    f32 velocities[7];
} ActorTrailState;

/* Typed view of gGameState timing fields and segment 0x06 base address */
typedef struct ActorGameStateView {
    u32 frame_flags;
    f32 delta_time;
    f32 base_delta_time;
    f32 time_scale;
    u8 pad_10[0x828];
    u32 segment_base;
} ActorGameStateView;

/* Segment 0x06 sprite-sheet header */
typedef struct EntityBehaviorCoreActorSeg06Header {
    u16 pad_00[3];
    u16 frame_count;
} EntityBehaviorCoreActorSeg06Header;

#endif /* ACTOR_ENTITY_BEHAVIOR_CORE_H */
