#include "port/boss_bar_fade.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CVL_RDRAM_START 0x80000000u
#define CVL_RDRAM_SIZE  0x00800000u

#define CVL_VFX_FLAG_ACTIVE       0x2000u
#define CVL_VFX_FLAG_INLINE       0x1000u
#define CVL_VFX_FLAG_TEAM_A       0x0200u
#define CVL_VFX_FLAG_SHAPE_ACTIVE 0x0060u
#define CVL_VFX_CAT_SUBTEAM_MASK  0x0600u

#define CVL_ADDR_EVENT_FREEZE_FLAGS 0x801CAB84u
#define CVL_ADDR_EVENT_NODE_PTR     0x801CAC24u

static bool is_valid_kseg0(uint32_t va, uint32_t size) {
    if (va < CVL_RDRAM_START) {
        return false;
    }
    uint32_t off = va - CVL_RDRAM_START;
    return off <= (CVL_RDRAM_SIZE - size);
}

static uint8_t rdram_read_u8(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_kseg0(va, 1u)) {
        return 0u;
    }
    return rdram[(va - CVL_RDRAM_START) ^ 3u];
}

static int8_t rdram_read_s8(const uint8_t *rdram, uint32_t va) {
    return (int8_t)rdram_read_u8(rdram, va);
}

static uint16_t rdram_read_u16(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_kseg0(va, 2u)) {
        return 0u;
    }
    uint16_t val = 0u;
    memcpy(&val, &rdram[(va - CVL_RDRAM_START) ^ 2u], sizeof(val));
    return val;
}

static int16_t rdram_read_s16(const uint8_t *rdram, uint32_t va) {
    return (int16_t)rdram_read_u16(rdram, va);
}

static uint32_t rdram_read_u32(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_kseg0(va, 4u)) {
        return 0u;
    }
    uint32_t val = 0u;
    memcpy(&val, &rdram[va - CVL_RDRAM_START], sizeof(val));
    return val;
}

static int32_t rdram_read_s32(const uint8_t *rdram, uint32_t va) {
    return (int32_t)rdram_read_u32(rdram, va);
}

static bool is_global_cutscene_invulnerable(const uint8_t *rdram) {
    if (!rdram) {
        return false;
    }
    uint32_t flags = rdram_read_u32(rdram, CVL_ADDR_EVENT_FREEZE_FLAGS);
    if ((flags & 0x80000000u) != 0u) {
        return true;
    }
    uint32_t ev_ptr = rdram_read_u32(rdram, CVL_ADDR_EVENT_NODE_PTR);
    if (is_valid_kseg0(ev_ptr, 4u) && rdram_read_s32(rdram, ev_ptr) < 0) {
        return true;
    }
    return false;
}

static uint32_t hp_ptr_to_atari_entry(uint32_t target_hp_ptr) {
    if (target_hp_ptr < CVL_ATARI_TABLE_START || target_hp_ptr >= CVL_ATARI_TABLE_END) {
        return 0u;
    }
    uint32_t rel = target_hp_ptr - CVL_ATARI_TABLE_START;
    if ((rel % CVL_ATARI_ENTRY_STRIDE) != 0x08u) {
        return 0u;
    }
    return target_hp_ptr - 0x08u;
}

static bool evaluate_live_ai_invuln(const CvlBossBarFadeState *st, const uint8_t *rdram) {
    if (!st || !rdram || st->ai_invuln_poll_mode == CVL_AI_INVULN_NONE) {
        return false;
    }
    switch (st->ai_invuln_poll_mode) {
    case CVL_AI_INVULN_U32_MASK_NONZERO:
        if (!is_valid_kseg0(st->ai_invuln_poll_va, 4u)) {
            return false;
        }
        return (rdram_read_u32(rdram, st->ai_invuln_poll_va) & st->ai_invuln_poll_mask) != 0u;
    case CVL_AI_INVULN_S16_NONZERO:
        if (!is_valid_kseg0(st->ai_invuln_poll_va, 2u)) {
            return false;
        }
        return rdram_read_s16(rdram, st->ai_invuln_poll_va) != 0;
    case CVL_AI_INVULN_S8_NONZERO:
        if (!is_valid_kseg0(st->ai_invuln_poll_va, 1u)) {
            return false;
        }
        return rdram_read_s8(rdram, st->ai_invuln_poll_va) != 0;
    case CVL_AI_INVULN_U16_LT_VAL:
        if (!is_valid_kseg0(st->ai_invuln_poll_va, 2u)) {
            return false;
        }
        return (uint32_t)rdram_read_u16(rdram, st->ai_invuln_poll_va) < st->ai_invuln_poll_mask;
    default:
        return false;
    }
}

