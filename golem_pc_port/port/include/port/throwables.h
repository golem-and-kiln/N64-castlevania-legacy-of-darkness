#ifndef CVL_PORT_THROWABLES_H
#define CVL_PORT_THROWABLES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Castlevania: Legacy of Darkness subweapon IDs (gGameState.state_field_287E @ 0x801CAB3E) */
#define CVL_SUBWEAPON_NONE       0
#define CVL_SUBWEAPON_KNIFE      1
#define CVL_SUBWEAPON_HOLY_WATER 2
#define CVL_SUBWEAPON_CROSS      3
#define CVL_SUBWEAPON_AXE        4
#define CVL_SUBWEAPON_COUNT      4

#define CVL_MAX_PLAYER_HP        10000

typedef struct CvlThrowableInfo {
    int id;
    const char *name;
    const char *short_name;
    const char *desc;
    float cooldown_sec;
} CvlThrowableInfo;

typedef struct CvlThrowableState {
    uint8_t unlocked_mask;   /* Bit (1 << subweapon_id) for IDs 1..4 */
    float cooldown_rem;      /* Seconds remaining before next throw */
    float cooldown_total;    /* Total cooldown duration of the active/last throw */
    float burst_grace_rem;   /* Grace window allowing multi-shot burst follow-ups */
    float ready_flash;       /* Brief visual pulse when cooldown hits 0 */
    int last_subweapon_id;   /* Subweapon that initiated the active cooldown */
} CvlThrowableState;

const CvlThrowableInfo *cvl_throwable_info(int subweapon_id);
float cvl_throwable_cooldown_sec(int subweapon_id);
int cvl_gem_heal_amount(int item_id);

void cvl_throwables_init(CvlThrowableState *st);
bool cvl_throwables_unlock(CvlThrowableState *st, int subweapon_id);
bool cvl_throwables_is_unlocked(const CvlThrowableState *st, int subweapon_id);
int  cvl_throwables_unlocked_count(const CvlThrowableState *st);

/* Returns true if throw/burst is allowed; false if blocked by cooldown.
 * When is_burst == false and allowed, starts the cooldown for subweapon_id
 * and opens a short burst grace window for multi-shot follow-ups. */
bool cvl_throwables_try_throw(CvlThrowableState *st, int subweapon_id, bool is_burst);
void cvl_throwables_tick(CvlThrowableState *st, float dt, bool paused);
void cvl_throwables_reset_cooldown(CvlThrowableState *st);

/* Bottom-up refill progress in [0.0, 1.0]: 0.0 = just used/empty, 1.0 = ready. */
float cvl_throwables_fill_fraction(const CvlThrowableState *st);

void cvl_throwables_serialize(const CvlThrowableState *st, char *out, size_t out_cap);
void cvl_throwables_parse(CvlThrowableState *st, const char *text);

#ifdef __cplusplus
}
#endif

#endif /* CVL_PORT_THROWABLES_H */
