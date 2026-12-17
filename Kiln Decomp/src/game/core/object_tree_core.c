/* Core boot state machine, video setup, memory arenas, and object reference lists. */
#include "game_api.h"
#include "core/object_tree_core.h"

#define CORE_HEAP_ARENA_COUNT 8
#define CORE_HEAP_FLAG_ACTIVE 0x8000U
#define CORE_HEAP_FLAG_ICACHE 0x4000U
#define CORE_HEAP_BLOCK_USED (-0x8000)
#define CORE_HEAP_BLOCK_MULTI 0x4000
#define CORE_STD_RDRAM_OFFSET 0x00400000U
#define CORE_MIN_HEAP_ERR (-0x40000000)
#define CORE_ARCHIVE_ARG_BASE (-0x00400000)
#define CORE_TV_PAL 0
#define CORE_TV_NTSC 1
#define CORE_TV_MPAL 2

void CoreObj_Step_0001(s32 module_id) {
    CoreDisplayState *display = Core_MemFromPtr(&gGameState).display_state;
    u8 *table_end = Core_MemFromPtr(&gStaticData_0005).bytes + (module_id * 0x50);
    CoreModuleDesc *desc = Core_MemFromPtr(table_end - 0x50).module_desc;
    CoreBootEntry *entry;

    desc->on_init();
    if (display->music_mode_flag != 0) {
        display->stage_music_flag = (s16)desc->alt_flag_1;
    } else {
        display->stage_music_flag = (s16)desc->alt_flag_0;
    }

    do {
        CoreObj_Step_0048((s32)gBootPrimaryNode);
        entry = CoreObj_Step_0054(NULL, 1);
        gBootEntryHandle = Core_MemFromPtr(entry).u32_val;
    } while (entry == NULL);

    entry->flags |= 0x4000U;
    entry->callback = CoreObj_Leaf_0076;
    entry->module_id = module_id;
    CoreObj_Leaf_0011(desc->payload, entry->payload, sizeof(entry->payload));
}

void CoreObj_Leaf_0002(s32 next_module_id) {
    CoreBootEntry *entry = Core_MemFromU32(gBootEntryHandle).boot_entry;

    if (entry->module_id > 0) {
        entry->module_id = -next_module_id;
        entry->delay_frames = 1;
    }
}

void CoreObj_Step_0003(void *node) {
    CoreBootEntry *entry = node;
    s32 module_id = entry->module_id;
    s32 entry_handle = Core_MemFromPtr(entry).s32_val;

    if (module_id < 0) {
        if (Boot_Leaf_0023(&gSchedulerContext) == 0U) {
            u16 delay = entry->delay_frames;
            gWorkMem_0399 = 1;
            if (delay == 0U) {
                CoreObj_Step_0001(-module_id);
                return;
            }
            entry->delay_frames = (u16)(delay - 1U);
        }
        return;
    }

    switch (entry->load_phase) {
    case CORE_BOOT_PHASE_INIT: {
        u8 *step_base = Core_MemFromPtr(&gStaticData_0004).bytes + (module_id * 0x50);
        CoreModuleStepFn step_fn = *Core_MemFromPtr(step_base).step_fn;
        step_fn(entry);
        Archive_Step_0027(entry_handle);
        entry->load_phase++;
        Archive_Step_0030(entry_handle, CORE_ARCHIVE_ARG_BASE);
        return;
    }
    case CORE_BOOT_PHASE_LOAD:
        Archive_Step_0028(entry_handle);
        entry->load_phase++;
        /* fallthrough */
    default:
        Archive_Step_0030(entry_handle, gWorkMem_0395);
        return;
    }
}

