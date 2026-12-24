/* Core audio driver initialization, command queue dispatch, channel allocation, and parameter updates. */

#include "game_api.h"
#include "audio/sound_driver_core.h"

void Audio_Step_0001(void *client_ptr) {
    AudioDriverClient *client = client_ptr;
    AudioSdkInitFn sdk_init = __osSdkHelper_162;

    gAudioDriverState = 8;
    gWorkMem_0253 = 0;
    gWorkMem_0236 = 0;
    gWorkMem_0233[0] = 0;
    gAudioCommandQueueLen[0] = 0;
    gWorkMem_0231 = 0;
    gWorkMem_0234 = 0;
    gWorkMem_0235 = gWorkMem_0234;

    client->next = NULL;
    client->handler = Audio_Step_0002;
    client->client_data = client;

    sdk_init(gStaticData_0484, client, gWorkMem_0233, gAudioCommandQueueLen);
}

s32 Audio_Step_0002(s32 tick_arg) {
    u8 state = (u8)gAudioDriverState;

    (void)tick_arg;

    if (state != 0) {
        if (state == 8) {
            Audio_Math_0003();
        }
        gAudioDriverState = (u8)(gAudioDriverState - 1);
    } else {
        if ((u16)gWorkMem_0255 != 0) {
            Audio_Step_0025();
        }
        if ((u8)gWorkMem_0261 != 0) {
            Audio_Step_0016();
        }
        if ((u8)gWorkMem_0263 != 0) {
            Audio_Step_0017();
        }
        if ((u8)gAudioCommandLock == 0) {
            Audio_Step_0015();
        }
        Audio_Step_0043();
        gWorkMem_0231 = (gWorkMem_0231 + 1) & 0xFFFFU;
    }

    return 0x1388;
}

void Audio_Math_0003(void) {
    void *raw_players = gWorkMem_0258;
    void *raw_channels = gWorkMem_0505;
    void *raw_cur_ch = gWorkMem_0260;
    void *raw_banks = gWorkMem_0228;
    AudioSndPlayer *players = raw_players;
    SoundDriverCoreAudioChannelState *channels = raw_channels;
    SoundDriverCoreAudioChannelState **cur_ch_ptr = raw_cur_ch;
    AudioBankFile **bank_files = raw_banks;
    AudioSdkPlayerNewFn sdk_player_new = __osSdkHelper_040;
    AudioSdkVoiceSetFn sdk_voice_set = __osSdkHelper_174;
    AudioSdkGetHandleFn sdk_get_handle = __osSdkHelper_130;
    AudioSeqConfig seq_cfg;
    s32 i;

    for (i = 0; i < 20; i++) {
        SoundDriverCoreAudioChannelState *ch = &channels[i];

        seq_cfg.max_voices = 0xA;
        seq_cfg.max_events = 0;
        seq_cfg.max_channels = 0;

        sdk_player_new(gStaticData_0484, &players[i], &seq_cfg);

        *cur_ch_ptr = ch;
        ch->prog_index = 0;
        (*cur_ch_ptr)->bank_index = (*cur_ch_ptr)->prog_index;

        {
            AudioBankFile *bank_file = bank_files[(*cur_ch_ptr)->bank_index];
            AudioBank *bank = bank_file->banks[0];
            AudioInstrument *inst = bank->instruments[(*cur_ch_ptr)->prog_index];
            AudioSound *sound = inst->sounds[0];

            (*cur_ch_ptr)->wavetable = sound->wavetable;
        }

        (*cur_ch_ptr)->volume_scale = 1.0f;
        (*cur_ch_ptr)->voice_status = 0;
        (*cur_ch_ptr)->aux_status = 0;
        (*cur_ch_ptr)->active = 1;

        sdk_voice_set(gStaticData_0484, &players[i], (*cur_ch_ptr)->wavetable, 0x3F800000U, 0, 0x40, 0, 0);
    }

    Audio_Step_0028();
    gWorkMem_0265 = (u32)sdk_get_handle(gStaticData_0484, 0, 0);
}

