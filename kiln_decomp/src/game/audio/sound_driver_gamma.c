/* Audio sequence track driver: vibrato, modulation, pitch slide, loops, and volume commands. */

#include "game_api.h"
#include "audio/sound_driver_gamma.h"

static inline u8 **Gamma_SeqPtrSlot(void) {
    void *raw = gWorkMem_0259;
    u8 **slot = raw;
    return slot;
}

static inline SoundDriverGammaAudioTrackState *Gamma_ActiveTrack(void) {
    void *raw = gWorkMem_0260;
    SoundDriverGammaAudioTrackState **slot = raw;
    return *slot;
}

void Audio_Leaf_0078(void) {
    u8 **seq_slot = Gamma_SeqPtrSlot();
    u8 *seq = *seq_slot;
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();
    u8 delay_or_fade;
    u8 rate;
    u8 depth_byte;

    delay_or_fade = *seq++;
    if (delay_or_fade < 0x64U) {
        track->vibrato_delay_init = delay_or_fade;
    } else {
        track->vibrato_delay_init = 0;
        track->vibrato_fade_init = delay_or_fade - 0x64U;
    }

    rate = *seq++;
    if (rate < 0x40U) {
        if (rate < 0x20U) {
            rate = (u8)((rate << 3) & 0xFFU);
            track->vibrato_step = 1;
        } else {
            rate = (u8)((rate << 2) & 0xFFU);
            track->vibrato_step = 2;
        }
    } else if (rate < 0x80U) {
        rate = (u8)((rate << 1) & 0xFFU);
        track->vibrato_step = 4;
    } else if (rate == 0xFFU) {
        track->vibrato_step = 0x10;
    } else {
        track->vibrato_step = 8;
    }
    track->vibrato_rate = rate;

    depth_byte = *seq++;
    track->vibrato_depth_target = (u16)(depth_byte << 8);
    *seq_slot = seq;

    if (track->vibrato_fade_init != 0) {
        track->vibrato_depth_step = (u16)((s32)track->vibrato_depth_target / (s32)track->vibrato_fade_init);
    }
}

void Audio_Leaf_0079(void) {
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();

    track->vibrato_delay = track->vibrato_delay_init;
    track->vibrato_fade = track->vibrato_fade_init;
    if (track->vibrato_fade_init == 0) {
        track->vibrato_depth = track->vibrato_depth_target;
    } else {
        track->vibrato_depth = 0;
    }
    track->vibrato_phase = 0;
    track->vibrato_table_idx = (u8)track->vibrato_phase;
}

void Audio_Step_0080(void) {
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();

    if (track->vibrato_delay != 0) {
        track->vibrato_delay--;
        return;
    }

    if (track->vibrato_fade != 0) {
        track->vibrato_fade--;
        if (track->vibrato_fade != 0) {
            track->vibrato_depth += track->vibrato_depth_step;
        } else {
            track->vibrato_depth = track->vibrato_depth_target;
        }
    }

    Audio_Leaf_0081();
}

void Audio_Leaf_0081(void) {
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();
    void *table_raw = &gStaticData_0475;
    const u8 *vib_table = table_raw;
    u16 phase;
    u16 depth;
    s32 scaled;

    if (track->vibrato_delay != 0) {
        return;
    }

    track->vibrato_phase += track->vibrato_rate;
    phase = track->vibrato_phase;
    if (phase >= 0x100U) {
        track->vibrato_phase = phase & 0xFFU;
        track->update_flags |= 0x02U;
        track->vibrato_table_idx = (track->vibrato_table_idx + track->vibrato_step) & 0x3FU;
        depth = track->vibrato_depth;
        if (depth < 0x8000U) {
            track->vibrato_offset = (s16)(depth >> 7);
            scaled = (s32)((u32)vib_table[track->vibrato_table_idx & 0x1FU] * (u32)(u16)track->vibrato_offset) >> 8;
        } else {
            track->vibrato_offset = (s16)((depth >> 8) & 0x7FU);
            track->vibrato_offset += 2;
            scaled = (s32)((u32)vib_table[track->vibrato_table_idx & 0x1FU] * (u32)(u16)track->vibrato_offset) >> 1;
        }
        track->vibrato_offset = (s16)scaled;
        if (track->vibrato_table_idx >= 0x20U) {
            track->vibrato_offset = -track->vibrato_offset;
        }
    }
}

void Audio_Leaf_0082(void) {
    u8 **seq_slot = Gamma_SeqPtrSlot();
    u8 *seq = *seq_slot;
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();
    u8 fade;

    fade = *seq++;
    track->vibrato_fade_init = fade;
    *seq_slot = seq;

    if (fade != 0) {
        track->vibrato_depth_step = (u16)((s32)track->vibrato_depth_target / (s32)track->vibrato_fade_init);
    }
}

