#ifndef GFX_DISPLAY_LIST_AND_MODEL_ALPHA_H
#define GFX_DISPLAY_LIST_AND_MODEL_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct CvlDisplayNode {
    s16 flags;
    u8 pad_02[0x2E];
    struct CvlDisplayNode *next_a;
    struct CvlDisplayNode *next_b;
    u8 pad_38[0x28];
    struct CvlDisplayNode *child_a;
    struct CvlDisplayNode *child_b;
} CvlDisplayNode;

typedef struct CvlModelPhysics {
    u32 flags;
    u8 pad_04[0x04];
    u16 anim_flags;
    u16 flags_0A;
    u8 pad_0C[0x08];
    Vec3f pos;
    u8 pad_20[0x0C];
    f32 vel_x;
    u8 pad_30[0x04];
    f32 vel_z;
    u8 pad_38[0xC0];
    s16 action_state;
    u8 pad_FA[0x02];
    f32 hit_y;
    u8 pad_100[0x10];
    s32 timer_or_val;
    u8 pad_114[0x160];
    f32 radius1;
    f32 radius2;
    f32 height1;
    f32 height2;
} CvlModelPhysics;

typedef struct CvlModelState {
    u32 flags;
    CvlDisplayNode *root_node;
    CvlModelPhysics phys;
} CvlModelState;

typedef struct CvlSceneActor {
    u8 pad_00[0x14];
    struct CvlSceneActor *parent;
    u8 pad_18[0x3C];
    f32 pos_y;
    f32 pos_z;
    s16 rot_x;
    u16 yaw;
    u8 pad_60[0x48];
    Vec3f world_pos;
} CvlSceneActor;

typedef struct CvlModelNode {
    u8 pad_00[0x24];
    CvlSceneActor *actor;
    u8 pad_28[0x0C];
    CvlModelState *state;
} CvlModelNode;

typedef struct DisplayListAndCvlCollisionHit {
    u16 *surface;
    u32 pad_04;
    f32 dist;
    s16 *obj;
    Vec3f normal;
    f32 plane_d;
    Vec3f dir;
    u8 pad_2C[0x10];
    Vec3f hit_pos;
    u8 pad_48[0x18];
} DisplayListAndCvlCollisionHit;

typedef struct CvlCollisionHalf {
    u32 flags;
    DisplayListAndCvlCollisionHit primary;
    DisplayListAndCvlCollisionHit secondary;
} CvlCollisionHalf;

typedef enum CvlZoneSurfaceId {
    CVL_ZONE_SURFACE_15 = 0x15, /* triggers ActorCore_Leaf_0082(gWorkMem_0143) and splash effect 0x202 */
    CVL_ZONE_SURFACE_16 = 0x16, /* sets action_state 6 when depth exceeds 1.775 * radius1 */
    CVL_ZONE_SURFACE_17 = 0x17  /* sets action_state 7 or scales timer_or_val in 100..300 */
} CvlZoneSurfaceId;

typedef struct CvlCollisionReport {
    CvlCollisionHalf half[2];
} CvlCollisionReport;

#endif /* GFX_DISPLAY_LIST_AND_MODEL_ALPHA_H */
