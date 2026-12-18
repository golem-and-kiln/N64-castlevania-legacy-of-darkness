/* Core sequence playback, voice allocation, fade, and channel update driver. */

#include "game_api.h"
#include "audio/sound_driver_alpha.h"

static void Audio_MarkAxisDirty(AudioChannelState *ch, u8 ch_idx, s32 axis) {
    switch (axis) {
    case AUDIO_MOD_AXIS_PITCH:
        ch->dirty_flags |= AUDIO_DIRTY_PITCH;
        break;
    case AUDIO_MOD_AXIS_VOLUME:
        ch->dirty_flags |= AUDIO_DIRTY_VOLUME;
        break;
    case AUDIO_MOD_AXIS_PAN:
        Audio_Step_0035(ch_idx);
        break;
    }
}

void Audio_Step_0026(u16 sound_id, void *delay_arg) {
    void *raw_defs = &gWorkMem_0501;
    AudioSoundDef *sound_defs = raw_defs;
    void *raw_setup = &gWorkMem_0248;
    AudioSetupHeader *setup = raw_setup;
    void *raw_tracks = &gWorkMem_0257;
    u8 **track_ptrs = raw_tracks;
    void *raw_seq = &gWorkMem_0520;
    u16 *seq_offsets = raw_seq;
    u8 *seq_bytes = raw_seq;
    void *raw_cur_id = &gWorkMem_0254;
    u32 *cur_sound_id = raw_cur_id;

    u16 table_idx = (u16)(sound_id - AUDIO_SOUND_ID_MIN);
    AudioSoundDef *def = &sound_defs[table_idx];
    u8 track_count = def->track_count;
    u8 bank_or_type = def->bank_or_type;
    s32 track_idx;

    setup->track_ptrs = track_ptrs;
    setup->track_count = track_count;
    setup->bank_or_type = bank_or_type;

    for (track_idx = 0; track_idx < (s32)track_count; track_idx++) {
        track_ptrs[track_idx] = seq_bytes + seq_offsets[track_idx];
    }

    *cur_sound_id = sound_id;
    setup->base_channel = 0;
    setup->priority = 0x1E;
    setup->start_delay = (u8)(size_t)delay_arg;
    Audio_Step_0027(0);
}

void Audio_Step_0027(s32 reset_mod) {
    void *raw_setup = &gWorkMem_0248;
    AudioSetupHeader *setup = raw_setup;
    void *raw_cur_id = &gWorkMem_0254;
    u32 *cur_sound_id = raw_cur_id;
    void *raw_channels = &gWorkMem_0505;
    AudioChannelState *channels = raw_channels;
    void *raw_voices = &gWorkMem_0258;
    AudioVoiceSlot *voices = raw_voices;
    void *raw_bus_table = &gWorkMem_0247;
    u8 *bus_table = raw_bus_table;
    void *raw_synth = &gStaticData_0484;
    void **synth_ptr = raw_synth;
    void *raw_fade_pairs = &gWorkMem_0241;
    AudioFadePair *fade_pairs = raw_fade_pairs;
    void *raw_fade_ids = &gWorkMem_0242;
    u16 *fade_ids = raw_fade_ids;
    AudioSdkSetBusFn set_bus_fn = __osSdkHelper_127;
    void *raw_set_vol = &__osPopThread;
    AudioSdkSetVolFn set_vol_fn = raw_set_vol;

    u32 masked_id;
    s32 is_sfx;
    s32 track_idx;
    s32 slot_idx;
    u8 **track_ptrs;

    if (reset_mod == 0) {
        setup->mod_init[0] = 0;
        setup->mod_init[1] = 0;
        setup->mod_init[2] = 0;
    }

    masked_id = *cur_sound_id & AUDIO_SOUND_ID_MASK;
    is_sfx = (masked_id < AUDIO_SFX_ID_MIN) ? 0 : 1;
    track_ptrs = setup->track_ptrs;

    for (track_idx = 0; track_idx < (s32)setup->track_count; track_idx++) {
        s32 ch_idx = (s32)setup->base_channel + track_idx;
        AudioChannelState *ch = &channels[ch_idx];
        s32 axis;

        if (ch_idx < AUDIO_VOICE_CHANNEL_COUNT) {
            u8 bus = bus_table[is_sfx];
            if (ch->voice_bus != bus) {
                ch->voice_bus = bus;
                set_bus_fn(*synth_ptr, &voices[ch_idx], (u32)bus);
            }
            if ((is_sfx != 0) && (ch->voice_active != 0)) {
                set_vol_fn(*synth_ptr, &voices[ch_idx], 0, AUDIO_VOICE_STOP_TIMEOUT);
                ch->stop_timer = 2;
            }
        } else {
            ch->voice_active = 0;
            ch->stop_timer = 0;
        }

        ch->start_delay = setup->start_delay;
        ch->sound_id = *cur_sound_id;
        ch->priority = setup->priority;
        ch->bank_or_type = setup->bank_or_type;
        ch->pitch_base_30 = 0;
        ch->pitch_base_34 = 0;
        ch->vol_base_42 = 0;
        ch->tempo = 0x8000;
        ch->tempo_accum = 0x80;
        ch->note_ticks = 1;
        ch->gate_ratio = 1;
        ch->seq_cursor = track_ptrs[track_idx];
        ch->pitch_off_2E = ch->pitch_base_30;
        ch->pitch_off_32 = ch->pitch_base_34;
        ch->vol_off_40 = ch->vol_base_42;
        ch->slide_param = 0;
        ch->tail_mod_active = 0;
        ch->pitch_fine = 0;
        ch->lfo_param = 0;
        ch->lfo_active = 0;
        ch->pitch_mod_active = 0;
        ch->env_active_47 = 0;
        ch->mod_active_5B = 0;
        ch->pan = 0;
        ch->slide_active = (u8)ch->slide_param;

        for (axis = 0; axis < AUDIO_MOD_AXIS_COUNT; axis++) {
            s16 init_val = setup->mod_init[axis];
            ch->mod_target[axis] = init_val;
            ch->mod_current[axis] = init_val;
        }

        for (axis = 0; axis < AUDIO_MOD_AXIS_COUNT; axis++) {
            ch->state_B8[axis] = 0;
            ch->state_BB[axis] = 0;
        }

        ch->release_vol = 0;

        for (axis = 0; axis < AUDIO_MOD_AXIS_COUNT; axis++) {
            ch->fade_current[axis] = 0;
            ch->fade_timer[axis] = 0;
        }
    }

    masked_id = *cur_sound_id & AUDIO_SOUND_ID_MASK;
    for (slot_idx = 0; slot_idx < AUDIO_FADE_SLOT_COUNT; slot_idx++) {
        if (masked_id == fade_ids[slot_idx]) {
            fade_pairs[slot_idx].level = 0;
            fade_ids[slot_idx] = 0;
        }
    }
}