void CoreObj_Step_0004(s32 unused) {
    u8 *mem_end;
    u8 *heap_main = Core_MemFromPtr(&gWorkMem_0525).bytes;
    u8 *heap_a = Core_MemFromPtr(&gWorkMem_0523).bytes;
    u8 *heap_b = Core_MemFromPtr(&gWorkMem_0524).bytes;
    f64 scale;

    (void)unused;
    CoreObj_Leaf_0015();
    if (gWorkMem_0402 != 0) {
        mem_end = Core_MemFromPtr(&gWorkMem_0536).bytes;
    } else {
        mem_end = Core_MemFromAddr((size_t)(CVL_KSEG0_START + CORE_STD_RDRAM_OFFSET)).bytes;
    }

    CoreObj_Leaf_0012(0, heap_main, (s32)(mem_end - heap_main), 0x4000);
    CoreObj_Leaf_0012(5, heap_a, (s32)(heap_b - heap_a), 0x4000);
    CoreObj_Leaf_0012(6, heap_b, (s32)(heap_main - heap_b), 0x4000);
    CoreObj_Step_0048(0x12C);

    scale = (gWorkMem_0402 != 0) ? 1.5 : 1.0;
    CoreObj_Step_0113(0x200, (s32)(scale * 512.0 * 1.75), 0x100);
    CoreMath_Step_0088(0x8000, 0xD7);
    CoreObj_Leaf_0024();
    CoreObj_Math_0009();
}

void CoreObj_Step_0005(s32 unused) {
    CoreDisplayState *display = Core_MemFromPtr(&gGameState).display_state;

    (void)unused;
    display->fade_mode = 4;
    display->fade_active = display->fade_mode;
    gGameState.state_field_2B70 = 0;
    gGameState.state_field_2B6C = 0;
    *Core_MemFromPtr(gStaticData_1627).uwords = 0U;
    gStaticData_1628 = 0.0f;
    *Core_MemFromPtr(gStaticData_1626).uwords = 0U;
    *Core_MemFromPtr(gStaticData_1625).uwords = 0U;
    *Core_MemFromPtr(gStaticData_1624).uwords = 0U;
    *Core_MemFromPtr(gStaticData_1623).uwords = 0U;
    *Core_MemFromPtr(gStaticData_1622).uwords = 0U;
    *Core_MemFromPtr(gStaticData_1621).uwords = 0U;
    *Core_MemFromPtr(gStaticData_1620).uwords = 0U;
    gGameState.state_field_295C = 0;
    Archive_Leaf_0127();
    GfxVfx_Leaf_0007();
}

void CoreObj_Step_0006(void) {
    CoreDisplayState *display = Core_MemFromPtr(&gGameState).display_state;
    u32 *gfx_head = display->gfx_buffers[display->gfx_buf_index];
    s16 active_buf;
    s32 idx;
    s32 sum_x0 = 0;
    s32 sum_y0 = 0;
    s32 sum_x1 = 0;
    s32 sum_y1 = 0;

    *Core_MemFromPtr(gWorkMem_0059).ptr_slot = gfx_head;
    *Core_MemFromPtr(gWorkMem_0059).ptr_slot = gfx_head + 2;
    gfx_head[0] = 0xDB060000U;
    gfx_head[1] = 0U;

    Boot_Leaf_0010();
    if (display->fade_active != 0) {
        Boot_Leaf_0031();
    }

    if (display->buf_count >= 3) {
        active_buf = display->buf_index;
    } else {
        active_buf = display->fallback_buf_index;
    }

    idx = active_buf + 1;
    while (1) {
        if (idx >= 3) {
            idx = 0;
        }
        if (idx == active_buf) {
            break;
        }
        sum_x0 = (s16)(sum_x0 + display->crop_x0[idx]);
        sum_y0 = (s16)(sum_y0 + display->crop_y0[idx]);
        sum_x1 = (s16)(sum_x1 + display->crop_x1[idx]);
        sum_y1 = (s16)(sum_y1 + display->crop_y1[idx]);
        idx++;
    }

    if (display->pause_pending != 0) {
        sum_x0 = (s16)(sum_x0 + display->crop_x0[active_buf]);
        sum_y0 = (s16)(sum_y0 + display->crop_y0[active_buf]);
        sum_x1 = (s16)(sum_x1 + display->crop_x1[active_buf]);
        sum_y1 = (s16)(sum_y1 + display->crop_y1[active_buf]);
    }

    display->viewport_x0 = (s16)(display->viewport_x0 - sum_x0);
    display->viewport_y0 = (s16)(display->viewport_y0 - sum_y0);
    display->viewport_x1 = (s16)(display->viewport_x1 - sum_x1);
    display->viewport_y1 = (s16)(display->viewport_y1 - sum_y1);

    if (display->pause_pending == 0) {
        display->crop_x0[active_buf] = 0;
        display->crop_y0[active_buf] = 0;
        display->crop_x1[active_buf] = 0;
        display->crop_y1[active_buf] = 0;
    }

    Boot_Math_0029();
    if (display->fade_mode != 0) {
        Boot_Leaf_0030();
    }
}