void Audio_Leaf_0083(void) {
    u8 **seq_slot = Gamma_SeqPtrSlot();
    u8 *seq = *seq_slot;
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();
    u16 mask_hi;
    u16 mask_lo;

    track->mod_rate = *seq++;
    mask_hi = (u16)((*seq++) << 8);
    mask_lo = *seq++;
    track->mod_mask = (u16)(mask_hi + mask_lo);
    *seq_slot = seq;

    track->mod_table_idx = 0;
    track->mod_phase = track->mod_table_idx;
    if (track->mod_rate == 0) {
        track->mod_offset = 0;
    }
}

void Audio_Leaf_0084(void) {
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();
    void *table_raw = &gStaticData_0476;
    const u8 *mod_table = table_raw;
    u16 phase;

    track->mod_phase += track->mod_rate;
    phase = track->mod_phase;
    if (phase >= 0x100U) {
        track->mod_phase = phase & 0xFFU;
        track->update_flags |= 0x02U;
        track->mod_offset = mod_table[track->mod_table_idx];
        track->mod_table_idx = (track->mod_table_idx + 1U) & 0x7FU;
        track->mod_offset = (u16)(track->mod_offset + (mod_table[track->mod_table_idx] << 8));
        track->mod_offset &= track->mod_mask;
    }
}

void Audio_Leaf_0085(void) {
    u8 **seq_slot = Gamma_SeqPtrSlot();

    *seq_slot += 3;
}

void Audio_Leaf_0086(void) {
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();
    s32 delta;
    u32 denom;

    delta = track->slide_target - track->cur_pitch;
    denom = (((u32)track->slide_duration << 16) / (u32)track->tempo_scale) + 1U;
    denom &= 0xFFFFU;
    track->slide_step = delta / (s32)denom;
    if (track->slide_step == 0) {
        if (delta < 0) {
            track->slide_step--;
        } else {
            track->slide_step++;
        }
    }
}

void Audio_Step_0087(void) {
    u8 **seq_slot = Gamma_SeqPtrSlot();
    u8 *seq = *seq_slot;
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();
    u8 cmd;
    u8 target_note;

    cmd = *seq++;
    *seq_slot = seq;
    if (cmd == 0xE4U) {
        if ((gWorkMem_0232 < 0x14U) && (track->slide_rate == 0)) {
            track->slide_mode = 0;
            track->slide_delay = *seq++;
            track->slide_duration = *seq++;
            target_note = *seq++;
            *seq_slot = seq;
            track->slide_target = track->cur_pitch + (((s32)target_note - (s32)track->base_note) * 256);
            Audio_Leaf_0086();
        } else {
            seq += 3;
            *seq_slot = seq;
        }
        track->seq_cursor = *seq_slot;
    }
}

void Audio_Step_0088(void) {
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();

    if (track->slide_mode == 0) {
        if (track->slide_delay != 0) {
            track->slide_delay--;
            return;
        }
        track->update_flags |= 0x02U;
        track->slide_duration--;
        if (track->slide_duration != 0) {
            track->cur_pitch += track->slide_step;
        } else {
            track->cur_pitch = track->slide_target;
        }
        return;
    }

    Audio_Leaf_0093();
}

void Audio_Step_0089(void) {
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();

    if (track->slide_mode == 0) {
        if (track->slide_delay == 0) {
            track->update_flags |= 0x02U;
            track->cur_pitch += track->slide_step;
        }
    } else {
        Audio_Leaf_0093();
    }
}

void Audio_Leaf_0090(void) {
    u8 **seq_slot = Gamma_SeqPtrSlot();
    u8 *seq = *seq_slot;
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();
    s8 pitch_delta;

    track->slide_mode = 0;
    track->saved_slide_delay = *seq++;
    track->saved_slide_duration = *seq++;
    pitch_delta = (s8)(*seq++);
    track->slide_rate = (s16)(pitch_delta * 256);
    *seq_slot = seq;
}

void Audio_Step_0091(void) {
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();

    if (track->slide_mode == 0) {
        track->slide_delay = track->saved_slide_delay;
        track->slide_duration = track->saved_slide_duration;
        track->slide_target = track->cur_pitch;
        track->cur_pitch -= track->slide_rate;
        Audio_Leaf_0086();
        return;
    }

    track->slide_target = track->cur_pitch;
    track->cur_pitch = track->slide_step;
    track->slide_duration = 1;
}

void Audio_Leaf_0092(void) {
    u8 **seq_slot = Gamma_SeqPtrSlot();
    u8 *seq = *seq_slot;
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();

    track->slide_mode = 1;
    track->slide_rate = (s16)(*seq++);
    *seq_slot = seq;
}

void Audio_Leaf_0093(void) {
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();
    s32 cur;
    s32 diff;
    s32 abs_diff;
    s32 step;

    track->update_flags |= 0x02U;
    cur = track->cur_pitch;
    diff = track->slide_target - cur;
    abs_diff = (diff < 0) ? -diff : diff;
    step = ((s32)track->slide_rate * abs_diff) >> 8;
    if (step == 0) {
        step = 1;
    }

    if (diff < 0) {
        track->cur_pitch = cur - step;
        if (track->cur_pitch < track->slide_target) {
            track->cur_pitch = track->slide_target;
        }
    } else {
        track->cur_pitch = cur + step;
        if (track->cur_pitch > track->slide_target) {
            track->cur_pitch = track->slide_target;
        }
    }

    if (track->slide_target == track->cur_pitch) {
        track->slide_duration = 0;
    }
}

