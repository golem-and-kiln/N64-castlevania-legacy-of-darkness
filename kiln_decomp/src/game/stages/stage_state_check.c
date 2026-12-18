/* Stage state predicate helpers checking current stage phase values. */

#include "game_api.h"

s32 StageStateCheck_Leaf_0001(s32 context) {
    (void)context;
    if ((gWorkMem_0446 == 3) || (gWorkMem_0446 == 4)) {
        return 1;
    }
    return 0;
}

s32 StageStateCheck_Leaf_0002(s32 context) {
    (void)context;
    if ((gWorkMem_0446 == 5) || (gWorkMem_0446 == 6)) {
        return 1;
    }
    return 0;
}

s32 StageStateCheck_Leaf_0003(s32 context) {
    (void)context;
    if ((gWorkMem_0446 == 0) || (gWorkMem_0446 == 1)) {
        return 1;
    }
    return 0;
}
