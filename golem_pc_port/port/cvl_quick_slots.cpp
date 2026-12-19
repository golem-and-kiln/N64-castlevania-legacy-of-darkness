#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include "port/cvl_quick_slots.h"
#include "port/quick_slots.h"
#include "port/controls.h"
#include "port/hud_renderer.h"
#include "port/settings.h"
#include "port/twin_stick_camera.h"
#include "recomp.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>

extern "C" {
void func_80002560(uint8_t *rdram, recomp_context *ctx); /* CoreObj_Step_0056: find object by OID */
void func_800166F8(uint8_t *rdram, recomp_context *ctx); /* Archive_Step_0184: play SFX */
void func_8008FCA4(uint8_t *rdram, recomp_context *ctx); /* UiMenu_Leaf_0058: decrement inventory item */
void func_80090018(uint8_t *rdram, recomp_context *ctx); /* UiMenu_Step_0066: heal HP & clear status bits */
void CvlTwinStickCamera_GetBossHudSnapshot(CvlHudBossSnapshot *out_snap);
}

namespace {

constexpr uint32_t kRdramStart           = 0x80000000u;
constexpr uint32_t kRdramSize            = 0x00800000u;

/* Verified Castlevania: Legacy of Darkness RDRAM addresses */
constexpr uint32_t kAddrClockHour        = 0x801CAB20u; /* gGameState + 0x2860: s16 */
constexpr uint32_t kAddrClockMin         = 0x801CAB22u; /* gGameState + 0x2862: s16 */
constexpr uint32_t kAddrClockSec         = 0x801CAB24u; /* gGameState + 0x2864: s16 */
constexpr uint32_t kAddrExtraFlags       = 0x801CAB18u; /* gGameState + 0x2858: u32 (bit 29 on vamp cure) */
constexpr uint32_t kAddrCharId           = 0x801CAB34u; /* gGameState + 0x2874: s16 (1 = Carrie) */
constexpr uint32_t kAddrPlayerHp         = 0x801CAB3Au; /* gGameState + 0x287A: s16 (max 10000) */
constexpr uint32_t kAddrInventory        = 0x801CAB43u; /* s8 inventory[item_id] */
constexpr uint32_t kAddrStatusFlags      = 0x801CAB84u; /* gGameState + 0x28C4: u32 */
constexpr uint32_t kAddrPlayerObjPtr     = 0x801CAC1Cu; /* u32 */
constexpr uint32_t kAddrEventNodePtr     = 0x801CAC24u; /* u32 */
constexpr uint32_t kAddrPauseMenuMode    = 0x801CAE0Eu; /* s16 */
constexpr uint32_t kAddrCutsceneFreeze   = 0x801CAE90u; /* u32 */
constexpr uint32_t kAddrStageOverlayIdx  = 0x801CAB90u; /* s16 */

constexpr int16_t  kMaxPlayerHp          = 10000;
constexpr int      kMaxTrackedItemId     = 64;
constexpr float    kUseFlashSec          = 0.22f;
constexpr float    kPickupFlashSec       = 0.45f;
constexpr float    kRejectFlashSec       = 0.20f;

/* USB HID / SDL scancodes */
constexpr int kScKey1      = 30;
constexpr int kScKey2      = 31;
constexpr int kScKey3      = 32;
constexpr int kScKey4      = 33;
constexpr int kScF         = 9;
constexpr int kScReturn    = 40;
constexpr int kScEscape    = 41;
constexpr int kScBackspace = 42;
constexpr int kScSpace     = 44;
constexpr int kScDelete    = 76;
constexpr int kScRight     = 79;
constexpr int kScLeft      = 80;
constexpr int kScDown      = 81;
constexpr int kScUp        = 82;

std::mutex g_qs_mutex;
CvlQuickSlots g_qs{};
bool g_qs_initialized = false;
int8_t g_prev_counts[kMaxTrackedItemId]{};
bool g_counts_primed = false;
int16_t g_last_stage = -1;

float g_use_flash[4]{};
float g_pickup_flash[4]{};
float g_reject_flash[4]{};

bool g_prev_key_slot[4]{};
bool g_prev_dpad[4]{};
bool g_prev_f = false;
bool g_prev_esc = false;
bool g_prev_enter = false;
bool g_prev_del = false;
bool g_prev_arrows[4]{}; /* R, L, D, U */
bool g_prev_pad_y = false;
bool g_prev_pad_a = false;
bool g_prev_pad_b = false;
bool g_prev_pad_x = false;
bool g_prev_lmb = false;
bool g_prev_rmb = false;
bool g_prev_stick_l = false;
bool g_prev_stick_r = false;

std::atomic<bool> g_picker_open{false};
std::atomic<bool> g_suppress_dpad{false};
int g_picker_item_id = -1;
int g_picker_focus = 0;

bool g_time_init = false;
std::chrono::steady_clock::time_point g_last_tick{};

inline bool is_valid_va(uint32_t va, uint32_t size) {
    if (va < kRdramStart) return false;
    return (va - kRdramStart) <= (kRdramSize - size);
}

inline uint8_t rdram_u8(const uint8_t *rdram, uint32_t va) {
    return (rdram && is_valid_va(va, 1u)) ? rdram[(va - kRdramStart) ^ 3u] : 0u;
}

inline int8_t rdram_s8(const uint8_t *rdram, uint32_t va) {
    return static_cast<int8_t>(rdram_u8(rdram, va));
}

inline uint16_t rdram_u16(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_va(va, 2u)) return 0u;
    uint16_t v = 0u;
    std::memcpy(&v, &rdram[(va - kRdramStart) ^ 2u], sizeof(v));
    return v;
}

