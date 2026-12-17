#ifndef INPUT_CONTROLLER_AND_SAVE_ALPHA_H
#define INPUT_CONTROLLER_AND_SAVE_ALPHA_H

#include "common.h"
#include "types/cvl_structs.h"
#include "types/cvl_sdk.h"

/* Function pointer types for unprototyped SDK helpers in cvl_sdk.h */
typedef s32 (*PutfldCallbackFn)(s32, void *, s32);
typedef s32 (*SdkPutfldFn)(PutfldCallbackFn, s32, const void *, void *);
typedef s32 (*SdkSetEventMesgFn)(u32, void *, s32);
typedef s32 (*SdkStartThreadFn)(void *);
typedef s32 (*SdkPiWriteIoFn)(u32, u32);

/* IS-Viewer64 debug hardware register addresses (KSEG1 PI cart space) */
#define IS64_REG_MAGIC      0xB1FF0000U
#define IS64_REG_READ_PTR   0xB1FF0004U
#define IS64_REG_WRITE_PTR  0xB1FF0014U
#define IS64_RING_BASE      0xB1FF0020U
#define IS64_RING_SIZE      0xFFE0
#define IS64_MAGIC_VALUE    0x49533634U

/* Partner-N64 / debug RAM dump window (KSEG1) */
#define DBG_DUMP_BASE_ADDR  0xBFF00000U
#define DBG_DUMP_WORD(idx)  N64_MMIO_REG(DBG_DUMP_BASE_ADDR + ((idx) * 4U))

/* Bit-field descriptor entry for fault register dumps */
typedef struct FaultFlagEntry {
    u32 mask;
    u32 value;
    const char *name;
} FaultFlagEntry;

/* MIPS O32 thread register context saved on exception/fault */
typedef struct FaultThreadContext {
    u64 at;
    u64 v0;
    u64 v1;
    u64 a0;
    u64 a1;
    u64 a2;
    u64 a3;
    u64 t0;
    u64 t1;
    u64 t2;
    u64 t3;
    u64 t4;
    u64 t5;
    u64 t6;
    u64 t7;
    u64 s0;
    u64 s1;
    u64 s2;
    u64 s3;
    u64 s4;
    u64 s5;
    u64 s6;
    u64 s7;
    u64 t8;
    u64 t9;
    u64 gp;
    u64 sp;
    u64 s8;
    u64 ra;
    u64 lo;
    u64 hi;
    u32 sr;
    u32 pc;
    u32 cause;
    u32 badvaddr;
    u32 rcp;
    u32 fpcsr;
    f64 fp[16];
} FaultThreadContext;

/* Faulted OSThread header + context */
typedef struct FaultThread {
    u8 header_pad[0x14];
    s32 id;
    u8 context_pad[0x08];
    FaultThreadContext context;
} FaultThread;

/* 64-bit RDP/RSP display list command word pair */
typedef struct DisplayCmd {
    u32 w0;
    u32 w1;
} DisplayCmd;

/* Debug font atlas coordinate entry */
typedef struct FontGlyphCoord {
    u16 x;
    u16 y;
} FontGlyphCoord;

/* Tracked object entry inside debug watch list */
typedef struct InputSaveWatchEntry {
    CvlObjectNode *target;
    u32 owner_addr;    /* 32-bit guest pointer to InputSaveWatchedOwner */
    u16 state_flag;    /* 0 = notify owner on hit, 1 = skip notification */
    u16 miss_count;
} InputSaveWatchEntry;

/* Debug watch list block (0xF4 bytes) */
typedef struct InputSaveWatchList {
    s32 count;
    InputSaveWatchEntry entries[20];
} InputSaveWatchList;

/* Profile timer slot operations for InputSave_Math_0045 */
typedef enum InputSaveProfileOp {
    INPUT_SAVE_PROF_SLOT0_START = 0,
    INPUT_SAVE_PROF_SLOT0_STOP = 1,
    INPUT_SAVE_PROF_SLOT1_START = 2,
    INPUT_SAVE_PROF_SLOT1_STOP = 3
} InputSaveProfileOp;

#endif /* INPUT_CONTROLLER_AND_SAVE_ALPHA_H */
