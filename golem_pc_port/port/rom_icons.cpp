#include "port/rom_icons.h"

#include "miniz.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace {

constexpr uint32_t kNiEntriesOffset    = 0x000B1B98u; /* After 16-byte "Nisitenma-Ichigo" magic */
constexpr uint32_t kNiHudBank          = 0xC6u;       /* 1-based NI index for HUD & subweapon card_icon */
constexpr uint32_t kNiItemBank         = 0x32u;       /* 1-based NI index for consumable item models */
constexpr uint32_t kNiFontBank         = 0xC8u;       /* 1-based NI index for Castlevania N64 CI4 bitmap font */
constexpr uint32_t kFontOffsetTableRom = 0x000B8110u; /* VA 0x800B7510 (128 BE u16 glyph offsets) */

constexpr int kItemIconOutSize = 32;
constexpr int kItemIconSsaa    = 1;
constexpr int kItemIconRast    = kItemIconOutSize * kItemIconSsaa;
constexpr int kSubIconSize     = 32;
constexpr int kIconPixelScale  = 4; /* Point-upscale 32x32 -> 128x128 for crisp N64 edges under linear sampling */

constexpr int kFontGlyphCount  = 96; /* ASCII 0x20..0x7F */
constexpr int kFontCols        = 16;
constexpr int kFontRows        = 6;
constexpr int kFontCellPad     = 1;  /* 1 N64-px transparent gutter on all 4 sides */
constexpr int kFontCellSize    = 16 + kFontCellPad * 2; /* 18x18 N64 px */
constexpr int kFontPixelScale  = 4;  /* 288x108 -> 1152x432 RGBA32 */

struct DecodedIcon {
    int width = 0;
    int height = 0;
    std::vector<uint8_t> rgba;
};

std::mutex g_icon_mutex;
bool g_loaded = false;
std::unordered_map<int, DecodedIcon> g_item_icons;
std::unordered_map<int, DecodedIcon> g_sub_icons;
DecodedIcon g_font_atlas;
CvlRomFontGlyph g_font_glyphs[kFontGlyphCount]{};
int g_font_glyph_count_ok = 0;

inline uint16_t be_u16(const uint8_t *p) {
    return static_cast<uint16_t>((static_cast<uint16_t>(p[0]) << 8) | p[1]);
}

inline int16_t be_s16(const uint8_t *p) {
    return static_cast<int16_t>(be_u16(p));
}

inline uint32_t be_u32(const uint8_t *p) {
    return (static_cast<uint32_t>(p[0]) << 24) |
           (static_cast<uint32_t>(p[1]) << 16) |
           (static_cast<uint32_t>(p[2]) << 8)  |
           static_cast<uint32_t>(p[3]);
}

inline void rgba5551_to_rgba8888(uint16_t c, uint8_t out[4]) {
    const uint8_t r = static_cast<uint8_t>(((c >> 11) & 0x1Fu) * 255u / 31u);
    const uint8_t g = static_cast<uint8_t>(((c >> 6)  & 0x1Fu) * 255u / 31u);
    const uint8_t b = static_cast<uint8_t>(((c >> 1)  & 0x1Fu) * 255u / 31u);
    const uint8_t a = (c & 1u) ? 255u : 0u;
    out[0] = r;
    out[1] = g;
    out[2] = b;
    out[3] = a;
}

static bool convert_to_z64(std::vector<uint8_t> &buf) {
    if (buf.size() < 4) return false;
    if (buf[0] == 0x80 && buf[1] == 0x37 && buf[2] == 0x12 && buf[3] == 0x40) {
        return true; /* Already .z64 */
    }
    if (buf[0] == 0x37 && buf[1] == 0x80 && buf[2] == 0x40 && buf[3] == 0x12) {
        /* .v64 byte-swapped */
        for (size_t i = 0; i + 1 < buf.size(); i += 2) {
            std::swap(buf[i], buf[i + 1]);
        }
        return true;
    }
    if (buf[0] == 0x40 && buf[1] == 0x12 && buf[2] == 0x37 && buf[3] == 0x80) {
        /* .n64 little-endian words */
        for (size_t i = 0; i + 3 < buf.size(); i += 4) {
            std::swap(buf[i], buf[i + 3]);
            std::swap(buf[i + 1], buf[i + 2]);
        }
        return true;
    }
    return false;
}

