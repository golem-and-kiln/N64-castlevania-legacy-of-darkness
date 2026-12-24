#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include "recomp.h"
#include "librecomp_funcs.h"
#undef osVirtualToPhysical_recomp
#undef osUnmapTLBAll_recomp
#undef osAiSetNextBuffer_recomp
#undef osMotorInit_recomp
#include "librecomp/game.hpp"
#include "port/controls.h"
#include "port/hazard_rescue.h"
#include "port/savestate.h"
#include "port/twin_stick_camera.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <span>
#include <vector>

namespace {
struct CvlTlbEntry {
    bool valid = false;
    uint32_t vaddr = 0;
    int32_t even_paddr = -1;
    int32_t odd_paddr = -1;
    uint32_t page_size = 0x1000u;
    std::vector<uint8_t> even_snap;
    std::vector<uint8_t> odd_snap;
};

constexpr size_t kNumTlbEntries = 32;
constexpr uint32_t kTlbRegionBase = 0x00001000u; /* Full N64 kuseg (includes 0x06xxxxxx, 0x0E/0x0F, etc.) */
constexpr uint32_t kTlbRegionEnd  = 0x80000000u;
constexpr uint32_t kPhysRamLimit  = 0x00800000u; /* 8 MB physical RDRAM */

std::mutex g_tlb_mutex;
CvlTlbEntry g_tlb[kNumTlbEntries]{};

static bool ensure_tlb_slice_rw(uint8_t *rdram, uint32_t vbase, uint32_t span) {
    if (!rdram || span == 0u) return false;
    const uint64_t off = static_cast<uint64_t>(vbase) + 0x80000000ull;
    if (off + span > 0x100000000ull) {
        return false;
    }
#ifdef _WIN32
    DWORD old_prot = 0;
    if (!VirtualProtect(rdram + off, span, PAGE_READWRITE, &old_prot)) {
        fprintf(stderr, "[TLB] VirtualProtect(vbase=0x%08X, span=0x%X) failed (err=%lu)\n",
                vbase, span, static_cast<unsigned long>(GetLastError()));
        return false;
    }
#endif
    return true;
}

static bool tlb_paddr_readable(const uint8_t *rdram, int32_t paddr, uint32_t psz) {
    if (!rdram || paddr < 0 || psz == 0u) return false;
    const uint64_t p = static_cast<uint32_t>(paddr);
    if (p + psz <= kPhysRamLimit) return true;
    if (p >= 0x10000000ull && p + psz <= 0x14000000ull) {
#ifdef _WIN32
        MEMORY_BASIC_INFORMATION mbi{};
        if (VirtualQuery(rdram + p, &mbi, sizeof(mbi)) == sizeof(mbi)) {
            const DWORD prot = mbi.Protect & 0xFFu;
            return mbi.State == MEM_COMMIT &&
                   (prot == PAGE_READONLY || prot == PAGE_READWRITE ||
                    prot == PAGE_WRITECOPY || prot == PAGE_EXECUTE_READ ||
                    prot == PAGE_EXECUTE_READWRITE);
        }
#endif
        return false;
    }
    return false;
}

static uint32_t pagemask_to_size(uint32_t pm) {
    const uint32_t psz = (((pm >> 13) & 0xFFFu) + 1u) * 0x1000u;
    if (psz < 0x1000u) return 0x1000u;
    if (psz > 0x1000000u) return 0x1000000u;
    return psz;
}

static inline uint8_t *tlb_va_ptr(uint8_t *rdram, uint32_t vaddr) {
    const uint64_t off = static_cast<uint64_t>(vaddr) + 0x80000000ull;
    return rdram + off;
}

/*
 * Only flush bytes actually modified via the TLB virtual window back to physical RDRAM,
 * so unmapping a shared 4 KB page (e.g. a small 0x0F code overlay followed by active heap
 * blocks on the same page) never overwrites newer physical RDRAM writes with a stale page copy.
 */
static void flush_tlb_page_delta(uint8_t *phys_dst,
                                 const uint8_t *va_src,
                                 std::vector<uint8_t> &snap,
                                 uint32_t psz) {
    if (snap.size() != psz || memcmp(va_src, snap.data(), psz) == 0) {
        return;
    }
    const uint8_t *orig = snap.data();
    for (uint32_t i = 0; i < psz; i++) {
        if (va_src[i] != orig[i]) {
            phys_dst[i] = va_src[i];
        }
    }
}

static void tlb_flush_entry_locked(uint8_t *rdram, size_t idx) {
    CvlTlbEntry &e = g_tlb[idx];
    if (!e.valid || !rdram) {
        e.valid = false;
        return;
    }
    const uint32_t vbase = e.vaddr & ~(e.page_size * 2u - 1u);
    if (vbase >= kTlbRegionBase && (static_cast<uint64_t>(vbase) + static_cast<uint64_t>(e.page_size) * 2ull) <= kTlbRegionEnd) {
        if (e.even_paddr >= 0 && static_cast<uint32_t>(e.even_paddr) + e.page_size <= kPhysRamLimit) {
            flush_tlb_page_delta(rdram + static_cast<uint32_t>(e.even_paddr),
                                 tlb_va_ptr(rdram, vbase), e.even_snap, e.page_size);
        }
        if (e.odd_paddr >= 0 && static_cast<uint32_t>(e.odd_paddr) + e.page_size <= kPhysRamLimit) {
            flush_tlb_page_delta(rdram + static_cast<uint32_t>(e.odd_paddr),
                                 tlb_va_ptr(rdram, vbase + e.page_size), e.odd_snap, e.page_size);
        }
    }
    e.even_snap.clear();
    e.odd_snap.clear();
    e.valid = false;
}
} // namespace

