#ifndef UI_SPRITE_AND_HUD_BETA_H
#define UI_SPRITE_AND_HUD_BETA_H

#include "common.h"
#include "types/cvl_math.h"

#define UI_CLOTH_SPRING_END 0xFFU
#define UI_WIND_INDEX_END   0x8000U

#define UI_OVERRIDE_ACTIVE  0x8000U
#define UI_OVERRIDE_SNAP    0x4000U
#define UI_OVERRIDE_BLEND   0x2000U
#define UI_OVERRIDE_HOLD    0x9000U

typedef enum UiWindMode {
    UI_WIND_MODE_0 = 0,
    UI_WIND_MODE_1 = 1,
    UI_WIND_MODE_2 = 2,
    UI_WIND_MODE_3 = 3,
    UI_WIND_MODE_4 = 4,
    UI_WIND_MODE_5 = 5,
    UI_WIND_MODE_6 = 6,
    UI_WIND_MODE_7 = 7
} UiWindMode;

typedef struct UiSpriteVtx {
    s16 x;
    s16 y;
    s16 z;
    s16 flag;
    s16 u;
    s16 v;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} UiSpriteVtx;

typedef struct UiSpringLink {
    u8 v0;
    u8 v1;
    u8 pad_02[2];
    f32 weight;
} UiSpringLink;

typedef struct SpriteAndHudUiGfxCmd {
    u32 w0;
    u32 w1;
} SpriteAndHudUiGfxCmd;

typedef struct UiMeshBufferTable {
    u32 header;
    void *slots[4];
} UiMeshBufferTable;

typedef struct UiWindParams {
    u16 flags;
    u16 mode;
    Vec3f center;
    Vec3f amplitude;
    s16 angle;
    s16 phase_step;
    s16 phase;
    s16 wave_freq;
    u16 *indices;
} UiWindParams;

typedef struct UiOverrideState {
    u16 flags;
    s16 pad_02;
    f32 blend;
    Vec3f offset;
} UiOverrideState;

typedef struct UiClothMesh {
    UiSpriteVtx *base_verts;
    UiSpringLink *links;
    u32 reserved_08;
    UiMeshBufferTable *dl_bufs;
    UiMeshBufferTable *vtx_bufs;
    Vec3f origin;
    UiWindParams wind;
    UiOverrideState override_state;
} UiClothMesh;

typedef struct UiClothOwner {
    u8 pad_00[0x64];
    UiClothMesh *mesh;
    u8 pad_68[0x40];
    Vec3f anchor_pos;
} UiClothOwner;

#endif /* UI_SPRITE_AND_HUD_BETA_H */