static inline void Gamma_BeginLoop(u8 *seq_ptr, u8 *counter, u8 **loop_ptr, s16 *delta, s16 *pitch_offset) {
    *counter = 0;
    *loop_ptr = seq_ptr;
    *delta = 0;
    *pitch_offset = *delta;
}

static inline void Gamma_StepLoop(u8 **seq_slot, u8 *counter, u8 *loop_ptr, s16 *delta, s16 *pitch_offset) {
    u8 *seq = *seq_slot;
    u8 count = *seq++;

    (*counter)++;
    if ((count == 0) || (*counter != count)) {
        s8 delta_step = (s8)(*seq++);
        s8 pitch_step = (s8)(*seq++);

        *delta = (s16)(*delta + delta_step);
        *pitch_offset = (s16)(*pitch_offset + (pitch_step * 8));
        *seq_slot = loop_ptr;
        return;
    }

    *delta = 0;
    *pitch_offset = *delta;
    *seq_slot = seq + 2;
}

void Audio_Leaf_0094(void) {
    u8 **seq_slot = Gamma_SeqPtrSlot();
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();

    Gamma_BeginLoop(*seq_slot, &track->loop1_counter, &track->loop1_ptr, &track->loop1_delta, &track->loop1_pitch_offset);
}

void Audio_Leaf_0095(void) {
    u8 **seq_slot = Gamma_SeqPtrSlot();
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();

    Gamma_StepLoop(seq_slot, &track->loop1_counter, track->loop1_ptr, &track->loop1_delta, &track->loop1_pitch_offset);
}

void Audio_Leaf_0096(void) {
    u8 **seq_slot = Gamma_SeqPtrSlot();
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();

    Gamma_BeginLoop(*seq_slot, &track->loop2_counter, &track->loop2_ptr, &track->loop2_delta, &track->loop2_pitch_offset);
}

void Audio_Leaf_0097(void) {
    u8 **seq_slot = Gamma_SeqPtrSlot();
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();

    Gamma_StepLoop(seq_slot, &track->loop2_counter, track->loop2_ptr, &track->loop2_delta, &track->loop2_pitch_offset);
}

void Audio_Leaf_0098(void) {
    u8 **seq_slot = Gamma_SeqPtrSlot();
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();

    track->jump_ptr = *seq_slot;
}

void Audio_Leaf_0099(void) {
    u8 **seq_slot = Gamma_SeqPtrSlot();
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();

    *seq_slot = track->jump_ptr;
}

void Audio_Leaf_0100(void) {
    u8 **seq_slot = Gamma_SeqPtrSlot();
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();

    track->sub_state = 0;
    track->sub_target_ptr = *seq_slot;
}

void Audio_Leaf_0101(void) {
    u8 **seq_slot = Gamma_SeqPtrSlot();
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();

    switch (track->sub_state) {
        case AUDIO_SUB_PHASE_INIT:
            track->sub_state++;
            break;
        case AUDIO_SUB_PHASE_CALL:
            track->sub_state++;
            track->sub_return_ptr = *seq_slot;
            *seq_slot = track->sub_target_ptr;
            break;
        case AUDIO_SUB_PHASE_RETURN:
            track->sub_state--;
            *seq_slot = track->sub_return_ptr;
            break;
    }
}

void Audio_Step_0102(void) {
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();
    u8 **seq_slot = Gamma_SeqPtrSlot();
    u8 *seq = *seq_slot;
    void *offset_raw = &gWorkMem_0247;
    const u8 *vol_offsets = offset_raw;
    void *voices_raw = &gWorkMem_0258;
    AudioVoiceEntry *voices = voices_raw;
    s32 bank_idx;
    u8 base_vol;
    s32 vol;

    bank_idx = 1;
    if ((track->state_flags & 0x7FFFU) < 0x100U) {
        bank_idx = 0;
    }

    base_vol = *seq++;
    *seq_slot = seq;

    vol = (s32)((base_vol + vol_offsets[bank_idx]) & 0xFFU);
    if (vol >= 0x80) {
        vol = 0x7F;
    }

    if (track->channel_volume != (u8)vol) {
        void *arg0_raw = &gStaticData_0484;
        const u32 *arg0_word = arg0_raw;
        s32 (*notify_voice)(u32, void *, s32, void *) = __osSdkHelper_127;

        track->channel_volume = (u8)vol;
        notify_voice(*arg0_word, &voices[gWorkMem_0232], vol, track);
    }
}

void Audio_Leaf_0103(void) {
    u8 **seq_slot = Gamma_SeqPtrSlot();
    u8 *seq = *seq_slot;
    SoundDriverGammaAudioTrackState *track = Gamma_ActiveTrack();

    track->track_byte_0c = *seq++;
    *seq_slot = seq;
}