static bool read_ni_asset(const uint8_t *z64, uint32_t rom_size, uint32_t idx_1based, std::vector<uint8_t> &out) {
    out.clear();
    if (!z64 || idx_1based == 0) return false;
    const uint32_t entry_off = kNiEntriesOffset + (idx_1based - 1u) * 8u;
    if (entry_off + 8u > rom_size) return false;

    uint32_t start = be_u32(z64 + entry_off);
    const uint32_t end = be_u32(z64 + entry_off + 4u);
    const bool compressed = (start & 0x80000000u) != 0u;
    start &= 0x7FFFFFFFu;
    if (end <= start || end > rom_size) return false;

    const uint32_t comp_len = end - start;
    const uint8_t *blob = z64 + start;
    if (!compressed) {
        out.assign(blob, blob + comp_len);
        return true;
    }
    if (comp_len <= 6u) return false;

    /* Skip 4-byte header (size/flags) before zlib stream */
    const uint8_t *zdata = blob + 4u;
    const size_t zlen = comp_len - 4u;
    size_t uncomp_len = 0;
    void *raw_out = tinfl_decompress_mem_to_heap(zdata, zlen, &uncomp_len, TINFL_FLAG_PARSE_ZLIB_HEADER);
    if (!raw_out || uncomp_len == 0) {
        if (raw_out) mz_free(raw_out);
        return false;
    }
    const auto *bytes = static_cast<const uint8_t *>(raw_out);
    out.assign(bytes, bytes + uncomp_len);
    mz_free(raw_out);
    return true;
}

static bool decode_ci4_image(const std::vector<uint8_t> &bank,
                             uint32_t tex_off,
                             uint32_t pal_off,
                             int w, int h,
                             DecodedIcon &out) {
    const uint32_t tex_bytes = static_cast<uint32_t>((w * h) / 2);
    if (tex_off + tex_bytes > bank.size() || pal_off + 32u > bank.size()) {
        return false;
    }
    uint8_t pal[16][4]{};
    for (int i = 0; i < 16; ++i) {
        rgba5551_to_rgba8888(be_u16(&bank[pal_off + i * 2]), pal[i]);
    }
    out.width = w;
    out.height = h;
    out.rgba.resize(static_cast<size_t>(w * h * 4));
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const uint8_t byte = bank[tex_off + static_cast<uint32_t>(y * (w / 2) + (x >> 1))];
            const uint8_t ci = ((x & 1) == 0) ? (byte >> 4) : (byte & 0xFu);
            const int dst = (y * w + x) * 4;
            out.rgba[dst + 0] = pal[ci][0];
            out.rgba[dst + 1] = pal[ci][1];
            out.rgba[dst + 2] = pal[ci][2];
            out.rgba[dst + 3] = pal[ci][3];
        }
    }
    return true;
}

static DecodedIcon upscale_nearest(const DecodedIcon &src, int scale) {
    if (scale <= 1 || src.width <= 0 || src.height <= 0 || src.rgba.empty()) {
        return src;
    }
    DecodedIcon dst;
    dst.width = src.width * scale;
    dst.height = src.height * scale;
    dst.rgba.resize(static_cast<size_t>(dst.width * dst.height * 4));
    for (int y = 0; y < src.height; ++y) {
        for (int x = 0; x < src.width; ++x) {
            const uint8_t *px = &src.rgba[static_cast<size_t>((y * src.width + x) * 4)];
            for (int dy = 0; dy < scale; ++dy) {
                uint8_t *row = &dst.rgba[static_cast<size_t>(((y * scale + dy) * dst.width + x * scale) * 4)];
                for (int dx = 0; dx < scale; ++dx) {
                    row[dx * 4 + 0] = px[0];
                    row[dx * 4 + 1] = px[1];
                    row[dx * 4 + 2] = px[2];
                    row[dx * 4 + 3] = px[3];
                }
            }
        }
    }
    return dst;
}

static void decode_subweapons(const std::vector<uint8_t> &hud_bank) {
    /* Verified from menu_and_frontend_alpha.c:700 & NI[0xC6] @ 0x0BC8:
     *   frame = subweapon_id - 1 (0=Knife, 1=Holy Water, 2=Cross, 3=Axe)
     *   tex_off = frame * 0x200 (32x32 CI4), pal_off = 0x0A00 + frame * 0x20 */
    for (int sub_id = 1; sub_id <= 4; ++sub_id) {
        const int frame = sub_id - 1;
        const uint32_t tex_off = static_cast<uint32_t>(frame) * 0x200u;
        const uint32_t pal_off = 0x0A00u + static_cast<uint32_t>(frame) * 0x20u;
        DecodedIcon icon;
        if (decode_ci4_image(hud_bank, tex_off, pal_off, kSubIconSize, kSubIconSize, icon)) {
            g_sub_icons[sub_id] = upscale_nearest(icon, kIconPixelScale);
        }
    }
}

