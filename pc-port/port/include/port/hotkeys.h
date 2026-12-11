#ifndef CVL_PORT_HOTKEYS_H
#define CVL_PORT_HOTKEYS_H

#include <stdbool.h>

void CvlHotkeys_Process(bool overlay_open,
                        bool *out_toggle_overlay,
                        bool *out_toggle_fast_forward,
                        bool *out_toggle_fullscreen,
                        bool *out_open_bug_report);

#endif /* CVL_PORT_HOTKEYS_H */
