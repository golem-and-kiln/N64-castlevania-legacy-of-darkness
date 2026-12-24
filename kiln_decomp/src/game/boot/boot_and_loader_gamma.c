/* Character/stage overlay loaders, play-time clock, and Controller Pak save utilities. */
#include "game_api.h"
#include "boot/boot_and_loader_gamma.h"

void Boot_Step_0077(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    CvlOverlayRomRange rom_entry;
    void *raw_table = gStaticData_0061;
    BootNodeHandler *handlers = raw_table;
    void *raw_load = Archive_Step_0065;
    BootArchiveLoadFn load_overlay = raw_load;
    void *raw_init = CoreObj_Leaf_0039;
    BootStateStackInitFn init_state_stack = raw_init;
    s32 slot;

    gGameState.state_field_06F0 = 0;
    gGameState.state_field_06F4 = 0;
    gGameState.state_field_0700 = 0;
    gGameState.state_field_0704 = 0;
    gGameState.state_field_0708 = 0;
    gGameState.state_field_070C = 0;
    gGameState.state_field_0710 = 0;
    gGameState.state_field_0714 = 0;
    gGameState.state_field_0718 = 0;

    rom_entry = kCharOverlayRomTable[gGameState.char_overlay_index];
    if (rom_entry.rom_start != 0) {
        load_overlay(
            gPiDmaQueue,
            gWorkMem_0464,
            rom_entry.rom_start,
            gWorkMem_0497,
            rom_entry.rom_end - rom_entry.rom_start,
            0
        );
    } else {
        gGameState.char_overlay_load_misses++;
    }

    init_state_stack(node->state_stack, &node->state_depth);
    slot = node->state_depth * 2;
    node->state_stack[slot]++;
    handlers[node->state_stack[slot + 1]](node);
}

void Boot_Math_0078(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    void *raw_ids = gStaticData_0062;
    const s16 *obj_ids = raw_ids;
    void *raw_slot = &gGameState.state_field_291C;
    void **node_slot = raw_slot;

    if (gGameState.char_overlay_load_misses != 0) {
        *node_slot = CoreObj_Step_0054(NULL, obj_ids[gGameState.char_overlay_index]);
        gGameState.state_field_2AF8 = -1;
        CoreObj_Leaf_0010(gWorkMem_0119, 0x188);
        CoreObj_Leaf_0010(gWorkMem_0124, 0x188);
        CoreObj_Leaf_0010(gWorkMem_0133, 0x188);
        CoreObj_Leaf_0010(gWorkMem_0134, 0x188);
        CoreObj_Leaf_0010(gWorkMem_0135, 0x188);
        CoreObj_Leaf_0010(gWorkMem_0141, 0x60);
        kFloatConst_0002 = 0.0f;
        gWorkMem_0142 = 0;
        CoreObj_Step_0071(*node_slot);
        node->callback(node);
    }
}

void Boot_Leaf_0079(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    void *raw_table = gStaticData_0063;
    BootNodeHandler *handlers = raw_table;
    s16 depth = node->state_depth + 1;
    s32 slot = depth * 2;

    node->state_depth = depth;
    node->state_stack[slot]++;
    handlers[node->state_stack[slot + 1]](node);
    node->state_depth--;
}

void Boot_Leaf_0080(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    void *raw_table = gStaticData_0063;
    BootNodeHandler *handlers = raw_table;
    void *raw_init = CoreObj_Leaf_0039;
    BootStateStackInitFn init_state_stack = raw_init;
    s32 slot;

    gGameState.stage_overlay_index = gGameState.state_field_2BB8;
    gGameState.state_field_28D2 = gGameState.state_field_2BBA;
    init_state_stack(node->state_stack, &node->state_depth);
    slot = node->state_depth * 2;
    node->state_stack[slot]++;
    handlers[node->state_stack[slot + 1]](node);
}

