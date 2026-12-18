/* Particle sprite spawning, projectile ray collision, vector angle helpers, and shatter shard geometry. */
#include "game_api.h"
#include "world/scene_and_collision_eta.h"
#include <string.h>

void *WorldCol_Math_0083(void *pos_ptr, s16 kind, u8 color_index) {
    void *scale_raw = &gStaticData_0363;
    const Vec3f *scale_src = scale_raw;
    Vec3f scale = *scale_src;
    void *sprite;
    u16 rand_angle;
    void *color_raw = &gStaticData_0360;
    const WorldColColorPair *color_table = color_raw;
    WorldColSpriteExtra *extra;
    const Vec3f *pos = pos_ptr;

    sprite = UiSprite_Step_0113(0x1B, 0x1B, pos_ptr, 0x20800000);
    if (sprite == NULL) {
        return NULL;
    }

    UiSprite_Step_0152(sprite, WorldCol_Step_0070);
    UiSprite_Math_0138(sprite, &scale, 0x2000);
    rand_angle = (u16)(CoreObj_Leaf_0102((u16)(s16)(kFloatConst_0276 * 0.5f)) + 6);
    UiSprite_Step_0147(sprite, rand_angle);

    UiSprite_Step_0144(sprite, color_table[color_index].primary, 0x800);
    UiSprite_Step_0144(sprite, color_table[color_index].secondary, 0x400);

    extra = UiSprite_Step_0162(sprite);
    if (extra == NULL) {
        UiSprite_Step_0154(sprite);
        return NULL;
    }

    extra->vel.x = pos->x;
    extra->vel.y = pos->y;
    extra->vel.z = pos->z;
    extra->color_index = color_index;
    extra->kind = kind;
    extra->rand_param = (u8)CoreObj_Leaf_0102(4);
    return sprite;
}

void *WorldCol_Leaf_0084(void *pos_ptr, s16 kind, u8 color_index) {
    void *sprite;
    void *color_raw = &gStaticData_0360;
    const WorldColColorPair *color_table = color_raw;
    WorldColSpriteExtra *extra;
    const Vec3f *pos = pos_ptr;

    sprite = UiSprite_Step_0113(0x1E, 0x1E, pos_ptr, 0x20800000);
    if (sprite == NULL) {
        return NULL;
    }

    UiSprite_Step_0144(sprite, color_table[color_index].primary, 0x800);
    UiSprite_Step_0144(sprite, color_table[color_index].secondary, 0x400);
    UiSprite_Step_0150(sprite, (u16)(u32)(kFloatConst_0276 * 0.5));
    UiSprite_Step_0151(sprite, 0x4000, 0x40);
    UiSprite_Step_0152(sprite, WorldCol_Step_0071);

    extra = UiSprite_Step_0162(sprite);
    if (extra == NULL) {
        UiSprite_Step_0154(sprite);
        return NULL;
    }

    extra->vel.x = pos->x;
    extra->vel.x = pos->y;
    extra->vel.x = pos->z;
    extra->color_index = color_index;
    extra->kind = kind;
    return sprite;
}

void *WorldCol_Leaf_0085(void *target_ptr, f32 scale_factor, void *primary_color, void *secondary_color) {
    WorldColEntity *target = target_ptr;
    WorldColSprite *sprite;
    f32 uniform_scale;

    if (target == NULL) {
        return NULL;
    }

    sprite = UiSprite_Step_0114(0, 0, 0, NULL, NULL, 0x20000000);
    if (sprite == NULL) {
        return NULL;
    }

    if (target->flags & 0x8000) {
        UiSprite_Math_0136(sprite, &target->alt_pos, 0x8000);
    } else {
        UiSprite_Math_0136(sprite, &target->pos, 0x8000);
    }

    UiSprite_Step_0152(sprite, WorldCol_Step_0073);
    UiSprite_Step_0150(sprite, (u16)(u32)(kFloatConst_0276 * scale_factor));

    if (primary_color != NULL) {
        s32 primary_val = 0;
        s32 secondary_val = 0;

        memcpy(&primary_val, &primary_color, sizeof(primary_val));
        memcpy(&secondary_val, &secondary_color, sizeof(secondary_val));
        UiSprite_Step_0144(sprite, primary_val, 0x800);
        UiSprite_Step_0144(sprite, secondary_val, 0x400);
    }

    uniform_scale = sprite->body->impact_scale.x * 10.0f;
    sprite->scale.z = uniform_scale;
    sprite->scale.y = uniform_scale;
    sprite->scale.x = uniform_scale;
    return sprite;
}

