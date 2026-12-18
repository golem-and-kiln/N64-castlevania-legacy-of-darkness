/* Archive decompression (LZSS/RLE & zlib), chunked DMA task scheduling, and color slot stack management. */

#include "game_api.h"
#include "boot/archive_and_memory_beta.h"

static s32 Archive_PtrToAbiWord(const void *ptr) {
    s32 word = 0;

    memcpy(&word, &ptr, sizeof(word));
    return word;
}

static void *Archive_AbiWordToPtr(s32 word) {
    void *ptr = NULL;

    memcpy(&ptr, &word, sizeof(word));
    return ptr;
}

static void Archive_DispatchSubstate(ArchiveDecompNode *obj, void *table_mem) {
    ArchiveStateHandler *table = table_mem;
    s16 depth = obj->state_depth;
    u8 handler_idx;

    obj->state_stack[depth * 2] += 1;
    handler_idx = obj->state_stack[(depth * 2) + 1];
    table[handler_idx](obj);
}

static void Archive_FinishQueueEntry(ArchiveDecompNode *obj, ArchiveDecompState *state) {
    ArchiveQueueEntry *entry = &state->queue[state->queue_head];
    u16 next_head;

    if (entry->done_out != NULL) {
        *entry->done_out = state->out_ptr;
    }
    next_head = state->queue_head + 1;
    state->queue_count -= 1;
    state->queue_head = next_head;
    if (next_head >= ARCHIVE_QUEUE_CAP) {
        state->queue_head = 0;
    }
    Bitset_ClearBit(gWorkMem_0420, state->bitset_index);
    CoreObj_Leaf_0046(Archive_PtrToAbiWord(obj->state_stack), &obj->state_depth, 1);
}

static u32 Archive_ReadBigEndianU32(ArchiveDecompState *state) {
    u32 val = (u32)(*state->read_ptr) << 24;

    Archive_Step_0048(state);
    val += (u32)(*state->read_ptr) << 16;
    Archive_Step_0048(state);
    val += (u32)(*state->read_ptr) << 8;
    Archive_Step_0048(state);
    val += (u32)(*state->read_ptr);
    Archive_Step_0048(state);
    return val;
}

static u8 *Archive_DecompressStream(ArchiveDecompState *state, u8 *dst, u16 stride, s32 check_yield, s32 *yielded) {
    *yielded = 0;
    while (state->rom_cur < state->rom_end) {
        u8 cmd;

        if (check_yield && (state->buf_avail < 0x20) &&
            (state->stream_flags & CVL_FLAG_HIGH_BIT32) &&
            (state->buf_avail < state->remaining_in)) {
            state->stream_flags &= 0x7FFFFFFFU;
            state->block_budget -= 1;
            if (state->block_budget <= 0) {
                state->out_ptr = dst;
                state->block_budget = (u32)(state->chunk_bytes + 0x7FF) >> 11;
                *yielded = 1;
                return dst;
            }
        }

        cmd = *state->read_ptr;
        Archive_Step_0048(state);
        if (cmd < 0x80) {
            u16 offset = (u16)((*state->read_ptr + (cmd << 8)) & 0x3FF);
            u16 count = (u16)((cmd >> 2) + 2);
            u8 *src = dst - (offset * stride);

            Archive_Step_0048(state);
            while (count != 0) {
                *dst = *src;
                dst += stride;
                src += stride;
                count -= 1;
            }
        } else if (cmd < 0xA0) {
            u16 count = (u16)(cmd & 0x1F);

            while (count != 0) {
                *dst = *state->read_ptr;
                dst += stride;
                Archive_Step_0048(state);
                count -= 1;
            }
        } else {
            u16 count;
            u8 fill;

            if (cmd < 0xE0) {
                count = (u16)((cmd & 0x1F) + 2);
                fill = *state->read_ptr;
                Archive_Step_0048(state);
            } else {
                fill = 0;
                if (cmd < 0xFF) {
                    count = (u16)((cmd & 0x1F) + 2);
                } else {
                    count = (u16)(*state->read_ptr + 2);
                    Archive_Step_0048(state);
                }
            }
            while (count != 0) {
                *dst = fill;
                dst += stride;
                count -= 1;
            }
        }
    }
    return dst;
}

void Archive_Leaf_0053(void *node) {
    ArchiveDecompNode *obj = node;

    obj->state_depth += 1;
    Archive_DispatchSubstate(obj, gStaticData_0021);
    obj->state_depth -= 1;
}

