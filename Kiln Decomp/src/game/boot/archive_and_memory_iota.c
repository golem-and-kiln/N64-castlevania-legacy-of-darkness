/* Audio/archive fade and active track state helpers for the boot module. */
#include <string.h>
#include "game_api.h"

#define ARCHIVE_FLOAT_BITS_ONE 0x3F800000U
#define ARCHIVE_FLOAT_BITS_POINT_SIX 0x3F19999AU

static void *Archive_BitsToArg(u32 bits) {
    void *arg = NULL;

    if (bits != 0) {
        memcpy(&arg, &bits, sizeof(bits));
    }
    return arg;
}

static void Archive_DispatchTrackState(s32 enable, u16 cmd_enable, u16 cmd_disable, u32 level_enable_bits,
                                       u32 level_disable_bits) {
    u16 active_id = gStaticData_0035;
    u16 cmd = (enable != 0) ? cmd_enable : cmd_disable;
    u32 level_bits = (enable != 0) ? level_enable_bits : level_disable_bits;

    if (Range_IsWithin16To255(active_id) != 0) {
        Archive_Math_0174(cmd);
        return;
    }
    Archive_Math_0182(active_id, Archive_BitsToArg(level_bits));
}

s32 Archive_Leaf_0231(void) {
    return gStaticData_0036 != 0;
}

void Archive_Step_0232(s32 enable) {
    Archive_DispatchTrackState(enable, 3, 4, 0U, ARCHIVE_FLOAT_BITS_ONE);
}

void Archive_Step_0233(s32 enable) {
    Archive_DispatchTrackState(enable, 0xD, 0xE, ARCHIVE_FLOAT_BITS_POINT_SIX, ARCHIVE_FLOAT_BITS_ONE);
}

void Archive_Step_0234(s32 enable) {
    u16 active_id = gStaticData_0035;

    if (Range_IsWithin16To255(active_id) != 0) {
        Archive_Math_0174((enable != 0) ? 0xB : 0xC);
    }
}

u16 Archive_Leaf_0235(void) {
    return gStaticData_0035;
}

s32 Archive_Leaf_0236(s32 value) {
    gStaticData_0038 = value;
    return 1;
}

s32 Archive_Step_0237(void) {
    if (gStaticData_0035 != 0) {
        if (Range_IsWithin16To255(gStaticData_0035) != 0) {
            /* TODO: original branch checked Archive_Math_0174(2) == 0 -> return 0,
             * but the canonical game_api.h prototype returns void. */
            Archive_Math_0174(2);
            gStaticData_0035 = 0;
        } else {
            Boot_Leaf_0001();
        }
    }
    return 1;
}