void Boot_Step_0081(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    void *raw_table = gStaticData_0063;
    BootNodeHandler *handlers = raw_table;
    void *raw_init = CoreObj_Leaf_0039;
    BootStateStackInitFn init_state_stack = raw_init;
    void *raw_check = CoreObj_Leaf_0106;
    BootSaveFlagCheckFn check_flag = raw_check;
    void *raw_stage = Archive_Step_0228;
    BootArchiveStageFn load_stage_data = raw_stage;
    s32 slot;

    if ((gGameState.state_field_2BC8 == 0) && (gGameState.state_field_2BCC == 0)) {
        switch (gGameState.stage_overlay_index) {
        case BOOT_STAGE_OVERLAY_1:
            if ((gGameState.char_overlay_index == 3)
                || (check_flag(gWorkMem_0431, 0x52) == 0)
                || (check_flag(gWorkMem_0431, 0x53) == 0)) {
                Boot_Leaf_0052();
            }
            break;
        case BOOT_STAGE_OVERLAY_2:
            if (gGameState.char_overlay_index == 3) {
                if ((u16)gGameState.state_field_2904 != 0x82) {
                    gGameState.state_field_2904 = 9;
                    load_stage_data(9, 2);
                } else {
                    Boot_Leaf_0052();
                }
            } else if ((check_flag(gWorkMem_0431, 0x52) == 0)
                || (check_flag(gWorkMem_0431, 0x53) == 0)) {
                Boot_Leaf_0052();
            }
            break;
        default:
            Boot_Leaf_0052();
            break;
        }
    }

    init_state_stack(node->state_stack, &node->state_depth);
    slot = node->state_depth * 2;
    node->state_stack[slot]++;
    handlers[node->state_stack[slot + 1]](node);
}

void Boot_Step_0082(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    CvlOverlayRomRange rom_entry;
    void *raw_table = gStaticData_0063;
    BootNodeHandler *handlers = raw_table;
    void *raw_load = Archive_Step_0065;
    BootArchiveLoadFn load_overlay = raw_load;
    void *raw_init = CoreObj_Leaf_0039;
    BootStateStackInitFn init_state_stack = raw_init;
    s32 slot;

    rom_entry = kStageOverlayRomTable[gGameState.stage_overlay_index];
    if (rom_entry.rom_start != 0) {
        load_overlay(
            gPiDmaQueue,
            gWorkMem_0476,
            rom_entry.rom_start,
            gWorkMem_0525,
            rom_entry.rom_end - rom_entry.rom_start,
            0
        );
    } else {
        gGameState.stage_overlay_load_misses++;
    }

    init_state_stack(node->state_stack, &node->state_depth);
    slot = node->state_depth * 2;
    node->state_stack[slot]++;
    handlers[node->state_stack[slot + 1]](node);
}

void Boot_Step_0083(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    void *raw_loaded = gWorkMem_0476;
    s32 *loaded_header = raw_loaded;
    void *raw_pool = gWorkMem_0186;
    BootParticlePool *pool = raw_pool;
    void *raw_pool_slot = &gWorkMem_0192;
    BootParticlePool **pool_slot = raw_pool_slot;
    void *raw_node_slot = &gGameState.state_field_2924;
    void **node_slot = raw_node_slot;
    void *raw_obj_slot = &gWorkMem_0452;
    void **obj_slot = raw_obj_slot;

    if (*loaded_header != 0) {
        *node_slot = ObjectNode_CreateChild(NULL, 0x1AB);
        CoreObj_Leaf_0010(gWorkMem_0186, 0x1A4);
        CoreObj_Leaf_0010(gWorkMem_0197, 0x28);
        *pool_slot = pool;
        pool->mode = 6;
        (*pool_slot)->primary_ptr = (*pool_slot)->primary_buf;
        (*pool_slot)->secondary_ptr = (*pool_slot)->secondary_buf;
        GfxVfx_Step_0067();
        gWorkMem_0185 = 0;
        CoreObj_Step_0071(*obj_slot);
        node->callback(node);
    }
}

void Boot_Leaf_0084(void) {
    u16 next_ticks;
    s32 total_ticks;

    if (((gGameState.state_field_2908 & 0x200) == 0)
        && ((gGameState.state_field_2908 & 0x40) == 0)
        && (gGameState.state_field_2BC8 == 0)) {
        next_ticks = (u16)gGameState.state_field_2866 + 1000;
        total_ticks = next_ticks;
        gGameState.state_field_2868++;
        gGameState.state_field_2866 = next_ticks;

        if (total_ticks >= 600) {
            gGameState.state_field_2864 += total_ticks / 600;
            gGameState.state_field_2866 = total_ticks % 600;
            if (gGameState.state_field_2864 >= 60) {
                gGameState.state_field_2864 -= 60;
                gGameState.state_field_2862++;
                if (gGameState.state_field_2862 >= 60) {
                    gGameState.state_field_2862 = 0;
                    gGameState.state_field_2860++;
                    if (gGameState.state_field_2860 >= 24) {
                        gGameState.state_field_2860 = 0;
                        gGameState.state_field_285E++;
                        if (gGameState.state_field_285E >= 7) {
                            gGameState.state_field_285E = 0;
                            gGameState.state_field_285C++;
                        }
                    }
                }
            }
        }
    }
}

void Boot_Leaf_0085(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    void *raw_table = gStaticData_0064;
    BootNodeHandler *handlers = raw_table;
    s16 depth = node->state_depth + 1;
    s32 slot = depth * 2;

    node->state_depth = depth;
    node->state_stack[slot]++;
    handlers[node->state_stack[slot + 1]](node);
    node->state_depth--;
}

