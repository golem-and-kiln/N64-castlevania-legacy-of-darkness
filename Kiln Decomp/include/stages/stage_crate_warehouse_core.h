#ifndef STAGE_CRATE_WAREHOUSE_CORE_H
#define STAGE_CRATE_WAREHOUSE_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* Top-level object lifecycle phases shared by warehouse actors */
typedef enum WarehouseLifecyclePhase {
    WAREHOUSE_PHASE_INIT = 0,
    WAREHOUSE_PHASE_ACTIVE = 1
} WarehouseLifecyclePhase;

/* Sub-phases for the warehouse pressure switch */
typedef enum WarehouseSwitchPhase {
    WAREHOUSE_SWITCH_IDLE_OR_PRESS = 0,
    WAREHOUSE_SWITCH_SINK = 1
} WarehouseSwitchPhase;

/* Sub-phases for the warehouse barrier gate */
typedef enum WarehouseGatePhase {
    WAREHOUSE_GATE_WAIT = 0,
    WAREHOUSE_GATE_LOWER = 1
} WarehouseGatePhase;

/* Sub-phases for the warehouse large door */
typedef enum WarehouseDoorPhase {
    WAREHOUSE_DOOR_WAIT = 0,
    WAREHOUSE_DOOR_LOWER = 1
} WarehouseDoorPhase;

/* Sub-phases for the warehouse smoke emitter */
typedef enum WarehouseEmitterPhase {
    WAREHOUSE_EMITTER_BURST = 0,
    WAREHOUSE_EMITTER_STREAM = 1,
    WAREHOUSE_EMITTER_DONE = 2
} WarehouseEmitterPhase;

/* Dual-byte state entry in the warehouse object state stack */
typedef struct WarehouseStateSlot {
    u8 substate;
    u8 phase;
} WarehouseStateSlot;

/* World position descriptor referenced by warehouse stage objects */
typedef struct WarehousePosInfo {
    u32 flags;
    f32 x;
    f32 y;
    f32 z;
} WarehousePosInfo;

/* Warehouse scene figure node layout */
typedef struct WarehouseFigureNode {
    u16 type_id;
    u16 flags;
    u8 header_pad[0x14];
    u32 stage_tag;
    u8 link_pad[0x08];
    u32 room_tag;
    u8 matrix_pad[0x14];
    void *seg_data;
    s32 data_arg;
    u8 transform_pad[0x0C];
    Vec3f pos;
    u8 tail_pad[0x18];
    void *model_handle;
} WarehouseFigureNode;

/* Warehouse pressure-switch object */
typedef struct WarehouseSwitchObj {
    s16 flags;
    u16 sub_flags;
    u32 attributes;
    WarehouseStateSlot state_stack[3];
    s16 state_depth;
    s32 (*callback)(void *);
    u8 links_pad[0x10];
    WarehouseFigureNode *figure;
    u8 state_pad[0x0C];
    f32 y_offset;
    f32 step_speed;
    u32 bob_phase;
    u8 hit_flag;
    u8 prev_hit_flag;
    u16 hit_pad;
    Vec3f extra_pos;
    s32 (*saved_callback)(void *);
    u8 cb_pad[0x0C];
    s32 (*interact_cb)(void *, void *);
    u32 interact_pad;
    void *extra_node;
    u32 extra_pad;
    WarehousePosInfo *pos_info;
} WarehouseSwitchObj;

/* Warehouse barrier/gate object */
typedef struct WarehouseGateObj {
    s16 flags;
    u16 sub_flags;
    u32 attributes;
    WarehouseStateSlot state_stack[3];
    s16 state_depth;
    s32 (*callback)(void *);
    u8 links_pad[0x10];
    WarehouseFigureNode *figure;
    u8 state_pad[0x0C];
    f32 y_offset;
    s32 (*saved_callback)(void *);
    u8 body_pad[0x2C];
    void *extra_node;
    u32 extra_pad;
    WarehousePosInfo *pos_info;
} WarehouseGateObj;

/* Warehouse large door object */
typedef struct WarehouseDoorObj {
    s16 flags;
    u16 sub_flags;
    u32 attributes;
    WarehouseStateSlot state_stack[3];
    s16 state_depth;
    s32 (*callback)(void *);
    u8 links_pad[0x10];
    WarehouseFigureNode *figure;
    u8 state_pad[0x0C];
    f32 y_offset;
    u8 is_open;
    u8 body_pad[0x37];
    WarehousePosInfo *pos_info;
} WarehouseDoorObj;

/* Warehouse particle/smoke emitter object */
typedef struct WarehouseEmitterObj {
    s16 flags;
    u16 sub_flags;
    u32 attributes;
    WarehouseStateSlot state_stack[3];
    s16 state_depth;
    s32 (*callback)(void *);
    u8 links_pad[0x10];
    WarehouseFigureNode *figure;
    u8 state_pad[0x0C];
    u32 timer;
    Vec3s origin;
    u8 active;
} WarehouseEmitterObj;

#endif /* STAGE_CRATE_WAREHOUSE_CORE_H */
