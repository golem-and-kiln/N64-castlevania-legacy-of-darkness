#include "port/quick_slots.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Bit-exact Castlevania: Legacy of Darkness usable consumable table from NI[327] 0x0F004CB4 */
static const CvlConsumableInfo kConsumables[] = {
    { 0x07, "Roast Chicken", "Chicken",   0x0010u, 5000,  false },
    { 0x08, "Roast Beef",    "Beef",      0x0010u, 8000,  false },
    { 0x09, "Healing Kit",   "Heal Kit",  0x001Cu, 10000, false },
    { 0x0A, "Purifying",     "Purifying", 0x0014u, 0,     false },
    { 0x0B, "Cure Ampoule",  "Ampoule",   0x0018u, 0,     false },
    { 0x14, "Sun Card",      "Sun Card",  0x0001u, 6,     true  },
    { 0x15, "Moon Card",     "Moon Card", 0x0001u, 18,    true  },
};

#define NUM_CONSUMABLES (sizeof(kConsumables) / sizeof(kConsumables[0]))

void cvl_quick_slots_init(CvlQuickSlots *qs) {
    if (!qs) {
        return;
    }
    for (int i = 0; i < CVL_QUICK_SLOT_COUNT; ++i) {
        qs->item_id[i] = CVL_QUICK_SLOT_EMPTY;
    }
}

const CvlConsumableInfo *cvl_quick_slots_item_info(int item_id) {
    for (size_t i = 0; i < NUM_CONSUMABLES; ++i) {
        if (kConsumables[i].item_id == item_id) {
            return &kConsumables[i];
        }
    }
    return NULL;
}

bool cvl_quick_slots_is_eligible(int item_id) {
    return cvl_quick_slots_item_info(item_id) != NULL;
}

int cvl_quick_slots_find(const CvlQuickSlots *qs, int item_id) {
    if (!qs || item_id == CVL_QUICK_SLOT_EMPTY) {
        return -1;
    }
    for (int i = 0; i < CVL_QUICK_SLOT_COUNT; ++i) {
        if (qs->item_id[i] == item_id) {
            return i;
        }
    }
    return -1;
}

int cvl_quick_slots_count(const CvlQuickSlots *qs) {
    if (!qs) {
        return 0;
    }
    int n = 0;
    for (int i = 0; i < CVL_QUICK_SLOT_COUNT; ++i) {
        if (qs->item_id[i] != CVL_QUICK_SLOT_EMPTY) {
            n++;
        }
    }
    return n;
}

void cvl_quick_slots_set(CvlQuickSlots *qs, int slot_idx, int item_id) {
    if (!qs || slot_idx < 0 || slot_idx >= CVL_QUICK_SLOT_COUNT) {
        return;
    }
    if (item_id == CVL_QUICK_SLOT_EMPTY || !cvl_quick_slots_is_eligible(item_id)) {
        qs->item_id[slot_idx] = CVL_QUICK_SLOT_EMPTY;
        return;
    }
    /* Deduplicate: if this item is already pinned elsewhere, clear its prior slot */
    for (int i = 0; i < CVL_QUICK_SLOT_COUNT; ++i) {
        if (i != slot_idx && qs->item_id[i] == item_id) {
            qs->item_id[i] = CVL_QUICK_SLOT_EMPTY;
        }
    }
    qs->item_id[slot_idx] = item_id;
}

int cvl_quick_slots_add(CvlQuickSlots *qs, int item_id) {
    if (!qs || !cvl_quick_slots_is_eligible(item_id)) {
        return -1;
    }
    int existing = cvl_quick_slots_find(qs, item_id);
    if (existing >= 0) {
        return existing;
    }
    for (int i = 0; i < CVL_QUICK_SLOT_COUNT; ++i) {
        if (qs->item_id[i] == CVL_QUICK_SLOT_EMPTY) {
            qs->item_id[i] = item_id;
            return i;
        }
    }
    return -1;
}

bool cvl_quick_slots_remove(CvlQuickSlots *qs, int item_id) {
    if (!qs || item_id == CVL_QUICK_SLOT_EMPTY) {
        return false;
    }
    bool removed = false;
    for (int i = 0; i < CVL_QUICK_SLOT_COUNT; ++i) {
        if (qs->item_id[i] == item_id) {
            qs->item_id[i] = CVL_QUICK_SLOT_EMPTY;
            removed = true;
        }
    }
    return removed;
}

bool cvl_quick_slots_reconcile(CvlQuickSlots *qs, bool (*is_owned)(int item_id, void *ud), void *ud) {
    if (!qs) {
        return false;
    }
    bool changed = false;
    for (int i = 0; i < CVL_QUICK_SLOT_COUNT; ++i) {
        int id = qs->item_id[i];
        if (id == CVL_QUICK_SLOT_EMPTY) {
            continue;
        }
        bool keep = cvl_quick_slots_is_eligible(id);
        if (keep && is_owned) {
            keep = is_owned(id, ud);
        }
        if (!keep) {
            qs->item_id[i] = CVL_QUICK_SLOT_EMPTY;
            changed = true;
        }
    }
    return changed;
}

int cvl_quick_slots_on_pickup(CvlQuickSlots *qs, int item_id) {
    if (!qs || !cvl_quick_slots_is_eligible(item_id)) {
        return -1;
    }
    if (cvl_quick_slots_find(qs, item_id) >= 0) {
        return -1; /* Already assigned; don't steal or double-flash */
    }
    return cvl_quick_slots_add(qs, item_id);
}

void cvl_quick_slots_serialize(const CvlQuickSlots *qs, char *out, size_t out_cap) {
    if (!out || out_cap == 0) {
        return;
    }
    if (!qs) {
        snprintf(out, out_cap, "quick_slots=-1,-1,-1,-1\n");
        return;
    }
    snprintf(out, out_cap, "quick_slots=%d,%d,%d,%d\n",
             qs->item_id[0], qs->item_id[1], qs->item_id[2], qs->item_id[3]);
}

void cvl_quick_slots_parse(CvlQuickSlots *qs, const char *text) {
    if (!qs) {
        return;
    }
    cvl_quick_slots_init(qs);
    if (!text) {
        return;
    }
    const char *p = strstr(text, "quick_slots=");
    if (!p) {
        return;
    }
    p += strlen("quick_slots=");
    for (int i = 0; i < CVL_QUICK_SLOT_COUNT; ++i) {
        while (*p == ' ' || *p == '\t') {
            p++;
        }
        char *endp = NULL;
        long val = strtol(p, &endp, 10);
        if (endp == p) {
            break;
        }
        if (val >= 0 && val <= 0x7F && cvl_quick_slots_is_eligible((int)val)) {
            /* Deduplicate if corrupted file lists the same item twice */
            if (cvl_quick_slots_find(qs, (int)val) < 0) {
                qs->item_id[i] = (int)val;
            }
        }
        p = endp;
        while (*p == ' ' || *p == '\t') {
            p++;
        }
        if (*p == ',') {
            p++;
        } else {
            break;
        }
    }
}