void Audio_Step_0028(void) {
    void *raw_channels = &gWorkMem_0505;
    AudioChannelState *channels = raw_channels;
    void *raw_fade_pairs = &gWorkMem_0241;
    AudioFadePair *fade_pairs = raw_fade_pairs;
    void *raw_fade_ids = &gWorkMem_0242;
    u16 *fade_ids = raw_fade_ids;
    void *raw_bus_table = &gWorkMem_0247;
    u8 *bus_table = raw_bus_table;
    void *raw_fade_b_level = &gWorkMem_0240;
    u16 *fade_b_level = raw_fade_b_level;
    void *raw_261 = &gWorkMem_0261;
    u8 *flag_261 = raw_261;
    void *raw_263 = &gWorkMem_0263;
    u8 *flag_263 = raw_263;
    void *raw_252 = &gWorkMem_0252;
    u8 *flag_252 = raw_252;

    s32 ch_idx;
    s32 slot_idx;

    *flag_261 = 0;
    *flag_263 = 0;
    *flag_252 = 0;
    *fade_b_level = 0;
    bus_table[0] = 0;
    bus_table[1] = 0;

    for (ch_idx = 0; ch_idx < AUDIO_CHANNEL_COUNT; ch_idx++) {
        channels[ch_idx].sound_id = AUDIO_SOUND_ID_MIN;
    }

    Audio_Step_0029();

    for (slot_idx = 0; slot_idx < AUDIO_FADE_SLOT_COUNT; slot_idx++) {
        fade_pairs[slot_idx].level = 0;
        fade_ids[slot_idx] = 0;
    }
}

void Audio_Step_0029(void) {
    void *raw_channels = &gWorkMem_0505;
    AudioChannelState *channels = raw_channels;
    void *raw_255 = &gWorkMem_0255;
    u16 *state_255 = raw_255;
    void *raw_256 = &gWorkMem_0256;
    u8 *state_256 = raw_256;
    void *raw_fade_a_level = &gWorkMem_0238;
    u16 *fade_a_level = raw_fade_a_level;
    void *raw_243 = &gWorkMem_0243;
    u16 *tempo_boost = raw_243;
    void *raw_244 = &gWorkMem_0244;
    u8 *tempo_boost_timer = raw_244;
    void *raw_245 = &gWorkMem_0245;
    s8 *duck_step = raw_245;
    void *raw_246 = &gWorkMem_0246;
    u8 *duck_level = raw_246;

    s32 ch_idx;

    *state_255 = 0;
    *state_256 = 0;
    *fade_a_level = 0;
    *tempo_boost = 0;
    *tempo_boost_timer = 0;
    *duck_level = 0;
    *duck_step = 0;

    for (ch_idx = 0; ch_idx < AUDIO_CHANNEL_COUNT; ch_idx++) {
        u32 masked_id = channels[ch_idx].sound_id & AUDIO_SOUND_ID_MASK;
        if ((masked_id >= AUDIO_SOUND_ID_MIN) && (masked_id < AUDIO_SFX_ID_MIN)) {
            Audio_Step_0030(ch_idx);
        }
    }
}

void Audio_Step_0030(s32 channel_idx) {
    void *raw_channels = &gWorkMem_0505;
    AudioChannelState *channels = raw_channels;
    void *raw_cur_ch = &gWorkMem_0260;
    AudioChannelState **cur_channel = raw_cur_ch;
    void *raw_voices = &gWorkMem_0258;
    AudioVoiceSlot *voices = raw_voices;
    void *raw_synth = &gStaticData_0484;
    void **synth_ptr = raw_synth;
    void *raw_set_vol = &__osPopThread;
    AudioSdkSetVolFn set_vol_fn = raw_set_vol;

    AudioChannelState *ch = &channels[channel_idx];

    *cur_channel = ch;
    ch->sound_id = 0;
    ch->priority = 0;

    if ((channel_idx < AUDIO_VOICE_CHANNEL_COUNT) && (ch->voice_active != 0)) {
        ch->stop_timer = 2;
        ch->last_vol = 0;
        ch->last_env = 0;
        set_vol_fn(*synth_ptr, &voices[channel_idx], 0, AUDIO_VOICE_STOP_TIMEOUT);
    }
}

void Audio_Step_0031(void) {
    void *raw_pause = &gWorkMem_0233;
    u8 *pause_count = raw_pause;
    void *raw_channels = &gWorkMem_0505;
    AudioChannelState *channels = raw_channels;
    void *raw_cur_ch = &gWorkMem_0260;
    AudioChannelState **cur_channel = raw_cur_ch;
    void *raw_voices = &gWorkMem_0258;
    AudioVoiceSlot *voices = raw_voices;
    void *raw_synth = &gStaticData_0484;
    void **synth_ptr = raw_synth;
    void *raw_set_vol = &__osPopThread;
    AudioSdkSetVolFn set_vol_fn = raw_set_vol;

    s32 ch_idx;

    if (*pause_count == 0) {
        *pause_count = (u8)(*pause_count + 1);
        for (ch_idx = 0; ch_idx < AUDIO_VOICE_CHANNEL_COUNT; ch_idx++) {
            AudioChannelState *ch = &channels[ch_idx];
            u32 masked_id = ch->sound_id & AUDIO_SOUND_ID_MASK;

            *cur_channel = ch;
            if ((masked_id >= AUDIO_SOUND_ID_MIN) && (masked_id < AUDIO_SFX_ID_MIN) &&
                (ch->voice_active != 0)) {
                ch->stop_timer = 2;
                set_vol_fn(*synth_ptr, &voices[ch_idx], 0, AUDIO_VOICE_STOP_TIMEOUT);
            }
        }
    }
}