static bool decode_font_atlas(const uint8_t *z64, uint32_t rom_size, const std::vector<uint8_t> &font_bank) {
    if (!z64 || kFontOffsetTableRom + kFontGlyphCount * 2u > rom_size || font_bank.empty()) {
        return false;
    }

    static const uint8_t kFontLut[6][4] = {
        {   0,   0,   0,   0 }, /* 0: transparent */
        { 107, 107, 107, 255 }, /* 1: 0x6B5B shadow grey */
        { 148, 148, 148, 255 }, /* 2: 0x94A5 mid grey */
        { 206, 206, 206, 255 }, /* 3: 0xCE73 light grey */
        { 255, 255, 255, 255 }, /* 4: 0xFFFF white */
        {   0,   0,   0, 255 }, /* 5: 0x0001 pure black outline */
    };

    const int base_w = kFontCols * kFontCellSize;
    const int base_h = kFontRows * kFontCellSize;
    DecodedIcon base_atlas;
    base_atlas.width = base_w;
    base_atlas.height = base_h;
    base_atlas.rgba.assign(static_cast<size_t>(base_w * base_h * 4), 0u);
    std::memset(g_font_glyphs, 0, sizeof(g_font_glyphs));

    int decoded_ok = 0;
    const float inv_w = 1.0f / static_cast<float>(base_w);
    const float inv_h = 1.0f / static_cast<float>(base_h);

    for (int idx = 0; idx < kFontGlyphCount; ++idx) {
        const uint16_t off = be_u16(z64 + kFontOffsetTableRom + static_cast<uint32_t>(idx) * 2u);
        if (static_cast<size_t>(off) + 2u >= font_bank.size()) {
            continue;
        }
        const uint8_t b1 = font_bank[off + 1u];
        int w = (16 - static_cast<int>(b1 >> 4)) & 0xFF;
        int h = (16 - static_cast<int>(b1 & 0x0Fu)) & 0xFF;
        if (w == 0) w = 16;
        if (h == 0) h = 16;
        if (w < 1 || w > 16 || h < 1 || h > 16) continue;

        /* RLE nibble decoder matching func_8007EF5C & func_8007F090 */
        int total_src = (w * h) & 0xFF;
        if (total_src == 0) total_src = 255;
        const int total_out = w * 16;
        const uint8_t *data = font_bank.data() + off + 2u;
        const size_t data_len = font_bank.size() - (static_cast<size_t>(off) + 2u);

        size_t s3 = 0;
        int s2 = 0;
        int prev = 0xFF;
        auto read_nib = [&]() -> int {
            if (s2 >= 2) {
                s2 = 0;
                s3++;
            }
            if (s3 >= data_len) return 0;
            const uint8_t byte = data[s3];
            const int v = (s2 == 1) ? (byte & 0x0F) : (byte >> 4);
            s2++;
            return v;
        };

        std::vector<uint8_t> pixels;
        pixels.reserve(static_cast<size_t>(total_out));
        int safety = 0;
        while (static_cast<int>(pixels.size()) < total_out && safety < 2048) {
            safety++;
            const int t2 = static_cast<int>(pixels.size()) + 1;
            const int t0 = (t2 > total_src) ? 0 : read_nib();
            if (t0 == prev) {
                const int cnt_nib = read_nib();
                const int cnt = (cnt_nib == 0) ? 15 : (cnt_nib - 1);
                for (int k = 0; k < cnt && static_cast<int>(pixels.size()) < total_out; ++k) {
                    pixels.push_back(static_cast<uint8_t>(t0));
                }
                prev = 0xFF;
            } else {
                pixels.push_back(static_cast<uint8_t>(t0));
                prev = t0;
            }
        }

        const int col = idx % kFontCols;
        const int row = idx / kFontCols;
        const int cell_x = col * kFontCellSize + kFontCellPad;
        const int cell_y = row * kFontCellSize + kFontCellPad;

        if (idx > 0) { /* ASCII 0x20 space stays blank */
            for (int y = 0; y < 16; ++y) {
                for (int x = 0; x < w; ++x) {
                    const size_t p_idx = static_cast<size_t>(y * w + x);
                    const uint8_t ci = (p_idx < pixels.size()) ? pixels[p_idx] : 0u;
                    const uint8_t lut_i = (ci <= 5u) ? ci : 0u;
                    if (lut_i == 0u) continue;
                    const size_t dst = static_cast<size_t>(((cell_y + y) * base_w + (cell_x + x)) * 4);
                    base_atlas.rgba[dst + 0] = kFontLut[lut_i][0];
                    base_atlas.rgba[dst + 1] = kFontLut[lut_i][1];
                    base_atlas.rgba[dst + 2] = kFontLut[lut_i][2];
                    base_atlas.rgba[dst + 3] = kFontLut[lut_i][3];
                }
            }
        }

        CvlRomFontGlyph &g = g_font_glyphs[idx];
        g.width = static_cast<uint8_t>(w);
        g.height = 16u;
        g.advance = (idx == 0) ? 6u : static_cast<uint8_t>(w);
        g.u0 = static_cast<float>(cell_x) * inv_w;
        g.v0 = static_cast<float>(cell_y) * inv_h;
        g.u1 = static_cast<float>(cell_x + w) * inv_w;
        g.v1 = static_cast<float>(cell_y + 16) * inv_h;
        decoded_ok++;
    }

    if (decoded_ok <= 0) return false;
    g_font_atlas = upscale_nearest(base_atlas, kFontPixelScale);
    g_font_glyph_count_ok = decoded_ok;
    fprintf(stderr, "[RomIcons] Decoded N64 CI4 font atlas %dx%d (%d glyphs)\n",
            g_font_atlas.width, g_font_atlas.height, decoded_ok);
    return true;
}

struct SoftVtx {
    float x, y, z;
    float s, t;
    uint8_t r, g, b, a;
};

