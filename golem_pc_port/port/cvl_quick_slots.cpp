#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include "port/cvl_quick_slots.h"
#include "port/quick_slots.h"
#include "port/throwables.h"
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
void func_80004E84(uint8_t *rdram, recomp_context *ctx); /* scene-graph subtree visitor (0x80005ED0 hide / 0x80005F54 show) */
void func_800166F8(uint8_t *rdram, recomp_context *ctx); /* Archive_Step_0184: play SFX */
void func_80083C60(uint8_t *rdram, recomp_context *ctx); /* textbox show/hide */
void func_80084040(uint8_t *rdram, recomp_context *ctx); /* CombatCore_Leaf_0040: set textbox cursor row */
void func_80086EB0(uint8_t *rdram, recomp_context *ctx); /* native menu dir input (D-Pad + Analog Stick + repeat) */
void func_8008F4B0(uint8_t *rdram, recomp_context *ctx); /* spawn obj 0x218D scroll panel */
void func_8008F538(uint8_t *rdram, recomp_context *ctx); /* scroll panel pos (x, y, z) */
void func_8008F558(uint8_t *rdram, recomp_context *ctx); /* scroll panel speed & layers */
void func_8008F568(uint8_t *rdram, recomp_context *ctx); /* scroll panel scale (sx, sy, sz) */
void func_8008F590(uint8_t *rdram, recomp_context *ctx); /* scroll panel command (1=open, 2=close) */
void func_8008F5A4(uint8_t *rdram, recomp_context *ctx); /* scroll panel flag bits */
void func_8008FCA4(uint8_t *rdram, recomp_context *ctx); /* UiMenu_Leaf_0058: decrement inventory item */
void func_80090018(uint8_t *rdram, recomp_context *ctx); /* UiMenu_Step_0066: heal HP & clear status bits */
void CvlTwinStickCamera_GetBossHudSnapshot(CvlHudBossSnapshot *out_snap);
}