void WorldCol_Math_0086(void *sprite_ptr) {
    WorldColSprite *sprite = sprite_ptr;
    WorldColVfxContext *vfx_ctx;
    WorldColSpriteExtra *extra;
    WorldColSpriteBody *body;
    void *scale_raw = &gStaticData_0364;
    const Vec3f *scale_src = scale_raw;
    Vec3f scale = *scale_src;

    vfx_ctx = UiSprite_Step_0163(sprite);
    extra = UiSprite_Step_0162(sprite);
    body = sprite->body;

    if (extra == NULL || vfx_ctx == NULL || body == NULL) {
        UiSprite_Step_0154(sprite);
        return;
    }

    if (vfx_ctx->fade_flag != 0 || vfx_ctx->stop_flag != 0 || sprite->age >= 0xF1) {
        if (vfx_ctx->fade_flag != 0) {
            (void)UiSprite_Step_0161(sprite);
            GfxVfx_Step_0051(vfx_ctx);
        }
        UiSprite_Step_0153(sprite);
        return;
    }

    if ((f32)sprite->age < 9.0f) {
        u16 phase = (u16)(sprite->age * 0xFF);
        f32 delta_a = 32.0f + ((f32)sins(phase) / 32768.0f);
        f32 delta_b = 32.0f + ((f32)sins((u16)(sprite->age * 0xFF)) / 32768.0f);

        body->color_a = (u8)((f32)body->color_a + delta_a);
        body->color_b = (u8)((f32)body->color_b + delta_b);
        UiSprite_Math_0138(sprite, &scale, 0x2000);
    }

    body->pos.x += extra->vel.x;
    body->pos.y += extra->vel.y;
    body->pos.z += extra->vel.z;

    if (!(gWorkMem_0421 & 1)) {
        Vec3f *hit_pos = NULL;
        Vec3f delta;
        WorldColRayResult ray_result;
        s16 step = extra->step;

        {
            enum {
                TRAIL_SLOT_0 = 0,
                TRAIL_SLOT_1 = 1,
                TRAIL_SLOT_2 = 2
            };
            switch (step % 3) {
                case TRAIL_SLOT_0:
                    delta.x = body->pos.x - extra->trail0.x;
                    delta.y = body->pos.y - extra->trail0.y;
                    delta.z = body->pos.z - extra->trail0.z;
                    GfxRender_Math_0093(&extra->trail0, &delta, &ray_result);
                    if (ray_result.flags & 0x10000000U) {
                        hit_pos = &ray_result.hit_pos;
                    }
                    extra->trail0 = body->pos;
                    break;
                case TRAIL_SLOT_1:
                    delta.x = body->pos.x - extra->trail1.x;
                    delta.y = body->pos.y - extra->trail1.y;
                    delta.z = body->pos.z - extra->trail1.z;
                    GfxRender_Math_0095(&extra->trail1, &delta, 0x40A00000, 0, &ray_result);
                    if (ray_result.flags & 0x10000000U) {
                        hit_pos = &ray_result.hit_pos;
                    }
                    extra->trail1 = body->pos;
                    break;
                case TRAIL_SLOT_2:
                    delta.x = body->pos.x - extra->trail2.x;
                    delta.y = body->pos.y - extra->trail2.y;
                    delta.z = body->pos.z - extra->trail2.z;
                    GfxRender_Math_0094(&extra->trail2, &delta, &ray_result);
                    if (ray_result.flags & 0x10000000U) {
                        hit_pos = &ray_result.hit_pos;
                    }
                    extra->trail2 = body->pos;
                    break;
            }
        }

        extra->step = step + 1;
        if (hit_pos != NULL) {
            void *impact;

            body->pos = *hit_pos;
            impact = UiSprite_Step_0113(0x1A, 0x1A, &body->pos, 0x20000000);
            if (impact != NULL) {
                UiSprite_Math_0138(impact, &body->impact_scale, 0x8000);
            }
            UiSprite_Step_0153(sprite);
        }
    }
}

