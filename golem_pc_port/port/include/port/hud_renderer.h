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
    bool has_anchor;      /* True when throwing-weapon N64 ortho center is live */
    float anchor_ortho_x; /* Throwing-weapon center in N64 ortho X (-160..+160 scaled) */
    float anchor_ortho_y; /* Throwing-weapon center in N64 ortho Y (-120..+120) */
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

typedef struct CvlHudStatusSnapshot {
    bool visible;       /* True ONLY in live gameplay when status != GOOD */
    bool is_poison;     /* 0x801CAB84 & 0x08000000 */
    bool is_vampire;    /* 0x801CAB84 & 0x04000000 */
    char label[32];     /* e.g. "POISON", "VAMPIRE", "VAMPIRE  ·  POISON" */
} CvlHudStatusSnapshot;

typedef struct CvlHudThrowableSnapshot {
    bool visible;          /* True in live gameplay */
    int32_t subweapon_id;  /* 0=none, 1=Knife, 2=Holy Water, 3=Cross, 4=Axe */
    int32_t level;         /* 0..2 (displayed as Lv.1..3) */
    float cooldown_rem;    /* seconds remaining (0 = ready) */
    float cooldown_total;  /* total cooldown duration in seconds */
    float ready_flash;     /* brief glow when cooldown reaches 0 */
    bool has_anchor;
    float anchor_ortho_x;
    float anchor_ortho_y;
    bool has_hp_anchor;
    float hp_anchor_x;
    float hp_anchor_y;
} CvlHudThrowableSnapshot;

typedef struct CvlHudEquipItemEntry {
    int32_t subweapon_id;  /* 1..4 */
    bool unlocked;
    bool equipped;
    float cooldown_sec;
    char name[24];
    char desc[48];
} CvlHudEquipItemEntry;

typedef struct CvlHudEquipMenuSnapshot {
    bool open;
    bool panels_ready;     /* True once native 0x218D scroll panels finish unrolling */
    float already_flash;   /* 0..0.25s pulse when attempting to re-equip already equipped item */
    int32_t focused_idx;   /* Index into entries[0..entry_count-1] */
    int32_t entry_count;   /* Number of unlocked throwables (0..4) */
    int32_t equipped_id;   /* Currently equipped subweapon ID (0 = none) */
    CvlHudEquipItemEntry entries[4];
} CvlHudEquipMenuSnapshot;

typedef struct CvlHudToastSnapshot {
    bool visible;
    float alpha;
    int32_t subweapon_id;
    char text[80];
} CvlHudToastSnapshot;

typedef struct CvlHudSnapshot {
    CvlHudBossSnapshot boss;
    CvlHudQuickBarSnapshot quick_bar;
    CvlHudThrowableSnapshot throwable;
    CvlHudStatusSnapshot status;
    CvlHudInvUiSnapshot inv_ui;
    CvlHudPickerSnapshot picker;
    CvlHudEquipMenuSnapshot equip_menu;
    CvlHudToastSnapshot toast;
    float hazard_fade_alpha; /* 0.0 (clear) .. 1.0 (full black) */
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
    CvlHudRect equip_modal;
    CvlHudRect equip_rows[4];
    CvlHudRect equip_unequip_btn;
    CvlHudRect equip_back_btn;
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