void CoreObj_Step_0007(void) {
    CoreDisplayState *display = Core_MemFromPtr(&gGameState).display_state;

    Archive_Leaf_0013();
    if (display->scheduler_sync_flag != 0) {
        if (Boot_Leaf_0023(&gSchedulerContext) < 2U) {
            display->pause_pending = 0;
            Boot_Step_0028();
            return;
        }
        display->pause_pending = 1;
    }
}

void CoreObj_Math_0008(s32 unused) {
    CoreDisplayState *display = Core_MemFromPtr(&gGameState).display_state;
    CoreStagePreset *presets = Core_MemFromPtr(&gStaticData_0006).stage_preset;
    CoreStagePreset *preset = &presets[gWorkMem_0493];
    u8 *stage_heaps = Core_MemFromPtr(&gStaticData_0053).bytes;
    void *main_base;
    u8 *mem_end;
    u8 *heap_a = Core_MemFromPtr(&gWorkMem_0523).bytes;
    u8 *heap_b = Core_MemFromPtr(&gWorkMem_0524).bytes;
    f64 scale;

    (void)unused;
    CoreObj_Leaf_0015();
    main_base = *Core_MemFromPtr(stage_heaps + (gGameState.state_field_2BB8 * 8)).ptr_slot;
    if (display->expansion_pak_flag != 0) {
        mem_end = Core_MemFromPtr(&gWorkMem_0536).bytes;
    } else {
        mem_end = Core_MemFromAddr((size_t)(CVL_KSEG0_START + CORE_STD_RDRAM_OFFSET)).bytes;
    }

    CoreObj_Leaf_0012(0, main_base, (s32)(mem_end - Core_MemFromPtr(main_base).bytes), 0x4000);
    CoreObj_Leaf_0012(5, heap_a, (s32)(heap_b - heap_a), 0x4000);
    CoreObj_Step_0048(preset->boot_node_id);

    scale = (gWorkMem_0402 != 0) ? 1.5 : 1.0;
    CoreObj_Step_0113(preset->init_mode, (s32)(scale * (f64)preset->scale_base), preset->init_arg);
    CoreMath_Step_0088(0x8000, 0xD7);
    CoreObj_Leaf_0024();
    CoreObj_Math_0009();
}

