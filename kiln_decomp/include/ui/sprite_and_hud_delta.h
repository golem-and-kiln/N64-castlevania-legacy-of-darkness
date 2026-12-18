#ifndef UI_SPRITE_AND_HUD_DELTA_H
#define UI_SPRITE_AND_HUD_DELTA_H

#include "common.h"
#include "types/cvl_math.h"

/* 16-byte N64 vertex record used by sprite/cloth vertex delta routines */
typedef struct UiSpriteVertex {
    Vec3s pos;
    u16 flags;
    s16 texcoord[2];
    u8 color[4];
} UiSpriteVertex;

/* 8-byte display list command pair */
typedef struct UiSpriteGfxCmd {
    u32 w0;
    u32 w1;
} UiSpriteGfxCmd;

/* 8-byte bone/vertex mapping entry terminated by tag == 0xFF */
typedef struct UiSpriteBoneEntry {
    u8 tag;
    u8 vertex_index;
    u8 pad_02[6];
} UiSpriteBoneEntry;

/* Double-buffered pointer table indexed by active buffer slot */
typedef struct UiSpriteBufferTable {
    u32 count;
    void *buffers[2];
} UiSpriteBufferTable;

/* Sprite / deformable mesh state block */
typedef struct UiSpriteMesh {
    UiSpriteVertex *base_verts;
    UiSpriteBoneEntry *bones;
    u32 reserved_08;
    UiSpriteBufferTable *dl_buffers;
    UiSpriteBufferTable *vtx_buffers;
    Vec3f offset_pos;
    u8 reserved_20[0x28];
    u16 flags;
    u16 reserved_4A;
    u32 reserved_4C;
    Vec3f cached_pos;
} UiSpriteMesh;

/* Limb descriptor holding a 0x8000-terminated vertex index list */
typedef struct UiSpriteLimb {
    u8 reserved_00[0x24];
    u16 *indices;
} UiSpriteLimb;

/* Anchor target holding world/object base position at +0xA8 */
typedef struct UiSpriteTarget {
    u8 reserved_00[0xA8];
    Vec3f base_pos;
} UiSpriteTarget;

/* Hierarchical figure node traversed during payload propagation */
typedef struct UiSpriteFigNode {
    u16 flags;
    u16 pad_02;
    u32 reserved_04[3];
    struct UiSpriteFigNode *next_sibling;
    struct UiSpriteFigNode *first_child;
    u32 reserved_18[8];
    s32 payload;
} UiSpriteFigNode;

/* Per-vertex axis clamp bounds (28 bytes per entry) */
typedef struct UiSpriteClampRule {
    u32 axis_mask;
    f32 min_bounds[3];
    f32 max_bounds[3];
} UiSpriteClampRule;

/* Sprite/HUD pool header embedded at +0x34 of pool manager object */
typedef struct UiSpritePoolHeader {
    u32 capacity;
    u16 reserved_04;
    u16 active_count;
    void *work_mem;
    void *head_primary;
    void *head_secondary;
} UiSpritePoolHeader;

/* 120-byte pool element */
typedef struct UiSpritePoolEntry {
    u8 bytes[0x78];
} UiSpritePoolEntry;

/* Pool manager object */
typedef struct UiSpritePoolObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *obj_arg);
    u32 reserved_14[4];
    void *pool_mem;
    u32 reserved_28[3];
    UiSpritePoolHeader pool_hdr;
} UiSpritePoolObj;

#endif /* UI_SPRITE_AND_HUD_DELTA_H */
