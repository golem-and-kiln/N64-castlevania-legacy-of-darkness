/* Core animation channel blending, frame data caching, and motion slot updates. */
#include "game_api.h"
#include "core/math_and_lists_delta.h"

static void *CoreMath_AddrToPtr(u32 addr) {
    u8 *base = NULL;

    return &base[addr];
}

static s32 CoreMath_PtrToAddr(void *ptr) {
    u8 *bytes = ptr;
    u8 *base = NULL;

    return (s32)(bytes - base);
}

void CoreMath_Step_0072(s32 slot_addr) {
    DualSlot_TestActiveFlags(CoreMath_AddrToPtr((u32)slot_addr), 0x40);
}

s32 CoreMath_Step_0073(s32 slot_addr) {
    return DualSlot_TestActiveFlags(CoreMath_AddrToPtr((u32)slot_addr), 0x40) == 0;
}

void CoreMath_Step_0074(s32 slot_addr) {
    DualSlot_TestActiveFlags(CoreMath_AddrToPtr((u32)slot_addr), 0x20);
}

s32 CoreMath_Step_0075(s32 slot_addr) {
    return DualSlot_TestActiveFlags(CoreMath_AddrToPtr((u32)slot_addr), 0x20) == 0;
}

s32 CoreMath_Step_0076(void *node) {
    s32 active = CoreMath_Leaf_0066(node, 0) != 0;

    if (!active) {
        active = DualSlot_TestActiveFlags(node, 0x10) != 0;
    }
    return active;
}

s32 CoreMath_Step_0077(void *node) {
    s32 active = CoreMath_Leaf_0066(node, 0) != 0;

    if (!active) {
        active = DualSlot_TestActiveFlags(node, 0x10) == 0;
    }
    return active;
}

s32 CoreMath_Step_0078(void *node) {
    s32 active = CoreMath_Leaf_0066(node, 0) != 0;

    if (!active) {
        active = DualSlot_TestActiveFlags(node, 0x80) != 0;
    }
    return active;
}

void * CoreMath_Step_0079(void *context, void *track_a, void *channel_key, f32 extra) {
    CoreAnimChannel *channel = CoreMath_Step_0058(context, channel_key);

    (void)extra;
    channel->track_a = track_a;
    return channel;
}

void * CoreMath_Step_0080(void *context, s32 track_a, void *channel_key, f32 extra) {
    CoreAnimChannel *channel = CoreMath_Step_0059(context);

    (void)track_a;
    (void)channel_key;
    (void)extra;
    return channel;
}

void * CoreMath_Step_0081(void *context, void *track_a, void *channel_key, f32 extra, void *filter_ptr) {
    CoreAnimPtrFilterFn filter = filter_ptr;

    if (filter(context, channel_key) != 0) {
        return CoreMath_Step_0079(context, track_a, channel_key, extra);
    }
    return NULL;
}

void * CoreMath_Step_0082(void *context, s32 track_a, void *channel_key, f32 extra, void *filter_ptr) {
    CoreAnimPtrFilterFn filter = filter_ptr;

    if (filter(context, channel_key) != 0) {
        return CoreMath_Step_0080(context, track_a, channel_key, extra);
    }
    return NULL;
}

void CoreMath_Step_0083(s32 context, void *track_a, s32 channel_key, void *track_c) {
    CoreAnimChannel *channel = CoreMath_Step_0058(
        CoreMath_AddrToPtr((u32)context),
        CoreMath_AddrToPtr((u32)channel_key)
    );

    channel->track_a = track_a;
    channel->track_c = track_c;
}

void CoreMath_Step_0084(s32 context, void *track_a, s32 channel_key, s32 track_c) {
    /* CoreMath_Step_0059 returns void in game_api.h; call preserves dispatch order. */
    CoreMath_Step_0059(CoreMath_AddrToPtr((u32)context));
    (void)track_a;
    (void)channel_key;
    (void)track_c;
}