void CoreObj_Math_0009(void) {
    CoreDisplayState *display = Core_MemFromPtr(&gGameState).display_state;
    CoreViBufferEntry *vi_entries = Core_MemFromPtr(&gWorkMem_0053).vi_entry;
    s32 i;

    if ((display->video_init_pending == 0) || (display->video_initialized != 0)) {
        return;
    }

    display->base_fps = 30.0f;
    display->music_mode_flag = 0;
    display->frame_rate = display->base_fps / display->frame_divisor;

    if (display->expansion_pak_flag != 0) {
        display->buf_count = 3;
        display->framebuffers[0] = &gWorkMem_0537;
        display->framebuffers[1] = &gWorkMem_0538;
        display->framebuffers[2] = &gWorkMem_0539;
        display->screen_width = 0x280;
        display->screen_height = 0x1E0;
        display->viewport_x0 = 0x18;
        display->viewport_y0 = 0x10;
        display->viewport_x1 = 0x1D8;
        display->viewport_y1 = 0x160;

        for (i = 0; i < 3; i++) {
            vi_entries[i].framebuffer = display->framebuffers[i];
        }

        switch (gEngineSymbol_0003) {
        case CORE_TV_NTSC:
            Core_SdkFn(__osSdkHelper_058).fn_ptr_s32(&gStaticData_0497, 2);
            break;
        case CORE_TV_MPAL:
            Core_SdkFn(__osSdkHelper_058).fn_ptr_s32(&gStaticData_0499, 2);
            break;
        case CORE_TV_PAL:
            Core_SdkFn(__osSdkHelper_058).fn_ptr_s32(&gStaticData_0501, 2);
            gWorkMem_0404 = 0x280;
            gWorkMem_0405 = 0x1E0;
            gWorkMem_0406 = 0x18;
            gWorkMem_0407 = 0x10;
            gWorkMem_0408 = 0x1D8;
            gWorkMem_0409 = 0x160;
            while (1) {
            }
        default:
            while (1) {
            }
        }
    } else {
        display->buf_count = 2;
        display->framebuffers[0] = &gWorkMem_0498;
        display->framebuffers[1] = &gWorkMem_0499;
        display->framebuffers[2] = &gWorkMem_0500;
        display->screen_width = 0x140;
        display->screen_height = 0xF0;
        display->viewport_x0 = 0xC;
        display->viewport_y0 = 8;
        display->viewport_x1 = 0x134;
        display->viewport_y1 = 0xE8;

        for (i = 0; i < 3; i++) {
            vi_entries[i].framebuffer = display->framebuffers[i];
        }

        switch (gEngineSymbol_0003) {
        case CORE_TV_NTSC:
            Core_SdkFn(__osSdkHelper_058).fn_ptr_s32(&gStaticData_0496, 2);
            break;
        case CORE_TV_MPAL:
            Core_SdkFn(__osSdkHelper_058).fn_ptr_s32(&gStaticData_0498, 2);
            break;
        case CORE_TV_PAL:
            Core_SdkFn(__osSdkHelper_058).fn_ptr_s32(&gStaticData_0500, 2);
            gWorkMem_0404 = 0x140;
            gWorkMem_0405 = 0xF0;
            gWorkMem_0406 = 0xC;
            gWorkMem_0407 = 8;
            gWorkMem_0408 = 0x134;
            gWorkMem_0409 = 0xE8;
            while (1) {
            }
        default:
            while (1) {
            }
        }
    }

    Core_SdkFn(__osSdkHelper_160).fn_u32(0x4A);
    Core_SdkFn(__osSdkHelper_201).fn_f32(1.0f);
    Core_SdkFn(__osSdkHelper_202).fn_f32(1.0f);
    Core_SdkFn(__osSdkHelper_048).fn_s32(1);
    CoreObj_Leaf_0010(display->framebuffers[0], (u32)(display->screen_width * 6 * display->screen_height));
    display->video_initialized = 1;
}

void CoreObj_Leaf_0010(void *dst, u32 size) {
    u8 *byte_dst = dst;
    u32 remaining = size;
    u32 align_len;
    u32 word_count;
    u32 tail_bytes;
    u32 *word_dst;
    CoreMemView view;

    if (remaining < 4U) {
        while (remaining != 0U) {
            *byte_dst++ = 0U;
            remaining--;
        }
        return;
    }

    view = Core_MemFromPtr(byte_dst);
    align_len = (u32)(((view.addr + 4U) & ~(size_t)3U) - view.addr);
    remaining -= align_len;
    while (align_len != 0U) {
        *byte_dst++ = 0U;
        align_len--;
    }

    word_dst = Core_MemFromPtr(byte_dst).uwords;
    word_count = remaining >> 2;
    while (word_count >= 4U) {
        word_dst[0] = 0U;
        word_dst[1] = 0U;
        word_dst[2] = 0U;
        word_dst[3] = 0U;
        word_dst += 4;
        word_count -= 4U;
    }
    while (word_count != 0U) {
        *word_dst++ = 0U;
        word_count--;
    }

    byte_dst = Core_MemFromPtr(word_dst).bytes;
    tail_bytes = remaining & 3U;
    while (tail_bytes != 0U) {
        *byte_dst++ = 0U;
        tail_bytes--;
    }
}

