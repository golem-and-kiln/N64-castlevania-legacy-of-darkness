/* Audio listener state, spatial falloff math, and ring-buffer / SFX command helpers. */
#include "game_api.h"
#include "boot/archive_and_memory_zeta.h"

#define LISTENER_FLAG_ENABLED 0x4U
#define AUDIO_PAN_SCALE       32768.0f
#define DOPPLER_FRAME_RATE    30.0f
#define DOPPLER_RANGE_LIMIT   1536.0f

/*
 * Convert an s32 address parameter (from game_api.h prototypes) into a pointer
 * without pointer casts or unions.
 */
static void * Archive_AddrToPtr(s32 addr) {
    void *ptr = NULL;

    memcpy(&ptr, &addr, sizeof(addr));
    return ptr;
}

static void Archive_InitClampedFalloff(ArchiveFalloffParams *params) {
    ArchiveFalloffParams *defaults = Archive_Leaf_0155();

    params->min_dist = defaults->min_dist;
    params->max_dist = defaults->max_dist;
    params->max_gain = defaults->max_gain;
    params->min_gain = defaults->min_gain;
    if (params->max_gain > 1.0f) {
        params->max_gain = 1.0f;
    }
}

static void Archive_SubmitSpatialSfx(s8 mode, u16 sfx_id, void *source_pos_ptr) {
    ArchiveFalloffParams params;
    ArchiveAudioCommand cmd;
    size_t wide_pos = 0;
    s32 source_pos;
    f32 pan;
    f32 vol;

    memcpy(&wide_pos, &source_pos_ptr, sizeof(source_pos_ptr));
    source_pos = (s32)wide_pos;
    Archive_InitClampedFalloff(&params);
    Archive_Math_0171(&pan, &vol, source_pos, &params);
    Archive_Leaf_0137(&cmd, mode, sfx_id, pan, vol);
    Archive_Step_0150(System_GetActiveSlot(), &cmd);
}

void * Archive_Step_0154(void *ring_buf) {
    ArchiveRingBuffer *ring = ring_buf;

    if (ring->tail != ring->head) {
        s32 idx = Math_WrapMod33(ring->tail - 1);
        return &ring->entries[idx];
    }
    return NULL;
}

void * Archive_Leaf_0155(void) {
    return gStaticData_0039;
}

void Archive_Leaf_0156(void *params_ptr) {
    ArchiveFalloffParams *src = params_ptr;
    void *dst_raw = gStaticData_0039;
    ArchiveFalloffParams *dst = dst_raw;

    dst->min_dist = src->min_dist;
    dst->max_dist = src->max_dist;
    dst->max_gain = src->max_gain;
    dst->min_gain = src->min_gain;
}

void Archive_Leaf_0157(s32 mode) {
    gStaticData_0030 = (u32)mode;
}

void * Archive_Step_0158(void) {
    void *listener_raw = gStaticData_0027;
    ArchiveAudioListenerState *listener = listener_raw;
    void *stamp_raw = gStaticData_0043;
    u32 *cached_stamp = stamp_raw;
    u32 version = listener->version;

    if (*cached_stamp != version) {
        void *cam_a_raw = gStaticData_1622;
        ArchiveCameraNode **cam_a_slot = cam_a_raw;
        void *cam_b_raw = gStaticData_1627;
        ArchiveCameraNode **cam_b_slot = cam_b_raw;
        void *gs_raw = &gGameState;
        ArchiveAndMemoryArchiveGameStateView *gs = gs_raw;
        Vec3f override_pos;

        switch (listener->mode) {
        case ARCHIVE_LISTENER_MODE_0:
            Archive_Leaf_0097(gStaticData_0033, &(*cam_a_slot)->pos);
            version = gStaticData_0029;
            break;
        case ARCHIVE_LISTENER_MODE_1:
            Archive_Leaf_0097(gStaticData_0033, &(*cam_b_slot)->pos);
            version = gStaticData_0029;
            break;
        case ARCHIVE_LISTENER_MODE_2:
            if (gs->cam_override_active != 0) {
                Archive_Leaf_0097(&override_pos, &gs->cam_override_node->pos);
                Archive_Leaf_0097(gStaticData_0033, &override_pos);
            } else {
                Archive_Leaf_0097(gStaticData_0033, &(*cam_a_slot)->pos);
            }
            version = gStaticData_0029;
            break;
        default:
            break;
        }
        *cached_stamp = version;
    }
    return gStaticData_0033;
}