inline int16_t rdram_s16(const uint8_t *rdram, uint32_t va) {
    return static_cast<int16_t>(rdram_u16(rdram, va));
}

inline void rdram_write_s16(uint8_t *rdram, uint32_t va, int16_t val) {
    if (!rdram || !is_valid_va(va, 2u)) return;
    std::memcpy(&rdram[(va - kRdramStart) ^ 2u], &val, sizeof(val));
}

inline uint32_t rdram_u32(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_va(va, 4u)) return 0u;
    uint32_t v = 0u;
    std::memcpy(&v, &rdram[va - kRdramStart], sizeof(v));
    return v;
}

inline void rdram_write_u32(uint8_t *rdram, uint32_t va, uint32_t val) {
    if (!rdram || !is_valid_va(va, 4u)) return;
    std::memcpy(&rdram[va - kRdramStart], &val, sizeof(val));
}

inline int32_t rdram_s32(const uint8_t *rdram, uint32_t va) {
    return static_cast<int32_t>(rdram_u32(rdram, va));
}

inline int get_item_count(const uint8_t *rdram, int item_id) {
    if (!rdram || item_id < 0 || item_id >= kMaxTrackedItemId) return 0;
    const int8_t c = rdram_s8(rdram, kAddrInventory + static_cast<uint32_t>(item_id));
    return (c > 0) ? static_cast<int>(c) : 0;
}

struct OwnedCtx {
    const uint8_t *rdram;
};

static bool check_owned_cb(int item_id, void *ud) {
    auto *c = static_cast<OwnedCtx *>(ud);
    return get_item_count(c->rdram, item_id) > 0;
}

static void build_sidecar_path(const char *tag, char *out, size_t out_cap) {
    port_ensure_dir("userdata/quick_slots");
    snprintf(out, out_cap, "userdata/quick_slots/%s.txt", (tag && tag[0]) ? tag : "live");
}

static void save_to_tag(const char *tag) {
    char path[256]{};
    char tmp_path[272]{};
    build_sidecar_path(tag, path, sizeof(path));
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);

    char buf[128]{};
    cvl_quick_slots_serialize(&g_qs, buf, sizeof(buf));

    FILE *f = fopen(tmp_path, "wb");
    if (!f) return;
    const size_t len = std::strlen(buf);
    const bool ok = (fwrite(buf, 1, len, f) == len);
    fclose(f);
    if (!ok) return;

#ifdef _WIN32
    MoveFileExA(tmp_path, path, MOVEFILE_REPLACE_EXISTING);
#else
    rename(tmp_path, path);
#endif
}

static bool load_from_tag(const char *tag) {
    char path[256]{};
    build_sidecar_path(tag, path, sizeof(path));
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    char buf[256]{};
    const size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    if (n == 0) return false;
    cvl_quick_slots_parse(&g_qs, buf);
    return true;
}

static void ensure_init() {
    if (!g_qs_initialized) {
        cvl_quick_slots_init(&g_qs);
        load_from_tag("live");
        g_qs_initialized = true;
    }
}