extern "C" {

void osVirtualToPhysical_recomp(uint8_t *rdram, recomp_context *ctx);
void osAiSetNextBuffer_recomp(uint8_t *rdram, recomp_context *ctx);
void osMotorInit_recomp(uint8_t *rdram, recomp_context *ctx);

void cvl_osMotorInit_bridge(uint8_t *rdram, recomp_context *ctx) {
    uint32_t pfs_addr = (uint32_t)ctx->r6; /* a2 = OSPfs *pfs */
    if (CvlControls_IsSaveProbePfsAddr(pfs_addr)) {
        MEM_W(0x00, ctx->r6) = 0;                 /* status = 0 */
        MEM_B(0x65, ctx->r6) = (int8_t)0xFFu;     /* activebank = 0xFF */
        ctx->r2 = 11;                             /* PFS_ERR_DEVICE */
        return;
    }
    osMotorInit_recomp(rdram, ctx);
}

void cvl_osAiSetNextBuffer_bridge(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    uint32_t addr = static_cast<uint32_t>(ctx->r4);
    const int32_t byte_len = static_cast<int32_t>(ctx->r5);
    if (byte_len <= 0 || byte_len > 0x20000) {
        ctx->r2 = 0;
        return;
    }
    if (addr >= 0xA0000000u && addr < 0xA0800000u) {
        addr -= 0x20000000u;
    } else if (addr >= kTlbRegionBase && addr < kTlbRegionEnd) {
        std::lock_guard<std::mutex> lock(g_tlb_mutex);
        bool resolved = false;
        for (size_t i = 0; i < kNumTlbEntries; i++) {
            const CvlTlbEntry &e = g_tlb[i];
            if (!e.valid) continue;
            const uint32_t span = e.page_size * 2u;
            if (addr >= e.vaddr && addr < e.vaddr + span) {
                const uint32_t delta = addr - e.vaddr;
                const int32_t pbase = (delta < e.page_size) ? e.even_paddr : e.odd_paddr;
                if (pbase >= 0) {
                    const uint32_t phys = static_cast<uint32_t>(pbase) + (delta & (e.page_size - 1u));
                    addr = 0x80000000u | phys;
                    resolved = true;
                }
                break;
            }
        }
        if (!resolved) {
            ctx->r2 = 0;
            return;
        }
    }
    if (addr < 0x80000000u || addr >= 0x80800000u ||
        (addr - 0x80000000u) + static_cast<uint32_t>(byte_len) > kPhysRamLimit) {
        ctx->r2 = 0;
        return;
    }
    ctx->r4 = static_cast<gpr>(static_cast<int32_t>(addr));
    osAiSetNextBuffer_recomp(rdram, ctx);
}

void cvl_hook_osMapTLB(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const int32_t index = static_cast<int32_t>(ctx->r4);
    const uint32_t pm = static_cast<uint32_t>(ctx->r5);
    const uint32_t vaddr = static_cast<uint32_t>(ctx->r6);
    const int32_t evenpaddr = static_cast<int32_t>(ctx->r7);
    const int32_t oddpaddr = MEM_W(0x10, ctx->r29);

    if (index < 0 || index >= static_cast<int32_t>(kNumTlbEntries)) {
        return;
    }

    std::lock_guard<std::mutex> lock(g_tlb_mutex);
    tlb_flush_entry_locked(rdram, static_cast<size_t>(index));

    const uint32_t psz = pagemask_to_size(pm);
    const uint32_t span = psz * 2u;
    const uint32_t vbase = vaddr & ~(span - 1u);
    if (vbase < kTlbRegionBase || (static_cast<uint64_t>(vbase) + span) > kTlbRegionEnd) {
        return;
    }
    if (!ensure_tlb_slice_rw(rdram, vbase, span)) {
        return;
    }

    CvlTlbEntry &entry = g_tlb[index];
    entry.valid = true;
    entry.vaddr = vbase;
    entry.even_paddr = evenpaddr;
    entry.odd_paddr = oddpaddr;
    entry.page_size = psz;
    entry.even_snap.clear();
    entry.odd_snap.clear();

    if (tlb_paddr_readable(rdram, evenpaddr, psz)) {
        uint8_t *dst = tlb_va_ptr(rdram, vbase);
        memcpy(dst, rdram + static_cast<uint32_t>(evenpaddr), psz);
        if (static_cast<uint32_t>(evenpaddr) + psz <= kPhysRamLimit) {
            entry.even_snap.assign(dst, dst + psz);
        }
    }
    if (tlb_paddr_readable(rdram, oddpaddr, psz)) {
        uint8_t *dst = tlb_va_ptr(rdram, vbase + psz);
        memcpy(dst, rdram + static_cast<uint32_t>(oddpaddr), psz);
        if (static_cast<uint32_t>(oddpaddr) + psz <= kPhysRamLimit) {
            entry.odd_snap.assign(dst, dst + psz);
        }
    }
}

void cvl_hook_osUnmapTLB(uint8_t *rdram, recomp_context *ctx) {
    if (!ctx) return;
    const int32_t index = static_cast<int32_t>(ctx->r4);
    if (index < 0 || index >= static_cast<int32_t>(kNumTlbEntries)) {
        return;
    }
    std::lock_guard<std::mutex> lock(g_tlb_mutex);
    tlb_flush_entry_locked(rdram, static_cast<size_t>(index));
}

void cvl_osUnmapTLBAll_bridge(uint8_t *rdram, recomp_context *ctx) {
    {
        std::lock_guard<std::mutex> lock(g_tlb_mutex);
        for (size_t i = 0; i < kNumTlbEntries; i++) {
            tlb_flush_entry_locked(rdram, i);
        }
    }
    osUnmapTLBAll_recomp(rdram, ctx);
}

void cvl_osVirtualToPhysical_bridge(uint8_t *rdram, recomp_context *ctx) {
    if (ctx) {
        const uint32_t vaddr = static_cast<uint32_t>(ctx->r4);
        /* Pass active 0x0E/0x0F TLB overlay code addresses through raw so callers that compute
         * 0x80000000 + osVirtualToPhysical(fn) land on the registered 0x8E/0x8F mirror aliases. */
        if ((vaddr & 0xFE000000u) == 0x0E000000u && cvl_is_recomp_func_loaded(vaddr)) {
            ctx->r2 = static_cast<gpr>(static_cast<int32_t>(vaddr));
            return;
        }
        if (vaddr >= kTlbRegionBase && vaddr < kTlbRegionEnd) {
            std::lock_guard<std::mutex> lock(g_tlb_mutex);
            for (size_t i = 0; i < kNumTlbEntries; i++) {
                const CvlTlbEntry &e = g_tlb[i];
                if (!e.valid) continue;
                const uint32_t span = e.page_size * 2u;
                if (vaddr >= e.vaddr && vaddr < e.vaddr + span) {
                    const uint32_t delta = vaddr - e.vaddr;
                    const int32_t pbase = (delta < e.page_size) ? e.even_paddr : e.odd_paddr;
                    if (pbase >= 0) {
                        const uint32_t phys = static_cast<uint32_t>(pbase) + (delta & (e.page_size - 1u));
                        ctx->r2 = static_cast<gpr>(static_cast<int32_t>(phys));
                        return;
                    }
                }
            }
            ctx->r2 = static_cast<gpr>(-1);
            return;
        }
    }
    osVirtualToPhysical_recomp(rdram, ctx);
}

extern "C" void CvlQuickSlots_Tick(uint8_t *rdram, recomp_context *ctx);
extern "C" float cvl_host_get_fov(void);
extern "C" bool CvlMenuMouse_IsMenuOrPauseCameraActive(const uint8_t *rdram);

static std::atomic<float> g_eff_cam_fovy{60.0f};
static std::atomic<float> g_eff_cam_znear{2.0f};

extern "C" void cvl_get_effective_camera_frustum(float *out_fovy_deg, float *out_znear) {
    if (out_fovy_deg) *out_fovy_deg = g_eff_cam_fovy.load(std::memory_order_relaxed);
    if (out_znear)    *out_znear    = g_eff_cam_znear.load(std::memory_order_relaxed);
}

extern "C" void cvl_hook_gu_perspective_fov(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;

    /* Gameplay-only FOV gating: never distort title, options, pause, or UI 3D preview cameras */
    if (CvlMenuMouse_IsMenuOrPauseCameraActive(rdram)) {
        return;
    }
    /* Skip UI/Pause 3D preview cameras (gStaticData_1626 @ 0x801927B8, gStaticData_1627 @ 0x801927BC).
     * At call site func_8000CE54, $a1 (ctx->r5) == cam_node + 0x28. */
    const uint32_t cam_node = static_cast<uint32_t>(ctx->r5) - 0x28u;
    uint32_t ui_cam_6 = 0u, ui_cam_7 = 0u;
    std::memcpy(&ui_cam_6, &rdram[0x001927B8u], sizeof(ui_cam_6));
    std::memcpy(&ui_cam_7, &rdram[0x001927BCu], sizeof(ui_cam_7));
    if ((ui_cam_6 != 0u && cam_node == ui_cam_6) ||
        (ui_cam_7 != 0u && cam_node == ui_cam_7)) {
        return;
    }

    const uint32_t raw_bits = static_cast<uint32_t>(ctx->r6);
    float orig_fov = 0.0f;
    std::memcpy(&orig_fov, &raw_bits, sizeof(orig_fov));
    float eff_fov = orig_fov;

    const float user_fov = cvl_host_get_fov();
    if (std::fabs(user_fov - 60.0f) >= 0.05f &&
        std::isfinite(orig_fov) && orig_fov >= 15.0f && orig_fov <= 110.0f) {
        eff_fov = std::clamp(orig_fov * (user_fov / 60.0f), 15.0f, 125.0f);
        uint32_t out_bits = 0u;
        std::memcpy(&out_bits, &eff_fov, sizeof(out_bits));
        ctx->r6 = static_cast<int32_t>(out_bits);
    }

    const uint32_t near_bits = static_cast<uint32_t>(MEM_W(0x10, ctx->r29));
    float near_val = 0.0f;
    std::memcpy(&near_val, &near_bits, sizeof(near_val));
    float eff_near = near_val;
    const bool fp_active = CvlTwinStickCamera_IsFirstPersonActive();

    /* FOV-compensated near clip plane: shrink znear proportionally when widening FOV
     * so the near-plane rectangle stays compact and does not slice through walls. */
    if (std::isfinite(orig_fov) && std::isfinite(eff_fov) &&
        eff_fov > orig_fov + 0.05f &&
        std::isfinite(near_val) && near_val > 0.5f && near_val <= 32.0f) {
        constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
        const float tan_orig = std::tan(orig_fov * 0.5f * kDegToRad);
        const float tan_eff  = std::tan(eff_fov  * 0.5f * kDegToRad);
        if (tan_eff > 1e-4f) {
            const float min_safe_near = fp_active ? 0.65f : 1.0f;
            eff_near = std::clamp(near_val * (tan_orig / tan_eff), min_safe_near, near_val);
            uint32_t out_near_bits = 0u;
            std::memcpy(&out_near_bits, &eff_near, sizeof(out_near_bits));
            MEM_W(0x10, ctx->r29) = static_cast<int32_t>(out_near_bits);
        }
    }

    if (fp_active && std::isfinite(eff_near) && eff_near > 0.65f) {
        eff_near = 0.65f;
        uint32_t fp_bits = 0u;
        std::memcpy(&fp_bits, &eff_near, sizeof(fp_bits));
        MEM_W(0x10, ctx->r29) = static_cast<int32_t>(fp_bits);
    }

    if (std::isfinite(eff_fov) && eff_fov >= 15.0f && eff_fov <= 125.0f) {
        g_eff_cam_fovy.store(eff_fov, std::memory_order_relaxed);
    }
    if (std::isfinite(eff_near) && eff_near >= 0.5f && eff_near <= 32.0f) {
        g_eff_cam_znear.store(eff_near, std::memory_order_relaxed);
    }
}

void cvl_hook_poll_savestate(uint8_t *rdram, recomp_context *ctx) {
    if (rdram) {
        static int s_ep_frames = 0;
        static bool s_ep_skipped = false;
        uint32_t gsm_addr = 0u;
        memcpy(&gsm_addr, rdram + 0x0C1520u, sizeof(gsm_addr));
        if (gsm_addr >= 0x80000000u && gsm_addr <= 0x807FFF00u) {
            const uint32_t gsm_phys = gsm_addr & 0x1FFFFFFFu;
            int32_t cur_gs = 0;
            memcpy(&cur_gs, rdram + gsm_phys + 0x24u, sizeof(cur_gs));
            if (cur_gs == 12) {
                if (!s_ep_skipped) {
                    s_ep_frames++;
                    if (s_ep_frames >= 12) {
                        const int32_t next_gs = -5;
                        const uint16_t delay = 1u;
                        memcpy(rdram + gsm_phys + 0x24u, &next_gs, sizeof(next_gs));
                        memcpy(rdram + ((gsm_phys + 0x06u) ^ 2u), &delay, sizeof(delay));
                        s_ep_skipped = true;
                        s_ep_frames = 0;
                        fprintf(stderr,
                                "[Boot] Skipped N64 Expansion Pak selector (gs=12 -> -5); RT64 renders native PC resolution on centered base path\n");
                    }
                }
            } else {
                s_ep_frames = 0;
            }
        }
    }
    CvlSaveState_PollPending(rdram, ctx ? static_cast<uint32_t>(ctx->r29) : 0u);
    CvlQuickSlots_Tick(rdram, ctx);
}

void cvl_hook_force_standard_fb(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx || ctx->r16 == 0) return;
    MEM_H(0x34, ctx->r16) = 0;
    ctx->r24 = 0;
}