s32 WorldCol_Math_0087(f32 speed, void *src_ptr, void *dst_ptr) {
    WorldColEntity *src = src_ptr;
    WorldColEntity *dst = dst_ptr;
    void *scale_raw = &gStaticData_0365;
    const Vec3f *scale_src = scale_raw;
    Vec3f scale = *scale_src;
    WorldColSprite *base_sprite;
    WorldColSpriteExtra *extra;
    WorldColSpriteSpawnCfg cfg;
    void *sprite;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    s32 result = 0;

    if (src == NULL || dst == NULL || speed == 0.0f) {
        return 0;
    }

    base_sprite = UiSprite_Step_0113(6, 0, &src->alt_pos, 0x20800000);
    if (base_sprite == NULL) {
        return 0;
    }

    extra = UiSprite_Step_0162(base_sprite);
    if (extra == NULL) {
        UiSprite_Step_0154(base_sprite);
        return 0;
    }

    UiSprite_Leaf_0125(base_sprite->body, 0x40000200);
    CoreObj_Leaf_0010(&cfg, sizeof(cfg));
    cfg.delay = 4;
    cfg.count = 1;
    cfg.scale_x = 0x3E8;
    cfg.scale_y = 0x1F4;
    cfg.flags = (u16)((cfg.flags & 0xF9FFU) | 0xA00U);
    cfg.lifetime = 30.0f;

    sprite = UiSprite_Math_0120(base_sprite, &cfg, 0x2000, 3);
    if (sprite == NULL) {
        UiSprite_Step_0154(sprite);
        return 0;
    }

    UiSprite_Step_0152(sprite, WorldCol_Math_0086);
    UiSprite_Step_0140(sprite, 0x60, 0x80);
    UiSprite_Math_0138(sprite, &scale, 0x2000);
    UiSprite_Step_0144(sprite, -1, 0x800);
    UiSprite_Step_0144(sprite, (s32)0xFF0000FFU, 0x400);
    UiSprite_Step_0151(sprite, 0x204000, 0x80);
    UiSprite_Step_0145(sprite, 1);
    UiSprite_Step_0168(sprite, 3);

    extra->target = dst;
    dx = dst->alt_pos.x - src->alt_pos.x;
    dy = dst->alt_pos.y - src->alt_pos.y;
    dz = dst->alt_pos.z - src->alt_pos.z;
    dist = (f32)((f64)__osSdkHelper_118((dx * dx) + (dy * dy) + (dz * dz)) + 0.001);

    extra->vel.x = (f32)(((f64)(dx / dist) * 1.0) * (f64)speed);
    extra->vel.y = (f32)(((f64)(dy / dist) * 1.0) * (f64)speed);
    extra->vel.z = (f32)(((f64)(dz / dist) * 1.0) * (f64)speed);

    if (gWorkMem_0487 == 2) {
        extra->vel.x = (f32)((f64)extra->vel.x * 1.25);
        extra->vel.y = (f32)((f64)extra->vel.y * 1.25);
        extra->vel.z = (f32)((f64)extra->vel.z * 1.25);
    }

    extra->trail0 = src->alt_pos;
    extra->trail1 = src->alt_pos;
    extra->trail2 = src->alt_pos;

    memcpy(&result, &sprite, sizeof(result));
    return result;
}

