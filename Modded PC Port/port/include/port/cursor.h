#ifndef CVL_PORT_CURSOR_H
#define CVL_PORT_CURSOR_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void CvlCursor_Init(int desktop_h);
void CvlCursor_NoteActivity(void);
void CvlCursor_HideImmediate(void);
void CvlCursor_Reapply(void);
void CvlCursor_Update(void *sdl_window, bool want_relative, bool wake_cursor_on_release);
void CvlCursor_Shutdown(void);

#ifdef __cplusplus
}
#endif

#endif /* CVL_PORT_CURSOR_H */
