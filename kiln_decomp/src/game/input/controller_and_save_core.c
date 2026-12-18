/* Controller port polling, Controller Pak file I/O, and debug output helpers. */

#include "game_api.h"
#include "input/controller_and_save_core.h"

/* Translate libultra PFS error codes to game save status bitmasks. */
static s32 map_pfs_error_to_status(s32 err_code) {
    if (err_code == CVL_PFS_ERR_ID_FATAL) {
        InputSave_Step_0010(0);
        err_code = InputSave_Step_0019(0);
    }

    switch (err_code) {
        case CVL_PFS_ERR_NOPACK:
            return 0x20000000;
        case CVL_PFS_ERR_NEW_PACK:
            return 0x10000000;
        case CVL_PFS_ERR_CODE_3:
            return 0x04000000;
        case CVL_PFS_ERR_CODE_5:
            return 0x00040000;
        case CVL_PFS_ERR_CODE_7:
        case CVL_PFS_ERR_CODE_8:
            return 0x08000000;
        case CVL_PFS_ERR_ID_FATAL:
            return 0x02000000;
        case CVL_PFS_ERR_DEVICE:
            return 0x01000000;
        default:
            return err_code;
    }
}

/* Query controller status flags and return non-zero on SI failure. */
static s32 query_pak_presence(u8 *status_flags) {
    SdkHelperMqPtrU8Fn fn = __osSdkHelper_064;
    return fn(gWorkMem_0064, status_flags);
}

/* Locate a Controller Pak note on the given port and return PFS status. */
static s32 find_pak_file_status(u8 port, void *note_desc, s32 *file_no_out) {
    ControllerPakNoteDesc *desc = note_desc;
    void *paks_raw = gControllerPakFiles;
    ControllerPakHandle *paks = paks_raw;

    if (gControllerPakStatus[port] == 0) {
        return osPfsFindFile(&paks[port], desc->company_code, desc->game_code,
                             desc->game_name, desc->ext_name, file_no_out);
    }
    return Controller_GetPortStatusCode(port);
}

/* Read (write_flag == 0) or write (write_flag == 1) a Controller Pak file. */
static s32 transfer_pak_file(u8 port, s32 file_no, u8 write_flag, s32 offset, s32 size, void *buffer) {
    void *paks_raw = gControllerPakFiles;
    ControllerPakHandle *paks = paks_raw;
    SdkHelperPfsRwFn rw_fn = __osSdkHelper_052;

    if (gControllerPakStatus[port] == 0) {
        return rw_fn(&paks[port], file_no, write_flag, offset, size, buffer);
    }
    return Controller_GetPortStatusCode(port);
}

s32 InputSave_Step_0001(void) {
    return map_pfs_error_to_status(0);
}

u32 InputSave_Step_0002(s32 mode_arg, s32 op_arg) {
    u32 op = (u32)op_arg & 0xFFU;
    u32 mode = (u32)mode_arg & 0xFFU;
    u8 status_flags = 0;
    s32 file_no = 0;
    s32 err;

    if ((op != 1U) && (op != 2U)) {
        return 0x4000U;
    }
    if (mode != 1U) {
        return mode;
    }

    if (query_pak_presence(&status_flags) != 0) {
        return 0x40000000U;
    }
    if ((status_flags & 1U) == 0U) {
        return 0x20000000U;
    }

    err = find_pak_file_status(0U, gStaticData_0065, &file_no);
    if (err != 0) {
        return (u32)map_pfs_error_to_status(err);
    }

    if (op == 2U) {
        err = transfer_pak_file(0U, file_no, 0U, SAVE_PAK_DATA_OFFSET, SAVE_PAK_HEADER_SIZE, gWorkMem_0091);
    } else {
        err = transfer_pak_file(0U, file_no, 1U, SAVE_PAK_DATA_OFFSET, SAVE_PAK_WRITE_SIZE, gWorkMem_0091);
    }

    if (err != 0) {
        return (u32)map_pfs_error_to_status(err);
    }
    return 0U;
}

u32 InputSave_Step_0003(void) {
    s32 file_no = 0;
    u32 block_addr;
    SaveHeaderBuffer *save_buf = NULL;
    s32 err;
    s32 mismatches = 0;
    u32 idx;

    err = find_pak_file_status(0U, gStaticData_0065, &file_no);
    if (err != 0) {
        return (u32)map_pfs_error_to_status(err);
    }

    block_addr = CoreObj_Step_0018(0, 4U);
    memcpy(&save_buf, &block_addr, sizeof(block_addr));

    err = transfer_pak_file(0U, file_no, 0U, SAVE_PAK_DATA_OFFSET, SAVE_PAK_HEADER_SIZE, save_buf);
    if (err != 0) {
        CoreObj_Leaf_0022(save_buf);
        return (u32)map_pfs_error_to_status(err);
    }

    for (idx = 0U; idx < SAVE_HEADER_VERSION_LEN; idx++) {
        if (save_buf->version_str[idx] != kSaveFormatVersionStr[idx]) {
            mismatches++;
        }
    }

    CoreObj_Leaf_0022(save_buf);
    if (mismatches != 0) {
        return 0x1000U;
    }
    return 0U;
}

