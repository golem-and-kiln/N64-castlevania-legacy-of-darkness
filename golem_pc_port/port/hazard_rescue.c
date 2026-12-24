#include "port/hazard_rescue.h"

#include <math.h>
#include <string.h>

#define CVL_HAZARD_PI 3.14159265358979323846f

static int ring_index_by_age(const CvlHazardRescueState *st, int age) {
    /* age 0 = newest (head), age count-1 = oldest */
    int idx = st->head - age;
    while (idx < 0) {
        idx += CVL_HAZARD_HISTORY_CAP;
    }
    return idx % CVL_HAZARD_HISTORY_CAP;
}

void CvlHazardRescue_Reset(CvlHazardRescueState *st) {
    if (!st) {
        return;
    }
    memset(st, 0, sizeof(*st));
    st->last_stage_id = -1;
}

void CvlHazardRescue_BuildIdleStateStack(uint8_t out_stack[6], int16_t *out_depth) {
    if (out_stack) {
        out_stack[0] = 0u;
        out_stack[1] = 1u;
        out_stack[2] = 0u;
        out_stack[3] = 0u;
        out_stack[4] = 0u;
        out_stack[5] = 0u;
    }
    if (out_depth) {
        *out_depth = CVL_HAZARD_IDLE_STATE_DEPTH;
    }
}

bool CvlHazardRescue_IsFloorSurfaceSafe(uint8_t floor_surf) {
    switch (floor_surf) {
    case 0x07u: /* void / bottomless pit */
    case 0x0Au: /* spike pit / instant-kill floor */
    case 0x0Du: /* damage floor */
    case 0x0Eu: /* crush floor */
    case 0x16u: /* deep water */
    case 0x17u: /* lava */
        return false;
    default:
        return true;
    }
}

bool CvlHazardRescue_IsZoneSurfaceSafe(uint8_t zone_surf) {
    switch (zone_surf) {
    case 0x07u: /* void plane */
    case 0x16u: /* deep water */
    case 0x17u: /* lava */
        return false;
    default:
        return true;
    }
}

bool CvlHazardRescue_ShouldInterceptDeath(uint32_t player_data_flags,
                                          uint32_t global_flags_28c4,
                                          int16_t cur_hp,
                                          int16_t death_type) {
    if ((player_data_flags & 0x80000000u) == 0u) {
        return false;
    }
    if ((global_flags_28c4 & 0x80000000u) != 0u) {
        return false;
    }
    if (cur_hp <= 0) {
        return false;
    }
    if (death_type == 0x0B) {
        /* Sunrise vampirism / story death */
        return false;
    }
    return true;
}

int16_t CvlHazardRescue_ComputePenaltyDamage(int16_t cur_hp, bool *out_survives) {
    if (out_survives) {
        *out_survives = (cur_hp > CVL_HAZARD_PENALTY_DMG);
    }
    return CVL_HAZARD_PENALTY_DMG;
}

void CvlHazardRescue_TickSafePosition(CvlHazardRescueState *st,
                                      int16_t stage_id,
                                      uint32_t player_obj,
                                      bool eligible,
                                      bool is_static_floor,
                                      float px,
                                      float py,
                                      float pz,
                                      int16_t yaw) {
    if (!st) {
        return;
    }

    if (stage_id != st->last_stage_id || player_obj != st->last_player_obj) {
        memset(st->spots, 0, sizeof(st->spots));
        st->count = 0;
        st->head = 0;
        st->stable_frames = 0;
        st->rescue_cooldown = 0;
        CvlHazardRescue_AbortSequence(st);
        st->last_stage_id = stage_id;
        st->last_player_obj = player_obj;
    }

    if (st->rescue_cooldown > 0) {
        st->rescue_cooldown--;
    }

    if (st->seq_phase != CVL_HAZARD_SEQ_IDLE) {
        st->stable_frames = 0;
        return;
    }

    if (!eligible || st->rescue_cooldown > 0 ||
        !isfinite(px) || !isfinite(py) || !isfinite(pz)) {
        st->stable_frames = 0;
        return;
    }

    st->stable_frames++;
    if (st->stable_frames < CVL_HAZARD_STABLE_FRAMES) {
        return;
    }

    if (st->count == 0) {
        st->head = 0;
        st->count = 1;
        st->spots[0].x = px;
        st->spots[0].y = py;
        st->spots[0].z = pz;
        st->spots[0].yaw = yaw;
        st->spots[0].is_static = is_static_floor;
        st->spots[0].valid = true;
        return;
    }

    CvlSafeSpot *prev = &st->spots[st->head];
    const float dxz = hypotf(px - prev->x, pz - prev->z);
    const float dy = fabsf(py - prev->y);

    if (dxz >= CVL_HAZARD_MIN_STEP_XZ || dy >= CVL_HAZARD_MIN_STEP_Y) {
        st->head = (st->head + 1) % CVL_HAZARD_HISTORY_CAP;
        if (st->count < CVL_HAZARD_HISTORY_CAP) {
            st->count++;
        }
        st->spots[st->head].x = px;
        st->spots[st->head].y = py;
        st->spots[st->head].z = pz;
        st->spots[st->head].yaw = yaw;
        st->spots[st->head].is_static = is_static_floor;
        st->spots[st->head].valid = true;
    } else if (!prev->is_static && is_static_floor) {
        prev->x = px;
        prev->y = py;
        prev->z = pz;
        prev->yaw = yaw;
        prev->is_static = true;
        prev->valid = true;
    }
}