s32 WorldCol_Leaf_0088(void *node_ptr, s8 color_r, s8 color_g, s8 color_b, s32 param) {
    CvlObjectNode *node = node_ptr;
    WorldColNodeExtra *extra = node->extra_data;

    extra->color_r = (u8)color_r;
    extra->color_g = (u8)color_g;
    extra->color_b = (u8)color_b;
    extra->flags = 0;
    extra->param = param;
    return 0;
}

s32 WorldCol_Leaf_0089(void *node_ptr, s32 flags) {
    CvlObjectNode *node = node_ptr;
    WorldColNodeExtra *extra = node->extra_data;

    extra->flags |= flags;
    return extra->flags;
}

s32 WorldCol_Leaf_0090(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    WorldColNodeExtra *extra = node->extra_data;

    return extra->flags;
}

u8 WorldCol_Leaf_0091(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    WorldColNodeExtra *extra = node->extra_data;

    return extra->color_b;
}

u8 WorldCol_Leaf_0092(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    WorldColNodeExtra *extra = node->extra_data;

    return extra->color_g;
}

u8 WorldCol_Leaf_0093(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    WorldColNodeExtra *extra = node->extra_data;

    return extra->color_r;
}

void *WorldCol_Math_0094(s32 kind_id, f32 pos_x, f32 pos_y, f32 pos_z, s16 rot_x, s16 rot_y, s16 rot_z,
                         f32 vel_x, f32 vel_y, f32 vel_z, u8 color_r, u8 color_g, u8 color_b, s32 param) {
    void *parent_ptr = NULL;
    CvlObjectNode *node;
    WorldColNodeExtra *extra;

    memcpy(&parent_ptr, &gWorkMem_0202, sizeof(parent_ptr));
    node = ObjectNode_CreateChild(parent_ptr, kind_id);
    if (node == NULL) {
        return NULL;
    }

    CoreObj_Step_0067(node, 0, 0x78, 0xF);
    extra = node->extra_data;
    if (extra == NULL) {
        node->callback(node);
        return NULL;
    }

    node->callback = CoreObj_Step_0073;
    extra->pos.x = pos_x;
    extra->pos.y = pos_y;
    extra->pos.z = pos_z;
    extra->rot.x = rot_x;
    extra->rot.y = rot_y;
    extra->rot.z = rot_z;
    extra->vel.x = vel_x;
    extra->vel.y = vel_y;
    extra->vel.z = vel_z;
    extra->color_r = color_r;
    extra->color_g = color_g;
    extra->color_b = color_b;
    extra->param = param;
    return node;
}

void WorldCol_Math_0095(void *pos_ptr, f32 distance, s16 pitch, u16 yaw) {
    Vec3f *pos = pos_ptr;
    f32 dy = ((f32)sins((u16)pitch) / 32768.0f) * distance;
    f32 horiz;

    pos->y += dy;
    horiz = __osSdkHelper_118((distance * distance) - (dy * dy));
    pos->x += horiz * ((f32)sins(yaw) / 32768.0f);
    pos->z += horiz * ((f32)coss(yaw) / 32768.0f);
}

void WorldCol_Leaf_0096(void *from_ptr, void *to_ptr, void *out_pitch_ptr, void *out_yaw_ptr) {
    Vec3f *from = from_ptr;
    Vec3f *to = to_ptr;
    s16 *out_pitch = out_pitch_ptr;
    s16 *out_yaw = out_yaw_ptr;
    f32 dist;
    f32 dy;
    f32 horiz;

    *out_yaw = CoreObj_Math_0112(from->x - to->x, from->z - to->z);
    if ((f64)(from->x - to->x) == 0.0 && (f64)(from->z - to->z) == 0.0) {
        *out_yaw = 0;
    }

    dist = CoreObj_Math_0099(to_ptr, from_ptr);
    if (from->y < to->y) {
        dy = -(from->y - to->y);
    } else {
        dy = from->y - to->y;
    }

    horiz = __osSdkHelper_118((dist * dist) - (dy * dy));
    if (to->y <= from->y) {
        *out_pitch = -CoreObj_Math_0112(dy, horiz);
    } else {
        *out_pitch = CoreObj_Math_0112(dy, horiz);
    }
}