void cvl_hook_expand_scene_pools(recomp_context *ctx) {
    if (!ctx) return;
    if (static_cast<uint32_t>(ctx->r4) < 0x2A0u) {
        ctx->r4 = 0x2A0;
    }
    if (static_cast<uint32_t>(ctx->r5) < 0x480u) {
        ctx->r5 = 0x480;
    }
}

void cvl_hook_clear_crt_overscan_scissor(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx || ctx->r16 == 0) return;
    const int16_t w = static_cast<int16_t>(MEM_H(0x4C, ctx->r16));
    const int16_t h = static_cast<int16_t>(MEM_H(0x4E, ctx->r16));
    if (w > 0 && w <= 640 && h > 0 && h <= 480) {
        MEM_H(0x50, ctx->r16) = 0;
        MEM_H(0x52, ctx->r16) = 0;
        MEM_H(0x54, ctx->r16) = w;
        MEM_H(0x56, ctx->r16) = h;
    }
}

void cvl_hook_clamp_scissor_rect(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx || ctx->r5 == 0) return;
    const int16_t w = static_cast<int16_t>(MEM_H(0x4C, ctx->r5));
    const int16_t h = static_cast<int16_t>(MEM_H(0x4E, ctx->r5));
    if (w <= 0 || w > 640 || h <= 0 || h > 480) return;

    const int16_t ulx = static_cast<int16_t>(MEM_H(0x50, ctx->r5));
    const int16_t uly = static_cast<int16_t>(MEM_H(0x52, ctx->r5));
    const int16_t lrx = static_cast<int16_t>(MEM_H(0x54, ctx->r5));
    const int16_t lry = static_cast<int16_t>(MEM_H(0x56, ctx->r5));

    const int16_t c_ulx = std::clamp<int16_t>(ulx, 0, static_cast<int16_t>(w - 1));
    const int16_t c_uly = std::clamp<int16_t>(uly, 0, static_cast<int16_t>(h - 1));
    const int16_t c_lrx = std::clamp<int16_t>(lrx, static_cast<int16_t>(c_ulx + 1), w);
    const int16_t c_lry = std::clamp<int16_t>(lry, static_cast<int16_t>(c_uly + 1), h);

    if (c_ulx != ulx) MEM_H(0x50, ctx->r5) = c_ulx;
    if (c_uly != uly) MEM_H(0x52, ctx->r5) = c_uly;
    if (c_lrx != lrx) MEM_H(0x54, ctx->r5) = c_lrx;
    if (c_lry != lry) MEM_H(0x56, ctx->r5) = c_lry;
}

void cvl_hook_d_to_ll(recomp_context *ctx) {
    if (!ctx) return;
    const int64_t v = static_cast<int64_t>(ctx->f12.d);
    ctx->r2 = static_cast<gpr>(static_cast<int32_t>(static_cast<uint32_t>(static_cast<uint64_t>(v) >> 32)));
    ctx->r3 = static_cast<gpr>(static_cast<int32_t>(static_cast<uint32_t>(v)));
}

void cvl_hook_f_to_ll(recomp_context *ctx) {
    if (!ctx) return;
    const int64_t v = static_cast<int64_t>(ctx->f12.fl);
    ctx->r2 = static_cast<gpr>(static_cast<int32_t>(static_cast<uint32_t>(static_cast<uint64_t>(v) >> 32)));
    ctx->r3 = static_cast<gpr>(static_cast<int32_t>(static_cast<uint32_t>(v)));
}

void cvl_hook_d_to_ull(recomp_context *ctx) {
    if (!ctx) return;
    const double d = ctx->f12.d;
    const uint64_t v = (std::isnan(d) || d < 0.0) ? 0ULL : static_cast<uint64_t>(d);
    ctx->r2 = static_cast<gpr>(static_cast<int32_t>(static_cast<uint32_t>(v >> 32)));
    ctx->r3 = static_cast<gpr>(static_cast<int32_t>(static_cast<uint32_t>(v)));
}

void cvl_hook_f_to_ull(recomp_context *ctx) {
    if (!ctx) return;
    const float f = ctx->f12.fl;
    const uint64_t v = (std::isnan(f) || f < 0.0f) ? 0ULL : static_cast<uint64_t>(f);
    ctx->r2 = static_cast<gpr>(static_cast<int32_t>(static_cast<uint32_t>(v >> 32)));
    ctx->r3 = static_cast<gpr>(static_cast<int32_t>(static_cast<uint32_t>(v)));
}

float cvl_get_widescreen_x_scale(void);

void cvl_hook_intro_black_curtain(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    /* Clear Z_CMP | Z_UPD (0x30) on the intro black curtain pre-render DL
     * at 0x800B5BC0 (0xE200001C 0xC8112230 -> 0xC8112200) so near 3D bridge
     * geometry cannot poke through the bottom-left edge of the black screen
     * during the scrolling story text. */
    const gpr dl_addr = static_cast<gpr>(static_cast<int32_t>(0x800B5BC0u));
    const uint32_t w_hi = static_cast<uint32_t>(MEM_W(0x10, dl_addr));
    const uint32_t w_lo = static_cast<uint32_t>(MEM_W(0x14, dl_addr));
    if (w_hi == 0xE200001Cu && (w_lo & 0x00000030u) != 0u) {
        MEM_W(0x14, dl_addr) = static_cast<int32_t>(w_lo & ~0x00000030u);
    }
    /* Widen the curtain quad scale ($f20, vanilla 10.0f) once for widescreen.
     * Guard < 15.0f because the caller loops s2 = 0, 1 reusing callee-saved $f20. */
    if (ctx->f20.fl > 0.0f && ctx->f20.fl < 15.0f) {
        const float ws = std::max(cvl_get_widescreen_x_scale(), 1.0f);
        ctx->f20.fl *= ws * 1.5f;
    }
}

void func_8008FF84(uint8_t *rdram, recomp_context *ctx);

void cvl_hook_unlock_all_characters(uint8_t *rdram, recomp_context *ctx) {
    (void)ctx;
    if (!rdram) return;
    /* Unlock all 4 playable characters from the start (Reinhardt 0x8000 |
     * Henry 0x10000 | Carrie 0x200000) without forcing Hard Mode / Alt Costumes. */
    const gpr unlock_va = static_cast<gpr>(static_cast<int32_t>(0x801CAB18u));
    const uint32_t flags = static_cast<uint32_t>(MEM_W(0, unlock_va));
    MEM_W(0, unlock_va) = static_cast<int32_t>(flags | 0x00218000u);
}

