#ifndef CHAR_REINHARDT_DELTA_H
#define CHAR_REINHARDT_DELTA_H

#include "common.h"
#include "types/cvl_math.h"

/* Leading view of gGameState exposing the frame delta float at offset 0x08 */
typedef struct ReinhardtGameStateTiming {
    u8 pad_00[0x08];
    f32 frame_delta;
} ReinhardtGameStateTiming;

/* Default sprite color table view over gStaticData_0316 */
typedef struct ReinhardtSpriteColorDefaults {
    u8 pad_00[0xD24];
    u32 primary_color;
    u32 secondary_color;
} ReinhardtSpriteColorDefaults;

/* 40-byte sprite initialization descriptor copied from gStaticData_0320/0325/0326 */
typedef struct ReinhardtSpriteInitConfig {
    u32 flags;
    u32 entries[9];
} ReinhardtSpriteInitConfig;

/* Hitbox / collision descriptor ("atari") attached to Reinhardt whip effects */
typedef struct ReinhardtEffectAtari {
    u16 flags;
    u8 pad_02[4];
    s16 damage;
} ReinhardtEffectAtari;

/* Point-light node attached to Reinhardt whip effects */
typedef struct ReinhardtPointLight {
    u16 flags;
    u8 pad_02[0x0E];
    void (*callback)(void *);
    u8 pad_14[0x20];
    Vec3f pos;
    f32 fade_a;
    f32 fade_b;
    CvlRgba8 color;
} ReinhardtPointLight;

/* Embedded effect parameter block inside COM_INFO (offset 0x08) */
typedef struct ReinhardtEffectParams {
    ReinhardtPointLight *point_light;
    u8 mode;
    u8 pad_05[3];
    s16 power;
    s16 effect_half;
    u8 pad_0C[8];
    f32 duration;
    u8 pad_18[8];
    s16 timer;
    u8 pad_22[2];
    Vec3f scale_vel;
    u8 pad_30[8];
    s16 target_half;
} ReinhardtEffectParams;

/* Effect common-info block ("COM_INFO") referenced at offset 0x34 of effect object */
typedef struct ReinhardtEffectComInfo {
    u32 flags;
    ReinhardtEffectAtari *atari;
    ReinhardtEffectParams params;
} ReinhardtEffectComInfo;

/* Base figure / sprite transform block ("base_fig") */
typedef struct ReinhardtBaseFig {
    u16 flags;
    u8 pad_02[0x1A];
    CvlRgba8 color;
    u8 pad_20[8];
    s16 kind;
    u8 pad_2A[0x26];
    Vec3f pos;
    u8 pad_5C[0x0C];
    Vec3f scale;
} ReinhardtBaseFig;

/* Reinhardt whip/aura effect object node */
typedef struct ReinhardtEffectObj {
    u8 pad_00[0x08];
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x10];
    ReinhardtBaseFig *base_fig;
    u8 pad_28[0x0C];
    ReinhardtEffectComInfo *com_info;
} ReinhardtEffectObj;

/* Sprite instance returned by UiSprite_Step_0115 */
typedef struct ReinhardtSpriteInstance {
    u8 pad_00[0x1C];
    ReinhardtBaseFig *fig;
    u8 pad_20[0x32];
    s16 lifetime;
} ReinhardtSpriteInstance;

/* Sprite sub-data returned by UiSprite_Step_0160 */
typedef struct ReinhardtSpriteSubData {
    u8 pad_00[0x5E];
    s16 tag_id;
} ReinhardtSpriteSubData;

/* Primary and secondary RGBA color preset pair for effect variants */
typedef struct ReinhardtEffectColorPair {
    u32 primary;
    u32 secondary;
} ReinhardtEffectColorPair;

#endif /* CHAR_REINHARDT_DELTA_H */