void Archive_Step_0054(void *node) {
    ArchiveDecompNode *obj = node;
    ArchiveDecompState *state = obj->state;
    u32 header;
    s16 next_state;

    if (state->remaining_in <= 0) {
        Archive_FinishQueueEntry(obj, state);
        return;
    }

    header = Archive_ReadBigEndianU32(state);
    state->block_header = header;
    state->rom_end = (state->rom_cur + header) - 4;
    next_state = ((header >> 28) == 0) ? 1 : 2;
    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, next_state);
    Archive_DispatchSubstate(obj, gStaticData_0021);
}

void Archive_Step_0055(void *node) {
    ArchiveDecompNode *obj = node;
    ArchiveDecompState *state = obj->state;
    s32 yielded = 0;
    u8 *dst = Archive_DecompressStream(state, state->out_ptr, 1, 1, &yielded);

    if (yielded) {
        return;
    }
    state->out_ptr = dst;
    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 0);
    Archive_DispatchSubstate(obj, gStaticData_0021);
}

void Archive_Leaf_0056(void *node) {
    ArchiveDecompNode *obj = node;
    ArchiveDecompState *state = obj->state;

    state->plane_idx = 0;
    state->stride = (u16)(((state->block_header & 0xF0000000U) >> 28) + 1);
    state->out_plane_base = state->out_ptr;
    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 3);
    Archive_DispatchSubstate(obj, gStaticData_0021);
}

void Archive_Step_0057(void *node) {
    ArchiveDecompNode *obj = node;
    ArchiveDecompState *state = obj->state;

    if (state->plane_idx != 0) {
        u32 header = Archive_ReadBigEndianU32(state);

        state->block_header = header;
        state->rom_end = (state->rom_cur + header) - 4;
        state->out_ptr = state->out_plane_base;
    }
    state->block_header &= 0x0FFFFFFFU;
    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 4);
    Archive_DispatchSubstate(obj, gStaticData_0021);
}

void Archive_Step_0058(void *node) {
    ArchiveDecompNode *obj = node;
    ArchiveDecompState *state = obj->state;
    s32 yielded = 0;
    u8 *dst = Archive_DecompressStream(state, state->out_ptr, state->stride, 0, &yielded);

    state->plane_idx += 1;
    state->out_plane_base += 1;
    state->out_ptr = dst;
    if (state->plane_idx < state->stride) {
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 3);
        return;
    }
    while ((state->rom_end++ & 0xF) != 0) {
        Archive_Step_0048(state);
    }
    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 0);
    Archive_DispatchSubstate(obj, gStaticData_0021);
}

void Archive_Step_0059(void *node) {
    ArchiveDecompNode *obj = node;
    ArchiveDecompState *state = obj->state;
    u32 rom_start = state->queue_rom_start;
    u32 total_size = state->queue_total_size;

    state->read_ptr = state->window_buf;
    state->rom_cur = rom_start;
    state->rom_start = rom_start;
    state->remaining_in = (s32)(total_size - 1);
    state->block_budget = (s32)((u32)(state->chunk_bytes + 0x7FF) >> 11);
    state->total_size = total_size;
    Archive_Step_0063(gWorkMem_0041);
    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 5);
    Archive_DispatchSubstate(obj, gStaticData_0020);
}

void Archive_Leaf_0060(void *node) {
    ArchiveDecompNode *obj = node;

    obj->state_depth += 1;
    Archive_DispatchSubstate(obj, gStaticData_0022);
    obj->state_depth -= 1;
}

void Archive_Step_0061(void *node) {
    ArchiveDecompNode *obj = node;
    ArchiveDecompState *state = obj->state;

    if (state->remaining_in < 5) {
        Archive_FinishQueueEntry(obj, state);
        return;
    }
    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
    Archive_DispatchSubstate(obj, gStaticData_0022);
}

void Archive_Step_0062(void *node) {
    ArchiveDecompNode *obj = node;
    ArchiveDecompState *state = obj->state;

    state->out_ptr = Archive_AbiWordToPtr(Archive_Step_0064(gWorkMem_0041, state));
    if (state->block_budget <= 0) {
        state->block_budget = (s32)((u32)(state->chunk_bytes + 0x7FF) >> 11);
        return;
    }
    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 0);
    Archive_DispatchSubstate(obj, gStaticData_0022);
}

void Archive_Step_0063(void *stream) {
    ArchiveZStream *zstrm = stream;

    if (zstrm != NULL) {
        ArchiveZlibInitFn inflate_init = zlib_inflateInit_;

        zstrm->zalloc = NULL;
        zstrm->zfree = NULL;
        zstrm->opaque = NULL;
        zstrm->avail_in = 0;
        zstrm->avail_out = -1;
        inflate_init(zstrm, gStaticData_0560, (s32)sizeof(ArchiveZStream));
    }
}

