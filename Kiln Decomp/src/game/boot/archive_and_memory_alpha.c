/*
 * Archive asset loader, TLB/cache segment mapper, and PI DMA ring-buffer streamer.
 */

#include <string.h>
#include "game_api.h"
#include "boot/archive_and_memory_alpha.h"
#include "types/cvl_constants.h"

#define ARCHIVE_SLOT_COUNT          16
#define ARCHIVE_SLOT_FLAG_MASK      0x7FC00000U
#define ARCHIVE_SLOT_DATA_MASK      (CVL_FLAG_HIGH_BIT32 | 0x003FFFFFU)
#define ARCHIVE_SLOT_ARCHIVED_FLAG  0x40000000U
#define ARCHIVE_ITEM_INDEX_MASK     0x07FF
#define ARCHIVE_ITEM_QUEUED_FLAG    0x2000U
#define ARCHIVE_FILE_ID_MASK        0x0FFFFFFFU
#define ARCHIVE_LIST_END_FLAG       0x40000000U
#define ARCHIVE_DIRECT_PTR_MASK     (CVL_FLAG_HIGH_BIT32 | 0x0FFFFFFFU)
#define ARCHIVE_SEG_VADDR_MASK      0x0F000000U
#define ARCHIVE_TLB_PAGE_STEP       0x2000U
#define ARCHIVE_DMA_CHUNK_SIZE      0x800
#define ARCHIVE_QUEUE_CAPACITY      16U
#define ARCHIVE_BITSET_BYTES        0x200
#define ARCHIVE_ASSET_ENTRY_COUNT   0x2B0

static void *archive_decode_addr(u32 addr_word) {
    void *ptr = NULL;
    size_t wide = (size_t)addr_word;

    memcpy(&ptr, &wide, sizeof(ptr));
    return ptr;
}

static ArchiveStateHandler archive_decode_fn(u32 fn_word) {
    ArchiveStateHandler fn = NULL;
    size_t wide = (size_t)fn_word;

    memcpy(&fn, &wide, sizeof(fn));
    return fn;
}

void Archive_Step_0027(s32 owner_addr) {
    ArchiveSlotArrayNode *owner = archive_decode_addr((u32)owner_addr);
    void *raw_table = &gStaticData_0017;
    s32 *entry_table = raw_table;
    s32 i;

    for (i = 0; i < ARCHIVE_SLOT_COUNT; i++) {
        u32 raw_slot = owner->slots[i];
        u32 upper_flags = raw_slot & ARCHIVE_SLOT_FLAG_MASK;
        u32 masked;
        s32 resolved;

        if (raw_slot == 0) {
            break;
        }

        masked = raw_slot & ARCHIVE_SLOT_DATA_MASK;
        owner->slots[i] = masked;
        resolved = (s32)masked;

        if (resolved > 0) {
            s16 table_idx = (s16)(masked & ARCHIVE_ITEM_INDEX_MASK);

            if (entry_table[table_idx - 1] != 0) {
                upper_flags |= ARCHIVE_SLOT_ARCHIVED_FLAG;
            } else {
                void *child = ObjectNode_CreateChild(owner, resolved);
                resolved = (s32)(((size_t)child) & 0x7FFFFFFFU);
                owner->slots[i] = (u32)resolved;
            }
        }

        owner->slots[i] = ((u32)resolved) | upper_flags;
    }
}

void Archive_Step_0028(s32 owner_addr) {
    ArchiveSlotArrayNode *owner = archive_decode_addr((u32)owner_addr);
    s32 i;

    for (i = 0; i < ARCHIVE_SLOT_COUNT; i++) {
        u32 raw_slot = owner->slots[i];
        u32 upper_flags = raw_slot & ARCHIVE_SLOT_FLAG_MASK;
        u32 masked;

        if (raw_slot == 0) {
            break;
        }

        masked = raw_slot & ARCHIVE_SLOT_DATA_MASK;
        owner->slots[i] = masked;

        if ((upper_flags & ARCHIVE_SLOT_ARCHIVED_FLAG) != 0) {
            void *child = ObjectNode_CreateChild(owner, (s32)masked);
            owner->slots[i] = (u32)(((size_t)child) & 0x7FFFFFFFU);
        }

        owner->slots[i] |= upper_flags;
    }
}