void CoreObj_Leaf_0011(void *src, void *dst, u32 size) {
    u8 *byte_src = src;
    u8 *byte_dst = dst;
    u32 remaining = size;
    CoreMemView src_view = Core_MemFromPtr(src);
    CoreMemView dst_view = Core_MemFromPtr(dst);

    if (remaining < 4U) {
        while (remaining != 0U) {
            *byte_dst++ = *byte_src++;
            remaining--;
        }
        return;
    }

    if ((dst_view.addr & 3U) == (src_view.addr & 3U)) {
        u32 align_len = (u32)(((src_view.addr + 4U) & ~(size_t)3U) - src_view.addr);
        u32 *word_src;
        u32 *word_dst;
        u32 word_count;
        u32 tail_bytes;

        remaining -= align_len;
        while (align_len != 0U) {
            *byte_dst++ = *byte_src++;
            align_len--;
        }

        word_src = Core_MemFromPtr(byte_src).uwords;
        word_dst = Core_MemFromPtr(byte_dst).uwords;
        word_count = remaining >> 2;
        while (word_count >= 4U) {
            word_dst[0] = word_src[0];
            word_dst[1] = word_src[1];
            word_dst[2] = word_src[2];
            word_dst[3] = word_src[3];
            word_src += 4;
            word_dst += 4;
            word_count -= 4U;
        }
        while (word_count != 0U) {
            *word_dst++ = *word_src++;
            word_count--;
        }

        byte_src = Core_MemFromPtr(word_src).bytes;
        byte_dst = Core_MemFromPtr(word_dst).bytes;
        tail_bytes = remaining & 3U;
        while (tail_bytes != 0U) {
            *byte_dst++ = *byte_src++;
            tail_bytes--;
        }
    } else if ((dst_view.addr & 1U) == (src_view.addr & 1U)) {
        u16 *half_src;
        u16 *half_dst;
        u32 half_count;

        if ((src_view.addr & 1U) != 0U) {
            *byte_dst++ = *byte_src++;
            remaining--;
        }

        half_src = Core_MemFromPtr(byte_src).uhalfs;
        half_dst = Core_MemFromPtr(byte_dst).uhalfs;
        half_count = remaining >> 1;
        while (half_count >= 4U) {
            half_dst[0] = half_src[0];
            half_dst[1] = half_src[1];
            half_dst[2] = half_src[2];
            half_dst[3] = half_src[3];
            half_src += 4;
            half_dst += 4;
            half_count -= 4U;
        }
        while (half_count != 0U) {
            *half_dst++ = *half_src++;
            half_count--;
        }

        if ((remaining & 1U) != 0U) {
            byte_src = Core_MemFromPtr(half_src).bytes;
            byte_dst = Core_MemFromPtr(half_dst).bytes;
            *byte_dst = *byte_src;
        }
    } else {
        while (remaining != 0U) {
            *byte_dst++ = *byte_src++;
            remaining--;
        }
    }
}

void CoreObj_Leaf_0012(s32 heap_id, void *base, s32 size, s32 flags) {
    CoreHeapArena *arenas = Core_MemFromPtr(&gWorkMem_0380).heap_arena;
    CoreHeapArena *arena = &arenas[heap_id];
    CoreHeapBlock *first_block = base;
    CoreMemView base_view = Core_MemFromPtr(base);

    arena->flags = (u16)((u32)flags | CORE_HEAP_FLAG_ACTIVE);
    arena->size = (u32)(size + 7) & ~7U;
    arena->base = Core_MemFromAddr((base_view.addr + 7U) & ~(size_t)7U).ptr;
    first_block->status = 0;
    first_block->size = arena->size - (u32)sizeof(CoreHeapBlock);
}

void CoreObj_Leaf_0013(s32 heap_id) {
    CoreHeapArena *arenas = Core_MemFromPtr(&gWorkMem_0380).heap_arena;
    arenas[heap_id].flags = 0U;
}

void CoreObj_Step_0014(void) {
    CoreHeapArena *arenas = Core_MemFromPtr(&gWorkMem_0380).heap_arena;
    s32 i;

    for (i = CORE_HEAP_ARENA_COUNT - 1; i >= 0; i--) {
        if ((arenas[i].flags & CORE_HEAP_FLAG_ICACHE) != 0U) {
            osInvalICache(arenas[i].base, (s32)arenas[i].size);
        }
    }
}

void CoreObj_Leaf_0015(void) {
    CoreHeapArena *arenas = Core_MemFromPtr(&gWorkMem_0380).heap_arena;

    *Core_MemFromPtr(gWorkMem_0383).uhalfs = 0U;
    gWorkMem_0382 = 0;
    gWorkMem_0381 = 0;
    arenas[4].flags = 0U;
    arenas[3].flags = 0U;
    arenas[2].flags = 0U;
    arenas[1].flags = 0U;
}

void CoreObj_Leaf_0016(s32 heap_id, s32 error_code) {
    (void)heap_id;
    (void)error_code;
}

s32 CoreObj_Leaf_0017(s32 heap_id) {
    (void)heap_id;
    return 0;
}