s32 CoreMath_Math_0085(s32 context, void *track_a, s32 channel_key, void *track_c, f32 extra, void *filter_ptr) {
    CoreAnimFilterFn filter = filter_ptr;

    (void)extra;
    if (filter(context, channel_key) != 0) {
        CoreMath_Step_0083(context, track_a, channel_key, track_c);
        return 1;
    }
    return 0;
}

s32 CoreMath_Math_0086(s32 context, void *track_a, s32 channel_key, s32 track_c, f32 extra, void *filter_ptr) {
    CoreAnimFilterFn filter = filter_ptr;

    (void)extra;
    if (filter(context, channel_key) != 0) {
        CoreMath_Step_0084(context, track_a, channel_key, track_c);
        return 1;
    }
    return 0;
}

void CoreMath_Step_0087(void *pair_ptr) {
    CoreAnimPair *pair = pair_ptr;
    CoreAnimChannel *channel = &pair->channels[pair->flags & 1U];

    channel->flags &= 0xBFU;
    CoreMath_Step_0039(channel);
}

void CoreMath_Step_0088(s32 heap_size, s32 cache_count) {
    u32 heap_base = CoreObj_Step_0018(0, (u32)heap_size);

    CoreObj_Leaf_0010(CoreMath_AddrToPtr(heap_base), (u32)heap_size);
    CoreObj_Leaf_0012(1, CoreMath_AddrToPtr(heap_base), heap_size, 0x8000);
    gWorkMem_0017 = (u32)cache_count;
    gWorkMem_0016 = CoreObj_Step_0018(1, (u32)(cache_count * 12));
}

s16 CoreMath_Math_0089(void *table_ptr, s32 frame_index, void *out_primary_ptr, void *out_secondary_ptr) {
    CoreAnimChunkDesc *chunk = table_ptr;
    void **out_primary = out_primary_ptr;
    void **out_secondary = out_secondary_ptr;
    s32 local_index;
    s32 entry_count;

    if (chunk == NULL) {
        *out_primary = NULL;
        *out_secondary = NULL;
        return 0;
    }

    entry_count = chunk->entry_count;
    local_index = frame_index;
    if (entry_count != 0) {
        while (frame_index >= entry_count) {
            local_index = frame_index - entry_count;
            chunk++;
            entry_count = chunk->entry_count;
            if (entry_count == 0) {
                break;
            }
        }
    }

    if ((chunk->flags & CVL_FLAG_HIGH_BIT16) != 0) {
        CoreAnimCacheEntry *cache = CoreMath_AddrToPtr(gWorkMem_0016);
        CoreAnimCacheEntry *entry = &cache[frame_index];

        if (entry->primary != NULL) {
            *out_primary = entry->primary;
            *out_secondary = entry->secondary;
        } else {
            u32 primary_size = chunk->primary_offsets[local_index + 1] - chunk->primary_offsets[local_index];
            u32 secondary_size = chunk->secondary_offsets[local_index + 1] - chunk->secondary_offsets[local_index];
            u32 alloc_addr = CoreObj_Step_0018(1, primary_size + secondary_size);
            u8 *alloc_bytes = CoreMath_AddrToPtr(alloc_addr);

            entry->primary = alloc_bytes;
            *out_primary = alloc_bytes;
            entry->secondary = &alloc_bytes[primary_size];
            *out_secondary = entry->secondary;

            Engine_DispatchWithGlobalTarget(
                &chunk->primary_base[CVL_ROM_END + chunk->primary_offsets[local_index]],
                entry->primary,
                (s32)primary_size
            );
            Engine_DispatchWithGlobalTarget(
                &chunk->secondary_base[CVL_ROM_END + chunk->secondary_offsets[local_index]],
                entry->secondary,
                (s32)secondary_size
            );
        }
        entry->ttl = (s32)(u32)(kFloatConst_0276 * 0.5f);
    } else {
        *out_primary = &chunk->primary_base[chunk->primary_offsets[local_index]];
        *out_secondary = &chunk->secondary_base[chunk->secondary_offsets[local_index]];
    }

    return chunk->group_id;
}

