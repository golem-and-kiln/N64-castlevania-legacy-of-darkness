#include "port/throwables.h"

#include <stdio.h>
#include <string.h>

static const CvlThrowableInfo kThrowables[CVL_SUBWEAPON_COUNT] = {
    { CVL_SUBWEAPON_KNIFE,      "Knife",      "Knife",  "Fast straight throw",          2.0f },
    { CVL_SUBWEAPON_HOLY_WATER, "Holy Water", "Water",  "Shatters into burning flame",  8.0f },
    { CVL_SUBWEAPON_CROSS,      "Cross",      "Cross",  "Spinning returning boomerang", 10.0f },
    { CVL_SUBWEAPON_AXE,        "Axe",        "Axe",    "Heavy arcing anti-air throw",  4.0f },
};

static const float kBurstGraceWindowSec = 1.65f;
static const float kReadyFlashSec       = 0.35f;

const CvlThrowableInfo *cvl_throwable_info(int subweapon_id) {
    for (int i = 0; i < CVL_SUBWEAPON_COUNT; ++i) {
        if (kThrowables[i].id == subweapon_id) {
            return &kThrowables[i];
        }
    }
    return NULL;
}

float cvl_throwable_cooldown_sec(int subweapon_id) {
    const CvlThrowableInfo *info = cvl_throwable_info(subweapon_id);
    return info ? info->cooldown_sec : 0.0f;
}

int cvl_gem_heal_amount(int item_id) {
    switch (item_id) {
    case 0x02: return 2500;   /* Small Red Jewel: 1/4 max HP */
    case 0x03: return 10000;  /* Large Red Jewel: complete heal */
    case 0x04: return 5000;   /* Special Jewel 1: 1/2 max HP */
    case 0x05: return 7500;   /* Special Jewel 2: 3/4 max HP */
    case 0x06: return 10000;  /* Special Jewel 3: complete heal */
    default:   return 0;
    }
}

void cvl_throwables_init(CvlThrowableState *st) {
    if (!st) return;
    memset(st, 0, sizeof(*st));
}

bool cvl_throwables_unlock(CvlThrowableState *st, int subweapon_id) {
    if (!st || subweapon_id < 1 || subweapon_id > CVL_SUBWEAPON_COUNT) {
        return false;
    }
    const uint8_t bit = (uint8_t)(1u << (unsigned)subweapon_id);
    const bool is_new = (st->unlocked_mask & bit) == 0u;
    st->unlocked_mask = (uint8_t)(st->unlocked_mask | bit);
    return is_new;
}

bool cvl_throwables_is_unlocked(const CvlThrowableState *st, int subweapon_id) {
    if (!st || subweapon_id < 1 || subweapon_id > CVL_SUBWEAPON_COUNT) {
        return false;
    }
    const uint8_t bit = (uint8_t)(1u << (unsigned)subweapon_id);
    return (st->unlocked_mask & bit) != 0u;
}

int cvl_throwables_unlocked_count(const CvlThrowableState *st) {
    if (!st) return 0;
    int count = 0;
    for (int id = 1; id <= CVL_SUBWEAPON_COUNT; ++id) {
        if (cvl_throwables_is_unlocked(st, id)) {
            count++;
        }
    }
    return count;
}

bool cvl_throwables_try_throw(CvlThrowableState *st, int subweapon_id, bool is_burst) {
    if (!st || subweapon_id < 1 || subweapon_id > CVL_SUBWEAPON_COUNT) {
        return false;
    }
    if (is_burst) {
        /* Multi-shot follow-ups spawned by char_*_beta stay free during the active throw's grace window */
        if (st->last_subweapon_id == subweapon_id && st->burst_grace_rem > 0.0f) {
            return true;
        }
        return (st->cooldown_rem <= 0.0f);
    }
    if (st->cooldown_rem > 0.0f) {
        return false;
    }
    const float cd = cvl_throwable_cooldown_sec(subweapon_id);
    st->cooldown_total = cd;
    st->cooldown_rem = cd;
    st->burst_grace_rem = kBurstGraceWindowSec;
    st->ready_flash = 0.0f;
    st->last_subweapon_id = subweapon_id;
    return true;
}

void cvl_throwables_tick(CvlThrowableState *st, float dt, bool paused) {
    if (!st || dt <= 0.0f) return;
    if (st->ready_flash > 0.0f) {
        st->ready_flash -= dt;
        if (st->ready_flash < 0.0f) {
            st->ready_flash = 0.0f;
        }
    }
    if (paused) return;

    if (st->burst_grace_rem > 0.0f) {
        st->burst_grace_rem -= dt;
        if (st->burst_grace_rem < 0.0f) {
            st->burst_grace_rem = 0.0f;
        }
    }
    if (st->cooldown_rem > 0.0f) {
        st->cooldown_rem -= dt;
        if (st->cooldown_rem <= 0.0f) {
            st->cooldown_rem = 0.0f;
            st->ready_flash = kReadyFlashSec;
        }
    }
}

void cvl_throwables_reset_cooldown(CvlThrowableState *st) {
    if (!st) return;
    st->cooldown_rem = 0.0f;
    st->cooldown_total = 0.0f;
    st->burst_grace_rem = 0.0f;
    st->ready_flash = 0.0f;
    st->last_subweapon_id = CVL_SUBWEAPON_NONE;
}

float cvl_throwables_fill_fraction(const CvlThrowableState *st) {
    if (!st || st->cooldown_rem <= 0.0f || st->cooldown_total <= 0.0001f) {
        return 1.0f;
    }
    float f = 1.0f - (st->cooldown_rem / st->cooldown_total);
    if (f < 0.0f) f = 0.0f;
    if (f > 1.0f) f = 1.0f;
    return f;
}

void cvl_throwables_serialize(const CvlThrowableState *st, char *out, size_t out_cap) {
    if (!out || out_cap == 0) return;
    const unsigned mask = st ? (unsigned)(st->unlocked_mask & 0x1Eu) : 0u;
    snprintf(out, out_cap, "unlocked_subweapons=%u\n", mask);
}

void cvl_throwables_parse(CvlThrowableState *st, const char *text) {
    if (!st || !text) return;
    const char *p = strstr(text, "unlocked_subweapons=");
    if (!p) return;
    unsigned mask = 0u;
    if (sscanf(p, "unlocked_subweapons=%u", &mask) == 1) {
        st->unlocked_mask = (uint8_t)(mask & 0x1Eu);
    }
}
