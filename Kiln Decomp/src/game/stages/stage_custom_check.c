/* Custom stage condition check helper. */

#include "game_api.h"

void StageCustomCheck_Leaf_0001(s32 context) {
    u16 flags = 0;

    (void)context;
    memcpy(&flags, gWorkMem_0423, sizeof(flags));
    if (flags & 0x10U) {
        return;
    }
}