void Archive_Step_0029(s32 owner_addr) {
    ArchiveSlotArrayNode *owner = archive_decode_addr((u32)owner_addr);
    s32 i;

    for (i = 0; i < ARCHIVE_SLOT_COUNT; i++) {
        s32 raw_slot = (s32)owner->slots[i];
        u32 masked;

        if (raw_slot == 0) {
            break;
        }

        masked = ((u32)raw_slot) & ARCHIVE_SLOT_DATA_MASK;
        if (raw_slot < 0) {
            void (*slot_fn)(void) = NULL;
            size_t wide = (size_t)masked;

            memcpy(&slot_fn, &wide, sizeof(slot_fn));
            slot_fn();
        } else {
            CoreObj_Step_0071(archive_decode_addr(masked | CVL_KSEG0_START));
        }
    }
}

void Archive_Step_0030(s32 owner_addr, s32 mask) {
    ArchiveSlotArrayNode *owner = archive_decode_addr((u32)owner_addr);
    s32 i;

    for (i = 0; i < ARCHIVE_SLOT_COUNT; i++) {
        s32 raw_slot = (s32)owner->slots[i];

        if (raw_slot == 0) {
            break;
        }

        if ((raw_slot & mask) != 0) {
            if (raw_slot < 0) {
                void (*slot_fn)(void) = NULL;
                size_t wide = (size_t)(((u32)raw_slot) & ARCHIVE_SLOT_DATA_MASK);

                memcpy(&slot_fn, &wide, sizeof(slot_fn));
                slot_fn();
            } else if (((mask & (s32)CVL_FLAG_HIGH_BIT32) == 0) ||
                       ((raw_slot & (s32)ARCHIVE_SLOT_ARCHIVED_FLAG) == 0)) {
                u32 target = (((u32)raw_slot) & ARCHIVE_SLOT_DATA_MASK) | CVL_KSEG0_START;
                CoreObj_Step_0071(archive_decode_addr(target));
            }
        }
    }
}

s32 Archive_Step_0031(void *unused_ctx, void *item_ptr, void *status_ptr) {
    ArchiveItemDesc *item = item_ptr;
    s32 *status_out = status_ptr;
    void *raw_table = &gStaticData_0016;
    void **entry_table = raw_table;
    s16 index = (s16)(item->id & ARCHIVE_ITEM_INDEX_MASK);

    (void)unused_ctx;
    Archive_Step_0046(archive_decode_addr(gPiDmaQueue), entry_table[index], 0, status_ptr);
    return *status_out;
}

s32 Archive_Step_0032(void *owner_ptr, void *item_ptr) {
    ArchiveListOwnerNode *owner = owner_ptr;
    ArchiveItemDesc *item = item_ptr;
    void *raw_table = &gStaticData_0016;
    s32 *entry_table = raw_table;
    s32 item_id = item->id & ARCHIVE_ITEM_INDEX_MASK;
    ArchiveLinkNode *outer;
    ArchiveLinkNode *inner;
    s32 load_result;
    s32 archive_id;

    if (entry_table[item_id] == 0) {
        return 0;
    }

    item->flags |= ARCHIVE_ITEM_QUEUED_FLAG;
    outer = owner->entries;
    while (outer != NULL) {
        ArchiveLinkNode *inner_head = outer->value;
        if (item_id == (s32)(size_t)inner_head->value) {
            break;
        }
        outer = outer->next;
    }

    if (outer != NULL) {
        CoreObj_Step_0027(&outer->value, item_ptr);
        return 0;
    }

    inner = CoreObj_Leaf_0025(item_ptr);
    CoreObj_Step_0026(&inner, archive_decode_addr(1U));
    gWorkMem_0038 = 0;
    load_result = Archive_Step_0031(owner_ptr, item_ptr, &inner->value);

    if (load_result == -1) {
        inner->value = NULL;
        inner->next->value = NULL;
        return -1;
    }

    if (load_result != 0) {
        inner->value = archive_decode_addr(CVL_FLAG_HIGH_BIT32);
    } else {
        inner->value = archive_decode_addr(1U);
    }

    archive_id = gWorkMem_0038;
    if (archive_id == 0) {
        gWorkMem_0038 = -1;
        archive_id = -1;
    }

    CoreObj_Step_0026(&inner, archive_decode_addr((u32)archive_id));
    CoreObj_Step_0026(&inner, archive_decode_addr((u32)item_id));
    CoreObj_Step_0026(&owner->entries, inner);
    return 0;
}