void Audio_Step_0004(s32 sound_id) {
    Audio_EnqueueSoundCommand(sound_id & 0xFFFF, 0, 0);
}

void Audio_Step_0005(s32 sound_id) {
    Audio_EnqueueSoundCommand(sound_id & 0xFFFF, 0, 0);
}

void Audio_Step_0006(s32 sound_id, s32 param1) {
    Audio_EnqueueSoundCommand(sound_id & 0xFFFF, param1 & 0xFF, 0);
}

void Audio_Step_0007(s32 sound_id, s32 param2) {
    Audio_EnqueueSoundCommand(sound_id & 0xFFFF, 0, param2 & 0xFF);
}

void Audio_EnqueueSoundCommand(s32 sound_id, s32 param1, s32 param2) {
    s32 id = sound_id & 0xFFFF;
    s32 p1 = param1 & 0xFF;
    s32 p2 = param2 & 0xFF;
    s32 packed;
    u8 queue_len;
    s32 i;

    if (id == 0) {
        return;
    }

    gAudioCommandLock = CVL_AUDIO_LOCK_BUSY;
    if ((p1 == 0) || (p1 >= 0x80)) {
        packed = id;
    } else {
        packed = id + (p1 << 16);
    }

    if (p2 != 0) {
        packed |= p2 << 24;
    }

    queue_len = gAudioCommandQueueLen[0];
    if (queue_len < CVL_AUDIO_QUEUE_CAP) {
        for (i = 0; i < (s32)queue_len; i++) {
            if (id == (s32)(gAudioCommandQueue[i] & 0xFFFFU)) {
                gAudioCommandLock = CVL_AUDIO_LOCK_IDLE;
                return;
            }
        }
        gAudioCommandQueue[queue_len] = (u32)packed;
        gAudioCommandQueueLen[0] = (u8)(queue_len + 1);
    }

    gAudioCommandLock = CVL_AUDIO_LOCK_IDLE;
}

void Audio_Leaf_0008(s32 sound_id, s32 param_index, s16 value) {
    void *raw_params = gWorkMem_0250;
    AudioQueuedParam *params = raw_params;
    u8 count = (u8)gWorkMem_0252;
    u8 idx = (u8)(param_index & 0xFF);
    u16 id = (u16)(sound_id & 0xFFFF);

    if ((count < CVL_AUDIO_QUEUE_CAP) && (id != 0) && (idx < 3)) {
        params[count].sound_id = id;
        params[count].value = value;
        params[count].param_index = idx;
        gWorkMem_0252 = (u8)(count + 1);
        gAudioCommandLock = CVL_AUDIO_LOCK_IDLE;
    }
}

s16 Audio_Leaf_0009(s32 queue_index, s32 param_index) {
    void *raw_cur_ch = gWorkMem_0260;
    void *raw_params = gWorkMem_0250;
    SoundDriverCoreAudioChannelState **cur_ch_ptr = raw_cur_ch;
    AudioQueuedParam *params = raw_params;
    s32 p_idx = param_index & 0xFF;
    s32 q_idx = queue_index & 0xFF;
    SoundDriverCoreAudioChannelState *ch = *cur_ch_ptr;
    u8 scale = ch->param_scale[p_idx];

    if (scale != 0) {
        s32 base = (p_idx == 0) ? ((s32)ch->param_base[p_idx] << 8) : (s32)ch->param_base[p_idx];
        s32 scaled = ((s32)params[q_idx].value * (s32)scale) / 10;

        return (s16)(base + scaled);
    }

    return params[q_idx].value;
}