void CoreMath_Step_0090(void *channel_ptr) {
    CoreAnimChannel *channel = channel_ptr;
    void *anim_table = channel->anim_table;

    if (anim_table != NULL) {
        CoreMath_Math_0089(anim_table, channel->frame_index, &channel->track_a, &channel->track_b);
    }
}

void CoreMath_Step_0091(void) {
    CoreAnimCacheEntry *cache = CoreMath_AddrToPtr(gWorkMem_0016);
    s32 count = (s32)gWorkMem_0017;
    s32 i;

    for (i = 0; i < count; i++) {
        if (cache[i].ttl != 0) {
            cache[i].ttl--;
            if (cache[i].ttl == 0) {
                CoreObj_Leaf_0022(cache[i].primary);
                cache[i].primary = NULL;
                cache[i].secondary = NULL;
            }
        }
    }
}

s32 CoreMath_Math_0092(void *pair_ptr, void *host_ptr) {
    CoreAnimPair *pair = pair_ptr;
    CoreAnimHost *host = host_ptr;
    CoreAnimTarget *target = host->target;
    u32 active_idx = pair->flags & 1U;
    CoreAnimChannel *active_ch = &pair->channels[active_idx];

    if ((pair->flags & 2U) != 0) {
        CoreAnimChannel *prev_ch = &pair->channels[active_idx ^ 1U];
        u8 step = pair->blend_step;
        u8 duration = pair->blend_duration;
        f32 blend_t;
        f64 blend_t_d;

        if (step < duration) {
            step++;
            pair->blend_step = step;
        }
        blend_t = (f32)((1.0 / (f64)duration) * (f64)step);
        blend_t_d = blend_t;
        if (blend_t_d >= 1.0) {
            pair->flags &= 0xFDU;
        }

        CoreMath_Step_0090(active_ch);
        CoreMath_Step_0090(prev_ch);

        if (((prev_ch->flags ^ active_ch->flags) & 0x10U) != 0) {
            if ((prev_ch->flags & 0x10U) != 0) {
                if (prev_ch->track_a != NULL) {
                    CoreMath_Step_0170(CoreMath_PtrToAddr(prev_ch));
                    target->weight = -target->weight;
                }
                if (active_ch->track_a != NULL) {
                    CoreMath_Step_0173(CoreMath_PtrToAddr(active_ch), blend_t);
                }
                if (prev_ch->track_b != NULL) {
                    CoreMath_Step_0139(prev_ch, prev_ch->mask);
                    if (pair->callback != NULL) {
                        pair->callback(host_ptr, 0);
                    }
                }
                if (active_ch->track_b != NULL) {
                    CoreMath_Math_0144(active_ch, target, blend_t);
                }
                if (prev_ch->track_c != NULL) {
                    CoreMath_Math_0029(target, prev_ch->mask);
                    if (pair->callback != NULL) {
                        pair->callback(host_ptr, 1);
                    }
                }
                if (active_ch->track_c != NULL) {
                    CoreMath_Math_0032(blend_t, active_ch, active_ch->mask);
                }
            } else {
                f32 inv_blend_t = (f32)(1.0 - blend_t_d);

                if (active_ch->track_a != NULL) {
                    CoreMath_Step_0170(CoreMath_PtrToAddr(active_ch));
                    target->weight = -target->weight;
                }
                if (prev_ch->track_a != NULL) {
                    CoreMath_Step_0173(CoreMath_PtrToAddr(prev_ch), inv_blend_t);
                }
                if (active_ch->track_b != NULL) {
                    CoreMath_Step_0139(active_ch, active_ch->mask);
                    if (pair->callback != NULL) {
                        pair->callback(host_ptr, 0);
                    }
                }
                if (prev_ch->track_b != NULL) {
                    CoreMath_Math_0144(prev_ch, target, inv_blend_t);
                }
                if (active_ch->track_c != NULL) {
                    CoreMath_Math_0029(target, active_ch->mask);
                    if (pair->callback != NULL) {
                        pair->callback(host_ptr, 1);
                    }
                }
                if (prev_ch->track_c != NULL) {
                    CoreMath_Math_0032(inv_blend_t, prev_ch, prev_ch->mask);
                }
            }
        } else {
            if (prev_ch->track_a != NULL) {
                CoreMath_Step_0170(CoreMath_PtrToAddr(prev_ch));
            }
            if (active_ch->track_a != NULL) {
                CoreMath_Step_0173(CoreMath_PtrToAddr(active_ch), blend_t);
            }
            if (prev_ch->track_b != NULL) {
                CoreMath_Step_0139(prev_ch, prev_ch->mask);
            }
            if (active_ch->track_b != NULL) {
                CoreMath_Math_0144(active_ch, target, blend_t);
            }
            if (prev_ch->track_c != NULL) {
                CoreMath_Math_0029(target, prev_ch->mask);
            }
            if (active_ch->track_c != NULL) {
                CoreMath_Math_0032(blend_t, active_ch, active_ch->mask);
            }
            if ((active_ch->flags & 0x10U) != 0) {
                if (active_ch->track_a != NULL) {
                    target->weight = -target->weight;
                }
                if (pair->callback != NULL) {
                    if (active_ch->track_b != NULL) {
                        pair->callback(host_ptr, 0);
                    }
                    if (active_ch->track_c != NULL) {
                        pair->callback(host_ptr, 1);
                    }
                }
            }
        }
        CoreMath_Step_0039(prev_ch);
    } else {
        CoreMath_Step_0090(active_ch);
        if (active_ch->track_a != NULL) {
            CoreMath_Step_0170(CoreMath_PtrToAddr(active_ch));
        }
        if (active_ch->track_b != NULL) {
            CoreMath_Step_0139(active_ch, active_ch->mask);
        }
        if (active_ch->track_c != NULL) {
            CoreMath_Math_0029(target, active_ch->mask);
        }
        if ((active_ch->flags & 0x10U) != 0) {
            if (active_ch->track_a != NULL) {
                target->weight = -target->weight;
            }
            if (pair->callback != NULL) {
                if (active_ch->track_b != NULL) {
                    pair->callback(host_ptr, 0);
                }
                if (active_ch->track_c != NULL) {
                    pair->callback(host_ptr, 1);
                }
            }
        }
    }

    pair->flags = (u8)((pair->flags & 3U) | (active_ch->flags & 0xFCU));
    return CoreMath_Step_0039(active_ch);
}

