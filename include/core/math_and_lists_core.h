#ifndef CORE_MATH_AND_LISTS_CORE_H
#define CORE_MATH_AND_LISTS_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* 64-bit N64 RSP/RDP display list command pair */
typedef struct CoreGfxCmd {
    u32 w0;
    u32 w1;
} CoreGfxCmd;

/* Ambient and directional light slots inside a light buffer */
typedef struct CoreAmbientEntry {
    u32 col;
    u32 colc;
} CoreAmbientEntry;

typedef struct CoreLightEntry {
    u32 col;
    u32 colc;
    u32 dir;
    u32 pad_0C;
} CoreLightEntry;

typedef struct CoreLightBuffer {
    CoreAmbientEntry ambient;
    CoreLightEntry lights[8];
} CoreLightBuffer;

typedef struct CoreLightInput {
    u32 color;
    u32 dir;
} CoreLightInput;

typedef struct CoreLightBufDesc {
    u32 header;
    void *buffers[3];
} CoreLightBufDesc;

/* Segmented display-list and bone-matrix descriptor records */
typedef struct CoreDlistEntry {
    u32 dl_addr;
    u16 stride_a;
    u16 pad_06;
    u16 stride_b;
    u16 pad_0A;
    u32 base_off;
} CoreDlistEntry;

typedef struct CoreSegmentGfxTable {
    u32 header;
    u32 display_lists[3];
} CoreSegmentGfxTable;

typedef struct CoreSegmentedPart {
    u32 dl_addr;
    u32 mtx_addr;
} CoreSegmentedPart;

typedef struct CoreSegmentedMesh {
    u32 base_dl;
    s32 part_count;
    CoreSegmentedPart parts[1];
} CoreSegmentedMesh;

/* View of the master game state covering scissor, fog, and segment tables */
typedef struct CoreGameStateView {
    u8 pad_00[0x24];
    s16 frame_mode;
    u8 pad_26[6];
    s16 buf_slot;
    u8 pad_2E[0x22];
    s16 scissor_left;
    s16 scissor_top;
    s16 scissor_right;
    s16 scissor_bottom;
    s16 pending_left;
    s16 pending_top;
    s16 pending_right;
    s16 pending_bottom;
    s16 scissor_adj_left[3];
    s16 scissor_adj_top[3];
    s16 scissor_adj_right[3];
    s16 scissor_adj_bottom[3];
    s16 alt_buf_slot;
    u8 pad_7A[2];
    u8 fog_rgba[4];
    u8 pad_80[0x20];
    s16 mtx_slot;
    u8 pad_A2[0x4CE];
    u8 *seg_bases[32];
} CoreGameStateView;

/* Standard hierarchical scene-graph render node */
typedef struct CoreSceneNode {
    s16 kind_flags;
    u16 flags;
    u32 attr_flags;
    struct CoreSceneNode *owner_target;
    void *owner_link;
    struct CoreSceneNode *next_sibling;
    struct CoreSceneNode *first_child;
    u8 prim_rgba[4];
    u8 env_rgba[4];
    u8 blend_rgba[4];
    u8 fog_rgba[4];
    u16 mtx_idx_a;
    u16 mtx_idx_b;
    void *anim_ptr;
    struct CoreSceneNode *override_target;
    s32 pre_dl;
    s32 mid_dl;
    s32 main_dl;
    s32 seg_index;
    void *mtx_buffers[3];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    u32 pad_64;
    Vec3f scale;
    u32 pad_74;
    f32 matrix[4][4];
} CoreSceneNode;

/* Light-group scene node layout (kind_flags & 0x20) */
typedef struct CoreLightNode {
    s16 kind_flags;
    u16 flags;
    u32 attr_flags;
    void *owner_target;
    void *owner_link;
    void *next_sibling;
    void *first_child;
    u8 pad_18[0x20];
    void *next_light_node;
    CoreLightBufDesc *light_buf_desc;
    s32 light_count;
    void *mtx_buffers[3];
    u8 pad_50[0x28];
    u32 ambient_color;
    u32 pad_7C;
    CoreLightInput lights[8];
} CoreLightNode;

/* Sprite / special-attachment scene node layout (kind_flags & 0xC0) */
typedef struct CoreSpecialNode {
    s16 kind_flags;
    u16 flags;
    u32 attr_flags;
    void *owner_target;
    void *owner_link;
    void *next_sibling;
    void *first_child;
    u8 pad_18[0x10];
    u16 light_count;
    u8 pad_2A[0x0E];
    void *light_ptr;
    s32 main_dl;
    s32 seg_index;
    void *mtx_buffers[3];
} CoreSpecialNode;

#endif /* CORE_MATH_AND_LISTS_CORE_H */