void WorldCol_Leaf_0097(void *from_ptr, void *to_ptr, void *out_pitch_ptr, void *out_yaw_ptr) {
    const Vec3s *from_s = from_ptr;
    const Vec3s *to_s = to_ptr;
    s16 *out_pitch = out_pitch_ptr;
    s16 *out_yaw = out_yaw_ptr;
    Vec3f from_f;
    Vec3f to_f;
    f32 dist;
    f32 dy;
    f32 horiz;

    from_f.x = (f32)from_s->x;
    from_f.y = (f32)from_s->y;
    from_f.z = (f32)from_s->z;
    to_f.x = (f32)to_s->x;
    to_f.y = (f32)to_s->y;
    to_f.z = (f32)to_s->z;

    *out_yaw = CoreObj_Math_0112(from_f.x - to_f.x, from_f.z - to_f.z);
    if ((f64)(from_f.x - to_f.x) == 0.0 && (f64)(from_f.z - to_f.z) == 0.0) {
        *out_yaw = 0;
    }

    dist = CoreObj_Math_0099(&to_f, &from_f);
    if (from_f.y < to_f.y) {
        dy = -(from_f.y - to_f.y);
    } else {
        dy = from_f.y - to_f.y;
    }

    horiz = __osSdkHelper_118((dist * dist) - (dy * dy));
    if (to_f.y <= from_f.y) {
        *out_pitch = -CoreObj_Math_0112(dy, horiz);
    } else {
        *out_pitch = CoreObj_Math_0112(dy, horiz);
    }
}

s16 WorldCol_Math_0098(void *a_ptr, void *b_ptr) {
    const Vec3s *a = a_ptr;
    const Vec3s *b = b_ptr;
    Vec3f a_f;
    Vec3f b_f;

    a_f.x = (f32)a->x;
    a_f.y = (f32)a->y;
    a_f.z = (f32)a->z;
    b_f.x = (f32)b->x;
    b_f.y = (f32)b->y;
    b_f.z = (f32)b->z;
    return (s16)CoreObj_Math_0099(&a_f, &b_f);
}

void WorldCol_Leaf_0099(void *dl_ptr, s32 bank_idx, void *vtx_ptr, s32 dl_offset, s32 vtx_offset, u16 angle, u8 count) {
    WorldColGfxCmd *dl = dl_ptr;
    WorldColVtx *dst_vtx = vtx_ptr;
    void *gs_raw = &gGameState;
    WorldColGameStateView *gs = gs_raw;
    f32 cos_val = (f32)coss(angle);
    f32 sin_val = (f32)sins(angle);
    u8 *seg_base = gs->segment_bases[bank_idx];
    void *src_raw = &seg_base[(u32)vtx_offset & 0xFFFFFFU];
    const WorldColVtx *src_vtx = src_raw;
    u8 *dl_target;
    u32 vtx_phys;
    u8 idx;

    for (idx = 0; idx < count; idx++) {
        s32 axis;

        for (axis = 0; axis < 3; axis++) {
            dst_vtx->ob[axis] = src_vtx->ob[axis];
        }
        dst_vtx->tc[0] = src_vtx->tc[0];
        dst_vtx->tc[1] = src_vtx->tc[1];
        dst_vtx->flag = src_vtx->flag;
        dst_vtx->n[2] = src_vtx->n[2];
        dst_vtx->n[1] = (s8)(((f32)src_vtx->n[1] * cos_val - (f32)src_vtx->n[2] * sin_val) / 32768.0f);
        dst_vtx->n[0] = src_vtx->n[0];
        dst_vtx->a = src_vtx->a;

        dst_vtx++;
        src_vtx++;
    }

    vtx_phys = osVirtualToPhysical(vtx_ptr);
    dl[0].w0 = ((u32)count << 12) | 0x01000000U | (((u32)count & 0x7FU) * 2U);
    dl[0].w1 = vtx_phys;

    dl[1].w0 = 0xDE000000U;
    dl_target = &seg_base[(u32)dl_offset & 0xFFFFFFU];
    memcpy(&dl[1].w1, &dl_target, sizeof(dl[1].w1));

    dl[2].w0 = 0xDF000000U;
    dl[2].w1 = 0;
}