s32 InputSave_Leaf_0004(void *dst, void *src) {
    u8 *dst_bytes = dst;
    u8 *src_bytes = src;
    s32 len = 0;
    u8 ch = *src_bytes;

    *dst_bytes = ch;
    while (ch != 0U) {
        src_bytes++;
        dst_bytes++;
        len++;
        ch = *src_bytes;
        *dst_bytes = ch;
    }
    return len;
}

u32 InputSave_Step_0005(void) {
    SaveHeaderBuffer save_buf;
    u8 status_flags = 0;
    s32 file_no = 0;
    s32 err;

    InputSave_Leaf_0004(save_buf.version_str, kSaveFormatVersionStr);
    if (query_pak_presence(&status_flags) != 0) {
        return 0x40000000U;
    }
    if ((status_flags & 1U) == 0U) {
        return 0x20000000U;
    }

    err = find_pak_file_status(0U, gStaticData_0065, &file_no);
    if (err != 0) {
        return (u32)map_pfs_error_to_status(err);
    }

    err = transfer_pak_file(0U, file_no, 1U, SAVE_PAK_DATA_OFFSET, SAVE_PAK_HEADER_SIZE, &save_buf);
    if (err != 0) {
        return (u32)map_pfs_error_to_status(err);
    }
    return 0U;
}

void InputSave_Leaf_0006(s32 base_val, s32 step_arg, u32 count) {
    s32 acc = base_val;
    s32 limit = step_arg & 0xFF;
    s32 phase = 0;
    u32 idx = 0U;

    if (count == 0U) {
        return;
    }

    do {
        phase++;
        idx++;
        if (phase >= limit) {
            acc += limit;
            phase = 0;
        }
    } while (idx < count);
    (void)acc;
}

void InputSave_Step_0007(void) {
    SdkHelperMqPtrS32Fn init_fn = __osSdkHelper_061;
    init_fn(gWorkMem_0064, gWorkMem_0083, 0);
}

void InputSave_Step_0008(void *status_buf) {
    ControllerPakDeviceStatus *ports = status_buf;
    SdkHelper2PtrFn start_query_fn = __osSdkHelper_120;
    SdkHelper1PtrFn get_query_fn = __osSdkHelper_121;
    s32 port;

    start_query_fn(gWorkMem_0064, status_buf);
    osSendMesg(gWorkMem_0064, NULL, 1);
    get_query_fn(status_buf);

    for (port = 0; port < CONT_PAK_PORT_COUNT; port++) {
        gControllerPakStatus[port] = (ports[port].status & 1U) ? 0U : 1U;
    }
}

void InputSave_Step_0009(void) {
    void *state_raw = gControllerState;
    ControllerPakDeviceStatus *ports = state_raw;
    void *paks_raw = gControllerPakFiles;
    ControllerPakHandle *paks = paks_raw;
    SdkHelperMqPtrS32Fn init_pak_fn = __osSdkHelper_166;
    s32 port;

    for (port = 0; port < CONT_PAK_PORT_COUNT; port++) {
        if ((ports[port].status & 1U) != 0U) {
            init_pak_fn(gWorkMem_0064, &paks[port], port);
            gControllerPakStatus[port] = 0U;
        } else {
            gControllerPakStatus[port] = 1U;
        }
    }
}

void InputSave_Step_0010(s32 port_arg) {
    u32 port = (u32)port_arg & 0xFFU;
    void *paks_raw = gControllerPakFiles;
    ControllerPakHandle *paks = paks_raw;
    SdkHelperMqPtrS32Fn init_pak_fn = __osSdkHelper_166;

    if ((gControllerPorts[port].status & 1U) != 0U) {
        gControllerPakStatus[port] = 0U;
        init_pak_fn(gWorkMem_0064, &paks[port], (s32)port);
    } else {
        gControllerPakStatus[port] = 1U;
        Controller_GetPortStatusCode((u8)port);
    }
}

void InputSave_Step_0011(u8 port, void *note_desc, s32 block_len, void *file_no_out) {
    ControllerPakNoteDesc *desc = note_desc;
    void *paks_raw = gControllerPakFiles;
    ControllerPakHandle *paks = paks_raw;
    SdkHelperPfsAllocFn alloc_fn = __osSdkHelper_062;

    if (gControllerPakStatus[port] == 0U) {
        alloc_fn(&paks[port], desc->company_code, desc->game_code,
                 desc->game_name, desc->ext_name, block_len, file_no_out);
        return;
    }
    Controller_GetPortStatusCode(port);
}

