#ifndef STAGE_MOON_EVENT_H
#define STAGE_MOON_EVENT_H

#include "types/cvl_structs.h"

/* Moon event state dispatch steps */
typedef enum StageMoonStep {
    STAGE_MOON_STEP_INIT = 0,
    STAGE_MOON_STEP_UPDATE = 1
} StageMoonStep;

/* Moon overlay F3D model state allocated via CoreObj_Math_0131 */
typedef struct StageMoonF3dModel {
    u16 display_flags;
    u16 render_flags;
    u8 header_pad[0x14];
    u32 fog_color;
    u8 mid_pad_1c[0x08];
    u32 light_color;
    u8 mid_pad_28[0x14];
    u32 dlist_offset;
    s32 work_mem_value;
    u8 tail_pad_44[0x30];
    void *alloc_handle;
} StageMoonF3dModel;

/* Moon event scene object node */
typedef struct StageMoonEventObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageMoonF3dModel *model;
    u8 extra_data[0x48];
    u8 *stage_data;
} StageMoonEventObj;

#endif /* STAGE_MOON_EVENT_H */
