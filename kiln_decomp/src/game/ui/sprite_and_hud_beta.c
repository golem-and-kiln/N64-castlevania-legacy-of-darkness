/* Cloth/ribbon vertex spring simulation, wind sway, and display-list helpers. */

#include "game_api.h"
#include "ui/sprite_and_hud_beta.h"

void UiSprite_Math_0049(void *mesh_arg, void *owner_arg, s32 vtx_index, void *mtx_a, void *mtx_b, void *out_vec) {
    UiClothMesh *mesh = mesh_arg;
    UiClothOwner *owner = owner_arg;
    Vec3f local_vtx;
    Vec3f transformed;
    Vec3f rel;
    f32 dx;
    f32 dy;
    f32 dz;

    UiSprite_Step_0048(mtx_a, mtx_b, owner);
    UiSprite_Leaf_0058(mesh->vtx_bufs->slots[gWorkMem_0401], vtx_index, &local_vtx);
    UiSprite_Leaf_0044(mtx_a, &local_vtx, &transformed);

    dx = transformed.x - mesh->origin.x;
    dy = transformed.y - mesh->origin.y;
    dz = transformed.z - mesh->origin.z;

    rel.x = owner->anchor_pos.x - dx;
    rel.y = owner->anchor_pos.y - dy;
    rel.z = owner->anchor_pos.z - dz;

    UiSprite_Leaf_0044(mtx_b, &rel, out_vec);
}

void UiSprite_Math_0050(void *mesh_arg, void *owner_arg, s32 vtx_index, void *mtx_a, void *mtx_b, void *out_vec) {
    UiClothMesh *mesh = mesh_arg;
    UiClothOwner *owner = owner_arg;
    UiOverrideState *state;
    Vec3f local_vtx;
    Vec3f transformed;
    Vec3f rel;
    f32 dx;
    f32 dy;
    f32 dz;

    UiSprite_Step_0048(mtx_a, mtx_b, owner);
    state = &mesh->override_state;
    if ((state->flags & UI_OVERRIDE_ACTIVE) && (state->flags & UI_OVERRIDE_SNAP)) {
        rel.x = owner->anchor_pos.x + state->offset.x;
        rel.y = owner->anchor_pos.y + state->offset.y;
        rel.z = owner->anchor_pos.z + state->offset.z;
    } else {
        UiSprite_Leaf_0058(mesh->vtx_bufs->slots[gWorkMem_0401], vtx_index, &local_vtx);
        UiSprite_Leaf_0044(mtx_a, &local_vtx, &transformed);

        dx = transformed.x - mesh->origin.x;
        dy = transformed.y - mesh->origin.y;
        dz = transformed.z - mesh->origin.z;

        rel.x = owner->anchor_pos.x - dx;
        rel.y = owner->anchor_pos.y - dy;
        rel.z = owner->anchor_pos.z - dz;
    }

    UiSprite_Leaf_0044(mtx_b, &rel, out_vec);
}

void UiSprite_Leaf_0051(void *dst_arg, void *src_arg) {
    UiWindParams *dst = dst_arg;
    const UiWindParams *src = src_arg;

    dst->flags = src->flags;
    dst->mode = src->mode;
    dst->center.x = src->center.x;
    dst->center.y = src->center.y;
    dst->center.z = src->center.z;
    dst->amplitude.x = src->amplitude.x;
    dst->amplitude.y = src->amplitude.y;
    dst->amplitude.z = src->amplitude.z;
    dst->angle = src->angle;
    dst->phase_step = src->phase_step;
    dst->phase = src->phase;
    dst->wave_freq = src->wave_freq;
    dst->indices = src->indices;
}

