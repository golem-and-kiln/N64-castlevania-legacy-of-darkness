/* Weather particle effects and 3x3 stage geometry tile grid streaming. */

#include <string.h>
#include "game_api.h"
#include "world/stage_generator_theta.h"

void WorldGen_Leaf_0185(u16 val_lo, u32 val_hi) {
    void *raw_lo = &gStaticData_1397;
    void *raw_hi = &gStaticData_1398;
    u16 *dst_lo = raw_lo;
    u32 *dst_hi = raw_hi;

    *dst_lo = val_lo;
    *dst_hi = val_hi;
}

void WorldGen_Leaf_0186(void *ptr) {
    void *raw = &gWorkMem_0325;
    StageGenWorkHeader *hdr = raw;

    hdr->context_ptr = ptr;
}

void WorldGen_Leaf_0187(s32 param) {
    void *raw = &gWorkMem_0326;
    s32 *dst = raw;

    *dst = param;
}

void WorldGen_Leaf_0188(s32 param) {
    void *raw = &gWorkMem_0327;
    s32 *dst = raw;

    *dst = param;
}

void WorldGen_Leaf_0189(s32 param, s16 x, s16 y) {
    void *raw = &gWorkMem_0325;
    StageGenWorkHeader *hdr = raw;

    hdr->param_0C = param;
    hdr->coord_x0 = x;
    hdr->coord_y0 = y;
}

void WorldGen_Leaf_0190(s32 param, s16 x, s16 y) {
    void *raw = &gWorkMem_0325;
    StageGenWorkHeader *hdr = raw;

    hdr->param_10 = param;
    hdr->coord_x1 = x;
    hdr->coord_y1 = y;
}

void *WorldGen_Leaf_0191(void *node) {
    StageGenWeatherObj *obj = node;
    void *raw = &gStaticData_1410;
    const StageGenCallback *table = raw;
    s16 depth;

    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    obj->states[depth].step += 1;
    table[obj->states[depth].func_id](obj);
    obj->state_depth -= 1;
    return obj;
}

void WorldGen_Math_0192(void *node) {
    StageGenWeatherObj *obj = node;
    void *raw_cam_slot = &gStaticData_1622;
    void *raw_fig_arg = &gStaticData_1623;
    StageGenCam *const *cam_slot = raw_cam_slot;
    void *const *fig_arg_slot = raw_fig_arg;
    StageGeneratorThetaStageGenFigure *fig;
    StageGenParticle *particle;
    s16 y0;
    s16 y1;
    s32 i;

    if (CoreObj_Step_0067(obj, 0, 0x1C0, 0) == NULL) {
        obj->callback(obj);
        return;
    }
    if (CoreObj_Step_0068(obj, 0, 0x600, 1) == 0) {
        obj->callback(obj);
        return;
    }
    if (CoreObj_Step_0068(obj, 0, 0x150, 2) == 0) {
        obj->callback(obj);
        return;
    }

    fig = CoreObj_Math_0131(0x10, *fig_arg_slot);
    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return;
    }

    fig->pos.z = 0.0f;
    fig->flags |= 0x880U;
    fig->pos.y = 0.0f;
    fig->pos.x = 0.0f;

    particle = obj->particles;
    y0 = 0x258;
    y1 = 0x258;
    for (i = 0; i < 16; i++) {
        s16 rand_x0 = (s16)CoreObj_Leaf_0102(0x320);
        s16 rand_x1;

        particle[i].base_x[0] = rand_x0;
        particle[i].cur_x[0] = rand_x0;
        particle[i].cur_y[0] = y0;

        rand_x1 = (s16)CoreObj_Leaf_0102(0x320);
        particle[i].vel_x[1] = 0;
        particle[i].vel_y[1] = -0xD8;
        particle[i].cur_y[1] = y1;
        particle[i].base_x[1] = rand_x1;
        particle[i].cur_x[1] = rand_x1;
        particle[i].active = 0;
        particle[i].vel_x[0] = particle[i].vel_x[1];
        particle[i].vel_y[0] = particle[i].vel_y[1];

        y1 = (s16)(y1 + 0x14);
        y0 = (s16)(y0 + 0x1E);
    }

    fig->dl_phys = WorldGen_Step_0199(obj);
    CoreObj_Leaf_0039(&obj->states[0], &obj->state_depth);
    if (gWorkMem_0480 != 2) {
        fig->type_id |= 0x8000U;
        obj->alpha = 0.0f;
        CoreObj_Leaf_0047(&obj->states[0], &obj->state_depth, 2);
    } else {
        fig->type_id &= 0x7FFFU;
        obj->alpha = 255.0f;
    }

    fig->color_r = 0xFFU;
    fig->color_g = 0xFFU;
    fig->color_b = 0xFFU;
    fig->color_a = (u8)(s32)obj->alpha;
    obj->prev_yaw = (*cam_slot)->yaw;
    obj->fade_flag = 1;
}