void Audio_Step_0010(s32 queue_index) {
    void *raw_params = gWorkMem_0250;
    void *raw_channels = gWorkMem_0505;
    void *raw_cur_ch = gWorkMem_0260;
    void *raw_ranges = gStaticData_0466;
    AudioQueuedParam *params = raw_params;
    SoundDriverCoreAudioChannelState *channels = raw_channels;
    SoundDriverCoreAudioChannelState **cur_ch_ptr = raw_cur_ch;
    AudioParamRange *ranges = raw_ranges;
    u8 param_idx = params[queue_index].param_index;
    u16 target_id = params[queue_index].sound_id;
    s32 i;

    for (i = 0; i < 20; i++) {
        SoundDriverCoreAudioChannelState *ch = &channels[i];

        *cur_ch_ptr = ch;
        if ((ch->sound_id & 0x7FFFU) == target_id) {
            s16 computed = Audio_Leaf_0009(queue_index & 0xFF, param_idx & 0xFF);
            s16 clamped = computed;

            if (computed < ranges[param_idx].min_val) {
                clamped = ranges[param_idx].min_val;
            } else if (ranges[param_idx].max_val < computed) {
                clamped = ranges[param_idx].max_val;
            }

            if (clamped != ch->params[param_idx]) {
                ch->params[param_idx] = clamped;
            }
        }
    }
}

void Audio_Leaf_0011(s32 slot_index, s32 level) {
    u8 clamped = (u8)(level & 0xFF);
    u8 slot = (u8)(slot_index & 0xFF);

    if (clamped >= 6) {
        clamped = 5;
    }

    if (slot < 2) {
        gWorkMem_0247[slot] = clamped;
        return;
    }

    gWorkMem_0247[0] = clamped;
    gWorkMem_0247[1] = clamped;
}

void Audio_Leaf_0012(void) {
    gWorkMem_0247[1] = 0;
    gWorkMem_0247[0] = 0;
}

s32 Audio_Leaf_0013(void) {
    s32 status = (s32)((gWorkMem_0238 & 0xFFFFU) + (gWorkMem_0240 & 0xFFFFU));
    void *raw_channels = gWorkMem_0505;
    SoundDriverCoreAudioChannelState *channels = raw_channels;

    if ((status == 0) && (channels[0].sound_id != 0) && (channels[0].sound_id < CVL_RANGE_MAX_256)) {
        status = CVL_INDEX_INVALID;
    }

    return status;
}

s16 Audio_Leaf_0014(s32 sound_id) {
    void *raw_channels = gWorkMem_0505;
    void *raw_cur_ch = gWorkMem_0260;
    SoundDriverCoreAudioChannelState *channels = raw_channels;
    SoundDriverCoreAudioChannelState **cur_ch_ptr = raw_cur_ch;
    u32 target = (u32)(sound_id & 0xFFFF);
    s32 i;

    for (i = 0; i < 20; i++) {
        if ((channels[i].sound_id & 0x7FFFU) == target) {
            SoundDriverCoreAudioChannelState *cur_ch = *cur_ch_ptr;
            s16 status = cur_ch[i].voice_status;

            if (status == 0) {
                status = 1;
            }
            return status;
        }
    }

    return 0;
}

void Audio_Step_0015(void) {
    void *raw_handlers = gStaticData_0467;
    AudioCmdHandler *handlers = raw_handlers;
    u8 queue_len = gAudioCommandQueueLen[0];
    s32 idx = 0;

    if (queue_len != 0) {
        do {
            u32 word = gAudioCommandQueue[idx];
            u32 cmd = word & 0xFFFFU;

            idx++;
            gWorkMem_0254 = word;
            gAudioCommandQueueLen[0] = (u8)(queue_len - 1);

            if (cmd < CVL_RANGE_MAX_256) {
                if (cmd < CVL_RANGE_MIN_16) {
                    handlers[cmd - 1]();
                } else {
                    Audio_Step_0023();
                }
            } else if (cmd < CVL_FLAG_HIGH_BIT16) {
                Audio_Step_0020(0);
            } else {
                Audio_Leaf_0041();
            }

            queue_len = gAudioCommandQueueLen[0];
        } while (queue_len != 0);
    }

    if ((u8)gWorkMem_0252 != 0) {
        s32 param_idx = 0;
        u8 rem;

        do {
            Audio_Step_0010(param_idx);
            param_idx++;
            rem = (u8)(gWorkMem_0252 - 1);
            gWorkMem_0252 = rem;
        } while (rem != 0);
    }
}