namespace {

constexpr uint32_t kRdramStart           = 0x80000000u;
constexpr uint32_t kRdramSize            = 0x00800000u;

/* Verified Castlevania: Legacy of Darkness RDRAM addresses */
constexpr uint32_t kAddrBootEntryHandle  = 0x800C1520u; /* CoreBootEntry* (+0x24 = module_id) */
constexpr uint32_t kAddrSeg0FBasePtr     = 0x801C8D4Cu; /* loaded TLB overlay 0x0F000000 base */
constexpr uint32_t kAddrClockHour        = 0x801CAB20u; /* gGameState + 0x2860: s16 */
constexpr uint32_t kAddrClockMin         = 0x801CAB22u; /* gGameState + 0x2862: s16 */
constexpr uint32_t kAddrClockSec         = 0x801CAB24u; /* gGameState + 0x2864: s16 */
constexpr uint32_t kAddrExtraFlags       = 0x801CAB18u; /* gGameState + 0x2858: u32 (bit 29 on vamp cure) */
constexpr uint32_t kAddrCharId           = 0x801CAB34u; /* gGameState + 0x2874: s16 (1 = Carrie) */
constexpr uint32_t kAddrPlayerHp         = 0x801CAB3Au; /* gGameState + 0x287A: s16 (max 10000) */
constexpr uint32_t kAddrEquippedSubw     = 0x801CAB3Eu; /* gGameState + 0x287E: s16 (0=none, 1..4) */
constexpr uint32_t kAddrInventory        = 0x801CAB43u; /* s8 inventory[item_id] */
constexpr uint32_t kAddrSpecialJewel1    = 0x801CAB47u; /* gGameState + 0x2887: u8 */
constexpr uint32_t kAddrSpecialJewel2    = 0x801CAB48u; /* gGameState + 0x2888: u8 */
constexpr uint32_t kAddrSpecialJewel3    = 0x801CAB49u; /* gGameState + 0x2889: u8 */
constexpr uint32_t kAddrStatusFlags      = 0x801CAB84u; /* gGameState + 0x28C4: u32 */
constexpr uint32_t kAddrPlayerObjPtr     = 0x801CAC1Cu; /* u32 */
constexpr uint32_t kAddrEventNodePtr     = 0x801CAC24u; /* u32 */
constexpr uint32_t kAddrPauseMenuMode    = 0x801CAE0Eu; /* s16 */
constexpr uint32_t kAddrSubwLevel        = 0x801CAE26u; /* gGameState + 0x2B66: s16 (0..2) */
constexpr uint32_t kAddrCutsceneFreeze   = 0x801CAE90u; /* u32 */
constexpr uint32_t kAddrStageOverlayIdx  = 0x801CAB90u; /* s16 */
constexpr uint32_t kAddrEdgeButtons      = 0x801C87F8u; /* u16 newly pressed N64 buttons */
constexpr uint32_t kAddrHudObjId         = 0x187u;

constexpr uint32_t kSfxPickupSubw        = 0x1F5u; /* verified subweapon pickup/equip chime (func_8008F860) */
constexpr uint32_t kSfxMenuScroll        = 0x265u; /* verified Pause/Item scroll whoosh (tlb_329_func_0F0003A8) */
constexpr uint32_t kSfxMenuConfirm       = 0x267u; /* verified UI confirm/accept tick (tlb_328/346/347/361) */

constexpr uint16_t kDisabledGreyRowPal   = 0xFE00u;     /* sentinel row palette for disabled grey text */
constexpr uint32_t kAddrDisabledGreyTlut = 0x80000380u; /* unused low-RDRAM gap (16-byte aligned, 32 bytes) */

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
CvlThrowableState g_tw{};
bool g_qs_initialized = false;
int8_t g_prev_counts[kMaxTrackedItemId]{};
bool g_counts_primed = false;
int16_t g_last_stage = -1;

float g_toast_timer = 0.0f;
constexpr float kToastDurationSec = 2.6f;
int g_toast_sub_id = 0;
char g_toast_text[80]{};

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
bool g_prev_stick_u = false;
bool g_prev_stick_d = false;

std::atomic<bool> g_picker_open{false};
std::atomic<bool> g_equip_open{false};
std::atomic<bool> g_equip_closing{false};
std::atomic<bool> g_suppress_dpad{false};
int g_picker_item_id = -1;
int g_picker_focus = 0;
int g_equip_focus = 0;
uint32_t g_equip_scrolls[3]{}; /* 0=right detail, 1=bottom desc, 2=left list */
bool g_equip_main_hidden = false;
uint32_t g_equip_open_frames = 0;
uint32_t g_equip_close_frames = 0;
float g_equip_already_flash = 0.0f;
uint32_t g_pause_input_guard_frames = 0;
int g_item_action_cursor = 0; /* 0 = Use, 1 = Equip */
uint32_t g_last_item_action_sel = 0xFFFFFFFFu;
std::atomic<bool> g_disabled_use_active{false};
std::atomic<uint32_t> g_disabled_use_tb_va{0u};
bool g_disabled_tlut_written = false;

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

inline void rdram_write_u8(uint8_t *rdram, uint32_t va, uint8_t val) {
    if (!rdram || !is_valid_va(va, 1u)) return;
    rdram[(va - kRdramStart) ^ 3u] = val;
}

inline void rdram_write_u16(uint8_t *rdram, uint32_t va, uint16_t val) {
    if (!rdram || !is_valid_va(va, 2u)) return;
    std::memcpy(&rdram[(va - kRdramStart) ^ 2u], &val, sizeof(val));
}

inline void rdram_write_s16(uint8_t *rdram, uint32_t va, int16_t val) {
    rdram_write_u16(rdram, va, static_cast<uint16_t>(val));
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
    char tw_buf[64]{};
    cvl_quick_slots_serialize(&g_qs, buf, sizeof(buf));
    cvl_throwables_serialize(&g_tw, tw_buf, sizeof(tw_buf));

    FILE *f = fopen(tmp_path, "wb");
    if (!f) return;
    const size_t len = std::strlen(buf);
    const size_t tw_len = std::strlen(tw_buf);
    const bool ok = (fwrite(buf, 1, len, f) == len) && (fwrite(tw_buf, 1, tw_len, f) == tw_len);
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
    char buf[384]{};
    const size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    if (n == 0) return false;
    cvl_quick_slots_parse(&g_qs, buf);
    cvl_throwables_parse(&g_tw, buf);
    return true;
}

static void ensure_init() {
    if (!g_qs_initialized) {
        cvl_quick_slots_init(&g_qs);
        cvl_throwables_init(&g_tw);
        load_from_tag("live");
        g_qs_initialized = true;
    }
}

static uint16_t cvl_encode_ascii_glyph(char c) {
    if (c >= 'A' && c <= 'Z') return static_cast<uint16_t>(0x0021 + (c - 'A'));
    if (c >= 'a' && c <= 'z') return static_cast<uint16_t>(0x0041 + (c - 'a'));
    if (c >= '0' && c <= '9') return static_cast<uint16_t>(0x0001 + (c - '0'));
    return 0x00B7u;
}

static void write_cvl_choice_string(uint8_t *rdram, uint32_t va,
                                    const char *const *choices, const bool *greyed, int count) {
    (void)greyed; /* Disabled grey is applied via sentinel TLUT (0xFE00) so Pal 10 never hides text */
    if (!rdram || !choices || count <= 0) return;
    uint32_t cur = va;
    rdram_write_u16(rdram, cur, 0xAA00u); cur += 2u;
    for (int i = 0; i < count; ++i) {
        rdram_write_u16(rdram, cur, 0xAB00u); cur += 2u;
        const char *s = choices[i];
        while (s && *s) {
            rdram_write_u16(rdram, cur, cvl_encode_ascii_glyph(*s++));
            cur += 2u;
        }
        if (i + 1 < count) {
            rdram_write_u16(rdram, cur, 0xB600u); cur += 2u;
        }
    }
    rdram_write_u16(rdram, cur, 0xAC00u); cur += 2u;
    rdram_write_u16(rdram, cur, 0xA000u); cur += 2u;
    rdram_write_u16(rdram, cur, 0xFFFFu);
}

static void mark_hud_dirty(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const recomp_context saved = *ctx;
    recomp_context c{};
    c.r28 = saved.r28;
    c.r29 = saved.r29;
    c.r4 = static_cast<gpr>(kAddrHudObjId);
    func_80002560(rdram, &c);
    const uint32_t hud_ctrl = static_cast<uint32_t>(c.r2);
    if (is_valid_va(hud_ctrl, 0x74u)) {
        const uint32_t hud_state = rdram_u32(rdram, hud_ctrl + 0x70u);
        if (is_valid_va(hud_state, 4u)) {
            rdram_write_u8(rdram, hud_state, static_cast<uint8_t>(rdram_u8(rdram, hud_state) | 0x08u));
        }
    }
    *ctx = saved;
}

static int collect_unlocked_throwables(int out_ids[4]) {
    int n = 0;
    for (int id = 1; id <= CVL_SUBWEAPON_COUNT; ++id) {
        if (cvl_throwables_is_unlocked(&g_tw, id)) {
            out_ids[n++] = id;
        }
    }
    return n;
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

static uint8_t get_obj_top_state(const uint8_t *rdram, uint32_t obj_va) {
    if (!is_valid_va(obj_va, 0x10u)) return 0u;
    const int16_t depth = rdram_s16(rdram, obj_va + 0x0Eu);
    const int idx = (depth >= 0 && depth <= 2) ? (depth * 2 + 1) : 1;
    return rdram_u8(rdram, obj_va + static_cast<uint32_t>(idx));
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

    /* Restrict strictly to Pause -> Item list (st == 9) & Item action submenu (st == 10) */
    const uint8_t st = get_obj_top_state(rdram, obj_18a);
    if (st != 9u && st != 10u) return false;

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
    const recomp_context saved = *ctx;
    recomp_context c{};
    c.r28 = saved.r28;
    c.r29 = saved.r29;
    c.r4 = static_cast<gpr>(sfx_id);
    func_800166F8(rdram, &c);
    *ctx = saved;
}

static void set_textbox_cursor(uint8_t *rdram, recomp_context *ctx, uint32_t tb_va, int row) {
    if (!is_valid_va(tb_va, 0x40u)) return;
    const recomp_context saved = *ctx;
    recomp_context c{};
    c.r28 = saved.r28;
    c.r29 = saved.r29;
    c.r4 = static_cast<gpr>(static_cast<int32_t>(tb_va));
    c.r5 = static_cast<gpr>(row & 0xFF);
    func_80084040(rdram, &c);
    *ctx = saved;
}

static bool poll_menu_dir(uint8_t *rdram, recomp_context *ctx, uint32_t mask) {
    if (!rdram || !ctx) return false;
    const recomp_context saved = *ctx;
    recomp_context c{};
    c.r28 = saved.r28;
    c.r29 = saved.r29;
    c.r4 = static_cast<gpr>(mask);
    func_80086EB0(rdram, &c);
    *ctx = saved;
    return c.r2 != 0;
}

static void set_textbox_visible(uint8_t *rdram, recomp_context *ctx, uint32_t tb_va, bool visible) {
    if (!is_valid_va(tb_va, 0x40u)) return;
    const recomp_context saved = *ctx;
    recomp_context c{};
    c.r28 = saved.r28;
    c.r29 = saved.r29;
    c.r4 = static_cast<gpr>(static_cast<int32_t>(tb_va));
    c.r5 = visible ? 1 : 0;
    func_80083C60(rdram, &c);
    *ctx = saved;
}

static void set_fig_subtree_visible(uint8_t *rdram, recomp_context *ctx, uint32_t scroll_obj_va, bool visible) {
    if (!is_valid_va(scroll_obj_va, 0x28u)) return;
    const uint32_t fig_va = rdram_u32(rdram, scroll_obj_va + 0x24u);
    if (!is_valid_va(fig_va, 0x10u)) return;
    const recomp_context saved = *ctx;
    recomp_context c{};
    c.r28 = saved.r28;
    c.r29 = saved.r29;
    c.r4 = static_cast<gpr>(static_cast<int32_t>(fig_va));
    c.r5 = static_cast<gpr>(static_cast<int32_t>(visible ? 0x80005F54u : 0x80005ED0u));
    c.r6 = 0;
    c.r7 = 0;
    func_80004E84(rdram, &c);
    *ctx = saved;
}

static uint32_t find_pause_obj(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return 0u;
    const recomp_context saved = *ctx;
    recomp_context c{};
    c.r28 = saved.r28;
    c.r29 = saved.r29;
    c.r4 = static_cast<gpr>(0x18Au);
    func_80002560(rdram, &c);
    *ctx = saved;
    const uint32_t obj = static_cast<uint32_t>(c.r2);
    return is_valid_va(obj, 0x38u) ? obj : 0u;
}

static bool is_scroll_alive(const uint8_t *rdram, uint32_t panel_va) {
    return is_valid_va(panel_va, 0x64u) && ((rdram_u16(rdram, panel_va + 0x00u) & 0x7FFu) == 0x18Du);
}

static uint32_t spawn_item_style_scroll(uint8_t *rdram, recomp_context *ctx,
                                        uint32_t obj_18a, float x, float y,
                                        uint32_t sx_bits, uint32_t sy_bits) {
    if (!rdram || !ctx || !is_valid_va(obj_18a, 0x34u)) return 0u;
    const recomp_context saved = *ctx;
    uint32_t xb = 0u, yb = 0u, one = 0x3F800000u, spd = 0x42480000u; /* 1.0f, 50.0f */
    std::memcpy(&xb, &x, sizeof(xb));
    std::memcpy(&yb, &y, sizeof(yb));

    recomp_context c{};
    c.r28 = saved.r28;
    c.r29 = saved.r29;
    c.r4 = static_cast<gpr>(static_cast<int32_t>(obj_18a));
    c.r5 = static_cast<gpr>(static_cast<int32_t>(rdram_u32(rdram, obj_18a + 0x2Cu)));
    c.r6 = 0;
    c.r7 = 0;
    func_8008F4B0(rdram, &c);
    const uint32_t panel = static_cast<uint32_t>(c.r2);
    if (!is_valid_va(panel, 0x64u)) {
        *ctx = saved;
        return 0u;
    }

    c.r28 = saved.r28; c.r29 = saved.r29;
    c.r4 = static_cast<gpr>(static_cast<int32_t>(panel));
    c.r5 = static_cast<gpr>(static_cast<int32_t>(xb));
    c.r6 = static_cast<gpr>(static_cast<int32_t>(yb));
    c.r7 = static_cast<gpr>(static_cast<int32_t>(one));
    func_8008F538(rdram, &c);

    c.r28 = saved.r28; c.r29 = saved.r29;
    c.r4 = static_cast<gpr>(static_cast<int32_t>(panel));
    c.r5 = static_cast<gpr>(static_cast<int32_t>(sx_bits));
    c.r6 = static_cast<gpr>(static_cast<int32_t>(sy_bits));
    c.r7 = static_cast<gpr>(static_cast<int32_t>(one));
    func_8008F568(rdram, &c);

    c.r28 = saved.r28; c.r29 = saved.r29;
    c.r4 = static_cast<gpr>(static_cast<int32_t>(panel));
    c.r5 = static_cast<gpr>(static_cast<int32_t>(spd));
    c.r6 = 6;
    func_8008F558(rdram, &c);

    c.r28 = saved.r28; c.r29 = saved.r29;
    c.r4 = static_cast<gpr>(static_cast<int32_t>(panel));
    c.r5 = static_cast<gpr>(0x00400000);
    c.r6 = -1;
    func_8008F5A4(rdram, &c);

    c.r28 = saved.r28; c.r29 = saved.r29;
    c.r4 = static_cast<gpr>(static_cast<int32_t>(panel));
    c.r5 = 1; /* Unroll open + plays native 0x265 scroll whoosh */
    func_8008F590(rdram, &c);

    *ctx = saved;
    return panel;
}

static void set_main_pause_visible(uint8_t *rdram, recomp_context *ctx, uint32_t w, bool visible) {
    if (!is_valid_va(w, 0x20u)) return;
    set_fig_subtree_visible(rdram, ctx, rdram_u32(rdram, w + 0x0Cu), visible);
    set_textbox_visible(rdram, ctx, rdram_u32(rdram, w + 0x10u), visible);
    set_textbox_visible(rdram, ctx, rdram_u32(rdram, w + 0x14u), visible);
    set_textbox_visible(rdram, ctx, rdram_u32(rdram, w + 0x18u), visible);
}

static void reset_equip_scroll_state() {
    g_equip_open.store(false, std::memory_order_release);
    g_equip_closing.store(false, std::memory_order_release);
    g_equip_main_hidden = false;
    g_equip_open_frames = 0;
    g_equip_close_frames = 0;
    g_equip_already_flash = 0.0f;
    std::memset(g_equip_scrolls, 0, sizeof(g_equip_scrolls));
}

static void open_equip_menu_native(uint8_t *rdram, recomp_context *ctx, uint32_t obj_18a, uint32_t w) {
    std::lock_guard<std::mutex> lock(g_qs_mutex);
    ensure_init();

    int unlocked_ids[4]{};
    const int unlocked_cnt = collect_unlocked_throwables(unlocked_ids);
    const int eq_id = rdram_s16(rdram, kAddrEquippedSubw);
    g_equip_focus = 0;
    for (int i = 0; i < unlocked_cnt; ++i) {
        if (unlocked_ids[i] == eq_id) {
            g_equip_focus = i;
            break;
        }
    }
    g_equip_already_flash = 0.0f;
    g_equip_open_frames = 0;
    g_equip_close_frames = 0;
    g_equip_closing.store(false, std::memory_order_release);

    /* Verified tlb_327 (NI[0x147]) Pause -> Item scroll scales at 0x0F004E84..0x0F004E98 */
    constexpr uint32_t kRightScrollSx  = 0x3F8F5C29u; /* 1.12f */
    constexpr uint32_t kRightScrollSy  = 0x3ED70A3Du; /* 0.42f */
    constexpr uint32_t kBottomScrollSx = 0x3FF5C28Fu; /* 1.92f */
    constexpr uint32_t kBottomScrollSy = 0x3EEB851Fu; /* 0.46f */
    constexpr uint32_t kLeftScrollSx   = 0x3F451EB8u; /* 0.77f */
    constexpr uint32_t kLeftScrollSy   = 0x3ED70A3Du; /* 0.42f */

    if (is_valid_va(obj_18a, 0x38u) && is_valid_va(w, 0x20u)) {
        /* Non-destructively hide Main Pause Menu scroll & textboxes (NEVER send cmd 2 to w->0x0C!) */
        set_main_pause_visible(rdram, ctx, w, false);
        g_equip_main_hidden = true;

        /* Spawn 3 native 0x218D scroll panels at exact Pause -> Item coordinates & scales */
        g_equip_scrolls[0] = spawn_item_style_scroll(
            rdram, ctx, obj_18a, 61.0f, 49.0f, kRightScrollSx, kRightScrollSy);
        g_equip_scrolls[1] = spawn_item_style_scroll(
            rdram, ctx, obj_18a, 1.0f, -31.0f, kBottomScrollSx, kBottomScrollSy);
        g_equip_scrolls[2] = spawn_item_style_scroll(
            rdram, ctx, obj_18a, -85.0f, 49.0f, kLeftScrollSx, kLeftScrollSy);
    }

    g_equip_open.store(true, std::memory_order_release);
    g_pause_input_guard_frames = 4;
}

static void begin_close_equip_menu(uint8_t *rdram, recomp_context *ctx) {
    bool any_live = false;
    const recomp_context saved = *ctx;
    for (int k = 0; k < 3; ++k) {
        const uint32_t p = g_equip_scrolls[k];
        if (!is_scroll_alive(rdram, p)) {
            g_equip_scrolls[k] = 0u;
            continue;
        }
        recomp_context c{};
        c.r28 = saved.r28;
        c.r29 = saved.r29;
        c.r4 = static_cast<gpr>(static_cast<int32_t>(p));
        c.r5 = 2; /* Roll shut + play native 0x265 + self-destruct (flag 0x00400000) */
        func_8008F590(rdram, &c);
        any_live = true;
    }
    *ctx = saved;

    g_equip_open.store(false, std::memory_order_release);
    if (any_live) {
        g_equip_closing.store(true, std::memory_order_release);
        g_equip_close_frames = 0;
    } else if (g_equip_main_hidden) {
        const uint32_t obj_18a = find_pause_obj(rdram, ctx);
        if (obj_18a != 0u) {
            set_main_pause_visible(rdram, ctx, rdram_u32(rdram, obj_18a + 0x34u), true);
        }
        reset_equip_scroll_state();
    } else {
        reset_equip_scroll_state();
    }
    g_pause_input_guard_frames = 4;
}

static bool are_equip_scrolls_ready(const uint8_t *rdram) {
    bool any_spawned = false;
    for (int k = 0; k < 3; ++k) {
        const uint32_t p = g_equip_scrolls[k];
        if (p == 0u) continue;
        any_spawned = true;
        if (!is_scroll_alive(rdram, p)) continue;
        const uint32_t cmd = rdram_u32(rdram, p + 0x3Cu) & 0x0Fu;
        const uint8_t st = get_obj_top_state(rdram, p);
        if (cmd != 0u || st != 1u) {
            if (g_equip_open_frames < 22u) return false;
        }
    }
    return any_spawned ? (g_equip_open_frames >= 2u) : true;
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
    cvl_throwables_init(&g_tw);
    g_qs_initialized = true;
    g_counts_primed = false;
    g_picker_open.store(false, std::memory_order_release);
    reset_equip_scroll_state();
    g_disabled_use_active.store(false, std::memory_order_release);
    g_disabled_use_tb_va.store(0u, std::memory_order_release);
    g_toast_timer = 0.0f;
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
    cvl_throwables_reset_cooldown(&g_tw);
    if (!load_from_tag(tag)) {
        cvl_quick_slots_init(&g_qs);
        cvl_throwables_init(&g_tw);
    }
    if (rdram) {
        OwnedCtx oc{rdram};
        cvl_quick_slots_reconcile(&g_qs, &check_owned_cb, &oc);
        const int16_t eq_sub = rdram_s16(rdram, kAddrEquippedSubw);
        if (eq_sub >= 1 && eq_sub <= CVL_SUBWEAPON_COUNT) {
            cvl_throwables_unlock(&g_tw, eq_sub);
        }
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
    reset_equip_scroll_state();
    g_disabled_use_active.store(false, std::memory_order_release);
    g_disabled_use_tb_va.store(0u, std::memory_order_release);
    g_toast_timer = 0.0f;
    save_to_tag("live");
}

bool CvlQuickSlots_IsPickerOpen(void) {
    return g_picker_open.load(std::memory_order_acquire);
}

bool CvlQuickSlots_IsEquipMenuOpen(void) {
    return g_equip_open.load(std::memory_order_acquire) ||
           g_equip_closing.load(std::memory_order_acquire);
}

bool CvlQuickSlots_ShouldSuppressGameplayDpad(void) {
    return g_suppress_dpad.load(std::memory_order_acquire);
}

void CvlQuickSlots_OpenPickerForItem(int item_id) {
    std::lock_guard<std::mutex> lock(g_qs_mutex);
    ensure_init();
    g_picker_item_id = item_id;
    const int cur_slot = cvl_quick_slots_find(&g_qs, item_id);
    g_picker_focus = (cur_slot >= 0) ? cur_slot : 0;
    g_picker_open.store(true, std::memory_order_release);
    g_pause_input_guard_frames = 4;
}

void CvlQuickSlots_OpenEquipMenu(void) {
    std::lock_guard<std::mutex> lock(g_qs_mutex);
    ensure_init();
    g_equip_focus = 0;
    g_equip_open.store(true, std::memory_order_release);
    g_pause_input_guard_frames = 4;
}

void CvlQuickSlots_ResetCooldown(void) {
    std::lock_guard<std::mutex> lock(g_qs_mutex);
    cvl_throwables_reset_cooldown(&g_tw);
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
    bool key_edge[4]{};
    bool dpad_edge[4]{};
    bool slot_edge[4]{};
    for (int i = 0; i < 4; ++i) {
        key_edge[i] = key_slot_now[i] && !g_prev_key_slot[i];
        dpad_edge[i] = dpad_now[i] && !g_prev_dpad[i];
        slot_edge[i] = key_edge[i] || dpad_edge[i];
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
    const bool stick_u_now = (xb.ly < -0.55f);
    const bool stick_d_now = (xb.ly > 0.55f);

    float m_nx = 0.0f, m_ny = 0.0f;
    bool lmb_now = false, rmb_now = false;
    CvlControls_GetMouseSnapshot(&m_nx, &m_ny, &lmb_now, &rmb_now);

    const bool f_edge = f_now && !g_prev_f;
    const bool esc_edge = esc_now && !g_prev_esc;
    const bool enter_edge = enter_now && !g_prev_enter;
    const bool del_edge = del_now && !g_prev_del;
    const bool arr_r_edge = arr_now[0] && !g_prev_arrows[0];
    const bool arr_l_edge = arr_now[1] && !g_prev_arrows[1];
    const bool arr_d_edge = arr_now[2] && !g_prev_arrows[2];
    const bool arr_u_edge = arr_now[3] && !g_prev_arrows[3];
    const bool pad_y_edge = xb.y && !g_prev_pad_y;
    const bool pad_a_edge = xb.a && !g_prev_pad_a;
    const bool pad_b_edge = xb.b && !g_prev_pad_b;
    const bool pad_x_edge = xb.x && !g_prev_pad_x;
    const bool lmb_edge = lmb_now && !g_prev_lmb;
    const bool rmb_edge = rmb_now && !g_prev_rmb;
    const bool stick_l_edge = stick_l_now && !g_prev_stick_l;
    const bool stick_r_edge = stick_r_now && !g_prev_stick_r;
    const bool stick_u_edge = stick_u_now && !g_prev_stick_u;
    const bool stick_d_edge = stick_d_now && !g_prev_stick_d;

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
    g_prev_stick_u = stick_u_now;
    g_prev_stick_d = stick_d_now;

    if (rdram_u32(rdram, 0x801CAC1Cu) == 0u) {
        CvlTwinStickCamera_AbortHazardRescue();
    }

    const bool in_gameplay = is_in_live_gameplay(rdram);
    g_suppress_dpad.store(in_gameplay, std::memory_order_release);

    /* Ensure legacy saves keep their currently equipped throwable unlocked */
    const int16_t eq_sub_now = rdram_s16(rdram, kAddrEquippedSubw);
    if (eq_sub_now >= 1 && eq_sub_now <= CVL_SUBWEAPON_COUNT) {
        if (cvl_throwables_unlock(&g_tw, eq_sub_now)) {
            save_to_tag("live");
        }
    }

    /* Advance throwable cooldown ONLY during unpaused gameplay */
    cvl_throwables_tick(&g_tw, dt, !in_gameplay);
    if (g_toast_timer > 0.0f) {
        g_toast_timer = std::max(0.0f, g_toast_timer - dt);
    }
    if (g_equip_already_flash > 0.0f) {
        g_equip_already_flash = std::max(0.0f, g_equip_already_flash - dt);
    }
    if (g_pause_input_guard_frames > 0) {
        g_pause_input_guard_frames--;
    }

    const int16_t stage = rdram_s16(rdram, kAddrStageOverlayIdx);
    if (stage != g_last_stage) {
        g_last_stage = stage;
        g_picker_open.store(false, std::memory_order_release);
        reset_equip_scroll_state();
        g_disabled_use_active.store(false, std::memory_order_release);
        g_disabled_use_tb_va.store(0u, std::memory_order_release);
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
    if (in_gameplay && !g_picker_open.load(std::memory_order_relaxed) &&
        !CvlTwinStickCamera_IsHazardRescueActive()) {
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
        g_disabled_use_active.store(false, std::memory_order_release);
        g_disabled_use_tb_va.store(0u, std::memory_order_release);
    } else if (!g_picker_open.load(std::memory_order_relaxed)) {
        const bool click_star = rects.valid && lmb_edge && point_in_rect(mx, my, rects.star_btn);
        if (sel_eligible && (f_edge || pad_y_edge || rmb_edge || click_star)) {
            g_picker_item_id = sel_item_id;
            const int cur_slot = cvl_quick_slots_find(&g_qs, sel_item_id);
            g_picker_focus = (cur_slot >= 0) ? cur_slot : 0;
            g_picker_open.store(true, std::memory_order_release);
        }
    } else {
        /* Separate diegetic Quick Slot Assignment menu is open */
        bool close_picker = false;
        bool assigned = false;
        if (esc_edge || pad_b_edge) {
            close_picker = true;
        } else {
            if (arr_r_edge || stick_r_edge || dpad_edge[1]) g_picker_focus = (g_picker_focus + 1) & 3;
            if (arr_l_edge || stick_l_edge || dpad_edge[3]) g_picker_focus = (g_picker_focus + 3) & 3;

            for (int i = 0; i < 4; ++i) {
                if (key_edge[i]) {
                    cvl_quick_slots_set(&g_qs, i, g_picker_item_id);
                    g_pickup_flash[i] = kPickupFlashSec * 0.65f;
                    save_to_tag("live");
                    assigned = true;
                    close_picker = true;
                    break;
                }
            }

            if (!close_picker && g_pause_input_guard_frames == 0 && (enter_edge || pad_a_edge)) {
                cvl_quick_slots_set(&g_qs, g_picker_focus, g_picker_item_id);
                g_pickup_flash[g_picker_focus] = kPickupFlashSec * 0.65f;
                save_to_tag("live");
                assigned = true;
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
                            assigned = true;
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
            play_sfx(rdram, ctx, assigned ? kSfxMenuConfirm : kSfxMenuScroll);
            g_picker_open.store(false, std::memory_order_release);
            g_pause_input_guard_frames = 4;
        }
    }

    /* Pause -> EQUIP Throwable Loadout menu handling (diegetic native 0x218D scroll lifecycle) */
    const bool pause_active = (rdram_s16(rdram, kAddrPauseMenuMode) != 0) && !CvlTwinStickCamera_IsOverlayOpen();
    if (!pause_active) {
        if (g_equip_open.load(std::memory_order_relaxed) || g_equip_closing.load(std::memory_order_relaxed) || g_equip_main_hidden) {
            reset_equip_scroll_state();
        }
    } else if (g_equip_closing.load(std::memory_order_relaxed)) {
        g_equip_close_frames++;
        bool any_alive = false;
        for (int k = 0; k < 3; ++k) {
            if (is_scroll_alive(rdram, g_equip_scrolls[k])) {
                any_alive = true;
            } else {
                g_equip_scrolls[k] = 0u;
            }
        }
        if (!any_alive || g_equip_close_frames >= 25u) {
            if (g_equip_main_hidden) {
                const uint32_t obj_18a = find_pause_obj(rdram, ctx);
                if (obj_18a != 0u) {
                    set_main_pause_visible(rdram, ctx, rdram_u32(rdram, obj_18a + 0x34u), true);
                }
            }
            reset_equip_scroll_state();
            g_pause_input_guard_frames = 4;
        }
    } else if (g_equip_open.load(std::memory_order_relaxed)) {
        g_equip_open_frames++;
        const bool panels_ready = are_equip_scrolls_ready(rdram);
        int unlocked_ids[4]{};
        const int unlocked_cnt = collect_unlocked_throwables(unlocked_ids);
        if (unlocked_cnt > 0 && (g_equip_focus < 0 || g_equip_focus >= unlocked_cnt)) {
            g_equip_focus = 0;
        }
        bool close_equip = false;
        if (esc_edge || pad_b_edge || rmb_edge) {
            close_equip = true;
        } else if (panels_ready) {
            if (unlocked_cnt > 0) {
                if (arr_d_edge || stick_d_edge || dpad_edge[2]) {
                    g_equip_focus = (g_equip_focus + 1) % unlocked_cnt;
                }
                if (arr_u_edge || stick_u_edge || dpad_edge[0]) {
                    g_equip_focus = (g_equip_focus + unlocked_cnt - 1) % unlocked_cnt;
                }
                if (g_pause_input_guard_frames == 0 && (enter_edge || pad_a_edge)) {
                    const int new_id = unlocked_ids[g_equip_focus];
                    if (rdram_s16(rdram, kAddrEquippedSubw) == new_id) {
                        /* Already equipped: stay open, soft decline cue + brief visual pulse */
                        g_equip_already_flash = 0.25f;
                        play_sfx(rdram, ctx, kSfxMenuScroll);
                    } else {
                        rdram_write_s16(rdram, kAddrEquippedSubw, static_cast<int16_t>(new_id));
                        rdram_write_s16(rdram, kAddrSubwLevel, 0);
                        cvl_throwables_reset_cooldown(&g_tw);
                        mark_hud_dirty(rdram, ctx);
                        play_sfx(rdram, ctx, kSfxPickupSubw);
                    }
                }
            }
            if (del_edge || pad_x_edge) {
                if (rdram_s16(rdram, kAddrEquippedSubw) != 0) {
                    rdram_write_s16(rdram, kAddrEquippedSubw, 0);
                    rdram_write_s16(rdram, kAddrSubwLevel, 0);
                    cvl_throwables_reset_cooldown(&g_tw);
                    mark_hud_dirty(rdram, ctx);
                }
                play_sfx(rdram, ctx, kSfxMenuScroll);
            }
            if (rects.valid && lmb_edge) {
                bool handled = false;
                for (int i = 0; i < unlocked_cnt && i < 4; ++i) {
                    if (point_in_rect(mx, my, rects.equip_rows[i])) {
                        g_equip_focus = i;
                        const int new_id = unlocked_ids[i];
                        if (rdram_s16(rdram, kAddrEquippedSubw) == new_id) {
                            g_equip_already_flash = 0.25f;
                            play_sfx(rdram, ctx, kSfxMenuScroll);
                        } else {
                            rdram_write_s16(rdram, kAddrEquippedSubw, static_cast<int16_t>(new_id));
                            rdram_write_s16(rdram, kAddrSubwLevel, 0);
                            cvl_throwables_reset_cooldown(&g_tw);
                            mark_hud_dirty(rdram, ctx);
                            play_sfx(rdram, ctx, kSfxPickupSubw);
                        }
                        handled = true;
                        break;
                    }
                }
                if (!handled && point_in_rect(mx, my, rects.equip_unequip_btn)) {
                    if (rdram_s16(rdram, kAddrEquippedSubw) != 0) {
                        rdram_write_s16(rdram, kAddrEquippedSubw, 0);
                        rdram_write_s16(rdram, kAddrSubwLevel, 0);
                        cvl_throwables_reset_cooldown(&g_tw);
                        mark_hud_dirty(rdram, ctx);
                    }
                    play_sfx(rdram, ctx, kSfxMenuScroll);
                } else if (!handled && (point_in_rect(mx, my, rects.equip_back_btn) ||
                                        !point_in_rect(mx, my, rects.equip_modal))) {
                    close_equip = true;
                }
            }
        }
        if (close_equip) {
            begin_close_equip_menu(rdram, ctx);
        }
    }

    /* Publish unified atomic HUD snapshot (Dark Souls boss bar + Quick 4 bar + Status + Inventory picker) */
    CvlHudSnapshot snap{};
    CvlTwinStickCamera_GetBossHudSnapshot(&snap.boss);

    const uint32_t st_flags = rdram_u32(rdram, kAddrStatusFlags);
    const bool is_poison = (st_flags & 0x08000000u) != 0u;
    const bool is_vampire = (st_flags & 0x04000000u) != 0u;
    snap.status.visible = in_gameplay && (is_poison || is_vampire);
    snap.status.is_poison = is_poison;
    snap.status.is_vampire = is_vampire;
    if (is_vampire && is_poison) {
        std::strncpy(snap.status.label, "VAMPIRE / POISON", sizeof(snap.status.label) - 1);
    } else if (is_vampire) {
        std::strncpy(snap.status.label, "VAMPIRE", sizeof(snap.status.label) - 1);
    } else if (is_poison) {
        std::strncpy(snap.status.label, "POISON", sizeof(snap.status.label) - 1);
    }

    /* Quick 4 bar is strictly gameplay-only (never permanently visible in menus) */
    snap.quick_bar.visible = in_gameplay;
    snap.quick_bar.master_alpha = in_gameplay ? 1.0f : 0.0f;
    snap.quick_bar.use_gamepad_ui = (CvlControls_GetActiveInputDevice() == CVL_INPUT_DEVICE_CONTROLLER);
    snap.quick_bar.has_anchor = CvlTwinStickCamera_GetThrowCardOrthoPos(
        &snap.quick_bar.anchor_ortho_x, &snap.quick_bar.anchor_ortho_y);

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

    /* Throwing weapon cooldown card snapshot (replaces vanilla card_icon + Red Jewel cost) */
    snap.throwable.visible = in_gameplay;
    snap.throwable.subweapon_id = rdram_s16(rdram, kAddrEquippedSubw);
    snap.throwable.level = rdram_s16(rdram, kAddrSubwLevel);
    snap.throwable.cooldown_rem = g_tw.cooldown_rem;
    snap.throwable.cooldown_total = g_tw.cooldown_total;
    snap.throwable.ready_flash = g_tw.ready_flash;
    snap.throwable.has_anchor = snap.quick_bar.has_anchor;
    snap.throwable.anchor_ortho_x = snap.quick_bar.anchor_ortho_x;
    snap.throwable.anchor_ortho_y = snap.quick_bar.anchor_ortho_y;
    snap.throwable.has_hp_anchor = CvlTwinStickCamera_GetHpBarAnchor(
        &snap.throwable.hp_anchor_x, &snap.throwable.hp_anchor_y);

    /* Pause -> EQUIP Throwable Loadout menu snapshot */
    snap.equip_menu.open = g_equip_open.load(std::memory_order_relaxed);
    if (snap.equip_menu.open) {
        snap.equip_menu.panels_ready = are_equip_scrolls_ready(rdram);
        snap.equip_menu.already_flash = g_equip_already_flash;
        int unlocked_ids[4]{};
        const int unlocked_cnt = collect_unlocked_throwables(unlocked_ids);
        snap.equip_menu.entry_count = unlocked_cnt;
        snap.equip_menu.equipped_id = rdram_s16(rdram, kAddrEquippedSubw);
        snap.equip_menu.focused_idx = (unlocked_cnt > 0) ? std::clamp(g_equip_focus, 0, unlocked_cnt - 1) : 0;
        for (int i = 0; i < unlocked_cnt && i < 4; ++i) {
            const CvlThrowableInfo *tinfo = cvl_throwable_info(unlocked_ids[i]);
            if (!tinfo) continue;
            auto &e = snap.equip_menu.entries[i];
            e.subweapon_id = tinfo->id;
            e.unlocked = true;
            e.equipped = (tinfo->id == snap.equip_menu.equipped_id);
            e.cooldown_sec = tinfo->cooldown_sec;
            std::strncpy(e.name, tinfo->name, sizeof(e.name) - 1);
            std::strncpy(e.desc, tinfo->desc, sizeof(e.desc) - 1);
        }
    }

    /* Subtle unlock pickup toast */
    if (g_toast_timer > 0.0f && g_toast_text[0] != '\0') {
        snap.toast.visible = true;
        snap.toast.alpha = std::min(1.0f, g_toast_timer / 0.45f);
        snap.toast.subweapon_id = g_toast_sub_id;
        std::strncpy(snap.toast.text, g_toast_text, sizeof(snap.toast.text) - 1);
    }

    snap.hazard_fade_alpha = CvlTwinStickCamera_GetHazardFadeAlpha();
    CvlHudRenderer_Publish(&snap);
}

/* ---- Recomp Engine Hooks for Throwables, Gem Healing, White Jewel Save, and Pause Menus ---- */

int cvl_hook_item_pickup(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return 0;
    const int item_id = static_cast<int>(static_cast<int32_t>(ctx->r4));
    const int delta = static_cast<int>(static_cast<int32_t>(ctx->r5));

    /* Item 5: Gems restore HP (1/4 for small red jewel, scaling up to full heal) */
    if (item_id >= 2 && item_id <= 6) {
        if (item_id == 4) rdram_write_u8(rdram, kAddrSpecialJewel1, 1u);
        else if (item_id == 5) rdram_write_u8(rdram, kAddrSpecialJewel2, 1u);
        else if (item_id == 6) rdram_write_u8(rdram, kAddrSpecialJewel3, 1u);

        const int heal = cvl_gem_heal_amount(item_id);
        if (heal > 0) {
            const recomp_context saved = *ctx;
            recomp_context c{};
            c.r28 = saved.r28;
            c.r29 = saved.r29;
            c.r4 = static_cast<gpr>(heal);
            c.r5 = 0;
            c.r6 = 0;
            func_80090018(rdram, &c);
            *ctx = saved;
        }
        mark_hud_dirty(rdram, ctx);
        ctx->r2 = static_cast<gpr>(static_cast<int8_t>(delta));
        return 1;
    }

    /* Item 3: Throwable pickup unlocks for Pause -> EQUIP; does NOT auto-equip */
    if (item_id >= 0x0D && item_id <= 0x10) {
        const int sub_id = item_id - 0x0C;
        bool newly_unlocked = false;
        {
            std::lock_guard<std::mutex> lock(g_qs_mutex);
            ensure_init();
            newly_unlocked = cvl_throwables_unlock(&g_tw, sub_id);
            if (newly_unlocked) {
                const CvlThrowableInfo *info = cvl_throwable_info(sub_id);
                snprintf(g_toast_text, sizeof(g_toast_text), "%s acquired - Pause > Equip",
                         info ? info->name : "Subweapon");
                g_toast_sub_id = sub_id;
                g_toast_timer = kToastDurationSec;
                save_to_tag("live");
            }
        }
        if (sub_id == rdram_s16(rdram, kAddrEquippedSubw)) {
            const int16_t lv = rdram_s16(rdram, kAddrSubwLevel);
            if (lv < 2) {
                rdram_write_s16(rdram, kAddrSubwLevel, static_cast<int16_t>(lv + 1));
            }
        }
        play_sfx(rdram, ctx, kSfxPickupSubw);
        mark_hud_dirty(rdram, ctx);
        ctx->r2 = static_cast<gpr>(static_cast<int8_t>(delta));
        return 1;
    }
    return 0;
}

static int handle_item_consume_impl(uint8_t *rdram, recomp_context *ctx, bool is_burst) {
    if (!rdram || !ctx) return 0;
    const int item_id = static_cast<int>(static_cast<int32_t>(ctx->r4));
    const int amount = static_cast<int>(static_cast<int32_t>(ctx->r5));
    if (item_id != 2) {
        return 0; /* Only intercept Red Jewel (subweapon) consumption */
    }
    const int sub_id = static_cast<int>(rdram_s16(rdram, kAddrEquippedSubw));
    bool allowed = false;
    {
        std::lock_guard<std::mutex> lock(g_qs_mutex);
        ensure_init();
        allowed = cvl_throwables_try_throw(&g_tw, sub_id, is_burst);
    }
    ctx->r2 = static_cast<gpr>(allowed ? static_cast<int8_t>(amount) : -1);
    return 1;
}

int cvl_hook_item_consume(uint8_t *rdram, recomp_context *ctx) {
    return handle_item_consume_impl(rdram, ctx, false);
}

int cvl_hook_item_consume_burst(uint8_t *rdram, recomp_context *ctx) {
    return handle_item_consume_impl(rdram, ctx, true);
}

void cvl_hook_white_jewel_save_heal(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    /* Only heal on in-game White Jewel saves (module_id == 3) */
    const uint32_t boot = rdram_u32(rdram, kAddrBootEntryHandle);
    if (!is_valid_va(boot, 0x28u) || rdram_s32(rdram, boot + 0x24u) != 3) {
        return;
    }
    const int16_t hp = rdram_s16(rdram, kAddrPlayerHp);
    if (hp > 0 && hp < kMaxPlayerHp) {
        rdram_write_s16(rdram, kAddrPlayerHp, kMaxPlayerHp);
        const recomp_context saved = *ctx;
        recomp_context c{};
        c.r28 = saved.r28;
        c.r29 = saved.r29;
        c.r4 = static_cast<gpr>(kMaxPlayerHp);
        c.r5 = 0;
        c.r6 = 0;
        func_80090018(rdram, &c);
        *ctx = saved;
        mark_hud_dirty(rdram, ctx);
    }
}

void cvl_hook_pause_patch_main_menu_text(uint8_t *rdram, recomp_context *ctx) {
    (void)ctx;
    if (!rdram) return;
    const uint32_t seg0f = rdram_u32(rdram, kAddrSeg0FBasePtr);
    if (!is_valid_va(seg0f + 0x4A90u, 0x40u)) return;
    static const char *const kMainPauseChoices[3] = { "Item", "Equip", "Quit" };
    write_cvl_choice_string(rdram, seg0f + 0x4A90u, kMainPauseChoices, nullptr, 3);
}

int cvl_hook_pause_main_menu_input(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return 0;
    if (g_equip_open.load(std::memory_order_acquire) ||
        g_equip_closing.load(std::memory_order_acquire) ||
        g_pause_input_guard_frames > 0) {
        return 1; /* Suppress N64 pause input while EQUIP menu is active or animating */
    }
    const uint32_t obj = static_cast<uint32_t>(ctx->r4);
    if (!is_valid_va(obj, 0x38u)) return 0;
    const uint32_t w = rdram_u32(rdram, obj + 0x34u);
    if (!is_valid_va(w, 0x20u)) return 0;
    const int16_t sel = rdram_s16(rdram, w + 0x1Cu);
    const uint16_t edge = rdram_u16(rdram, kAddrEdgeButtons);
    if ((edge & 0x8000u) != 0u && sel == 1) {
        /* Row 1 ("Equip") opens our diegetic 3-scroll Throwable Loadout menu;
         * newly spawned 0x218D scrolls automatically play native 0x265 whoosh. */
        open_equip_menu_native(rdram, ctx, obj, w);
        return 1;
    }
    return 0;
}

void cvl_hook_pause_patch_item_action_menu(uint8_t *rdram, recomp_context *ctx) {
    (void)ctx;
    if (!rdram) return;
    const uint32_t seg0f = rdram_u32(rdram, kAddrSeg0FBasePtr);
    const uint32_t w = static_cast<uint32_t>(ctx->r16);
    if (!is_valid_va(seg0f + 0x3A90u, 0x40u) || !is_valid_va(w, 0x44u)) return;
    const int16_t cannot_use = rdram_s16(rdram, w + 0x40u);
    static const char *const kItemActionChoices[2] = { "Use", "Equip" };
    write_cvl_choice_string(rdram, seg0f + 0x3A90u, kItemActionChoices, nullptr, 2);

    g_disabled_use_active.store(cannot_use != 0, std::memory_order_release);
    g_disabled_use_tb_va.store(rdram_u32(rdram, w + 0x2Cu), std::memory_order_release);

    /* Reset cursor cleanly whenever opening a new item's action menu */
    const uint32_t sel_item = static_cast<uint32_t>(rdram_s16(rdram, w + 0x26u));
    if (sel_item != g_last_item_action_sel) {
        g_last_item_action_sel = sel_item;
        g_item_action_cursor = (cannot_use != 0) ? 1 : 0;
    }
}

void cvl_hook_textbox_apply_disabled_row_pal(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    if (!g_disabled_use_active.load(std::memory_order_acquire)) return;
    const uint32_t tb_va = g_disabled_use_tb_va.load(std::memory_order_acquire);
    if (!is_valid_va(tb_va, 0x40u)) return;
    const uint32_t expected_inner = rdram_u32(rdram, tb_va + 0x38u);
    const uint32_t inner = static_cast<uint32_t>(ctx->r2);
    const uint32_t row_array = static_cast<uint32_t>(ctx->r3);
    if (inner != expected_inner || !is_valid_va(inner, 0x86u) || !is_valid_va(row_array, 0x0Eu)) {
        return;
    }
    const uint32_t total_rows = rdram_u8(rdram, inner + 0x24u);
    uint32_t choice0_rows = rdram_u8(rdram, inner + 0x83u);
    if (choice0_rows == 0u) choice0_rows = 1u;
    if (choice0_rows > total_rows) choice0_rows = total_rows;
    for (uint32_t k = 0u; k < choice0_rows; ++k) {
        const uint32_t entry_va = row_array + k * 0x0Eu;
        if (is_valid_va(entry_va, 0x0Eu)) {
            rdram_write_u16(rdram, entry_va + 0x0Cu, kDisabledGreyRowPal);
        }
    }
}

void cvl_hook_textbox_resolve_tlut(uint8_t *rdram, recomp_context *ctx, uint32_t pal_val) {
    if (!rdram || !ctx) return;
    if ((pal_val & 0xFFFFu) != kDisabledGreyRowPal) return;
    if (!g_disabled_tlut_written) {
        /* 16-entry RGBA5551 disabled-grey TLUT (matches normal CI4 indices 0..5 + outline) */
        static const uint16_t kGreyTlut[16] = {
            0x0000u, /* 0: transparent */
            0x4211u, /* 1: #404040, a=1 */
            0x6319u, /* 2: #606060, a=1 */
            0x8421u, /* 3: #808080, a=1 */
            0xAD6Bu, /* 4: #A8A8A8, a=1 (readable disabled grey) */
            0x0001u, /* 5: #000000, a=1 (black outline/shadow) */
            0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u
        };
        for (uint32_t i = 0u; i < 16u; ++i) {
            rdram_write_u16(rdram, kAddrDisabledGreyTlut + i * 2u, kGreyTlut[i]);
        }
        g_disabled_tlut_written = true;
    }
    ctx->r4 = static_cast<gpr>(static_cast<int32_t>(kAddrDisabledGreyTlut));
}

int cvl_hook_pause_item_action_input(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return 0;
    if (g_picker_open.load(std::memory_order_acquire) || g_pause_input_guard_frames > 0) {
        return 1;
    }
    const uint32_t obj = static_cast<uint32_t>(ctx->r4);
    if (!is_valid_va(obj, 0x38u)) return 0;
    const uint32_t w = rdram_u32(rdram, obj + 0x34u);
    if (!is_valid_va(w, 0x44u)) return 0;

    const int16_t cannot_use = rdram_s16(rdram, w + 0x40u);
    const uint16_t edge = rdram_u16(rdram, kAddrEdgeButtons);
    const uint32_t tb = rdram_u32(rdram, w + 0x2Cu);
    int16_t row = rdram_s16(rdram, w + 0x42u);

    g_disabled_use_active.store(cannot_use != 0, std::memory_order_release);
    g_disabled_use_tb_va.store(tb, std::memory_order_release);

    /* Sync initial row when item is non-usable so vanilla never locks cursor to 0 */
    if (row < 0 || row > 1) row = (cannot_use != 0) ? 1 : 0;

    if (poll_menu_dir(rdram, ctx, 0x0400u)) { /* Down (D-Pad + Analog Stick) */
        if (row != 1) {
            row = 1;
            rdram_write_s16(rdram, w + 0x42u, row);
            set_textbox_cursor(rdram, ctx, tb, row);
        }
        return 1;
    }
    if (poll_menu_dir(rdram, ctx, 0x0800u)) { /* Up (D-Pad + Analog Stick) */
        if (row != 0) {
            row = 0;
            rdram_write_s16(rdram, w + 0x42u, row);
            set_textbox_cursor(rdram, ctx, tb, row);
        }
        return 1;
    }
    if ((edge & 0x8000u) != 0u) { /* A / Confirm */
        if (row == 0) {
            if (cannot_use != 0) {
                play_sfx(rdram, ctx, kSfxMenuScroll);
                return 1;
            }
            /* Usable item: let vanilla execute Use! */
            return 0;
        }
        /* Row 1 ("Equip"): open diegetic Quick Slot 4-slot picker */
        const int item_id = static_cast<int>(rdram_s16(rdram, w + 0x26u));
        if (cvl_quick_slots_is_eligible(item_id) && get_item_count(rdram, item_id) > 0) {
            play_sfx(rdram, ctx, kSfxMenuConfirm);
            CvlQuickSlots_OpenPickerForItem(item_id);
        } else {
            play_sfx(rdram, ctx, kSfxMenuScroll);
        }
        return 1;
    }
    /* B / Cancel falls through cleanly to vanilla st == 10 back handler */
    return 0;
}

} // extern "C"