void *WorldGen_Leaf_0193(void *node) {
    StageGenWeatherObj *obj = node;
    void *raw = &gStaticData_1411;
    const StageGenCallback *table = raw;
    s16 depth;

    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    obj->states[depth].step += 1;
    table[obj->states[depth].func_id](obj);
    obj->state_depth -= 1;
    return obj;
}

void WorldGen_Math_0194(void *node) {
    StageGenWeatherObj *obj = node;
    void *raw_cam_slot = &gStaticData_1622;
    StageGenCam *const *cam_slot = raw_cam_slot;
    StageGenCam *cam = *cam_slot;
    StageGeneratorThetaStageGenFigure *fig = obj->figure;
    s16 pitch = cam->pitch;
    f32 dist = 150.0f;
    u16 yaw;

    if (pitch < 0x4000 && pitch >= 0xC01) {
        dist = 150.0f - (f32)((0x4000 - pitch) / 32);
        if (!(dist > 0.0f)) {
            dist = 50.0f;
        }
    }
    if (pitch < -0xC00 && pitch >= -0x3FFF) {
        dist += (f32)(((s32)pitch - 0xC000) / 32);
        if (!(dist > 0.0f)) {
            dist = 80.0f;
        }
    }

    yaw = (u16)cam->yaw;
    fig->pos.x = cam->target_pos.x - (f32)(((f64)((f32)sins(yaw) * dist)) / 32768.0);
    fig->pos.y = cam->target_pos.y;
    fig->pos.z = cam->target_pos.z - (f32)(((f64)((f32)coss(yaw) * dist)) / 32768.0);
    fig->rot.y = cam->yaw;

    if (gWorkMem_0480 != 2) {
        obj->fade_step = kFloatConst_0013;
        CoreObj_Leaf_0039(&obj->states[0], &obj->state_depth);
    } else if (WorldGen_Leaf_0201() != 0) {
        obj->fade_flag = 1;
        obj->fade_step = 17.0f;
        CoreObj_Leaf_0039(&obj->states[0], &obj->state_depth);
    }
    WorldGen_Math_0198(obj);
}

void WorldGen_Math_0195(void *node) {
    StageGenWeatherObj *obj = node;
    StageGeneratorThetaStageGenFigure *fig = obj->figure;

    if ((f64)obj->alpha > 0.0) {
        fig->color_a = (u8)(s32)obj->alpha;
        obj->alpha -= obj->fade_step;
    } else {
        fig->type_id |= 0x8000U;
        CoreObj_Leaf_0039(&obj->states[0], &obj->state_depth);
    }
    WorldGen_Math_0198(obj);
}