void Archive_Step_0033(void *item_ptr) {
    ArchiveItemDesc *item = item_ptr;
    void *raw_entries = &gStaticData_0016;
    u32 **entry_table = raw_entries;
    void *raw_ram_addrs = &gWorkMem_0426;
    u32 *ram_addrs = raw_ram_addrs;
    void *raw_rom_ranges = &gStaticData_0050;
    CvlOverlayRomRange *rom_ranges = raw_rom_ranges;
    void *raw_vaddr_flags = &gStaticData_0008;
    u32 *vaddr_flags = raw_vaddr_flags;
    void *raw_paddr_list = &gWorkMem_0035;
    u32 *paddr_list = raw_paddr_list;
    void *raw_vaddr_list = &gWorkMem_0036;
    u32 *vaddr_list = raw_vaddr_list;
    void *raw_size_list = &gWorkMem_0037;
    u32 *size_list = raw_size_list;
    s32 slot_idx = gWorkMem_0034;
    s32 item_id = item->id & ARCHIVE_ITEM_INDEX_MASK;
    s32 file_id = (s32)(entry_table[item_id][0] & ARCHIVE_FILE_ID_MASK);
    u32 paddr = ram_addrs[file_id] & 0x7FFFFFFFU;
    u32 size;
    u32 vaddr;
    u32 seg_id;
    s32 tlb_idx = 0;
    u32 offset;

    paddr_list[slot_idx] = paddr;
    size = rom_ranges[file_id - 1].rom_end - (rom_ranges[file_id - 1].rom_start & 0x7FFFFFFFU);
    size_list[slot_idx] = size;
    vaddr = vaddr_flags[item_id] & ARCHIVE_SEG_VADDR_MASK;
    vaddr_list[slot_idx] = vaddr;
    seg_id = vaddr >> 24;

    if (seg_id == 0x0CU) {
        tlb_idx = 0x10;
    } else {
        switch (seg_id) {
        case 0x0DU:
            tlb_idx = 8;
            break;
        case 0x0EU:
            tlb_idx = 0x1B;
            break;
        case 0x0FU:
            tlb_idx = 0;
            break;
        default:
            break;
        }
    }

    for (offset = 0; offset < size; offset += ARCHIVE_TLB_PAGE_STEP) {
        /* SDK TLB mapping helper is declared as single-arg __osSetFpcCsr in shared headers */
        __osSetFpcCsr((u32)tlb_idx);
        tlb_idx++;
        vaddr += ARCHIVE_TLB_PAGE_STEP;
        paddr += ARCHIVE_TLB_PAGE_STEP;
    }

    gWorkMem_0034 = slot_idx + 1;
}