s32 Archive_Step_0064(void *stream, void *state_arg) {
    ArchiveZStream *zstrm = stream;
    ArchiveDecompState *state = state_arg;
    u8 *buf = state->read_ptr;
    u32 total_in;
    u32 limit;
    u32 rom_pos;
    void *raw_dma_busy = &gWorkMem_0060;
    u8 *dma_busy = raw_dma_busy;
    ArchiveZlibInflateFn do_inflate = zlib_inflate;
    ArchiveZlibEndFn do_inflate_end = zlib_inflateEnd;

    zstrm->next_in = buf;
    total_in = zstrm->total_in;
    zstrm->next_out = state->out_ptr;
    limit = (state->queue_total_size & 0x7FFFFFFFU) - 4;
    rom_pos = state->rom_cur + 4;

    while (total_in < limit) {
        u32 avail = zstrm->avail_in;
        s32 status;

        if (avail == 0) {
            u32 rem = limit - total_in;

            avail = ARCHIVE_WINDOW_SIZE;
            if (rem < ARCHIVE_WINDOW_SIZE) {
                if (rem == 0) {
                    break;
                }
                avail = rem;
            }
            *dma_busy = 1;
            Engine_DispatchWithGlobalTarget(Archive_AbiWordToPtr((s32)rom_pos), buf, (s32)avail);
            *dma_busy = 0;
            zstrm->next_in = buf;
            state->stream_flags |= CVL_FLAG_HIGH_BIT32;
        }

        zstrm->avail_in = avail;
        rom_pos += avail;
        state->remaining_in -= (s32)avail;
        status = do_inflate(zstrm, 0);
        if (status == 1) {
            break;
        }
        if (status != 0) {
            return 0;
        }

        state->stream_flags &= 0x7FFFFFFFU;
        state->block_budget -= 1;
        if (state->block_budget <= 0) {
            state->rom_cur = rom_pos - 4;
            return Archive_PtrToAbiWord(zstrm->next_out);
        }
        total_in = zstrm->total_in;
    }

    if (do_inflate_end(zstrm) != 0) {
        return 0;
    }
    state->rom_cur = rom_pos - 4;
    return Archive_PtrToAbiWord(zstrm->next_out);
}

void * Archive_Step_0065(void *status_out, s32 rom_addr, s32 ram_addr, s32 size, void *callback_obj) {
    s32 *done_ptr = status_out;
    s32 max_chunk = (s32)gStaticData_0023;
    ArchiveDmaTaskNode *task;

    if ((rom_addr & 7) || (ram_addr & 7) || (size & 7)) {
        return NULL;
    }
    if ((callback_obj == NULL) && (max_chunk >= size)) {
        void *raw_dma_busy = &gWorkMem_0060;
        u8 *dma_busy = raw_dma_busy;

        *dma_busy = 1;
        Engine_DispatchWithGlobalTarget(Archive_AbiWordToPtr(rom_addr), Archive_AbiWordToPtr(ram_addr), size);
        *dma_busy = 0;
        if (done_ptr != NULL) {
            *done_ptr = ram_addr + size;
        }
        return NULL;
    }

    task = ObjectNode_CreateChild(NULL, 5);
    if (task == NULL) {
        return NULL;
    }
    if (done_ptr != NULL) {
        *done_ptr = 0;
    }
    task->done_ptr = done_ptr;
    task->ram_addr = ram_addr;
    task->remaining = size;
    task->rom_addr = rom_addr;
    task->chunk_size = (s32)gStaticData_0023;
    if (callback_obj != NULL) {
        Archive_Step_0068(task, callback_obj);
    } else {
        task->active_flag = (s32)CVL_FLAG_HIGH_BIT32;
    }
    return task;
}

void Archive_Leaf_0066(void *node, void *status_out) {
    ArchiveDmaTaskNode *task = node;
    s32 *done_ptr = status_out;

    if (done_ptr != NULL) {
        *done_ptr = 0;
    }
    task->done_ptr = done_ptr;
}

void Archive_Step_0067(void *node, s32 bitset_index) {
    ArchiveDmaTaskNode *task = node;

    task->bitset_index = bitset_index;
    Bitset_SetBit(gWorkMem_0420, bitset_index);
}

void Archive_Step_0068(void *task_node, void *target_node) {
    ArchiveDmaTaskNode *task = task_node;

    Archive_Leaf_0066(target_node, &task->active_flag);
}

