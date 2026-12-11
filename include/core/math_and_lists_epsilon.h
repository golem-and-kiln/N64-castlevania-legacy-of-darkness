#ifndef CORE_MATH_AND_LISTS_EPSILON_H
#define CORE_MATH_AND_LISTS_EPSILON_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct CvlProjParams {
    f32 values[7];
} CvlProjParams;

typedef struct CvlRspMtx {
    u32 int_parts[8];
    u32 frac_parts[8];
} CvlRspMtx;

typedef struct CvlSceneObj {
    s16 kind_flags;
    u16 flags;
    u32 attr_flags;
    struct CvlSceneObj *parent;
    struct CvlSceneObj *attach_node;
    struct CvlSceneObj *next_sibling;
    struct CvlSceneObj *first_child;
    u32 node_meta[4];
    u16 persp_norm[10];
    CvlProjParams *proj_params;
    u32 slot_header;
    void *mtx_buffers[2];
    u32 mtx_guard;
    Vec3f scale;
    Vec3s primary_s16;
    Vec3s secondary_s16;
    Vec3f pos;
    u32 mtx_tag;
    CvlMtx4f mtx;
} CvlSceneObj;

#endif /* CORE_MATH_AND_LISTS_EPSILON_H */