void Archive_Step_0034(s32 unused_arg) {
    void *raw_vaddr_list = &gWorkMem_0036;
    u32 *vaddr_list = raw_vaddr_list;
    void *raw_size_list = &gWorkMem_0037;
    s32 *size_list = raw_size_list;
    s32 slot_idx = gWorkMem_0034 - 1;
    u32 vaddr;
    s32 seg_id;
    s32 base_tlb;
    s32 tlb_count;
    s32 i;

    (void)unused_arg;
    gWorkMem_0034 = slot_idx;
    vaddr = vaddr_list[slot_idx];
    seg_id = ((s32)vaddr) >> 24;

    if ((seg_id == 0x0C) || (seg_id == 0x0D)) {
        return;
    }

    if (seg_id == 0x0E) {
        base_tlb = 0x1B;
    } else if (seg_id == 0x0F) {
        base_tlb = 0;
    } else {
        return;
    }

    osInvalICache(archive_decode_addr(vaddr), size_list[slot_idx]);
    osInvalDCache(archive_decode_addr(vaddr_list[gWorkMem_0034]), size_list[gWorkMem_0034]);
    osWritebackDCache(archive_decode_addr(vaddr_list[gWorkMem_0034]), size_list[gWorkMem_0034]);

    tlb_count = ((size_list[gWorkMem_0034] + 0x1FFF) / 8192) + base_tlb;
    for (i = 0; i < tlb_count; i++) {
        __osSetSR(i);
    }
}

s32 Archive_Step_0035(s32 bit_index) {
    s32 prev = CoreObj_Leaf_0106(&gWorkMem_0419, bit_index);

    Bitset_SetBit(&gWorkMem_0419, bit_index);
    return prev;
}

s32 Archive_Step_0036(s32 bit_index) {
    s32 prev = CoreObj_Leaf_0106(&gWorkMem_0419, bit_index);

    Bitset_ClearBit(&gWorkMem_0419, bit_index);
    return prev;
}

void Archive_Step_0037(void *owner_ptr) {
    ArchiveListOwnerNode *owner = owner_ptr;
    ArchiveLinkNode *outer;
    u8 active_bitset[ARCHIVE_BITSET_BYTES];
    void *raw_entries = &gStaticData_0018;
    ArchiveChunkSpec **entry_cursor = raw_entries;
    void *raw_ref_counts = &gWorkMem_0385;
    u16 *ref_counts = raw_ref_counts;
    void *raw_game_state = &gGameState;
    ArchiveFileCacheView *file_cache = raw_game_state;
    s32 asset_idx;
    s32 file_idx;

    gObjectTreeRoot = (u32)(size_t)owner_ptr;
    gWorkMem_0034 = 0;
    outer = owner->entries;

    while (outer != NULL) {
        ArchiveLinkNode *inner = outer->value;
        s32 archive_id = (s32)(size_t)inner->next->value;

        if ((archive_id < 0) ||
            (CoreObj_Leaf_0106(&gWorkMem_0420, archive_id) == 0)) {
            ArchiveLinkNode *item_node;

            CoreObj_Leaf_0031(&owner->entries, (s32)(size_t)inner);
            inner->value = NULL;
            inner->next->value = NULL;
            inner->next->next->value = NULL;
            item_node = inner->next->next->next;

            while (item_node != NULL) {
                ArchiveItemDesc *item = item_node->value;
                item->flags &= ~ARCHIVE_ITEM_QUEUED_FLAG;
                item_node->value = NULL;
                item_node = item_node->next;
            }
        }
        outer = outer->next;
    }

    CoreObj_Leaf_0011(&gWorkMem_0419, active_bitset, ARCHIVE_BITSET_BYTES);

    for (asset_idx = 1; asset_idx < ARCHIVE_ASSET_ENTRY_COUNT; asset_idx++) {
        ArchiveChunkSpec *spec = entry_cursor[-1];

        if ((spec != NULL) && (ref_counts[asset_idx] != 0)) {
            while (1) {
                u32 file_spec = spec->file_spec;

                if ((file_spec & CVL_FLAG_HIGH_BIT32) == 0) {
                    s16 bit_id = (s16)(file_spec & ARCHIVE_FILE_ID_MASK);
                    Bitset_SetBit(active_bitset, bit_id);
                }

                if ((spec->file_spec & ARCHIVE_LIST_END_FLAG) != 0) {
                    break;
                }
                spec++;
            }
        }
        entry_cursor++;
    }

    for (file_idx = 0; file_idx < ARCHIVE_BITSET_BYTES; file_idx++) {
        if (CoreObj_Leaf_0106(active_bitset, file_idx) == 0) {
            void *cached_ptr = file_cache->loaded_files[file_idx];

            if (cached_ptr != NULL) {
                CoreObj_Leaf_0022(cached_ptr);
                file_cache->loaded_files[file_idx] = NULL;
            }
        }
    }
}

