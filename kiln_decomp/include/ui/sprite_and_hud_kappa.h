#ifndef UI_SPRITE_AND_HUD_KAPPA_H
#define UI_SPRITE_AND_HUD_KAPPA_H

#include "common.h"
#include "types/cvl_math.h"

/* Target sprite/particle state driven by a UI sprite controller */
typedef struct SpriteAndHudUiSpriteTarget {
    u16 flags;
    u8 reserved_02[0x26];
    u16 frame_index;
    u8 reserved_2A[0x26];
    Vec3f pos;
    u8 reserved_5C[0x0C];
    Vec3f scale;
    u8 direction;
    u8 timer;
} SpriteAndHudUiSpriteTarget;

/* Controller state for randomized UI sprite animation and scaling */
typedef struct SpriteAndHudUiSpriteController {
    u8 reserved_00[0x0E];
    u16 step_count;
    u8 reserved_10[0x0C];
    SpriteAndHudUiSpriteTarget *target;
    u8 reserved_20[0x34];
    u16 max_steps;
    u8 reserved_56[0x06];
    Vec3f base_scale;
    u8 reserved_68[0x0C];
    u8 state;
} SpriteAndHudUiSpriteController;

/* Segment 0x06 sprite animation frame count header */
typedef struct UiSpriteSeg06Header {
    u8 reserved_00[6];
    u16 frame_count;
} UiSpriteSeg06Header;

typedef void (*UiSpriteStateCallback)(void *);

#endif /* UI_SPRITE_AND_HUD_KAPPA_H */
