#include "librecomp/overlays.hpp"
#include "librecomp/addresses.hpp"
#include "recomp.h"
#include "librecomp_funcs.h"
#undef osEPiStartDma_recomp
#undef osPiStartDma_recomp

#include "../recomp/generated/recomp_overlays.inl"
#include "../recomp/generated/cvl_tlb_table.inl"

#include <cstdio>
#include <cstring>
#include <mutex>
#include <vector>

struct CvlActiveOverlay {
    uint32_t rom_addr;
    int32_t ram_addr;
    uint32_t size;
};

namespace {
std::mutex g_ovl_mutex;
std::vector<CvlActiveOverlay> g_active_overlays;
std::vector<CvlActiveOverlay> g_tlb_slot_stack;

static const CvlTlbOverlayEntry *find_tlb_entry_by_fid(uint32_t fid) {
    for (size_t i = 0; i < (sizeof(kCvlTlbOverlays) / sizeof(kCvlTlbOverlays[0])); i++) {
        if (kCvlTlbOverlays[i].file_id == fid) {
            return &kCvlTlbOverlays[i];
        }
    }
    return nullptr;
}

static void track_active_overlay(uint32_t rom_addr, int32_t ram_addr, uint32_t size) {
    const int32_t ram_end = ram_addr + static_cast<int32_t>(size);
    for (auto it = g_active_overlays.begin(); it != g_active_overlays.end();) {
        const int32_t it_end = it->ram_addr + static_cast<int32_t>(it->size);
        if ((ram_addr < it_end && ram_end > it->ram_addr) || (it->rom_addr == rom_addr)) {
            it = g_active_overlays.erase(it);
        } else {
            ++it;
        }
    }
    g_active_overlays.push_back(CvlActiveOverlay{rom_addr, ram_addr, size});
}

static int32_t tlb_cpu_mirror_ram(int32_t ram_addr) {
    const uint32_t u = static_cast<uint32_t>(ram_addr);
    if ((u & 0xFE000000u) == 0x0E000000u) {
        return static_cast<int32_t>(u | 0x80000000u);
    }
    return 0;
}

static void unload_overlapping_overlays_locked(int32_t ram_addr, uint32_t size) {
    const int32_t ram_end = ram_addr + static_cast<int32_t>(size);
    for (auto it = g_active_overlays.begin(); it != g_active_overlays.end();) {
        const int32_t it_end = it->ram_addr + static_cast<int32_t>(it->size);
        if (ram_addr < it_end && ram_end > it->ram_addr) {
            unload_overlays(it->ram_addr, it->size);
            if (const int32_t mirror_ram = tlb_cpu_mirror_ram(it->ram_addr)) {
                unload_overlays(mirror_ram, it->size);
            }
            it = g_active_overlays.erase(it);
        } else {
            ++it;
        }
    }
}
} // namespace

void cvl_overlays_register(void) {
    recomp::overlays::overlay_section_table_data_t sections{};
    sections.code_sections = section_table;
    sections.num_code_sections = num_sections;
    sections.total_num_sections = num_sections;

    recomp::overlays::overlays_by_index_t ovls{};
    ovls.table = overlay_sections_by_index;
    ovls.len = ARRLEN(overlay_sections_by_index);

    recomp::overlays::register_overlays(sections, ovls);
}

void cvl_overlays_ensure_main_loaded(void) {
    for (size_t i = 0; i < num_sections; i++) {
        if (section_table[i].rom_addr == 0x00001000u) {
            if (section_table[i].size > 1024u * 1024u) {
                load_overlays(section_table[i].rom_addr, section_table[i].ram_addr, section_table[i].size);
            }
            break;
        }
    }
}

size_t cvl_overlays_snapshot(CvlActiveOverlay *out, size_t max_count) {
    std::lock_guard<std::mutex> lock(g_ovl_mutex);
    const size_t n = (g_active_overlays.size() < max_count) ? g_active_overlays.size() : max_count;
    if (out && n > 0) {
        memcpy(out, g_active_overlays.data(), n * sizeof(CvlActiveOverlay));
    }
    return n;
}

void cvl_overlays_restore(const CvlActiveOverlay *entries, size_t count) {
    std::lock_guard<std::mutex> lock(g_ovl_mutex);
    for (const auto &ovl : g_active_overlays) {
        unload_overlays(ovl.ram_addr, ovl.size);
        if (const int32_t mirror_ram = tlb_cpu_mirror_ram(ovl.ram_addr)) {
            unload_overlays(mirror_ram, ovl.size);
        }
    }
    g_active_overlays.clear();
    g_tlb_slot_stack.clear();

    if (!entries) return;
    for (size_t i = 0; i < count; i++) {
        load_overlays(entries[i].rom_addr, entries[i].ram_addr, entries[i].size);
        if (const int32_t mirror_ram = tlb_cpu_mirror_ram(entries[i].ram_addr)) {
            load_overlays(entries[i].rom_addr, mirror_ram, entries[i].size);
        }
        g_active_overlays.push_back(entries[i]);
    }
}