void Archive_Step_0038(void *item_ptr) {
    ArchiveItemDesc *item = item_ptr;
    s16 id = (s16)(item->id & ARCHIVE_ITEM_INDEX_MASK);
    void *raw_table = &gStaticData_0019;
    s16 *table = raw_table;
    s16 idx = 0;

    do {
        if (id == table[idx]) {
            Archive_Leaf_0039(item_ptr);
            return;
        }
        idx--;
    } while (idx >= 0);
}

void Archive_Leaf_0039(void *item_ptr) {
    ArchiveItemDesc *item = item_ptr;
    s16 id = (s16)(item->id & ARCHIVE_ITEM_INDEX_MASK);
    void *raw_table = &gStaticData_0019;
    s16 *table = raw_table;
    s16 idx = 0;

    do {
        if (id == table[idx]) {
            break;
        }
        idx--;
    } while (idx >= 0);
}

u16 Archive_Leaf_0040(void *loader_ptr) {
    ArchiveLoaderNode *loader = loader_ptr;

    return loader->stream->queue_count;
}

s32 Archive_Leaf_0041(void *loader_ptr, s32 block_size) {
    ArchiveLoaderNode *loader = loader_ptr;
    ArchiveStreamState *stream = loader->stream;
    s32 prev = stream->block_size;

    stream->block_size = block_size;
    return prev;
}

s32 Archive_Leaf_0042(void *loader_ptr, s32 rom_offset, s32 dest_addr, s32 length, void *status_ptr) {
    ArchiveLoaderNode *loader = loader_ptr;
    ArchiveStreamState *stream = loader->stream;
    s32 *status_out = status_ptr;
    u16 count;

    if (status_out != NULL) {
        *status_out = 0;
    }

    count = stream->queue_count;
    if (count < ARCHIVE_QUEUE_CAPACITY) {
        u16 slot_idx = (u16)((count + stream->queue_head) % ARCHIVE_QUEUE_CAPACITY);
        ArchiveDmaRequest *req = &stream->queue[slot_idx];

        stream->queue_count = (u16)(count + 1U);
        req->rom_offset = rom_offset;
        req->dest_addr = dest_addr;
        req->length = length;
        req->file_id = gWorkMem_0039;
        req->status_out = status_out;
        return 0;
    }

    return -1;
}

