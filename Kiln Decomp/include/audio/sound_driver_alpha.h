#ifndef AUDIO_SOUND_DRIVER_ALPHA_H
#define AUDIO_SOUND_DRIVER_ALPHA_H

#include "common.h"

#define AUDIO_CHANNEL_COUNT        22
#define AUDIO_VOICE_CHANNEL_COUNT  20
#define AUDIO_FADE_SLOT_COUNT      3
#define AUDIO_MOD_AXIS_COUNT       3
#define AUDIO_CMD_OPCODE_MIN       0xD0U
#define AUDIO_SFX_ID_MIN           0x100U
#define AUDIO_SOUND_ID_MIN         0x10U
#define AUDIO_SOUND_ID_MASK        0x7FFFU
#define AUDIO_PERCUSSION_NOTE_MIN  0x48U
#define AUDIO_EXT_PERCUSSION_NOTE  0x67U
#define AUDIO_PERCUSSION_BASE_NOTE 0x3CU
#define AUDIO_NOTE_FLAG_SHIFT      0x68U
#define AUDIO_PAN_CENTER           0x40
#define AUDIO_FADE_STOP_THRESHOLD  0x1000U
#define AUDIO_DUCK_TARGET_LEVEL    0xB0U
#define AUDIO_PITCH_TABLE_MAX      0x4800
#define AUDIO_VOICE_STOP_TIMEOUT   0x1388

#define AUDIO_DIRTY_VOLUME         0x01U
#define AUDIO_DIRTY_PITCH          0x02U
#define AUDIO_DIRTY_PERCUSSION     0x04U

typedef enum AudioModAxis {
    AUDIO_MOD_AXIS_PITCH = 0,
    AUDIO_MOD_AXIS_VOLUME = 1,
    AUDIO_MOD_AXIS_PAN = 2
} AudioModAxis;

typedef void (*AudioCmdHandler)(u8 opcode);
typedef s32 (*AudioSdkSetBusFn)(void *synth, void *voice, u32 bus);
typedef void (*AudioSdkSetVolFn)(void *synth, void *voice, s32 vol, s32 time);
typedef s32 (*AudioSdkStopVoiceFn)(void *synth, void *voice);
typedef s32 (*AudioSdkStartVoiceFn)(void *synth, void *voice, u32 param);
typedef s32 (*AudioSdkSetPanFn)(void *synth, void *voice, u32 pan, s32 ch);
typedef s32 (*AudioSdkSetPitchFn)(void *synth, void *voice, f32 ratio);

typedef struct AudioVoiceSlot {
    u8 raw[0x1C];
} AudioVoiceSlot;

typedef struct AudioSoundDef {
    u8 track_count;
    u8 bank_or_type;
} AudioSoundDef;

typedef struct AudioFadePair {
    u16 rate;
    u16 level;
} AudioFadePair;

typedef struct AudioSetupHeader {
    u8 track_count;
    u8 base_channel;
    u8 priority;
    u8 bank_or_type;
    u8 start_delay;
    u8 pad_05[3];
    u8 **track_ptrs;
    s16 mod_init[AUDIO_MOD_AXIS_COUNT];
} AudioSetupHeader;

typedef struct AudioChannelState {
    u32 sound_id;
    u8 priority;
    u8 start_delay;
    u8 dirty_flags;
    u8 pad_07;
    u8 *seq_cursor;
    u8 bank_or_type;
    u8 pad_0D;
    u8 voice_active;
    u8 stop_timer;
    u8 voice_bus;
    u8 pad_11[3];
    u32 voice_param;
    u16 tempo;
    u16 tempo_accum;
    u8 pad_1C;
    u8 pitch_mod_active;
    u8 pad_1E[2];
    u8 note_duration;
    u8 note_ticks;
    u8 gate_ratio;
    u8 default_gate;
    u8 gate_ticks;
    u8 base_note;
    u8 pad_26[2];
    s32 pitch;
    s16 transpose;
    s16 pitch_off_2E;
    s16 pitch_base_30;
    s16 pitch_off_32;
    s16 pitch_base_34;
    s16 pitch_delta;
    u16 pitch_fine;
    u16 vol_scale;
    u8 pad_3C[4];
    s16 vol_off_40;
    s16 vol_base_42;
    u8 pad_44[3];
    u8 env_active_47;
    u8 velocity;
    u8 vol_mode;
    u16 expression;
    u16 env_rate;
    u8 pad_4E[10];
    u16 pan;
    u8 pad_5A;
    u8 mod_active_5B;
    u8 pad_5C[33];
    u8 slide_active;
    u8 pad_7E[6];
    s32 prev_pitch;
    u8 pad_88[2];
    s16 slide_param;
    u8 pad_8C[6];
    u8 tail_mod_active;
    u8 pad_93[7];
    u16 lfo_param;
    u8 pad_9C[2];
    u8 lfo_active;
    u8 pad_9F[3];
    s16 mod_target[AUDIO_MOD_AXIS_COUNT];
    s16 mod_current[AUDIO_MOD_AXIS_COUNT];
    u8 pad_AE[2];
    f32 freq_ratio;
    s16 last_vol;
    u16 last_env;
    u8 state_B8[AUDIO_MOD_AXIS_COUNT];
    u8 state_BB[AUDIO_MOD_AXIS_COUNT];
    u8 release_vol;
    u8 release_step;
    s16 fade_target[AUDIO_MOD_AXIS_COUNT];
    s16 fade_current[AUDIO_MOD_AXIS_COUNT];
    s16 fade_step[AUDIO_MOD_AXIS_COUNT];
    u8 fade_timer[AUDIO_MOD_AXIS_COUNT];
    u8 pad_D5[3];
} AudioChannelState;

#endif /* AUDIO_SOUND_DRIVER_ALPHA_H */