void UiSprite_Leaf_0052(void *mesh_arg, f32 amp_x, f32 amp_y, f32 amp_z, s16 angle_step) {
    UiClothMesh *mesh = mesh_arg;
    UiWindParams *wind;
    f32 blend = 1.0f;
    s16 angle;

    if ((mesh->override_state.flags & UI_OVERRIDE_ACTIVE) &&
        (mesh->override_state.flags & UI_OVERRIDE_BLEND)) {
        blend = (f32)(1.0 - (f64)mesh->override_state.blend);
    }

    wind = &mesh->wind;
    wind->angle += angle_step;
    angle = wind->angle;

    wind->amplitude.x = ((f32)sins((u16)angle) / 32768.0f) * (amp_x * blend);
    wind->amplitude.y = ((f32)sins((u16)(angle + 0x2000)) / 32768.0f) * (amp_y * blend);
    wind->amplitude.z = ((f32)sins((u16)(angle + 0x4000)) / 32768.0f) * (amp_z * blend);
}

void UiSprite_Leaf_0053(void *state_arg, s16 flags, void *offset_arg, f32 blend) {
    UiOverrideState *state = state_arg;
    const Vec3f *offset = offset_arg;

    state->flags = (u16)flags;
    state->blend = blend;
    state->offset.x = offset->x;
    state->offset.y = offset->y;
    state->offset.z = offset->z;
}

void UiSprite_Step_0054(void *owner_arg, s32 flags, void *offset_arg, f32 blend) {
    UiClothOwner *owner = owner_arg;

    if (owner != NULL) {
        UiClothMesh *mesh = owner->mesh;
        if (mesh != NULL) {
            mesh->override_state.flags = 0;
            UiSprite_Leaf_0053(&mesh->override_state, (s16)((flags & 0xFFFF) | UI_OVERRIDE_ACTIVE), offset_arg, blend);
        }
    }
}

s32 UiSprite_Leaf_0055(void *owner_arg) {
    UiClothOwner *owner = owner_arg;

    if (owner != NULL) {
        UiClothMesh *mesh = owner->mesh;
        if (mesh != NULL) {
            mesh->override_state.flags &= (u16)~UI_OVERRIDE_ACTIVE;
        }
    }
    return 0;
}

s32 UiSprite_Leaf_0056(void *owner_arg) {
    UiClothOwner *owner = owner_arg;

    if (owner != NULL) {
        UiClothMesh *mesh = owner->mesh;
        if (mesh != NULL) {
            mesh->override_state.flags = 0;
            mesh->override_state.flags = UI_OVERRIDE_HOLD;
        }
    }
    return 0;
}

u32 UiSprite_Step_0057(void *mesh_arg, s32 vtx_count, void *head_dl, void *tail_dl) {
    UiClothMesh *mesh = mesh_arg;
    SpriteAndHudUiGfxCmd *dl_base = mesh->dl_bufs->slots[gWorkMem_0400];
    SpriteAndHudUiGfxCmd *dl = dl_base;
    void *vtx_buf = mesh->vtx_bufs->slots[gWorkMem_0400];

    dl->w0 = 0xDE000000U;
    dl->w1 = osVirtualToPhysical(head_dl);
    dl++;

    dl->w0 = (u32)(((vtx_count & 0xFF) << 12) | 0x01000000 | ((vtx_count & 0x7F) * 2));
    dl->w1 = osVirtualToPhysical(vtx_buf);
    dl++;

    dl->w0 = 0xDE000000U;
    dl->w1 = osVirtualToPhysical(tail_dl);
    dl++;

    dl->w0 = 0xDF000000U;
    dl->w1 = 0;

    return osVirtualToPhysical(dl_base);
}

void UiSprite_Leaf_0058(void *verts_arg, s32 index, void *out_arg) {
    const UiSpriteVtx *verts = verts_arg;
    const UiSpriteVtx *vtx = &verts[index];
    Vec3f *out = out_arg;

    out->x = (f32)vtx->x;
    out->y = (f32)vtx->y;
    out->z = (f32)vtx->z;
}