s32 Archive_Step_0043(void *loader_ptr, s32 file_spec, s32 alloc_or_buf, void *status_ptr) {
    void *raw_game_state = &gGameState;
    ArchiveFileCacheView *file_cache = raw_game_state;
    void *raw_rom_ranges = &gStaticData_0050;
    CvlOverlayRomRange *rom_ranges = raw_rom_ranges;
    void *raw_nisitenma = &kArchiveHeaderMagic;
    ArchiveNisitenmaHeader *nisitenma = raw_nisitenma;
    void *buf_ptr;
    s32 file_id;
    void *cached_ptr;
    s32 aligned_size;
    u32 rom_start_raw;
    s32 rom_start;
    s32 data_len;

    if (file_spec < 0) {
        ArchiveDirectDescriptor *desc = archive_decode_addr(((u32)file_spec) & ARCHIVE_DIRECT_PTR_MASK);

        Archive_Step_0065(loader_ptr, desc->rom_start, desc->dest_addr,
                          desc->rom_end - desc->rom_start, status_ptr);
        return desc->dest_addr;
    }

    file_id = file_spec & (s32)ARCHIVE_FILE_ID_MASK;
    cached_ptr = file_cache->loaded_files[file_id];
    if (cached_ptr != NULL) {
        return (s32)(size_t)cached_ptr;
    }

    aligned_size = ((s32)(rom_ranges[file_id - 1].rom_end -
                          (rom_ranges[file_id - 1].rom_start & 0x7FFFFFFFU)) + 7) & ~7;

    if (alloc_or_buf >= 0) {
        s32 alloc_kind = alloc_or_buf >> 24;
        u32 alloc_param = (u32)(alloc_or_buf & 0x00FFFFFF);

        if (alloc_param >= 9U) {
            buf_ptr = CoreObj_Step_0019(alloc_kind, aligned_size, alloc_param);
        } else {
            buf_ptr = archive_decode_addr(CoreObj_Step_0018(alloc_kind, (u32)aligned_size));
        }
    } else {
        buf_ptr = archive_decode_addr((u32)alloc_or_buf);
    }

    file_cache->loaded_files[file_id] = buf_ptr;
    if (buf_ptr == NULL) {
        return -1;
    }

    osInvalDCache(buf_ptr, aligned_size);

    rom_start_raw = nisitenma->entries[file_id - 1].rom_start;
    rom_start = (s32)(rom_start_raw & 0x7FFFFFFFU);
    data_len = (s32)nisitenma->entries[file_id - 1].rom_end - rom_start;

    if ((rom_start_raw & CVL_FLAG_HIGH_BIT32) != 0) {
        gWorkMem_0039 = file_id;
        Bitset_SetBit(&gWorkMem_0420, file_id);
        Archive_Leaf_0042(loader_ptr, rom_start, (s32)(size_t)buf_ptr, data_len, status_ptr);
    } else {
        void *stream_handle = Archive_Step_0065(loader_ptr, rom_start, (s32)(size_t)buf_ptr,
                                                data_len, status_ptr);

        if (stream_handle != NULL) {
            Archive_Step_0067(stream_handle, file_id);
        }
        gWorkMem_0040 = (u32)(size_t)stream_handle;
    }

    return (s32)(size_t)buf_ptr;
}

void Archive_Step_0044(void) {
    gWorkMem_0040 = 0;
    Archive_Step_0043(NULL, 0, 0, NULL);
}

void Archive_Step_0045(s32 queue_id, s32 slot_id, void *buf_ptr, void *status_ptr) {
    void *raw_ram_addrs = &gWorkMem_0426;
    u32 *ram_addrs = raw_ram_addrs;

    (void)queue_id;
    (void)buf_ptr;
    (void)status_ptr;
    if (slot_id != 0) {
        ram_addrs[slot_id] = 0;
    }
    Archive_Step_0044();
}