extern "C" uint32_t cvl_overlays_find_ram_by_rom(uint32_t rom_addr) {
    std::lock_guard<std::mutex> lock(g_ovl_mutex);
    for (const auto &ovl : g_active_overlays) {
        if (ovl.rom_addr == rom_addr) {
            return static_cast<uint32_t>(ovl.ram_addr);
        }
    }
    return 0u;
}

static bool section_contains_func_vram(const SectionTableEntry &sec, int32_t loaded_ram, uint32_t vram) {
    const uint32_t base = static_cast<uint32_t>(loaded_ram);
    if (vram < base || static_cast<uint64_t>(vram) >= static_cast<uint64_t>(base) + sec.size) {
        return false;
    }
    const uint32_t off = vram - base;
    for (size_t j = 0; j < sec.num_funcs; j++) {
        if (static_cast<uint32_t>(sec.funcs[j].offset) == off) {
            return true;
        }
    }
    return false;
}

extern "C" int cvl_is_recomp_func_loaded(uint32_t vram) {
    if (vram == 0u) return 0;
    if ((vram & 0xFE000000u) == 0x8E000000u) {
        vram &= 0x0FFFFFFFu;
    }
    for (size_t i = 0; i < num_sections; i++) {
        if (section_table[i].rom_addr == 0x00001000u) {
            if (section_contains_func_vram(section_table[i], section_table[i].ram_addr, vram)) {
                return 1;
            }
            break;
        }
    }
    std::lock_guard<std::mutex> lock(g_ovl_mutex);
    for (const auto &ovl : g_active_overlays) {
        const uint32_t base = static_cast<uint32_t>(ovl.ram_addr);
        if (vram < base || static_cast<uint64_t>(vram) >= static_cast<uint64_t>(base) + ovl.size) {
            continue;
        }
        for (size_t i = 0; i < num_sections; i++) {
            if (section_table[i].rom_addr == ovl.rom_addr) {
                if (section_contains_func_vram(section_table[i], ovl.ram_addr, vram)) {
                    return 1;
                }
                break;
            }
        }
    }
    return 0;
}

extern "C" void osEPiStartDma_recomp(uint8_t *rdram, recomp_context *ctx);
extern "C" void osPiStartDma_recomp(uint8_t *rdram, recomp_context *ctx);

static void handle_dma_overlay_load(uint8_t *rdram, uint32_t mb_vram, int32_t direction) {
    if (!rdram || direction != 0 /* OS_READ */ || mb_vram == 0u) {
        return;
    }
    const int32_t dram_addr = MEM_W(0x8, static_cast<gpr>(static_cast<int32_t>(mb_vram)));
    const uint32_t dev_raw  = static_cast<uint32_t>(MEM_W(0xC, static_cast<gpr>(static_cast<int32_t>(mb_vram))));
    const uint32_t dma_size = static_cast<uint32_t>(MEM_W(0x10, static_cast<gpr>(static_cast<int32_t>(mb_vram))));
    const uint32_t rom_addr = dev_raw & 0x0FFFFFFFu;

    /* Synthetic TLB sections sit >= 0x01000000 in synth ROM; real ROM DMAs are < 0x01000000 */
    if (rom_addr >= 0x01000000u || rom_addr <= 0x00001000u || dma_size == 0u) {
        return;
    }

    /* Check if any non-main standard section starts within [rom_addr, rom_addr + dma_size) */
    for (size_t i = 0; i < num_sections; i++) {
        const SectionTableEntry &sec = section_table[i];
        if (sec.rom_addr <= 0x00001000u || sec.rom_addr >= 0x01000000u) {
            continue;
        }
        if (sec.rom_addr >= rom_addr && sec.rom_addr < rom_addr + dma_size) {
            const int32_t target_ram = dram_addr + static_cast<int32_t>(sec.rom_addr - rom_addr);
            std::lock_guard<std::mutex> lock(g_ovl_mutex);
            unload_overlapping_overlays_locked(target_ram, sec.size);
            load_overlays(sec.rom_addr, target_ram, sec.size);
            track_active_overlay(sec.rom_addr, target_ram, sec.size);
            fprintf(stderr, "[Ovl] DMA loaded '%s' rom=0x%06X -> vram=0x%08X (sz=0x%X)\n",
                    sec.rom_addr == 0x000C2120u ? ".core" : "ovl",
                    sec.rom_addr, static_cast<uint32_t>(target_ram), sec.size);
        }
    }
}

extern "C" void cvl_osEPiStartDma_bridge(uint8_t *rdram, recomp_context *ctx) {
    if (ctx) {
        handle_dma_overlay_load(rdram, static_cast<uint32_t>(ctx->r5), static_cast<int32_t>(ctx->r6));
    }
    osEPiStartDma_recomp(rdram, ctx);
}

