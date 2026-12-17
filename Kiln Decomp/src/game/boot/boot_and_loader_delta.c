/* Controller Pak save/load helpers, text glyph conversion, and zlib allocator shims. */

#include "game_api.h"
#include "boot/boot_and_loader_delta.h"

#define BOOT_SAVE_COPY_SIZE     0x164U
#define BOOT_SAVE_SECTOR_SIZE   0x400
#define BOOT_SAVE_SLOT_COUNT    4

#define BOOT_PAK_ERR_NOT_READY  0x20000000U
#define BOOT_PAK_ERR_BAD_DATA   0x100000U

#define BOOT_PAK_STAT_ALT_1     0x80000
#define BOOT_PAK_STAT_ALT_2     0x100000
#define BOOT_PAK_STAT_ALT_3     0x400000
#define BOOT_PAK_STAT_ALT_4     0x800000

void *Boot_Leaf_0103(void *str) {
    u16 *cursor = str;
    u16 ch = *cursor;

    while (ch != 0) {
        if (ch < 0x100U && ch >= 0x20U) {
            *cursor = (u16)(ch - 0x20U);
        } else if (ch == 0xAU) {
            *cursor = 0xB600U;
        } else {
            *cursor = ch;
        }
        cursor++;
        ch = *cursor;
    }

    return cursor;
}

u32 Boot_Step_0104(void) {
    u32 status = Boot_Step_0096(0);
    void *save_raw = &gWorkMem_0084;
    BootSaveBuffer *save_buf = save_raw;
    void *slots_raw = &gWorkMem_0090;
    BootSaveSlotSummary *slots = slots_raw;
    s32 slot;

    if ((status >> 9) != 0) {
        return status;
    }

    for (slot = 0; slot < BOOT_SAVE_SLOT_COUNT; slot++) {
        s32 pak_result = 0;
        s32 mode = 0;

        /* TODO: Boot_Step_0091 returns s32 status in ASM, but game_api.h declares it void. */
        Boot_Step_0091((u8)slot);

        if (pak_result != 0) {
            if (pak_result == BOOT_PAK_STAT_ALT_1 ||
                pak_result == BOOT_PAK_STAT_ALT_2 ||
                pak_result == BOOT_PAK_STAT_ALT_3 ||
                pak_result == BOOT_PAK_STAT_ALT_4) {
                mode = 1;
            } else {
                mode = 2;
            }
        }

        if (mode == 2) {
            break;
        }

        if (mode == 0) {
            slots[slot].char_overlay_index = save_buf->char_overlay_index;
            slots[slot].gold = save_buf->gold;
            slots[slot].stage_overlay_index = save_buf->stage_overlay_index;
            slots[slot].room_index = save_buf->room_index;
            slots[slot].checksum_xor = save_buf->checksum_xor;
            slots[slot].checksum_sum = save_buf->checksum_sum;
            slots[slot].stage_param = save_buf->stage_param;
            slots[slot].difficulty_flags = save_buf->difficulty_flags;
        } else {
            slots[slot].char_overlay_index = 0;
            slots[slot].gold = 0;
            slots[slot].stage_overlay_index = 0;
            slots[slot].room_index = 0;
            slots[slot].checksum_xor = 0;
            slots[slot].checksum_sum = 0;
            slots[slot].stage_param = 0;
            slots[slot].difficulty_flags = 0;
        }
    }

    return 0;
}

void Boot_Step_0105(u8 slot) {
    u8 pak_status = 0;
    u32 file_no = 0;

    if (slot >= BOOT_SAVE_SLOT_COUNT) {
        return;
    }

    /*
     * TODO: InputSave_Step_0016, ControllerPak_FindFile, InputSave_Step_0017,
     * and InputSave_Step_0001 have narrower prototypes in game_api.h (void returns,
     * missing 5th buffer arg &gWorkMem_0084 on InputSave_Step_0017, and void arg on
     * InputSave_Step_0001), so error-code branches cannot be expressed until
     * game_api.h is updated.
     */
    InputSave_Step_0016(&pak_status);
    if ((pak_status & 1U) == 0) {
        return;
    }

    ControllerPak_FindFile(0, &gStaticData_0065, &file_no);
    InputSave_Step_0017(0, file_no, (s32)slot << 10, BOOT_SAVE_SECTOR_SIZE);
    Boot_Step_0094(slot);
}

void Boot_Step_0106(void) {
    CoreObj_Leaf_0011(&gWorkMem_0431, &gWorkMem_0085, BOOT_SAVE_COPY_SIZE);
}

void Boot_Step_0107(void) {
    void *flags_raw = &gWorkMem_0432;
    u32 *flags_ptr = flags_raw;
    s32 had_flag = (*flags_ptr & 1U) != 0;

    CoreObj_Leaf_0011(&gWorkMem_0085, &gWorkMem_0084, BOOT_SAVE_COPY_SIZE);
    Boot_Step_0093();
    if (had_flag) {
        gGameState.state_field_2858 |= 1;
    }
}

u32 Boot_Step_0108(u8 slot) {
    u32 init_status;
    u8 pak_status = 0;
    u32 file_no = 0;

    Boot_Leaf_0101(0);
    init_status = Boot_Step_0100();
    if (slot >= BOOT_SAVE_SLOT_COUNT) {
        return init_status;
    }

    /*
     * TODO: InputSave_Step_0016, ControllerPak_FindFile, InputSave_Step_0018,
     * and InputSave_Step_0001 have narrower prototypes in game_api.h (void returns,
     * missing 5th buffer arg &gWorkMem_0084 on InputSave_Step_0018, and void arg on
     * InputSave_Step_0001).
     */
    InputSave_Step_0016(&pak_status);
    if ((pak_status & 1U) == 0) {
        return BOOT_PAK_ERR_NOT_READY;
    }

    ControllerPak_FindFile(0, &gStaticData_0065, &file_no);
    InputSave_Step_0018(0, file_no, (s32)slot << 10, BOOT_SAVE_SECTOR_SIZE);

    if (Boot_Step_0090(slot) != 0) {
        return BOOT_PAK_ERR_BAD_DATA;
    }

    return 0;
}

s32 Boot_ZlibAlloc(void) {
    /*
     * TODO: In ASM this is zlib zalloc(opaque, items, size) forwarding
     * (items, size) to Boot_Step_0044 and returning the pointer; game_api.h
     * declares both Boot_ZlibAlloc(void) and Boot_ZlibFree(void) with no params.
     */
    if (Boot_Step_0044(0, 0) != NULL) {
        return 1;
    }
    return 0;
}

s32 Boot_ZlibFree(void) {
    /*
     * TODO: In ASM this is zlib zfree(opaque, addr) forwarding addr to
     * Boot_Step_0043(addr); game_api.h declares both with void params.
     */
    Boot_Step_0043();
    return 0;
}
