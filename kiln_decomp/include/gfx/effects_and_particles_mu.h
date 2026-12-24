#ifndef GFX_EFFECTS_AND_PARTICLES_MU_H
#define GFX_EFFECTS_AND_PARTICLES_MU_H

#include "common.h"
#include "types/cvl_math.h"

typedef union TrailVtxColor {
    u32 rgba;
    u8 ch[4];
} TrailVtxColor;

typedef struct TrailVtx {
    s16 ob[3];
    u16 flag;
    s16 tc[2];
    TrailVtxColor color;
} TrailVtx;

typedef struct TrailSample {
    f32 origin[3];
    f32 tip[3];
    f32 base[3];
} TrailSample;

typedef struct TrailGfxCmd {
    u32 hi;
    u32 lo;
} TrailGfxCmd;

typedef struct TrailDlistTable {
    u32 header;
    TrailGfxCmd *buffers[4];
} TrailDlistTable;

typedef struct TrailFigureNode {
    s16 flags;
    u8 pad_02[0x36];
    u32 dlist_phys_a;
    u32 dlist_phys_b;
    u8 pad_40[0x10];
    f32 pos[3];
    u8 pad_5c[0x1C];
    u16 prev_flags;
    u16 pad_7a;
    f32 prev_pos[3];
    TrailDlistTable *dlist_table;
} TrailFigureNode;

typedef struct TrailColorChannel {
    u8 value;
    u8 flags;
} TrailColorChannel;

typedef union TrailColorConfig {
    s32 packed[2];
    TrailColorChannel channels[4];
} TrailColorConfig;

typedef struct TrailObject {
    u8 pad_00[0x10];
    void (*destroy)(void *);
    u8 pad_14[0x10];
    TrailFigureNode *fig;
    u8 pad_28[0x0C];
    u32 state_pad;
    TrailVtx *vtx;
    TrailSample *history;
    void *transform_src;
    s16 tip_offset[3];
    s16 base_offset[3];
    u32 history_byte_size;
    s32 head_byte_offset;
    TrailColorConfig color_cfg;
    u8 segment_count;
    u8 sample_stride;
    s8 fade_step;
    s8 alpha_pct;
    s8 fade_delay[2];
    s8 fade_rate[2];
    u16 flags;
    u16 pad_6a;
    u32 default_vtx_color;
} TrailObject;

typedef enum CameraScriptOp {
    CAM_OP_RANDOM_JUMP = 0,
    CAM_OP_WAIT_ARRIVE = 1,
    CAM_OP_SET_PARAM = 2,
    CAM_OP_STOP_SCRIPT = 3,
    CAM_OP_SWITCH_SPHERE = 4,
    CAM_OP_SET_OVERRIDE_POS = 5,
    CAM_OP_MOVE_NEXT = 6,
    CAM_OP_HOLD_UNTIL_ARRIVE = 7
} CameraScriptOp;

typedef struct EffectsAndParticlesCameraCmdEntry {
    u16 opcode;
    s16 param0;
    s16 param1;
    s16 param2;
} EffectsAndParticlesCameraCmdEntry;

typedef struct CameraOverrideVec {
    u32 header;
    Vec3f pos;
} CameraOverrideVec;

typedef struct EffectsAndParticlesCameraActor {
    u8 pad_00[0x14];
    struct EffectsAndParticlesCameraActor *next;
    u8 pad_18[0x38];
    Vec3f pos;
    u16 pad_5c;
    s16 yaw;
    u8 pad_60[0x48];
    Vec3f world_pos;
} EffectsAndParticlesCameraActor;

typedef struct CameraParentNode {
    u8 pad_00[0x24];
    EffectsAndParticlesCameraActor *actor;
    u8 pad_28[0x48];
    CameraOverrideVec *override_vec;
} CameraParentNode;

typedef struct CameraCtrlFlags {
    u16 pad_00;
    u16 flags;
} CameraCtrlFlags;

typedef struct CameraProbeResult {
    u32 flags;
    u8 data[0x180];
} CameraProbeResult;

typedef struct CameraWork {
    EffectsAndParticlesCameraActor *target_override;
    EffectsAndParticlesCameraActor *actor_a;
    EffectsAndParticlesCameraActor *actor_b;
    Vec3f *look_target_pos;
    EffectsAndParticlesCameraCmdEntry *cmd_list;
    u8 cmd_idx;
    u8 min_dist_thresh;
    u8 max_dist_step;
    u8 probe_step;
    s16 cmd_param;
    s16 aim_yaw;
    f32 dist;
    Vec3f target_pos;
    u32 flags;
    s16 target_dist;
    s16 clamped_dist;
    s16 move_speed_param;
    s16 saved_yaw;
} CameraWork;

typedef struct EffectsAndParticlesCameraObject {
    u8 pad_00[4];
    s16 angle_y;
    u8 pad_06[0x0E];
    CameraParentNode *parent;
    u8 pad_18[0x1C];
    CameraWork work;
} EffectsAndParticlesCameraObject;

#endif /* GFX_EFFECTS_AND_PARTICLES_MU_H */