void * Archive_Leaf_0159(void) {
    return gStaticData_0034;
}

void * Archive_Step_0160(void) {
    void *listener_raw = gStaticData_0027;
    ArchiveAudioListenerState *listener = listener_raw;

    if (gStaticData_0044 != listener->version) {
        void *cam_a_raw = gStaticData_1622;
        ArchiveCameraNode **cam_a_slot = cam_a_raw;
        void *cam_b_raw = gStaticData_1627;
        ArchiveCameraNode **cam_b_slot = cam_b_raw;

        if ((listener->mode == 0) || (listener->mode != 1)) {
            ArchiveCameraNode *cam_a = *cam_a_slot;
            Archive_Leaf_0096(gStaticData_0031, &cam_a->forward, &cam_a->pos);
        } else {
            ArchiveCameraNode *cam_b = *cam_b_slot;
            Archive_Leaf_0096(gStaticData_0031, &cam_b->forward, &cam_b->pos);
        }
        gStaticData_0044 = gStaticData_0029;
    }
    return gStaticData_0031;
}

void * Archive_Step_0161(void) {
    if (gStaticData_0045 != gStaticData_0029) {
        Archive_Leaf_0104(gStaticData_0032, gStaticData_0561, Archive_Step_0160());
        gStaticData_0045 = gStaticData_0029;
    }
    return gStaticData_0032;
}

void Archive_Step_0162(s32 enabled) {
    void *listener_raw = gStaticData_0027;
    ArchiveAudioListenerState *listener = listener_raw;

    if (enabled != 0) {
        listener->flags |= LISTENER_FLAG_ENABLED;
    } else {
        listener->flags &= ~LISTENER_FLAG_ENABLED;
    }
    Archive_Step_0233(enabled);
    Archive_Step_0224(enabled);
}

s32 Archive_Leaf_0163(void) {
    void *listener_raw = gStaticData_0027;
    ArchiveAudioListenerState *listener = listener_raw;

    return (listener->flags & LISTENER_FLAG_ENABLED) != 0U;
}

void Archive_Step_0164(s32 param) {
    Archive_Step_0232(param);
    Archive_Step_0224(param);
}

void Archive_Step_0165(s32 param) {
    Archive_Step_0232(param);
    Archive_Step_0224(param);
}

void Archive_Step_0166(s32 cmd, s32 param) {
    Audio_Leaf_0011(cmd & 0xFF, param & 0xFF);
}

void Archive_Step_0167(void) {
    Audio_Leaf_0012();
}

void Archive_Step_0168(s32 enable) {
    if (enable != 0) {
        Archive_Step_0166(1, 0xA);
        return;
    }
    Archive_Step_0167();
}

f32 Archive_Math_0169(f32 dist, void *params_ptr) {
    ArchiveFalloffParams *params = params_ptr;
    f32 min_gain;

    if (params == NULL) {
        params = Archive_Leaf_0155();
    }
    min_gain = params->min_gain;
    return ((params->max_gain - min_gain) *
            (1.0f - Archive_Leaf_0117(dist, params->min_dist, params->max_dist))) +
           min_gain;
}

f32 Archive_Math_0170(void *pos_ptr, void *ref_vec_ptr) {
    Vec3f ref_dir;
    f32 angle_val = 0.0f;
    f32 normalized;

    if (ref_vec_ptr != NULL) {
        Archive_Leaf_0104(&ref_dir, gStaticData_0561, ref_vec_ptr);
        /* TODO: Archive_Math_0105 returns s32 in binary; game_api.h declares void. */
        Archive_Math_0105(pos_ptr, &ref_dir);
    } else {
        /* TODO: Archive_Math_0105 returns s32 in binary; game_api.h declares void. */
        Archive_Math_0105(pos_ptr, Archive_Step_0161());
    }
    normalized = angle_val / AUDIO_PAN_SCALE;
    if (normalized < 0.0f) {
        normalized = -normalized;
    }
    return (normalized * 2.0f) - 1.0f;
}