void cvl_hook_player_block_hit(uint8_t *rdram, recomp_context *ctx) {
    auto valid_kseg0 = [](uint32_t va, uint32_t size) -> bool {
        return va >= 0x80000000u && (va - 0x80000000u) <= (0x00800000u - size);
    };
    if (!rdram || !ctx ||
        CvlControls_IsMenuMode() ||
        CvlTwinStickCamera_IsOverlayOpen()) {
        return;
    }

    const uint32_t player_obj = static_cast<uint32_t>(ctx->r4);
    if (!valid_kseg0(player_obj, 0x38u)) return;
    const gpr player_obj_gpr = static_cast<gpr>(static_cast<int32_t>(player_obj));
    if ((MEM_HU(0x02, player_obj_gpr) & 0x1000u) == 0u) return;
    const uint8_t action_state = MEM_BU(0x09, player_obj_gpr);

    const uint32_t player_data = static_cast<uint32_t>(
        MEM_W(0x34, static_cast<gpr>(static_cast<int32_t>(player_obj))));
    if (!valid_kseg0(player_data, 0x120u)) return;

    const uint32_t hurtbox = static_cast<uint32_t>(
        MEM_W(0x04, static_cast<gpr>(static_cast<int32_t>(player_data))));
    if (!valid_kseg0(hurtbox, 0x68u)) return;

    const uint32_t hit_mask = static_cast<uint32_t>(
        MEM_W(0x4C, static_cast<gpr>(static_cast<int32_t>(hurtbox))));
    if ((hit_mask & 0x7u) == 0u) return;

    const int16_t raw_dmg = static_cast<int16_t>(
        MEM_H(0x4A, static_cast<gpr>(static_cast<int32_t>(hurtbox))));
    if (raw_dmg >= CVL_HAZARD_INSTANT_KILL_DMG_THRESHOLD) {
        MEM_W(0x4C, static_cast<gpr>(static_cast<int32_t>(hurtbox))) =
            static_cast<int32_t>(hit_mask & ~7u);
        (void)CvlTwinStickCamera_TryHazardRescueFromHitbox(rdram, ctx, player_obj);
        return;
    }

    const bool slide_inv = CvlTwinStickCamera_IsSlideInvincible();
    const bool blocking = CvlControls_IsBlockHeld();
    if (!slide_inv && !blocking) {
        return;
    }

    if (slide_inv) {
        MEM_W(0x4C, static_cast<gpr>(static_cast<int32_t>(hurtbox))) =
            static_cast<int32_t>(hit_mask & ~7u);
        return;
    }

    if (action_state != 1u && action_state != 10u) return;

    const int16_t inv_timer = static_cast<int16_t>(
        MEM_H(0xF6, static_cast<gpr>(static_cast<int32_t>(player_data))));
    const uint32_t pflags = static_cast<uint32_t>(
        MEM_W(0x00, static_cast<gpr>(static_cast<int32_t>(player_data))));
    if (inv_timer > 0 || (pflags & 0x20000000u) != 0u) return;

    const bool is_man_beast =
        (static_cast<int16_t>(MEM_H(0, static_cast<gpr>(static_cast<int32_t>(0x801CAB36u)))) == 4);
    const int16_t blocked_dmg = CvlControls_ComputeBlockedDamage(raw_dmg, is_man_beast);
    if (blocked_dmg > 0) {
        recomp_context sub_ctx = *ctx;
        sub_ctx.r4 = static_cast<gpr>(blocked_dmg);
        sub_ctx.r5 = 0;
        func_8008FF84(rdram, &sub_ctx);
    }

    MEM_H(0xF6, static_cast<gpr>(static_cast<int32_t>(player_data))) = 18;
    MEM_W(0x00, static_cast<gpr>(static_cast<int32_t>(player_data))) =
        static_cast<int32_t>(pflags | 0x20000000u);

    uint32_t col = static_cast<uint32_t>(
        MEM_W(0x64, static_cast<gpr>(static_cast<int32_t>(hurtbox))));
    for (int i = 0; i < 3 && valid_kseg0(col, 0x38u); i++) {
        const gpr col_gpr = static_cast<gpr>(static_cast<int32_t>(col));
        const int16_t cflags = static_cast<int16_t>(MEM_H(0x00, col_gpr));
        MEM_H(0x00, col_gpr) = static_cast<int16_t>(cflags | 0x0400);
        col = static_cast<uint32_t>(MEM_W(0x34, col_gpr));
    }

    MEM_W(0x4C, static_cast<gpr>(static_cast<int32_t>(hurtbox))) =
        static_cast<int32_t>(hit_mask & ~7u);
    CvlControls_SetRumble(0, 0.35f, 0.55f, 90u);
}

void cvl_hook_cornell_revert_check(uint8_t *rdram, recomp_context *ctx) {
    (void)ctx;
    if (!rdram) return;

    auto valid_kseg0 = [](uint32_t va, uint32_t size) -> bool {
        return va >= 0x80000000u && (va - 0x80000000u) <= (0x00800000u - size);
    };

    const int16_t char_id = static_cast<int16_t>(MEM_H(0, static_cast<gpr>(static_cast<int32_t>(0x801CAB34u))));
    const int16_t char_form = static_cast<int16_t>(MEM_H(0, static_cast<gpr>(static_cast<int32_t>(0x801CAB36u))));
    if (char_id != 2 || char_form != 4) return;

    if (static_cast<int16_t>(MEM_H(0, static_cast<gpr>(static_cast<int32_t>(0x801CAE0Eu)))) != 0) return;
    if ((static_cast<uint32_t>(MEM_W(0, static_cast<gpr>(static_cast<int32_t>(0x801CAE90u)))) & 0x31u) != 0u) return;
    if (CvlControls_IsMenuMode() || CvlTwinStickCamera_IsOverlayOpen()) return;

    const uint32_t player_obj = static_cast<uint32_t>(MEM_W(0, static_cast<gpr>(static_cast<int32_t>(0x801CAC1Cu))));
    const uint32_t player_subdata = static_cast<uint32_t>(MEM_W(0, static_cast<gpr>(static_cast<int32_t>(0x801CAC28u))));
    if (!valid_kseg0(player_obj, 0x38u) || !valid_kseg0(player_subdata, 0x10u)) return;
    const gpr player_obj_gpr = static_cast<gpr>(static_cast<int32_t>(player_obj));
    if ((MEM_HU(0x02, player_obj_gpr) & 0x1000u) == 0u) return;
    const uint8_t action_state = MEM_BU(0x09, player_obj_gpr);
    if (action_state == 0u || action_state == 2u) return;

    const gpr sub_gpr = static_cast<gpr>(static_cast<int32_t>(player_subdata));
    const uint32_t sub_flags = static_cast<uint32_t>(MEM_W(0x00, sub_gpr));
    if ((sub_flags & 0x01800000u) != 0u) return;

    const uint16_t pad_enabled = static_cast<uint16_t>(MEM_HU(0, static_cast<gpr>(static_cast<int32_t>(0x800F35F4u))));
    const uint16_t pad_pressed = static_cast<uint16_t>(MEM_HU(0, static_cast<gpr>(static_cast<int32_t>(0x800F35F8u))));
    if (pad_enabled == 0u || (pad_pressed & CVL_N64_L) == 0u) return;

    MEM_W(0x00, sub_gpr) = static_cast<int32_t>(sub_flags | 0x01000000u);
}

