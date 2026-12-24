/* Sequence track envelope, volume, expression, pan, pitch, and FX control handlers. */

#include "game_api.h"
#include "audio/sound_driver_beta.h"

static AudioTrackState *audio_get_active_track(void) {
    void *raw_track_slot = &gWorkMem_0260;
    AudioTrackState **track_slot = raw_track_slot;
    return *track_slot;
}

static u8 audio_read_seq_u8(void) {
    void *raw_cursor_slot = &gWorkMem_0259;
    u8 **cursor_slot = raw_cursor_slot;
    u8 value = **cursor_slot;

    *cursor_slot = *cursor_slot + 1;
    return value;
}

static const u16 *audio_get_env_table_end(void) {
    void *raw_table = &gStaticData_0474;
    return raw_table;
}

static const u16 *audio_get_decay_table_end(void) {
    void *raw_table = &gStaticData_0472;
    return raw_table;
}

static const AudioEnvStepEntry *audio_get_release_table_end(void) {
    void *raw_table = &gStaticData_0473;
    return raw_table;
}

void Audio_Step_0052(void) {
    AudioTrackState *track = audio_get_active_track();

    track->env_timer = 0;
    if (track->attack_time != 0) {
        track->env_level = 0x20;
        Audio_Step_0050();
        track = audio_get_active_track();
        track->env_phase = AUDIO_ENV_PHASE_ATTACK;
        track->env_level = 0x100;
        track->env_timer = track->attack_time;
        Audio_Step_0050();
        return;
    }

    track->env_level = 0x100;
    Audio_Step_0050();
    Audio_Step_0053();
}

void Audio_Step_0053(void) {
    AudioTrackState *track = audio_get_active_track();

    if (track->sustain_drop != 0) {
        track->env_phase = AUDIO_ENV_PHASE_DECAY;
        track->env_level = track->env_level - track->sustain_drop;
        track->env_timer = track->decay_time;
        Audio_Step_0050();
        return;
    }

    Audio_Step_0054();
}

void Audio_Step_0054(void) {
    AudioTrackState *track = audio_get_active_track();

    track->env_phase = AUDIO_ENV_PHASE_SUSTAIN;
    if (track->sustain_time != 0) {
        track->env_level = 0;
        track->env_timer = track->sustain_time;
        Audio_Step_0050();
    }
}

void Audio_Step_0055(void) {
    AudioTrackState *track = audio_get_active_track();

    track->env_phase = AUDIO_ENV_PHASE_RELEASE;
    track->env_level = 0;
    track->env_timer = track->release_time;
    Audio_Step_0050();
}

void Audio_Step_0056(void) {
    AudioTrackState *track = audio_get_active_track();

    track->mute_flag = 1;
    track->env_phase = AUDIO_ENV_PHASE_RELEASE;
    track->env_level = 0;
    track->env_timer = 1;
    Audio_Step_0050();
}

void Audio_Step_0057(void) {
    AudioTrackState *track = audio_get_active_track();

    track->env_timer = track->env_timer - 1;
    if (track->gate_timer != 0) {
        track->gate_timer = track->gate_timer - 1;
    }

    if (track->env_timer == 0) {
        switch (track->env_phase) {
        case AUDIO_ENV_PHASE_ATTACK:
            Audio_Step_0053();
            return;
        case AUDIO_ENV_PHASE_DECAY:
            Audio_Step_0054();
            break;
        }
    }
}

void Audio_Leaf_0058(void) {
    u8 vol_byte = audio_read_seq_u8();
    AudioTrackState *track = audio_get_active_track();

    track->volume = vol_byte << 8;
    track->volume_fade_frames = 0;
}

void Audio_Leaf_0059(void) {
    AudioTrackState *track = audio_get_active_track();
    s32 target_scaled;

    track->volume_fade_frames = audio_read_seq_u8();
    track->volume_target = audio_read_seq_u8();
    target_scaled = (s32)track->volume_target << 8;
    track->volume_fade_step = (target_scaled - (s32)track->volume) / (s32)track->volume_fade_frames;
}

void Audio_Leaf_0060(void) {
    AudioTrackState *track = audio_get_active_track();

    track->volume_fade_frames = track->volume_fade_frames - 1;
    if (track->volume_fade_frames != 0) {
        s32 next_vol = (s32)track->volume + (s32)track->volume_fade_step;

        if (next_vol < 0x100) {
            next_vol = 0x100;
        } else if (next_vol >= 0xFF01) {
            next_vol = 0xFF00;
        }
        track->volume = next_vol;
        return;
    }

    track->volume = track->volume_target << 8;
}

void Audio_Step_0061(void) {
    AudioTrackState *track = audio_get_active_track();
    u32 pan_bits = track->flags_and_vol & 0x7F0000U;
    void *raw_banks = &gStaticData_0477;
    AudioPresetEntry *const *bank_tables = raw_banks;
    void *preset = &gStaticData_0478;
    u8 bank;

    if (pan_bits != 0) {
        u32 pan_val = pan_bits >> 8;

        if (pan_val < 0xA00U) {
            pan_val = 0xA00U;
        } else if (pan_val >= 0x7501U) {
            pan_val = 0x7500U;
        }
        track->pan_fade_frames = 0;
        track->pan = pan_val | 0x8000U;
    }

    track->program_id = audio_read_seq_u8();
    bank = track->bank_id;
    if (bank < 2) {
        preset = &bank_tables[bank][track->program_id];
    }
    Audio_Step_0062(preset);
}