void WorldGen_Math_0196(void *node) {
    StageGenWeatherObj *obj = node;
    StageGeneratorThetaStageGenFigure *fig = obj->figure;

    if (gWorkMem_0480 == 2 && WorldGen_Leaf_0201() == 0) {
        fig->type_id &= 0x7FFFU;
        obj->alpha = 0.0f;
        if (obj->fade_flag != 0) {
            obj->fade_step = 17.0f;
        } else {
            obj->fade_step = kFloatConst_0014;
        }
        CoreObj_Leaf_0039(&obj->states[0], &obj->state_depth);
    }
    WorldGen_Math_0198(obj);
}

void WorldGen_Math_0197(void *node) {
    StageGenWeatherObj *obj = node;
    StageGeneratorThetaStageGenFigure *fig = obj->figure;

    if ((f64)obj->alpha < 255.0) {
        obj->alpha += obj->fade_step;
    } else {
        obj->alpha = 255.0f;
        CoreObj_Leaf_0047(&obj->states[0], &obj->state_depth, 0);
    }
    fig->color_a = (u8)(s32)obj->alpha;
    WorldGen_Math_0198(obj);
}

void WorldGen_Math_0198(void *node) {
    StageGenWeatherObj *obj = node;
    void *raw_cam_slot = &gStaticData_1622;
    StageGenCam *const *cam_slot = raw_cam_slot;
    StageGenCam *cam = *cam_slot;
    StageGeneratorThetaStageGenFigure *fig = obj->figure;
    StageGenParticle *particles = obj->particles;
    s16 cam_yaw = cam->yaw;
    s16 yaw_delta = (s16)(cam_yaw - (s16)obj->prev_yaw);
    s32 yaw_shift;
    f32 pitch_scale;
    s16 pitch;
    s32 i;

    if (yaw_delta >= 0x51) {
        yaw_delta = 0x50;
    } else if (yaw_delta < -0x50) {
        yaw_delta = -0x50;
    }
    obj->prev_yaw = cam_yaw;

    yaw_shift = (s32)yaw_delta << 4;
    pitch = cam->pitch;
    if (pitch < 0) {
        pitch_scale = (f32)((((f64)sins((u16)(-pitch)) / 32768.0) + 1.0) * 3200.0);
    } else {
        pitch_scale = 3200.0f;
    }

    for (i = 0; i < 16; i++) {
        StageGenParticle *p = &particles[i];

        if (p->active <= 0) {
            f32 yaw_step = (f32)yaw_shift;
            s32 v;

            for (v = 0; v < 2; v++) {
                s32 ang = (s32)((((f32)p->base_x[v] * (f32)(*cam_slot)->pitch) / pitch_scale) + yaw_step);

                p->angle[v] = (s16)ang;
                p->cur_x[v] = (s16)((s32)p->cur_x[v] + (s32)((216.666666667 * (f64)sins((u16)ang)) / 32768.0));
                p->cur_y[v] = (s16)((s32)p->cur_y[v] + (s32)((-216.666666667 * (f64)coss((u16)p->angle[v])) / 32768.0));
            }

            if (p->cur_y[0] < -0x578 || p->cur_y[1] < -0x578) {
                for (v = 0; v < 2; v++) {
                    s32 rnd = CoreObj_Leaf_0102(0x4E20) - 0x2710;
                    s16 nx = (s16)(((s32)(((f64)rnd * 0.0001 * (f64)pitch_scale) + (f64)(f32)(yaw_step * 0.03125f)) / 10) * 10);
                    s32 ang;

                    p->base_x[v] = nx;
                    p->cur_x[v] = nx;
                    p->cur_y[v] = (s16)((s32)(WorldGen_Math_0203() * 216.666666667) + 0x4B0);
                    ang = (s32)((((f32)p->cur_x[v] * (f32)(*cam_slot)->pitch) / pitch_scale) + yaw_step);
                    p->angle[v] = (s16)ang;
                    p->vel_x[v] = (s16)((s32)(((f64)sins((u16)ang) * 216.666666667) / 32768.0));
                    p->vel_y[v] = (s16)((s32)(((f64)coss((u16)p->angle[v]) * -216.666666667) / 32768.0));
                }
            }
        }
    }

    fig->dl_phys = WorldGen_Step_0199(obj);
}