namespace {

struct BlockJointTarget {
    int16_t rx, ry, rz;
};

struct BlockCharPose {
    float hip_drop;
    BlockJointTarget torso;
    BlockJointTarget head;
    BlockJointTarget l_upper_arm, l_forearm, l_hand;
    BlockJointTarget r_upper_arm, r_forearm, r_hand;
    BlockJointTarget l_thigh, l_shin, l_foot;
    BlockJointTarget r_thigh, r_shin, r_foot;
    bool has_cape;
    BlockJointTarget cape;
    bool has_coat;
    BlockJointTarget coat;
    bool has_skirts;
    BlockJointTarget skirt_main, skirt_l, skirt_r;
};

static inline BlockJointTarget bp_deg(float rx, float ry, float rz) {
    return {
        CvlControls_DegToS16Angle(rx),
        CvlControls_DegToS16Angle(ry),
        CvlControls_DegToS16Angle(rz),
    };
}

static const BlockCharPose &get_char_block_pose(int16_t char_id) {
    static const BlockCharPose kPoses[4] = {
        /* 0: Reinhardt Schneider (+ Boxing Guard: Right over Left) */
        {
            14.5f,
            bp_deg(0.0f, 0.0f, 194.0f),
            bp_deg(0.0f, 0.0f, 72.0f),
            bp_deg(-5.0f, 13.0f, 115.0f),  bp_deg(0.0f, 61.0f, -155.0f),  bp_deg(0.0f, 0.0f, 0.0f),
            bp_deg(-4.0f, -32.0f, 97.0f),  bp_deg(0.0f, -10.0f, -76.0f),  bp_deg(0.0f, 0.0f, 0.0f),
            bp_deg(10.0f, -24.0f, -40.0f), bp_deg(0.0f, 10.0f, 74.0f),    bp_deg(0.0f, 14.0f, -131.0f),
            bp_deg(-10.0f, 26.0f, -37.0f), bp_deg(0.0f, -12.0f, 72.0f),   bp_deg(0.0f, -14.0f, -132.0f),
            true,  bp_deg(0.0f, 0.0f, -14.0f),
            false, {0, 0, 0},
            false, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
        },
        /* 1: Carrie Fernandez (X Crossed Guard: Left over Right) */
        {
            8.2f,
            bp_deg(0.0f, 0.0f, 192.0f),
            bp_deg(0.0f, 0.0f, 74.0f),
            bp_deg(-6.0f, 20.0f, 84.0f),   bp_deg(0.0f, 49.0f, -60.0f),   bp_deg(8.0f, 10.0f, -6.0f),
            bp_deg(6.0f, -18.0f, 98.0f),   bp_deg(0.0f, -55.0f, -125.0f), bp_deg(-8.0f, -10.0f, -6.0f),
            bp_deg(8.0f, -20.0f, -36.0f),  bp_deg(0.0f, 8.0f, 68.0f),     bp_deg(0.0f, 12.0f, -131.0f),
            bp_deg(-8.0f, 22.0f, -33.0f),  bp_deg(0.0f, -10.0f, 66.0f),   bp_deg(0.0f, -12.0f, -132.0f),
            false, {0, 0, 0},
            false, {0, 0, 0},
            true,  bp_deg(0.0f, 0.0f, -18.0f), bp_deg(0.0f, -24.0f, -16.0f), bp_deg(0.0f, 24.0f, -16.0f),
        },
        /* 2: Cornell (X Crossed Guard: Right over Left) */
        {
            14.5f,
            bp_deg(0.0f, 0.0f, 194.0f),
            bp_deg(0.0f, 0.0f, 72.0f),
            bp_deg(-12.0f, 19.0f, 95.0f),  bp_deg(0.0f, 59.0f, -138.0f),  bp_deg(8.0f, 10.0f, -6.0f),
            bp_deg(11.0f, -19.0f, 83.0f),  bp_deg(0.0f, -56.0f, -61.0f),  bp_deg(-8.0f, -10.0f, -6.0f),
            bp_deg(10.0f, -24.0f, -40.0f), bp_deg(0.0f, 10.0f, 74.0f),    bp_deg(0.0f, 14.0f, -131.0f),
            bp_deg(-10.0f, 26.0f, -37.0f), bp_deg(0.0f, -12.0f, 72.0f),   bp_deg(0.0f, -14.0f, -132.0f),
            false, {0, 0, 0},
            false, {0, 0, 0},
            false, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
        },
        /* 3: Henry Oldrey (+ Boxing Guard: Left over Right) */
        {
            14.5f,
            bp_deg(0.0f, 0.0f, 194.0f),
            bp_deg(0.0f, 0.0f, 72.0f),
            bp_deg(4.0f, 32.0f, 97.0f),    bp_deg(0.0f, 10.0f, -76.0f),   bp_deg(0.0f, 0.0f, 0.0f),
            bp_deg(5.0f, -13.0f, 115.0f),  bp_deg(0.0f, -61.0f, -155.0f), bp_deg(0.0f, 0.0f, 0.0f),
            bp_deg(10.0f, -24.0f, -40.0f), bp_deg(0.0f, 10.0f, 74.0f),    bp_deg(0.0f, 14.0f, -131.0f),
            bp_deg(-10.0f, 26.0f, -37.0f), bp_deg(0.0f, -12.0f, 72.0f),   bp_deg(0.0f, -14.0f, -132.0f),
            false, {0, 0, 0},
            true,  bp_deg(0.0f, 0.0f, -12.0f),
            false, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
        },
    };
    return kPoses[(char_id >= 0 && char_id < 4) ? char_id : 0];
}

struct BlockPoseSlot {
    uint32_t node_va = 0u;
    int16_t saved_base[3]{};
    int16_t last_written[3]{};
    bool valid = false;
};

constexpr int kMaxBlockPoseSlots = 18;
uint32_t g_bp_pelvis_va = 0u;
float g_bp_blend = 0.0f;
float g_bp_move_blend = 0.0f;
float g_bp_prev_dy = 0.0f;
float g_bp_prev_y = 0.0f;
BlockPoseSlot g_bp_slots[kMaxBlockPoseSlots]{};
BlockPoseSlot g_dodge_torso_slot{};

void reset_block_pose_state() {
    g_bp_pelvis_va = 0u;
    g_bp_blend = 0.0f;
    g_bp_move_blend = 0.0f;
    g_bp_prev_dy = 0.0f;
    g_bp_prev_y = 0.0f;
    for (int i = 0; i < kMaxBlockPoseSlots; i++) {
        g_bp_slots[i] = BlockPoseSlot{};
    }
    g_dodge_torso_slot = BlockPoseSlot{};
}

bool any_block_slot_valid() {
    for (int i = 0; i < kMaxBlockPoseSlots; i++) {
        if (g_bp_slots[i].valid) return true;
    }
    return false;
}

} // namespace

static uint32_t g_fp_hidden_nodes[32] = {};
static int g_fp_hidden_count = 0;
static float g_fp_arm_blend = 0.0f;
static float g_fp_bob_phase = 0.0f;
static BlockPoseSlot g_fp_arm_slots[6] = {};
static BlockPoseSlot g_fp_atk_slots[2] = {};

extern "C" int cvl_hook_fp_should_skip_node(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    if (!ctx || !CvlTwinStickCamera_IsFirstPersonActive() || g_fp_hidden_count <= 0) {
        return 0;
    }
    const uint32_t node_va = static_cast<uint32_t>(ctx->r4);
    for (int i = 0; i < g_fp_hidden_count; i++) {
        if (g_fp_hidden_nodes[i] == node_va) {
            return 1;
        }
    }
    return 0;
}

