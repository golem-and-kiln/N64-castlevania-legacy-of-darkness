/* Enemy cylinder-vs-polygon collision detection and contact slot resolution. */

#include <string.h>
#include "game_api.h"
#include "enemy/enemy_ai_core_epsilon.h"

#define EPS_TOLERANCE 0.00100000005f
#define EPS_MIN_DIST  9.99999997e-07f
#define HIT_SLOT_MATCH 10

s32 EnemyCore_Math_0055(void) {
    EnemyCollisionQuery *query = NULL;
    s16 *face_indices = NULL;
    s32 poly_count = 0;
    s16 *is_edge_ptr;
    void *raw;
    Vec3f *bounds_min;
    Vec3f *bounds_max;
    s32 hit_found = 0;
    s32 i;

    memcpy(&query, &gWorkMem_0348, sizeof(query));
    memcpy(&poly_count, &gWorkMem_0344, sizeof(poly_count));
    memcpy(&face_indices, &gStaticData_1585, sizeof(face_indices));

    raw = &gWorkMem_0356;
    is_edge_ptr = raw;

    bounds_min = &query->local_bounds[0];
    bounds_max = &query->local_bounds[1];

    if (poly_count <= 0) {
        return 0;
    }

    for (i = 0; i < poly_count; i++) {
        EnemyCollisionPoly *poly = &query->polys[face_indices[i]];
        Vec3f local_pos;
        Vec3f local_normal;
        Vec3f world_pos;
        Vec3f world_normal;
        EnemyHitPlane world_plane;
        EnemyCollisionHit *hits;
        EnemyCollisionHit *selected_hit = NULL;
        EnemyCollisionHit *coplanar_hit = NULL;
        f32 hit_dist;
        s32 slot;
        s32 coplanar;
        s16 is_edge;

        if (bounds_max->y < (f32)poly->min_y || (f32)poly->max_y < bounds_min->y ||
            bounds_max->x < (f32)poly->min_x || (f32)poly->max_x < bounds_min->x ||
            bounds_max->z < (f32)poly->min_z || (f32)poly->max_z < bounds_min->z) {
            continue;
        }

        if (EnemyCore_Math_0057(poly, &local_pos, &local_normal, &hit_dist) != 0) {
            continue;
        }

        EnemyCore_Leaf_0090(query->xform, &local_pos, &world_pos);
        world_pos.x += (f32)query->target->base_pos.x;
        world_pos.y += (f32)query->target->base_pos.y;
        world_pos.z += (f32)query->target->base_pos.z;

        EnemyCore_Leaf_0090(query->xform, poly, &world_plane);
        world_plane.d = -((world_pos.y * world_plane.b) +
                          ((world_plane.a * world_pos.x) + (world_plane.c * world_pos.z)));

        if (WorldMech_Leaf_0164(poly->surface_flags) == 0) {
            hits = query->primary_hits;
        } else {
            hits = query->alt_hits;
        }

        EnemyCore_Leaf_0090(query->xform, &local_normal, &world_normal);

        for (slot = 0; slot < 2; slot++) {
            selected_hit = &hits[slot];
            if (selected_hit->active != 0) {
                f32 dx = world_normal.x - selected_hit->world_normal.x;
                f32 dz = world_normal.z - selected_hit->world_normal.z;
                if (dx < 0.0f) {
                    dx = -dx;
                }
                if (dz < 0.0f) {
                    dz = -dz;
                }
                if (dx < EPS_TOLERANCE && dz < EPS_TOLERANCE) {
                    break;
                }
            }
        }

        if (slot != 2) {
            if (selected_hit->dist <= hit_dist) {
                continue;
            }
            slot = HIT_SLOT_MATCH;
        } else {
            for (slot = 0; slot < 2; slot++) {
                void *raw_plane = &gWorkMem_0357;
                const EnemyHitPlane *stored;

                if (slot != 0) {
                    raw_plane = &gWorkMem_0358;
                }
                stored = raw_plane;
                selected_hit = &hits[slot];
                if (selected_hit->active != 0) {
                    f32 da = world_plane.a - stored->a;
                    f32 db = world_plane.b - stored->b;
                    f32 dc = world_plane.c - stored->c;
                    f32 dd = world_plane.d - stored->d;
                    if (da < 0.0f) {
                        da = -da;
                    }
                    if (db < 0.0f) {
                        db = -db;
                    }
                    if (dc < 0.0f) {
                        dc = -dc;
                    }
                    if (dd < 0.0f) {
                        dd = -dd;
                    }
                    if (da < EPS_TOLERANCE && db < EPS_TOLERANCE &&
                        dc < EPS_TOLERANCE && dd < EPS_TOLERANCE) {
                        break;
                    }
                }
            }

            if (slot != 2) {
                if (selected_hit->dist <= hit_dist) {
                    continue;
                }
                slot = HIT_SLOT_MATCH;
                if (*is_edge_ptr != 0 && selected_hit->is_edge_hit == 0) {
                    continue;
                }
            }
        }

        is_edge = *is_edge_ptr;

        if (slot == 2) {
            s32 k;

            coplanar = 0;
            if (is_edge == 0) {
                for (k = 0; k < 2; k++) {
                    coplanar_hit = &hits[k];
                    if (coplanar_hit->active != 0 && coplanar_hit->is_edge_hit != 0) {
                        f32 dist_to_plane = world_plane.d +
                            ((world_plane.a * coplanar_hit->local_pos.x) +
                             (world_plane.b * coplanar_hit->local_pos.y) +
                             (world_plane.c * coplanar_hit->local_pos.z));
                        if (dist_to_plane < 0.0f) {
                            dist_to_plane = -dist_to_plane;
                        }
                        if (dist_to_plane < EPS_TOLERANCE) {
                            coplanar = 1;
                            break;
                        }
                    }
                }
            } else {
                for (k = 0; k < 2; k++) {
                    coplanar_hit = &hits[k];
                    if (coplanar_hit->active != 0 && coplanar_hit->is_edge_hit == 0) {
                        f32 dist_to_plane = coplanar_hit->poly_plane_d +
                            ((coplanar_hit->poly_normal.x * local_pos.x) +
                             (coplanar_hit->poly_normal.y * local_pos.y) +
                             (coplanar_hit->poly_normal.z * local_pos.z));
                        if (dist_to_plane < 0.0f) {
                            dist_to_plane = -dist_to_plane;
                        }
                        if (dist_to_plane < EPS_TOLERANCE) {
                            coplanar = 1;
                            break;
                        }
                    }
                }
            }

            if (coplanar != 0) {
                if (is_edge != 0) {
                    selected_hit = &hits[1];
                    if (hits[1].active != 0) {
                        continue;
                    }
                    slot = 2;
                } else {
                    selected_hit = coplanar_hit;
                    if (coplanar_hit->active != 0 && coplanar_hit->is_edge_hit == 0) {
                        s32 j;
                        for (j = 0; j < 2; j++) {
                            if (hits[j].active == 0 || hits[j].is_edge_hit != 0) {
                                selected_hit = &hits[j];
                                break;
                            }
                        }
                    }
                    slot = 2;
                }
            } else if (is_edge == 0) {
                s32 face_hits = 0;
                s32 j;

                for (k = 0; k < 2; k++) {
                    if (hits[k].active != 0 && hits[k].is_edge_hit == 0) {
                        face_hits++;
                    }
                }

                if (face_hits == 2) {
                    for (j = 0; j < 2; j++) {
                        if (hits[j].active == 0 || hit_dist < hits[j].dist) {
                            break;
                        }
                    }
                    if (j == 2) {
                        continue;
                    }
                    selected_hit = &hits[j];
                    slot = 1;
                } else {
                    s32 pick = 0;
                    if (hits[0].active != 0) {
                        if (hits[1].active == 0 || hits[1].is_edge_hit != 0) {
                            pick = 1;
                        }
                    }
                    selected_hit = &hits[pick];
                    slot = 1;
                }
            } else {
                s32 j;
                for (j = 0; j < 2; j++) {
                    if (hits[j].active == 0 ||
                        (hits[j].is_edge_hit != 0 && hit_dist < hits[j].dist)) {
                        break;
                    }
                }
                if (j == 2) {
                    continue;
                }
                selected_hit = &hits[j];
                slot = 0;
            }
        }

        if (is_edge != 0 && selected_hit->active != 0 && selected_hit->is_edge_hit == 0) {
            continue;
        }

        if (slot != HIT_SLOT_MATCH) {
            if (hits[0].active != 0 && hits[1].active == 0) {
                hits[1] = hits[0];
                selected_hit = &hits[0];
            } else if (slot == 0 && hits[0].active != 0) {
                if (is_edge != 0 && hits[1].active != 0 && hits[1].is_edge_hit == 0) {
                    continue;
                }
                hits[1] = hits[0];
            }
        }

        {
            void *plane_dst = &gWorkMem_0357;

            hit_found = 1;
            selected_hit->world_pos = world_pos;
            selected_hit->world_normal = world_normal;
            selected_hit->local_normal = local_normal;
            selected_hit->local_pos = local_pos;

            if (selected_hit != &hits[0]) {
                plane_dst = &gWorkMem_0358;
            }
            CoreObj_Leaf_0011(&world_plane, plane_dst, 0x10U);

            selected_hit->poly = poly;
            selected_hit->dist = hit_dist;
            selected_hit->owner = query->owner;
            selected_hit->obj_id = query->target->obj_id;
            CoreObj_Leaf_0011(poly, &selected_hit->poly_normal, 0x10U);
            selected_hit->active = 1;
            selected_hit->is_edge_hit = is_edge;

            if (query->max_hit_dist < hit_dist) {
                query->max_hit_dist = hit_dist;
            }
        }
    }

    return hit_found;
}

