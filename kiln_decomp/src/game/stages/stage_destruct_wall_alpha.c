/* Destructible wall alpha parameter setter for the stage overlay. */

#include "game_api.h"

static s32 sWallAlpha = 0;

void StageDestructWall_Leaf_0027(s32 alpha) {
    sWallAlpha = alpha;
    (void)sWallAlpha;
}