static bool is_in_live_gameplay(const uint8_t *rdram) {
    if (!rdram) return false;
    if (CvlTwinStickCamera_IsOverlayOpen()) return false;
    if (CvlControls_IsMenuMode()) return false;
    if (rdram_s16(rdram, kAddrPauseMenuMode) != 0) return false;
    if ((rdram_u32(rdram, kAddrCutsceneFreeze) & 0x31u) != 0u) return false;
    if ((rdram_u32(rdram, kAddrStatusFlags) & 0x80000000u) != 0u) return false;

    const uint32_t ev = rdram_u32(rdram, kAddrEventNodePtr);
    if (is_valid_va(ev, 4u) && rdram_s32(rdram, ev) < 0) return false;

    const uint32_t player_obj = rdram_u32(rdram, kAddrPlayerObjPtr);
    if (!is_valid_va(player_obj, 0x10u)) return false;
    const uint8_t pstate = rdram_u8(rdram, player_obj + 0x09u);
    if (pstate == 2u || pstate == 4u) return false;

    const int16_t hp = rdram_s16(rdram, kAddrPlayerHp);
    if (hp <= 0) return false;
    return true;
}

static bool query_pause_item_screen(uint8_t *rdram, recomp_context *ctx, int *out_selected_item_id) {
    if (!rdram || !ctx || CvlTwinStickCamera_IsOverlayOpen()) return false;
    if (rdram_s16(rdram, kAddrPauseMenuMode) == 0) return false;

    recomp_context call_ctx{};
    call_ctx.r28 = ctx->r28;
    call_ctx.r29 = ctx->r29;
    call_ctx.r4 = static_cast<gpr>(0x18Au);
    func_80002560(rdram, &call_ctx);
    const uint32_t obj_18a = static_cast<uint32_t>(call_ctx.r2);
    if (!is_valid_va(obj_18a, 0x38u)) return false;

    const uint32_t w = rdram_u32(rdram, obj_18a + 0x34u);
    if (!is_valid_va(w, 0x50u)) return false;

    const int sel_id = static_cast<int>(rdram_s16(rdram, w + 0x26u));
    if (out_selected_item_id) {
        *out_selected_item_id = sel_id;
    }
    return true;
}

static bool point_in_rect(float px, float py, const CvlHudRect &r) {
    return (r.x1 > r.x0 && r.y1 > r.y0 && px >= r.x0 && px <= r.x1 && py >= r.y0 && py <= r.y1);
}

static void play_sfx(uint8_t *rdram, recomp_context *ctx, uint32_t sfx_id) {
    recomp_context c{};
    c.r28 = ctx->r28;
    c.r29 = ctx->r29;
    c.r4 = static_cast<gpr>(sfx_id);
    func_800166F8(rdram, &c);
}

static void decrement_item(uint8_t *rdram, recomp_context *ctx, int item_id) {
    recomp_context c{};
    c.r28 = ctx->r28;
    c.r29 = ctx->r29;
    c.r4 = static_cast<gpr>(item_id);
    c.r5 = static_cast<gpr>(1);
    func_8008FCA4(rdram, &c);
}

/* Executes item use via the exact resident core functions from tlb_327_func_0F00251C / 0F00265C */
static bool execute_consumable_use(uint8_t *rdram, recomp_context *ctx, int item_id) {
    const CvlConsumableInfo *info = cvl_quick_slots_item_info(item_id);
    if (!info) return false;
    if (get_item_count(rdram, item_id) <= 0) return false;

    if (info->is_time_card) {
        const int16_t cur_h = rdram_s16(rdram, kAddrClockHour);
        const int16_t cur_m = rdram_s16(rdram, kAddrClockMin);
        const int16_t cur_s = rdram_s16(rdram, kAddrClockSec);
        if (cur_h == info->use_value && cur_m == 0 && cur_s == 0) {
            return false; /* Already at target hour — don't waste card */
        }
        play_sfx(rdram, ctx, 0x2E0u);
        rdram_write_s16(rdram, kAddrClockHour, info->use_value);
        rdram_write_s16(rdram, kAddrClockMin, 0);
        rdram_write_s16(rdram, kAddrClockSec, 0);
        decrement_item(rdram, ctx, item_id);
        return true;
    }

    const int16_t cur_hp = rdram_s16(rdram, kAddrPlayerHp);
    const uint32_t status = rdram_u32(rdram, kAddrStatusFlags);
    const uint32_t clear_mask = static_cast<uint32_t>(info->use_flags & 0x0Eu) << 24;
    const bool status_matches = (clear_mask & status) != 0u;
    const bool needs_heal = (info->use_value > 0) && (cur_hp < kMaxPlayerHp);

    if (!needs_heal && !status_matches) {
        return false; /* Already full HP / no matching status ailment */
    }

    if (status_matches) {
        const int16_t char_id = rdram_s16(rdram, kAddrCharId);
        play_sfx(rdram, ctx, (char_id == 1) ? 0x259u : 0x258u);
    }

    if ((info->use_flags & 0x04u) != 0u && (status & 0x04000000u) != 0u) {
        rdram_write_u32(rdram, kAddrExtraFlags, rdram_u32(rdram, kAddrExtraFlags) | 0x20000000u);
    }

    recomp_context c{};
    c.r28 = ctx->r28;
    c.r29 = ctx->r29;
    c.r4 = static_cast<gpr>(info->use_value);
    c.r5 = static_cast<gpr>(clear_mask);
    c.r6 = static_cast<gpr>(0);
    func_80090018(rdram, &c);

    decrement_item(rdram, ctx, item_id);
    return true;
}

} // namespace

