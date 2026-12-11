#ifndef GFX_EFFECTS_AND_PARTICLES_GAMMA_H
#define GFX_EFFECTS_AND_PARTICLES_GAMMA_H

#include "common.h"

/* Lookup table entry for active particle/effect tracking (0x1C bytes) */
typedef struct GfxVfxLookupEntry {
    u32 flags;
    u32 sub_flags;
    u16 reserved_08;
    u8 active_slot;
    u8 default_slot;
    s32 param;
    f32 value_a;
    f32 value_b;
    s32 owner_id;
} GfxVfxLookupEntry;

STATIC_ASSERT(sizeof(GfxVfxLookupEntry) == 0x1C, "GfxVfxLookupEntry size");

/* Shared lookup count, entry array, and trailing owner slot array */
typedef struct GfxVfxLookupBank {
    s32 count;
    GfxVfxLookupEntry entries[24];
    void *slots[24];
} GfxVfxLookupBank;

/* Hierarchical part link node traversed by GfxVfx_Step_0081 */
typedef struct GfxVfxPartLink {
    u8 pad_00[0x34];
    struct GfxVfxPartLink *next_part;
} GfxVfxPartLink;

/* Sub-table holding head of part link chain at offset 0x64 */
typedef struct GfxVfxSubTable {
    u8 pad_00[0x64];
    GfxVfxPartLink *head_part;
} GfxVfxSubTable;

/* Target link holding sub-table pointer at offset 0x04 */
typedef struct GfxVfxTargetLink {
    u32 pad_00;
    GfxVfxSubTable *sub_table;
} GfxVfxTargetLink;

/* Wrapper node holding target link pointer at offset 0x34 */
typedef struct GfxVfxNodeWrapper {
    u8 pad_00[0x34];
    GfxVfxTargetLink *target_link;
} GfxVfxNodeWrapper;

#endif /* GFX_EFFECTS_AND_PARTICLES_GAMMA_H */