void Audio_Step_0032(void) {
    void *raw_pause = &gWorkMem_0233;
    u8 *pause_count = raw_pause;
    void *raw_channels = &gWorkMem_0505;
    AudioChannelState *channels = raw_channels;
    void *raw_cur_ch = &gWorkMem_0260;
    AudioChannelState **cur_channel = raw_cur_ch;
    void *raw_voices = &gWorkMem_0258;
    AudioVoiceSlot *voices = raw_voices;
    void *raw_synth = &gStaticData_0484;
    void **synth_ptr = raw_synth;
    AudioSdkStopVoiceFn stop_voice_fn = __osSdkHelper_204;
    AudioSdkStartVoiceFn start_voice_fn = __osSdkHelper_046;

    s32 ch_idx;

    if (*pause_count != 0) {
        *pause_count = 0;
        for (ch_idx = 0; ch_idx < AUDIO_VOICE_CHANNEL_COUNT; ch_idx++) {
            AudioChannelState *ch = &channels[ch_idx];
            u32 masked_id = ch->sound_id & AUDIO_SOUND_ID_MASK;

            *cur_channel = ch;
            if ((masked_id >= AUDIO_SOUND_ID_MIN) && (masked_id < AUDIO_SFX_ID_MIN)) {
                AudioChannelState *active_ch;
                AudioVoiceSlot *voice = &voices[ch_idx];

                ch->dirty_flags |= AUDIO_DIRTY_VOLUME;
                active_ch = *cur_channel;
                if (active_ch->voice_active != 0) {
                    active_ch->stop_timer = 0;
                    stop_voice_fn(*synth_ptr, voice);
                }
                active_ch->voice_active = 1;
                start_voice_fn(*synth_ptr, voice, (*cur_channel)->voice_param);
            }
        }
    }
}

void Audio_Step_0033(void) {
    void *raw_mute = &gWorkMem_0236;
    u8 *mute_flag = raw_mute;
    void *raw_channels = &gWorkMem_0505;
    AudioChannelState *channels = raw_channels;
    void *raw_cur_ch = &gWorkMem_0260;
    AudioChannelState **cur_channel = raw_cur_ch;

    s32 ch_idx;

    if (*mute_flag != 0) {
        *mute_flag = 0;
        for (ch_idx = 0; ch_idx < AUDIO_VOICE_CHANNEL_COUNT; ch_idx++) {
            AudioChannelState *ch = &channels[ch_idx];
            *cur_channel = ch;
            if (ch->sound_id != 0) {
                Audio_Step_0035((u8)ch_idx);
            }
        }
    }
}

void Audio_Step_0034(void) {
    void *raw_mute = &gWorkMem_0236;
    u8 *mute_flag = raw_mute;
    void *raw_channels = &gWorkMem_0505;
    AudioChannelState *channels = raw_channels;
    void *raw_cur_ch = &gWorkMem_0260;
    AudioChannelState **cur_channel = raw_cur_ch;

    s32 ch_idx;

    if (*mute_flag == 0) {
        *mute_flag = 1;
        for (ch_idx = 0; ch_idx < AUDIO_VOICE_CHANNEL_COUNT; ch_idx++) {
            AudioChannelState *ch = &channels[ch_idx];
            *cur_channel = ch;
            if (ch->sound_id != 0) {
                Audio_Step_0035((u8)ch_idx);
            }
        }
    }
}

void Audio_Step_0035(u8 channel_idx) {
    void *raw_mute = &gWorkMem_0236;
    u8 *mute_flag = raw_mute;
    void *raw_cur_ch = &gWorkMem_0260;
    AudioChannelState **cur_channel = raw_cur_ch;
    void *raw_voices = &gWorkMem_0258;
    AudioVoiceSlot *voices = raw_voices;
    void *raw_synth = &gStaticData_0484;
    void **synth_ptr = raw_synth;
    AudioSdkSetPanFn set_pan_fn = __osSdkHelper_071;

    s32 ch_num = channel_idx;
    s16 pan;

    if (ch_num < AUDIO_VOICE_CHANNEL_COUNT) {
        AudioChannelState *ch = *cur_channel;
        ch->dirty_flags |= AUDIO_DIRTY_VOLUME;

        if (*mute_flag != 0) {
            pan = AUDIO_PAN_CENTER;
        } else {
            s16 fade_pan = ch->fade_current[2];
            pan = (s16)(((ch->pan >> 8) & 0x7F) + ch->mod_current[2]);
            if (fade_pan != 0) {
                pan = (s16)(pan + (fade_pan / 256));
            }
            if (pan < 0) {
                pan = 0;
            } else if (pan >= 0x80) {
                pan = 0x7F;
            }
        }

        set_pan_fn(*synth_ptr, &voices[ch_num], (u32)(u8)pan, ch_num);
    }
}