void cvl_hook_apply_block_pose(uint8_t *rdram, recomp_context *ctx) {
    (void)ctx;
    if (!rdram) return;

    auto valid_kseg0 = [](uint32_t va, uint32_t size) -> bool {
        return va >= 0x80000000u && (va - 0x80000000u) <= (0x00800000u - size);
    };
    auto read_u32 = [&](uint32_t va) -> uint32_t {
        if (!valid_kseg0(va, 4u)) return 0u;
        return static_cast<uint32_t>(MEM_W(0, static_cast<gpr>(static_cast<int32_t>(va))));
    };
    auto fig_child = [&](uint32_t fig_va) -> uint32_t {
        return valid_kseg0(fig_va, 0xB8u) ? read_u32(fig_va + 0x14u) : 0u;
    };
    auto fig_sibling = [&](uint32_t fig_va) -> uint32_t {
        return valid_kseg0(fig_va, 0xB8u) ? read_u32(fig_va + 0x10u) : 0u;
    };

    const uint32_t player_obj = read_u32(0x801CAC1Cu);
    const uint32_t player_fig = read_u32(0x801CAC20u);
    if (!valid_kseg0(player_obj, 0x38u) || !valid_kseg0(player_fig, 0xB8u)) {
        reset_block_pose_state();
        g_fp_hidden_count = 0;
        g_fp_arm_blend = 0.0f;
        for (int i = 0; i < 6; i++) g_fp_arm_slots[i].valid = false;
        for (int i = 0; i < 2; i++) g_fp_atk_slots[i].valid = false;
        return;
    }

    const uint32_t pelvis = fig_child(player_fig);
    if (!valid_kseg0(pelvis, 0xB8u)) {
        reset_block_pose_state();
        g_fp_hidden_count = 0;
        g_fp_arm_blend = 0.0f;
        for (int i = 0; i < 6; i++) g_fp_arm_slots[i].valid = false;
        for (int i = 0; i < 2; i++) g_fp_atk_slots[i].valid = false;
        return;
    }

    if (pelvis != g_bp_pelvis_va) {
        reset_block_pose_state();
        g_bp_pelvis_va = pelvis;
        g_fp_hidden_count = 0;
        g_fp_arm_blend = 0.0f;
        for (int i = 0; i < 6; i++) g_fp_arm_slots[i].valid = false;
        for (int i = 0; i < 2; i++) g_fp_atk_slots[i].valid = false;
    }

    const gpr player_obj_gpr = static_cast<gpr>(static_cast<int32_t>(player_obj));
    const uint16_t player_obj_flags = static_cast<uint16_t>(MEM_HU(0x02, player_obj_gpr));
    const uint8_t action_state = MEM_BU(0x09, player_obj_gpr);
    const int16_t pause_mode = static_cast<int16_t>(MEM_H(0, static_cast<gpr>(static_cast<int32_t>(0x801CAE0Eu))));
    const uint32_t cutscene_mask = read_u32(0x801CAE90u);
    const int16_t char_id = static_cast<int16_t>(MEM_H(0, static_cast<gpr>(static_cast<int32_t>(0x801CAB34u))));
    const int16_t char_form = static_cast<int16_t>(MEM_H(0, static_cast<gpr>(static_cast<int32_t>(0x801CAB36u))));

    const bool fp_active = CvlTwinStickCamera_IsFirstPersonActive();
    if (fp_active) {
        const uint32_t torso_fp = fig_child(pelvis);
        const uint32_t head_fp = fig_child(torso_fp);
        const uint32_t l_uarm_fp = fig_sibling(head_fp);
        const uint32_t r_uarm_fp = fig_sibling(l_uarm_fp);

        int count = 0;
        auto push_hidden_subtree = [&](auto &&self, uint32_t node_va, int depth) -> void {
            if (depth > 8 || !valid_kseg0(node_va, 0xB8u)) return;
            if (node_va == l_uarm_fp || node_va == r_uarm_fp) return; /* Keep arms, hands & attached weapons */
            if (count < 32) {
                g_fp_hidden_nodes[count++] = node_va;
            }
            for (uint32_t ch = fig_child(node_va); ch != 0u && valid_kseg0(ch, 0xB8u); ch = fig_sibling(ch)) {
                self(self, ch, depth + 1);
            }
        };
        push_hidden_subtree(push_hidden_subtree, pelvis, 0);
        g_fp_hidden_count = count;
    } else {
        g_fp_hidden_count = 0;
    }

    const bool eligible = ((player_obj_flags & 0x1000u) != 0u) &&
                          (action_state == 1u || action_state == 10u) &&
                          (pause_mode == 0) &&
                          ((cutscene_mask & 0x31u) == 0u) &&
                          (char_id >= 0 && char_id < 4) &&
                          (char_form != 4) &&
                          !CvlControls_IsMenuMode() &&
                          !CvlTwinStickCamera_IsOverlayOpen();

    const bool want_block = eligible && CvlControls_IsBlockHeld();

    /* First-person foreground "hand shows weapon" ready arm pose (yields cleanly during block/attack/hitstun/grabs) */
    const bool fp_is_grab = (action_state == 8u || action_state == 11u);
    const bool fp_is_atk = fp_active && !want_block &&
                           (pause_mode == 0) &&
                           ((cutscene_mask & 0x31u) == 0u) &&
                           (action_state == 9u) &&
                           !CvlControls_IsMenuMode() &&
                           !CvlTwinStickCamera_IsOverlayOpen();
    const bool want_fp_arms = fp_active && !want_block &&
                              (pause_mode == 0) &&
                              ((cutscene_mask & 0x31u) == 0u) &&
                              (action_state != 9u) && (action_state != 3u) &&
                              !fp_is_grab &&
                              !CvlControls_IsMenuMode() &&
                              !CvlTwinStickCamera_IsOverlayOpen();
    if (action_state == 9u || fp_is_grab) {
        g_fp_arm_blend = 0.0f; /* Zero-lag handoff to attack swings and ledge-grab animations */
    } else if (want_fp_arms) {
        g_fp_arm_blend = std::min(1.0f, g_fp_arm_blend + 0.25f);
    } else {
        g_fp_arm_blend = std::max(0.0f, g_fp_arm_blend - 0.35f);
    }
    bool any_fp_arm_valid = false;
    for (int i = 0; i < 6; i++) any_fp_arm_valid |= g_fp_arm_slots[i].valid;
    bool any_fp_atk_valid = g_fp_atk_slots[0].valid || g_fp_atk_slots[1].valid;
    if (g_fp_arm_blend > 0.0f || any_fp_arm_valid || fp_is_atk || any_fp_atk_valid) {
        const uint32_t torso_fp  = fig_child(pelvis);
        const uint32_t head_fp   = fig_child(torso_fp);
        const uint32_t l_uarm_fp = fig_sibling(head_fp);
        const uint32_t l_farm_fp = fig_child(l_uarm_fp);
        const uint32_t l_hand_fp = fig_child(l_farm_fp);
        const uint32_t r_uarm_fp = fig_sibling(l_uarm_fp);
        const uint32_t r_farm_fp = fig_child(r_uarm_fp);
        const uint32_t r_hand_fp = fig_child(r_farm_fp);

        const float pitch_rad = std::clamp(CvlTwinStickCamera_GetCurrentPitchRad(), -1.1f, 1.1f);
        const int16_t pitch_s16 = static_cast<int16_t>(std::lround(-pitch_rad * (65536.0f / 6.28318530718f)));
        const bool walking_fp = (action_state == 10u);
        g_fp_bob_phase += walking_fp ? 0.24f : 0.055f;
        if (g_fp_bob_phase > 6.28318530718f) g_fp_bob_phase -= 6.28318530718f;
        const float bob_amp = walking_fp ? 3.5f : 1.5f;
        const int16_t bob_l = CvlControls_DegToS16Angle(std::sin(g_fp_bob_phase) * bob_amp);
        const int16_t bob_r = CvlControls_DegToS16Angle(std::sin(g_fp_bob_phase + (walking_fp ? 3.14159265f : 0.0f)) * bob_amp);

        const int16_t ready_pitch = static_cast<int16_t>(pitch_s16 * 0.65f);
        const BlockJointTarget fp_targets[6] = {
            { static_cast<int16_t>(CvlControls_DegToS16Angle(-62.0f) + ready_pitch + bob_l), CvlControls_DegToS16Angle(-18.0f), CvlControls_DegToS16Angle(-10.0f) },
            { CvlControls_DegToS16Angle(-46.0f), 0, CvlControls_DegToS16Angle(-14.0f) },
            { CvlControls_DegToS16Angle(10.0f),  0, 0 },
            { static_cast<int16_t>(CvlControls_DegToS16Angle(-68.0f) + ready_pitch + bob_r), CvlControls_DegToS16Angle(18.0f),  CvlControls_DegToS16Angle(12.0f) },
            { CvlControls_DegToS16Angle(-52.0f), 0, CvlControls_DegToS16Angle(14.0f) },
            { CvlControls_DegToS16Angle(14.0f),  0, 0 },
        };
        const uint32_t fp_nodes[6] = { l_uarm_fp, l_farm_fp, l_hand_fp, r_uarm_fp, r_farm_fp, r_hand_fp };
        for (int i = 0; i < 6; i++) {
            BlockPoseSlot &slot = g_fp_arm_slots[i];
            if (!valid_kseg0(fp_nodes[i], 0xB8u)) {
                slot.valid = false;
                continue;
            }
            const gpr ngpr = static_cast<gpr>(static_cast<int32_t>(fp_nodes[i]));
            const int16_t cur[3] = {
                static_cast<int16_t>(MEM_H(0x5C, ngpr)),
                static_cast<int16_t>(MEM_H(0x5E, ngpr)),
                static_cast<int16_t>(MEM_H(0x60, ngpr)),
            };
            const bool match_last = slot.valid &&
                                    (slot.node_va == fp_nodes[i]) &&
                                    (cur[0] == slot.last_written[0]) &&
                                    (cur[1] == slot.last_written[1]) &&
                                    (cur[2] == slot.last_written[2]);
            int16_t base[3];
            if (match_last) {
                base[0] = slot.saved_base[0];
                base[1] = slot.saved_base[1];
                base[2] = slot.saved_base[2];
            } else {
                base[0] = cur[0];
                base[1] = cur[1];
                base[2] = cur[2];
                slot.saved_base[0] = cur[0];
                slot.saved_base[1] = cur[1];
                slot.saved_base[2] = cur[2];
            }
            if (g_fp_arm_blend > 0.0f) {
                const int16_t out_rx = CvlControls_LerpS16Angle(base[0], fp_targets[i].rx, g_fp_arm_blend);
                const int16_t out_ry = CvlControls_LerpS16Angle(base[1], fp_targets[i].ry, g_fp_arm_blend);
                const int16_t out_rz = CvlControls_LerpS16Angle(base[2], fp_targets[i].rz, g_fp_arm_blend);
                MEM_H(0x5C, ngpr) = out_rx;
                MEM_H(0x5E, ngpr) = out_ry;
                MEM_H(0x60, ngpr) = out_rz;
                slot.node_va = fp_nodes[i];
                slot.last_written[0] = out_rx;
                slot.last_written[1] = out_ry;
                slot.last_written[2] = out_rz;
                slot.valid = true;
            } else {
                if (match_last) {
                    MEM_H(0x5C, ngpr) = base[0];
                    MEM_H(0x5E, ngpr) = base[1];
                    MEM_H(0x60, ngpr) = base[2];
                }
                slot.valid = false;
            }
        }

        /* Additive FP attack framing lift so swings sweep boldly across the viewport */
        const uint32_t atk_nodes[2] = { l_uarm_fp, r_uarm_fp };
        const int16_t atk_pitch_off = static_cast<int16_t>(CvlControls_DegToS16Angle(-24.0f) + static_cast<int16_t>(pitch_s16 * 0.70f));
        const int16_t atk_yaw_off[2] = { CvlControls_DegToS16Angle(-8.0f), CvlControls_DegToS16Angle(8.0f) };
        for (int i = 0; i < 2; i++) {
            BlockPoseSlot &slot = g_fp_atk_slots[i];
            if (!valid_kseg0(atk_nodes[i], 0xB8u)) {
                slot.valid = false;
                continue;
            }
            const gpr ngpr = static_cast<gpr>(static_cast<int32_t>(atk_nodes[i]));
            const int16_t cur[3] = {
                static_cast<int16_t>(MEM_H(0x5C, ngpr)),
                static_cast<int16_t>(MEM_H(0x5E, ngpr)),
                static_cast<int16_t>(MEM_H(0x60, ngpr)),
            };
            const bool match_last = slot.valid &&
                                    (slot.node_va == atk_nodes[i]) &&
                                    (cur[0] == slot.last_written[0]) &&
                                    (cur[1] == slot.last_written[1]) &&
                                    (cur[2] == slot.last_written[2]);
            int16_t base[3];
            if (match_last) {
                base[0] = slot.saved_base[0];
                base[1] = slot.saved_base[1];
                base[2] = slot.saved_base[2];
            } else {
                base[0] = cur[0];
                base[1] = cur[1];
                base[2] = cur[2];
                slot.saved_base[0] = cur[0];
                slot.saved_base[1] = cur[1];
                slot.saved_base[2] = cur[2];
            }
            if (fp_is_atk) {
                const int16_t out_rx = static_cast<int16_t>(base[0] + atk_pitch_off);
                const int16_t out_ry = static_cast<int16_t>(base[1] + atk_yaw_off[i]);
                const int16_t out_rz = base[2];
                MEM_H(0x5C, ngpr) = out_rx;
                MEM_H(0x5E, ngpr) = out_ry;
                MEM_H(0x60, ngpr) = out_rz;
                slot.node_va = atk_nodes[i];
                slot.last_written[0] = out_rx;
                slot.last_written[1] = out_ry;
                slot.last_written[2] = out_rz;
                slot.valid = true;
            } else {
                if (match_last) {
                    MEM_H(0x5C, ngpr) = base[0];
                    MEM_H(0x5E, ngpr) = base[1];
                    MEM_H(0x60, ngpr) = base[2];
                }
                slot.valid = false;
            }
        }
    }
    const bool had_active_state = (g_bp_prev_dy != 0.0f) || any_block_slot_valid();

    if (!eligible) {
        g_bp_blend = 0.0f;
        g_bp_move_blend = 0.0f;
    } else if (want_block) {
        g_bp_blend = std::min(1.0f, g_bp_blend + 0.34f);
    } else {
        g_bp_blend = std::max(0.0f, g_bp_blend - 0.34f);
    }

    const uint32_t player_data = read_u32(0x801CAC24u);
    float vx = 0.0f, vz = 0.0f;
    if (valid_kseg0(player_data, 0x44u)) {
        const uint32_t vx_bits = read_u32(player_data + 0x34u);
        const uint32_t vz_bits = read_u32(player_data + 0x3Cu);
        std::memcpy(&vx, &vx_bits, sizeof(vx));
        std::memcpy(&vz, &vz_bits, sizeof(vz));
    }
    const bool is_moving = (action_state == 10u) || (std::isfinite(vx) && std::isfinite(vz) && std::hypot(vx, vz) > 0.15f);
    if (eligible) {
        if (is_moving) {
            g_bp_move_blend = std::min(1.0f, g_bp_move_blend + 0.22f);
        } else {
            g_bp_move_blend = std::max(0.0f, g_bp_move_blend - 0.22f);
        }
    }
    const float upper_blend = g_bp_blend;
    const float leg_blend = g_bp_blend * (1.0f - g_bp_move_blend);

    if (g_bp_blend <= 0.0f && !had_active_state) {
        int dodge_dir = CVL_DODGE_NONE;
        float dodge_phase = 0.0f;
        const bool dodge_vis = eligible && CvlTwinStickCamera_GetDodgeVisual(&dodge_dir, &dodge_phase);
        if (!dodge_vis && !g_dodge_torso_slot.valid) {
            return;
        }
        const uint32_t torso = fig_child(pelvis);
        if (!valid_kseg0(torso, 0xB8u)) {
            g_dodge_torso_slot.valid = false;
            return;
        }
        const gpr tgpr = static_cast<gpr>(static_cast<int32_t>(torso));
        const int16_t cur[3] = {
            static_cast<int16_t>(MEM_H(0x5C, tgpr)),
            static_cast<int16_t>(MEM_H(0x5E, tgpr)),
            static_cast<int16_t>(MEM_H(0x60, tgpr)),
        };
        const bool match_last = g_dodge_torso_slot.valid &&
                                (g_dodge_torso_slot.node_va == torso) &&
                                (cur[0] == g_dodge_torso_slot.last_written[0]) &&
                                (cur[1] == g_dodge_torso_slot.last_written[1]) &&
                                (cur[2] == g_dodge_torso_slot.last_written[2]);
        int16_t base[3];
        if (match_last) {
            base[0] = g_dodge_torso_slot.saved_base[0];
            base[1] = g_dodge_torso_slot.saved_base[1];
            base[2] = g_dodge_torso_slot.saved_base[2];
        } else {
            base[0] = cur[0];
            base[1] = cur[1];
            base[2] = cur[2];
            g_dodge_torso_slot.saved_base[0] = cur[0];
            g_dodge_torso_slot.saved_base[1] = cur[1];
            g_dodge_torso_slot.saved_base[2] = cur[2];
        }
        if (dodge_vis) {
            int32_t drx = 0, dry = 0, drz = 0;
            if (dodge_dir == CVL_DODGE_FORWARD)      drz = CvlControls_DegToS16Angle(16.0f * dodge_phase);
            else if (dodge_dir == CVL_DODGE_BACK)    drz = -CvlControls_DegToS16Angle(14.0f * dodge_phase);
            else if (dodge_dir == CVL_DODGE_LEFT)    dry = CvlControls_DegToS16Angle(16.0f * dodge_phase);
            else if (dodge_dir == CVL_DODGE_RIGHT)   dry = -CvlControls_DegToS16Angle(16.0f * dodge_phase);
            const int16_t out_rx = static_cast<int16_t>(base[0] + drx);
            const int16_t out_ry = static_cast<int16_t>(base[1] + dry);
            const int16_t out_rz = static_cast<int16_t>(base[2] + drz);
            MEM_H(0x5C, tgpr) = out_rx;
            MEM_H(0x5E, tgpr) = out_ry;
            MEM_H(0x60, tgpr) = out_rz;
            g_dodge_torso_slot.node_va = torso;
            g_dodge_torso_slot.last_written[0] = out_rx;
            g_dodge_torso_slot.last_written[1] = out_ry;
            g_dodge_torso_slot.last_written[2] = out_rz;
            g_dodge_torso_slot.valid = true;
        } else {
            if (match_last) {
                MEM_H(0x5C, tgpr) = base[0];
                MEM_H(0x5E, tgpr) = base[1];
                MEM_H(0x60, tgpr) = base[2];
            }
            g_dodge_torso_slot.valid = false;
        }
        return;
    }
    g_dodge_torso_slot.valid = false;

    /* Idempotent Pelvis->pos.y (+0x54) hunkered squat drop / restore */
    const gpr pelvis_gpr = static_cast<gpr>(static_cast<int32_t>(pelvis));
    uint32_t cur_y_bits = static_cast<uint32_t>(MEM_W(0x54, pelvis_gpr));
    float cur_y = 0.0f;
    std::memcpy(&cur_y, &cur_y_bits, sizeof(cur_y));
    const float base_y = (g_bp_prev_dy != 0.0f && std::fabs(cur_y - g_bp_prev_y) < 0.01f)
                       ? (cur_y + g_bp_prev_dy)
                       : cur_y;

    if (leg_blend > 0.0f) {
        const BlockCharPose &pose = get_char_block_pose(char_id);
        const float dy = pose.hip_drop * leg_blend;
        const float new_y = base_y - dy;
        uint32_t new_y_bits = 0u;
        std::memcpy(&new_y_bits, &new_y, sizeof(new_y_bits));
        MEM_W(0x54, pelvis_gpr) = static_cast<int32_t>(new_y_bits);
        g_bp_prev_y = new_y;
        g_bp_prev_dy = dy;
    } else {
        if (g_bp_prev_dy != 0.0f && std::fabs(cur_y - g_bp_prev_y) < 0.01f) {
            uint32_t base_y_bits = 0u;
            std::memcpy(&base_y_bits, &base_y, sizeof(base_y_bits));
            MEM_W(0x54, pelvis_gpr) = static_cast<int32_t>(base_y_bits);
        }
        g_bp_prev_y = 0.0f;
        g_bp_prev_dy = 0.0f;
    }

    auto apply_slot = [&](int slot_idx, uint32_t node_va, const BlockJointTarget &tgt, float blend) {
        if (slot_idx < 0 || slot_idx >= kMaxBlockPoseSlots) return;
        BlockPoseSlot &slot = g_bp_slots[slot_idx];
        if (!valid_kseg0(node_va, 0xB8u)) {
            slot.valid = false;
            return;
        }
        const gpr ngpr = static_cast<gpr>(static_cast<int32_t>(node_va));
        int16_t cur[3] = {
            static_cast<int16_t>(MEM_H(0x5C, ngpr)),
            static_cast<int16_t>(MEM_H(0x5E, ngpr)),
            static_cast<int16_t>(MEM_H(0x60, ngpr)),
        };
        const bool match_last = slot.valid &&
                                (slot.node_va == node_va) &&
                                (cur[0] == slot.last_written[0]) &&
                                (cur[1] == slot.last_written[1]) &&
                                (cur[2] == slot.last_written[2]);
        int16_t base[3];
        if (match_last) {
            base[0] = slot.saved_base[0];
            base[1] = slot.saved_base[1];
            base[2] = slot.saved_base[2];
        } else {
            base[0] = cur[0];
            base[1] = cur[1];
            base[2] = cur[2];
            slot.saved_base[0] = cur[0];
            slot.saved_base[1] = cur[1];
            slot.saved_base[2] = cur[2];
        }

        if (blend > 0.0f) {
            const int16_t out_rx = CvlControls_LerpS16Angle(base[0], tgt.rx, blend);
            const int16_t out_ry = CvlControls_LerpS16Angle(base[1], tgt.ry, blend);
            const int16_t out_rz = CvlControls_LerpS16Angle(base[2], tgt.rz, blend);
            MEM_H(0x5C, ngpr) = out_rx;
            MEM_H(0x5E, ngpr) = out_ry;
            MEM_H(0x60, ngpr) = out_rz;
            slot.node_va = node_va;
            slot.last_written[0] = out_rx;
            slot.last_written[1] = out_ry;
            slot.last_written[2] = out_rz;
            slot.valid = true;
        } else {
            if (match_last) {
                MEM_H(0x5C, ngpr) = base[0];
                MEM_H(0x5E, ngpr) = base[1];
                MEM_H(0x60, ngpr) = base[2];
            }
            slot.valid = false;
        }
    };

    const BlockCharPose &pose = get_char_block_pose(char_id);

    /* Traverse Pelvis children: [0]=torso, [1]=l_thigh, [2]=r_thigh, [3..]=coat/skirts */
    const uint32_t torso     = fig_child(pelvis);
    const uint32_t l_thigh   = fig_sibling(torso);
    const uint32_t r_thigh   = fig_sibling(l_thigh);
    const uint32_t p_extra_0 = fig_sibling(r_thigh);
    const uint32_t p_extra_1 = fig_sibling(p_extra_0);
    const uint32_t p_extra_2 = fig_sibling(p_extra_1);

    /* Torso children: [0]=head, [1]=l_upper_arm, [2]=r_upper_arm, [3]=cape */
    const uint32_t head        = fig_child(torso);
    const uint32_t l_upper_arm = fig_sibling(head);
    const uint32_t r_upper_arm = fig_sibling(l_upper_arm);
    const uint32_t cape        = fig_sibling(r_upper_arm);

    const uint32_t l_forearm = fig_child(l_upper_arm);
    const uint32_t l_hand    = fig_child(l_forearm);
    const uint32_t r_forearm = fig_child(r_upper_arm);
    const uint32_t r_hand    = fig_child(r_forearm);

    const uint32_t l_shin    = fig_child(l_thigh);
    const uint32_t l_foot    = fig_child(l_shin);
    const uint32_t r_shin    = fig_child(r_thigh);
    const uint32_t r_foot    = fig_child(r_shin);

    apply_slot(0,  torso,       pose.torso,       upper_blend);
    apply_slot(1,  head,        pose.head,        upper_blend);
    apply_slot(2,  l_upper_arm, pose.l_upper_arm, upper_blend);
    apply_slot(3,  l_forearm,   pose.l_forearm,   upper_blend);
    apply_slot(4,  l_hand,      pose.l_hand,      upper_blend);
    apply_slot(5,  r_upper_arm, pose.r_upper_arm, upper_blend);
    apply_slot(6,  r_forearm,   pose.r_forearm,   upper_blend);
    apply_slot(7,  r_hand,      pose.r_hand,      upper_blend);
    apply_slot(8,  l_thigh,     pose.l_thigh,     leg_blend);
    apply_slot(9,  l_shin,      pose.l_shin,      leg_blend);
    apply_slot(10, l_foot,      pose.l_foot,      leg_blend);
    apply_slot(11, r_thigh,     pose.r_thigh,     leg_blend);
    apply_slot(12, r_shin,      pose.r_shin,      leg_blend);
    apply_slot(13, r_foot,      pose.r_foot,      leg_blend);

    if (pose.has_cape) {
        apply_slot(14, cape, pose.cape, upper_blend);
    } else if (pose.has_coat) {
        apply_slot(14, p_extra_0, pose.coat, upper_blend);
    } else if (pose.has_skirts) {
        apply_slot(14, p_extra_0, pose.skirt_main, leg_blend);
        apply_slot(15, p_extra_1, pose.skirt_l, leg_blend);
        apply_slot(16, p_extra_2, pose.skirt_r, leg_blend);
    } else {
        g_bp_slots[14].valid = false;
        g_bp_slots[15].valid = false;
        g_bp_slots[16].valid = false;
    }
}

