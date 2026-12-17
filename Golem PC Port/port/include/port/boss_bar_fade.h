#ifndef CVL_PORT_BOSS_BAR_FADE_H
#define CVL_PORT_BOSS_BAR_FADE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CVL_BOSS_BAR_INVULN_DEBOUNCE_SEC 0.18f
#define CVL_BOSS_BAR_FADE_OUT_SEC        0.35f
#define CVL_BOSS_BAR_FADE_IN_SEC         0.20f

#define CVL_ATARI_TABLE_START 0x800F42E8u
#define CVL_ATARI_TABLE_COUNT 128u
#define CVL_ATARI_ENTRY_STRIDE 0x9Cu
#define CVL_ATARI_TABLE_END   (CVL_ATARI_TABLE_START + (CVL_ATARI_TABLE_COUNT * CVL_ATARI_ENTRY_STRIDE))

typedef struct {
    float vis_alpha;
    float invuln_hold_sec;
    uint32_t last_target_hp_ptr;
    uint32_t ai_invuln_atari_va;
    bool ai_invuln_active;
    uint32_t ai_invuln_age_ticks;
} CvlBossBarFadeState;

void CvlBossBarFade_Reset(CvlBossBarFadeState *st);
void CvlBossBarFade_ReportAiInvuln(CvlBossBarFadeState *st, uint32_t atari_va, bool invincible);
void CvlBossBarFade_TickAiInvulnAge(CvlBossBarFadeState *st);
bool CvlBossBarFade_IsColliderVulnerable(const uint8_t *rdram, uint32_t atari_va);
bool CvlBossBarFade_IsBossVulnerable(const CvlBossBarFadeState *st, const uint8_t *rdram, uint32_t target_hp_ptr);
uint8_t CvlBossBarFade_Step(CvlBossBarFadeState *st, bool vulnerable, float dt_sec);

#ifdef __cplusplus
}
#endif

#endif /* CVL_PORT_BOSS_BAR_FADE_H */