bool CvlHazardRescue_SelectRespawnSpot(const CvlHazardRescueState *st,
                                       float cur_x,
                                       float cur_y,
                                       float cur_z,
                                       CvlHazardProbeFn probe_fn,
                                       void *user_ctx,
                                       CvlSafeSpot *out_spot) {
    if (!out_spot) {
        return false;
    }
    memset(out_spot, 0, sizeof(*out_spot));

    bool found = false;
    float best_score = 1e30f;
    int best_age = -1;
    CvlSafeSpot best_spot;
    memset(&best_spot, 0, sizeof(best_spot));

    if (st && st->count > 0) {
        for (int age = st->count - 1; age >= 0; age--) {
            const int idx = ring_index_by_age(st, age);
            const CvlSafeSpot *cand = &st->spots[idx];
            if (!cand->valid) {
                continue;
            }
            if (!isfinite(cand->x) || !isfinite(cand->y) || !isfinite(cand->z)) {
                continue;
            }

            float chosen_y = cand->y;
            if (probe_fn != NULL) {
                float probed_y = cand->y;
                if (!probe_fn(cand->x, cand->y, cand->z, &probed_y, user_ctx)) {
                    continue;
                }
                if (isfinite(probed_y)) {
                    chosen_y = probed_y;
                }
            }

            const float dx = cand->x - cur_x;
            const float dy = chosen_y - cur_y;
            const float dz = cand->z - cur_z;
            const float dist = sqrtf(dx * dx + dy * dy + dz * dz);
            const float score = dist - (cand->is_static ? 12.0f : 0.0f);

            if (!found || score < best_score) {
                found = true;
                best_score = score;
                best_age = age;
                best_spot = *cand;
                best_spot.y = chosen_y;
                best_spot.valid = true;
            }
        }
    }

    if (found) {
        /* Edge-inset safety step toward the immediately older breadcrumb */
        if (st && probe_fn != NULL && best_age >= 0 && (best_age + 1) < st->count) {
            const int older_idx = ring_index_by_age(st, best_age + 1);
            const CvlSafeSpot *prev = &st->spots[older_idx];
            if (prev->valid && isfinite(prev->x) && isfinite(prev->z)) {
                const float dx = prev->x - best_spot.x;
                const float dz = prev->z - best_spot.z;
                const float d = hypotf(dx, dz);
                if (d >= 3.0f && d <= 40.0f) {
                    const float scale = 3.0f / d;
                    const float ix = best_spot.x + dx * scale;
                    const float iz = best_spot.z + dz * scale;
                    float inset_y = best_spot.y;
                    if (probe_fn(ix, best_spot.y, iz, &inset_y, user_ctx) &&
                        isfinite(inset_y) &&
                        fabsf(inset_y - best_spot.y) <= 4.0f) {
                        best_spot.x = ix;
                        best_spot.y = inset_y;
                        best_spot.z = iz;
                    }
                }
            }
        }
        *out_spot = best_spot;
        return true;
    }

    /* Radial fallback if no breadcrumb passed live probe */
    if (probe_fn != NULL && isfinite(cur_x) && isfinite(cur_y) && isfinite(cur_z)) {
        static const float kRadii[6] = { 15.0f, 30.0f, 50.0f, 75.0f, 105.0f, 140.0f };
        const int kAngles = 12;
        const float probe_base_y = cur_y + 24.0f;

        bool rad_found = false;
        float rad_best_dist = 1e30f;
        CvlSafeSpot rad_spot;
        memset(&rad_spot, 0, sizeof(rad_spot));

        for (int r = 0; r < 6; r++) {
            const float radius = kRadii[r];
            for (int k = 0; k < kAngles; k++) {
                const float theta = ((float)k * (2.0f * CVL_HAZARD_PI)) / (float)kAngles;
                const float rx = cur_x + cosf(theta) * radius;
                const float rz = cur_z + sinf(theta) * radius;
                float floor_y = 0.0f;
                if (!probe_fn(rx, probe_base_y, rz, &floor_y, user_ctx) || !isfinite(floor_y)) {
                    continue;
                }
                const float dx = rx - cur_x;
                const float dy = floor_y - cur_y;
                const float dz = rz - cur_z;
                const float d = sqrtf(dx * dx + dy * dy + dz * dz);
                if (!rad_found || d < rad_best_dist) {
                    rad_found = true;
                    rad_best_dist = d;
                    rad_spot.x = rx;
                    rad_spot.y = floor_y;
                    rad_spot.z = rz;
                    rad_spot.yaw = (st && st->count > 0) ? st->spots[st->head].yaw : 0;
                    rad_spot.is_static = true;
                    rad_spot.valid = true;
                }
            }
            if (rad_found) {
                *out_spot = rad_spot;
                return true;
            }
        }
    }

    /* Final fallback: newest recorded breadcrumb even if probe failed */
    if (st && st->count > 0) {
        const CvlSafeSpot *latest = &st->spots[st->head];
        if (latest->valid) {
            *out_spot = *latest;
            return true;
        }
    }

    return false;
}