void CvlBossBarFade_Reset(CvlBossBarFadeState *st) {
    if (!st) {
        return;
    }
    st->vis_alpha = 1.0f;
    st->invuln_hold_sec = 0.0f;
    st->last_target_hp_ptr = 0u;
    st->ai_invuln_atari_va = 0u;
    st->ai_invuln_active = false;
    st->ai_invuln_age_ticks = 0u;
    st->ai_invuln_poll_va = 0u;
    st->ai_invuln_poll_mask = 0u;
    st->ai_invuln_poll_mode = CVL_AI_INVULN_NONE;
    st->resolved_boss_obj_va = 0u;
    st->resolved_boss_atari_va = 0u;
    st->boss_oid = 0u;
    st->last_vulnerable = true;
    st->boss_name[0] = '\0';
}

void CvlBossBarFade_ReportAiInvuln(CvlBossBarFadeState *st, uint32_t atari_va, bool invincible) {
    if (!st || !is_valid_kseg0(atari_va, CVL_ATARI_ENTRY_STRIDE)) {
        return;
    }
    st->ai_invuln_atari_va = atari_va;
    st->ai_invuln_active = invincible;
    st->ai_invuln_age_ticks = 0u;
}

void CvlBossBarFade_ReportAiInvulnLive(CvlBossBarFadeState *st,
                                       uint32_t atari_va,
                                       uint32_t poll_va,
                                       uint32_t poll_mask,
                                       CvlAiInvulnMode mode,
                                       bool invincible) {
    if (!st) {
        return;
    }
    if (atari_va != 0u && !is_valid_kseg0(atari_va, CVL_ATARI_ENTRY_STRIDE)) {
        return;
    }
    if (atari_va != 0u) {
        st->ai_invuln_atari_va = atari_va;
    }
    st->ai_invuln_active = invincible;
    st->ai_invuln_age_ticks = 0u;
    if (poll_va != 0u && mode != CVL_AI_INVULN_NONE) {
        st->ai_invuln_poll_va = poll_va;
        st->ai_invuln_poll_mask = poll_mask;
        st->ai_invuln_poll_mode = mode;
    }
}

void CvlBossBarFade_SetBossTarget(CvlBossBarFadeState *st,
                                  uint32_t boss_obj_va,
                                  uint32_t boss_atari_va,
                                  uint16_t boss_oid,
                                  int16_t map_id) {
    if (!st) {
        return;
    }
    st->resolved_boss_obj_va = boss_obj_va;
    st->resolved_boss_atari_va = boss_atari_va;
    st->boss_oid = boss_oid;
    CvlBossBarFade_ResolveBossName(boss_oid, map_id, st->boss_name, sizeof(st->boss_name));
}

void CvlBossBarFade_TickAiInvulnAge(CvlBossBarFadeState *st) {
    if (!st) {
        return;
    }
    if (st->ai_invuln_age_ticks < 10u) {
        st->ai_invuln_age_ticks++;
    }
    if (st->ai_invuln_age_ticks >= 3u) {
        st->ai_invuln_active = false;
    }
}