s32 WorldCol_Leaf_0100(s32 unused_arg, void *elems_ptr, s32 vert_offset, s32 bank_idx, s16 count, void *indices_ptr,
                       s16 speed_div, s16 duration, void *target_pos_ptr) {
    WorldColShardElem *elem = elems_ptr;
    const u8 *indices = indices_ptr;
    void *bank_table_raw = &gWorkMem_0426;
    u8 *const *bank_table = bank_table_raw;
    const u8 *vert_base;
    f32 inv_dur = 1.0f / (f32)duration;
    s32 half_rand;
    s32 elem_idx;

    (void)unused_arg;

    if (count == 0) {
        return 0;
    }

    vert_base = &bank_table[bank_idx][(u32)vert_offset & 0xFFFFFFU];
    half_rand = (s16)((f32)0x800 * 0.5f);

    for (elem_idx = 0; elem_idx < count; elem_idx++) {
        Vec3s tri_verts[3];
        s32 v_idx;

        for (v_idx = 0; v_idx < 3; v_idx++) {
            u8 v_index = *indices++;
            const u8 *v_bytes = &vert_base[(u32)v_index * 0x10U];
            const void *v_ptr = v_bytes;
            const WorldColVtx *src_vtx = v_ptr;

            tri_verts[v_idx].x = src_vtx->ob[0];
            tri_verts[v_idx].y = src_vtx->ob[1];
            tri_verts[v_idx].z = src_vtx->ob[2];
            elem->vtx_indices[v_idx] = v_index;
        }

        elem->center.x = (s16)((f32)(tri_verts[2].x + tri_verts[0].x + tri_verts[1].x) * gStaticData_1048);
        elem->center.y = (s16)((f32)(tri_verts[2].y + tri_verts[0].y + tri_verts[1].y) * gStaticData_1048);
        elem->center.z = (s16)((f32)(tri_verts[2].z + tri_verts[0].z + tri_verts[1].z) * gStaticData_1048);

        for (v_idx = 0; v_idx < 3; v_idx++) {
            s16 dist;

            WorldCol_Leaf_0097(&tri_verts[v_idx], elem, &elem->vtx_pitch[v_idx], &elem->vtx_yaw[v_idx]);
            dist = WorldCol_Math_0098(&tri_verts[v_idx], elem);
            elem->vtx_dist[v_idx] = dist;
            elem->vtx_dist_copy[v_idx] = dist;
        }

        WorldCol_Leaf_0097(elem, target_pos_ptr, &elem->pitch, &elem->yaw);
        elem->speed = WorldCol_Math_0098(target_pos_ptr, elem);
        elem->speed = (s16)(elem->speed / speed_div);
        elem->pitch_vel = (s16)((f32)(s16)(elem->pitch + (CoreObj_Leaf_0102(0x800) - half_rand)) * inv_dur);
        elem->yaw_vel = (s16)((f32)(s16)(elem->yaw + (CoreObj_Leaf_0102(0x800) - half_rand)) * inv_dur);
        elem->pitch = (s16)((f32)elem->pitch * inv_dur);

        elem++;
    }

    return 0;
}