s32 Archive_Step_0046(void *loader_ptr, void *specs_ptr, s32 base_addr, void *status_ptr) {
    ArchiveChunkSpec *specs = specs_ptr;
    ArchiveChunkSpec *spec = specs;
    s32 *status_out = status_ptr;
    void *raw_game_state = &gGameState;
    ArchiveFileCacheView *file_cache = raw_game_state;
    void *raw_rom_ranges = &gStaticData_0050;
    CvlOverlayRomRange *rom_ranges = raw_rom_ranges;
    s32 cur_addr = base_addr;
    s32 pending_spec = 0;
    s32 first_result = 0;

    gWorkMem_0040 = 0;
    gWorkMem_0038 = 0;

    while (1) {
        u32 file_spec = spec->file_spec;
        s32 file_id = (s32)(file_spec & ARCHIVE_FILE_ID_MASK);

        if ((file_spec & CVL_FLAG_HIGH_BIT32) != 0) {
            pending_spec = -1;
            gWorkMem_0038 = -1;
        } else {
            void *cached = file_cache->loaded_files[file_id];

            if (cached == NULL) {
                pending_spec = (s32)file_spec;
                gWorkMem_0038 = file_id;
            } else if ((pending_spec <= 0) &&
                       (CoreObj_Leaf_0106(&gWorkMem_0420, file_id) != 0)) {
                gWorkMem_0038 = file_id;
            }
        }

        if ((spec->file_spec & ARCHIVE_LIST_END_FLAG) != 0) {
            break;
        }
        spec++;
    }

    if (gWorkMem_0038 <= 0) {
        if (status_out != NULL) {
            *status_out = (s32)CVL_FLAG_HIGH_BIT32;
        }
        if (pending_spec == 0) {
            return (s32)(size_t)file_cache->loaded_files[specs[0].file_spec & ARCHIVE_FILE_ID_MASK];
        }
    } else if (pending_spec <= 0) {
        if (status_out != NULL) {
            *status_out = 0;
        }
        if (cur_addr != 0) {
            return cur_addr;
        }
        return specs[0].dest_addr;
    }

    spec = specs;
    while (1) {
        s32 target_addr = (cur_addr != 0) ? cur_addr : spec->dest_addr;
        u32 file_spec = spec->file_spec;

        if (((file_spec & CVL_FLAG_HIGH_BIT32) == 0) && (pending_spec == (s32)file_spec)) {
            Archive_Step_0043(loader_ptr, (s32)file_spec, target_addr, status_ptr);
            break;
        }

        {
            s32 res = Archive_Step_0043(loader_ptr, (s32)file_spec, target_addr, NULL);

            if (spec == specs) {
                first_result = res;
            }
        }

        if (cur_addr < 0) {
            s32 file_id = (s32)(spec->file_spec & ARCHIVE_FILE_ID_MASK);
            s32 aligned_size = ((s32)(rom_ranges[file_id - 1].rom_end -
                                      (rom_ranges[file_id - 1].rom_start & 0x7FFFFFFFU)) + 7) & ~7;
            cur_addr += aligned_size;
        }

        if ((spec->file_spec & ARCHIVE_LIST_END_FLAG) != 0) {
            break;
        }
        spec++;
    }

    return first_result;
}

void Archive_Step_0047(void *stream_ptr) {
    ArchiveStreamState *stream = stream_ptr;
    s32 remaining = stream->rom_remaining - ARCHIVE_DMA_CHUNK_SIZE;
    s32 chunk_size;

    stream->chunk_remaining = ARCHIVE_DMA_CHUNK_SIZE;
    stream->rom_remaining = remaining;

    if (remaining < 0) {
        stream->chunk_remaining = ((remaining + 1) & ~1) + ARCHIVE_DMA_CHUNK_SIZE;
        stream->rom_remaining = 0;
    }

    chunk_size = stream->chunk_remaining;
    if (chunk_size > 0) {
        stream->status_flags |= CVL_FLAG_HIGH_BIT32;
        gWorkMem_0060 = 1;
        Engine_DispatchWithGlobalTarget(archive_decode_addr((u32)stream->current_rom_addr), stream,
                                        chunk_size);
        gWorkMem_0060 = 0;
        chunk_size = stream->chunk_remaining;
    }

    stream->current_rom_addr += chunk_size;
}

void Archive_Step_0048(void *stream_ptr) {
    ArchiveStreamState *stream = stream_ptr;
    s32 remaining = stream->chunk_remaining - 1;

    stream->total_bytes_read++;
    stream->chunk_remaining = remaining;
    stream->stream_remaining--;

    if (remaining != 0) {
        stream->read_cursor++;
        return;
    }

    stream->read_cursor = stream->buffer;
    Archive_Step_0047(stream);
}