bool CvlBossBarFade_IsColliderVulnerable(const uint8_t *rdram, uint32_t atari_va) {
    if (!rdram || !is_valid_kseg0(atari_va, CVL_ATARI_ENTRY_STRIDE)) {
        return false;
    }

    uint16_t flags = rdram_read_u16(rdram, atari_va + 0x00u);
    if ((flags & CVL_VFX_FLAG_ACTIVE) == 0u) {
        return false;
    }
    if ((flags & CVL_VFX_FLAG_TEAM_A) == 0u) {
        return false;
    }

    uint16_t cat_flags = rdram_read_u16(rdram, atari_va + 0x0Au);
    uint16_t subteam = cat_flags & CVL_VFX_CAT_SUBTEAM_MASK;
    if (subteam != 0x0200u && subteam != 0x0400u) {
        return false;
    }

    if ((flags & CVL_VFX_FLAG_INLINE) != 0u) {
        return (flags & CVL_VFX_FLAG_SHAPE_ACTIVE) != 0u;
    }

    uint32_t cur = rdram_read_u32(rdram, atari_va + 0x64u); /* def_list_0 */
    if (!is_valid_kseg0(cur, 0x38u)) {
        return false;
    }

    for (uint32_t iter = 0u; iter < 32u && is_valid_kseg0(cur, 0x38u) && cur != atari_va; iter++) {
        uint16_t sub_flags = rdram_read_u16(rdram, cur + 0x00u);
        if ((sub_flags & CVL_VFX_FLAG_TEAM_A) != 0u &&
            (sub_flags & CVL_VFX_FLAG_SHAPE_ACTIVE) != 0u) {
            return true;
        }
        cur = rdram_read_u32(rdram, cur + 0x34u); /* next_def_0 */
    }

    return false;
}

bool CvlBossBarFade_IsBossVulnerable(const CvlBossBarFadeState *st, const uint8_t *rdram, uint32_t target_hp_ptr) {
    if (!rdram || target_hp_ptr == 0u) {
        return true;
    }

    if (is_global_cutscene_invulnerable(rdram)) {
        return false;
    }

    uint32_t atari_va = hp_ptr_to_atari_entry(target_hp_ptr);
    if (atari_va == 0u && st && st->resolved_boss_atari_va != 0u) {
        /* Non-atari_work+0x08 boss: isolate strictly to the resolved boss collider
         * (never scan all 128 colliders in the room, which mistakes candles/minions
         * for a vulnerable boss). */
        atari_va = st->resolved_boss_atari_va;
    }

    if (atari_va != 0u) {
        if (!CvlBossBarFade_IsColliderVulnerable(rdram, atari_va)) {
            return false;
        }
        if (st && (st->ai_invuln_atari_va == 0u || st->ai_invuln_atari_va == atari_va)) {
            if (st->ai_invuln_poll_mode != CVL_AI_INVULN_NONE) {
                if (evaluate_live_ai_invuln(st, rdram)) {
                    return false;
                }
            } else if (st->ai_invuln_active && st->ai_invuln_age_ticks < 3u) {
                return false;
            }
        }
        if (st && st->resolved_boss_obj_va != 0u && is_valid_kseg0(st->resolved_boss_obj_va, 4u)) {
            uint16_t obj_flags = rdram_read_u16(rdram, st->resolved_boss_obj_va + 0x02u);
            if ((obj_flags & 0x1000u) == 0u) {
                return false;
            }
        }
        return true;
    }

    /* Final fallback for non-atari bosses whose collider couldn't be resolved yet:
     * honor live AI poll or boss object visibility flag only. */
    if (st) {
        if (st->ai_invuln_poll_mode != CVL_AI_INVULN_NONE && evaluate_live_ai_invuln(st, rdram)) {
            return false;
        }
        if (st->ai_invuln_active && st->ai_invuln_age_ticks < 3u) {
            return false;
        }
        if (st->resolved_boss_obj_va != 0u && is_valid_kseg0(st->resolved_boss_obj_va, 4u)) {
            uint16_t obj_flags = rdram_read_u16(rdram, st->resolved_boss_obj_va + 0x02u);
            if ((obj_flags & 0x1000u) == 0u) {
                return false;
            }
            return true;
        }
    }

    /* If we have neither a boss collider nor a resolved boss object, fall back to
     * checking whether ANY enemy/boss collider exists in the pool — if the arena is
     * completely empty (e.g. boss submerged/vanished), treat as invincible. */
    for (uint32_t i = 0u; i < CVL_ATARI_TABLE_COUNT; i++) {
        uint32_t entry_va = CVL_ATARI_TABLE_START + i * CVL_ATARI_ENTRY_STRIDE;
        if (CvlBossBarFade_IsColliderVulnerable(rdram, entry_va)) {
            return true;
        }
    }
    return false;
}

