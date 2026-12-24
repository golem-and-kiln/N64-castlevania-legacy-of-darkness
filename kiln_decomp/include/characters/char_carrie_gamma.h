#ifndef CHAR_CARRIE_GAMMA_H
#define CHAR_CARRIE_GAMMA_H

#include "common.h"
#include "types/cvl_math.h"
#include "types/cvl_structs.h"

/* Game state header overlay for timing numerator/denominator floats at 0x04/0x08 */
typedef struct CharCarrieGameStateHead {
    s16 state_mode_a;
    s16 state_mode_b;
    f32 frame_time_num;
    f32 frame_time_den;
} CharCarrieGameStateHead;

/* Player controller flag block referenced from gGameState.state_field_2968 */
typedef struct CharCarriePlayerCtrl {
    u8 ctrl_bytes[14];
    u16 ctrl_flags;
} CharCarriePlayerCtrl;

/* Owner state referenced by Carrie's projectile extra_data->owner */
typedef struct CharCarrieOwnerState {
    u8 state_bytes[0x4B];
    u8 end_flag;
} CharCarrieOwnerState;

/* Bolt / homing orb motion and collision state inside extra_data + 0x08 */
typedef struct CharCarrieBoltState {
    u32 bolt_header[2];
    s16 sound_idx;
    s16 bolt_align;
    CvlTransformNode transform_node;
    u32 transform_tail[6];
    s16 step_timer;
    s16 duration;
    Vec3f start_pos;
    Vec3f end_pos;
    Vec3f vel;
    f32 speed_aux;
    f32 gravity;
    f32 roll_aux;
    s16 roll_angle;
    s16 angle_align;
    s16 col_step_idx;
    s16 impact_kind;
    u32 hit_reserved[9];
    Vec3f hit_pos;
    Vec3f hit_normal;
} CharCarrieBoltState;

/* Extra state attached to Carrie's homing orb object (obj->extra_data) */
typedef struct CharCarrieExtra {
    u32 header_flags;
    CharCarrieOwnerState *owner;
    CharCarrieBoltState bolt;
} CharCarrieExtra;

/* Sprite animation & effect context attached at obj->sprite_ctx (0x64) */
typedef struct CharCarrieSpriteCtx {
    s32 base_addr;
    u32 *anim_table;
    u32 *geom_table;
    s32 reserved_0c;
    void **bone_entries;
    u32 reserved_14[3];
    u8 sub_context[0x28];
    u16 state_flags;
} CharCarrieSpriteCtx;

/* Per-bone angle/offset limit entry (16 bytes per bone) */
typedef struct CharCarrieBoneParam {
    s16 x_limit;
    s16 x_align;
    s16 y_limit;
    s16 y_align;
    u32 extra_words[2];
} CharCarrieBoneParam;

/* Effect initialization descriptor passed to UiSprite_Leaf_0051 */
typedef struct CharCarrieEffectInit {
    u32 flags;
    f32 param_a;
    f32 param_b;
    f32 param_c;
    Vec3f scale;
    s16 mode_flag;
    s16 life_ticks;
    u32 mask_flags;
    void *geom_ptr;
} CharCarrieEffectInit;

/* Hierarchical object node layout used by Carrie's homing orb and charge aura */
typedef struct CharCarrieGammaCharCarrieObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    struct CharCarrieGammaCharCarrieObject *parent;
    struct CharCarrieGammaCharCarrieObject *first_child;
    struct CharCarrieGammaCharCarrieObject *next_sibling;
    void *prev_sibling;
    void *player_fig;
    s16 state_index;
    s16 timer;
    void *figure;
    s32 work_aux;
    CharCarrieExtra *extra_data;
    Vec3f pos;
    Vec3s rot;
    s16 rot_align;
    Vec3f scale;
    void *reserved_58;
    void *reserved_5c;
    void *reserved_60;
    CharCarrieSpriteCtx *sprite_ctx;
} CharCarrieGammaCharCarrieObject;

/* Skeleton/figure node layout with world_pos at 0x78 (used for hand attachment) */
typedef struct CharCarrieHandNode {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    struct CharCarrieHandNode *parent;
    void *owner_link;
    struct CharCarrieHandNode *next_sibling;
    struct CharCarrieHandNode *first_child;
    s32 draw_list_id;
    s32 owner_id;
    u32 reserved_20[7];
    u32 dlist_addr;
    s32 model_id;
    u32 reserved_44[3];
    Vec3f pos;
    s32 reserved_5c;
    Vec3s rot;
    s16 rot_align;
    Vec3f scale;
    s32 reserved_74;
    Vec3f world_pos;
} CharCarrieHandNode;