s32 UiSprite_Leaf_0059(void *mesh_arg, void *link_arg, void *impulse_arg) {
    UiClothMesh *mesh = mesh_arg;
    const UiSpringLink *link = link_arg;
    const Vec3f *impulse = impulse_arg;
    UiSpriteVtx *src_verts = mesh->vtx_bufs->slots[gGameState.state_field_002E];
    UiSpriteVtx *dst_verts = mesh->vtx_bufs->slots[gGameState.state_field_002C];
    const UiSpriteVtx *src = &src_verts[link->v1];
    UiSpriteVtx *dst = &dst_verts[link->v1];
    f32 weight = link->weight;

    dst->x = (s16)((impulse->x * weight) + (f32)src->x);
    dst->y = (s16)((impulse->y * weight) + (f32)src->y);
    dst->z = (s16)((impulse->z * weight) + (f32)src->z);
    return 0;
}

void UiSprite_Leaf_0060(void *verts_arg, u16 index, void *pos_arg) {
    UiSpriteVtx *verts = verts_arg;
    UiSpriteVtx *vtx = &verts[index];
    const Vec3f *pos = pos_arg;

    vtx->x = (s16)pos->x;
    vtx->y = (s16)pos->y;
    vtx->z = (s16)pos->z;
}

void UiSprite_Leaf_0061(void *cur_verts_arg, void *rest_verts_arg, void *link_arg) {
    UiSpriteVtx *cur_verts = cur_verts_arg;
    const UiSpriteVtx *rest_verts = rest_verts_arg;
    const UiSpringLink *link = link_arg;
    const UiSpriteVtx *rest0 = &rest_verts[link->v0];
    const UiSpriteVtx *rest1 = &rest_verts[link->v1];
    UiSpriteVtx *cur0 = &cur_verts[link->v0];
    UiSpriteVtx *cur1 = &cur_verts[link->v1];
    f32 rdx = (f32)(rest0->x - rest1->x);
    f32 rdy = (f32)(rest0->y - rest1->y);
    f32 rdz = (f32)(rest0->z - rest1->z);
    f32 rest_len = __osSdkHelper_118((rdz * rdz) + ((rdx * rdx) + (rdy * rdy)));
    f32 c1x = (f32)cur1->x;
    f32 c1y = (f32)cur1->y;
    f32 c1z = (f32)cur1->z;
    f32 cdx = c1x - (f32)cur0->x;
    f32 cdy = c1y - (f32)cur0->y;
    f32 cdz = c1z - (f32)cur0->z;
    f32 cur_len = __osSdkHelper_118((cdz * cdz) + ((cdx * cdx) + (cdy * cdy)));

    if (cur_len != 0.0f) {
        f32 scale = rest_len / cur_len;
        f64 inv_scale = 1.0 - (f64)scale;

        cur1->x = (s16)((c1x * scale) + (inv_scale * (f32)cur0->x));
        cur1->y = (s16)((c1y * scale) + (inv_scale * (f32)cur0->y));
        cur1->z = (s16)((c1z * scale) + (inv_scale * (f32)cur0->z));
    }
}

s32 UiSprite_Math_0062(void *mesh_arg, void *wind_arg, f32 scale, void *impulse_arg) {
    UiClothMesh *mesh = mesh_arg;
    UiSpriteVtx *rest_verts = mesh->base_verts;
    UiSpriteVtx *cur_verts = mesh->vtx_bufs->slots[gWorkMem_0400];
    Vec3f *impulse = impulse_arg;
    UiSpringLink *link = mesh->links;

    impulse->x *= scale;
    impulse->y *= scale;
    impulse->z *= scale;

    while (link->v0 != UI_CLOTH_SPRING_END) {
        UiSprite_Leaf_0059(mesh, link, impulse);
        link++;
    }

    if (wind_arg != NULL) {
        UiSprite_Leaf_0071(mesh, wind_arg);
    }

    link = mesh->links;
    while (link->v0 != UI_CLOTH_SPRING_END) {
        UiSprite_Leaf_0037(link, rest_verts, cur_verts, impulse);
        UiSprite_Leaf_0038(cur_verts, rest_verts, link, impulse);
        link++;
    }

    link = mesh->links;
    while (link->v0 != UI_CLOTH_SPRING_END) {
        UiSprite_Leaf_0061(cur_verts, rest_verts, link);
        link++;
    }

    return UiSprite_Leaf_0043(mesh);
}

