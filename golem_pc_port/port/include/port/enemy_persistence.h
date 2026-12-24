#ifndef CVL_PORT_ENEMY_PERSISTENCE_H
#define CVL_PORT_ENEMY_PERSISTENCE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CVL_ENEMY_PERSISTENCE_MAX_ENTRIES 256u

typedef struct CvlEnemyPersistenceState {
    int16_t stage_id;
    bool initialized;
    bool death_reload_armed;
    uint32_t killed_vas[CVL_ENEMY_PERSISTENCE_MAX_ENTRIES];
    size_t killed_count;
} CvlEnemyPersistenceState;

void CvlEnemyPersistence_Init(CvlEnemyPersistenceState *st);
void CvlEnemyPersistence_Clear(CvlEnemyPersistenceState *st);
bool CvlEnemyPersistence_IsTrackableEnemyKind(int16_t kind_id);
void CvlEnemyPersistence_RecordKill(CvlEnemyPersistenceState *st, int16_t stage_id, uint32_t entry_va);
bool CvlEnemyPersistence_IsKilled(const CvlEnemyPersistenceState *st, int16_t stage_id, uint32_t entry_va);
void CvlEnemyPersistence_MarkPlayerDeath(CvlEnemyPersistenceState *st);
bool CvlEnemyPersistence_OnStageReset(CvlEnemyPersistenceState *st, int16_t stage_id);

#ifdef __cplusplus
}
#endif

#endif /* CVL_PORT_ENEMY_PERSISTENCE_H */
