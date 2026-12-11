#ifndef INPUT_CONTROLLER_AND_SAVE_CORE_H
#define INPUT_CONTROLLER_AND_SAVE_CORE_H

#include "common.h"

/* IS-Viewer64 debug hardware register addresses and signature */
#define ISVIEWER_BASE_ADDR       0xB1FF0000U
#define ISVIEWER_WRITE_PTR_ADDR  0xB1FF0004U
#define ISVIEWER_READ_PTR_ADDR   0xB1FF0014U
#define ISVIEWER_MAGIC_ID        0x49533634U

/* Save format header and Controller Pak status codes */
#define SAVE_HEADER_OFFSET_BYTES 0x38U
#define SAVE_HEADER_VERSION_LEN  0x20U
#define SAVE_PAK_DATA_OFFSET     0x1000
#define SAVE_PAK_HEADER_SIZE     0x400
#define SAVE_PAK_WRITE_SIZE      0x100

#define CONT_PAK_PORT_COUNT      4

/* Controller Pak error codes handled by status mapper */
enum CvlPfsErrorCode {
    CVL_PFS_ERR_NOPACK   = 1,  /* Maps to 0x20000000 (no pak / unplugged) */
    CVL_PFS_ERR_NEW_PACK = 2,  /* Maps to 0x10000000 (new pak / plugged) */
    CVL_PFS_ERR_CODE_3   = 3,  /* Maps to 0x04000000 */
    CVL_PFS_ERR_CODE_5   = 5,  /* Maps to 0x00040000 */
    CVL_PFS_ERR_CODE_7   = 7,  /* Maps to 0x08000000 */
    CVL_PFS_ERR_CODE_8   = 8,  /* Maps to 0x08000000 */
    CVL_PFS_ERR_ID_FATAL = 10, /* Re-initializes pak, maps to 0x02000000 */
    CVL_PFS_ERR_DEVICE   = 11  /* Plug check failed, maps to 0x01000000 */
};

/* Controller status entry (N64 OSContStatus layout) */
typedef struct ControllerPakDeviceStatus {
    u16 device_type;
    u8 status;
    u8 err_code;
} ControllerPakDeviceStatus;

/* Controller Pak file descriptor used by find/allocate/delete calls */
typedef struct ControllerPakNoteDesc {
    u32 flags;
    u32 game_code;
    u16 company_code;
    u8 ext_name[4];
    u8 game_name[18];
} ControllerPakNoteDesc;

/* Opaque 0x68-byte OSPfs controller pak handle */
typedef struct ControllerPakHandle {
    u32 words[0x1A];
} ControllerPakHandle;

/* Save data block containing version signature at offset 0x38 */
typedef struct SaveHeaderBuffer {
    u8 prefix[SAVE_HEADER_OFFSET_BYTES];
    u8 version_str[SAVE_HEADER_VERSION_LEN];
    u8 payload[SAVE_PAK_HEADER_SIZE - SAVE_HEADER_OFFSET_BYTES - SAVE_HEADER_VERSION_LEN];
} SaveHeaderBuffer;

/* Varargs capture block for formatted debug output */
typedef struct DebugPrintfArgs {
    void *first_arg;
    s32 second_arg;
    s32 third_arg;
} DebugPrintfArgs;

/* Typed function-pointer aliases for unprototyped libultra SDK helpers */
typedef s32 (*SdkHelper1PtrFn)(void *);
typedef s32 (*SdkHelper2PtrFn)(void *, void *);
typedef s32 (*SdkHelperMqPtrU8Fn)(void *, u8 *);
typedef s32 (*SdkHelperMqPtrS32Fn)(void *, void *, s32);
typedef s32 (*SdkHelperPtrS32Fn)(void *, s32);
typedef s32 (*SdkHelperPfsRwFn)(void *, s32, u32, s32, s32, void *);
typedef s32 (*SdkHelperPfsAllocFn)(void *, u32, u32, u8 *, u8 *, s32, void *);
typedef s32 (*SdkHelperPfsDelFn)(void *, u32, u32, u8 *, u8 *);
typedef s32 (*SdkHelperPiWriteIoFn)(u32, u32);
typedef s32 (*SdkPrintfCallbackFn)(s32, void *, s32);
typedef s32 (*SdkPutfldFn)(SdkPrintfCallbackFn, void *, void *, void *);

#endif /* INPUT_CONTROLLER_AND_SAVE_CORE_H */
