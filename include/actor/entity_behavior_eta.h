#ifndef ACTOR_ENTITY_BEHAVIOR_ETA_H
#define ACTOR_ENTITY_BEHAVIOR_ETA_H

#include "common.h"
#include "types/cvl_math.h"

/* 4x4 floating-point transformation matrix (64 bytes) */
typedef struct EtaMtxF {
    f32 mf[4][4];
} EtaMtxF;

/* Extra transform and particle motion state embedded at offset 0x78 of EtaFigureNode */
typedef struct EtaFigureExtra {
    s32 reserved_00;
    Vec3f velocity;
    f32 gravity;
    f32 vertical_accum;
    f32 floor_y;
    f32 scale_step;
    f32 reserved_20;
    f32 reserved_24;
    f32 spin_x;
    f32 spin_y;
    Vec3f alt_pos;
    s32 reserved_3C;
} EtaFigureExtra;

/* Scene-graph figure/model node layout used by entity behavior helpers (0x00..0xB8) */
typedef struct EtaFigureNode {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    void *parent;
    void *owner_link;
    struct EtaFigureNode *next_sibling;
    struct EtaFigureNode *first_child;
    void *matrix_ptr;
    u8 pad_1C[3];
    u8 alpha;
    u8 pad_20[8];
    s16 render_mode;
    u8 pad_2A[10];
    u32 asset_addr;
    u8 pad_38[4];
    u32 display_list;
    s32 param_40;
    u8 pad_44[12];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[6];
    Vec3f scale;
    u8 pad_74[4];
    EtaFigureExtra extra;
} EtaFigureNode;

/* Sprite user-data block attached to effect sprites */
typedef struct EtaSpriteUserData {
    u8 pad_00[8];
    EtaFigureNode *root_figure;
    u8 pad_0C[8];
    s32 total_frames;
    s32 repeat_count;
} EtaSpriteUserData;

/* Effect sprite instance returned by UiSprite_Step_0115 */
typedef struct EtaEffectSprite {
    u32 kind_00;
    u32 flags;
    u8 pad_08[4];
    u16 frame_timer;
    u8 pad_0E[14];
    EtaFigureNode *figure;
    u8 pad_20[50];
    u16 angle_52;
    u8 pad_54[8];
    Vec3f scale_5C;
    u8 pad_68[12];
    u8 phase;
    u8 pad_75[3];
} EtaEffectSprite;

/* Actor node holding a pointer to an EtaFigureNode at offset 0x24 */
typedef struct EtaActorNode {
    u8 pad_00[0x24];
    EtaFigureNode *figure;
} EtaActorNode;

/* Sprite spawn descriptor block (40 bytes) */
typedef struct EtaSpriteSpawnDesc {
    u32 flags;
    u32 words[9];
} EtaSpriteSpawnDesc;

/* Projectile/beam work payload allocated with size 0x50 */
typedef struct EtaBeamWork {
    u8 pad_00[8];
    s32 active_flag;
    f32 range;
    Vec3f dir;
    Vec3f origin;
    u8 pad_28[24];
    f32 radius;
    f32 speed;
    s32 owner_id;
    u32 color_rgba;
} EtaBeamWork;

/* Child effect node created for kinds 0x215F */
typedef struct EtaPointEffectNode {
    u8 pad_00[0x38];
    u32 flags;
    Vec3f pos;
    f32 val_48;
    f32 val_4C;
    f32 val_50;
} EtaPointEffectNode;

typedef void *(*EtaPhaseCallback)(void *sprite);
typedef void (*EtaStateStepCallback)(void *node);

#endif /* ACTOR_ENTITY_BEHAVIOR_ETA_H */