u32 CoreObj_Step_0018(s32 heap_id, u32 size) {
    CoreHeapArena *arenas = Core_MemFromPtr(&gWorkMem_0380).heap_arena;
    CoreHeapArena *arena = &arenas[heap_id];
    u8 *cur = arena->base;
    u8 *end = cur + arena->size;
    u32 aligned_size = ((size + 7U) >> 3) * 8U;

    while (cur != end) {
        CoreHeapBlock *block = Core_MemFromPtr(cur).heap_block;

        if (end < cur) {
            CoreObj_Leaf_0016(heap_id, CORE_MIN_HEAP_ERR);
        }

        if (block->status == 0) {
            int can_alloc = 1;

            while (block->size < aligned_size) {
                u8 *next_ptr = cur + block->size + sizeof(CoreHeapBlock);
                CoreHeapBlock *next_block = Core_MemFromPtr(next_ptr).heap_block;

                if ((next_ptr >= end) || (next_block->status != 0)) {
                    can_alloc = 0;
                    break;
                }
                block->size += next_block->size + (u32)sizeof(CoreHeapBlock);
            }

            if (can_alloc) {
                s32 remaining = (s32)(block->size - aligned_size) - (s32)sizeof(CoreHeapBlock);

                if (remaining > 0) {
                    CoreHeapBlock *split_block = Core_MemFromPtr(cur + aligned_size + sizeof(CoreHeapBlock)).heap_block;
                    split_block->status = 0;
                    split_block->size = (u32)remaining;
                    block->size = aligned_size;
                }
                block->status = CORE_HEAP_BLOCK_USED;
                return Core_MemFromPtr(cur + sizeof(CoreHeapBlock)).u32_val;
            }
        }

        cur += block->size + sizeof(CoreHeapBlock);
    }

    return 0U;
}

void * CoreObj_Step_0019(s32 heap_id, s32 size, u32 align) {
    CoreHeapArena *arenas = Core_MemFromPtr(&gWorkMem_0380).heap_arena;
    CoreHeapArena *arena = &arenas[heap_id];
    u8 *cur = arena->base;
    u8 *prev = cur;
    u8 *end = cur + arena->size;
    u32 aligned_size = ((u32)(size + 7) >> 3) * 8U;

    while (cur != end) {
        CoreHeapBlock *block = Core_MemFromPtr(cur).heap_block;

        if (end < cur) {
            CoreObj_Leaf_0016(heap_id, CORE_MIN_HEAP_ERR);
        }

        if (block->status == 0) {
            u32 payload_addr = Core_MemFromPtr(cur + sizeof(CoreHeapBlock)).u32_val;
            u32 align_pad = align - (payload_addr % align);
            int can_alloc = 0;

            while (1) {
                u32 cur_size = block->size;

                if ((s32)(cur_size - align_pad) >= (s32)aligned_size) {
                    s32 prefix_payload = (s32)align_pad - (s32)sizeof(CoreHeapBlock);
                    u8 *aligned_hdr_ptr = cur + align_pad;
                    CoreHeapBlock *aligned_hdr = Core_MemFromPtr(aligned_hdr_ptr).heap_block;

                    if (prefix_payload > 0) {
                        aligned_hdr->size = cur_size - align_pad;
                        block->size = align_pad - (u32)sizeof(CoreHeapBlock);
                        cur = aligned_hdr_ptr;
                        block = aligned_hdr;
                    } else if (prev != cur) {
                        CoreHeapBlock *prev_block = Core_MemFromPtr(prev).heap_block;
                        aligned_hdr->size = cur_size - align_pad;
                        cur = aligned_hdr_ptr;
                        block = aligned_hdr;
                        prev_block->size += align_pad;
                    }
                    can_alloc = 1;
                    break;
                } else {
                    u8 *next_ptr = cur + cur_size + sizeof(CoreHeapBlock);
                    CoreHeapBlock *next_block = Core_MemFromPtr(next_ptr).heap_block;

                    if ((next_ptr >= end) || (next_block->status != 0)) {
                        break;
                    }
                    block->size = cur_size + next_block->size + (u32)sizeof(CoreHeapBlock);
                }
            }

            if (can_alloc) {
                s32 remaining = (s32)(block->size - aligned_size) - (s32)sizeof(CoreHeapBlock);

                if (remaining > 0) {
                    CoreHeapBlock *split_block = Core_MemFromPtr(cur + aligned_size + sizeof(CoreHeapBlock)).heap_block;
                    split_block->status = 0;
                    split_block->size = (u32)remaining;
                    block->size = aligned_size;
                }
                block->status = CORE_HEAP_BLOCK_USED;
                return cur + sizeof(CoreHeapBlock);
            }
        }

        prev = cur;
        cur += block->size + sizeof(CoreHeapBlock);
    }

    return NULL;
}

