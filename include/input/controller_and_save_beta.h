#ifndef INPUT_CONTROLLER_AND_SAVE_BETA_H
#define INPUT_CONTROLLER_AND_SAVE_BETA_H

#include "common.h"

/* Mirror dispatch modes for skeleton pose helpers. */
typedef enum InputSaveMirrorMode {
    INPUT_SAVE_MIRROR_NONE = -1,
    INPUT_SAVE_MIRROR_ROT  = 0,
    INPUT_SAVE_MIRROR_POS  = 1
} InputSaveMirrorMode;

/* Entry in the registered input-save callback/object table (12 bytes). */
typedef struct InputSaveEntry {
    s32 key;
    void *owner;
    u16 state;
    u16 reserved;
} InputSaveEntry;

/* Table of up to 20 registered input-save entries. */
typedef struct InputSaveEntryTable {
    s32 count;
    InputSaveEntry entries[20];
} InputSaveEntryTable;

/* Raw 14-byte controller snapshot stored inside InputSaveStickState. */
typedef struct InputSaveRawPad {
    u16 button_a;
    u16 button_b;
    u16 button_c;
    s16 stick_x;
    s16 stick_y;
    u16 pad_0A;
    u16 pad_0C;
} InputSaveRawPad;

/* Processed analog stick state and camera-relative movement accumulators (0x58 bytes). */
typedef struct InputSaveStickState {
    u32 flags;
    InputSaveRawPad cur;
    InputSaveRawPad prev;
    s16 angle_raw;
    s16 angle_cam;
    f32 cos_raw;
    f32 sin_raw;
    f32 cos_cam;
    f32 sin_cam;
    f32 stick_mag;
    f32 dir_x;
    f32 dir_y;
    f32 world_x;
    f32 world_y;
    f32 delta_x;
    f32 delta_y;
    f32 accum_x;
    f32 accum_y;
} InputSaveStickState;

/* Camera reference structure holding yaw at offset 0x64. */
typedef struct InputSaveCameraRef {
    u8 header[0x64];
    s16 yaw;
} InputSaveCameraRef;

/* Extended skeleton figure node with sibling/child links, rotations, and positions. */
typedef struct InputSaveSkelNode {
    u16 kind_id;
    u16 flags;
    u32 attr_flags;
    void *parent;
    void *owner_link;
    struct InputSaveSkelNode *next_sibling;
    struct InputSaveSkelNode *first_child;
    u8 anim_pad[0x44];
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    u8 rot_pad[6];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
} InputSaveSkelNode;

/* Buffered spatial/save slot entry (28 bytes). */
typedef struct InputSaveGridSlot {
    u32 header_00;
    u32 header_04;
    s32 cell_x;
    s32 cell_y;
    s32 mode;
    s32 coord_x;
    s32 coord_y;
} InputSaveGridSlot;

/* Double-buffered 64-byte grid cell record. */
typedef struct InputSaveGridEntry {
    u8 flags;
    u8 pad_01[7];
    InputSaveGridSlot slots[2];
} InputSaveGridEntry;

/* Counter payload referenced at offset 0x70 of a watched owner object. */
typedef struct InputSaveOwnerCounter {
    u8 pad_00[0x16];
    u16 hit_count;
} InputSaveOwnerCounter;

/* Watched owner object whose offset 0x70 points to InputSaveOwnerCounter. */
typedef struct InputSaveWatchedOwner {
    u8 pad_00[0x70];
    InputSaveOwnerCounter *counter;
} InputSaveWatchedOwner;

/* 12-byte active watch slot inside InputSaveActiveWatchList (slot type for InputSave_Leaf_0051). */
typedef struct InputSaveActiveWatchSlot {
    void *key;
    InputSaveWatchedOwner *owner;
    u16 state_flag;
    u16 trailing_tag;
} InputSaveActiveWatchSlot;

/* Watch table stored at offset 0x2C of the subsystem object returned by CoreObj_Step_0056(0xA). */
typedef struct InputSaveActiveWatchList {
    s32 count;
    InputSaveActiveWatchSlot entries[21];
} InputSaveActiveWatchList;

/* Root subsystem object holding the active watch list pointer at offset 0x2C. */
typedef struct InputSaveWatchRoot {
    u8 pad_00[0x2C];
    InputSaveActiveWatchList *list;
} InputSaveWatchRoot;

STATIC_ASSERT(sizeof(InputSaveRawPad) == 14, "InputSaveRawPad size");
STATIC_ASSERT(sizeof(InputSaveStickState) == 0x58, "InputSaveStickState size");
STATIC_ASSERT(sizeof(InputSaveGridSlot) == 28, "InputSaveGridSlot size");
STATIC_ASSERT(sizeof(InputSaveGridEntry) == 64, "InputSaveGridEntry size");

#endif /* INPUT_CONTROLLER_AND_SAVE_BETA_H */