/* Libultra shims for symbols flagged as reimplemented/internal by N64Recomp but absent from librecomp */
void osPiReadIo_recomp(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const uint32_t dev_addr = static_cast<uint32_t>(ctx->r4) & 0x0FFFFFFFu;
    const gpr out_ptr = ctx->r5;
    uint32_t word = 0u;
    std::span<const uint8_t> rom = recomp::get_rom();
    if (dev_addr + 4u <= rom.size()) {
        word = (static_cast<uint32_t>(rom[dev_addr + 0]) << 24) |
               (static_cast<uint32_t>(rom[dev_addr + 1]) << 16) |
               (static_cast<uint32_t>(rom[dev_addr + 2]) << 8)  |
               (static_cast<uint32_t>(rom[dev_addr + 3]));
    }
    if (out_ptr != 0) {
        MEM_W(0, out_ptr) = static_cast<int32_t>(word);
    }
    ctx->r2 = 0;
}

void osPiWriteIo_recomp(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    if (ctx) ctx->r2 = 0;
}

void osGetIntMask_recomp(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    if (ctx) ctx->r2 = 0x00003FFFu;
}

void __osSpDeviceBusy_recomp(uint8_t *rdram, recomp_context *ctx) { (void)rdram; if (ctx) ctx->r2 = 0; }
void __osSpSetStatus_recomp(uint8_t *rdram, recomp_context *ctx)  { (void)rdram; (void)ctx; }
void __osSiDeviceBusy_recomp(uint8_t *rdram, recomp_context *ctx) { (void)rdram; if (ctx) ctx->r2 = 0; }
void __osSiRawStartDma_recomp(uint8_t *rdram, recomp_context *ctx){ (void)rdram; if (ctx) ctx->r2 = 0; }
void __osContRamRead_recomp(uint8_t *rdram, recomp_context *ctx)  { (void)rdram; if (ctx) ctx->r2 = 0; }
void __osContRamWrite_recomp(uint8_t *rdram, recomp_context *ctx) { (void)rdram; if (ctx) ctx->r2 = 0; }
void __osPfsRWInode_recomp(uint8_t *rdram, recomp_context *ctx)   { (void)rdram; if (ctx) ctx->r2 = 0; }
void __osPfsSelectBank_recomp(uint8_t *rdram, recomp_context *ctx){ (void)rdram; if (ctx) ctx->r2 = 0; }

} // extern "C"
