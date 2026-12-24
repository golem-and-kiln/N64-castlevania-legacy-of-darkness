#ifndef AUDIO_SOUND_DRIVER_BETA_H
#define AUDIO_SOUND_DRIVER_BETA_H

#include "common.h"

typedef enum AudioEnvPhase {
    AUDIO_ENV_PHASE_ATTACK = 0,
    AUDIO_ENV_PHASE_DECAY = 1,
    AUDIO_ENV_PHASE_SUSTAIN = 2,
    AUDIO_ENV_PHASE_RELEASE = 3
} AudioEnvPhase;

typedef struct AudioTrackState {
    u32 flags_and_vol;      /* 0x00 */
    u8 pad_04[2];           /* 0x04 */
    u8 state_flags;         /* 0x06 */
    u8 pad_07[5];           /* 0x07 */
    u8 bank_id;             /* 0x0C */
    u8 program_id;          /* 0x0D */
    u8 pad_0E;              /* 0x0E */
    u8 mute_flag;           /* 0x0F */
    u8 reverb_send;         /* 0x10 */
    u8 pad_11[3];           /* 0x11 */
    void *wavetable;        /* 0x14 */
    u16 volume;             /* 0x18 */
    u8 pad_1A[2];           /* 0x1A */
    u8 volume_target;       /* 0x1C */
    u8 volume_fade_frames;  /* 0x1D */
    s16 volume_fade_step;   /* 0x1E */
    u8 pad_20[2];           /* 0x20 */
    u8 env_lock;            /* 0x22 */
    u8 pad_23[2];           /* 0x23 */
    u8 drum_note;           /* 0x25 */
    u8 pad_26[6];           /* 0x26 */
    s16 pitch_transpose;    /* 0x2C */
    u16 pitch_bend;         /* 0x2E */
    s16 pitch_detune;       /* 0x30 */
    u8 pad_32[8];           /* 0x32 */
    u16 expr_volume;        /* 0x3A */
    u8 pad_3C[8];           /* 0x3C */
    s16 expr_fade_step;     /* 0x44 */
    u8 expr_target;         /* 0x46 */
    u8 expr_fade_frames;    /* 0x47 */
    u8 pad_48;              /* 0x48 */
    u8 env_phase;           /* 0x49 */
    u16 env_level;          /* 0x4A */
    u16 env_timer;          /* 0x4C */
    u16 attack_time;        /* 0x4E */
    u16 decay_time;         /* 0x50 */
    u16 sustain_time;       /* 0x52 */
    u16 sustain_drop;       /* 0x54 */
    u16 release_time;       /* 0x56 */
    u16 pan;                /* 0x58 */
    u8 pan_target;          /* 0x5A */
    u8 pan_fade_frames;     /* 0x5B */
    s16 pan_fade_step;      /* 0x5C */
    u8 pad_5E[0x58];        /* 0x5E */
    u16 gate_timer;         /* 0xB6 */
} AudioTrackState;

typedef struct AudioPresetEntry {
    s8 transpose_coarse;
    s8 transpose_fine;
    s8 attack_idx;
    u8 decay_and_sustain;
    u8 sustain_idx;
    s8 release_idx;
    s8 pan_byte;
} AudioPresetEntry;

typedef struct AudioDrumEntry {
    u8 program_id;
    u8 preset[7];
} AudioDrumEntry;

typedef struct AudioEnvStepEntry {
    u16 value;
    u16 pad_02[3];
} AudioEnvStepEntry;

typedef struct AudioSoundDesc {
    void *envelope;
    void *keymap;
    void *wavetable;
} AudioSoundDesc;

typedef struct AudioInstrumentDesc {
    u8 pad_00[0x10];
    AudioSoundDesc *sound_array[1];
} AudioInstrumentDesc;

typedef struct AudioBankDesc {
    u8 pad_00[0x0C];
    AudioInstrumentDesc *inst_array[1];
} AudioBankDesc;

typedef struct AudioBankSlot {
    u32 pad_00;
    AudioBankDesc *bank;
} AudioBankSlot;

typedef struct SoundDriverBetaAudioVoiceSlot {
    u8 pad_00[0x1C];
} SoundDriverBetaAudioVoiceSlot;

#endif /* AUDIO_SOUND_DRIVER_BETA_H */
