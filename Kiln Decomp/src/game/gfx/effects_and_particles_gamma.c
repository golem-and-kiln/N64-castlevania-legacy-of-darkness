/* Particle and visual-effect lookup table helpers, slot registry, and status formatting. */

#include "game_api.h"
#include "gfx/effects_and_particles_gamma.h"

void GfxVfx_Step_0071(void) {
    GfxVfx_Step_0070(0);
}

void *GfxVfx_Step_0072(s32 flags) {
    void *raw = LookupTable_FindByKey(0);
    GfxVfxLookupEntry *entry = raw;

    if (entry != NULL) {
        entry->flags &= ~(u32)flags;
    }
    return entry;
}

s32 GfxVfx_Step_0073(void) {
    void *raw = LookupTable_FindByKey(0);
    GfxVfxLookupEntry *entry = raw;

    if (entry == NULL) {
        return 0;
    }
    return entry->param;
}

s32 GfxVfx_Step_0074(void) {
    void *raw = LookupTable_FindByKey(0);
    GfxVfxLookupEntry *entry = raw;
    s32 prev_flags;

    if (entry == NULL) {
        return 0;
    }
    prev_flags = (s32)entry->flags;
    entry->flags = (u32)(prev_flags & ~0x200);
    return prev_flags;
}

void *GfxVfx_Step_0075(void) {
    void *raw = LookupTable_FindByKey(0);
    GfxVfxLookupEntry *entry = raw;

    if (entry == NULL) {
        return NULL;
    }
    entry->sub_flags = 0;
    return entry;
}

void GfxVfx_Step_0076(void) {
    GfxVfx_Step_0078(0U, 0);
}

void GfxVfx_Step_0077(void) {
    GfxVfx_Step_0078(0U, 1);
}

void *GfxVfx_Step_0078(u32 part_index, s32 clear) {
    void *raw;
    GfxVfxLookupEntry *entry;
    u32 bit_mask;

    if (part_index >= 0x21U) {
        return NULL;
    }

    raw = LookupTable_FindByKey(0);
    entry = raw;
    if (entry != NULL) {
        bit_mask = 1U << ((part_index + 0x1FU) & 0x1FU);
        if (clear == 0) {
            entry->sub_flags |= bit_mask;
        } else {
            entry->sub_flags &= ~bit_mask;
        }
    }
    return entry;
}

void GfxVfx_Step_0079(void) {
    GfxVfx_Step_0081(NULL, 0, 0);
}

void GfxVfx_Step_0080(void) {
    GfxVfx_Step_0081(NULL, 0, 1);
}

void *GfxVfx_Step_0081(void *node, s32 target_part, s32 clear) {
    GfxVfxNodeWrapper *wrapper = node;
    GfxVfxTargetLink *target_link;
    void *raw_entry;
    GfxVfxLookupEntry *entry;
    GfxVfxPartLink *cur;
    u32 bit_mask;
    const char *zero_addr = NULL;

    if ((target_part == 0) || (wrapper == NULL)) {
        return NULL;
    }

    target_link = wrapper->target_link;
    if (target_link == NULL) {
        return NULL;
    }

    bit_mask = 1U;
    raw_entry = LookupTable_FindByKey(0);
    entry = raw_entry;
    if (entry == NULL) {
        return NULL;
    }

    cur = target_link->sub_table->head_part;
    if (cur != NULL) {
        const void *cur_raw = cur;
        const char *cur_bytes = cur_raw;
        s32 cur_addr = (s32)(cur_bytes - zero_addr);

        if (cur_addr != target_part) {
            cur = cur->next_part;
            while (cur != NULL) {
                const void *next_raw;
                const char *next_bytes;
                u32 next_addr;

                bit_mask <<= 1;
                next_raw = cur;
                next_bytes = next_raw;
                next_addr = (u32)(next_bytes - zero_addr);
                if ((next_addr >> 28) != 8U) {
                    cur = NULL;
                    break;
                }
                if ((s32)next_addr == target_part) {
                    break;
                }
                cur = cur->next_part;
            }
        }
    }

    if (cur != NULL) {
        if (clear == 0) {
            entry->sub_flags |= bit_mask;
        } else {
            entry->sub_flags &= ~bit_mask;
        }
    }
    return entry;
}

void GfxVfx_Step_0082(void) {
    GfxVfx_Leaf_0083(0x100);
}

s32 GfxVfx_Leaf_0083(s32 flag_mask) {
    void *raw_bank = &gLookupRecordCount;
    GfxVfxLookupBank *bank = raw_bank;
    s32 total = bank->count;
    s32 matched = 0;
    s32 i;

    for (i = 0; i < total; i++) {
        if ((bank->entries[i].owner_id != 0) &&
            ((bank->entries[i].flags & (u32)flag_mask) != 0U)) {
            matched++;
        }
    }
    return matched;
}

