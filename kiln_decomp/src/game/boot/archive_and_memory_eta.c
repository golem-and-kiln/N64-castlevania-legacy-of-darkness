/* Spatial sound emitter management and address range validation helpers. */

#include "game_api.h"
#include "boot/archive_and_memory_eta.h"
#include <string.h>

#define SOUND_EMITTER_FLAG_ACTIVE       0x01U
#define SOUND_EMITTER_FLAG_STOPPING     0x02U
#define SOUND_EMITTER_FLAG_DOPPLER      0x04U
#define SOUND_EMITTER_FLAG_LOCK_POS     0x08U
#define SOUND_EMITTER_FLAG_LOCK_DIR     0x10U
#define SOUND_EMITTER_FLAG_ATTENUATE    0x20U
#define SOUND_EMITTER_FLAG_MUTED        0x40U
#define SOUND_EMITTER_FLAG_CENTER_PAN   0x80U

#define SOUND_EMITTER_MODE_POINT        0U
#define SOUND_EMITTER_MODE_SEGMENT      1U
#define SOUND_EMITTER_MODE_NONE         0xFFU

#define SOUND_CMD_PAN                   5
#define SOUND_CMD_VOLUME                6
#define SOUND_CMD_PITCH                 7

#define SOUND_DOPPLER_MAX_SPEED         55.0f

static void emitter_dispatch_cmd(s8 cmd_type, u16 sound_id, void *value_bits) {
    u32 cmd_packet[3];
    f32 value = 0.0f;

    memcpy(&value, &value_bits, sizeof(value));
    Archive_Leaf_0137(cmd_packet, cmd_type, sound_id, value, 0.0f);
    Archive_Step_0150(System_GetActiveSlot(), cmd_packet);
}

static void emitter_apply_spatial_result(SoundEmitterState *emitter, s32 in_range, f32 pan, f32 volume, s32 apply_doppler) {
    if (in_range != 0) {
        s32 pan_bits = 0;

        if (emitter->is_playing == 0) {
            Archive_Step_0187(emitter);
        }
        memcpy(&pan_bits, &pan, sizeof(pan_bits));
        Archive_Step_0189(emitter, pan_bits);
        Archive_Math_0190(emitter, volume);
        if ((apply_doppler != 0) && (emitter->flags & SOUND_EMITTER_FLAG_DOPPLER)) {
            Archive_Step_0196(emitter);
        }
    } else if (emitter->is_playing != 0) {
        Archive_Step_0188(emitter);
    }

    emitter->is_playing = in_range;
}

s32 Archive_Math_0180(u16 sound_id, s32 pos_arg) {
    u32 cmd_packet[3];
    void *active_slot;
    f32 pan_value = 0.0f;
    f32 volume_value = 0.0f;

    active_slot = System_GetActiveSlot();
    Archive_Math_0171(&pan_value, &volume_value, pos_arg, NULL);

    Archive_Leaf_0137(cmd_packet, SOUND_CMD_PAN, sound_id, pan_value, 0.0f);
    if (Archive_Step_0150(active_slot, cmd_packet) == 0) {
        return 0;
    }

    Archive_Leaf_0137(cmd_packet, SOUND_CMD_VOLUME, sound_id, volume_value, 0.0f);
    if (Archive_Step_0150(active_slot, cmd_packet) == 0) {
        return 0;
    }

    return 1;
}

void Archive_Math_0181(s32 sound_id, void *value_bits) {
    emitter_dispatch_cmd(SOUND_CMD_PAN, (u16)(sound_id & CVL_ID_NONE), value_bits);
}

void Archive_Math_0182(u16 sound_id, void *value_bits) {
    emitter_dispatch_cmd(SOUND_CMD_VOLUME, sound_id, value_bits);
}

void Archive_Math_0183(u16 sound_id, void *value_bits) {
    emitter_dispatch_cmd(SOUND_CMD_PITCH, sound_id, value_bits);
}

void Archive_Step_0184(s32 sound_id) {
    Archive_Math_0174((u16)(sound_id & CVL_ID_NONE));
}

