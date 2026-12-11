#ifndef CVL_PORT_RT64_CONTEXT_HPP
#define CVL_PORT_RT64_CONTEXT_HPP

#include "port/settings.h"
#include <ultramodern/renderer_context.hpp>

#include <cstdint>
#include <vector>

void CvlRenderer_SetVideoSettings(const CvlVideoSettings *vs);
void CvlRenderer_SetDataDir(const char *dir);
const char *CvlRenderer_GetChosenApiName(void);
uint64_t CvlRenderer_GetDlCount(void);
uint64_t CvlRenderer_GetFrameCount(void);
uint32_t CvlRenderer_GetScreenUpdates(void);
uint32_t CvlRenderer_GetScreenFb(void);
bool CvlRenderer_CaptureScreenshot(std::vector<uint8_t> &out_rgba, int &out_w, int &out_h, int &out_pitch);
ultramodern::renderer::callbacks_t cvl_get_renderer_callbacks(void);

#ifdef __cplusplus
extern "C" {
#endif
float cvl_get_widescreen_x_scale(void);
#ifdef __cplusplus
}
#endif

#endif /* CVL_PORT_RT64_CONTEXT_HPP */