void Audio_Step_0016(void) {
    void *raw_reqs = gWorkMem_0262;
    void *raw_pending = gWorkMem_0248;
    AudioSpatialRequest *reqs = raw_reqs;
    AudioPendingRequest *pending = raw_pending;
    u8 count = (u8)gWorkMem_0261;

    while (count != 0) {
        count = (u8)(count - 1);
        gWorkMem_0261 = count;

        {
            AudioSpatialRequest *req = &reqs[count];
            AudioSpatialSoundDef *def = req->def;
            u16 flags = req->flags;
            s16 shifted = (s16)(flags >> 3);
            s16 shifted2 = (s16)(shifted >> 3);
            s16 shifted3 = (s16)(shifted2 >> 3);
            s16 raw_x = (s16)(shifted & 0x3FFF);
            s16 raw_y = (s16)(shifted2 & 0xFF);
            s16 raw_z = (s16)(shifted3 & 0x7F);
            s16 x = raw_x;
            s16 y = raw_y;
            s16 z = raw_z;
            u32 cmd;

            if (def->max_x != 0) {
                s16 limit_x = (s16)((s8)def->max_x << 8);

                if (limit_x < raw_x) {
                    do {
                        x = (s16)(x >> 1);
                    } while (limit_x < x);
                }
            } else {
                x = 0;
            }

            if (def->max_y != 0) {
                if ((s32)def->max_y < (s32)raw_y) {
                    do {
                        y = (s16)(y >> 1);
                    } while ((s32)def->max_y < (s32)y);
                }
            } else {
                y = 0;
            }

            if (def->max_z != 0) {
                if ((s32)def->max_z < (s32)raw_z) {
                    do {
                        z = (s16)(z >> 1);
                    } while ((s32)def->max_z < (s32)z);
                }
            } else {
                z = 0;
            }

            if ((flags & 1U) != 0) {
                x = (s16)(-x);
            }
            if ((flags & 2U) != 0) {
                y = (s16)(-y);
            }
            if ((flags & 4U) != 0) {
                z = (s16)(-z);
            }

            pending->pan_x = x;
            cmd = ((u32)req->upper_flags << 16) + def->sound_id;
            gWorkMem_0254 = cmd;
            pending->pan_y = y;
            pending->pan_z = z;

            if ((cmd & 0x7FFFU) >= CVL_RANGE_MAX_256) {
                Audio_Step_0020(1);
                count = (u8)gWorkMem_0261;
            }
        }
    }
}

s32 Audio_Step_0017(void) {
    void *raw_ctrl = gWorkMem_0264;
    void *raw_handlers = gStaticData_0467;
    AudioControlEntry *ctrl = raw_ctrl;
    AudioCmdHandler *handlers = raw_handlers;
    u8 count = (u8)gWorkMem_0263;

    while (count != 0) {
        u16 sound_id;
        u8 mode;

        count = (u8)(count - 1);
        gWorkMem_0263 = count;

        sound_id = ctrl[count].sound_id;
        mode = ctrl[count].mode;

        switch (mode) {
            case AUDIO_CTRL_PLAY:
                gWorkMem_0254 = sound_id;
                if (sound_id < CVL_RANGE_MAX_256) {
                    if (sound_id < CVL_RANGE_MIN_16) {
                        handlers[sound_id - 1]();
                    } else {
                        Audio_Step_0023();
                    }
                } else {
                    Audio_Step_0020(0);
                }
                break;

            case AUDIO_CTRL_STOP_OR_FADE:
                Audio_Step_0018(sound_id);
                break;

            case AUDIO_CTRL_RAMP_PARAM_0:
                Audio_Leaf_0019(0, sound_id);
                break;

            case AUDIO_CTRL_RAMP_PARAM_1:
                Audio_Leaf_0019(1, sound_id);
                break;

            case AUDIO_CTRL_RAMP_PARAM_2:
                Audio_Leaf_0019(2, sound_id);
                break;

            default:
                break;
        }

        count = (u8)gWorkMem_0263;
    }

    return 0;
}