void Boot_Step_0086(void) {
    void *raw_prep = InputSave_Step_0010;
    BootPakPrepareFn prepare_pak = raw_prep;
    void *raw_err = InputSave_Step_0001;
    BootPakErrorFn map_error = raw_err;

    map_error(prepare_pak(0));
}

void Boot_Step_0087(void) {
    void *raw_prep = InputSave_Step_0010;
    BootPakPrepareFn prepare_pak = raw_prep;
    void *raw_err = InputSave_Step_0001;
    BootPakErrorFn map_error = raw_err;

    map_error(prepare_pak(0));
}

u32 Boot_Step_0088(void) {
    void *raw_open = InputSave_Step_0011;
    BootPakOpenFn open_pak_file = raw_open;
    void *raw_err = InputSave_Step_0001;
    BootPakErrorFn map_error = raw_err;
    void *raw_write = InputSave_Step_0018;
    BootPakIoFn write_pak = raw_write;
    u32 file_handle = 0;
    s32 status;
    s32 offset;
    u32 error_mask = 0;
    s32 i;

    status = open_pak_file(0, gStaticData_0065, 0x1100, &file_handle);
    if (status != 0) {
        return (u32)map_error(status);
    }

    for (i = 0; i < 0x400; i++) {
        gWorkMem_0088[i] = 0;
    }

    for (offset = 0; offset != 0x1000; offset += 0x400) {
        status = write_pak(0, file_handle, offset, 0x400, gWorkMem_0088);
        if (status != 0) {
            error_mask |= (1U << status);
        }
    }

    InputSave_Step_0005();
    return error_mask;
}

void Boot_Step_0089(u8 slot) {
    void *raw_find = ControllerPak_FindFile;
    BootPakFindFn find_file = raw_find;
    void *raw_write = InputSave_Step_0018;
    BootPakIoFn write_pak = raw_write;
    u32 file_handle = 0;

    Boot_Leaf_0101(BOOT_SAVE_COPY_WORK_TO_PRIMARY);
    Boot_Step_0100();
    if (find_file(0, gStaticData_0065, &file_handle) != 0) {
        return;
    }
    write_pak(0, file_handle, (s32)slot << 10, 0x400, gWorkMem_0084);
}

s32 Boot_Step_0090(u8 slot) {
    void *raw_find = ControllerPak_FindFile;
    BootPakFindFn find_file = raw_find;
    void *raw_read = InputSave_Step_0017;
    BootPakIoFn read_pak = raw_read;
    u32 file_handle = 0;
    s32 status;
    s32 mismatch_count = 0;
    s32 i;

    status = find_file(0, gStaticData_0065, &file_handle);
    if (status != 0) {
        return status;
    }

    Boot_Leaf_0101(BOOT_SAVE_COPY_PRIMARY_TO_VERIFY);
    read_pak(0, file_handle, (s32)slot << 10, 0x400, gWorkMem_0088);
    Boot_Leaf_0101(BOOT_SAVE_COPY_WORK_TO_PRIMARY);

    for (i = 0; i < 0x164; i++) {
        if (gWorkMem_0084[i] != gWorkMem_0088[i]) {
            mismatch_count++;
        }
    }

    return (mismatch_count != 0) ? 0x100000 : 0;
}

void Boot_Step_0091(u8 slot) {
    void *raw_find = ControllerPak_FindFile;
    BootPakFindFn find_file = raw_find;
    void *raw_err = InputSave_Step_0001;
    BootPakErrorFn map_error = raw_err;
    void *raw_read = InputSave_Step_0017;
    BootPakIoFn read_pak = raw_read;
    u32 file_handle = 0;
    s32 status;

    status = find_file(0, gStaticData_0065, &file_handle);
    if (status != 0) {
        map_error(status);
        return;
    }

    status = read_pak(0, file_handle, (s32)slot << 10, 0x400, gWorkMem_0084);
    map_error(status);
}

s32 Boot_Step_0092(s32 save_slot, u8 backup_slot) {
    /* Boot_Step_0091 and Boot_Step_0089 have void prototypes in game_api.h. */
    Boot_Step_0091((u8)(save_slot & 0xFF));
    Boot_Step_0093();
    Boot_Step_0089(backup_slot);
    return Boot_Step_0090(backup_slot);
}