uint8_t CvlBossBarFade_Step(CvlBossBarFadeState *st, bool vulnerable, float dt_sec) {
    if (!st) {
        return 255u;
    }
    if (dt_sec < 0.0f) {
        dt_sec = 0.0f;
    } else if (dt_sec > 0.25f) {
        dt_sec = 0.25f;
    }

    st->last_vulnerable = vulnerable;

    if (vulnerable) {
        st->invuln_hold_sec = 0.0f;
        if (CVL_BOSS_BAR_FADE_IN_SEC > 0.0f) {
            st->vis_alpha += dt_sec / CVL_BOSS_BAR_FADE_IN_SEC;
        } else {
            st->vis_alpha = 1.0f;
        }
    } else {
        st->invuln_hold_sec += dt_sec;
        if (st->invuln_hold_sec >= CVL_BOSS_BAR_INVULN_DEBOUNCE_SEC) {
            if (CVL_BOSS_BAR_FADE_OUT_SEC > 0.0f) {
                st->vis_alpha -= dt_sec / CVL_BOSS_BAR_FADE_OUT_SEC;
            } else {
                st->vis_alpha = 0.0f;
            }
        }
    }

    if (st->vis_alpha < 0.0f) {
        st->vis_alpha = 0.0f;
    } else if (st->vis_alpha > 1.0f) {
        st->vis_alpha = 1.0f;
    }

    long rounded = lroundf(st->vis_alpha * 255.0f);
    if (rounded < 0L) {
        rounded = 0L;
    } else if (rounded > 255L) {
        rounded = 255L;
    }
    return (uint8_t)rounded;
}

bool CvlBossBarFade_IsBossOid(uint16_t oid) {
    switch (oid) {
    case 0x002Cu:
    case 0x00AEu:
    case 0x00AFu:
    case 0x00B2u:
    case 0x00B3u:
    case 0x00B6u:
    case 0x00B7u:
    case 0x00B9u:
    case 0x00BBu:
    case 0x00C0u:
    case 0x00C6u:
    case 0x00C7u:
    case 0x00C9u:
    case 0x00CAu:
    case 0x00CBu:
    case 0x00CCu:
    case 0x00CFu:
    case 0x00D2u:
    case 0x00D4u:
    case 0x00D5u:
    case 0x00D6u:
    case 0x00D7u:
    case 0x00D8u:
    case 0x00D9u:
    case 0x00DAu:
    case 0x00DBu:
    case 0x00DCu:
    case 0x00E9u:
    case 0x00EFu:
        return true;
    default:
        return false;
    }
}

void CvlBossBarFade_ResolveBossName(uint16_t boss_oid, int16_t map_id, char *out, size_t out_cap) {
    if (!out || out_cap == 0u) {
        return;
    }
    const char *name = NULL;

    switch (boss_oid) {
    case 0x002Cu: name = "Lizard Man"; break;
    case 0x00AEu: name = "Stone Golem"; break;
    case 0x00AFu: name = "Gilles de Rais"; break;
    case 0x00B2u: name = "Count Dracula"; break;
    case 0x00B3u: name = "Dracula Ultimate"; break;
    case 0x00B6u: name = "Actrise"; break;
    case 0x00B7u:
    case 0x00B9u: name = "Death"; break;
    case 0x00BBu: name = "Renon"; break;
    case 0x00C0u: name = "Master Oldrey"; break;
    case 0x00C6u:
    case 0x00C7u: name = "Behemoth"; break;
    case 0x00C9u: name = "Cerberus"; break;
    case 0x00CAu: name = "Spider Queen"; break;
    case 0x00CBu: name = "Giant Scorpion"; break;
    case 0x00CCu: name = "Skeleton King"; break;
    case 0x00CFu: name = "Twin Vampires"; break;
    case 0x00D2u: name = "Ortega"; break;
    case 0x00D4u: name = "Frankenstein's Monster"; break;
    case 0x00D5u: name = "Rosa"; break;
    case 0x00D6u:
    case 0x00D7u: name = "Werewolf"; break;
    case 0x00D8u: name = "Sea Serpent"; break;
    case 0x00D9u:
    case 0x00DAu: name = "Weretiger"; break;
    case 0x00DBu: name = "Bloody Skeleton"; break;
    case 0x00DCu: name = "Vampire"; break;
    case 0x00E9u: name = "Giant Skeleton"; break;
    case 0x00EFu: name = "White Dragon"; break;
    default:      break;
    }

    if (!name) {
        /* Fallback stage-context lookup when boss_oid wasn't matched directly */
        (void)map_id;
        name = "Lord of the Keep";
    }

    snprintf(out, out_cap, "%s", name);
}
