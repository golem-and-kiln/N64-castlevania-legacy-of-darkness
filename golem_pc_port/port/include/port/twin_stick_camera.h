#ifndef CVL_PORT_TWIN_STICK_CAMERA_H
#define CVL_PORT_TWIN_STICK_CAMERA_H

#include "port/controls.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void CvlTwinStickCamera_SetConfig(const CvlControlConfig *cfg);
void CvlTwinStickCamera_SetRuntimeState(bool overlay_open, bool relative_mouse_active);
void CvlTwinStickCamera_SetFirstPerson(bool enabled);
bool CvlTwinStickCamera_IsFirstPersonEnabled(void);
bool CvlTwinStickCamera_IsFirstPersonActive(void);
float CvlTwinStickCamera_GetCurrentPitchRad(void);
bool CvlTwinStickCamera_IsFirstPersonLook(const uint8_t *rdram);
bool CvlTwinStickCamera_IsOverlayOpen(void);
bool CvlTwinStickCamera_GetDodgeVisual(int *out_dir, float *out_phase);
bool CvlTwinStickCamera_IsSlideInvincible(void);
bool CvlTwinStickCamera_TryHazardRescueFromHitbox(uint8_t *rdram, void *ctx_ptr, uint32_t player_obj);
float CvlTwinStickCamera_GetHazardFadeAlpha(void);
bool CvlTwinStickCamera_IsHazardRescueActive(void);
void CvlTwinStickCamera_AbortHazardRescue(void);
void CvlTwinStickCamera_ClearEnemyPersistence(void);
bool CvlTwinStickCamera_GetThrowCardOrthoPos(float *out_x, float *out_y);
bool CvlTwinStickCamera_GetHpBarAnchor(float *out_left_x, float *out_y);

#ifdef __cplusplus
}
#endif

#endif /* CVL_PORT_TWIN_STICK_CAMERA_H */