void Audio_Step_0062(void *preset_arg) {
    AudioTrackState *track = audio_get_active_track();
    const AudioPresetEntry *preset = preset_arg;
    void *raw_bank_slots = &gWorkMem_0228;
    AudioBankSlot *const *bank_slots = raw_bank_slots;
    AudioBankDesc *bank = bank_slots[track->bank_id]->bank;
    AudioInstrumentDesc *inst = bank->inst_array[track->program_id];
    AudioSoundDesc *sound = inst->sound_array[0];
    const u16 *env_table = audio_get_env_table_end();
    const u16 *decay_table = audio_get_decay_table_end();
    const AudioEnvStepEntry *release_table = audio_get_release_table_end();
    u8 decay_sustain;
    u8 sustain_idx;
    void *raw_voice_id = &gWorkMem_0232;
    const u8 *voice_id_ptr = raw_voice_id;

    track->wavetable = sound->wavetable;
    track->pitch_transpose = preset->transpose_coarse * 256;
    track->pitch_transpose = track->pitch_transpose + (preset->transpose_fine * 4);
    track->attack_time = env_table[-preset->attack_idx];

    decay_sustain = preset->decay_and_sustain;
    track->decay_time = decay_table[-((s32)(decay_sustain & 0xF0) >> 2)];
    track->sustain_drop = (decay_sustain & 0x0F) * 4;

    sustain_idx = preset->sustain_idx;
    if (sustain_idx == 0) {
        track->sustain_time = 0;
    } else {
        track->sustain_time = env_table[-(s32)sustain_idx] + 1;
    }

    track->release_time = release_table[-preset->release_idx].value;
    if (track->pan < 0x8000U) {
        track->pan = preset->pan_byte * 256;
        track->pan_fade_frames = 0;
    }

    Audio_Step_0035(*voice_id_ptr);
}

void Audio_Step_0063(void) {
    AudioTrackState *track = audio_get_active_track();
    void *raw_drums = &gStaticData_0479;
    AudioDrumEntry *drums = raw_drums;
    AudioDrumEntry *entry = &drums[(s32)track->drum_note - 0x48];

    track->program_id = entry->program_id;
    Audio_Step_0062(entry->preset);
}

void Audio_Step_0064(void) {
    Audio_Leaf_0066();
    Audio_Step_0061();
}

void Audio_Step_0065(void) {
    Audio_Leaf_0066();
    Audio_Step_0061();
    Audio_Step_0073();
}

void Audio_Leaf_0066(void) {
    u8 expr_byte = audio_read_seq_u8();
    AudioTrackState *track = audio_get_active_track();
    u32 master_scale = track->flags_and_vol >> 24;

    if (master_scale != 0) {
        track->expr_volume = expr_byte * master_scale;
    } else {
        track->expr_volume = expr_byte << 8;
    }
    track->expr_fade_frames = 0;
}

void Audio_Leaf_0067(void) {
    AudioTrackState *track = audio_get_active_track();
    s32 target_scaled;

    track->expr_fade_frames = audio_read_seq_u8();
    track->expr_target = audio_read_seq_u8();
    target_scaled = (s32)track->expr_target << 8;
    track->expr_fade_step = (target_scaled - (s32)track->expr_volume) / (s32)track->expr_fade_frames;
}

void Audio_Leaf_0068(void) {
    AudioTrackState *track = audio_get_active_track();

    track->state_flags |= 1;
    track->expr_fade_frames = track->expr_fade_frames - 1;
    if (track->expr_fade_frames != 0) {
        s32 next_expr = (s32)track->expr_volume + (s32)track->expr_fade_step;

        if (next_expr < 0) {
            next_expr = 0;
        } else if (next_expr >= 0xFF01) {
            next_expr = 0xFF00;
        }
        track->expr_volume = next_expr;
        return;
    }

    track->expr_volume = track->expr_target << 8;
}

void Audio_Leaf_0069(void) {
    AudioTrackState *track = audio_get_active_track();
    const u16 *env_table = audio_get_env_table_end();
    const u16 *decay_table = audio_get_decay_table_end();
    u8 attack_idx = audio_read_seq_u8();
    u8 decay_sustain;

    track->attack_time = env_table[-(s32)attack_idx];
    decay_sustain = audio_read_seq_u8();
    track->decay_time = decay_table[-((s32)(decay_sustain & 0xF0) >> 2)];
    track->sustain_drop = (decay_sustain & 0x0F) * 4;
}