void UiSprite_Math_0063(void *mesh_arg, void *wind_arg, f32 scale, void *impulse_arg) {
    UiClothMesh *mesh = mesh_arg;
    UiSpriteVtx *rest_verts = mesh->base_verts;
    UiSpriteVtx *cur_verts = mesh->vtx_bufs->slots[gWorkMem_0400];
    Vec3f *impulse = impulse_arg;
    UiSpringLink *link = mesh->links;

    impulse->x *= scale;
    impulse->y *= scale;
    impulse->z *= scale;

    while (link->v0 != UI_CLOTH_SPRING_END) {
        UiSprite_Leaf_0059(mesh, link, impulse);
        link++;
    }

    if (wind_arg != NULL) {
        UiSprite_Leaf_0071(mesh, wind_arg);
    }

    link = mesh->links;
    while (link->v0 != UI_CLOTH_SPRING_END) {
        UiSprite_Leaf_0037(link, rest_verts, cur_verts, impulse);
        UiSprite_Leaf_0038(cur_verts, rest_verts, link, impulse);
        link++;
    }
}

s32 UiSprite_Step_0064(void *mesh_arg) {
    UiClothMesh *mesh = mesh_arg;
    UiSpringLink *link = mesh->links;
    UiSpriteVtx *rest_verts = mesh->base_verts;
    UiSpriteVtx *cur_verts = mesh->vtx_bufs->slots[gWorkMem_0400];

    while (link->v0 != UI_CLOTH_SPRING_END) {
        UiSprite_Leaf_0061(cur_verts, rest_verts, link);
        link++;
    }

    return UiSprite_Leaf_0043(mesh);
}

void UiSprite_Step_0065(void *mesh_arg, s32 vtx_index, void *pos_arg, void *mtx_arg) {
    UiClothMesh *mesh = mesh_arg;

    UiSprite_Leaf_0058(mesh->vtx_bufs->slots[gWorkMem_0400], vtx_index, pos_arg);
    UiSprite_Leaf_0044(mtx_arg, pos_arg, &mesh->origin);
}

void UiSprite_Step_0066(void *mesh_arg, s32 vtx_index, void *owner_arg) {
    UiClothMesh *mesh = mesh_arg;
    f32 mtx_a[4][4];
    f32 mtx_b[4][4];
    Vec3f pos;

    UiSprite_Step_0048(mtx_a, mtx_b, owner_arg);
    UiSprite_Leaf_0058(mesh->vtx_bufs->slots[gWorkMem_0400], vtx_index, &pos);
    UiSprite_Leaf_0044(mtx_a, &pos, &mesh->origin);
}

void *UiSprite_Step_0067(void *ctx, void *mesh_arg, void *src_verts, s32 size) {
    UiClothMesh *mesh = mesh_arg;
    UiMeshBufferTable *bufs = CoreObj_Step_0068(ctx, 0, size, 0xD);

    mesh->vtx_bufs = bufs;
    if (bufs == NULL) {
        return NULL;
    }

    CoreObj_Leaf_0011(src_verts, bufs->slots[gWorkMem_0401], (u32)size);
    CoreObj_Leaf_0011(src_verts, bufs->slots[gWorkMem_0400], (u32)size);
    if (gGameState.state_field_0034 != 0) {
        CoreObj_Leaf_0011(src_verts, bufs->slots[gGameState.state_field_0030], (u32)size);
    }
    return bufs;
}