extern "C" void cvl_osPiStartDma_bridge(uint8_t *rdram, recomp_context *ctx) {
    /* Legacy osPiStartDma signature: r4=mb, r5=pri, r6=dir, r7=devAddr, stack=dramAddr/size/mq */
    if (rdram && ctx) {
        const int32_t dir = static_cast<int32_t>(ctx->r6);
        const uint32_t rom_addr = static_cast<uint32_t>(ctx->r7) & 0x0FFFFFFFu;
        const int32_t dram_addr = MEM_W(0x10, ctx->r29);
        const uint32_t dma_size = static_cast<uint32_t>(MEM_W(0x14, ctx->r29));
        if (dir == 0 && rom_addr > 0x00001000u && rom_addr < 0x01000000u && dma_size > 0u) {
            for (size_t i = 0; i < num_sections; i++) {
                const SectionTableEntry &sec = section_table[i];
                if (sec.rom_addr <= 0x00001000u || sec.rom_addr >= 0x01000000u) continue;
                if (sec.rom_addr >= rom_addr && sec.rom_addr < rom_addr + dma_size) {
                    const int32_t target_ram = dram_addr + static_cast<int32_t>(sec.rom_addr - rom_addr);
                    std::lock_guard<std::mutex> lock(g_ovl_mutex);
                    unload_overlapping_overlays_locked(target_ram, sec.size);
                    load_overlays(sec.rom_addr, target_ram, sec.size);
                    track_active_overlay(sec.rom_addr, target_ram, sec.size);
                }
            }
        }
    }
    osPiStartDma_recomp(rdram, ctx);
}

/* Hook at Archive_Step_0033 (0x80011060): push & map TLB code overlay 0x0E / 0x0F */
extern "C" void cvl_hook_tlb_map_overlay(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;

    const gpr item_ptr = ctx->r4;
    if (item_ptr == 0) {
        std::lock_guard<std::mutex> lock(g_ovl_mutex);
        g_tlb_slot_stack.push_back(CvlActiveOverlay{0u, 0, 0u});
        return;
    }

    const int32_t item_id = static_cast<int32_t>(MEM_H(0, item_ptr)) & 0x7FF;
    const gpr table_slot_ptr = static_cast<gpr>(static_cast<int32_t>(0x800AEA8Cu)) + static_cast<gpr>(item_id * 4);
    const uint32_t entry_ptr_u32 = static_cast<uint32_t>(MEM_W(0, table_slot_ptr));
    if (entry_ptr_u32 < 0x80000400u || entry_ptr_u32 >= 0x80800000u) {
        std::lock_guard<std::mutex> lock(g_ovl_mutex);
        g_tlb_slot_stack.push_back(CvlActiveOverlay{0u, 0, 0u});
        return;
    }

    const uint32_t fid = static_cast<uint32_t>(MEM_W(0, static_cast<gpr>(static_cast<int32_t>(entry_ptr_u32)))) & 0x0FFFFFFFu;
    const CvlTlbOverlayEntry *ent = find_tlb_entry_by_fid(fid);

    std::lock_guard<std::mutex> lock(g_ovl_mutex);
    if (ent) {
        const int32_t ram_addr = static_cast<int32_t>(ent->vram);
        /* Unload only within the same 0x0E or 0x0F segment so nested 0x0E -> 0x0F calls stay resident */
        unload_overlapping_overlays_locked(ram_addr, 0x00100000u);
        load_overlays(ent->synth_rom, ram_addr, ent->size);
        if (const int32_t mirror_ram = tlb_cpu_mirror_ram(ram_addr)) {
            load_overlays(ent->synth_rom, mirror_ram, ent->size);
        }
        track_active_overlay(ent->synth_rom, ram_addr, ent->size);
        g_tlb_slot_stack.push_back(CvlActiveOverlay{ent->synth_rom, ram_addr, ent->size});
    } else {
        g_tlb_slot_stack.push_back(CvlActiveOverlay{0u, 0, 0u});
    }
}

/* Hook at Archive_Step_0034 (0x8001123C): pop TLB stack & restore previous segment overlay if any */
extern "C" void cvl_hook_tlb_unmap_overlay(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    (void)ctx;
    std::lock_guard<std::mutex> lock(g_ovl_mutex);
    if (g_tlb_slot_stack.empty()) {
        return;
    }
    const CvlActiveOverlay popped = g_tlb_slot_stack.back();
    g_tlb_slot_stack.pop_back();
    if (popped.rom_addr == 0u || popped.ram_addr == 0) {
        return;
    }

    /* Check if an earlier stacked overlay in the same 0x0E/0x0F segment should be re-exposed */
    const uint32_t seg_mask = static_cast<uint32_t>(popped.ram_addr) & 0xFF000000u;
    const CvlActiveOverlay *under = nullptr;
    for (auto it = g_tlb_slot_stack.rbegin(); it != g_tlb_slot_stack.rend(); ++it) {
        if (it->rom_addr != 0u && (static_cast<uint32_t>(it->ram_addr) & 0xFF000000u) == seg_mask) {
            under = &(*it);
            break;
        }
    }

    unload_overlapping_overlays_locked(popped.ram_addr, 0x00100000u);
    if (under) {
        load_overlays(under->rom_addr, under->ram_addr, under->size);
        if (const int32_t mirror_ram = tlb_cpu_mirror_ram(under->ram_addr)) {
            load_overlays(under->rom_addr, mirror_ram, under->size);
        }
        track_active_overlay(under->rom_addr, under->ram_addr, under->size);
    }
}