struct SoftTri {
    SoftVtx v[3];
    uint32_t tex_off;
    uint32_t pal_off;
    int tex_w;
    int tex_h;
    int siz; /* 0 = CI4, 1 = CI8 */
};

static uint32_t seg_to_off(uint32_t addr, uint32_t bank_size) {
    const uint32_t off = addr & 0x00FFFFFFu;
    return (off < bank_size) ? off : 0xFFFFFFFFu;
}

static void parse_item_f3dex2_dl(const std::vector<uint8_t> &bank,
                                 uint32_t dl_off,
                                 int default_vtx_page,
                                 std::vector<SoftTri> &out_tris,
                                 bool &out_uses_normals) {
    if (dl_off + 8u > bank.size()) return;
    const uint32_t bank_sz = static_cast<uint32_t>(bank.size());

    struct RawVtx {
        float x, y, z;
        float s, t;
        uint8_t c0, c1, c2, c3;
    };
    RawVtx vbuf[64]{};

    uint32_t last_img_off = 0xFFFFFFFFu;
    int last_img_fmt = 2; /* G_IM_FMT_CI */
    int last_img_siz = 0; /* G_IM_SIZ_4b */
    uint32_t tex_off = 0xFFFFFFFFu;
    uint32_t pal_off = 0xFFFFFFFFu;
    int tex_siz = 0;
    int tex_w = 32;
    int tex_h = 32;
    int vtx_load_idx = 0;
    bool geom_lighting = false;

    auto push_tri = [&](int i0, int i1, int i2) {
        if (i0 < 0 || i0 >= 64 || i1 < 0 || i1 >= 64 || i2 < 0 || i2 >= 64) return;
        SoftTri tri{};
        const int ids[3] = { i0, i1, i2 };
        for (int k = 0; k < 3; ++k) {
            const RawVtx &rv = vbuf[ids[k]];
            tri.v[k].x = rv.x;
            tri.v[k].y = rv.y;
            tri.v[k].z = rv.z;
            tri.v[k].s = rv.s;
            tri.v[k].t = rv.t;
            tri.v[k].r = rv.c0;
            tri.v[k].g = rv.c1;
            tri.v[k].b = rv.c2;
            tri.v[k].a = rv.c3;
        }
        tri.tex_off = tex_off;
        tri.pal_off = pal_off;
        tri.tex_w = tex_w;
        tri.tex_h = tex_h;
        tri.siz = tex_siz;
        out_tris.push_back(tri);
    };

    for (uint32_t p = dl_off; p + 8u <= bank_sz; p += 8u) {
        const uint32_t w0 = be_u32(&bank[p]);
        const uint32_t w1 = be_u32(&bank[p + 4u]);
        const uint8_t op = static_cast<uint8_t>(w0 >> 24);

        if (op == 0xDFu) { /* G_ENDDL */
            break;
        } else if (op == 0xD9u) { /* G_GEOMETRYMODE */
            const uint32_t clr = (~w0) & 0x00FFFFFFu;
            const uint32_t set = w1;
            if (clr & 0x00020000u) geom_lighting = false;
            if (set & 0x00020000u) geom_lighting = true;
        } else if (op == 0xFDu) { /* G_SETTIMG */
            last_img_fmt = static_cast<int>((w0 >> 21) & 0x7u);
            last_img_siz = static_cast<int>((w0 >> 19) & 0x3u);
            last_img_off = seg_to_off(w1, bank_sz);
        } else if (op == 0xF3u) { /* G_LOADBLOCK */
            if (last_img_off != 0xFFFFFFFFu && last_img_fmt == 2) {
                tex_off = last_img_off;
                tex_siz = (last_img_siz == 1) ? 1 : 0; /* 4b=0, 8b=1 */
            }
        } else if (op == 0xF0u) { /* G_LOADTLUT */
            if (last_img_off != 0xFFFFFFFFu) {
                pal_off = last_img_off;
            }
        } else if (op == 0xF2u) { /* G_SETTILESIZE */
            const int uls = static_cast<int>((w0 >> 12) & 0xFFFu);
            const int ult = static_cast<int>(w0 & 0xFFFu);
            const int lrs = static_cast<int>((w1 >> 12) & 0xFFFu);
            const int lrt = static_cast<int>(w1 & 0xFFFu);
            const int tw = ((lrs - uls) >> 2) + 1;
            const int th = ((lrt - ult) >> 2) + 1;
            if (tw >= 4 && tw <= 128 && th >= 4 && th <= 128) {
                tex_w = tw;
                tex_h = th;
            }
        } else if (op == 0x01u) { /* G_VTX */
            const int n = static_cast<int>((w0 >> 12) & 0xFFu);
            const int v0 = static_cast<int>((w0 & 0xFFu) >> 1) - n;
            const uint32_t voff = seg_to_off(w1, bank_sz);
            if (default_vtx_page >= 0 && vtx_load_idx != default_vtx_page) {
                vtx_load_idx++;
                /* Still skip matching triangles when not the requested card page */
                while (p + 16u <= bank_sz) {
                    const uint8_t next_op = bank[p + 8u];
                    if (next_op == 0x05u || next_op == 0x06u) p += 8u;
                    else break;
                }
                continue;
            }
            vtx_load_idx++;
            if (voff != 0xFFFFFFFFu && v0 >= 0 && v0 + n <= 64 && voff + static_cast<uint32_t>(n * 16) <= bank_sz) {
                for (int i = 0; i < n; ++i) {
                    const uint8_t *vp = &bank[voff + static_cast<uint32_t>(i * 16)];
                    RawVtx &rv = vbuf[v0 + i];
                    rv.x = static_cast<float>(be_s16(vp + 0));
                    rv.y = static_cast<float>(be_s16(vp + 2));
                    rv.z = static_cast<float>(be_s16(vp + 4));
                    /* S/T in F3DEX2 vertices are 10.5 signed fixed-point */
                    rv.s = static_cast<float>(be_s16(vp + 8)) / 32.0f;
                    rv.t = static_cast<float>(be_s16(vp + 10)) / 32.0f;
                    rv.c0 = vp[12];
                    rv.c1 = vp[13];
                    rv.c2 = vp[14];
                    rv.c3 = vp[15];
                }
            }
        } else if (op == 0x05u) { /* G_TRI1 */
            const int i0 = static_cast<int>(((w0 >> 16) & 0xFFu) >> 1);
            const int i1 = static_cast<int>(((w0 >> 8)  & 0xFFu) >> 1);
            const int i2 = static_cast<int>((w0 & 0xFFu) >> 1);
            push_tri(i0, i1, i2);
        } else if (op == 0x06u) { /* G_TRI2 */
            push_tri(static_cast<int>(((w0 >> 16) & 0xFFu) >> 1),
                     static_cast<int>(((w0 >> 8)  & 0xFFu) >> 1),
                     static_cast<int>((w0 & 0xFFu) >> 1));
            push_tri(static_cast<int>(((w1 >> 16) & 0xFFu) >> 1),
                     static_cast<int>(((w1 >> 8)  & 0xFFu) >> 1),
                     static_cast<int>((w1 & 0xFFu) >> 1));
        }
    }
    out_uses_normals = geom_lighting;
}

