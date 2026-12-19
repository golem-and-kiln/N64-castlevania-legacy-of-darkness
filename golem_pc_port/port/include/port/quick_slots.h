#ifndef CVL_PORT_QUICK_SLOTS_H
#define CVL_PORT_QUICK_SLOTS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CVL_QUICK_SLOT_COUNT 4
#define CVL_QUICK_SLOT_EMPTY (-1)

typedef struct CvlConsumableInfo {
    int item_id;
    const char *name;
    const char *short_name;
    uint16_t use_flags;
    int16_t use_value;
    bool is_time_card;
} CvlConsumableInfo;

typedef struct CvlQuickSlots {
    int item_id[CVL_QUICK_SLOT_COUNT];
} CvlQuickSlots;

void cvl_quick_slots_init(CvlQuickSlots *qs);
bool cvl_quick_slots_is_eligible(int item_id);
const CvlConsumableInfo *cvl_quick_slots_item_info(int item_id);
int  cvl_quick_slots_find(const CvlQuickSlots *qs, int item_id);
int  cvl_quick_slots_count(const CvlQuickSlots *qs);
void cvl_quick_slots_set(CvlQuickSlots *qs, int slot_idx, int item_id);
int  cvl_quick_slots_add(CvlQuickSlots *qs, int item_id);
bool cvl_quick_slots_remove(CvlQuickSlots *qs, int item_id);
bool cvl_quick_slots_reconcile(CvlQuickSlots *qs, bool (*is_owned)(int item_id, void *ud), void *ud);
int  cvl_quick_slots_on_pickup(CvlQuickSlots *qs, int item_id);
void cvl_quick_slots_serialize(const CvlQuickSlots *qs, char *out, size_t out_cap);
void cvl_quick_slots_parse(CvlQuickSlots *qs, const char *text);

#ifdef __cplusplus
}
#endif

#endif /* CVL_PORT_QUICK_SLOTS_H */