s32 EnemyCore_Math_0056(void *poly_ptr, void *hit_pos_ptr, void *hit_normal_ptr,
                        void *out_dist_ptr, f32 plane_dist) {
    EnemyCollisionQuery *query = NULL;
    EnemyCollisionPoly *poly = poly_ptr;
    Vec3f *hit_pos = hit_pos_ptr;
    Vec3f *hit_normal = hit_normal_ptr;
    f32 *out_dist = out_dist_ptr;
    void *raw = &gWorkMem_0356;
    s16 *is_edge_ptr = raw;
    f32 abs_plane_dist;
    f32 seg_x0;
    f32 seg_z0;
    f32 seg_dx;
    f32 seg_dz;
    f32 nx;
    f32 nz;
    f32 denom;
    f32 abs_denom;
    f32 dx_center;
    f32 dz_center;
    f32 t;
    f32 proj_x;
    f32 proj_z;
    f32 dist;
    f32 inv_dist;

    memcpy(&query, &gWorkMem_0348, sizeof(query));

    abs_plane_dist = (plane_dist < 0.0f) ? -plane_dist : plane_dist;
    if (query->radius < abs_plane_dist) {
        return 1;
    }

    if (poly->verts[0].y == poly->verts[1].y) {
        seg_x0 = (f32)poly->verts[0].x;
        seg_dx = (f32)poly->verts[1].x - seg_x0;
        seg_z0 = (f32)poly->verts[0].z;
        seg_dz = (f32)poly->verts[1].z - seg_z0;
    } else {
        seg_x0 = (f32)poly->verts[1].x;
        seg_dx = (f32)poly->verts[2].x - seg_x0;
        seg_z0 = (f32)poly->verts[1].z;
        seg_dz = (f32)poly->verts[2].z - seg_z0;
    }

    nx = poly->normal.x;
    nz = poly->normal.z;
    denom = (seg_dx * nz) - (nx * seg_dz);
    abs_denom = (denom < 0.0f) ? -denom : denom;
    if (abs_denom < EPS_TOLERANCE) {
        return 1;
    }

    dz_center = seg_z0 - query->local_center.z;
    dx_center = seg_x0 - query->local_center.x;
    t = ((dz_center * nx) - (nz * dx_center)) / denom;
    proj_x = (seg_dx * t) + seg_x0;
    proj_z = (seg_dz * t) + seg_z0;

    if (t < 0.0f || t > 1.0f) {
        f32 edge_dx = dx_center;
        f32 edge_dz = dz_center;

        hit_pos->x = seg_x0;
        hit_pos->z = seg_z0;
        if (t > 1.0f) {
            edge_dx = dx_center + seg_dx;
            edge_dz = dz_center + seg_dz;
            hit_pos->x += seg_dx;
            hit_pos->z += seg_dz;
        }

        dist = __osSdkHelper_118((edge_dx * edge_dx) + (edge_dz * edge_dz));
        if (dist == 0.0f) {
            dist = EPS_TOLERANCE;
        }
        if (query->radius < dist) {
            return 1;
        }
        *is_edge_ptr = 1;
    } else {
        dist = abs_plane_dist;
        if (dist == 0.0f) {
            dist = EPS_MIN_DIST;
        }
        hit_pos->x = proj_x;
        hit_pos->z = proj_z;
        *is_edge_ptr = 0;
    }

    *out_dist = dist;
    hit_normal->x = query->local_center.x - hit_pos->x;
    hit_normal->y = 0.0f;
    hit_normal->z = query->local_center.z - hit_pos->z;
    inv_dist = 1.0f / dist;
    hit_normal->x *= inv_dist;
    hit_normal->z *= inv_dist;
    hit_pos->y = query->local_center.y;

    return 0;
}