static s32 Archive_EvalSpatialAudio(f32 *out_pan, f32 *out_vol, Vec3f *delta, ArchiveFalloffParams *params) {
    f32 dist = 0.0f;
    s32 in_range = 0;

    if (params == NULL) {
        params = Archive_Leaf_0155();
    }
    /* TODO: Archive_Math_0093 returns f32 in binary; game_api.h declares void. */
    Archive_Math_0093(delta);
    if (dist < params->min_dist) {
        *out_pan = 0.0f;
    } else {
        *out_pan = Archive_Math_0170(delta, NULL);
    }
    *out_vol = Archive_Math_0169(dist, params);
    if (dist <= params->max_dist) {
        in_range = 1;
    }
    return in_range;
}

s32 Archive_Math_0171(void *out_pan_ptr, void *out_vol_ptr, s32 source_pos, void *params_ptr) {
    f32 *out_pan = out_pan_ptr;
    f32 *out_vol = out_vol_ptr;
    ArchiveFalloffParams *params = params_ptr;
    Vec3f delta;

    Archive_Leaf_0096(&delta, Archive_AddrToPtr(source_pos), Archive_Step_0158());
    return Archive_EvalSpatialAudio(out_pan, out_vol, &delta, params);
}

s32 Archive_Math_0172(void *out_pan_ptr, void *out_vol_ptr, s32 pos_a, s32 pos_b, void *params_ptr) {
    f32 *out_pan = out_pan_ptr;
    f32 *out_vol = out_vol_ptr;
    ArchiveFalloffParams *params = params_ptr;
    Vec3f delta;

    Archive_Math_0113(&delta, Archive_AddrToPtr(pos_a), Archive_AddrToPtr(pos_b), Archive_Step_0158());
    return Archive_EvalSpatialAudio(out_pan, out_vol, &delta, params);
}

void Archive_Math_0173(s32 pos_a, s32 pos_b, f32 dt_frames) {
    void *listener_pos = Archive_Step_0158();
    f32 prev_dist = 0.0f;
    f32 cur_dist = 0.0f;

    /* TODO: Archive_Step_0092 returns f32 in binary; game_api.h declares void. */
    Archive_Step_0092(Archive_Leaf_0159(), Archive_AddrToPtr(pos_b));
    Archive_Step_0092(listener_pos, Archive_AddrToPtr(pos_a));
    Archive_Leaf_0118(
        ((prev_dist - cur_dist) / (dt_frames / DOPPLER_FRAME_RATE)) * DOPPLER_RANGE_LIMIT,
        -DOPPLER_RANGE_LIMIT,
        DOPPLER_RANGE_LIMIT);
}

void Archive_Math_0174(u16 sfx_id) {
    ArchiveAudioCommand cmd;

    Archive_Leaf_0137(&cmd, 0, sfx_id, 0.0f, 0.0f);
    Archive_Step_0150(System_GetActiveSlot(), &cmd);
}

void Archive_Math_0175(u16 sfx_id, f32 pan, f32 vol) {
    ArchiveAudioCommand cmd;
    f32 clamped_pan = Archive_Leaf_0118(pan, -1.0f, 1.0f);
    f32 clamped_vol = Archive_Leaf_0118(vol, 0.0f, 1.0f);

    Archive_Leaf_0137(&cmd, 4, sfx_id, clamped_pan, clamped_vol);
    Archive_Step_0150(System_GetActiveSlot(), &cmd);
}

void Archive_Math_0176(u16 sfx_id, void *source_pos) {
    Archive_SubmitSpatialSfx(3, sfx_id, source_pos);
}

void Archive_Math_0177(u16 sfx_id, s32 source_pos) {
    Archive_SubmitSpatialSfx(1, sfx_id, Archive_AddrToPtr(source_pos));
}

void Archive_Math_0178(u16 sfx_id, s32 source_pos) {
    Archive_SubmitSpatialSfx(2, sfx_id, Archive_AddrToPtr(source_pos));
}

void Archive_Math_0179(u16 sfx_id, s32 source_pos, f32 vol_scale) {
    ArchiveFalloffParams params;
    ArchiveAudioCommand cmd;
    f32 pan;
    f32 vol;

    Archive_InitClampedFalloff(&params);
    Archive_Math_0171(&pan, &vol, source_pos, &params);
    vol = Archive_Leaf_0118(vol * vol_scale, 0.0f, 1.0f);
    Archive_Leaf_0137(&cmd, 3, sfx_id, pan, vol);
    Archive_Step_0150(System_GetActiveSlot(), &cmd);
}