void Audio_Leaf_0036(void) {
    void *raw_cur_id = &gWorkMem_0254;
    u32 *cur_sound_id = raw_cur_id;
    void *raw_fade_a_rate = &gWorkMem_0237;
    u16 *fade_a_rate = raw_fade_a_rate;
    void *raw_fade_a_level = &gWorkMem_0238;
    u16 *fade_a_level = raw_fade_a_level;
    void *raw_fade_b_rate = &gWorkMem_0239;
    u16 *fade_b_rate = raw_fade_b_rate;
    void *raw_fade_b_level = &gWorkMem_0240;
    u16 *fade_b_level = raw_fade_b_level;
    void *raw_rate_table = &gStaticData_0468;
    u16 *rate_table = raw_rate_table;

    u32 sound_id = *cur_sound_id;

    if (sound_id != 0xA) {
        if (*fade_a_level == 0) {
            *fade_a_level = 0xFFFF;
        }
        *fade_a_rate = rate_table[sound_id];
        return;
    }

    if (*fade_b_level == 0) {
        *fade_b_level = 0xFFFF;
    }
    *fade_b_rate = rate_table[sound_id];
}

void Audio_Leaf_0037(void) {
    void *raw_243 = &gWorkMem_0243;
    u16 *tempo_boost = raw_243;
    void *raw_244 = &gWorkMem_0244;
    u8 *tempo_boost_timer = raw_244;

    if (*tempo_boost < 0x100) {
        *tempo_boost_timer = 0x10;
    }
}

void Audio_Leaf_0038(void) {
    void *raw_243 = &gWorkMem_0243;
    u16 *tempo_boost = raw_243;
    void *raw_244 = &gWorkMem_0244;
    u8 *tempo_boost_timer = raw_244;

    *tempo_boost = 0;
    *tempo_boost_timer = 0;
}

void Audio_Leaf_0039(void) {
    void *raw_245 = &gWorkMem_0245;
    s8 *duck_step = raw_245;
    void *raw_246 = &gWorkMem_0246;
    u8 *duck_level = raw_246;

    if (*duck_level == 0) {
        *duck_step = -4;
    }
}

void Audio_Leaf_0040(void) {
    void *raw_245 = &gWorkMem_0245;
    s8 *duck_step = raw_245;
    void *raw_246 = &gWorkMem_0246;
    u8 *duck_level = raw_246;

    if (*duck_level != 0) {
        *duck_step = 4;
    }
}

void Audio_Leaf_0041(void) {
    void *raw_cur_id = &gWorkMem_0254;
    u32 *cur_sound_id = raw_cur_id;
    void *raw_fade_pairs = &gWorkMem_0241;
    AudioFadePair *fade_pairs = raw_fade_pairs;
    void *raw_fade_ids = &gWorkMem_0242;
    u16 *fade_ids = raw_fade_ids;

    u32 masked_id = *cur_sound_id & AUDIO_SOUND_ID_MASK;
    s32 slot_idx;

    *cur_sound_id = masked_id;

    for (slot_idx = 0; slot_idx < AUDIO_FADE_SLOT_COUNT; slot_idx++) {
        if (masked_id == fade_ids[slot_idx]) {
            return;
        }
    }

    for (slot_idx = 0; slot_idx < AUDIO_FADE_SLOT_COUNT; slot_idx++) {
        if (fade_ids[slot_idx] == 0) {
            fade_ids[slot_idx] = (u16)masked_id;
            fade_pairs[slot_idx].level = 0xFFFF;
            fade_pairs[slot_idx].rate = 0x400;
            return;
        }
    }
}

void Audio_Step_0042(u16 slot_idx) {
    void *raw_channels = &gWorkMem_0505;
    AudioChannelState *channels = raw_channels;
    void *raw_fade_pairs = &gWorkMem_0241;
    AudioFadePair *fade_pairs = raw_fade_pairs;
    void *raw_fade_ids = &gWorkMem_0242;
    u16 *fade_ids = raw_fade_ids;

    u16 *target_slot = &fade_ids[slot_idx];
    s32 ch_idx;

    for (ch_idx = 0; ch_idx < AUDIO_CHANNEL_COUNT; ch_idx++) {
        if (*target_slot == (channels[ch_idx].sound_id & AUDIO_SOUND_ID_MASK)) {
            Audio_Step_0030(ch_idx);
        }
    }

    *target_slot = 0;
    fade_pairs[slot_idx].level = 0;
}