void CoreMath_Math_0093(void *pair_ptr, void *host_ptr) {
    CoreAnimPair *pair = pair_ptr;
    CoreAnimHost *host = host_ptr;
    CoreAnimTarget *target = host->target;
    u32 active_idx = pair->flags & 1U;
    CoreAnimChannel *active_ch = &pair->channels[active_idx];

    if ((pair->flags & 2U) != 0) {
        CoreAnimChannel *prev_ch = &pair->channels[active_idx ^ 1U];
        u8 step = pair->blend_step;
        u8 duration = pair->blend_duration;
        f32 blend_t;
        f64 blend_t_d;

        if (step < duration) {
            step++;
            pair->blend_step = step;
        }
        blend_t = (f32)((1.0 / (f64)duration) * (f64)step);
        blend_t_d = blend_t;
        if (blend_t_d >= 1.0) {
            pair->flags &= 0xFDU;
        }

        CoreMath_Step_0090(active_ch);
        CoreMath_Step_0090(prev_ch);

        if (((prev_ch->flags ^ active_ch->flags) & 0x10U) != 0) {
            if ((prev_ch->flags & 0x10U) != 0) {
                if (prev_ch->track_a != NULL &&
                    (prev_ch->mask == 0 || (target->active_mask & prev_ch->mask) != 0)) {
                    CoreMath_Step_0170(CoreMath_PtrToAddr(prev_ch));
                    target->weight = -target->weight;
                }
                if ((active_ch->track_a != NULL && active_ch->mask == 0) ||
                    (target->active_mask & active_ch->mask) != 0) {
                    CoreMath_Step_0173(CoreMath_PtrToAddr(active_ch), blend_t);
                }
                if (prev_ch->track_b != NULL) {
                    CoreMath_Step_0141(prev_ch, prev_ch->mask);
                    if (pair->callback != NULL) {
                        pair->callback(host_ptr, 0);
                    }
                }
                if (active_ch->track_b != NULL) {
                    CoreMath_Math_0148(active_ch, target, blend_t);
                }
                if (prev_ch->track_c != NULL) {
                    CoreMath_Math_0029(target, prev_ch->mask);
                    if (pair->callback != NULL) {
                        pair->callback(host_ptr, 1);
                    }
                }
                if (active_ch->track_c != NULL) {
                    CoreMath_Math_0032(blend_t, active_ch, active_ch->mask);
                }
            } else {
                f32 inv_blend_t = (f32)(1.0 - blend_t_d);

                if (active_ch->track_a != NULL &&
                    (active_ch->mask == 0 || (target->active_mask & active_ch->mask) != 0)) {
                    CoreMath_Step_0170(CoreMath_PtrToAddr(active_ch));
                    target->weight = -target->weight;
                }
                if ((prev_ch->track_a != NULL && prev_ch->mask == 0) ||
                    (target->active_mask & prev_ch->mask) != 0) {
                    CoreMath_Step_0173(CoreMath_PtrToAddr(prev_ch), inv_blend_t);
                }
                if (active_ch->track_b != NULL) {
                    CoreMath_Step_0141(active_ch, active_ch->mask);
                    if (pair->callback != NULL) {
                        pair->callback(host_ptr, 0);
                    }
                }
                if (prev_ch->track_b != NULL) {
                    CoreMath_Math_0148(prev_ch, target, inv_blend_t);
                }
                if (active_ch->track_c != NULL) {
                    CoreMath_Math_0029(target, active_ch->mask);
                    if (pair->callback != NULL) {
                        pair->callback(host_ptr, 1);
                    }
                }
                if (prev_ch->track_c != NULL) {
                    CoreMath_Math_0032(blend_t, prev_ch, prev_ch->mask);
                }
            }
        } else {
            if (prev_ch->track_a != NULL &&
                (prev_ch->mask == 0 || (target->active_mask & prev_ch->mask) != 0)) {
                CoreMath_Step_0170(CoreMath_PtrToAddr(prev_ch));
            }
            if ((active_ch->track_a != NULL && active_ch->mask == 0) ||
                (target->active_mask & active_ch->mask) != 0) {
                CoreMath_Step_0173(CoreMath_PtrToAddr(active_ch), blend_t);
            }
            if (prev_ch->track_b != NULL) {
                CoreMath_Step_0141(prev_ch, prev_ch->mask);
            }
            if (active_ch->track_b != NULL) {
                CoreMath_Math_0148(active_ch, target, blend_t);
            }
            if (prev_ch->track_c != NULL) {
                CoreMath_Math_0029(target, prev_ch->mask);
            }
            if (active_ch->track_c != NULL) {
                CoreMath_Math_0032(blend_t, active_ch, active_ch->mask);
            }
            if ((active_ch->flags & 0x10U) != 0) {
                if (active_ch->track_a != NULL &&
                    (active_ch->mask == 0 || (target->active_mask & active_ch->mask) != 0)) {
                    target->weight = -target->weight;
                }
                if (pair->callback != NULL) {
                    if (active_ch->track_b != NULL) {
                        pair->callback(host_ptr, 0);
                    }
                    if (active_ch->track_c != NULL) {
                        pair->callback(host_ptr, 1);
                    }
                }
            }
        }
        CoreMath_Step_0039(prev_ch);
    } else {
        CoreMath_Step_0090(active_ch);
        if (active_ch->track_a != NULL &&
            (active_ch->mask == 0 || (target->active_mask & active_ch->mask) != 0)) {
            CoreMath_Step_0170(CoreMath_PtrToAddr(active_ch));
        }
        if (active_ch->track_b != NULL) {
            CoreMath_Step_0141(active_ch, active_ch->mask);
        }
        if (active_ch->track_c != NULL) {
            CoreMath_Math_0029(target, active_ch->mask);
        }
        if ((active_ch->flags & 0x10U) != 0) {
            if (active_ch->track_a != NULL &&
                (active_ch->mask == 0 || (target->active_mask & active_ch->mask) != 0)) {
                target->weight = -target->weight;
            }
            if (pair->callback != NULL) {
                if (active_ch->track_b != NULL) {
                    pair->callback(host_ptr, 0);
                }
                if (active_ch->track_c != NULL) {
                    pair->callback(host_ptr, 1);
                }
            }
        }
    }

    CoreMath_Step_0039(active_ch);
    pair->flags = (u8)((pair->flags & 3U) | (active_ch->flags & 0xFCU));
}

