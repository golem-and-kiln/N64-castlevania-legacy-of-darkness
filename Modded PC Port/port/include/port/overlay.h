#ifndef CVL_PORT_OVERLAY_H
#define CVL_PORT_OVERLAY_H

#include "port/settings.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SDL_Window SDL_Window;
typedef union SDL_Event SDL_Event;

typedef struct {
    CvlN64Pad pad0;
    const char *rom_id;
    const char *rom_title;
    const char *graphics_api;
    uint64_t dl_count;
    uint64_t frame_count;
    uint32_t sample_rate;
    uint64_t audio_calls;
    bool fast_forward;
} CvlOverlayStats;

bool CvlOverlay_Init(void);
void CvlOverlay_SetMainWindow(void *sdl_window);
void CvlOverlay_Shutdown(void);
void CvlOverlay_SetOpen(bool open);
bool CvlOverlay_IsOpen(void);
void CvlOverlay_OpenBugReportModal(void);
void CvlOverlay_SetBugReportThumbRgba(const uint8_t *rgba, int w, int h, int pitch);
bool CvlOverlay_IsBugReportOpen(void);
bool CvlOverlay_IsOverlayWindowId(unsigned window_id);
bool CvlOverlay_ProcessSdlEvent(const SDL_Event *ev);
unsigned CvlOverlay_Render(CvlPortSettings *settings,
                           const CvlOverlayStats *stats,
                           const char *settings_path,
                           const char *reports_dir,
                           char *status_msg,
                           size_t status_cap);

/* F12 Bug-Report staging + ZIP packager (implemented in port/overlay/bug_report.c) */
void CvlBugReport_Init(const char *reports_dir, const char *settings_path);
bool CvlBugReport_Begin(const uint8_t *rgba,
                        int shot_w,
                        int shot_h,
                        int shot_pitch,
                        const CvlPortSettings *settings,
                        const CvlOverlayStats *stats);
bool CvlBugReport_Save(const char *note,
                       bool include_shot,
                       bool include_audio,
                       char *out_zip_path,
                       size_t out_zip_cap);
void CvlBugReport_Cancel(void);
bool CvlBugReport_IsActive(void);
const char *CvlBugReport_ActiveId(void);
bool CvlBugReport_HasShot(void);
bool CvlBugReport_HasAudio(void);
uint64_t CvlBugReport_ShotBytes(void);
uint64_t CvlBugReport_AudioBytes(void);
uint64_t CvlBugReport_BaseBytes(void);

#ifdef __cplusplus
}
#endif

#endif /* CVL_PORT_OVERLAY_H */