s32 WorldGen_Step_0199(void *node) {
    StageGenWeatherObj *obj = node;
    StageGenParticle *particles = obj->particles;
    void *raw_buf_idx = &gWorkMem_0400;
    const s16 *buf_idx_ptr = raw_buf_idx;
    s32 buf_idx = *buf_idx_ptr;
    StageGenGfxCmd *dl_head = obj->dl_pool->buffers[buf_idx];
    StageGenVtx *vtx_head = obj->vtx_pool->buffers[buf_idx];
    StageGenGfxCmd *dl_cur;
    void *raw_tmpl = &gStaticData_1405;
    void *raw_off = &gStaticData_1406;
    void *raw_tail = &gStaticData_1407;
    const StageGenVtx *vtx_tmpl = raw_tmpl;
    const StageGenOffset2D *offsets = raw_off;
    const StageGenOffset2D *tail_offset = raw_tail;
    s32 i;

    dl_head[0].w0 = 0xE7000000U;
    dl_head[0].w1 = 0U;
    dl_head[1].w0 = 0xDE000000U;
    dl_head[1].w1 = (u32)osVirtualToPhysical(&gStaticData_1408);
    dl_head[2].w0 = 0xE7000000U;
    dl_head[2].w1 = 0U;
    dl_cur = &dl_head[3];

    for (i = 0; i < 16; i++) {
        StageGenParticle *p = &particles[i];

        if (p->active == 0) {
            StageGenVtx *vtx_batch = vtx_head;
            s32 k;
            s32 v;

            for (k = 0; k < 6; k++) {
                vtx_batch[k] = vtx_tmpl[k % 3];
            }

            dl_cur->w0 = 0x0100600CU;
            dl_cur->w1 = (u32)osVirtualToPhysical(vtx_batch);
            dl_cur++;

            for (v = 0; v < 2; v++) {
                s32 j;

                for (j = 0; j < 2; j++) {
                    vtx_head[j].x = (s16)(offsets[j].dx + p->cur_x[v]);
                    vtx_head[j].y = (s16)(offsets[j].dy + p->cur_y[v]);
                }
                vtx_head[2].x = (s16)(p->cur_x[v] - ((s32)(sins((u16)p->angle[v]) * tail_offset->dx) / 32768));
                vtx_head[2].y = (s16)(((s32)(coss((u16)p->angle[v]) * tail_offset->dy) / 32768) + p->cur_y[v]);
                vtx_head += 3;
            }

            dl_cur->w0 = 0x06040200U;
            dl_cur->w1 = 0x000A0806U;
            dl_cur++;
        }
    }

    dl_cur[0].w0 = 0xE7000000U;
    dl_cur[0].w1 = 0U;
    dl_cur[1].w0 = 0xD9FFFFFFU;
    dl_cur[1].w1 = 0x00010001U;
    dl_cur[2].w0 = 0xDF000000U;
    dl_cur[2].w1 = 0U;

    return osVirtualToPhysical(dl_head);
}

void WorldGen_Leaf_0200(void) {
}

s32 WorldGen_Leaf_0201(void) {
    void *raw_table = &gStaticData_1409;
    void *raw_cam_slot = &gStaticData_1622;
    const StageGenBounds *const *table = raw_table;
    StageGenCam *const *cam_slot = raw_cam_slot;
    const StageGenBounds *box;
    StageGenCam *cam;
    s32 x;
    s32 y;
    s32 z;

    if (gGameState.state_field_2B4E != 0) {
        return 1;
    }

    box = table[gGameState.stage_overlay_index];
    if (box == NULL) {
        return 0;
    }

    cam = *cam_slot;
    x = (s32)cam->pos.x;
    y = (s32)cam->pos.y;
    z = (s32)cam->pos.z;

    do {
        if (y >= box->min_y && y <= box->max_y &&
            x >= box->min_x && x <= box->max_x &&
            z >= box->min_z && z <= box->max_z) {
            return 1;
        }
        box++;
    } while (box->max_x != 0);

    return 0;
}