void Audio_Step_0043(void) {
    void *raw_ticks = &gWorkMem_0231;
    u16 *tick_counter = raw_ticks;
    void *raw_ch_idx = &gWorkMem_0232;
    u8 *cur_ch_idx = raw_ch_idx;
    void *raw_pause = &gWorkMem_0233;
    u8 *pause_count = raw_pause;
    void *raw_fade_a_rate = &gWorkMem_0237;
    u16 *fade_a_rate = raw_fade_a_rate;
    void *raw_fade_a_level = &gWorkMem_0238;
    u16 *fade_a_level = raw_fade_a_level;
    void *raw_fade_b_rate = &gWorkMem_0239;
    u16 *fade_b_rate = raw_fade_b_rate;
    void *raw_fade_b_level = &gWorkMem_0240;
    u16 *fade_b_level = raw_fade_b_level;
    void *raw_fade_pairs = &gWorkMem_0241;
    AudioFadePair *fade_pairs = raw_fade_pairs;
    void *raw_fade_ids = &gWorkMem_0242;
    u16 *fade_ids = raw_fade_ids;
    void *raw_243 = &gWorkMem_0243;
    u16 *tempo_boost = raw_243;
    void *raw_244 = &gWorkMem_0244;
    u8 *tempo_boost_timer = raw_244;
    void *raw_245 = &gWorkMem_0245;
    s8 *duck_step = raw_245;
    void *raw_246 = &gWorkMem_0246;
    u8 *duck_level = raw_246;
    void *raw_channels = &gWorkMem_0505;
    AudioChannelState *channels = raw_channels;
    void *raw_cur_ch = &gWorkMem_0260;
    AudioChannelState **cur_channel = raw_cur_ch;
    void *raw_voices = &gWorkMem_0258;
    AudioVoiceSlot *voices = raw_voices;
    void *raw_synth = &gStaticData_0484;
    void **synth_ptr = raw_synth;
    AudioSdkStopVoiceFn stop_voice_fn = __osSdkHelper_204;

    s32 slot_idx;
    s32 ch_idx;

    if ((*fade_b_level != 0) && (*pause_count == 0) && ((*tick_counter & 3) == 0)) {
        u16 next_level = (u16)(*fade_b_level - *fade_b_rate);
        *fade_b_level = next_level;
        if (next_level < AUDIO_FADE_STOP_THRESHOLD) {
            Audio_Step_0028();
        }
    }

    if ((*fade_a_level != 0) && (*pause_count == 0) && ((*tick_counter & 3) == 0)) {
        u16 next_level = (u16)(*fade_a_level - *fade_a_rate);
        *fade_a_level = next_level;
        if (next_level < AUDIO_FADE_STOP_THRESHOLD) {
            Audio_Step_0029();
        }
    }

    if ((*pause_count == 0) && ((*tick_counter & 3) == 0)) {
        for (slot_idx = 0; slot_idx < AUDIO_FADE_SLOT_COUNT; slot_idx++) {
            if (fade_ids[slot_idx] != 0) {
                u16 next_level = (u16)(fade_pairs[slot_idx].level - fade_pairs[slot_idx].rate);
                fade_pairs[slot_idx].level = next_level;
                if (next_level < AUDIO_FADE_STOP_THRESHOLD) {
                    Audio_Step_0042((u16)slot_idx);
                }
            }
        }
    }

    if ((*tempo_boost_timer != 0) && (*pause_count == 0) && ((*tick_counter & 7) == 0)) {
        *tempo_boost_timer = (u8)(*tempo_boost_timer - 1);
        *tempo_boost = (u16)(*tempo_boost + 1);
    }

    if ((*duck_step != 0) && ((*tick_counter & 3) == 0)) {
        u8 next_duck = (u8)(*duck_level + *duck_step);
        *duck_level = next_duck;
        if (next_duck < 0xB1) {
            *duck_level = (*duck_step < 0) ? AUDIO_DUCK_TARGET_LEVEL : 0;
            *duck_step = 0;
        }
    }

    *cur_ch_idx = 0;
    for (ch_idx = 0; ch_idx < AUDIO_CHANNEL_COUNT; ch_idx = *cur_ch_idx) {
        AudioChannelState *ch = &channels[ch_idx];
        *cur_channel = ch;

        if (ch->stop_timer != 0) {
            ch->stop_timer = (u8)(ch->stop_timer - 1);
            ch = *cur_channel;
            if ((ch->stop_timer == 0) && (ch->voice_active != 0)) {
                ch->voice_active = 0;
                stop_voice_fn(*synth_ptr, &voices[*cur_ch_idx]);
                ch = *cur_channel;
            }
        }

        if (ch->sound_id != 0) {
            if (ch->start_delay != 0) {
                ch->start_delay = (u8)(ch->start_delay - 1);
            } else if ((ch->sound_id & AUDIO_SOUND_ID_MASK) < AUDIO_SFX_ID_MIN) {
                if (*pause_count == 0) {
                    ch->tempo_accum = (u16)(ch->tempo_accum + *tempo_boost);
                    Audio_Step_0044(0);
                }
            } else {
                Audio_Step_0044(0);
            }
        }

        *cur_ch_idx = (u8)(*cur_ch_idx + 1);
    }
}

void Audio_Step_0044(s32 unused) {
    void *raw_ticks = &gWorkMem_0231;
    u16 *tick_counter = raw_ticks;
    void *raw_ch_idx = &gWorkMem_0232;
    u8 *cur_ch_idx = raw_ch_idx;
    void *raw_cur_ch = &gWorkMem_0260;
    AudioChannelState **cur_channel = raw_cur_ch;
    void *raw_mod_steps = &gStaticData_0470;
    s16 *mod_steps = raw_mod_steps;

    AudioChannelState *ch;
    s32 axis;

    (void)unused;

    if ((*tick_counter & 3) == 0) {
        for (axis = 0; axis < AUDIO_MOD_AXIS_COUNT; axis++) {
            AudioChannelState *cur = *cur_channel;
            s16 target = cur->mod_target[axis];
            s16 current = cur->mod_current[axis];

            if (target != current) {
                s16 step = mod_steps[axis];
                if (current < target) {
                    cur->mod_current[axis] = (s16)(current + step);
                    cur = *cur_channel;
                    if (cur->mod_target[axis] < cur->mod_current[axis]) {
                        cur->mod_current[axis] = cur->mod_target[axis];
                    }
                } else {
                    cur->mod_current[axis] = (s16)(current - step);
                    cur = *cur_channel;
                    if (cur->mod_current[axis] < cur->mod_target[axis]) {
                        cur->mod_current[axis] = cur->mod_target[axis];
                    }
                }

                Audio_MarkAxisDirty(*cur_channel, *cur_ch_idx, axis);
            }
        }
    }

    ch = *cur_channel;
    ch->tempo_accum = (u16)(ch->tempo_accum + (ch->tempo >> 8));

    if (ch->tempo_accum >= 0x100) {
        ch->tempo_accum &= 0xFF;
        ch = *cur_channel;

        if (ch->release_vol != 0) {
            s16 next_rel = (s16)(ch->release_vol - ch->release_step);
            if (next_rel < 0x10) {
                Audio_Step_0116();
                return;
            }
            ch->release_vol = (u8)next_rel;
            (*cur_channel)->dirty_flags |= AUDIO_DIRTY_VOLUME;
        }

        for (axis = 0; axis < AUDIO_MOD_AXIS_COUNT; axis++) {
            AudioChannelState *cur = *cur_channel;
            if (cur->fade_timer[axis] != 0) {
                cur->fade_timer[axis] = (u8)(cur->fade_timer[axis] - 1);
                cur = *cur_channel;
                if (cur->fade_timer[axis] != 0) {
                    cur->fade_current[axis] = (s16)(cur->fade_current[axis] + cur->fade_step[axis]);
                } else {
                    cur->fade_current[axis] = cur->fade_target[axis];
                }

                Audio_MarkAxisDirty(*cur_channel, *cur_ch_idx, axis);
            }
        }

        ch = *cur_channel;
        ch->note_ticks = (u8)(ch->note_ticks - 1);
        if ((*cur_channel)->note_ticks == 0) {
            Audio_Step_0045();
            Audio_Step_0087();
            if (*cur_ch_idx >= AUDIO_VOICE_CHANNEL_COUNT) {
                return;
            }
        } else {
            if (*cur_ch_idx >= AUDIO_VOICE_CHANNEL_COUNT) {
                return;
            }
            Audio_Step_0046();
        }

        ch = *cur_channel;
        if (ch->pitch_mod_active != 0) {
            Audio_Leaf_0060();
            ch = *cur_channel;
        }
        if (ch->env_active_47 != 0) {
            Audio_Leaf_0068();
            ch = *cur_channel;
        }
        if (ch->mod_active_5B != 0) {
            Audio_Step_0075();
            ch = *cur_channel;
        }
        if (ch->tail_mod_active != 0) {
            Audio_Leaf_0084();
        }
    } else if (*cur_ch_idx < AUDIO_VOICE_CHANNEL_COUNT) {
        Audio_Step_0048();
        if ((*cur_channel)->tail_mod_active != 0) {
            Audio_Leaf_0084();
        }
    }
}