u32 CoreObj_Leaf_0020(s32 ptr_addr, s32 new_size) {
    u8 *hdr_ptr = Core_MemFromU32((u32)ptr_addr).bytes - sizeof(CoreHeapBlock);
    CoreHeapBlock *block = Core_MemFromPtr(hdr_ptr).heap_block;
    u32 old_size = block->size;
    u32 aligned_size = ((u32)(new_size + 7) >> 3) * 8U;
    s32 remaining;

    if (old_size < aligned_size) {
        return (u32)-1;
    }

    remaining = (s32)(old_size - aligned_size) - (s32)sizeof(CoreHeapBlock);
    if (remaining > 0) {
        CoreHeapBlock *split_block = Core_MemFromPtr(hdr_ptr + aligned_size + sizeof(CoreHeapBlock)).heap_block;
        split_block->status = 0;
        split_block->size = (u32)remaining;
        block->size = aligned_size;
        old_size = aligned_size;
    }

    return old_size;
}

s32 CoreObj_Step_0021(u32 size) {
    CoreDisplayState *display = Core_MemFromPtr(&gGameState).display_state;
    u32 aligned_size = ((size + 7U) >> 3) * 8U;
    u32 alloc_addr = CoreObj_Step_0018(0, (u32)display->buf_count * aligned_size);
    u8 *alloc_bytes;
    CoreHeapBlock *block;
    u8 *buf_cursor;
    s32 i;

    if (alloc_addr == 0U) {
        return 0;
    }

    alloc_bytes = Core_MemFromU32(alloc_addr).bytes;
    block = Core_MemFromPtr(alloc_bytes - sizeof(CoreHeapBlock)).heap_block;
    block->status |= CORE_HEAP_BLOCK_MULTI;

    buf_cursor = alloc_bytes;
    for (i = 0; i < display->buf_count; i++) {
        block->buffers[i] = buf_cursor;
        buf_cursor += aligned_size;
    }

    block->current_buf = block->buffers[display->buf_index];
    return Core_MemFromPtr(&block->current_buf).s32_val;
}

void CoreObj_Leaf_0022(void *ptr) {
    u8 *hdr_ptr = Core_MemFromPtr(ptr).bytes - sizeof(CoreHeapBlock);
    CoreHeapBlock *block = Core_MemFromPtr(hdr_ptr).heap_block;
    block->status = 0;
}

void CoreObj_Leaf_0023(void *ptr) {
    u8 *hdr_ptr = Core_MemFromPtr(ptr).bytes - sizeof(CoreHeapBlock);
    CoreHeapBlock *block = Core_MemFromPtr(hdr_ptr).heap_block;
    block->status = 0;
}

void CoreObj_Leaf_0024(void) {
    CoreRefNode *cur = Core_MemFromPtr(&gWorkMem_0384).ref_node;
    CoreRefNode *end = Core_MemFromPtr(&gObjectKindCounts).ref_node;

    while (cur < end) {
        cur->data = NULL;
        cur++;
    }
}

void * CoreObj_Leaf_0025(void *data) {
    CoreRefNode *cur = Core_MemFromPtr(&gWorkMem_0384).ref_node;
    CoreRefNode *end = Core_MemFromPtr(&gObjectKindCounts).ref_node;

    while (cur < end) {
        if (cur->data == NULL) {
            cur->data = data;
            cur->next = NULL;
            return cur;
        }
        cur++;
    }

    return NULL;
}

void CoreObj_Step_0026(void *head_ptr, void *data) {
    CoreRefNode **head = head_ptr;
    CoreRefNode *node = CoreObj_Leaf_0025(data);

    if (node != NULL) {
        node->next = *head;
        *head = node;
    }
}