s32 WorldGen_Leaf_0202(void) {
    void *raw = &gStaticData_1412;
    u32 *seed = raw;
    u32 next = (*seed * 0x41C64E6DU) + 0x3039U;

    *seed = next;
    return (s32)((next >> 16) & 0xFFFFU);
}

f64 WorldGen_Math_0203(void) {
    return (f64)(f32)((f64)WorldGen_Leaf_0202() / 65536.0);
}

void *WorldGen_Leaf_0204(void *node) {
    StageGenWeatherObj *obj = node;
    void *raw = &gStaticData_1413;
    const StageGenCallback *table = raw;
    s16 depth;

    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    obj->states[depth].step += 1;
    table[obj->states[depth].func_id](obj);
    obj->state_depth -= 1;
    return obj;
}

void WorldGen_Math_0205(void *node) {
    StageGenTileObj *obj = node;
    void *raw_stage_tbl = &gStaticData_1417;
    void *raw_grid_tbl = &gStaticData_1418;
    void *raw_cell_size = &gWorkMem_0331;
    void *raw_tiles = &gWorkMem_0332;
    void *raw_actor_slot = &gWorkMem_0478;
    void *raw_cnt = &gWorkMem_0309;
    void *raw_res = &gWorkMem_0330;
    StageTileStageDesc *stage_tbl = raw_stage_tbl;
    StageTileGridDesc *grid_tbl = raw_grid_tbl;
    Vec3f *global_cell_size = raw_cell_size;
    StageTileSlot *tiles = raw_tiles;
    StageGenActor *const *actor_slot = raw_actor_slot;
    StageGenCounter *counter = raw_cnt;
    s32 *tile_result = raw_res;
    StageTileMapData *map_data;
    s32 start_gx;
    s32 start_gz;
    s16 slot_idx;
    s32 gy;
    s32 iz;
    s32 ix;

    obj->stage_desc = &stage_tbl[gGameState.stage_overlay_index];
    obj->grid_desc = &grid_tbl[gGameState.stage_overlay_index];
    map_data = obj->grid_desc->map_data;

    global_cell_size->x = map_data->step.x;
    global_cell_size->y = map_data->step.y;
    global_cell_size->z = map_data->step.z;

    obj->cell_size.x = map_data->step.x;
    obj->cell_size.y = map_data->step.y;
    obj->cell_size.z = map_data->step.z;

    obj->grid_w = map_data->count_x;
    obj->grid_h = map_data->count_y;
    obj->grid_d = map_data->count_z;

    WorldGen_Step_0102(tiles);
    if (obj->grid_desc->asset_data != NULL) {
        WorldGen_Step_0108(obj->grid_desc->asset_data, gWorkMem_0473);
        map_data = obj->grid_desc->map_data;
    } else {
        map_data = obj->grid_desc->map_data;
    }

    start_gx = (s32)(((*actor_slot)->pos.x - map_data->origin.x) / map_data->step.x);
    start_gz = (s32)(((*actor_slot)->pos.z - map_data->origin.z) / map_data->step.z);
    slot_idx = 0;

    for (gy = 0; gy < 1; gy++) {
        for (iz = 0; iz < 3; iz++) {
            for (ix = 0; ix < 3; ix++) {
                StageTileSlot *slot = &tiles[(iz * 3) + ix];

                slot->slot_index = slot_idx;
                slot->grid_x = (s16)(start_gx + ix);
                slot->grid_y = (s16)gy;
                slot->grid_z = (s16)(start_gz + iz);
                slot_idx++;
                WorldGen_Math_0208(obj, slot, map_data);
                WorldGen_Step_0209(obj, slot);
            }
        }
    }

    *tile_result = WorldGen_Leaf_0212(&(*actor_slot)->pos);
    obj->saved_callback = obj->callback;
    obj->callback = WorldGen_Step_0207;
    counter->active_count += 1;
    CoreObj_Leaf_0039(&obj->states[0], &obj->state_depth);
}