void Audio_Step_0045(void) {
    void *raw_cur_ch = &gWorkMem_0260;
    AudioChannelState **cur_channel = raw_cur_ch;
    void *raw_seq_cursor = &gWorkMem_0259;
    u8 **seq_cursor_global = raw_seq_cursor;
    void *raw_ch_idx = &gWorkMem_0232;
    u8 *cur_ch_idx = raw_ch_idx;
    void *raw_voices = &gWorkMem_0258;
    AudioVoiceSlot *voices = raw_voices;
    void *raw_synth = &gStaticData_0484;
    void **synth_ptr = raw_synth;
    void *raw_bgm_cmds = &gStaticData_0463;
    AudioCmdHandler *bgm_cmds = raw_bgm_cmds;
    void *raw_sfx_cmds = &gStaticData_0465;
    AudioCmdHandler *sfx_cmds = raw_sfx_cmds;
    AudioSdkStopVoiceFn stop_voice_fn = __osSdkHelper_204;
    AudioSdkStartVoiceFn start_voice_fn = __osSdkHelper_046;

    AudioChannelState *ch = *cur_channel;
    u8 gate_off = 0;
    u8 *cursor;
    u8 opcode;
    u8 velocity_byte;

    if (ch->gate_ratio == 0) {
        gate_off = 1;
    } else if (ch->voice_active != 0) {
        ch->stop_timer = 0;
        (*cur_channel)->voice_active = 0;
        stop_voice_fn(*synth_ptr, &voices[*cur_ch_idx]);
        ch = *cur_channel;
    }

    cursor = ch->seq_cursor;
    *seq_cursor_global = cursor;
    opcode = *cursor;
    *seq_cursor_global = cursor + 1;

    while (opcode >= AUDIO_CMD_OPCODE_MIN) {
        if (*cur_ch_idx >= AUDIO_VOICE_CHANNEL_COUNT) {
            sfx_cmds[opcode](opcode);
        } else {
            bgm_cmds[opcode](opcode);
        }

        if ((opcode == 0xF2) || (opcode == 0xF3)) {
            (*cur_channel)->seq_cursor = *seq_cursor_global;
            return;
        }
        if (opcode == 0xFF) {
            return;
        }

        cursor = *seq_cursor_global;
        opcode = *cursor;
        *seq_cursor_global = cursor + 1;
    }

    ch = *cur_channel;
    ch->prev_pitch = ch->pitch;

    if (opcode < AUDIO_NOTE_FLAG_SHIFT) {
        ch->base_note = opcode;
    } else {
        ch->base_note = (u8)(opcode - AUDIO_NOTE_FLAG_SHIFT);
    }

    ch = *cur_channel;
    if (ch->base_note >= AUDIO_PERCUSSION_NOTE_MIN) {
        if (ch->base_note == AUDIO_EXT_PERCUSSION_NOTE) {
            cursor = *seq_cursor_global;
            ch->base_note = *cursor;
            *seq_cursor_global = cursor + 1;
            ch = *cur_channel;
        }
        ch->dirty_flags |= AUDIO_DIRTY_PERCUSSION;
        Audio_Step_0063();
        (*cur_channel)->base_note = AUDIO_PERCUSSION_BASE_NOTE;
    } else {
        ch->dirty_flags &= (u8)~AUDIO_DIRTY_PERCUSSION;
    }

    ch = *cur_channel;
    ch->pitch = ((s32)ch->base_note << 8) + ch->transpose + ch->pitch_off_2E +
                ch->pitch_base_30 + ch->pitch_off_32 + ch->pitch_base_34;

    if (opcode < AUDIO_NOTE_FLAG_SHIFT) {
        cursor = *seq_cursor_global;
        ch->note_duration = *cursor;
        *seq_cursor_global = cursor + 1;
    }

    ch = *cur_channel;
    ch->note_ticks = ch->note_duration;

    cursor = *seq_cursor_global;
    velocity_byte = *cursor;
    *seq_cursor_global = cursor + 1;

    if (velocity_byte < 0x80) {
        ch->default_gate = velocity_byte;
        cursor = *seq_cursor_global;
        velocity_byte = *cursor;
        *seq_cursor_global = cursor + 1;
    }

    ch = *cur_channel;
    ch->gate_ratio = ch->default_gate;
    if (ch->gate_ratio == 0) {
        ch->gate_ticks = 0;
    } else {
        ch->gate_ticks = (u8)(((u32)ch->note_ticks * (u32)ch->gate_ratio) >> 7);
        if (ch->gate_ticks == 0) {
            ch->gate_ticks = 1;
        }
    }

    ch->velocity = velocity_byte & 0x7F;
    ch->seq_cursor = *seq_cursor_global;

    if (*cur_ch_idx < AUDIO_VOICE_CHANNEL_COUNT) {
        if (ch->slide_param == 0) {
            ch->slide_active = 0;
        } else {
            Audio_Step_0091();
        }

        (*cur_channel)->pitch_delta = 0;
        if ((*cur_channel)->lfo_param != 0) {
            Audio_Leaf_0079();
        }

        Audio_Math_0049();

        if (gate_off == 0) {
            (*cur_channel)->last_env = 0xFFFF;
            Audio_Step_0052();
            (*cur_channel)->voice_active = 1;
            start_voice_fn(*synth_ptr, &voices[*cur_ch_idx], (*cur_channel)->voice_param);
            return;
        }

        ch = *cur_channel;
        ch->dirty_flags |= AUDIO_DIRTY_VOLUME;
        if (ch->env_rate != 0) {
            Audio_Step_0057();
            ch = *cur_channel;
        }
        if (ch->dirty_flags & AUDIO_DIRTY_VOLUME) {
            Audio_Step_0050();
        }
    }
}

