#ifndef CVL_PORT_BOSS_BAR_FADE_H
#define CVL_PORT_BOSS_BAR_FADE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CVL_BOSS_BAR_INVULN_DEBOUNCE_SEC 0.16f
#define CVL_BOSS_BAR_FADE_OUT_SEC        0.22f
#define CVL_BOSS_BAR_FADE_IN_SEC         0.16f

#define CVL_ATARI_TABLE_START  0x800F42E8u
#define CVL_ATARI_TABLE_COUNT  128u
#define CVL_ATARI_ENTRY_STRIDE 0x9Cu
#define CVL_ATARI_TABLE_END    (CVL_ATARI_TABLE_START + (CVL_ATARI_TABLE_COUNT * CVL_ATARI_ENTRY_STRIDE))

typedef enum CvlAiInvulnMode {
    CVL_AI_INVULN_NONE             = 0,
    CVL_AI_INVULN_U32_MASK_NONZERO = 1, /* (*(u32*)poll_va & poll_mask) != 0 */
    CVL_AI_INVULN_S16_NONZERO      = 2, /* (*(s16*)poll_va) != 0 */
    CVL_AI_INVULN_S8_NONZERO       = 3, /* (*(s8*)poll_va) != 0 */
    CVL_AI_INVULN_U16_LT_VAL       = 4, /* (*(u16*)poll_va) < poll_mask */
} CvlAiInvulnMode;

typedef struct {
    float vis_alpha;
    float invuln_hold_sec;
    uint32_t last_target_hp_ptr;
    uint32_t ai_invuln_atari_va;
    bool ai_invuln_active;
    uint32_t ai_invuln_age_ticks;

    /* Live RDRAM polling for AI-gated invulnerability (never falsely expires when
     * the boss enters an invincible state that skips calling its hit-check func) */
    uint32_t ai_invuln_poll_va;
    uint32_t ai_invuln_poll_mask;
    CvlAiInvulnMode ai_invuln_poll_mode;

    /* Resolved boss actor identity (used for non-atari+0x08 bosses & lock-on coordination) */
    uint32_t resolved_boss_obj_va;
    uint32_t resolved_boss_atari_va;
    uint16_t boss_oid;
    bool last_vulnerable;
    char boss_name[64];
} CvlBossBarFadeState;

void CvlBossBarFade_Reset(CvlBossBarFadeState *st);
void CvlBossBarFade_ReportAiInvuln(CvlBossBarFadeState *st, uint32_t atari_va, bool invincible);
void CvlBossBarFade_ReportAiInvulnLive(CvlBossBarFadeState *st,
                                       uint32_t atari_va,
                                       uint32_t poll_va,
                                       uint32_t poll_mask,
                                       CvlAiInvulnMode mode,
                                       bool invincible);
void CvlBossBarFade_SetBossTarget(CvlBossBarFadeState *st,
                                  uint32_t boss_obj_va,
                                  uint32_t boss_atari_va,
                                  uint16_t boss_oid,
                                  int16_t map_id);
void CvlBossBarFade_TickAiInvulnAge(CvlBossBarFadeState *st);
bool CvlBossBarFade_IsColliderVulnerable(const uint8_t *rdram, uint32_t atari_va);
bool CvlBossBarFade_IsBossVulnerable(const CvlBossBarFadeState *st, const uint8_t *rdram, uint32_t target_hp_ptr);
uint8_t CvlBossBarFade_Step(CvlBossBarFadeState *st, bool vulnerable, float dt_sec);

bool CvlBossBarFade_IsBossOid(uint16_t oid);
void CvlBossBarFade_ResolveBossName(uint16_t boss_oid, int16_t map_id, char *out, size_t out_cap);

#ifdef __cplusplus
}
#endif

#endif /* CVL_PORT_BOSS_BAR_FADE_H */