s32 WorldGen_Math_0206(void *node) {
    StageGenTileObj *obj = node;
    void *raw_tiles = &gWorkMem_0332;
    void *raw_res = &gWorkMem_0330;
    StageTileSlot *tiles = raw_tiles;
    s32 *tile_result = raw_res;
    StageTileMapData *map_data = obj->grid_desc->map_data;
    StageGenActor *actor = NULL;
    s32 i;

    memcpy(&actor, &gGameState.state_field_2B2C, sizeof(gGameState.state_field_2B2C));

    for (i = 0; i < 9; i++) {
        StageTileSlot *slot = &tiles[i];
        StageGeneratorThetaStageGenFigure *fig = slot->figure;
        s32 door_flags;

        fig->color_r = gGameState.state_field_2B0C;
        fig->color_g = gGameState.state_field_2B0D;
        fig->color_b = gGameState.state_field_2B0E;
        fig->color_a = gGameState.pad_gs_2B0F[0];
        fig->fog_r = gGameState.state_field_007C;
        fig->fog_g = gGameState.state_field_007D;
        fig->fog_b = gGameState.state_field_007E;
        fig->fog_a = gGameState.state_field_007F;

        door_flags = WorldDoor_Leaf_0001(slot, actor);
        if (door_flags != 0) {
            if (door_flags & 2) {
                slot->grid_x += 3;
                slot->world_pos.x += map_data->step.x * 3.0f;
            } else if (door_flags & 1) {
                slot->grid_x -= 3;
                slot->world_pos.x -= map_data->step.x * 3.0f;
            }
            if (door_flags & 0x20) {
                slot->grid_z -= 3;
                slot->world_pos.z += map_data->step.z * 3.0f;
            } else if (door_flags & 0x10) {
                slot->grid_z += 3;
                slot->world_pos.z -= map_data->step.z * 3.0f;
            }
            WorldGen_Step_0209(obj, slot);
        }
    }

    *tile_result = WorldGen_Leaf_0212(&actor->pos);
    return *tile_result;
}

void WorldGen_Step_0207(void *node) {
    StageGenTileObj *obj = node;
    void *raw_tiles = &gWorkMem_0332;
    void *raw_cnt = &gWorkMem_0310;
    StageTileSlot *tiles = raw_tiles;
    s32 *sub_counter = raw_cnt;
    s32 i;

    for (i = 0; i < 9; i++) {
        if (tiles[i].child_obj != NULL) {
            CoreObj_Leaf_0022(tiles[i].child_obj);
        }
        CoreObj_Step_0117(tiles[i].figure, 0);
    }

    gWorkMem_0472 = 0;
    *sub_counter = 0;
    CoreObj_Leaf_0013(7);
    obj->saved_callback(obj);
}

