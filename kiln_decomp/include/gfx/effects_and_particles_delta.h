#ifndef GFX_EFFECTS_AND_PARTICLES_DELTA_H
#define GFX_EFFECTS_AND_PARTICLES_DELTA_H

#include "common.h"
#include "types/cvl_math.h"

typedef enum VfxSlotKind {
    VFX_SLOT_KIND_1 = 1,
    VFX_SLOT_KIND_2 = 2,
    VFX_SLOT_KIND_3 = 3
} VfxSlotKind;

typedef enum VfxSnapshotCount {
    VFX_SNAPSHOT_EMPTY = 0,
    VFX_SNAPSHOT_ONE = 1,
    VFX_SNAPSHOT_TWO = 2,
    VFX_SNAPSHOT_THREE = 3
} VfxSnapshotCount;

/* Target figure model transform block associated with tracked effect actors */
typedef struct VfxTargetModel {
    u8 header_data[0x50];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
} VfxTargetModel;

/* Cached player/target transform block at gWorkMem_0190 */
typedef struct VfxTargetTransform {
    Vec3f pos;
    Vec3s rot;
    s16 pad_12;
} VfxTargetTransform;

/* Tracked target actor descriptor referencing model transform and status flags */
typedef struct VfxTargetActor {
    u8 header_data[9];
    u8 category;
    u8 pad_0A;
    u8 subtype;
    u8 body_data[0x18];
    VfxTargetModel *model;
    u8 tail_data[0x0C];
    u32 *status_flags;
} VfxTargetActor;

/* Lookup table entry pairing flags with a target actor */
typedef struct EffectsAndParticlesVfxLookupEntry {
    u32 flags;
    u32 reserved_words[5];
    VfxTargetActor *actor;
} EffectsAndParticlesVfxLookupEntry;

/* Active target tracking slot (0x40 bytes on N64) */
typedef struct VfxTrackSlot {
    VfxTargetActor *actor;
    s32 slot_type;
    Vec3f pos;
    Vec3s rot;
    u16 pad_1A;
    Vec3f offset_pos;
    u8 reserved_28[0x14];
    void *handle;
} VfxTrackSlot;

/* Snapshot of active tracked slots with distances and angles (gWorkMem_0193) */
typedef struct VfxSnapshot {
    s32 count;
    VfxTrackSlot *slots[6];
    f32 distances[6];
    s16 angles[6];
} VfxSnapshot;

#endif /* GFX_EFFECTS_AND_PARTICLES_DELTA_H */
