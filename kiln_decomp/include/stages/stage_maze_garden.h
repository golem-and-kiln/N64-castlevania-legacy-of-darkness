#ifndef STAGE_MAZE_GARDEN_H
#define STAGE_MAZE_GARDEN_H

#include "common.h"
#include "types/cvl_math.h"

typedef enum MazeGardenObjState {
    MAZE_OBJ_STATE_INIT = 0,
    MAZE_OBJ_STATE_UPDATE = 1,
    MAZE_OBJ_STATE_CALLBACK = 2
} MazeGardenObjState;

typedef enum MazeGardenCamMode {
    MAZE_CAM_MODE_FOLLOW = 0,
    MAZE_CAM_MODE_LOCKED = 1,
    MAZE_CAM_MODE_SWING = 2
} MazeGardenCamMode;

typedef struct MazeGardenFigure {
    u16 type_id;
    u16 flags;
    u8 pad_04[20];
    s32 ambient_color;
    u8 pad_1C[8];
    s32 fog_color;
    u8 pad_28[20];
    u32 dlist_offset;
    s32 param_40;
    u8 pad_44[12];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[6];
    Vec3f scale;
} MazeGardenFigure;

typedef struct MazeGardenObject MazeGardenObject;

typedef struct MazeGardenTargetRefs {
    MazeGardenObject *primary_nodes[2];
    u8 pad_08[16];
    MazeGardenObject *secondary_nodes[3];
} MazeGardenTargetRefs;

struct MazeGardenObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    MazeGardenObject *parent;
    MazeGardenObject *first_child;
    MazeGardenObject *next_sibling;
    void *prev_sibling;
    MazeGardenFigure *figure;
    u8 pad_28[32];
    MazeGardenTargetRefs *target_refs;
    u8 pad_4C[24];
    s32 phase;
};

typedef struct MazeGardenCamView {
    u8 pad_00[24];
    Vec3f eye;
    Vec3f look;
} MazeGardenCamView;

typedef struct MazeGardenCamCtrl {
    u8 pad_00[52];
    MazeGardenCamView *cam_view;
} MazeGardenCamCtrl;

typedef struct MazeGardenColResult {
    u32 flags;
    u8 pad_04[8];
    f32 floor_y_low;
    u8 pad_10[92];
    f32 floor_y_high;
    u8 pad_70[240];
} MazeGardenColResult;

typedef struct MazeGardenCamState {
    MazeGardenObject *target_obj;
    f32 interp_speed;
    f32 look_y_offset;
    f32 eye_y_offset;
    s16 angle_curr;
    s16 angle_target;
    f32 cam_dist;
    Vec3f goal_pos;
    f32 look_offset_dist;
    f32 max_look_offset;
    f32 look_offset_vel;
    s16 mode_timer;
    u8 cam_mode;
    u8 close_cam_active;
    f32 saved_look_y_offset;
    f32 saved_eye_y_offset;
    f32 prev_goal_dist;
} MazeGardenCamState;

#endif /* STAGE_MAZE_GARDEN_H */
