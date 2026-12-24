#ifndef BOOT_AND_LOADER_GAMMA_H
#define BOOT_AND_LOADER_GAMMA_H

#include "common.h"

/* Node state-machine dispatch handler */
typedef void (*BootNodeHandler)(void *node);

/* External call-site signatures where MIPS ABI differs from game_api.h */
typedef void *(*BootArchiveLoadFn)(u32 queue, void *work_buf, u32 rom_start, void *bss_buf, u32 rom_size, s32 flags);
typedef void (*BootStateStackInitFn)(void *state_stack, void *depth_ptr);
typedef s32 (*BootSaveFlagCheckFn)(void *save_buf, s32 flag_id);
typedef s32 (*BootArchiveStageFn)(u16 stage_id, s32 mode);
typedef s32 (*BootPakPrepareFn)(s32 mode);
typedef s32 (*BootPakErrorFn)(s32 error_code);
typedef s32 (*BootPakOpenFn)(u8 port, void *file_info, s32 size, void *handle_out);
typedef s32 (*BootPakFindFn)(u8 port, void *file_info, void *handle_out);
typedef s32 (*BootPakIoFn)(u8 port, u32 handle, s32 offset, s32 size, void *buffer);

/* Effect/particle work pool initialized during stage overlay setup */
typedef struct BootParticlePool {
    s32 mode;
    u8 primary_buf[0x180];
    void *primary_ptr;
    u8 secondary_buf[0x18];
    void *secondary_ptr;
} BootParticlePool;

/* Controller Pak 1024-byte save buffer with trailing sum/xor checksums */
typedef struct BootAndLoaderBootSaveBuffer {
    u8 payload[0x164];
    u8 extra_data[0x164];
    s32 checksum_sum;
    s32 checksum_xor;
    u8 tail_data[0x130];
} BootAndLoaderBootSaveBuffer;

/* Confirmed stage overlay indices handled specially in Boot_Step_0081 */
typedef enum BootStageOverlaySpecial {
    BOOT_STAGE_OVERLAY_1 = 1,
    BOOT_STAGE_OVERLAY_2 = 2
} BootStageOverlaySpecial;

/* Proven buffer-copy directions for the 0x164-byte save payload in Boot_Leaf_0101 */
typedef enum BootSaveCopyMode {
    BOOT_SAVE_COPY_WORK_TO_PRIMARY = 0,
    BOOT_SAVE_COPY_PRIMARY_TO_WORK = 1,
    BOOT_SAVE_COPY_PRIMARY_TO_VERIFY = 2,
    BOOT_SAVE_COPY_VERIFY_TO_PRIMARY = 3
} BootSaveCopyMode;

#endif /* BOOT_AND_LOADER_GAMMA_H */
