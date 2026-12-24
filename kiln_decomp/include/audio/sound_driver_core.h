#ifndef AUDIO_SOUND_DRIVER_CORE_H
#define AUDIO_SOUND_DRIVER_CORE_H

#include "common.h"

typedef s32 (*AudioDriverCallback)(s32);
typedef void (*AudioCmdHandler)(void);
typedef s32 (*AudioSdkInitFn)(u32, void *, void *, void *);
typedef s32 (*AudioSdkPlayerNewFn)(u32, void *, void *);
typedef s32 (*AudioSdkVoiceSetFn)(u32, void *, u32, u32, s32, s32, s32, s32);
typedef s32 (*AudioSdkGetHandleFn)(u32, s32, s32);

typedef struct AudioDriverClient {
    struct AudioDriverClient *next;
    void *client_data;
    AudioDriverCallback handler;
} AudioDriverClient;

typedef struct AudioSeqConfig {
    s16 max_voices;
    s16 max_events;
    u8 max_channels;
    u8 pad_05;
} AudioSeqConfig;

typedef struct AudioSndPlayer {
    u8 data[0x1C];
} AudioSndPlayer;

typedef struct AudioSound {
    u32 envelope;
    u32 key_map;
    u32 wavetable;
} AudioSound;

typedef struct AudioInstrument {
    u8 header[0x10];
    AudioSound *sounds[1];
} AudioInstrument;

typedef struct AudioBank {
    u8 header[0x0C];
    AudioInstrument *instruments[1];
} AudioBank;

typedef struct AudioBankFile {
    u8 header[0x04];
    AudioBank *banks[1];
} AudioBankFile;

typedef struct SoundDriverCoreAudioChannelState {
    u32 sound_id;
    u8 priority;
    u8 pad_05[7];
    u8 bank_index;
    u8 prog_index;
    u8 active;
    u8 pad_0F[5];
    u32 wavetable;
    u8 pad_18[0x8A];
    s16 params[3];
    u8 pad_A8[8];
    f32 volume_scale;
    s16 voice_status;
    s16 aux_status;
    u8 param_scale[3];
    s8 param_base[3];
    u8 fade_out_flag;
    u8 fade_out_step;
    s16 target_vals[3];
    s16 cur_vals[3];
    s16 step_vals[3];
    u8 step_counts[3];
    u8 pad_D5[3];
} SoundDriverCoreAudioChannelState;

typedef struct AudioQueuedParam {
    u16 sound_id;
    s16 value;
    u8 param_index;
    u8 pad_05;
} AudioQueuedParam;

typedef struct AudioParamRange {
    s16 min_val;
    s16 max_val;
} AudioParamRange;

typedef struct AudioPendingRequest {
    u8 op;
    u8 channel;
    u8 priority;
    u8 sub_param;
    u8 mode;
    u8 pad_05[3];
    void *data;
    s16 pan_x;
    s16 pan_y;
    s16 pan_z;
} AudioPendingRequest;

typedef struct AudioSpatialSoundDef {
    u16 sound_id;
    u8 max_x;
    u8 max_y;
    u8 max_z;
} AudioSpatialSoundDef;

typedef struct AudioSpatialRequest {
    u16 flags;
    u16 pad_02;
    AudioSpatialSoundDef *def;
    u16 upper_flags;
    u16 pad_0A;
} AudioSpatialRequest;

typedef struct AudioControlEntry {
    u16 sound_id;
    u8 mode;
    u8 rate;
    s16 target;
} AudioControlEntry;

typedef struct SoundDriverCoreAudioSoundDef {
    u8 ctrl;
    u8 channel_ctrl;
    u8 pad_02[2];
    void *payload;
} SoundDriverCoreAudioSoundDef;

typedef struct AudioSeqTableEntry {
    u8 header_index;
    u8 flags;
} AudioSeqTableEntry;

typedef enum AudioControlMode {
    AUDIO_CTRL_PLAY = 0,
    AUDIO_CTRL_STOP_OR_FADE = 1,
    AUDIO_CTRL_RAMP_PARAM_0 = 2,
    AUDIO_CTRL_RAMP_PARAM_1 = 3,
    AUDIO_CTRL_RAMP_PARAM_2 = 4
} AudioControlMode;

STATIC_ASSERT(sizeof(AudioSeqConfig) == 6, "AudioSeqConfig size");
STATIC_ASSERT(sizeof(AudioSndPlayer) == 0x1C, "AudioSndPlayer size");
STATIC_ASSERT(sizeof(SoundDriverCoreAudioChannelState) == 0xD8, "AudioChannelState size");
STATIC_ASSERT(sizeof(AudioQueuedParam) == 6, "AudioQueuedParam size");
STATIC_ASSERT(sizeof(AudioParamRange) == 4, "AudioParamRange size");
STATIC_ASSERT(sizeof(AudioControlEntry) == 6, "AudioControlEntry size");
STATIC_ASSERT(sizeof(AudioSeqTableEntry) == 2, "AudioSeqTableEntry size");

#endif /* AUDIO_SOUND_DRIVER_CORE_H */
