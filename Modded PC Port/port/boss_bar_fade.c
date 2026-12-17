#include "port/boss_bar_fade.h"

#include <math.h>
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

static uint16_t rdram_read_u16(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_kseg0(va, 2u)) {
        return 0u;
    }
    uint16_t val = 0u;
    memcpy(&val, &rdram[(va - CVL_RDRAM_START) ^ 2u], sizeof(val));
    return val;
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
}

void CvlBossBarFade_ReportAiInvuln(CvlBossBarFadeState *st, uint32_t atari_va, bool invincible) {
    if (!st || !is_valid_kseg0(atari_va, CVL_ATARI_ENTRY_STRIDE)) {
        return;
    }
    st->ai_invuln_atari_va = atari_va;
    st->ai_invuln_active = invincible;
    st->ai_invuln_age_ticks = 0u;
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
    if (atari_va != 0u) {
        if (!CvlBossBarFade_IsColliderVulnerable(rdram, atari_va)) {
            return false;
        }
        if (st && st->ai_invuln_active && st->ai_invuln_atari_va == atari_va && st->ai_invuln_age_ticks < 3u) {
            return false;
        }
        return true;
    }

    /* Non-atari_work+0x08 boss fallback: if no enemy/boss collider in the pool is currently hittable
       (e.g., Sea Serpent submerged or Dracula vanished), treat the boss as invincible. */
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