void Boot_Step_0093(void) {
    s16 saved_slot_c = 0;
    s16 saved_slot_e = 0;

    if (gStaticData_0445 != 0) {
        saved_slot_c = gGameState.state_field_286C;
    }
    if (gStaticData_0446 != 0) {
        saved_slot_e = gGameState.state_field_286E;
    }

    Boot_Leaf_0101(BOOT_SAVE_COPY_PRIMARY_TO_WORK);

    if (gStaticData_0445 != 0) {
        gGameState.state_field_286C = saved_slot_c;
    }
    if (gStaticData_0446 != 0) {
        gGameState.state_field_286E = saved_slot_e;
    }

    if (gGameState.state_field_286E == 1) {
        Archive_Step_0184(6);
        return;
    }
    Archive_Step_0184(5);
}

s32 Boot_Step_0094(u8 unused_slot) {
    void *raw_buf = gWorkMem_0084;
    BootAndLoaderBootSaveBuffer *save_buf = raw_buf;
    s32 checksum_sum;
    s32 checksum_xor;

    (void)unused_slot;
    checksum_sum = Boot_Leaf_0098(gWorkMem_0084);
    checksum_xor = Boot_Leaf_0099(gWorkMem_0084);
    if ((checksum_sum == save_buf->checksum_sum) && (checksum_xor == save_buf->checksum_xor)) {
        return 0;
    }
    return 0x80000;
}

void Boot_Step_0095(u8 slot) {
    void *raw_find = ControllerPak_FindFile;
    BootPakFindFn find_file = raw_find;
    void *raw_err = InputSave_Step_0001;
    BootPakErrorFn map_error = raw_err;
    void *raw_write = InputSave_Step_0018;
    BootPakIoFn write_pak = raw_write;
    u32 file_handle = 0;
    s32 status;

    CoreObj_Leaf_0010(gWorkMem_0084, 0x400);
    status = find_file(0, gStaticData_0065, &file_handle);
    if (status != 0) {
        map_error(status);
        return;
    }

    status = write_pak(0, file_handle, (s32)slot << 10, 0x400, gWorkMem_0084);
    map_error(status);
}

u32 Boot_Step_0096(s32 port) {
    void *raw_find = ControllerPak_FindFile;
    BootPakFindFn find_file = raw_find;
    void *raw_err = InputSave_Step_0001;
    BootPakErrorFn map_error = raw_err;
    u32 file_handle = 0;
    s32 status;

    status = find_file((u8)(port & 0xFF), gStaticData_0065, &file_handle);
    if (status == 0) {
        return file_handle;
    }
    return (u32)map_error(status);
}

s32 Boot_Step_0097(void) {
    u32 packed_status;

    InputSave_Step_0008(gControllerState);
    packed_status = ((u32)gControllerState[3] << 24)
        | ((u32)gControllerState[7] << 16)
        | ((u32)gControllerState[11] << 8)
        | (u32)gControllerState[15];
    return (s32)packed_status;
}

s32 Boot_Leaf_0098(void *buffer) {
    u8 *bytes = buffer;
    s32 sum = 0;
    s32 i;

    for (i = 0; i < 0x164; i++) {
        sum += bytes[i];
    }
    return sum;
}

s32 Boot_Leaf_0099(void *buffer) {
    s32 *words = buffer;
    s32 xor_acc = words[0];
    s32 i;

    for (i = 1; i < 0x59; i++) {
        xor_acc ^= words[i];
    }
    return xor_acc;
}

u32 Boot_Step_0100(void) {
    gWorkMem_0086 = (u32)Boot_Leaf_0098(gWorkMem_0431);
    gWorkMem_0087 = (u32)Boot_Leaf_0099(gWorkMem_0431);
    return 0;
}

void Boot_Leaf_0101(s32 copy_mode) {
    u8 *src = NULL;
    u8 *dst = NULL;
    s32 i;

    switch (copy_mode & 0xFF) {
    case BOOT_SAVE_COPY_WORK_TO_PRIMARY:
        src = gWorkMem_0431;
        dst = gWorkMem_0084;
        break;
    case BOOT_SAVE_COPY_PRIMARY_TO_WORK:
        src = gWorkMem_0084;
        dst = gWorkMem_0431;
        break;
    case BOOT_SAVE_COPY_PRIMARY_TO_VERIFY:
        src = gWorkMem_0084;
        dst = gWorkMem_0088;
        break;
    case BOOT_SAVE_COPY_VERIFY_TO_PRIMARY:
        src = gWorkMem_0088;
        dst = gWorkMem_0084;
        break;
    default:
        return;
    }

    for (i = 0; i < 0x164; i++) {
        dst[i] = src[i];
    }
}

s32 Boot_Leaf_0102(void *entries_ptr, s32 unused_arg) {
    u16 *entries = entries_ptr;
    s32 count = 0;

    (void)unused_arg;
    while (entries[count] != 0) {
        count++;
    }
    return count;
}