void CoreMath_Math_0094(void *ctrl_ptr, void *host_ptr) {
    CoreAnimBlendCtrl *ctrl = ctrl_ptr;
    u16 flags = ctrl->flags;

    ctrl->result = 0;
    if ((flags & CVL_FLAG_HIGH_BIT16) == 0) {
        return;
    }

    if ((flags & 0x4000U) != 0) {
        f64 ratio;

        if (ctrl->timer < ctrl->duration) {
            ctrl->timer++;
        }
        ratio = (f32)ctrl->timer / (f32)ctrl->duration;
        if (ratio < 1.0) {
            CoreMath_Leaf_0117(host_ptr);
            CoreMath_Math_0093(&ctrl->pair, host_ptr);
            CoreMath_Leaf_0119(host_ptr, ctrl->pair.channels[0].mask);
        } else {
            CoreMath_Math_0093(&ctrl->pair, host_ptr);
        }
        if (ctrl->result == -1) {
            ctrl->flags &= 0xBFFFU;
        }
    } else {
        if (ctrl->timer != 0) {
            ctrl->timer--;
            if (ctrl->timer != 0) {
                CoreMath_Leaf_0117(host_ptr);
                CoreMath_Math_0093(&ctrl->pair, host_ptr);
                CoreMath_Leaf_0119(host_ptr, ctrl->pair.channels[0].mask);
            }
        }
        if (ctrl->timer == 0) {
            ctrl->flags = 0;
            ctrl->pair.channels[ctrl->pair.flags & 1U].anim_table = NULL;
        }
    }
}