static bool sample_ci_tex(const std::vector<uint8_t> &bank,
                          const SoftTri &tri,
                          float s, float t,
                          uint8_t out[4]) {
    if (tri.tex_off == 0xFFFFFFFFu || tri.pal_off == 0xFFFFFFFFu || tri.tex_w <= 0 || tri.tex_h <= 0) {
        out[0] = out[1] = out[2] = out[3] = 255;
        return true;
    }
    int ix = static_cast<int>(std::floor(s));
    int iy = static_cast<int>(std::floor(t));
    /* Clamp + handle slight wrap cleanly */
    ix = ((ix % tri.tex_w) + tri.tex_w) % tri.tex_w;
    iy = ((iy % tri.tex_h) + tri.tex_h) % tri.tex_h;

    uint8_t ci = 0;
    if (tri.siz == 0) { /* CI4 */
        const uint32_t row_bytes = static_cast<uint32_t>((tri.tex_w + 1) / 2);
        const uint32_t off = tri.tex_off + static_cast<uint32_t>(iy) * row_bytes + static_cast<uint32_t>(ix >> 1);
        if (off >= bank.size()) return false;
        ci = ((ix & 1) == 0) ? (bank[off] >> 4) : (bank[off] & 0xFu);
    } else { /* CI8 */
        const uint32_t off = tri.tex_off + static_cast<uint32_t>(iy * tri.tex_w + ix);
        if (off >= bank.size()) return false;
        ci = bank[off];
    }
    const uint32_t poff = tri.pal_off + static_cast<uint32_t>(ci) * 2u;
    if (poff + 2u > bank.size()) return false;
    rgba5551_to_rgba8888(be_u16(&bank[poff]), out);
    return (out[3] > 0);
}