/* Particle node spawned during Carrie's charge release */
typedef struct CharCarrieParticleNode {
    s16 node_flags;
    u16 attr_flags;
    u32 reserved_04[5];
    CvlRgba8 color_a;
    CvlRgba8 color_b;
    u32 reserved_20[2];
    u16 delay_timer;
    u16 fade_timer;
    u32 reserved_2c[3];
    u32 tex_data;
    u32 dlist_addr;
    s32 model_id;
    u32 reserved_44[3];
    Vec3f pos;
    u32 reserved_5c[3];
    Vec3f scale;
    u32 reserved_74[13];
    s16 reserved_a8;
    s16 lifetime;
    Vec3f vel;
} CharCarrieParticleNode;

/* Charge aura figure node holding particle slots and charge level */
typedef struct CharCarrieFigNode {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    struct CharCarrieFigNode *parent;
    void *owner_link;
    struct CharCarrieFigNode *next_sibling;
    struct CharCarrieFigNode *first_child;
    s32 draw_list_id;
    s32 owner_id;
    u32 reserved_20[7];
    u32 dlist_addr;
    s32 model_id;
    u32 reserved_44[3];
    Vec3f pos;
    s32 reserved_5c;
    Vec3s rot;
    s16 rot_align;
    Vec3f scale;
    s32 reserved_74;
    CharCarrieParticleNode *particles[2][3];
    u32 reserved_90[6];
    s16 charge_level;
    s16 charge_align;
    Vec3f target_dir;
} CharCarrieFigNode;

/* Hitbox child node created during Carrie's charge start */
typedef struct CharCarrieHitboxObj {
    u32 reserved_00[2];
    u8 state_stack[6];
    s16 state_depth;
    u32 reserved_10[9];
    Vec3f target_pos;
    f32 radius;
    f32 height;
    s32 owner_handle;
} CharCarrieHitboxObj;

/* Sprite controller object driving Carrie's charge aura and burst particles */
typedef struct CharCarrieEffectCtrl {
    u32 reserved_00;
    u32 flags;
    u32 reserved_08;
    s16 reserved_0c;
    u16 state_counter;
    u32 reserved_10[2];
    CharCarrieHitboxObj *child_obj;
    CharCarrieFigNode *fig;
    u32 reserved_20[9];
    void (*step_fn)(void *);
    u32 reserved_48[11];
    u8 sub_mode;
} CharCarrieEffectCtrl;

/* Cloth/cape bone constraint rule entry */
typedef struct CharCarrieBoneRule {
    s32 mode;
    s32 axis;
    u16 bone_idx;
    f32 value;
} CharCarrieBoneRule;

typedef void (*CharCarrieStepFn)(void *);

typedef enum CharCarrieOrbPhase {
    CARRIE_ORB_PHASE_INIT = 0,
    CARRIE_ORB_PHASE_HOMING = 1,
    CARRIE_ORB_PHASE_FINISH = 2
} CharCarrieOrbPhase;

typedef enum CharCarrieSubHandler {
    CARRIE_SUB_FINISH = 0,
    CARRIE_SUB_SPAWN_ORB = 1,
    CARRIE_SUB_CHECK_ORB = 2,
    CARRIE_SUB_CAPE_STEP = 3,
    CARRIE_SUB_RELEASE = 4
} CharCarrieSubHandler;

typedef enum CharCarrieChargeMode {
    CARRIE_CHARGE_START = 0,
    CARRIE_CHARGE_MID = 1,
    CARRIE_CHARGE_MAX = 2,
    CARRIE_CHARGE_POWER_MID = 2,
    CARRIE_CHARGE_POWER_MAX = 4
} CharCarrieChargeMode;

typedef enum CharCarrieEffectSubMode {
    CARRIE_EFFECT_MODE_PRIMARY = 0,
    CARRIE_EFFECT_MODE_SECONDARY = 1
} CharCarrieEffectSubMode;

#endif /* CHAR_CARRIE_GAMMA_H */