void Archive_Leaf_0049(void *loader_ptr) {
    ArchiveLoaderNode *loader = loader_ptr;
    void *raw_handlers = &gStaticData_0020;
    u32 *handler_addrs = raw_handlers;
    s16 depth = (s16)(loader->state_depth + 1);
    ArchiveStateSlot *slot = &loader->state_slots[depth];

    loader->state_depth = depth;
    slot->substate++;
    archive_decode_fn(handler_addrs[slot->state])(loader_ptr);
    loader->state_depth--;
}

void Archive_Leaf_0050(void *loader_ptr) {
    ArchiveLoaderNode *loader = loader_ptr;
    void *raw_handlers = &gStaticData_0020;
    u32 *handler_addrs = raw_handlers;
    ArchiveStreamState *stream;
    ArchiveStateSlot *slot;

    CoreObj_Step_0066(loader_ptr, 0, 0x988U, 0);
    stream = loader->stream;
    if (stream == NULL) {
        loader->callback(loader_ptr);
        return;
    }

    gPiDmaQueue = (u32)(size_t)loader_ptr;
    stream->block_size = ARCHIVE_DMA_CHUNK_SIZE;
    stream->queue_head = 0;
    stream->queue_count = 0;
    CoreObj_Leaf_0044(loader->state_slots, &loader->state_depth, 1);
    slot = &loader->state_slots[loader->state_depth];
    slot->substate++;
    archive_decode_fn(handler_addrs[slot->state])(loader_ptr);
}

void Archive_Step_0051(void *loader_ptr) {
    ArchiveLoaderNode *loader = loader_ptr;
    ArchiveStreamState *stream = loader->stream;
    void *raw_handlers = &gStaticData_0020;
    u32 *handler_addrs = raw_handlers;
    s32 header_probe[2] = { 0, 0 };

    if (stream->queue_count != 0) {
        ArchiveDmaRequest *req = &stream->queue[stream->queue_head];
        ArchiveStateSlot *slot;

        stream->rom_start = req->rom_offset;
        stream->dest_buf = req->dest_addr;
        stream->compressed_size = req->length;
        stream->file_id = req->file_id;
        gWorkMem_0060 = 1;
        Engine_DispatchWithGlobalTarget(archive_decode_addr((u32)stream->rom_start), header_probe, 8);
        gWorkMem_0060 = 0;

        /* Unprototyped SDK comparison helper; args (header_probe[0], header_probe[1], 0, 0x20) */
        if (((u32)__osSdkHelper_009() & CVL_FLAG_HIGH_BIT32) != 0) {
            CoreObj_Leaf_0044(loader->state_slots, &loader->state_depth, 4);
        } else {
            CoreObj_Leaf_0044(loader->state_slots, &loader->state_depth, 2);
        }

        slot = &loader->state_slots[loader->state_depth];
        slot->substate++;
        archive_decode_fn(handler_addrs[slot->state])(loader_ptr);
    }
}

void Archive_Step_0052(void *loader_ptr) {
    ArchiveLoaderNode *loader = loader_ptr;
    ArchiveStreamState *stream = loader->stream;
    void *raw_handlers = &gStaticData_0020;
    u32 *handler_addrs = raw_handlers;
    s32 rom_start = stream->rom_start;
    s32 compressed_size = stream->compressed_size;
    ArchiveStateSlot *slot;

    stream->read_cursor = stream->buffer;
    stream->total_bytes_read = rom_start;
    stream->current_rom_addr = rom_start;
    stream->stream_remaining = compressed_size - 1;
    stream->block_count = (s32)(((u32)(stream->block_size + 0x7FF)) >> 11);
    stream->rom_remaining = compressed_size;
    Archive_Step_0047(stream);
    CoreObj_Leaf_0044(loader->state_slots, &loader->state_depth, 3);
    slot = &loader->state_slots[loader->state_depth];
    slot->substate++;
    archive_decode_fn(handler_addrs[slot->state])(loader_ptr);
}
