#ifndef CVL_PORT_CVL_QUICK_SLOTS_H
#define CVL_PORT_CVL_QUICK_SLOTS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void CvlQuickSlots_Init(void);
void CvlQuickSlots_ResetForNewGame(void);
void CvlQuickSlots_SaveSidecar(const char *tag);
void CvlQuickSlots_LoadSidecar(const char *tag, const uint8_t *rdram);
bool CvlQuickSlots_IsPickerOpen(void);
bool CvlQuickSlots_IsEquipMenuOpen(void);
bool CvlQuickSlots_ShouldSuppressGameplayDpad(void);
void CvlQuickSlots_OpenPickerForItem(int item_id);
void CvlQuickSlots_OpenEquipMenu(void);
void CvlQuickSlots_ResetCooldown(void);

#ifdef __cplusplus
}
#endif

#endif /* CVL_PORT_CVL_QUICK_SLOTS_H */