void Audio_Step_0018(u32 sound_id) {
    void *raw_ctrl = gWorkMem_0264;
    void *raw_channels = gWorkMem_0505;
    void *raw_cur_ch = gWorkMem_0260;
    AudioControlEntry *ctrl = raw_ctrl;
    SoundDriverCoreAudioChannelState *channels = raw_channels;
    SoundDriverCoreAudioChannelState **cur_ch_ptr = raw_cur_ch;
    u8 rate = ctrl[gWorkMem_0263 & 0xFFU].rate;
    s32 i;

    if (rate != 0) {
        for (i = 0; i < 22; i++) {
            SoundDriverCoreAudioChannelState *ch = &channels[i];

            *cur_ch_ptr = ch;
            if ((ch->sound_id & 0x7FFFU) == sound_id) {
                u8 cur_rate = ctrl[gWorkMem_0263 & 0xFFU].rate;
                u8 step = (u8)(0x100 / cur_rate);

                ch->fade_out_flag = 0xFF;
                (*cur_ch_ptr)->fade_out_step = (step == 0) ? 1 : step;
            }
        }
        return;
    }

    if (sound_id < CVL_RANGE_MAX_256) {
        if ((channels[0].sound_id & 0x7FFFU) == sound_id) {
            Audio_Step_0029();
        }
    } else {
        for (i = 0; i < 22; i++) {
            if ((channels[i].sound_id & 0x7FFFU) == sound_id) {
                Audio_Step_0030(i);
            }
        }
    }
}

void Audio_Leaf_0019(s32 param_index, s32 sound_id) {
    void *raw_ctrl = gWorkMem_0264;
    void *raw_channels = gWorkMem_0505;
    void *raw_cur_ch = gWorkMem_0260;
    AudioControlEntry *ctrl = raw_ctrl;
    SoundDriverCoreAudioChannelState *channels = raw_channels;
    SoundDriverCoreAudioChannelState **cur_ch_ptr = raw_cur_ch;
    u8 rate = ctrl[gWorkMem_0263 & 0xFFU].rate;
    s16 target = ctrl[gWorkMem_0263 & 0xFFU].target;
    s32 i;

    for (i = 0; i < 20; i++) {
        SoundDriverCoreAudioChannelState *ch = &channels[i];

        *cur_ch_ptr = ch;
        if ((s32)(ch->sound_id & 0x7FFFU) == sound_id) {
            s16 cur_val = ch->cur_vals[param_index];

            if (target != cur_val) {
                ch->step_counts[param_index] = rate;
                (*cur_ch_ptr)->target_vals[param_index] = target;
                (*cur_ch_ptr)->step_vals[param_index] = (s16)((target - cur_val) / (s32)rate);
            }
        }
    }
}