void WorldCol_Leaf_0101(s32 unused_arg, void *elems_ptr, void *buf_table_ptr, s32 vert_offset, s32 bank_idx, s16 count) {
    const WorldColShardElem *elem = elems_ptr;
    WorldColVtxBufTable *buf_table = buf_table_ptr;
    WorldColVtx *dst_vtx = buf_table->buffers[gWorkMem_0400];
    void *gs_raw = &gGameState;
    WorldColGameStateView *gs = gs_raw;
    u8 *seg_base;
    s32 elem_idx;

    (void)unused_arg;

    if (count == 0) {
        return;
    }

    seg_base = gs->segment_bases[bank_idx];
    for (elem_idx = 0; elem_idx < count; elem_idx++) {
        s32 v_idx;

        for (v_idx = 0; v_idx < 3; v_idx++) {
            f32 dist = (f32)elem->vtx_dist[v_idx];
            f32 dy = ((f32)sins((u16)elem->vtx_pitch[v_idx]) / 32768.0f) * dist;
            f32 vy = (f32)elem->center.y - dy;
            f32 horiz = __osSdkHelper_118((dist * dist) - (dy * dy));
            f32 vx = (((f32)sins((u16)elem->vtx_yaw[v_idx]) / 32768.0f) * horiz) + (f32)elem->center.x;
            f32 vz = (((f32)coss((u16)elem->vtx_yaw[v_idx]) / 32768.0f) * horiz) + (f32)elem->center.z;
            const u8 *src_bytes = &seg_base[(u32)((elem->vtx_indices[v_idx] * 0x10) + vert_offset) & 0xFFFFFFU];
            const void *src_raw = src_bytes;
            const WorldColVtx *src_vtx = src_raw;
            s32 axis;

            dst_vtx->ob[0] = (s16)vx;
            dst_vtx->ob[1] = (s16)vy;
            dst_vtx->ob[2] = (s16)vz;
            dst_vtx->flag = src_vtx->flag;
            dst_vtx->a = src_vtx->a;

            for (axis = 0; axis < 2; axis++) {
                dst_vtx->tc[axis] = src_vtx->tc[axis];
            }
            for (axis = 0; axis < 3; axis++) {
                dst_vtx->n[axis] = src_vtx->n[axis];
            }

            dst_vtx++;
        }
        elem++;
    }
}

s32 WorldCol_Leaf_0102(s32 unused_arg, void *elems_ptr, s16 count) {
    WorldColShardElem *elem = elems_ptr;
    s32 elem_idx;

    (void)unused_arg;

    for (elem_idx = 0; elem_idx < count; elem_idx++) {
        f32 speed = (f32)elem->speed;
        f32 dy = ((f32)sins((u16)elem->pitch) / 32768.0f) * speed;
        f32 ny = (f32)elem->center.y - dy;
        f32 horiz = __osSdkHelper_118((speed * speed) - (dy * dy));
        f32 nx = (((f32)sins((u16)elem->yaw) / 32768.0f) * horiz) + (f32)elem->center.x;
        f32 nz = (((f32)coss((u16)elem->yaw) / 32768.0f) * horiz) + (f32)elem->center.z;
        s32 v_idx;

        elem->center.x = (s16)nx;
        elem->center.y = (s16)ny;
        elem->center.z = (s16)nz;

        for (v_idx = 0; v_idx < 3; v_idx++) {
            s16 new_pitch = (s16)(elem->vtx_pitch[v_idx] + elem->pitch_vel);
            s16 new_yaw = (s16)(elem->vtx_yaw[v_idx] + elem->yaw_vel);

            elem->vtx_pitch[v_idx] = new_pitch;
            elem->vtx_yaw[v_idx] = new_yaw;
            if (new_pitch >= 0x4001 || new_pitch < -0x4000) {
                elem->vtx_pitch[v_idx] = ~new_pitch;
                elem->vtx_yaw[v_idx] = ~new_yaw;
            }
        }
        elem++;
    }

    return 0;
}

void *WorldCol_Step_0103(void *parent_ptr) {
    WorldColChainNode *parent = parent_ptr;
    WorldColChainNode *node = ObjectNode_CreateChild(parent_ptr, 0x2183);

    if (node != NULL) {
        node->owner = parent_ptr;
        node->root_parent = parent->link->parent->parent->parent;
    }

    return node;
}
