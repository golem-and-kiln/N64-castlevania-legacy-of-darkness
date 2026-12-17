/* Frontend menu state reset, counter update, and menu task object helpers. */

#include <string.h>

#include "game_api.h"
#include "ui/menu_and_frontend_zeta.h"

/* Update the menu counter object, optionally flag static UI state, and clear game state mask bits. */
void UiMenu_Step_0066(s16 delta, s32 clear_mask, s32 set_flag) {
    UiMenuHolderObject *holder = CoreObj_Step_0056(0x187);

    if (set_flag != 0) {
        void *raw = &gStaticData_0431;
        u8 *static_flag = raw;
        *static_flag = 1;
    }
    holder->counter_block->counter += delta;
    gGameState.state_field_28C4 &= ~clear_mask;
}

/* Reset graphics/VFX state and clear bit 0 of the frontend state flags. */
void UiMenu_Step_0067(void) {
    GfxVfx_Leaf_0007();
    gGameState.state_field_2BD0 &= ~1;
}

/* Reset frontend menu buffers, timers, and character-specific menu layout limits. */
s32 UiMenu_Step_0068(void) {
    void *raw = &gGameState;
    UiMenuGameStateScratch *scratch = raw;
    s16 i;

    UiMenu_Step_0070();
    gGameState.state_field_2880 = 0;
    for (i = 0; i < 48; i++) {
        scratch->bytes_2884[i] = 0;
    }
    gGameState.state_field_285C = 0;
    gGameState.state_field_285E = 0;
    gGameState.state_field_2860 = 0;
    gGameState.state_field_2862 = 0;
    gGameState.state_field_2864 = 0;
    gGameState.state_field_2866 = 0;
    for (i = 0; i < 46; i++) {
        scratch->slots_27a0[i] = 0;
    }
    gGameState.state_field_28D8 = 0;
    gGameState.state_field_2900 = 0;
    gGameState.state_field_2BD0 |= 0x10;

    if (gGameState.char_overlay_index == 0 || gGameState.char_overlay_index == 1 ||
        gGameState.char_overlay_index == 3) {
        gGameState.state_field_2BCC = 0x61;
        gGameState.state_field_2BC8 = 0x61;
        gGameState.state_field_2BB8 = 0x2C;
    } else if (gGameState.char_overlay_index == 2) {
        gGameState.state_field_2BCC = 0x5A;
        gGameState.state_field_2BC8 = 0x5A;
        gGameState.state_field_2BB8 = 9;
    }

    gGameState.state_field_2BBA = 0;
    gGameState.state_field_2B4E = 0;
    gGameState.state_field_2BD4 = 0;
    gGameState.state_field_28D2 = gGameState.state_field_2BBA;
    gGameState.state_field_2B4C = gGameState.state_field_2B4E;
    return gGameState.char_overlay_index;
}

/* Wrapper delegating frontend menu sub-state reset. */
void UiMenu_Step_0069(void) {
    UiMenu_Step_0070();
}

/* Reset graphics/VFX state and clear common frontend menu timers and flags. */
void UiMenu_Step_0070(void) {
    GfxVfx_Leaf_0007();
    gGameState.state_field_287A = 0x2710;
    gGameState.state_field_287C = 0x64;
    gGameState.state_field_287E = 0;
    gGameState.state_field_28C4 = 0;
    gGameState.state_field_2B62 = 0;
    gGameState.state_field_2B64 = 0;
    gGameState.state_field_2B66 = 0;
    gGameState.state_field_28C8 = 0;
    gGameState.state_field_28CA = 0;
    gGameState.state_field_2BD0 &= ~1;
    gGameState.state_field_2B38 = 0;
}

/* Spawn and initialize a menu task object under parent with parameter and default value fallback. */
void *UiMenu_Step_0071(void *parent, s32 param, s32 value) {
    UiMenuTaskObject *obj = CoreObj_Step_0054(parent, 0x2199);

    obj->state = 0;
    obj->status = 0;
    obj->flags = 0;
    obj->param = param;
    if (value != 0) {
        obj->value = value;
    } else {
        s32 default_bits = 0;
        memcpy(&default_bits, &gStaticData_1628, sizeof(default_bits));
        obj->value = default_bits;
    }
    return obj;
}

/* Return the status word of a menu task object. */
s32 UiMenu_Leaf_0072(void *node) {
    UiMenuTaskObject *obj = node;

    return obj->status;
}

/* Set bit flags on a menu task object. */
void UiMenu_Leaf_0073(void *node, s32 flag_mask) {
    UiMenuTaskObject *obj = node;

    obj->flags |= flag_mask;
}
