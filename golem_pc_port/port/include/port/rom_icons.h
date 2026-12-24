#ifndef CVL_PORT_ROM_ICONS_H
#define CVL_PORT_ROM_ICONS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Loads and decodes authentic in-game item & subweapon icons directly from the
 * user-supplied ROM (read-only). Handles .z64, .v64, and .n64 byte orders.
 * Safe to call multiple times; subsequent calls replace cached buffers. */
bool CvlRomIcons_LoadFromRomPath(const char *rom_path);

/* Decoded from memory (already big-endian .z64 bytes). */
bool CvlRomIcons_LoadFromZ64Memory(const uint8_t *z64_data, uint32_t size);

/* Returns true if icons have been decoded from the ROM. */
bool CvlRomIcons_IsLoaded(void);

/* Returns pointer to RGBA32 pixels (top-to-bottom) for a consumable item ID
 * (0x07, 0x08, 0x09, 0x0A, 0x0B, 0x14, 0x15). */
bool CvlRomIcons_GetItemRgba(int item_id, const uint8_t **out_rgba, int *out_w, int *out_h);

typedef struct CvlRomFontGlyph {
    uint8_t width;     /* Native N64 glyph pixel width (1..16) */
    uint8_t height;    /* Native N64 glyph pixel height (1..16) */
    uint8_t advance;   /* Horizontal advance in N64 pixels */
    float u0, v0, u1, v1; /* UV rect inside the font atlas */
} CvlRomFontGlyph;

/* Returns pointer to RGBA32 pixels (top-to-bottom) for a subweapon ID (1..4:
 * 1=Knife, 2=Holy Water, 3=Cross, 4=Axe). */
bool CvlRomIcons_GetSubweaponRgba(int subweapon_id, const uint8_t **out_rgba, int *out_w, int *out_h);

/* Returns true if the authentic Castlevania N64 CI4 font atlas is decoded.
 * Atlas contains 96 ASCII glyphs (0x20..0x7F), 4x point-upscaled nearest-neighbor
 * with white shading ramp (indices 1..4) and pure-black outline (index 5) so any
 * vertex tint produces crisp, outlined N64 text matching in-game textboxes. */
bool CvlRomIcons_GetFontAtlas(const uint8_t **out_rgba, int *out_w, int *out_h);
bool CvlRomIcons_GetFontGlyph(int ascii_code, CvlRomFontGlyph *out_glyph);

/* Clears cached icon buffers. */
void CvlRomIcons_Clear(void);

#ifdef __cplusplus
}
#endif

#endif /* CVL_PORT_ROM_ICONS_H */