s32 EnemyCore_Math_0057(void *poly_ptr, void *hit_pos_ptr, void *hit_normal_ptr,
                        void *out_dist_ptr) {
    EnemyCollisionQuery *query = NULL;
    EnemyCollisionPoly *poly = poly_ptr;
    Vec3f *hit_pos = hit_pos_ptr;
    Vec3f *hit_normal = hit_normal_ptr;
    f32 *out_dist = out_dist_ptr;
    s32 one_sided = 0;
    void *raw_verts = &gWorkMem_0363;
    Vec3f *verts = raw_verts;
    void *raw_edges = &gStaticData_1593;
    const EnemyTriEdge *edges = raw_edges;
    void *raw_edge_flag = &gWorkMem_0356;
    s16 *is_edge_ptr = raw_edge_flag;
    f32 plane_dist;
    f32 abs_plane_dist;
    s32 vert_in_cyl;
    s32 has_hit;
    s32 tri_idx;
    s32 i;

    memcpy(&query, &gWorkMem_0348, sizeof(query));
    memcpy(&one_sided, &gStaticData_1586, sizeof(one_sided));

    plane_dist = poly->plane_d +
        ((poly->normal.x * query->local_center.x) +
         (poly->normal.z * query->local_center.z));

    if (one_sided != 0 && plane_dist < 0.0f) {
        return 1;
    }

    abs_plane_dist = (plane_dist < 0.0f) ? -plane_dist : plane_dist;
    if (query->radius < abs_plane_dist) {
        return 1;
    }

    if (poly->vert_count == 4 &&
        ((poly->verts[0].x == poly->verts[1].x && poly->verts[0].z == poly->verts[1].z &&
          poly->verts[2].x == poly->verts[3].x && poly->verts[2].z == poly->verts[3].z &&
          poly->verts[0].y == poly->verts[3].y && poly->verts[1].y == poly->verts[2].y) ||
         (poly->verts[1].x == poly->verts[2].x && poly->verts[1].z == poly->verts[2].z &&
          poly->verts[3].x == poly->verts[0].x && poly->verts[3].z == poly->verts[0].z &&
          poly->verts[1].y == poly->verts[0].y && poly->verts[2].y == poly->verts[3].y))) {
        return EnemyCore_Math_0056(poly_ptr, hit_pos_ptr, hit_normal_ptr, out_dist_ptr,
                                   plane_dist);
    }

    vert_in_cyl = 0;
    has_hit = 0;

    for (i = 0; i < poly->vert_count; i++) {
        verts[i].x = (f32)poly->verts[i].x;
        verts[i].y = (f32)poly->verts[i].y;
        verts[i].z = (f32)poly->verts[i].z;
    }

    for (i = 0; i < poly->vert_count; i++) {
        f32 dx;
        f32 dz;

        if (verts[i].y < query->local_bounds[0].y ||
            query->local_bounds[1].y < verts[i].y) {
            continue;
        }
        dx = verts[i].x - query->local_center.x;
        dz = verts[i].z - query->local_center.z;
        if ((dx * dx) + (dz * dz) < query->radius_sq) {
            vert_in_cyl = 1;
            break;
        }
    }

    for (tri_idx = 0; tri_idx < 2; tri_idx++) {
        s32 idx_a;
        s32 idx_b;
        s32 idx_c;
        s32 idx_d;
        Vec3f *vert_a;
        Vec3f *vert_b;
        Vec3f edge_delta;
        f32 denom;
        f32 abs_denom;
        f32 ax;
        f32 az;
        f32 t;
        f32 proj_x;
        f32 proj_z;
        f32 cand_x;
        f32 cand_z;
        f32 cand_dist;

        if (tri_idx == 0) {
            idx_a = poly->tri0_indices[0];
            idx_b = poly->tri0_indices[1];
            idx_c = poly->tri0_indices[2];
            idx_d = poly->tri0_indices[3];
        } else {
            if (poly->vert_count == 3) {
                return 1;
            }
            idx_a = poly->tri1_indices[0];
            idx_b = poly->tri1_indices[1];
            idx_c = poly->tri1_indices[2];
            idx_d = poly->tri1_indices[3];
        }

        memcpy(&gWorkMem_0359, &idx_a, sizeof(gWorkMem_0359));
        memcpy(&gWorkMem_0360, &idx_b, sizeof(gWorkMem_0360));
        memcpy(&gWorkMem_0361, &idx_c, sizeof(gWorkMem_0361));
        memcpy(&gWorkMem_0362, &idx_d, sizeof(gWorkMem_0362));

        vert_a = &verts[idx_a];
        vert_b = &verts[idx_b];

        if (vert_in_cyl == 0) {
            s32 edge_idx;

            for (edge_idx = 0; edge_idx < 3; edge_idx++) {
                const EnemyTriEdge *edge;
                Vec3f *ea;
                Vec3f *eb;
                f32 dy;
                f32 abs_dy;
                f32 ex;
                f32 ez;
                f32 rel_x;
                f32 rel_z;
                s32 cap;

                if (vert_in_cyl != 0) {
                    break;
                }
                if (edge_idx == 0 && tri_idx != 0) {
                    continue;
                }

                edge = &edges[(tri_idx * 3) + edge_idx];
                ea = &verts[edge->v0];
                eb = &verts[edge->v1];
                dy = eb->y - ea->y;
                abs_dy = (dy < 0.0f) ? -dy : dy;
                if (abs_dy < EPS_TOLERANCE) {
                    continue;
                }

                ex = eb->x - ea->x;
                ez = eb->z - ea->z;
                rel_x = ea->x - query->local_center.x;
                rel_z = ea->z - query->local_center.z;

                for (cap = 0; cap < 2; cap++) {
                    f32 t_cap = (query->local_bounds[cap].y - ea->y) / dy;
                    if (t_cap >= 0.0f && t_cap <= 1.0f) {
                        f32 cx = (ex * t_cap) + rel_x;
                        f32 cz = (ez * t_cap) + rel_z;
                        if ((cx * cx) + (cz * cz) < query->radius_sq) {
                            vert_in_cyl = 1;
                            break;
                        }
                    }
                }
            }
        }

        edge_delta.x = vert_b->x - vert_a->x;
        edge_delta.y = vert_b->y - vert_a->y;
        edge_delta.z = vert_b->z - vert_a->z;

        denom = (edge_delta.x * poly->normal.z) - (poly->normal.x * edge_delta.z);
        abs_denom = (denom < 0.0f) ? -denom : denom;
        if (abs_denom < EPS_TOLERANCE) {
            continue;
        }

        az = vert_a->z - query->local_center.z;
        ax = vert_a->x - query->local_center.x;
        t = ((az * poly->normal.x) - (poly->normal.z * ax)) * (1.0f / denom);
        proj_x = (edge_delta.x * t) + vert_a->x;
        proj_z = (edge_delta.z * t) + vert_a->z;

        if (t < 0.0f || t > 1.0f) {
            f32 cx;
            f32 cz;

            if (t < 0.0f) {
                cx = ax;
                cz = az;
                cand_x = vert_a->x;
                cand_z = vert_a->z;
            } else {
                cx = edge_delta.x + ax;
                cz = edge_delta.z + az;
                cand_x = vert_b->x;
                cand_z = vert_b->z;
            }

            cand_dist = __osSdkHelper_118((cx * cx) + (cz * cz));
            if (cand_dist == 0.0f) {
                cand_dist = EPS_TOLERANCE;
            }
            if (query->radius < cand_dist) {
                continue;
            }
            *is_edge_ptr = 1;
        } else {
            cand_dist = abs_plane_dist;
            *is_edge_ptr = 0;
            if (cand_dist == 0.0f) {
                cand_dist = EPS_MIN_DIST;
            }
            cand_x = proj_x;
            cand_z = proj_z;
        }

        if (vert_in_cyl == 0) {
            f32 x_min = (vert_a->x < vert_b->x) ? vert_a->x : vert_b->x;
            f32 x_max = (vert_a->x < vert_b->x) ? vert_b->x : vert_a->x;
            f32 z_min = (vert_a->z < vert_b->z) ? vert_a->z : vert_b->z;
            f32 z_max = (vert_a->z < vert_b->z) ? vert_b->z : vert_a->z;

            if (cand_dist == query->radius) {
                f32 y_proj = (edge_delta.y * t) + vert_a->y;
                if (EnemyCore_Leaf_0058(poly_ptr, tri_idx, y_proj, &edge_delta,
                                        proj_x, proj_z) == 0) {
                    continue;
                }
            } else {
                s32 hit1 = 2;
                s32 hit2 = 2;
                f32 chord_scale = EnemyCore_Step_0075(
                    (query->radius_sq - (plane_dist * plane_dist)) /
                    ((edge_delta.z * edge_delta.z) + (edge_delta.x * edge_delta.x)));
                f32 dx_off = edge_delta.x * chord_scale;
                f32 dz_off = edge_delta.z * chord_scale;
                f32 px1 = proj_x + dx_off;
                f32 px2 = proj_x - dx_off;
                f32 pz1 = proj_z + dz_off;
                f32 pz2 = proj_z - dz_off;

                if (edge_delta.z <= edge_delta.x) {
                    f32 slope_yx = edge_delta.y / edge_delta.x;
                    if (x_min <= px1 && px1 <= x_max) {
                        hit1 = EnemyCore_Leaf_0058(
                            poly_ptr, tri_idx, vert_a->y + (slope_yx * (px1 - vert_a->x)),
                            &edge_delta, px1, pz1);
                    }
                    if (hit1 != 1 && x_min <= px2 && px2 <= x_max) {
                        hit2 = EnemyCore_Leaf_0058(
                            poly_ptr, tri_idx, vert_a->y + (slope_yx * (px2 - vert_a->x)),
                            &edge_delta, px2, pz2);
                    }
                } else {
                    f32 slope_yz = edge_delta.y / edge_delta.z;
                    if (z_min <= pz1 && pz1 <= z_max) {
                        hit1 = EnemyCore_Leaf_0058(
                            poly_ptr, tri_idx, vert_a->y + (slope_yz * (pz1 - vert_a->z)),
                            &edge_delta, px1, pz1);
                    }
                    if (hit1 != 1 && z_min <= pz2 && pz2 <= z_max) {
                        hit2 = EnemyCore_Leaf_0058(
                            poly_ptr, tri_idx, vert_a->y + (slope_yz * (pz2 - vert_a->z)),
                            &edge_delta, px2, pz2);
                    }
                }

                if (hit1 != 1 && hit2 != 1) {
                    continue;
                }
            }
        }

        if (has_hit == 0 || cand_dist < *out_dist) {
            f32 len;
            f32 inv_len;

            *out_dist = cand_dist;
            hit_pos->y = query->local_center.y;
            hit_pos->x = cand_x;
            hit_pos->z = cand_z;
            hit_normal->x = query->local_center.x - cand_x;
            hit_normal->y = 0.0f;
            hit_normal->z = query->local_center.z - cand_z;
            has_hit = 1;

            len = __osSdkHelper_118((hit_normal->z * hit_normal->z) +
                                    (hit_normal->x * hit_normal->x));
            if (len == 0.0f) {
                inv_len = EPS_TOLERANCE;
            } else {
                inv_len = 1.0f / len;
            }
            hit_normal->x *= inv_len;
            hit_normal->z *= inv_len;
        }

        if (*is_edge_ptr == 0) {
            return 0;
        }
    }

    return (has_hit != 0) ? 0 : 1;
}