static float clampf_hazard(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static float smoothstep_hazard(float u) {
    u = clampf_hazard(u, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

bool CvlHazardRescue_BeginSequence(CvlHazardRescueState *st,
                                   int16_t death_type,
                                   const CvlSafeSpot *respawn_spot) {
    if (!st || st->seq_phase != CVL_HAZARD_SEQ_IDLE) {
        return false;
    }
    st->seq_phase = CVL_HAZARD_SEQ_DEATH_ANIM;
    st->seq_timer = 0.0f;
    st->fade_alpha = 0.0f;
    st->reset_pending = false;
    st->damage_applied = false;
    st->active_death_type = death_type;
    if (respawn_spot) {
        st->locked_spot = *respawn_spot;
    } else {
        memset(&st->locked_spot, 0, sizeof(st->locked_spot));
    }
    return true;
}

void CvlHazardRescue_AbortSequence(CvlHazardRescueState *st) {
    if (!st) {
        return;
    }
    st->seq_phase = CVL_HAZARD_SEQ_IDLE;
    st->seq_timer = 0.0f;
    st->fade_alpha = 0.0f;
    st->reset_pending = false;
    st->damage_applied = false;
    st->active_death_type = 0;
    memset(&st->locked_spot, 0, sizeof(st->locked_spot));
}

bool CvlHazardRescue_TickSequence(CvlHazardRescueState *st,
                                  float dt_sec,
                                  bool *out_should_reset_now) {
    if (out_should_reset_now) {
        *out_should_reset_now = false;
    }
    if (!st) {
        return false;
    }

    if (!isfinite(dt_sec) || dt_sec < 0.0f) {
        dt_sec = 0.0f;
    } else if (dt_sec > 0.1f) {
        dt_sec = 0.1f;
    }

    switch (st->seq_phase) {
    case CVL_HAZARD_SEQ_IDLE:
        st->fade_alpha = 0.0f;
        return false;

    case CVL_HAZARD_SEQ_DEATH_ANIM:
        st->fade_alpha = 0.0f;
        st->seq_timer += dt_sec;
        if (st->seq_timer >= CVL_HAZARD_DEATH_ANIM_SEC) {
            st->seq_phase = CVL_HAZARD_SEQ_FADE_OUT;
            st->seq_timer = 0.0f;
        }
        break;

    case CVL_HAZARD_SEQ_FADE_OUT:
        st->seq_timer += dt_sec;
        st->fade_alpha = smoothstep_hazard(st->seq_timer / CVL_HAZARD_FADE_OUT_SEC);
        if (st->seq_timer >= CVL_HAZARD_FADE_OUT_SEC) {
            st->fade_alpha = 1.0f;
            st->seq_phase = CVL_HAZARD_SEQ_BLACK_HOLD;
            st->seq_timer = 0.0f;
            st->reset_pending = true;
        }
        break;

    case CVL_HAZARD_SEQ_BLACK_HOLD:
        st->fade_alpha = 1.0f;
        if (st->reset_pending) {
            st->reset_pending = false;
            if (out_should_reset_now) {
                *out_should_reset_now = true;
            }
            /* Do not advance seq_timer on the reset tick so pose & camera hold full black. */
            break;
        }
        st->seq_timer += dt_sec;
        if (st->seq_timer >= CVL_HAZARD_BLACK_HOLD_SEC) {
            st->seq_phase = CVL_HAZARD_SEQ_FADE_IN;
            st->seq_timer = 0.0f;
        }
        break;

    case CVL_HAZARD_SEQ_FADE_IN:
        st->seq_timer += dt_sec;
        st->fade_alpha = 1.0f - smoothstep_hazard(st->seq_timer / CVL_HAZARD_FADE_IN_SEC);
        if (st->seq_timer >= CVL_HAZARD_FADE_IN_SEC) {
            CvlHazardRescue_AbortSequence(st);
        }
        break;

    default:
        CvlHazardRescue_AbortSequence(st);
        break;
    }

    return st->seq_phase != CVL_HAZARD_SEQ_IDLE;
}

bool CvlHazardRescue_IsSequenceActive(const CvlHazardRescueState *st) {
    return st != NULL && st->seq_phase != CVL_HAZARD_SEQ_IDLE;
}

bool CvlHazardRescue_IsInDeathOrBlackPhase(const CvlHazardRescueState *st) {
    if (!st) {
        return false;
    }
    return st->seq_phase == CVL_HAZARD_SEQ_DEATH_ANIM ||
           st->seq_phase == CVL_HAZARD_SEQ_FADE_OUT ||
           st->seq_phase == CVL_HAZARD_SEQ_BLACK_HOLD;
}

float CvlHazardRescue_GetFadeAlpha(const CvlHazardRescueState *st) {
    return st ? st->fade_alpha : 0.0f;
}