void Audio_Step_0046(void) {
    void *raw_cur_ch = &gWorkMem_0260;
    AudioChannelState **cur_channel = raw_cur_ch;

    AudioChannelState *ch = *cur_channel;

    if (ch->slide_active != 0) {
        Audio_Step_0088();
        ch = *cur_channel;
    }
    if (ch->lfo_param != 0) {
        Audio_Step_0080();
        ch = *cur_channel;
    }
    if (ch->dirty_flags & AUDIO_DIRTY_PITCH) {
        Audio_Math_0049();
        ch = *cur_channel;
    }
    if ((ch->gate_ratio != 0) && (ch->note_ticks == 1)) {
        Audio_Step_0056();
        return;
    }
    if (ch->gate_ticks != 0) {
        ch->gate_ticks = (u8)(ch->gate_ticks - 1);
        if ((*cur_channel)->gate_ticks == 0) {
            Audio_Step_0055();
            return;
        }
    }
    if (ch->env_rate != 0) {
        Audio_Step_0057();
        ch = *cur_channel;
    }
    if (ch->dirty_flags & AUDIO_DIRTY_VOLUME) {
        Audio_Step_0050();
        return;
    }
    Audio_Step_0047();
}

void Audio_Step_0047(void) {
    void *raw_cur_ch = &gWorkMem_0260;
    AudioChannelState **cur_channel = raw_cur_ch;
    void *raw_fade_b_level = &gWorkMem_0240;
    u16 *fade_b_level = raw_fade_b_level;
    void *raw_fade_a_level = &gWorkMem_0238;
    u16 *fade_a_level = raw_fade_a_level;
    void *raw_245 = &gWorkMem_0245;
    s8 *duck_step = raw_245;
    void *raw_fade_ids = &gWorkMem_0242;
    u16 *fade_ids = raw_fade_ids;

    u32 masked_id;
    s32 slot_idx;

    if (*fade_b_level != 0) {
        Audio_Step_0050();
        return;
    }

    masked_id = (*cur_channel)->sound_id & AUDIO_SOUND_ID_MASK;
    if ((masked_id < AUDIO_SFX_ID_MIN) && ((*fade_a_level != 0) || (*duck_step != 0))) {
        Audio_Step_0050();
        return;
    }

    for (slot_idx = 0; slot_idx < AUDIO_FADE_SLOT_COUNT; slot_idx++) {
        if (masked_id == fade_ids[slot_idx]) {
            Audio_Step_0050();
            return;
        }
    }
}

void Audio_Step_0048(void) {
    void *raw_cur_ch = &gWorkMem_0260;
    AudioChannelState **cur_channel = raw_cur_ch;

    AudioChannelState *ch = *cur_channel;

    if (ch->slide_active != 0) {
        Audio_Step_0089();
        ch = *cur_channel;
    }
    if (ch->lfo_param != 0) {
        Audio_Leaf_0081();
        ch = *cur_channel;
    }
    if (ch->dirty_flags & AUDIO_DIRTY_PITCH) {
        Audio_Math_0049();
        ch = *cur_channel;
    }
    if (ch->env_rate != 0) {
        Audio_Step_0057();
        ch = *cur_channel;
    }
    if (ch->dirty_flags & AUDIO_DIRTY_VOLUME) {
        Audio_Step_0050();
    }
}

void Audio_Math_0049(void) {
    void *raw_cur_ch = &gWorkMem_0260;
    AudioChannelState **cur_channel = raw_cur_ch;
    void *raw_ch_idx = &gWorkMem_0232;
    u8 *cur_ch_idx = raw_ch_idx;
    void *raw_voices = &gWorkMem_0258;
    AudioVoiceSlot *voices = raw_voices;
    void *raw_synth = &gStaticData_0484;
    void **synth_ptr = raw_synth;
    void *raw_pitch_table = &gStaticData_0471;
    f32 *pitch_table = raw_pitch_table;
    void *raw_set_pitch = &__osSdkHelper_067;
    AudioSdkSetPitchFn set_pitch_fn = raw_set_pitch;

    AudioChannelState *ch = *cur_channel;
    s32 pitch;
    s32 frac;
    s32 table_idx;
    f32 base_ratio;
    f32 next_ratio;
    f32 ratio;

    ch->dirty_flags &= (u8)~AUDIO_DIRTY_PITCH;
    ch = *cur_channel;
    pitch = ch->mod_current[0] + ch->pitch + (s32)ch->pitch_fine + ch->pitch_delta +
            ch->fade_current[0];

    if (pitch < 0) {
        pitch = 0;
    } else if (pitch > AUDIO_PITCH_TABLE_MAX) {
        pitch = AUDIO_PITCH_TABLE_MAX;
    }

    frac = pitch & 0xFF;
    table_idx = pitch >> 8;
    base_ratio = pitch_table[table_idx];
    next_ratio = pitch_table[table_idx + 1];
    ratio = (((f32)frac * (next_ratio - base_ratio)) / 256.0f) + base_ratio;

    if (ratio != ch->freq_ratio) {
        ch->freq_ratio = ratio;
        set_pitch_fn(*synth_ptr, &voices[*cur_ch_idx], ratio);
    }
}