static bool rasterize_item_model(const std::vector<uint8_t> &bank,
                                 uint32_t dl_off,
                                 int default_vtx_page,
                                 float yaw_deg,
                                 float pitch_deg,
                                 float roll_deg,
                                 DecodedIcon &out) {
    std::vector<SoftTri> tris;
    bool uses_normals = false;
    parse_item_f3dex2_dl(bank, dl_off, default_vtx_page, tris, uses_normals);
    if (tris.empty()) return false;

    const float cy = std::cos(yaw_deg * 0.0174532925f), sy = std::sin(yaw_deg * 0.0174532925f);
    const float cp = std::cos(pitch_deg * 0.0174532925f), sp = std::sin(pitch_deg * 0.0174532925f);
    const float cr = std::cos(roll_deg * 0.0174532925f), sr = std::sin(roll_deg * 0.0174532925f);

    auto xform = [&](float x, float y, float z, float &ox, float &oy, float &oz) {
        /* Yaw (Y), then Pitch (X), then Roll (Z) */
        const float x1 = x * cy + z * sy;
        const float z1 = -x * sy + z * cy;
        const float y2 = y * cp - z1 * sp;
        const float z2 = y * sp + z1 * cp;
        ox = x1 * cr - y2 * sr;
        oy = x1 * sr + y2 * cr;
        oz = z2;
    };

    float min_x = std::numeric_limits<float>::max(), max_x = -min_x;
    float min_y = std::numeric_limits<float>::max(), max_y = -min_y;
    for (auto &tri : tris) {
        for (int k = 0; k < 3; ++k) {
            float tx, ty, tz;
            xform(tri.v[k].x, tri.v[k].y, tri.v[k].z, tx, ty, tz);
            tri.v[k].x = tx;
            tri.v[k].y = ty;
            tri.v[k].z = tz;
            min_x = std::min(min_x, tx);
            max_x = std::max(max_x, tx);
            min_y = std::min(min_y, ty);
            max_y = std::max(max_y, ty);
        }
    }

    const float span = std::max(std::max(max_x - min_x, max_y - min_y), 1.0f);
    const float cx = (min_x + max_x) * 0.5f;
    const float cy_mid = (min_y + max_y) * 0.5f;
    const float pad = 0.84f;
    const float scale = (static_cast<float>(kItemIconRast) * pad) / span;

    std::vector<uint8_t> fb(static_cast<size_t>(kItemIconRast * kItemIconRast * 4), 0u);
    std::vector<float> zbuf(static_cast<size_t>(kItemIconRast * kItemIconRast), -1e9f);

    /* Subtle directional key light for crisp 3D volume (matches N64 item viewer look) */
    const float lx = 0.42f, ly = 0.58f, lz = 0.70f;

    auto edge = [](float ax, float ay, float bx, float by, float px, float py) {
        return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
    };

    for (const auto &tri : tris) {
        float sx[3], sy_p[3], sz[3];
        for (int k = 0; k < 3; ++k) {
            sx[k] = (tri.v[k].x - cx) * scale + static_cast<float>(kItemIconRast) * 0.5f;
            sy_p[k] = static_cast<float>(kItemIconRast) * 0.5f - (tri.v[k].y - cy_mid) * scale;
            sz[k] = tri.v[k].z;
        }
        const float area = edge(sx[0], sy_p[0], sx[1], sy_p[1], sx[2], sy_p[2]);
        if (std::fabs(area) < 0.001f) continue;

        /* Face normal for soft shading */
        const float ux = tri.v[1].x - tri.v[0].x, uy = tri.v[1].y - tri.v[0].y, uz = tri.v[1].z - tri.v[0].z;
        const float vx = tri.v[2].x - tri.v[0].x, vy = tri.v[2].y - tri.v[0].y, vz = tri.v[2].z - tri.v[0].z;
        float nx = uy * vz - uz * vy;
        float ny = uz * vx - ux * vz;
        float nz = ux * vy - uy * vx;
        const float nlen = std::sqrt(nx * nx + ny * ny + nz * nz);
        float shade = 1.0f;
        if (nlen > 0.0001f) {
            nx /= nlen; ny /= nlen; nz /= nlen;
            if (nz < 0.0f) { nx = -nx; ny = -ny; nz = -nz; }
            const float ndl = std::max(0.0f, nx * lx + ny * ly + nz * lz);
            shade = 0.64f + 0.44f * ndl;
        }

        const int bx0 = std::max(0, static_cast<int>(std::floor(std::min({ sx[0], sx[1], sx[2] }))));
        const int bx1 = std::min(kItemIconRast - 1, static_cast<int>(std::ceil(std::max({ sx[0], sx[1], sx[2] }))));
        const int by0 = std::max(0, static_cast<int>(std::floor(std::min({ sy_p[0], sy_p[1], sy_p[2] }))));
        const int by1 = std::min(kItemIconRast - 1, static_cast<int>(std::ceil(std::max({ sy_p[0], sy_p[1], sy_p[2] }))));
        const float inv_area = 1.0f / area;

        for (int py = by0; py <= by1; ++py) {
            for (int px = bx0; px <= bx1; ++px) {
                const float cxp = static_cast<float>(px) + 0.5f;
                const float cyp = static_cast<float>(py) + 0.5f;
                const float w0 = edge(sx[1], sy_p[1], sx[2], sy_p[2], cxp, cyp) * inv_area;
                const float w1 = edge(sx[2], sy_p[2], sx[0], sy_p[0], cxp, cyp) * inv_area;
                const float w2 = 1.0f - w0 - w1;
                if (w0 < -0.001f || w1 < -0.001f || w2 < -0.001f) continue;

                const float z = w0 * sz[0] + w1 * sz[1] + w2 * sz[2];
                const size_t idx = static_cast<size_t>(py * kItemIconRast + px);
                if (z <= zbuf[idx]) continue;

                const float ts = w0 * tri.v[0].s + w1 * tri.v[1].s + w2 * tri.v[2].s;
                const float tt = w0 * tri.v[0].t + w1 * tri.v[1].t + w2 * tri.v[2].t;
                uint8_t tex[4]{};
                if (!sample_ci_tex(bank, tri, ts, tt, tex)) continue;

                zbuf[idx] = z;
                float r = static_cast<float>(tex[0]) * shade;
                float g = static_cast<float>(tex[1]) * shade;
                float b = static_cast<float>(tex[2]) * shade;
                if (!uses_normals) {
                    const float vr = (w0 * tri.v[0].r + w1 * tri.v[1].r + w2 * tri.v[2].r) / 255.0f;
                    const float vg = (w0 * tri.v[0].g + w1 * tri.v[1].g + w2 * tri.v[2].g) / 255.0f;
                    const float vb = (w0 * tri.v[0].b + w1 * tri.v[1].b + w2 * tri.v[2].b) / 255.0f;
                    /* Only apply vertex tint when not pure white/zero */
                    if (vr + vg + vb > 0.1f) {
                        r = static_cast<float>(tex[0]) * (0.45f + 0.55f * vr) * shade;
                        g = static_cast<float>(tex[1]) * (0.45f + 0.55f * vg) * shade;
                        b = static_cast<float>(tex[2]) * (0.45f + 0.55f * vb) * shade;
                    }
                }
                const size_t o = idx * 4u;
                fb[o + 0] = static_cast<uint8_t>(std::clamp(r, 0.0f, 255.0f));
                fb[o + 1] = static_cast<uint8_t>(std::clamp(g, 0.0f, 255.0f));
                fb[o + 2] = static_cast<uint8_t>(std::clamp(b, 0.0f, 255.0f));
                fb[o + 3] = 255u;
            }
        }
    }

    /* 2x2 box-filter downsample to crisp 64x64 RGBA32 */
    out.width = kItemIconOutSize;
    out.height = kItemIconOutSize;
    out.rgba.resize(static_cast<size_t>(kItemIconOutSize * kItemIconOutSize * 4));
    int opaque_pixels = 0;
    for (int y = 0; y < kItemIconOutSize; ++y) {
        for (int x = 0; x < kItemIconOutSize; ++x) {
            float ar = 0, ag = 0, ab = 0, aa = 0;
            for (int dy = 0; dy < kItemIconSsaa; ++dy) {
                for (int dx = 0; dx < kItemIconSsaa; ++dx) {
                    const int sy2 = y * kItemIconSsaa + dy;
                    const int sx2 = x * kItemIconSsaa + dx;
                    const size_t so = static_cast<size_t>((sy2 * kItemIconRast + sx2) * 4);
                    const float a = static_cast<float>(fb[so + 3]);
                    ar += static_cast<float>(fb[so + 0]) * a;
                    ag += static_cast<float>(fb[so + 1]) * a;
                    ab += static_cast<float>(fb[so + 2]) * a;
                    aa += a;
                }
            }
            const size_t dst = static_cast<size_t>((y * kItemIconOutSize + x) * 4);
            if (aa > 0.0f) {
                out.rgba[dst + 0] = static_cast<uint8_t>(std::clamp(ar / aa, 0.0f, 255.0f));
                out.rgba[dst + 1] = static_cast<uint8_t>(std::clamp(ag / aa, 0.0f, 255.0f));
                out.rgba[dst + 2] = static_cast<uint8_t>(std::clamp(ab / aa, 0.0f, 255.0f));
                out.rgba[dst + 3] = static_cast<uint8_t>(std::clamp(aa / static_cast<float>(kItemIconSsaa * kItemIconSsaa), 0.0f, 255.0f));
                opaque_pixels++;
            } else {
                out.rgba[dst + 0] = out.rgba[dst + 1] = out.rgba[dst + 2] = out.rgba[dst + 3] = 0u;
            }
        }
    }
    return opaque_pixels >= 16;
}