void UiSprite_Leaf_0068(void *wind_arg) {
    UiWindParams *wind = wind_arg;
    s16 raw_angle;
    u16 angle;

    switch (wind->mode) {
    case UI_WIND_MODE_0:
        wind->angle += 0x100;
        angle = (u16)wind->angle;
        wind->amplitude.x = (f32)((f64)((f32)sins(angle) / 32768.0f) * 50.0);
        wind->amplitude.y = (f32)((f64)((f32)sins(angle) / 32768.0f) * 50.0);
        wind->center.x = 0.0f;
        wind->center.y = 0.0f;
        wind->center.z = 0.0f;
        wind->amplitude.z = (f32)((f64)((f32)sins(angle) / 32768.0f) * 50.0);
        break;

    case UI_WIND_MODE_1:
        wind->angle += 0x100;
        angle = (u16)wind->angle;
        wind->amplitude.x = (f32)((f64)((f32)sins(angle) / 32768.0f) * 5.0);
        wind->amplitude.y = (f32)((f64)((f32)sins(angle) / 32768.0f) * 5.0);
        wind->center.x = (((f32)sins(angle) / 32768.0f) * 100.0f) + 160.0f;
        wind->center.y = (((f32)coss(angle) / 32768.0f) * 100.0f) + -120.0f;
        break;

    case UI_WIND_MODE_2:
        wind->angle += 0x80;
        angle = (u16)wind->angle;
        wind->amplitude.x = 5.0f;
        wind->amplitude.y = 5.0f;
        wind->center.x = (((f32)sins(angle) / 32768.0f) * 160.0f) + 160.0f;
        wind->center.y = (((f32)coss(angle) / 32768.0f) * 120.0f) + -120.0f;
        break;

    case UI_WIND_MODE_3:
        wind->angle += 0x300;
        raw_angle = wind->angle;
        wind->amplitude.x = (f32)((f64)((f32)sins((u16)raw_angle) / 32768.0f) * 20.0);
        wind->amplitude.y = (f32)((f64)((f32)sins((u16)(raw_angle + 0x1800)) / 32768.0f) * 20.0);
        wind->center.x = 160.0f;
        wind->center.y = -120.0f;
        break;

    case UI_WIND_MODE_4:
        wind->angle += 0x100;
        angle = (u16)wind->angle;
        wind->amplitude.x = (f32)sins(angle) / 32768.0f;
        wind->amplitude.y = (f32)((f64)((f32)sins(angle) / 32768.0f) * 3.0);
        wind->center.y = 0.0f;
        wind->amplitude.z = (f32)sins(angle) / 32768.0f;
        wind->center.x = ((f32)sins(angle) / 32768.0f) * 80.0f;
        wind->center.z = ((f32)coss(angle) / 32768.0f) * 80.0f;
        break;

    case UI_WIND_MODE_5:
        wind->angle += 0x200;
        angle = (u16)wind->angle;
        wind->amplitude.x = (f32)((f64)((f32)sins(angle) / 32768.0f) * 3.0);
        wind->amplitude.y = (f32)((f64)((f32)sins(angle) / 32768.0f) * 2.0);
        wind->center.y = 0.0f;
        wind->amplitude.z = (f32)((f64)((f32)sins(angle) / 32768.0f) * 3.0);
        wind->center.x = ((f32)sins(angle) / 32768.0f) * 300.0f;
        wind->center.z = ((f32)coss(angle) / 32768.0f) * 300.0f;
        break;

    case UI_WIND_MODE_6:
        wind->angle += 0x400;
        angle = (u16)wind->angle;
        wind->amplitude.x = (f32)((f64)((f32)sins(angle) / 32768.0f));
        wind->amplitude.y = (f32)((f64)((f32)sins(angle) / 32768.0f) * 5.0);
        wind->center.y = 0.0f;
        wind->amplitude.z = (f32)((f64)((f32)sins(angle) / 32768.0f));
        wind->center.x = ((f32)sins(angle) / 32768.0f) * 80.0f;
        wind->center.z = ((f32)coss(angle) / 32768.0f) * 80.0f;
        break;

    case UI_WIND_MODE_7:
        wind->angle += 0x800;
        angle = (u16)wind->angle;
        wind->amplitude.x = (f32)((f64)((f32)sins(angle) / 32768.0f) * 3.0);
        wind->amplitude.y = (f32)((f64)((f32)sins(angle) / 32768.0f) * 6.0);
        wind->center.y = 0.0f;
        wind->amplitude.z = (f32)((f64)((f32)sins(angle) / 32768.0f) * 3.0);
        wind->center.x = ((f32)sins(angle) / 32768.0f) * 160.0f;
        wind->center.z = ((f32)coss(angle) / 32768.0f) * 120.0f;
        break;

    default:
        break;
    }
}

