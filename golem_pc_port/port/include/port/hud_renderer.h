#ifndef CVL_PORT_HUD_RENDERER_H
#define CVL_PORT_HUD_RENDERER_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CvlHudRect {
    float x0;
    float y0;
    float x1;
    float y1;
} CvlHudRect;

typedef struct CvlHudBossSnapshot {
    bool active;          /* True while boss bar is logically active (cur_hp > 0) */
    bool vulnerable;      /* True when boss can be damaged */
    int32_t cur_hp;
    int32_t max_hp;
    float trail_hp;       /* Engine delayed trail HP (in HP units) */
    float vis_alpha;      /* 0.0 (hidden / invincible) .. 1.0 (visible) */
    uint16_t boss_oid;
    char name[64];
} CvlHudBossSnapshot;

typedef struct CvlHudQuickSlotEntry {
    int32_t item_id;      /* -1 if empty */
    int32_t count;        /* owned count in inventory */
    float use_flash;      /* seconds remaining (0..0.22) */
    float pickup_flash;   /* seconds remaining (0..0.45) */
    float reject_flash;   /* seconds remaining (0..0.20) when full HP / cannot use */
    char short_name[24];
} CvlHudQuickSlotEntry;

typedef struct CvlHudQuickBarSnapshot {
    bool visible;         /* True when gameplay HUD bar should be shown */
    float master_alpha;   /* 0.0 .. 1.0 synced to gameplay / pause state */
    bool use_gamepad_ui;  /* True -> show D-Pad glyphs; false -> show 1..4 */
    CvlHudQuickSlotEntry slots[4];
} CvlHudQuickBarSnapshot;

typedef struct CvlHudInvUiSnapshot {
    bool visible;         /* True on Pause -> Item screen */
    bool item_eligible;   /* True if currently highlighted item can be quick-slotted */
    int32_t selected_item_id;
    int32_t assigned_slot; /* 0..3 if already assigned, else -1 */
    int32_t used_count;   /* 0..4 */
    char selected_name[32];
} CvlHudInvUiSnapshot;

typedef struct CvlHudPickerSnapshot {
    bool open;
    int32_t item_id;
    int32_t focused_slot; /* 0..3 */
    char item_name[32];
    int32_t occupant_id[4];
    int32_t occupant_count[4];
    char occupant_name[4][24];
} CvlHudPickerSnapshot;

typedef struct CvlHudSnapshot {
    CvlHudBossSnapshot boss;
    CvlHudQuickBarSnapshot quick_bar;
    CvlHudInvUiSnapshot inv_ui;
    CvlHudPickerSnapshot picker;
} CvlHudSnapshot;

/* Layout rects exported from the last rendered frame (in swapchain client pixels)
 * so mouse hit-testing matches the exact pixels drawn. */
typedef struct CvlHudHitRects {
    bool valid;
    float viewport_w;
    float viewport_h;
    CvlHudRect star_btn;
    CvlHudRect picker_modal;
    CvlHudRect picker_slots[4];
    CvlHudRect picker_clear_btn;
    CvlHudRect picker_cancel_btn;
} CvlHudHitRects;

void CvlHudRenderer_RegisterHooks(void);
void CvlHudRenderer_UnregisterHooks(void);
bool CvlHudRenderer_IsReady(void);
void CvlHudRenderer_Publish(const CvlHudSnapshot *snap);
void CvlHudRenderer_GetHitRects(CvlHudHitRects *out_rects);

#ifdef __cplusplus
}
#endif

#endif /* CVL_PORT_HUD_RENDERER_H */