static void decode_consumable_items(const std::vector<uint8_t> &item_bank) {
    struct ItemModelSpec {
        int item_id;
        uint32_t dl_off;
        int vtx_page;
        float yaw, pitch, roll;
    };
    /* Verified from gStaticData_1679 (ROM 0x1176B8) & NI[0x32] */
    static const ItemModelSpec kSpecs[] = {
        { 0x07, 0x71D8u, -1,  28.0f,  20.0f, -12.0f }, /* Roast Chicken */
        { 0x08, 0x6FC8u, -1,  18.0f,  24.0f,  -8.0f }, /* Roast Beef */
        { 0x09, 0x6B58u, -1, -24.0f,  18.0f,   0.0f }, /* Healing Kit */
        { 0x0A, 0x5B28u, -1,  15.0f,  12.0f,   0.0f }, /* Purifying */
        { 0x0B, 0x73F8u, -1,  20.0f,  14.0f, -10.0f }, /* Cure Ampoule */
        { 0x14, 0x51D0u,  0,   0.0f,   0.0f,   0.0f }, /* Sun Card (page 0) */
        { 0x15, 0x51D0u,  1,   0.0f,   0.0f,   0.0f }, /* Moon Card (page 1) */
    };
    for (const auto &sp : kSpecs) {
        DecodedIcon icon;
        if (rasterize_item_model(item_bank, sp.dl_off, sp.vtx_page, sp.yaw, sp.pitch, sp.roll, icon)) {
            g_item_icons[sp.item_id] = upscale_nearest(icon, kIconPixelScale);
        }
    }
}

} // namespace