void CoreMath_Step_0095(void *entry_ptr, void *target_ptr) {
    CoreMotionSlotEntry *entry = entry_ptr;

    CoreMath_Leaf_0100(target_ptr, entry->slots[gWorkMem_0414]);
    entry->flags |= 0x2000U;
}

void CoreMath_Leaf_0096(void) {
    CoreMotionSlotEntry *entry = CoreMath_AddrToPtr(gWorkMem_0003);
    void *raw_end = gWorkMem_0004;
    u32 *end_word = raw_end;
    CoreMotionSlotEntry *end = CoreMath_AddrToPtr(*end_word);

    if (gGameState.state_field_009C == 0 &&
        gGameState.state_field_0028 == 0 &&
        gGameState.state_field_0029 == 0) {
        gGameState.state_field_00A0++;
        if (gGameState.state_field_00A0 >= gGameState.state_field_0024) {
            gGameState.state_field_00A0 = 0;
        }
    }

    while (entry < end) {
        if ((entry->flags & 0x4000U) == 0) {
            entry->flags &= 0xDFFFU;
        }
        entry++;
    }
}

void CoreMath_Step_0097(void) {
    s16 prev_pause;

    CoreMath_Step_0091();
    prev_pause = gGameState.state_field_009C;
    gGameState.state_field_009C = gGameState.state_field_009E;
    if (prev_pause == 0) {
        CoreMotionSlotEntry *entry = CoreMath_AddrToPtr(gWorkMem_0003);
        void *raw_end = gWorkMem_0004;
        u32 *end_word = raw_end;
        CoreMotionSlotEntry *end = CoreMath_AddrToPtr(*end_word);

        while (entry < end) {
            if (entry->active > 0) {
                CoreMath_Step_0098(entry);
            }
            entry++;
        }
        Archive_Math_0121();
    }
}
