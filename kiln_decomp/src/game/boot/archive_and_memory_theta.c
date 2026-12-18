/* Archive slot table iteration, flag/vector configuration, and active archive ID tracking. */

#include "game_api.h"
#include "boot/archive_and_memory_theta.h"

static ArchiveSlotEntry *archive_slot_from_addr(u32 addr) {
    ArchiveSlotEntry *slot = NULL;
    u32 copy_size = sizeof(slot) < sizeof(addr) ? sizeof(slot) : sizeof(addr);

    if (addr != 0U) {
        memcpy(&slot, &addr, copy_size);
    }
    return slot;
}

static u16 archive_read_u16_global(void *global_ptr) {
    u16 *slot = global_ptr;

    return *slot;
}

static void archive_write_u16_global(void *global_ptr, u16 value) {
    u16 *slot = global_ptr;

    *slot = value;
}

void Archive_Step_0205(void) {
    ArchiveSlotEntry *entry = Archive_Leaf_0203();
    ArchiveSlotEntry *end = archive_slot_from_addr(Archive_Leaf_0204());

    while (entry != end) {
        Archive_Leaf_0186(entry, 0);
        entry++;
    }
}

s32 Archive_Step_0206(void *out_handle) {
    ArchiveSlotEntry *entry = Archive_Leaf_0203();
    ArchiveSlotEntry *end = archive_slot_from_addr(Archive_Leaf_0204());
    void **handle_out = out_handle;

    while (entry != end) {
        if (StatusRecord_IsActiveBitSet(entry) == 0) {
            Archive_Leaf_0185(entry);
            Archive_Leaf_0186(entry, 1);
            *handle_out = Archive_Leaf_0202(entry);
            return 1;
        }
        entry++;
    }

    Archive_Leaf_0199(out_handle);
    return 0;
}

void Archive_Leaf_0207(void) {
}

s32 Archive_Step_0208(void *target) {
    ArchiveSlotEntry *target_entry = target;
    ArchiveSlotEntry *entry = Archive_Leaf_0203();
    ArchiveSlotEntry *end = archive_slot_from_addr(Archive_Leaf_0204());

    while (entry != end) {
        if ((StatusRecord_IsActiveBitSet(entry) != 0) &&
            ((entry->flags & ARCHIVE_SLOT_FLAG_DISABLED) == 0U) &&
            (entry != target_entry) &&
            (entry->active_data != 0U) &&
            (target_entry->id == entry->id)) {
            return 1;
        }
        entry++;
    }

    return 0;
}

s32 Archive_Step_0209(u16 id, void *vec) {
    s32 handle = 0;

    if (Archive_Step_0206(&handle) != 0) {
        ArchiveSlotEntry *entry = archive_slot_from_addr(Archive_Leaf_0201((u32)handle));

        if (entry != NULL) {
            entry->kind = 0U;
            entry->id = id;
            Archive_Leaf_0097(&entry->primary_vec, vec);
            Archive_Leaf_0097(&entry->secondary_vec, vec);
        }
    }

    return handle;
}

s32 Archive_Step_0210(u16 id, void *primary_vec, void *secondary_vec) {
    s32 handle = 0;

    if (Archive_Step_0206(&handle) != 0) {
        ArchiveSlotEntry *entry = archive_slot_from_addr(Archive_Leaf_0201((u32)handle));

        if (entry != NULL) {
            entry->kind = 1U;
            entry->id = id;
            Archive_Leaf_0097(&entry->primary_vec, primary_vec);
            Archive_Leaf_0097(&entry->secondary_vec, secondary_vec);
        }
    }

    return handle;
}

s32 Archive_Step_0211(s32 handle) {
    ArchiveSlotEntry *entry = archive_slot_from_addr(Archive_Leaf_0201((u32)handle));

    if (entry != NULL) {
        Archive_Leaf_0197(entry);
        return 1;
    }

    return 0;
}

s32 Archive_Step_0212(s32 handle, s32 clear_flag) {
    ArchiveSlotEntry *entry = archive_slot_from_addr(Archive_Leaf_0201((u32)handle));

    if (entry != NULL) {
        if (clear_flag != 0) {
            entry->flags &= ~ARCHIVE_SLOT_FLAG_BIT80;
        } else {
            entry->flags |= ARCHIVE_SLOT_FLAG_BIT80;
        }
        return 1;
    }

    return 0;
}

s32 Archive_Step_0213(s32 handle, s32 set_flag) {
    ArchiveSlotEntry *entry = archive_slot_from_addr(Archive_Leaf_0201((u32)handle));

    if (entry != NULL) {
        if (set_flag != 0) {
            entry->flags |= ARCHIVE_SLOT_FLAG_BIT04;
        } else {
            entry->flags &= ~ARCHIVE_SLOT_FLAG_BIT04;
        }
        return 1;
    }

    return 0;
}