void Audio_Step_0050(void) {
    void *raw_cur_ch = &gWorkMem_0260;
    AudioChannelState **cur_channel = raw_cur_ch;
    void *raw_ch_idx = &gWorkMem_0232;
    u8 *cur_ch_idx = raw_ch_idx;
    void *raw_voices = &gWorkMem_0258;
    AudioVoiceSlot *voices = raw_voices;
    void *raw_synth = &gStaticData_0484;
    void **synth_ptr = raw_synth;
    void *raw_fade_a_rate = &gWorkMem_0237;
    void *raw_set_vol = &__osPopThread;
    AudioSdkSetVolFn set_vol_fn = raw_set_vol;
    u16 *fade_a_rate = raw_fade_a_rate;
    void *raw_fade_a_level = &gWorkMem_0238;
    u16 *fade_a_level = raw_fade_a_level;
    void *raw_fade_b_rate = &gWorkMem_0239;
    u16 *fade_b_rate = raw_fade_b_rate;
    void *raw_fade_b_level = &gWorkMem_0240;
    u16 *fade_b_level = raw_fade_b_level;
    void *raw_fade_pairs = &gWorkMem_0241;
    AudioFadePair *fade_pairs = raw_fade_pairs;
    void *raw_fade_ids = &gWorkMem_0242;
    u16 *fade_ids = raw_fade_ids;
    void *raw_245 = &gWorkMem_0245;
    s8 *duck_step = raw_245;
    void *raw_246 = &gWorkMem_0246;
    u8 *duck_level = raw_246;

    AudioChannelState *ch = *cur_channel;
    s32 raw_vol;
    s32 vol;
    u16 env;
    s16 mod_vol;
    s16 fade_vol;
    u8 rel_vol;
    u32 masked_id;
    s32 slot_idx;

    ch->dirty_flags &= (u8)~AUDIO_DIRTY_VOLUME;
    ch = *cur_channel;

    raw_vol = ((s32)ch->velocity + ch->vol_off_40 + ch->vol_base_42) * (s32)ch->vol_scale;
    if (raw_vol >= 0x800000) {
        vol = 0x7FFF;
    } else if (raw_vol < 0) {
        vol = 0;
    } else {
        vol = raw_vol >> 8;
    }

    mod_vol = ch->mod_current[1];
    env = ch->env_rate;
    vol = ((s32)ch->expression * vol) >> 8;

    if (mod_vol != 0) {
        vol = ((mod_vol + 0x100) * vol) >> 8;
        if (vol >= 0x8000) {
            vol = 0x7FFF;
        }
    }

    fade_vol = ch->fade_current[1];
    if (fade_vol != 0) {
        s16 scaled_fade = (s16)(fade_vol / 64);
        if (scaled_fade < -0xFF) {
            vol = 0;
        } else {
            vol = ((scaled_fade + 0x100) * vol) >> 8;
            if (vol >= 0x8000) {
                vol = 0x7FFF;
            }
        }
    }

    rel_vol = ch->release_vol;
    if (rel_vol != 0) {
        vol = ((s32)rel_vol * vol) >> 8;
        env = Audio_Leaf_0051((s32)env, rel_vol, 2);
    }

    if (*fade_b_level != 0) {
        vol = ((s32)(*fade_b_level) * vol) >> 16;
        env = Audio_Leaf_0051((s32)env, (u8)(*fade_b_level >> 8), (s8)(4 - (*fade_b_rate >> 8)));
    }

    ch = *cur_channel;
    masked_id = ch->sound_id & AUDIO_SOUND_ID_MASK;
    if (masked_id < AUDIO_SFX_ID_MIN) {
        if (*fade_a_level != 0) {
            vol = ((s32)(*fade_a_level) * vol) >> 16;
            env = Audio_Leaf_0051((s32)env, (u8)(*fade_a_level >> 8), (s8)(4 - (*fade_a_rate >> 8)));
        }
        if (*duck_level != 0) {
            vol = ((s32)(*duck_level) * vol) >> 8;
            if (*duck_step < 0) {
                env = Audio_Leaf_0051((s32)env, *duck_level, 2);
            }
        }
    }

    ch = *cur_channel;
    masked_id = ch->sound_id & AUDIO_SOUND_ID_MASK;
    for (slot_idx = 0; slot_idx < AUDIO_FADE_SLOT_COUNT; slot_idx++) {
        if (masked_id == fade_ids[slot_idx]) {
            u16 slot_level = fade_pairs[slot_idx].level;
            vol = ((s32)slot_level * vol) >> 16;
            env = Audio_Leaf_0051(
                (s32)env, (u8)slot_level, (s8)(4 - (fade_pairs[slot_idx].rate >> 8)));
            break;
        }
    }

    if (((s16)vol != ch->last_vol) || (env != ch->last_env)) {
        ch->last_vol = (s16)vol;
        (*cur_channel)->last_env = env;
        set_vol_fn(*synth_ptr, &voices[*cur_ch_idx], (s16)vol, (s32)env * AUDIO_VOICE_STOP_TIMEOUT);
    }
}

u16 Audio_Leaf_0051(s32 env, u8 scale, s8 shift_mul) {
    void *raw_cur_ch = &gWorkMem_0260;
    AudioChannelState **cur_channel = raw_cur_ch;

    if ((*cur_channel)->vol_mode >= 2) {
        if (env < 0x200) {
            return (u16)(((s32)scale * env) >> 8);
        }
        if (shift_mul <= 0) {
            shift_mul = 1;
        }
        return (u16)((s32)scale * (s32)shift_mul * 2);
    }
    return (u16)env;
}
