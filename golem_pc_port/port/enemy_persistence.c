#include "port/enemy_persistence.h"
#include "port/boss_bar_fade.h"

#include <string.h>

void CvlEnemyPersistence_Init(CvlEnemyPersistenceState *st) {
    if (!st) return;
    memset(st, 0, sizeof(*st));
}

void CvlEnemyPersistence_Clear(CvlEnemyPersistenceState *st) {
    if (!st) return;
    memset(st, 0, sizeof(*st));
}

bool CvlEnemyPersistence_IsTrackableEnemyKind(int16_t kind_id) {
    const uint16_t masked = (uint16_t)(kind_id & 0x07FF);
    /* Regular enemy parent category (gWorkMem_0455 in stage_generator_alpha.c).
     * Excludes pickups (0x112..0x126), doors/mechanisms/switches, and bosses. */
    if (masked < 0x00A9u || masked >= 0x00FDu) {
        return false;
    }
    if (CvlBossBarFade_IsBossOid(masked)) {
        return false;
    }
    return true;
}

void CvlEnemyPersistence_RecordKill(CvlEnemyPersistenceState *st, int16_t stage_id, uint32_t entry_va) {
    if (!st || entry_va == 0u) return;

    if (!st->initialized || st->stage_id != stage_id) {
        st->stage_id = stage_id;
        st->initialized = true;
        st->death_reload_armed = false;
        st->killed_count = 0u;
    }

    for (size_t i = 0u; i < st->killed_count; ++i) {
        if (st->killed_vas[i] == entry_va) {
            return;
        }
    }
    if (st->killed_count < CVL_ENEMY_PERSISTENCE_MAX_ENTRIES) {
        st->killed_vas[st->killed_count++] = entry_va;
    }
}

bool CvlEnemyPersistence_IsKilled(const CvlEnemyPersistenceState *st, int16_t stage_id, uint32_t entry_va) {
    if (!st || !st->initialized || st->stage_id != stage_id || entry_va == 0u) {
        return false;
    }
    for (size_t i = 0u; i < st->killed_count; ++i) {
        if (st->killed_vas[i] == entry_va) {
            return true;
        }
    }
    return false;
}

void CvlEnemyPersistence_MarkPlayerDeath(CvlEnemyPersistenceState *st) {
    if (!st) return;
    if (st->initialized && st->killed_count > 0u) {
        st->death_reload_armed = true;
    }
}

bool CvlEnemyPersistence_OnStageReset(CvlEnemyPersistenceState *st, int16_t stage_id) {
    if (!st) return false;
    if (st->initialized && st->stage_id == stage_id && st->death_reload_armed) {
        st->death_reload_armed = false;
        return true;
    }
    st->stage_id = stage_id;
    st->initialized = true;
    st->death_reload_armed = false;
    st->killed_count = 0u;
    return false;
}