void Audio_Step_0020(s32 is_spatial) {
    void *raw_banks = gStaticData_0457;
    void *raw_pending = gWorkMem_0248;
    void *raw_channels = gWorkMem_0505;
    void *raw_buf = gWorkMem_0257;
    SoundDriverCoreAudioSoundDef **banks = raw_banks;
    AudioPendingRequest *pending = raw_pending;
    SoundDriverCoreAudioChannelState *channels = raw_channels;
    void **single_cmd_slot = raw_buf;
    s32 sound_id = (s32)(gWorkMem_0254 & 0x7FFFU);

    if (sound_id >= 0x3E5) {
        Audio_Step_0021();
        return;
    }

    if (sound_id >= 0x200) {
        SoundDriverCoreAudioSoundDef *def = &banks[sound_id >> 8][sound_id & 0xFF];
        u8 ch = (u8)(def->channel_ctrl >> 4);
        u8 found = ch;

        pending->priority = def->ctrl & 0x1F;
        pending->sub_param = def->channel_ctrl & 0xF;

        if (ch == 0) {
            s32 i;

            for (i = 0xA; i < 0x14; i++) {
                if (sound_id == (s32)(channels[i].sound_id & 0x7FFFU)) {
                    ch = (u8)i;
                    found = ch;
                    break;
                }
            }
            if (found == 0) {
                ch = (u8)Audio_Leaf_0022(1);
            }
        }

        if (pending->priority >= channels[ch].priority) {
            pending->channel = ch;
            pending->op = 1;
            pending->data = gWorkMem_0257;
            *single_cmd_slot = def->payload;
            pending->mode = 6;
            Audio_Step_0027(is_spatial);
        }
    } else if (sound_id < 0x1F8) {
        SoundDriverCoreAudioSoundDef *def = &banks[sound_id >> 8][sound_id & 0xFF];
        u8 ctrl = def->ctrl;
        u8 pri = ctrl & 0x1F;
        u8 ch = (u8)(def->channel_ctrl >> 4);
        u8 found = ch;

        pending->priority = pri;
        pending->op = (u8)((ctrl >> 5) + 1);
        pending->sub_param = def->channel_ctrl & 0xF;

        if ((ch == 7) && (pri < channels[7].priority)) {
            return;
        }

        if (pending->op == 2) {
            if (found == 0) {
                s32 i;

                for (i = 0x12; i != 8; i -= 2) {
                    if (sound_id == (s32)(channels[i].sound_id & 0x7FFFU)) {
                        ch = (u8)i;
                        found = ch;
                        break;
                    }
                }
                if (found == 0) {
                    ch = (u8)Audio_Leaf_0022(2);
                }
            }

            if ((pending->priority < channels[ch].priority) || (pending->priority < channels[ch + 1].priority)) {
                return;
            }
        }

        pending->channel = ch;
        pending->data = def->payload;
        pending->mode = 6;
        Audio_Step_0027(is_spatial);
    }
}

void Audio_Step_0021(void) {
    void *raw_defs = gWorkMem_0503;
    void *raw_pending = gWorkMem_0248;
    void *raw_channels = gWorkMem_0505;
    void *raw_buf = gWorkMem_0257;
    SoundDriverCoreAudioSoundDef *defs = raw_defs;
    AudioPendingRequest *pending = raw_pending;
    SoundDriverCoreAudioChannelState *channels = raw_channels;
    void **single_cmd_slot = raw_buf;
    s32 sound_id = (s32)(gWorkMem_0254 & 0x7FFFU);

    if (sound_id < 0x421) {
        SoundDriverCoreAudioSoundDef *def = &defs[sound_id - 0x3E5];
        u8 ch = (u8)(((def->channel_ctrl >> 4) + 0xF) & 0xFF);
        u8 found = ch;

        pending->priority = def->ctrl & 0x1F;

        if (ch == 0xF) {
            s32 i;

            for (i = 0x14; i < 0x16; i++) {
                if (sound_id == (s32)(channels[i].sound_id & 0x7FFFU)) {
                    ch = (u8)i;
                    found = ch;
                    break;
                }
            }
            if (found == 0xF) {
                ch = (u8)Audio_Leaf_0022(0);
            }
        }

        if (pending->priority >= channels[ch].priority) {
            pending->channel = ch;
            pending->op = 1;
            pending->data = gWorkMem_0257;
            *single_cmd_slot = def->payload;
            pending->sub_param = 0;
            pending->mode = 0;
            Audio_Step_0027(0);
        }
    }
}

s32 Audio_Leaf_0022(s32 kind_arg) {
    void *raw_channels = gWorkMem_0505;
    SoundDriverCoreAudioChannelState *channels = raw_channels;
    s32 kind = kind_arg & 0xFF;

    if (kind == 1) {
        s32 best_ch = 0xA;
        u8 best_pri = channels[10].priority;
        s32 i;

        for (i = 0xB; i < 0x14; i++) {
            u8 pri = channels[i].priority;

            if (pri <= best_pri) {
                best_ch = i;
                best_pri = pri;
            }
        }
        return best_ch;
    }

    if (kind == 0) {
        s32 best_ch = 0x14;
        u8 best_pri = channels[20].priority;
        s32 i;

        for (i = 0x15; i < 0x16; i++) {
            u8 pri = channels[i].priority;

            if (pri <= best_pri) {
                best_ch = i;
                best_pri = pri;
            }
        }
        return best_ch;
    }

    {
        s32 best_ch = 0x12;
        s32 best_pri = 0xFF;
        s32 i = 0x12;

        do {
            s32 pick = i;
            u8 pri;

            if (channels[i].priority < channels[i + 1].priority) {
                pick = (i + 1) & 0xFF;
            }
            pri = channels[pick].priority;
            if ((s32)pri <= best_pri) {
                best_ch = i;
                best_pri = pri;
            }
            i = (i - 2) & 0xFF;
        } while (i >= 0xA);

        return best_ch;
    }
}