extern "C" {

bool CvlRomIcons_LoadFromZ64Memory(const uint8_t *z64_data, uint32_t size) {
    if (!z64_data || size < 0x00100000u) return false;
    std::vector<uint8_t> hud_bank;
    std::vector<uint8_t> item_bank;
    std::vector<uint8_t> font_bank;
    const bool got_hud = read_ni_asset(z64_data, size, kNiHudBank, hud_bank);
    const bool got_items = read_ni_asset(z64_data, size, kNiItemBank, item_bank);
    const bool got_font = read_ni_asset(z64_data, size, kNiFontBank, font_bank);

    std::lock_guard<std::mutex> lock(g_icon_mutex);
    g_item_icons.clear();
    g_sub_icons.clear();
    g_font_atlas = {};
    g_font_glyph_count_ok = 0;
    std::memset(g_font_glyphs, 0, sizeof(g_font_glyphs));
    if (got_hud) {
        decode_subweapons(hud_bank);
    }
    if (got_items) {
        decode_consumable_items(item_bank);
    }
    if (got_font) {
        decode_font_atlas(z64_data, size, font_bank);
    }
    fprintf(stderr, "[RomIcons] Loaded %zu items, %zu subweapons (4x nearest-neighbor)\n",
            g_item_icons.size(), g_sub_icons.size());
    g_loaded = (!g_sub_icons.empty() || !g_item_icons.empty() || !g_font_atlas.rgba.empty());
    return g_loaded;
}

bool CvlRomIcons_LoadFromRomPath(const char *rom_path) {
    if (!rom_path || !rom_path[0]) return false;
    FILE *f = fopen(rom_path, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    const long fsize = ftell(f);
    if (fsize < 0x00100000L || fsize > 64L * 1024L * 1024L) {
        fclose(f);
        return false;
    }
    fseek(f, 0, SEEK_SET);
    std::vector<uint8_t> buf(static_cast<size_t>(fsize));
    const size_t nread = fread(buf.data(), 1, buf.size(), f);
    fclose(f);
    if (nread != buf.size()) return false;
    if (!convert_to_z64(buf)) return false;
    return CvlRomIcons_LoadFromZ64Memory(buf.data(), static_cast<uint32_t>(buf.size()));
}

bool CvlRomIcons_IsLoaded(void) {
    std::lock_guard<std::mutex> lock(g_icon_mutex);
    return g_loaded;
}

bool CvlRomIcons_GetItemRgba(int item_id, const uint8_t **out_rgba, int *out_w, int *out_h) {
    std::lock_guard<std::mutex> lock(g_icon_mutex);
    auto it = g_item_icons.find(item_id);
    if (it == g_item_icons.end() || it->second.rgba.empty()) return false;
    if (out_rgba) *out_rgba = it->second.rgba.data();
    if (out_w) *out_w = it->second.width;
    if (out_h) *out_h = it->second.height;
    return true;
}

bool CvlRomIcons_GetSubweaponRgba(int subweapon_id, const uint8_t **out_rgba, int *out_w, int *out_h) {
    std::lock_guard<std::mutex> lock(g_icon_mutex);
    auto it = g_sub_icons.find(subweapon_id);
    if (it == g_sub_icons.end() || it->second.rgba.empty()) return false;
    if (out_rgba) *out_rgba = it->second.rgba.data();
    if (out_w) *out_w = it->second.width;
    if (out_h) *out_h = it->second.height;
    return true;
}

bool CvlRomIcons_GetFontAtlas(const uint8_t **out_rgba, int *out_w, int *out_h) {
    std::lock_guard<std::mutex> lock(g_icon_mutex);
    if (g_font_atlas.rgba.empty() || g_font_atlas.width <= 0 || g_font_atlas.height <= 0) {
        return false;
    }
    if (out_rgba) *out_rgba = g_font_atlas.rgba.data();
    if (out_w) *out_w = g_font_atlas.width;
    if (out_h) *out_h = g_font_atlas.height;
    return true;
}

bool CvlRomIcons_GetFontGlyph(int ascii_code, CvlRomFontGlyph *out_glyph) {
    if (!out_glyph || ascii_code < 0x20 || ascii_code > 0x7F) return false;
    std::lock_guard<std::mutex> lock(g_icon_mutex);
    if (g_font_glyph_count_ok <= 0) return false;
    const CvlRomFontGlyph &g = g_font_glyphs[ascii_code - 0x20];
    if (g.width == 0) return false;
    *out_glyph = g;
    return true;
}

void CvlRomIcons_Clear(void) {
    std::lock_guard<std::mutex> lock(g_icon_mutex);
    g_item_icons.clear();
    g_sub_icons.clear();
    g_font_atlas = {};
    g_font_glyph_count_ok = 0;
    std::memset(g_font_glyphs, 0, sizeof(g_font_glyphs));
    g_loaded = false;
}

} // extern "C"