s32 Archive_Math_0214(s32 handle, f32 range_a0, f32 range_a1) {
    ArchiveSlotEntry *entry = archive_slot_from_addr(Archive_Leaf_0201((u32)handle));

    if (entry != NULL) {
        entry->flags |= ARCHIVE_SLOT_FLAG_RANGE_A;
        entry->range_a0 = range_a0;
        entry->range_a1 = range_a1;
        return 1;
    }

    return 0;
}

s32 Archive_Math_0215(s32 handle, f32 range_b0, f32 range_b1) {
    ArchiveSlotEntry *entry = archive_slot_from_addr(Archive_Leaf_0201((u32)handle));

    if (entry != NULL) {
        entry->flags |= ARCHIVE_SLOT_FLAG_RANGE_B;
        entry->range_b0 = range_b0;
        entry->range_b1 = range_b1;
        return 1;
    }

    return 0;
}

s32 Archive_Step_0216(s32 handle) {
    ArchiveSlotEntry *entry = archive_slot_from_addr(Archive_Leaf_0201((u32)handle));

    if (entry != NULL) {
        entry->flags &= ~ARCHIVE_SLOT_FLAG_RANGE_A;
        return 1;
    }

    return 0;
}

s32 Archive_Step_0217(s32 handle) {
    ArchiveSlotEntry *entry = archive_slot_from_addr(Archive_Leaf_0201((u32)handle));

    if (entry != NULL) {
        entry->flags &= ~ARCHIVE_SLOT_FLAG_RANGE_B;
        return 1;
    }

    return 0;
}

s32 Archive_Step_0218(s32 handle, void *vec) {
    ArchiveSlotEntry *entry = archive_slot_from_addr(Archive_Leaf_0201((u32)handle));

    if ((entry != NULL) && (entry->kind == 0U)) {
        Archive_Leaf_0097(&entry->secondary_vec, &entry->primary_vec);
        Archive_Leaf_0097(&entry->primary_vec, vec);
        return 1;
    }

    return 0;
}

s32 Archive_Step_0219(s32 handle) {
    ArchiveSlotEntry *entry = archive_slot_from_addr(Archive_Leaf_0201((u32)handle));

    if ((entry != NULL) && (entry->active_data != 0U)) {
        return 1;
    }

    return 0;
}

s32 Archive_Step_0220(s32 handle) {
    return Archive_Step_0200(handle);
}

s32 Archive_Step_0221(s32 handle, s32 value) {
    ArchiveSlotEntry *entry = archive_slot_from_addr(Archive_Leaf_0201((u32)handle));

    if (entry != NULL) {
        Archive_Leaf_0191(entry, value);
    }

    return 0;
}

s32 Archive_Step_0222(s32 handle) {
    ArchiveSlotEntry *entry = archive_slot_from_addr(Archive_Leaf_0201((u32)handle));

    if (entry != NULL) {
        return (entry->flags & ARCHIVE_SLOT_FLAG_BIT40) != 0U;
    }

    return 0;
}

void Archive_Leaf_0223(void) {
}

void Archive_Step_0224(s32 value) {
    ArchiveSlotEntry *entry = Archive_Leaf_0203();
    ArchiveSlotEntry *end = archive_slot_from_addr(Archive_Leaf_0204());

    while (entry != end) {
        if (StatusRecord_IsActiveBitSet(entry) != 0) {
            Archive_Leaf_0191(entry, value);
        }
        entry++;
    }
}

s32 Archive_Step_0225(u16 target_id) {
    if (Archive_Step_0230(target_id) == 0) {
        archive_write_u16_global(&gStaticData_0037, target_id);
    }

    return 1;
}

s32 Archive_Step_0226(void) {
    if (Archive_Step_0237() != 0) {
        archive_write_u16_global(&gStaticData_0037, 0U);
        return 1;
    }

    return 0;
}

s32 Archive_Step_0227(void) {
    if (Boot_Leaf_0001() != 0) {
        archive_write_u16_global(&gStaticData_0037, 0U);
    }

    return 1;
}

s32 Archive_Step_0228(u16 target_id) {
    if (Archive_Step_0230(target_id) != 0) {
        return 1;
    }
    if (Archive_Step_0227() == 0) {
        return 0;
    }
    if (Archive_Step_0225(target_id) == 0) {
        return 0;
    }

    return 1;
}

s32 Archive_Leaf_0229(void) {
    return archive_read_u16_global(&gStaticData_0035) != 0U;
}

s32 Archive_Step_0230(u16 target_id) {
    u16 cur_id = archive_read_u16_global(&gStaticData_0035);
    s32 is_alias = (cur_id == ARCHIVE_ID_ALIAS_SOURCE) && (target_id == ARCHIVE_ID_ALIAS_TARGET);

    if (((target_id == cur_id) || (is_alias != 0)) && (Archive_Step_0136(cur_id) != 0)) {
        return 1;
    }

    return 0;
}