void InputSave_Step_0012(u8 port, void *note_desc) {
    ControllerPakNoteDesc *desc = note_desc;
    void *paks_raw = gControllerPakFiles;
    ControllerPakHandle *paks = paks_raw;
    SdkHelperPfsDelFn del_fn = __osSdkHelper_155;

    if (gControllerPakStatus[port] == 0U) {
        del_fn(&paks[port], desc->company_code, desc->game_code,
               desc->game_name, desc->ext_name);
        return;
    }
    Controller_GetPortStatusCode(port);
}

void ControllerPak_FindFile(u8 port, void *note_desc, void *file_no_out) {
    find_pak_file_status(port, note_desc, file_no_out);
}

/* Run a single-handle Controller Pak helper if the port pak is active. */
static void dispatch_pak_helper(s32 port_arg, SdkHelper1PtrFn pak_fn) {
    u32 port = (u32)port_arg & 0xFFU;
    void *paks_raw = gControllerPakFiles;
    ControllerPakHandle *paks = paks_raw;

    if (gControllerPakStatus[port] == 0U) {
        pak_fn(&paks[port]);
        return;
    }
    Controller_GetPortStatusCode((u8)port);
}

/* Copy a Controller Pak handle slot between active and backup tables. */
static void copy_pak_handle_slot(s32 port_arg, void *src_raw, void *dst_raw) {
    u32 port = (u32)port_arg & 0xFFU;
    ControllerPakHandle *src = src_raw;
    ControllerPakHandle *dst = dst_raw;

    dst[port] = src[port];
}

void InputSave_Step_0013(s32 port_arg) {
    dispatch_pak_helper(port_arg, __osSdkHelper_165);
}

void InputSave_Step_0014(s32 port_arg) {
    dispatch_pak_helper(port_arg, __osSdkHelper_163);
}

void InputSave_Step_0015(s32 port_arg) {
    dispatch_pak_helper(port_arg, __osSdkHelper_001);
}

void InputSave_Step_0016(void *status_flags) {
    query_pak_presence(status_flags);
}

void InputSave_Step_0017(u8 port, u32 offset, s32 size, s32 reserved) {
    (void)reserved;
    transfer_pak_file(port, 0, 0U, (s32)offset, size, NULL);
}

void InputSave_Step_0018(u8 port, u32 offset, s32 size, s32 reserved) {
    (void)reserved;
    transfer_pak_file(port, 0, 1U, (s32)offset, size, NULL);
}

s32 InputSave_Step_0019(s32 port_arg) {
    u32 port = (u32)port_arg & 0xFFU;
    void *paks_raw = gControllerPakFiles;
    ControllerPakHandle *paks = paks_raw;
    SdkHelperMqPtrS32Fn check_plug_fn = __osSdkHelper_061;

    if (gControllerPakStatus[port] == 0U) {
        if (check_plug_fn(gWorkMem_0064, &paks[port], (s32)port) == 0) {
            return CVL_PFS_ERR_DEVICE;
        }
        InputSave_Step_0010(0);
        return CVL_PFS_ERR_ID_FATAL;
    }
    return Controller_GetPortStatusCode((u8)port);
}

s32 Controller_GetPortStatusCode(u8 port) {
    s32 status_code = 1;

    InputSave_Step_0008(gControllerState);
    if ((gControllerPorts[port].status & 1U) != 0U) {
        status_code = 2;
    }
    return status_code;
}

void InputSave_Leaf_0020(s32 port_arg) {
    copy_pak_handle_slot(port_arg, gControllerPakFiles, gWorkMem_0092);
}

void InputSave_Leaf_0021(s32 port_arg) {
    copy_pak_handle_slot(port_arg, gWorkMem_0092, gControllerPakFiles);
}

void InputSave_Step_0022(s32 port_arg) {
    u32 port = (u32)port_arg & 0xFFU;
    void *paks_raw = gControllerPakFiles;
    ControllerPakHandle *paks = paks_raw;
    SdkHelperPtrS32Fn pak_fn = __osSdkHelper_129;

    pak_fn(&paks[port], (s32)port);
}

void InputSave_Step_0023(void) {
    SdkHelperPiWriteIoFn pi_write_fn = __osSdkHelper_172;

    pi_write_fn(ISVIEWER_READ_PTR_ADDR, 0U);
    pi_write_fn(ISVIEWER_WRITE_PTR_ADDR, 0U);
    pi_write_fn(ISVIEWER_BASE_ADDR, ISVIEWER_MAGIC_ID);
}

void InputSave_Step_0024(void *fmt, void *first_arg, s32 second_arg, s32 third_arg) {
    DebugPrintfArgs args;
    SdkPutfldFn putfld_fn = _Putfld;

    args.first_arg = first_arg;
    args.second_arg = second_arg;
    args.third_arg = third_arg;
    putfld_fn(InputSave_Step_0027, NULL, fmt, &args);
}