void Archive_Leaf_0185(void *emitter_ptr) {
    SoundEmitterState *emitter = emitter_ptr;

    emitter->mode = SOUND_EMITTER_MODE_NONE;
    emitter->flags &= SOUND_EMITTER_FLAG_ACTIVE;
    emitter->is_playing = 0;
    emitter->sound_id = 0;
}

s32 StatusRecord_IsActiveBitSet(void *emitter_ptr) {
    SoundEmitterState *emitter = emitter_ptr;

    return (emitter->flags & SOUND_EMITTER_FLAG_ACTIVE) != 0;
}

void Archive_Leaf_0186(void *emitter_ptr, s32 enabled) {
    SoundEmitterState *emitter = emitter_ptr;

    if (enabled != 0) {
        emitter->flags |= SOUND_EMITTER_FLAG_ACTIVE;
        return;
    }
    emitter->flags &= ~SOUND_EMITTER_FLAG_ACTIVE;
}

void Archive_Step_0187(void *emitter_ptr) {
    SoundEmitterState *emitter = emitter_ptr;

    if (Archive_Step_0208(emitter) == 0) {
        Archive_Math_0174(emitter->sound_id);
        Archive_Math_0182(emitter->sound_id, NULL);
    }
}

void Archive_Step_0188(void *emitter_ptr) {
    SoundEmitterState *emitter = emitter_ptr;

    if (Archive_Step_0208(emitter) == 0) {
        Archive_Math_0174((u16)((emitter->sound_id | CVL_FLAG_HIGH_BIT16) & CVL_ID_NONE));
    }
}

void Archive_Step_0189(void *emitter_ptr, s32 pan_bits) {
    SoundEmitterState *emitter = emitter_ptr;
    s32 effective_pan = pan_bits;
    void *pan_ptr = NULL;

    if ((gWorkMem_0496 & 1) == 0) {
        if (emitter->flags & SOUND_EMITTER_FLAG_CENTER_PAN) {
            effective_pan = 0;
        }
        memcpy(&pan_ptr, &effective_pan, sizeof(effective_pan));
        Archive_Math_0181(emitter->sound_id, pan_ptr);
    }
}

void Archive_Math_0190(void *emitter_ptr, f32 volume) {
    SoundEmitterState *emitter = emitter_ptr;
    f32 scaled_volume = volume;
    void *vol_ptr = NULL;
    u32 flags = emitter->flags;

    if (flags & SOUND_EMITTER_FLAG_MUTED) {
        scaled_volume = 0.0f;
    } else if (flags & SOUND_EMITTER_FLAG_ATTENUATE) {
        scaled_volume *= gStaticData_0567;
    }

    memcpy(&vol_ptr, &scaled_volume, sizeof(scaled_volume));
    Archive_Math_0182(emitter->sound_id, vol_ptr);
}

void Archive_Leaf_0191(void *emitter_ptr, s32 muted) {
    SoundEmitterState *emitter = emitter_ptr;

    if (muted != 0) {
        emitter->flags |= SOUND_EMITTER_FLAG_MUTED;
        return;
    }
    emitter->flags &= ~SOUND_EMITTER_FLAG_MUTED;
}

void Archive_Math_0192(void *emitter_ptr) {
    SoundEmitterState *emitter = emitter_ptr;
    SoundListenerState *listener_src = Archive_Leaf_0155();

    if ((emitter->flags & SOUND_EMITTER_FLAG_LOCK_POS) == 0) {
        emitter->listener.param_0 = listener_src->param_0;
        emitter->listener.param_1 = listener_src->param_1;
    }
    if ((emitter->flags & SOUND_EMITTER_FLAG_LOCK_DIR) == 0) {
        emitter->listener.param_2 = listener_src->param_2;
        emitter->listener.param_3 = listener_src->param_3;
    }
}

void Archive_Step_0193(void *emitter_ptr) {
    SoundEmitterState *emitter = emitter_ptr;

    if (emitter->flags & SOUND_EMITTER_FLAG_STOPPING) {
        Archive_Step_0198(emitter);
        return;
    }

    switch (emitter->mode) {
    case SOUND_EMITTER_MODE_POINT:
        Archive_Step_0194(emitter);
        break;
    case SOUND_EMITTER_MODE_SEGMENT:
        Archive_Step_0195(emitter);
        break;
    }
}

