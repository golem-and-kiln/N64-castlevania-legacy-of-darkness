#ifndef AUDIO_SOUND_DRIVER_GAMMA_H
#define AUDIO_SOUND_DRIVER_GAMMA_H

#include "common.h"

/* Per-channel audio sequence track state used by the gamma sound driver. */
typedef struct SoundDriverGammaAudioTrackState {
    u32 state_flags;
    u8 pad_04[2];
    u8 update_flags;
    u8 pad_07;
    u8 *seq_cursor;
    u8 track_byte_0c;
    u8 pad_0d[3];
    u8 channel_volume;
    u8 pad_11[7];
    u16 tempo_scale;
    u8 pad_1a[11];
    u8 base_note;
    u8 pad_26[2];
    s32 cur_pitch;
    u8 pad_2c[6];
    s16 loop1_pitch_offset;
    s16 loop2_pitch_offset;
    s16 vibrato_offset;
    u16 mod_offset;
    u8 pad_3a[6];
    s16 loop1_delta;
    s16 loop2_delta;
    u8 pad_44[26];
    u8 loop1_counter;
    u8 pad_5f;
    u8 *loop1_ptr;
    u8 loop2_counter;
    u8 pad_65[3];
    u8 *loop2_ptr;
    u8 *jump_ptr;
    u8 sub_state;
    u8 pad_71[3];
    u8 *sub_target_ptr;
    u8 *sub_return_ptr;
    u8 slide_delay;
    u8 slide_duration;
    u8 pad_7e[2];
    s32 slide_target;
    s32 slide_step;
    u8 saved_slide_delay;
    u8 saved_slide_duration;
    s16 slide_rate;
    u8 slide_mode;
    u8 mod_table_idx;
    u16 mod_mask;
    u16 mod_phase;
    u8 mod_rate;
    u8 vibrato_delay_init;
    u8 vibrato_delay;
    u8 vibrato_rate;
    u16 vibrato_phase;
    u8 vibrato_table_idx;
    u8 vibrato_step;
    u16 vibrato_depth_target;
    u16 vibrato_depth;
    u8 vibrato_fade_init;
    u8 vibrato_fade;
    u16 vibrato_depth_step;
} SoundDriverGammaAudioTrackState;

/* Subroutine call state for pattern repeat commands. */
typedef enum AudioSubroutineState {
    AUDIO_SUB_PHASE_INIT = 0,
    AUDIO_SUB_PHASE_CALL = 1,
    AUDIO_SUB_PHASE_RETURN = 2
} AudioSubroutineState;

/* 28-byte (0x1C) voice slot entry in the active voice table. */
typedef struct AudioVoiceEntry {
    u32 words[7];
} AudioVoiceEntry;

#endif /* AUDIO_SOUND_DRIVER_GAMMA_H */