s32 UiSprite_Leaf_0069(void *mesh_arg, void *wind_arg) {
    UiClothMesh *mesh = mesh_arg;
    UiWindParams *wind = wind_arg;
    f32 center_x = wind->center.x;
    f32 center_y = wind->center.y;
    f32 center_z = wind->center.z;
    f32 amp_x = wind->amplitude.x;
    f32 amp_y = wind->amplitude.y;
    f32 amp_z = wind->amplitude.z;
    s16 phase = (s16)(wind->phase + wind->phase_step);
    u16 *indices = wind->indices;
    UiSpriteVtx *dst_verts = mesh->vtx_bufs->slots[gWorkMem_0400];
    u16 vtx_idx = *indices;

    wind->phase = phase;
    if (vtx_idx != UI_WIND_INDEX_END) {
        f32 wave_freq = (f32)wind->wave_freq;
        f32 phase_f = (f32)phase;

        do {
            const UiSpriteVtx *src = &mesh->base_verts[vtx_idx];
            UiSpriteVtx *dst = &dst_verts[vtx_idx];
            f32 dx = (f32)src->x - center_x;
            f32 dy = (f32)src->y - center_y;
            f32 dz = (f32)src->z - center_z;
            f32 dist = __osSdkHelper_118((dx * dx) + (dy * dy) + (dz * dz));
            f32 dir_x;
            f32 dir_y;
            f32 dir_z;
            f32 norm_dist;
            s16 wave_angle;
            f32 sin_val;
            f32 cos_val;
            f32 falloff;
            f32 avg_wave;
            f32 abs_cos;

            if (dist == 0.0f) {
                dist = gStaticData_0979;
            }
            dir_x = dx / dist;
            dir_y = dy / dist;
            dir_z = dz / dist;
            norm_dist = (f32)((f64)dist / 100.0);

            wave_angle = (s16)(phase_f + (norm_dist * wave_freq));
            sin_val = (f32)sins((u16)wave_angle) / 32768.0f;
            cos_val = (f32)sins((u16)(wave_angle + 0x4000)) / 32768.0f;
            falloff = (f32)(1.0 - (f64)norm_dist);

            dst->x = (s16)((f32)src->x + (dir_x * falloff * amp_x * sin_val));
            dst->y = (s16)((f32)src->y + (dir_y * falloff * amp_y * cos_val));
            avg_wave = (f32)((f64)(sin_val + cos_val) * 0.5);
            dst->z = (s16)((f32)src->z + (dir_z * falloff * amp_z * avg_wave));

            dst->r = (u8)((f32)src->r * sin_val);
            dst->g = (u8)((f32)src->g * cos_val);
            dst->b = (u8)((f32)src->b * avg_wave);

            dst->u = (s16)((f64)src->u + (1.5 * (f64)sin_val * 31.0));
            dst->v = (s16)((f64)src->v + (1.5 * (f64)cos_val * 31.0));

            abs_cos = (cos_val < 0.0f) ? -cos_val : cos_val;
            dst->a = (u8)((u32)(abs_cos * 127.0f) + 127U);

            indices++;
            vtx_idx = *indices;
        } while (vtx_idx != UI_WIND_INDEX_END);
    }

    return 0;
}