void WorldGen_Math_0208(void *node, void *slot_ptr, void *map_ptr) {
    StageGenTileObj *obj = node;
    StageTileSlot *slot = slot_ptr;
    StageTileMapData *map_data = map_ptr;
    void *raw_parent = &gWorkMem_0319;
    void *const *parent_slot = raw_parent;
    s32 alloc_flags = (obj->grid_desc->mode == 1) ? 2 : 0x2002;
    StageGeneratorThetaStageGenFigure *fig = CoreObj_Math_0131(alloc_flags, *parent_slot);

    slot->figure = fig;
    fig->owner = slot;
    slot->map_data = map_data;

    fig->matrix_phys = osVirtualToPhysical(&gStaticData_1416);
    fig->rot.z = 0;
    fig->flags |= 0x100U;
    fig->flags |= 0x800U;
    fig->scale.z = 1.0f;
    fig->scale.y = 1.0f;
    fig->scale.x = 1.0f;
    fig->pos.z = 0.0f;
    fig->pos.y = 0.0f;
    fig->pos.x = 0.0f;
    fig->rot.y = fig->rot.z;
    fig->rot.x = fig->rot.z;

    fig->color_r = gGameState.state_field_2B0C;
    fig->color_g = gGameState.state_field_2B0D;
    fig->color_b = gGameState.state_field_2B0E;
    fig->color_a = gGameState.pad_gs_2B0F[0];
    fig->fog_r = gGameState.state_field_007C;
    fig->fog_g = gGameState.state_field_007D;
    fig->fog_b = gGameState.state_field_007E;
    fig->fog_a = gGameState.state_field_007F;
    fig->env_param = gGameState.state_field_2B14;

    slot->world_pos.x = (f32)((f64)map_data->origin.x + ((f64)map_data->step.x * ((f64)slot->grid_x + 0.5)));
    slot->world_pos.y = (f32)((f64)map_data->origin.y + ((f64)map_data->step.y * ((f64)slot->grid_y + 0.5)));
    slot->world_pos.z = (f32)((f64)map_data->origin.z - (((f64)slot->grid_z + 0.5) * (f64)map_data->step.z));
}

s32 WorldGen_Step_0209(void *node, void *slot_ptr) {
    StageGenTileObj *obj = node;
    StageTileSlot *slot = slot_ptr;
    StageTileGridDesc *grid_desc = obj->grid_desc;
    StageTileMapData *map_data = grid_desc->map_data;
    StageGeneratorThetaStageGenFigure *fig = slot->figure;
    s32 gx;
    s32 gy;
    s32 gz;

    if (grid_desc->mode == 1) {
        WorldGen_Leaf_0210(slot, 0, 0.0f);
        gx = WorldGen_Leaf_0142(slot->grid_x, map_data->count_x);
        gy = WorldGen_Leaf_0142(slot->grid_y, map_data->count_y);
        gz = WorldGen_Leaf_0142(slot->grid_z, map_data->count_z);
    } else {
        gx = slot->grid_x;
        gy = slot->grid_y;
        gz = slot->grid_z;
    }

    if (gx >= 0 && gx < map_data->count_x &&
        gy >= 0 && gy < map_data->count_y &&
        gz >= 0 && gz < map_data->count_z) {
        s32 idx = (map_data->count_x * gz) + gx;
        const StageTileCellEntry *cell = &map_data->cells[idx];

        slot->active = 1;
        fig->type_id &= 0x7FFFU;
        fig->dl_phys = (s32)cell->dl_offset;
        slot->cell_04 = cell->cell_04;
        slot->cell_06 = cell->cell_06;
        slot->cell_08 = cell->cell_08;
        slot->cell_0A = cell->cell_0A;
        return 1;
    }

    slot->active = 0;
    fig->dl_phys = 0;
    fig->type_id |= 0x8000U;
    return 0;
}

s32 WorldGen_Leaf_0210(void *slot_ptr, s32 unused_param, f32 unused_scale) {
    StageTileSlot *slot = slot_ptr;
    StageTileMapData *map_data = slot->map_data;
    StageGeneratorThetaStageGenFigure *fig = slot->figure;
    s16 gx = slot->grid_x;
    s16 gz = slot->grid_z;
    s16 count_x = map_data->count_x;
    s16 count_z = map_data->count_z;

    (void)unused_param;
    (void)unused_scale;

    if (gx >= 0) {
        fig->pos.x = (map_data->step.x * (f32)(gx / count_x)) * (f32)count_x;
    } else {
        fig->pos.x = (map_data->step.x * (f32)(((gx - count_x) + 1) / count_x)) * (f32)count_x;
    }

    if (gz >= 0) {
        fig->pos.z = (-map_data->step.z * (f32)(gz / count_z)) * (f32)count_z;
    } else {
        fig->pos.z = (-map_data->step.z * (f32)(((gz - count_z) + 1) / count_z)) * (f32)count_z;
    }

    return 0;
}