void Audio_Step_0023(void) {
    void *raw_defs = gWorkMem_0502;
    void *raw_pending = gWorkMem_0248;
    SoundDriverCoreAudioSoundDef *defs = raw_defs;
    AudioPendingRequest *pending = raw_pending;
    s32 cmd;

    if (gWorkMem_0240 != 0) {
        Audio_Step_0028();
    } else {
        Audio_Step_0029();
    }

    cmd = (s32)(gWorkMem_0254 & 0x7FFFU);
    if (cmd < 0xC0) {
        if (cmd < 0xB6) {
            u8 *null_base = NULL;

            if ((u32)cmd != gWorkMem_0253) {
                gWorkMem_0255 = (u32)cmd;
                gWorkMem_0256 = 4;
                return;
            }
            Audio_Step_0026((u16)cmd, &null_base[6]);
        }
    } else if (cmd < 0xC1) {
        SoundDriverCoreAudioSoundDef *def = &defs[(cmd - 0xC0) & 0xFFFF];

        pending->channel = 0;
        pending->priority = 0x1E;
        pending->mode = 6;
        pending->op = def->ctrl;
        pending->sub_param = def->channel_ctrl;
        pending->data = def->payload;
        Audio_Step_0027(0);
    }
}

s32 Audio_Leaf_0024(u8 entry_index, void *data_ptr) {
    u8 *bytes = data_ptr;
    u32 base = (u32)entry_index * 2U;
    s32 len = (((s32)bytes[base] << 8) + (s32)bytes[base + 1]) & 0xFFFF;
    s32 expected = (((s32)bytes[base + 2] << 8) + (s32)bytes[base + 3]) & 0xFFFF;
    s32 sum = 0;
    s32 i;

    for (i = 0; i < len; i = (i + 1) & 0xFFFF) {
        sum = (sum + (s32)bytes[base + 4U + (u32)i]) & 0xFFFF;
    }

    if (sum == expected) {
        gStaticData_0469 = 0;
        return 1;
    }

    gStaticData_0469 += 1;
    return 0;
}

void Audio_Step_0025(void) {
    u8 timer = (u8)(gWorkMem_0256 - 1);

    gWorkMem_0256 = timer;
    if (timer == 0) {
        void *raw_starts = gStaticData_0462;
        void *raw_ends = gStaticData_0464;
        void *raw_seq_table = gWorkMem_0501;
        u32 *rom_starts = raw_starts;
        u32 *rom_ends = raw_ends;
        AudioSeqTableEntry *seq_table = raw_seq_table;
        u16 seq_idx;
        u32 rom_start;

        if ((u8)gWorkMem_0060 != 0) {
            gWorkMem_0256 = 1;
            return;
        }

        seq_idx = (u16)(gWorkMem_0255 - 0x10U);
        rom_start = rom_starts[seq_idx];
        gWorkMem_0253 = gWorkMem_0255 & 0xFFU;

        Boot_Step_0039(rom_start, gWorkMem_0520, (s32)(rom_ends[seq_idx] - rom_start));

        if (Audio_Leaf_0024(seq_table[seq_idx].header_index, gWorkMem_0520) == 0) {
            if ((s32)gStaticData_0469 >= 5) {
                gWorkMem_0255 = 0;
                gWorkMem_0253 = 0;
                return;
            }
            gWorkMem_0256 = 1;
            return;
        }

        {
            u8 *null_base = NULL;

            Audio_Step_0026((u16)gWorkMem_0255, &null_base[5]);
        }
        gWorkMem_0255 = 0;
    }
}