s32 GfxVfx_Leaf_0084(s32 param, f32 value, s32 key) {
    void *raw = GfxVfx_Step_0070(key);
    GfxVfxLookupEntry *entry = raw;

    if (entry == NULL) {
        return -1;
    }
    entry->param = param;
    entry->value_a = value;
    return 0;
}

s32 GfxVfx_Leaf_0085(s32 slot) {
    void *raw = GfxVfx_Step_0070(0x80000);
    GfxVfxLookupEntry *entry = raw;
    u8 resolved_slot;

    if (entry == NULL) {
        return -1;
    }

    if (slot < 0xFF) {
        resolved_slot = (u8)slot;
    } else {
        resolved_slot = entry->default_slot;
        if (resolved_slot == 0U) {
            entry->default_slot = 8U;
            resolved_slot = 8U;
        }
    }
    entry->active_slot = resolved_slot;
    return 0;
}

s32 GfxVfx_Leaf_0086(f32 value, s32 key) {
    void *raw = GfxVfx_Step_0070(key);
    GfxVfxLookupEntry *entry = raw;

    if (entry == NULL) {
        return -1;
    }
    entry->value_b = value;
    return 0;
}

void GfxVfx_Step_0087(void *target) {
    void *raw_bank = &gLookupRecordCount;
    GfxVfxLookupBank *bank = raw_bank;
    s32 count = bank->count;
    s32 target_id = 0;
    s32 i;

    memcpy(&target_id, &target, sizeof(target_id));
    for (i = 0; i < count; i++) {
        if (target_id == bank->entries[i].owner_id) {
            GfxVfx_Leaf_0089(target);
            count = bank->count;
            if ((i + 1) != count) {
                bank->entries[i] = bank->entries[count - 1];
            }
            GfxVfx_Step_0095();
            bank->count = count - 1;
            return;
        }
    }
}

s32 GfxVfx_Step_0088(void *slot_index, void *owner) {
    void *raw_bank = &gLookupRecordCount;
    GfxVfxLookupBank *bank = raw_bank;
    const char *idx_bytes = slot_index;
    const char *zero_addr = NULL;
    s32 index = (s32)(idx_bytes - zero_addr);

    GfxVfx_Leaf_0089(owner);
    while ((bank->slots[index] != NULL) && (index != 0x17)) {
        index++;
    }
    bank->slots[index] = owner;
    return index & 3;
}

void GfxVfx_Leaf_0089(void *owner) {
    void *raw_bank = &gLookupRecordCount;
    GfxVfxLookupBank *bank = raw_bank;
    s32 i;

    for (i = 0; i < 24; i++) {
        if (bank->slots[i] == owner) {
            bank->slots[i] = NULL;
            return;
        }
    }
}

s32 GfxVfx_Leaf_0090(s32 owner_val) {
    void *raw_bank = &gLookupRecordCount;
    GfxVfxLookupBank *bank = raw_bank;
    const char *zero_addr = NULL;
    s32 i;

    for (i = 0; i < 24; i++) {
        const char *slot_bytes = bank->slots[i];
        s32 slot_val = (s32)(slot_bytes - zero_addr);

        if (owner_val == slot_val) {
            break;
        }
    }
    return i & 3;
}

void GfxVfx_Leaf_0091(void) {
}

void GfxVfx_Leaf_0092(s32 flags, void *out_buf) {
    u32 mask = (u32)flags & 0xFFFFU;
    void *raw_src = &gStaticData_0261;
    const u8 *src = raw_src;
    u8 *out = out_buf;
    s32 i;

    for (i = 0; i < 5; i++) {
        out[i] = ((mask & (1U << i)) != 0U) ? src[i] : ' ';
    }
    out[5] = '\0';
}

void GfxVfx_Leaf_0093(void) {
}

void GfxVfx_Leaf_0094(s32 unused) {
    (void)unused;
}

void GfxVfx_Step_0095(void) {
    CoreObj_Leaf_0010(NULL, 0x1CU);
}

s32 GfxVfx_Leaf_0096(void) {
    void *raw_bank = &gLookupRecordCount;
    GfxVfxLookupBank *bank = raw_bank;
    s32 total = bank->count;
    s32 active = 0;
    s32 i;

    for (i = 0; i < total; i++) {
        if ((bank->entries[i].flags & 3U) != 0U) {
            active++;
        }
    }
    return active;
}