void Audio_Leaf_0070(void) {
    AudioTrackState *track = audio_get_active_track();
    const u16 *env_table = audio_get_env_table_end();
    u8 sustain_idx = audio_read_seq_u8();

    if (sustain_idx == 0) {
        track->sustain_time = 0;
        if ((track->env_lock == 0) && (track->env_phase == AUDIO_ENV_PHASE_SUSTAIN)) {
            track->env_timer = 0x7FFF;
        }
    } else {
        u16 prev_sustain = track->sustain_time;

        track->sustain_time = env_table[-(s32)sustain_idx] + 1;
        if ((track->env_lock == 0) && (track->env_phase == AUDIO_ENV_PHASE_SUSTAIN)) {
            track->env_timer = track->sustain_time;
            if (prev_sustain == 0) {
                track->env_level = 0;
            }
        }
    }
}

void Audio_Leaf_0071(void) {
    AudioTrackState *track = audio_get_active_track();
    const AudioEnvStepEntry *release_table = audio_get_release_table_end();
    u8 release_idx = audio_read_seq_u8();

    track->release_time = release_table[-(s32)release_idx].value;
    if ((track->env_lock == 0) && (track->env_phase == AUDIO_ENV_PHASE_RELEASE)) {
        track->env_timer = track->release_time;
    }
}

void Audio_Step_0072(void) {
    AudioTrackState *track = audio_get_active_track();
    void *raw_voice_id = &gWorkMem_0232;
    const u8 *voice_id_ptr = raw_voice_id;
    void *raw_voices = &gWorkMem_0258;
    SoundDriverBetaAudioVoiceSlot *voices = raw_voices;
    void *raw_drvr_slot = &gStaticData_0484;
    void **drvr_slot = raw_drvr_slot;
    void *raw_fx_slot = &gWorkMem_0265;
    void **fx_slot = raw_fx_slot;
    void *raw_delay_default = &gStaticData_0460;
    const s32 *delay_default_ptr = raw_delay_default;
    void *raw_len_default = &gStaticData_0461;
    const s32 *len_default_ptr = raw_len_default;
    s32 fx_param;
    u8 reverb_send;
    s32 (*set_fx_mix)(void *, void *, s32) = __osSdkHelper_127;
    s32 (*set_fx_param)(void *, void *, s32, void *) = __osSdkHelper_044;

    if (track->reverb_send != 0) {
        set_fx_mix(*drvr_slot, &voices[*voice_id_ptr], 0);
    }

    fx_param = (s32)audio_read_seq_u8() * 0x28;
    if (fx_param == 0) {
        fx_param = *delay_default_ptr;
    }
    set_fx_param(*drvr_slot, *fx_slot, 3, &fx_param);

    fx_param = (s32)audio_read_seq_u8() << 7;
    if (fx_param == 0) {
        fx_param = *len_default_ptr;
    }
    set_fx_param(*drvr_slot, *fx_slot, 4, &fx_param);

    reverb_send = track->reverb_send;
    if (reverb_send != 0) {
        set_fx_mix(*drvr_slot, &voices[*voice_id_ptr], reverb_send);
    }
}

void Audio_Step_0073(void) {
    AudioTrackState *track = audio_get_active_track();
    void *raw_voice_id = &gWorkMem_0232;
    const u8 *voice_id_ptr = raw_voice_id;

    track->pan_fade_frames = 0;
    track->pan = audio_read_seq_u8() << 8;
    Audio_Step_0035(*voice_id_ptr);
}

void Audio_Leaf_0074(void) {
    AudioTrackState *track = audio_get_active_track();
    u16 cur_pan;

    track->pan_fade_frames = audio_read_seq_u8();
    track->pan_target = audio_read_seq_u8();
    cur_pan = track->pan;
    if ((cur_pan >= 0x8000U) || ((track->state_flags & 4) == 0)) {
        s32 target_scaled = (s32)track->pan_target << 8;
        s32 cur_pan_val = cur_pan & 0x7FFFU;

        track->pan_fade_step = (target_scaled - cur_pan_val) / (s32)track->pan_fade_frames;
    }
}

void Audio_Step_0075(void) {
    AudioTrackState *track = audio_get_active_track();
    void *raw_voice_id = &gWorkMem_0232;
    const u8 *voice_id_ptr = raw_voice_id;
    u16 lock_bit = track->pan & 0x8000U;

    track->pan_fade_frames = track->pan_fade_frames - 1;
    if (track->pan_fade_frames != 0) {
        s32 next_pan = (s32)(track->pan & 0x7FFFU) + (s32)track->pan_fade_step;

        if (next_pan < 0) {
            next_pan = 0;
        } else if (next_pan >= 0x8000) {
            next_pan = 0x7F00;
        }
        track->pan = next_pan;
    } else {
        track->pan = track->pan_target << 8;
    }

    track->pan |= lock_bit;
    Audio_Step_0035(*voice_id_ptr);
}

void Audio_Leaf_0076(void) {
    u8 bend_byte = audio_read_seq_u8();
    AudioTrackState *track = audio_get_active_track();

    track->pitch_bend = bend_byte << 8;
}

void Audio_Leaf_0077(void) {
    s8 detune = audio_read_seq_u8();
    AudioTrackState *track = audio_get_active_track();

    track->pitch_detune = detune * 4;
}
