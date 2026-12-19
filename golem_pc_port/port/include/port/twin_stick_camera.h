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
bool CvlTwinStickCamera_IsFirstPersonLook(const uint8_t *rdram);
bool CvlTwinStickCamera_IsOverlayOpen(void);
bool CvlTwinStickCamera_GetDodgeVisual(int *out_dir, float *out_phase);
bool CvlTwinStickCamera_IsSlideInvincible(void);
bool CvlTwinStickCamera_TryHazardRescueFromHitbox(uint8_t *rdram, void *ctx_ptr, uint32_t player_obj);

#ifdef __cplusplus
}
#endif

#endif /* CVL_PORT_TWIN_STICK_CAMERA_H */