extern "C" {

void CvlQuickSlots_Init(void) {
    std::lock_guard<std::mutex> lock(g_qs_mutex);
    ensure_init();
}

void CvlQuickSlots_ResetForNewGame(void) {
    std::lock_guard<std::mutex> lock(g_qs_mutex);
    cvl_quick_slots_init(&g_qs);
    g_qs_initialized = true;
    g_counts_primed = false;
    g_picker_open.store(false, std::memory_order_release);
    save_to_tag("live");
}

void CvlQuickSlots_SaveSidecar(const char *tag) {
    std::lock_guard<std::mutex> lock(g_qs_mutex);
    ensure_init();
    save_to_tag(tag);
}

void CvlQuickSlots_LoadSidecar(const char *tag, const uint8_t *rdram) {
    std::lock_guard<std::mutex> lock(g_qs_mutex);
    ensure_init();
    if (!load_from_tag(tag)) {
        cvl_quick_slots_init(&g_qs);
    }
    if (rdram) {
        OwnedCtx oc{rdram};
        cvl_quick_slots_reconcile(&g_qs, &check_owned_cb, &oc);
        for (int i = 0; i < kMaxTrackedItemId; ++i) {
            g_prev_counts[i] = static_cast<int8_t>(get_item_count(rdram, i));
        }
        g_counts_primed = true;
    } else {
        g_counts_primed = false;
    }
    std::memset(g_use_flash, 0, sizeof(g_use_flash));
    std::memset(g_pickup_flash, 0, sizeof(g_pickup_flash));
    std::memset(g_reject_flash, 0, sizeof(g_reject_flash));
    g_picker_open.store(false, std::memory_order_release);
    save_to_tag("live");
}

bool CvlQuickSlots_IsPickerOpen(void) {
    return g_picker_open.load(std::memory_order_acquire);
}

bool CvlQuickSlots_ShouldSuppressGameplayDpad(void) {
    return g_suppress_dpad.load(std::memory_order_acquire);
}

void CvlQuickSlots_Tick(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;

    std::lock_guard<std::mutex> lock(g_qs_mutex);
    ensure_init();

    const auto now = std::chrono::steady_clock::now();
    float dt = 1.0f / 60.0f;
    if (g_time_init) {
        dt = std::clamp(std::chrono::duration<float>(now - g_last_tick).count(), 0.001f, 0.1f);
    } else {
        g_time_init = true;
    }
    g_last_tick = now;

    for (int i = 0; i < 4; ++i) {
        if (g_use_flash[i] > 0.0f) g_use_flash[i] = std::max(0.0f, g_use_flash[i] - dt);
        if (g_pickup_flash[i] > 0.0f) g_pickup_flash[i] = std::max(0.0f, g_pickup_flash[i] - dt);
        if (g_reject_flash[i] > 0.0f) g_reject_flash[i] = std::max(0.0f, g_reject_flash[i] - dt);
    }

    /* ALWAYS sample raw edges BEFORE any early return so prev_* never goes stale */
    CvlXboxInput xb{};
    CvlControls_GetLastXboxInput(0, &xb);
    const bool key_slot_now[4] = {
        CvlControls_IsKeyScancodeDown(kScKey1),
        CvlControls_IsKeyScancodeDown(kScKey2),
        CvlControls_IsKeyScancodeDown(kScKey3),
        CvlControls_IsKeyScancodeDown(kScKey4),
    };
    const bool dpad_now[4] = { xb.dpad_up, xb.dpad_right, xb.dpad_down, xb.dpad_left };
    bool slot_edge[4]{};
    for (int i = 0; i < 4; ++i) {
        const bool k_edge = key_slot_now[i] && !g_prev_key_slot[i];
        const bool d_edge = dpad_now[i] && !g_prev_dpad[i];
        slot_edge[i] = k_edge || d_edge;
        g_prev_key_slot[i] = key_slot_now[i];
        g_prev_dpad[i] = dpad_now[i];
    }

    const bool f_now = CvlControls_IsKeyScancodeDown(kScF);
    const bool esc_now = CvlControls_IsKeyScancodeDown(kScEscape);
    const bool enter_now = CvlControls_IsKeyScancodeDown(kScReturn) || CvlControls_IsKeyScancodeDown(kScSpace);
    const bool del_now = CvlControls_IsKeyScancodeDown(kScDelete) || CvlControls_IsKeyScancodeDown(kScBackspace);
    const bool arr_now[4] = {
        CvlControls_IsKeyScancodeDown(kScRight),
        CvlControls_IsKeyScancodeDown(kScLeft),
        CvlControls_IsKeyScancodeDown(kScDown),
        CvlControls_IsKeyScancodeDown(kScUp),
    };
    const bool stick_l_now = (xb.lx < -0.55f);
    const bool stick_r_now = (xb.lx > 0.55f);

    float m_nx = 0.0f, m_ny = 0.0f;
    bool lmb_now = false, rmb_now = false;
    CvlControls_GetMouseSnapshot(&m_nx, &m_ny, &lmb_now, &rmb_now);

    const bool f_edge = f_now && !g_prev_f;
    const bool esc_edge = esc_now && !g_prev_esc;
    const bool enter_edge = enter_now && !g_prev_enter;
    const bool del_edge = del_now && !g_prev_del;
    const bool arr_r_edge = arr_now[0] && !g_prev_arrows[0];
    const bool arr_l_edge = arr_now[1] && !g_prev_arrows[1];
    const bool pad_y_edge = xb.y && !g_prev_pad_y;
    const bool pad_a_edge = xb.a && !g_prev_pad_a;
    const bool pad_b_edge = xb.b && !g_prev_pad_b;
    const bool pad_x_edge = xb.x && !g_prev_pad_x;
    const bool lmb_edge = lmb_now && !g_prev_lmb;
    const bool rmb_edge = rmb_now && !g_prev_rmb;
    const bool stick_l_edge = stick_l_now && !g_prev_stick_l;
    const bool stick_r_edge = stick_r_now && !g_prev_stick_r;

    g_prev_f = f_now;
    g_prev_esc = esc_now;
    g_prev_enter = enter_now;
    g_prev_del = del_now;
    for (int i = 0; i < 4; ++i) g_prev_arrows[i] = arr_now[i];
    g_prev_pad_y = xb.y;
    g_prev_pad_a = xb.a;
    g_prev_pad_b = xb.b;
    g_prev_pad_x = xb.x;
    g_prev_lmb = lmb_now;
    g_prev_rmb = rmb_now;
    g_prev_stick_l = stick_l_now;
    g_prev_stick_r = stick_r_now;

    const bool in_gameplay = is_in_live_gameplay(rdram);
    g_suppress_dpad.store(in_gameplay, std::memory_order_release);

    const int16_t stage = rdram_s16(rdram, kAddrStageOverlayIdx);
    if (stage != g_last_stage) {
        g_last_stage = stage;
        g_picker_open.store(false, std::memory_order_release);
    }

    /* Detect inventory deltas (pickup auto-populate + depletion reconcile) */
    if (in_gameplay) {
        if (!g_counts_primed) {
            OwnedCtx oc{rdram};
            if (cvl_quick_slots_reconcile(&g_qs, &check_owned_cb, &oc)) {
                save_to_tag("live");
            }
            for (int i = 0; i < kMaxTrackedItemId; ++i) {
                g_prev_counts[i] = static_cast<int8_t>(get_item_count(rdram, i));
            }
            g_counts_primed = true;
        } else {
            bool dirty = false;
            for (int i = 0; i < kMaxTrackedItemId; ++i) {
                const int cur = get_item_count(rdram, i);
                if (cur > static_cast<int>(g_prev_counts[i]) && cvl_quick_slots_is_eligible(i)) {
                    const int slot = cvl_quick_slots_on_pickup(&g_qs, i);
                    if (slot >= 0) {
                        g_pickup_flash[slot] = kPickupFlashSec;
                        dirty = true;
                    }
                }
                g_prev_counts[i] = static_cast<int8_t>(cur);
            }
            OwnedCtx oc{rdram};
            if (cvl_quick_slots_reconcile(&g_qs, &check_owned_cb, &oc)) {
                dirty = true;
            }
            if (dirty) {
                save_to_tag("live");
            }
        }
    }

    /* Direct slot activation strictly during live gameplay */
    if (in_gameplay && !g_picker_open.load(std::memory_order_relaxed)) {
        for (int i = 0; i < 4; ++i) {
            if (!slot_edge[i]) continue;
            const int id = g_qs.item_id[i];
            if (id == CVL_QUICK_SLOT_EMPTY || get_item_count(rdram, id) <= 0) continue;
            if (execute_consumable_use(rdram, ctx, id)) {
                g_use_flash[i] = kUseFlashSec;
                const int after = get_item_count(rdram, id);
                g_prev_counts[id] = static_cast<int8_t>(after);
                if (after <= 0) {
                    OwnedCtx oc{rdram};
                    cvl_quick_slots_reconcile(&g_qs, &check_owned_cb, &oc);
                }
                save_to_tag("live");
            } else {
                g_reject_flash[i] = kRejectFlashSec;
            }
        }
    }

    /* Pause -> Item screen detection & 4-Slot Assignment Picker */
    int sel_item_id = -1;
    const bool inv_open = query_pause_item_screen(rdram, ctx, &sel_item_id);
    const bool sel_eligible = inv_open && cvl_quick_slots_is_eligible(sel_item_id) && get_item_count(rdram, sel_item_id) > 0;

    CvlHudHitRects rects{};
    CvlHudRenderer_GetHitRects(&rects);
    const float mx = rects.valid ? (m_nx * rects.viewport_w) : -1.0f;
    const float my = rects.valid ? (m_ny * rects.viewport_h) : -1.0f;

    if (!inv_open) {
        g_picker_open.store(false, std::memory_order_release);
    } else if (!g_picker_open.load(std::memory_order_relaxed)) {
        const bool click_star = rects.valid && lmb_edge && point_in_rect(mx, my, rects.star_btn);
        if (sel_eligible && (f_edge || pad_y_edge || rmb_edge || click_star)) {
            g_picker_item_id = sel_item_id;
            const int cur_slot = cvl_quick_slots_find(&g_qs, sel_item_id);
            g_picker_focus = (cur_slot >= 0) ? cur_slot : 0;
            g_picker_open.store(true, std::memory_order_release);
        }
    } else {
        /* Centered 4-slot assignment picker modal is open */
        bool close_picker = false;
        if (esc_edge || pad_b_edge) {
            close_picker = true;
        } else {
            if (arr_r_edge || stick_r_edge) g_picker_focus = (g_picker_focus + 1) & 3;
            if (arr_l_edge || stick_l_edge) g_picker_focus = (g_picker_focus + 3) & 3;

            for (int i = 0; i < 4; ++i) {
                if (key_slot_now[i] && slot_edge[i]) {
                    cvl_quick_slots_set(&g_qs, i, g_picker_item_id);
                    g_pickup_flash[i] = kPickupFlashSec * 0.65f;
                    save_to_tag("live");
                    close_picker = true;
                    break;
                }
            }

            if (!close_picker && (enter_edge || pad_a_edge)) {
                cvl_quick_slots_set(&g_qs, g_picker_focus, g_picker_item_id);
                g_pickup_flash[g_picker_focus] = kPickupFlashSec * 0.65f;
                save_to_tag("live");
                close_picker = true;
            }
            if (!close_picker && (del_edge || pad_x_edge)) {
                cvl_quick_slots_set(&g_qs, g_picker_focus, CVL_QUICK_SLOT_EMPTY);
                save_to_tag("live");
                close_picker = true;
            }

            if (!close_picker && rects.valid) {
                for (int i = 0; i < 4; ++i) {
                    if (point_in_rect(mx, my, rects.picker_slots[i])) {
                        g_picker_focus = i;
                        if (lmb_edge) {
                            cvl_quick_slots_set(&g_qs, i, g_picker_item_id);
                            g_pickup_flash[i] = kPickupFlashSec * 0.65f;
                            save_to_tag("live");
                            close_picker = true;
                        } else if (rmb_edge) {
                            cvl_quick_slots_set(&g_qs, i, CVL_QUICK_SLOT_EMPTY);
                            save_to_tag("live");
                            close_picker = true;
                        }
                        break;
                    }
                }
                if (!close_picker && lmb_edge) {
                    if (point_in_rect(mx, my, rects.picker_clear_btn)) {
                        cvl_quick_slots_set(&g_qs, g_picker_focus, CVL_QUICK_SLOT_EMPTY);
                        save_to_tag("live");
                        close_picker = true;
                    } else if (point_in_rect(mx, my, rects.picker_cancel_btn) ||
                               !point_in_rect(mx, my, rects.picker_modal)) {
                        close_picker = true;
                    }
                }
            }
        }
        if (close_picker) {
            g_picker_open.store(false, std::memory_order_release);
        }
    }

    /* Publish unified atomic HUD snapshot (Dark Souls boss bar + Quick 4 bar + Inventory picker) */
    CvlHudSnapshot snap{};
    CvlTwinStickCamera_GetBossHudSnapshot(&snap.boss);

    snap.quick_bar.visible = in_gameplay || inv_open;
    snap.quick_bar.master_alpha = in_gameplay ? 1.0f : (inv_open ? 0.85f : 0.0f);
    snap.quick_bar.use_gamepad_ui = (CvlControls_GetActiveInputDevice() == CVL_INPUT_DEVICE_CONTROLLER);

    for (int i = 0; i < 4; ++i) {
        const int id = g_qs.item_id[i];
        snap.quick_bar.slots[i].item_id = id;
        snap.quick_bar.slots[i].count = (id >= 0) ? get_item_count(rdram, id) : 0;
        snap.quick_bar.slots[i].use_flash = g_use_flash[i];
        snap.quick_bar.slots[i].pickup_flash = g_pickup_flash[i];
        snap.quick_bar.slots[i].reject_flash = g_reject_flash[i];
        const CvlConsumableInfo *info = (id >= 0) ? cvl_quick_slots_item_info(id) : nullptr;
        if (info && info->short_name) {
            std::strncpy(snap.quick_bar.slots[i].short_name, info->short_name,
                         sizeof(snap.quick_bar.slots[i].short_name) - 1);
        }
    }

    snap.inv_ui.visible = inv_open;
    snap.inv_ui.item_eligible = sel_eligible;
    snap.inv_ui.selected_item_id = sel_item_id;
    snap.inv_ui.assigned_slot = sel_eligible ? cvl_quick_slots_find(&g_qs, sel_item_id) : -1;
    snap.inv_ui.used_count = cvl_quick_slots_count(&g_qs);
    if (sel_eligible) {
        const CvlConsumableInfo *info = cvl_quick_slots_item_info(sel_item_id);
        if (info && info->name) {
            std::strncpy(snap.inv_ui.selected_name, info->name, sizeof(snap.inv_ui.selected_name) - 1);
        }
    }

    snap.picker.open = g_picker_open.load(std::memory_order_relaxed);
    if (snap.picker.open) {
        snap.picker.item_id = g_picker_item_id;
        snap.picker.focused_slot = g_picker_focus;
        const CvlConsumableInfo *pinfo = cvl_quick_slots_item_info(g_picker_item_id);
        if (pinfo && pinfo->name) {
            std::strncpy(snap.picker.item_name, pinfo->name, sizeof(snap.picker.item_name) - 1);
        }
        for (int i = 0; i < 4; ++i) {
            const int oid = g_qs.item_id[i];
            snap.picker.occupant_id[i] = oid;
            snap.picker.occupant_count[i] = (oid >= 0) ? get_item_count(rdram, oid) : 0;
            const CvlConsumableInfo *oinfo = (oid >= 0) ? cvl_quick_slots_item_info(oid) : nullptr;
            if (oinfo && oinfo->short_name) {
                std::strncpy(snap.picker.occupant_name[i], oinfo->short_name,
                             sizeof(snap.picker.occupant_name[i]) - 1);
            }
        }
    }

    CvlHudRenderer_Publish(&snap);
}

} // extern "C"