s32 EnemyCore_Leaf_0058(void *poly_ptr, s32 tri_index, f32 y, void *edge_delta_ptr,
                        f32 x, f32 z) {
    EnemyCollisionQuery *query = NULL;
    void *raw_verts = &gWorkMem_0363;
    Vec3f *verts = raw_verts;
    Vec3f *edge_delta = edge_delta_ptr;
    s32 idx_a = 0;
    s32 idx_b = 0;
    s32 idx_c = 0;
    s32 idx_d = 0;
    Vec3f *vert_c;
    Vec3f *vert_d;
    f32 y_bound;
    f32 y_min;
    f32 y_max;

    (void)poly_ptr;
    (void)tri_index;

    memcpy(&query, &gWorkMem_0348, sizeof(query));
    memcpy(&idx_a, &gWorkMem_0359, sizeof(idx_a));
    memcpy(&idx_b, &gWorkMem_0360, sizeof(idx_b));
    memcpy(&idx_c, &gWorkMem_0361, sizeof(idx_c));
    memcpy(&idx_d, &gWorkMem_0362, sizeof(idx_d));

    vert_c = &verts[idx_c];
    vert_d = &verts[idx_d];

    if (idx_c != 9) {
        f32 dx = vert_d->x - vert_c->x;
        if (dx != 0.0f) {
            y_bound = vert_c->y + (((vert_d->y - vert_c->y) / dx) * (x - vert_c->x));
        } else {
            y_bound = vert_c->y + (((vert_d->y - vert_c->y) / (vert_d->z - vert_c->z)) *
                                   (z - vert_c->z));
        }
    } else if (edge_delta->z <= edge_delta->x) {
        s32 pick_idx = (x < vert_d->x) ? idx_a : idx_b;
        Vec3f *vert_p = &verts[pick_idx];
        y_bound = vert_d->y + (((vert_p->y - vert_d->y) / (vert_p->x - vert_d->x)) *
                               (x - vert_d->x));
    } else {
        s32 pick_idx = (z < vert_d->z) ? idx_a : idx_b;
        Vec3f *vert_p = &verts[pick_idx];
        y_bound = vert_d->y + (((vert_p->y - vert_d->y) / (vert_p->z - vert_d->z)) *
                               (z - vert_d->z));
    }

    y_min = y;
    y_max = y_bound;
    if (y_max < y_min) {
        y_max = y;
        y_min = y_bound;
    }

    if (y_max < query->local_bounds[0].y || query->local_bounds[1].y < y_min) {
        return 0;
    }

    return 1;
}