void Archive_Step_0194(void *emitter_ptr) {
    SoundEmitterState *emitter = emitter_ptr;
    void *pos_ptr = &emitter->pos;
    s32 pos_arg = 0;
    f32 pan = 0.0f;
    f32 volume = 0.0f;
    s32 in_range;

    Archive_Math_0192(emitter);
    memcpy(&pos_arg, &pos_ptr, sizeof(pos_arg));
    in_range = Archive_Math_0171(&pan, &volume, pos_arg, &emitter->listener);
    emitter_apply_spatial_result(emitter, in_range, pan, volume, 1);
}

void Archive_Step_0195(void *emitter_ptr) {
    SoundEmitterState *emitter = emitter_ptr;
    void *pos_ptr = &emitter->pos;
    void *end_ptr = &emitter->end_pos;
    s32 pos_arg = 0;
    s32 end_arg = 0;
    f32 pan = 0.0f;
    f32 volume = 0.0f;
    s32 in_range;

    Archive_Math_0192(emitter);
    memcpy(&pos_arg, &pos_ptr, sizeof(pos_arg));
    memcpy(&end_arg, &end_ptr, sizeof(end_arg));
    in_range = Archive_Math_0172(&pan, &volume, pos_arg, end_arg, &emitter->listener);
    emitter_apply_spatial_result(emitter, in_range, pan, volume, 0);
}

void Archive_Step_0196(void *emitter_ptr) {
    SoundEmitterState *emitter = emitter_ptr;
    void *pos_ptr = &emitter->pos;
    void *end_ptr = &emitter->end_pos;
    s32 pos_arg = 0;
    s32 end_arg = 0;

    memcpy(&pos_arg, &pos_ptr, sizeof(pos_arg));
    memcpy(&end_arg, &end_ptr, sizeof(end_arg));
    /* Archive_Math_0173 is prototyped as void in game_api.h; invoke it and pass NULL pitch value. */
    Archive_Math_0173(pos_arg, end_arg, SOUND_DOPPLER_MAX_SPEED);
    Archive_Math_0183(emitter->sound_id, NULL);
}

void Archive_Leaf_0197(void *emitter_ptr) {
    SoundEmitterState *emitter = emitter_ptr;

    emitter->flags |= SOUND_EMITTER_FLAG_STOPPING;
}

void Archive_Step_0198(void *emitter_ptr) {
    SoundEmitterState *emitter = emitter_ptr;

    if (Archive_Step_0208(emitter) != 0) {
        Archive_Leaf_0186(emitter, 0);
        return;
    }

    if (Archive_Step_0136(emitter->sound_id) != 0) {
        Archive_Math_0174((u16)((emitter->sound_id | CVL_FLAG_HIGH_BIT16) & CVL_ID_NONE));
        return;
    }

    Archive_Leaf_0186(emitter, 0);
}

void Archive_Leaf_0199(void *slot_ptr) {
    void **slot = slot_ptr;

    *slot = NULL;
}

s32 Archive_Step_0200(s32 handle) {
    u32 addr = Archive_Leaf_0201((u32)handle);

    if (addr != 0U) {
        void *start_ptr = Archive_Leaf_0203();
        u32 start_addr = 0U;

        memcpy(&start_addr, &start_ptr, sizeof(start_addr));
        if ((addr >= start_addr) && (addr < Archive_Leaf_0204())) {
            return 1;
        }
    }

    return 0;
}

u32 Archive_Leaf_0201(u32 value) {
    return value;
}

void *Archive_Leaf_0202(void *ptr) {
    return ptr;
}

void *Archive_Leaf_0203(void) {
    return &gStaticData_0042;
}

u32 Archive_Leaf_0204(void) {
    void *addr = &gStaticData_0043;
    u32 result = 0U;

    memcpy(&result, &addr, sizeof(result));
    return result;
}