void Archive_Step_0069(void *node) {
    ArchiveDmaTaskNode *task = node;

    if (task->active_flag != 0) {
        s32 copy_size = task->chunk_size;
        void *raw_dma_busy = &gWorkMem_0060;
        u8 *dma_busy = raw_dma_busy;

        if (task->remaining < copy_size) {
            copy_size = task->remaining;
        }
        *dma_busy = 1;
        Engine_DispatchWithGlobalTarget(Archive_AbiWordToPtr(task->rom_addr), Archive_AbiWordToPtr(task->ram_addr), copy_size);
        *dma_busy = 0;

        task->remaining -= copy_size;
        task->rom_addr += copy_size;
        task->ram_addr += copy_size;
        if (task->remaining == 0) {
            if (task->done_ptr != NULL) {
                *task->done_ptr = task->ram_addr;
            }
            if (task->bitset_index != 0) {
                Bitset_ClearBit(gWorkMem_0420, task->bitset_index);
            }
            task->callback(task);
        }
    }
}

void Archive_Leaf_0070(s32 unused) {
    (void)unused;
}

void Archive_Leaf_0071(void *node, s32 color) {
    ArchiveColorNode *env = node;

    if (env->entry_count < 0) {
        env->entry_count = 0;
    }
    env->base_color = color;
}

void Archive_Leaf_0072(void *node, s32 id, s32 color, u8 val) {
    ArchiveColorNode *env = node;
    s32 idx = env->entry_count - 1;

    while ((idx >= 0) && (env->entries[idx].id != id)) {
        idx -= 1;
    }
    if (idx >= 0) {
        env->entries[idx].color = color;
        env->entries[idx].c0 = val;
        env->entries[idx].c1 = val;
        env->entries[idx].c2 = val;
    }
}

s8 Archive_Leaf_0073(void *node, s32 color, u8 val) {
    ArchiveColorNode *env = node;
    s32 cur_count = env->entry_count;
    s32 new_count = cur_count + 1;
    u8 new_id = 1;

    if (cur_count >= ARCHIVE_COLOR_MAX_ENTRIES) {
        return -1;
    }

    env->entry_count = new_count;
    if (new_count == 0) {
        void *raw_slot = &gWorkMem_0042;
        ArchiveColorNode **root_slot = raw_slot;
        ArchiveColorNode *root_env = *root_slot;

        new_count += 1;
        env->entry_count = new_count;
        env->base_color = root_env->base_color;
    } else {
        for (new_id = 1; new_id < 8; new_id += 1) {
            s32 found = 0;
            s32 idx;

            for (idx = new_count - 2; idx >= 0; idx -= 1) {
                if (env->entries[idx].id == new_id) {
                    found = 1;
                    break;
                }
            }
            if (!found) {
                break;
            }
        }
    }

    env->entries[new_count - 1].color = color;
    env->entries[new_count - 1].c0 = val;
    env->entries[new_count - 1].c1 = val;
    env->entries[new_count - 1].c2 = val;
    env->entries[new_count - 1].id = new_id;
    return (s8)new_id;
}

void Archive_Leaf_0074(void *node, s32 id) {
    ArchiveColorNode *env = node;
    s32 last_idx;
    s32 idx;

    if (id == 0) {
        return;
    }
    last_idx = env->entry_count - 1;
    idx = last_idx;
    while ((idx >= 0) && (env->entries[idx].id != id)) {
        idx -= 1;
    }
    if (idx >= 0) {
        env->entry_count = last_idx;
        env->entries[idx] = env->entries[last_idx];
    }
}

void Archive_Step_0075(void *node) {
    ArchiveColorNode *env = node;

    if (env->entry_count < 0) {
        Archive_Leaf_0071(env, 0);
        return;
    }
    Archive_Leaf_0073(env, 0, 0);
}

void Archive_Step_0076(void *node) {
    ArchiveColorNode *env = node;
    s32 id = env->entry_count;

    if (id >= 0) {
        Archive_Leaf_0074(env, id);
    }
}

void Archive_Leaf_0077(void *node) {
    ArchiveDecompNode *obj = node;

    obj->state_depth += 1;
    Archive_DispatchSubstate(obj, gStaticData_0024);
    obj->state_depth -= 1;
}

void Archive_Step_0078(void *node) {
    ArchiveColorNode *root_env = CoreObj_Step_0125();
    ArchiveDecompNode *obj = node;
    void *raw_slot = &gWorkMem_0042;
    ArchiveColorNode **root_slot = raw_slot;

    obj->work_ptr = root_env;
    *root_slot = root_env;
    Archive_Leaf_0071(root_env, ARCHIVE_PACK_RGBA(0x60, 0x60, 0x60, 0x00));
    Archive_Leaf_0073(*root_slot, ARCHIVE_PACK_RGBA(0x80, 0x80, 0x80, 0x00), 0x00);
    Archive_Leaf_0073(*root_slot, ARCHIVE_PACK_RGBA(0x30, 0x30, 0x30, 0x00), 0x00);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}