s32 EnemyCore_Leaf_0059(void *query_ptr, s32 mode) {
    EnemyCollisionQuery *query = query_ptr;

    memcpy(&gWorkMem_0348, &query_ptr, sizeof(query_ptr));

    query->primary_hit_count = 0;
    query->alt_hit_count = 0;
    query->tri_tests_other = 0;
    query->tri_tests_type3 = query->tri_tests_other;
    query->tri_tests_total = query->tri_tests_other;
    query->query_mode = mode;

    query->primary_hits[1].active = 0;
    query->primary_hits[0].active = query->primary_hits[1].active;
    query->alt_hits[1].active = 0;
    query->alt_hits[0].active = query->alt_hits[1].active;
    query->max_hit_dist = 0.0f;

    return 0;
}

void EnemyCore_Leaf_0060(void *pos_ptr, f32 top_offset, f32 bottom_offset, f32 radius) {
    EnemyCollisionQuery *query = NULL;
    const Vec3f *pos = pos_ptr;

    memcpy(&query, &gWorkMem_0348, sizeof(query));

    query->center = *pos;
    query->height_range = top_offset - bottom_offset;
    query->height_top = top_offset;
    query->height_bottom = bottom_offset;
    query->radius = radius;
    query->radius_sq = radius * radius;

    query->world_bounds[0].y = pos->y + bottom_offset;
    query->world_bounds[1].y = pos->y + top_offset;
    query->world_bounds[0].x = pos->x - radius;
    query->world_bounds[1].x = pos->x + radius;
    query->world_bounds[0].z = pos->z - radius;
    query->world_bounds[1].z = pos->z + radius;
}
