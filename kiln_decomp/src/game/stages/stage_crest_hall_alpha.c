/* Crest Hall stage navigation graph, corridor steering, and demo cutscene helpers.
 * Implements room-tree pathfinding, waypoint lookup, corridor axis clamping, and actor transfer. */

#include <string.h>
#include "game_api.h"
#include "stages/stage_crest_hall_alpha.h"

static CrestHallTreeSearchState sTreeSearchState;
static s32 sVisitedNodes[32];
static CrestHallDemoState sDemoState;

static const CrestHallRoomNodeMap sZone1RoomMap[14] = {
    { 0, 0 }, { 1, 2 }, { 2, 8 }, { 3, 3 },
    { 4, 9 }, { 5, 4 }, { 6, 7 }, { 7, 10 },
    { 8, 11 }, { 9, 12 }, { 10, 13 }, { 11, 14 },
    { 12, 15 }, { 13, 16 },
};

static const CrestHallRoomNodeMap sZone2RoomMap[27] = {
    { 0, 0 }, { 1, 17 }, { 2, 18 }, { 3, 19 },
    { 4, 20 }, { 5, 21 }, { 6, 22 }, { 7, 25 },
    { 8, 23 }, { 9, 26 }, { 10, 24 }, { 11, 27 },
    { 12, 28 }, { 13, 29 }, { 14, 30 }, { 15, 31 },
    { 16, 32 }, { 17, 33 }, { 18, 34 }, { 19, 35 },
    { 20, 37 }, { 21, 38 }, { 22, 36 }, { 23, 39 },
    { 24, 40 }, { 25, 41 }, { 26, 42 },
};

static CrestHallTreeNode sZone1Tree[14] = {
    { 0, { 0, 0, 0 }, 0 },
    { 1, { 2, 3, 4 }, 0 },
    { 2, { 0, 0, 0 }, 1 },
    { 3, { 5, 6, 0 }, 1 },
    { 4, { 7, 0, 0 }, 1 },
    { 5, { 0, 0, 0 }, 3 },
    { 6, { 0, 0, 0 }, 3 },
    { 7, { 8, 0, 0 }, 4 },
    { 8, { 9, 0, 0 }, 7 },
    { 9, { 10, 12, 0 }, 8 },
    { 10, { 11, 0, 0 }, 9 },
    { 11, { 0, 0, 0 }, 10 },
    { 12, { 13, 0, 0 }, 9 },
    { 13, { 0, 0, 0 }, 12 },
};

static CrestHallTreeNode sZone2Tree[27] = {
    { 0, { 0, 0, 0 }, 0 },
    { 1, { 2, 0, 0 }, 0 },
    { 2, { 3, 0, 0 }, 1 },
    { 3, { 4, 0, 0 }, 2 },
    { 4, { 5, 6, 0 }, 3 },
    { 5, { 0, 0, 0 }, 4 },
    { 6, { 7, 8, 0 }, 4 },
    { 7, { 9, 0, 0 }, 6 },
    { 8, { 10, 0, 0 }, 6 },
    { 9, { 11, 0, 0 }, 7 },
    { 10, { 0, 0, 0 }, 8 },
    { 11, { 12, 0, 0 }, 9 },
    { 12, { 13, 0, 0 }, 11 },
    { 13, { 14, 0, 0 }, 12 },
    { 14, { 15, 0, 0 }, 13 },
    { 15, { 16, 17, 0 }, 14 },
    { 16, { 0, 0, 0 }, 15 },
    { 17, { 18, 0, 0 }, 15 },
    { 18, { 19, 20, 21 }, 17 },
    { 19, { 22, 0, 0 }, 18 },
    { 20, { 0, 0, 0 }, 18 },
    { 21, { 23, 0, 0 }, 18 },
    { 22, { 0, 0, 0 }, 19 },
    { 23, { 24, 25, 0 }, 21 },
    { 24, { 0, 0, 0 }, 23 },
    { 25, { 26, 0, 0 }, 23 },
    { 26, { 0, 0, 0 }, 25 },
};

static const CrestHallPortalEntry sZone1PortalTable[24] = {
    { 2, 8, -732, 0, 8 }, { 8, 2, -734, 0, -27 },
    { 2, 3, -617, 0, -87 }, { 3, 2, -620, 0, -41 },
    { 3, 4, -618, 0, -410 }, { 4, 3, -617, 0, -380 },
    { 3, 7, -580, 0, -230 }, { 7, 3, -609, 0, -232 },
    { 2, 9, -421, 0, -30 }, { 9, 2, -459, 0, -27 },
    { 9, 10, -186, 0, -34 }, { 10, 9, -225, 0, -37 },
    { 10, 11, 114, 0, 13 }, { 11, 10, 114, 0, -28 },
    { 11, 12, 116, 0, 227 }, { 12, 11, 113, 0, 193 },
    { 12, 13, -71, 0, 192 }, { 13, 12, -71, 0, 228 },
    { 13, 14, -68, 0, 96 }, { 14, 13, -69, 0, 138 },
    { 12, 15, 266, 0, 271 }, { 15, 12, 267, 0, 232 },
    { 15, 16, 260, 0, 371 }, { 16, 15, 261, 0, 321 },
};

static const CrestHallPortalEntry sZone2PortalTable[50] = {
    { 17, 18, -363, 0, -277 }, { 18, 17, -362, 0, -238 },
    { 18, 19, -308, 0, -493 }, { 19, 18, -364, 0, -500 },
    { 19, 20, -193, 0, -493 }, { 20, 19, -246, 0, -494 },
    { 20, 21, -184, 0, -665 }, { 21, 20, -184, 0, -621 },
    { 20, 22, -185, 0, -391 }, { 22, 20, -188, 0, -434 },
    { 22, 23, 17, 0, -343 }, { 23, 22, 18, 0, -391 },
    { 23, 24, 19, 0, -240 }, { 24, 23, 19, 0, -293 },
    { 22, 25, 146, 0, -433 }, { 25, 22, 147, 0, -388 },
    { 25, 26, 147, 0, -662 }, { 26, 25, 146, 0, -616 },
    { 26, 27, 195, 0, -661 }, { 27, 26, 152, 0, -661 },
    { 27, 28, 297, 0, -624 }, { 28, 27, 296, 0, -667 },
    { 28, 29, 298, 0, -513 }, { 29, 28, 297, 0, -567 },
    { 29, 30, 469, 0, -506 }, { 30, 29, 423, 0, -506 },
    { 30, 31, 718, 0, -355 }, { 31, 30, 718, 0, -406 },
    { 31, 32, 771, 0, -229 }, { 32, 31, 731, 0, -225 },
    { 31, 33, 719, 0, -35 }, { 33, 31, 717, 0, -78 },
    { 33, 34, 483, 0, -35 }, { 34, 33, 519, 0, -35 },
    { 34, 35, 389, 0, -158 }, { 35, 34, 388, 0, -123 },
    { 35, 36, 387, 0, -261 }, { 36, 35, 387, 0, -205 },
    { 34, 37, 252, 0, -32 }, { 37, 34, 287, 0, -32 },
    { 34, 38, 384, 0, 97 }, { 38, 34, 391, 0, 58 },
    { 38, 39, 386, 0, 164 }, { 39, 38, 384, 0, 126 },
    { 39, 40, 927, 0, 172 }, { 40, 39, 878, 0, 172 },
    { 39, 41, 552, 0, 215 }, { 41, 39, 549, 0, 174 },
    { 41, 42, 551, 0, 299 }, { 42, 41, 551, 0, 253 },
};

static const CrestHallSubWaypoint sRoom9ExitTo2[16] = {
    { 0, 0, 0, 0 }, { 2, -293, 53, -33 },
    { 3, -342, 30, -33 }, { 4, -352, 29, -17 },
    { 5, -352, 0, 50 }, { 13, -372, 0, 62 },
    { 5, -337, 0, 59 }, { 6, -305, 0, 42 },
    { 7, -294, 0, 21 }, { 10, -227, 0, -60 },
    { 11, -295, 0, -73 }, { 14, -370, 0, -67 },
    { 11, -341, 0, -93 }, { 14, -381, 0, 38 },
    { 0, -440, 0, -27 }, { 6, -316, 0, 76 },
};

static const CrestHallSubWaypoint sRoom9ExitTo10[16] = {
    { 0, 0, 0, 0 }, { 2, -293, 53, -33 },
    { 3, -342, 30, -33 }, { 4, -352, 29, -17 },
    { 5, -352, 0, 50 }, { 6, -344, 0, 63 },
    { 8, -273, 0, 34 }, { 8, -290, 0, 21 },
    { 9, -225, 0, -14 }, { 0, -196, 0, -32 },
    { 9, -204, 0, -33 }, { 10, -290, 0, -72 },
    { 11, -341, 0, -93 }, { 5, -367, 0, 62 },
    { 11, -367, 0, -67 }, { 6, -316, 0, 76 },
};

static const u8 sRoom9SubRouteMatrix[16][8] = {
    { 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U },
    { 0x00U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U },
    { 0x01U, 0x03U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U },
    { 0x02U, 0x20U, 0x44U, 0x44U, 0x44U, 0x44U, 0x44U, 0x44U },
    { 0x03U, 0x33U, 0x05U, 0x55U, 0x55U, 0x55U, 0x55U, 0x55U },
    { 0x04U, 0x44U, 0x40U, 0x66U, 0x66U, 0xDDU, 0xDDU, 0xD6U },
    { 0x05U, 0x55U, 0x55U, 0x07U, 0x88U, 0x85U, 0x55U, 0x5FU },
    { 0x06U, 0x66U, 0x66U, 0x60U, 0x88U, 0x88U, 0x86U, 0x66U },
    { 0x06U, 0x66U, 0x66U, 0x67U, 0x09U, 0x99U, 0x97U, 0x76U },
    { 0x08U, 0x88U, 0x88U, 0x88U, 0x80U, 0xAAU, 0xA8U, 0xA8U },
    { 0x09U, 0x99U, 0x99U, 0x99U, 0x99U, 0x0BU, 0xC9U, 0xB9U },
    { 0x0EU, 0xEEU, 0xEEU, 0xEEU, 0xAAU, 0xA0U, 0xAEU, 0xEEU },
    { 0x0EU, 0xEEU, 0xEEU, 0xEEU, 0xAAU, 0xABU, 0x0EU, 0xEEU },
    { 0x05U, 0x55U, 0x55U, 0x55U, 0x55U, 0xEEU, 0xE0U, 0xE5U },
    { 0x0DU, 0xDDU, 0xDDU, 0xDDU, 0xDDU, 0xBBU, 0xBDU, 0x0DU },
    { 0x06U, 0x66U, 0x66U, 0x66U, 0x66U, 0x66U, 0x66U, 0x60U },
};

static const CrestHallPortalEntry sRoom9SubPortalTable[36] = {
    { 1, 2, -293, 53, -33 }, { 2, 1, -289, 54, -33 },
    { 2, 3, -343, 30, -34 }, { 3, 2, -336, 31, -34 },
    { 3, 4, -356, 29, -17 }, { 4, 3, -355, 30, -21 },
    { 4, 5, -353, 0, 50 }, { 5, 4, -354, 2, 35 },
    { 5, 6, -339, 0, 63 }, { 6, 5, -342, 0, 59 },
    { 5, 13, -372, 0, 62 }, { 13, 5, -367, 0, 62 },
    { 6, 7, -307, 0, 39 }, { 7, 6, -305, 0, 42 },
    { 6, 8, -273, 0, 34 }, { 8, 6, -273, 0, 43 },
    { 6, 15, -315, 0, 78 }, { 15, 6, -316, 0, 76 },
    { 7, 8, -290, 0, 21 }, { 8, 7, -294, 0, 21 },
    { 8, 9, -225, 0, -14 }, { 9, 8, -225, 0, -7 },
    { 9, 10, -227, 0, -60 }, { 10, 9, -227, 0, -55 },
    { 10, 11, -295, 0, -73 }, { 11, 10, -290, 0, -72 },
    { 10, 12, -276, 0, -97 }, { 12, 10, -278, 0, -92 },
    { 11, 12, -342, 0, -96 }, { 12, 11, -341, 0, -93 },
    { 11, 14, -370, 0, -67 }, { 14, 11, -367, 0, -67 },
    { 12, 14, -376, 0, -93 }, { 14, 12, -377, 0, -99 },
    { 13, 14, -381, 0, 38 }, { 14, 13, -380, 0, 42 },
};

static const CrestHallSubWaypoint sRoom34ExitTo33[15] = {
    { 0, 0, 0, 0 }, { 2, 364, 51, -35 },
    { 3, 411, 30, -33 }, { 4, 421, 27, -53 },
    { 5, 424, 0, -115 }, { 13, 441, 0, -127 },
    { 5, 409, 0, -129 }, { 6, 377, 0, -112 },
    { 7, 364, 0, -91 }, { 10, 290, 0, -8 },
    { 11, 363, 0, 9 }, { 14, 443, 0, 4 },
    { 11, 399, 0, 28 }, { 14, 450, 0, -105 },
    { 0, 504, 0, -34 },
};

static const CrestHallSubWaypoint sRoom34ExitTo35[15] = {
    { 0, 0, 0, 0 }, { 2, 364, 51, -35 },
    { 3, 411, 30, -33 }, { 4, 421, 27, -53 },
    { 5, 424, 0, -115 }, { 6, 404, 0, -130 },
    { 0, 388, 0, -147 }, { 6, 377, 0, -112 },
    { 7, 364, 0, -91 }, { 8, 290, 0, -60 },
    { 9, 290, 0, -16 }, { 14, 443, 0, 4 },
    { 11, 399, 0, 28 }, { 5, 434, 0, -127 },
    { 13, 448, 0, -111 },
};

static const CrestHallSubWaypoint sRoom34ExitTo37[15] = {
    { 0, 0, 0, 0 }, { 2, 364, 51, -35 },
    { 3, 411, 30, -33 }, { 4, 421, 27, -53 },
    { 5, 424, 0, -115 }, { 6, 404, 0, -130 },
    { 8, 348, 0, -105 }, { 8, 356, 0, -89 },
    { 9, 290, 0, -55 }, { 0, 265, 0, -30 },
    { 9, 290, 0, -16 }, { 10, 356, 0, 9 },
    { 11, 399, 0, 28 }, { 5, 434, 0, -127 },
    { 13, 448, 0, -111 },
};

static const CrestHallSubWaypoint sRoom34ExitTo38[15] = {
    { 0, 0, 0, 0 }, { 2, 364, 51, -35 },
    { 3, 411, 30, -33 }, { 4, 421, 27, -53 },
    { 5, 424, 0, -115 }, { 13, 441, 0, -127 },
    { 5, 409, 0, -129 }, { 8, 356, 0, -89 },
    { 9, 290, 0, -55 }, { 10, 290, 0, -8 },
    { 12, 341, 0, 32 }, { 12, 401, 0, 33 },
    { 0, 389, 0, 80 }, { 14, 450, 0, -105 },
    { 12, 445, 0, 36 },
};

static const u8 sRoom34SubRouteMatrix[16][8] = {
    { 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U },
    { 0x00U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x20U },
    { 0x01U, 0x03U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x30U },
    { 0x02U, 0x20U, 0x44U, 0x44U, 0x44U, 0x44U, 0x44U, 0x40U },
    { 0x03U, 0x33U, 0x05U, 0x55U, 0x55U, 0x55U, 0x55U, 0x50U },
    { 0x04U, 0x44U, 0x40U, 0x66U, 0x66U, 0xDDU, 0xDDU, 0xD0U },
    { 0x05U, 0x55U, 0x55U, 0x07U, 0x88U, 0x85U, 0x55U, 0x50U },
    { 0x06U, 0x66U, 0x66U, 0x60U, 0x88U, 0x88U, 0x86U, 0x60U },
    { 0x06U, 0x66U, 0x66U, 0x67U, 0x09U, 0x99U, 0x97U, 0x70U },
    { 0x08U, 0x88U, 0x88U, 0x88U, 0x80U, 0xAAU, 0xA8U, 0xA0U },
    { 0x09U, 0x99U, 0x99U, 0x99U, 0x99U, 0x0BU, 0xC9U, 0xB0U },
    { 0x0EU, 0xEEU, 0xEEU, 0xEEU, 0xAAU, 0xA0U, 0xAEU, 0xE0U },
    { 0x0EU, 0xEEU, 0xEEU, 0xEEU, 0xAAU, 0xABU, 0x0EU, 0xE0U },
    { 0x05U, 0x55U, 0x55U, 0x55U, 0x55U, 0xEEU, 0xE0U, 0xE0U },
    { 0x0DU, 0xDDU, 0xDDU, 0xDDU, 0xDDU, 0xBBU, 0xBDU, 0x00U },
    { 0x06U, 0x66U, 0x66U, 0x66U, 0x66U, 0x66U, 0x66U, 0x60U },
};

static const CrestHallPortalEntry sRoom34SubPortalTable[34] = {
    { 1, 2, 364, 51, -35 }, { 2, 1, 356, 54, -34 },
    { 2, 3, 411, 30, -33 }, { 3, 2, 403, 32, -33 },
    { 3, 4, 421, 27, -53 }, { 4, 3, 421, 30, -44 },
    { 4, 5, 424, 0, -115 }, { 5, 4, 422, 3, -102 },
    { 5, 6, 404, 0, -130 }, { 6, 5, 409, 0, -129 },
    { 5, 13, 441, 0, -127 }, { 13, 5, 434, 0, -127 },
    { 6, 7, 377, 0, -105 }, { 7, 6, 377, 0, -112 },
    { 6, 8, 348, 0, -105 }, { 8, 6, 345, 0, -112 },
    { 7, 8, 356, 0, -89 }, { 8, 7, 364, 0, -91 },
    { 8, 9, 290, 0, -55 }, { 9, 8, 290, 0, -60 },
    { 9, 10, 290, 0, -8 }, { 10, 9, 290, 0, -16 },
    { 10, 11, 363, 0, 9 }, { 11, 10, 356, 0, 9 },
    { 10, 12, 341, 0, 32 }, { 12, 10, 339, 0, 25 },
    { 11, 12, 401, 0, 33 }, { 12, 11, 399, 0, 28 },
    { 11, 14, 443, 0, 4 }, { 14, 11, 433, 0, 4 },
    { 12, 14, 444, 0, 28 }, { 14, 12, 444, 0, 36 },
    { 13, 14, 450, 0, -105 }, { 14, 13, 448, 0, -111 },
};

static const CrestHallSubWaypoint sRoom30ExitTo29[9] = {
    { 0, 0, 0, 0 }, { 0, 442, 0, -502 },
    { 1, 479, 0, -435 }, { 2, 848, 0, -429 },
    { 5, 755, 0, -603 }, { 6, 693, 0, -671 },
    { 7, 619, 0, -674 }, { 8, 556, 0, -602 },
    { 1, 501, 0, -603 },
};

static const CrestHallSubWaypoint sRoom30ExitTo31[9] = {
    { 0, 0, 0, 0 }, { 2, 479, 0, -426 },
    { 0, 716, 0, -374 }, { 2, 848, 0, -429 },
    { 3, 823, 0, -602 }, { 4, 764, 0, -604 },
    { 5, 703, 0, -672 }, { 8, 556, 0, -602 },
    { 1, 501, 0, -603 },
};

static const u8 sRoom30SubRouteMatrix[10][8] = {
    { 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U },
    { 0x00U, 0x22U, 0x88U, 0x88U, 0x82U, 0x00U, 0x00U, 0x00U },
    { 0x01U, 0x03U, 0x33U, 0x11U, 0x13U, 0x00U, 0x00U, 0x00U },
    { 0x02U, 0x20U, 0x44U, 0x44U, 0x44U, 0x00U, 0x00U, 0x00U },
    { 0x05U, 0x33U, 0x05U, 0x55U, 0x55U, 0x00U, 0x00U, 0x00U },
    { 0x06U, 0x44U, 0x40U, 0x66U, 0x66U, 0x00U, 0x00U, 0x00U },
    { 0x07U, 0x75U, 0x55U, 0x07U, 0x77U, 0x00U, 0x00U, 0x00U },
    { 0x08U, 0x86U, 0x66U, 0x60U, 0x88U, 0x00U, 0x00U, 0x00U },
    { 0x01U, 0x17U, 0x77U, 0x77U, 0x01U, 0x00U, 0x00U, 0x00U },
    { 0x01U, 0x33U, 0x33U, 0x33U, 0x30U, 0x00U, 0x00U, 0x00U },
};

static const CrestHallPortalEntry sRoom30SubPortalTable[18] = {
    { 1, 2, 479, 0, -426 }, { 2, 1, 479, 0, -435 },
    { 2, 3, 846, 0, -436 }, { 3, 2, 846, 0, -429 },
    { 3, 4, 814, 0, -601 }, { 4, 3, 823, 0, -601 },
    { 4, 5, 755, 0, -603 }, { 5, 4, 764, 0, -603 },
    { 5, 6, 693, 0, -671 }, { 6, 5, 703, 0, -671 },
    { 6, 7, 619, 0, -674 }, { 7, 6, 624, 0, -675 },
    { 7, 8, 556, 0, -602 }, { 8, 7, 564, 0, -605 },
    { 8, 1, 501, 0, -603 }, { 1, 8, 510, 0, -603 },
    { 3, 9, 850, 0, -500 }, { 9, 3, 850, 0, -500 },
};

static const CrestHallCorridorClamp sCorridorClampTable[58] = {
    { -1, 0, 0, 0 }, { -1, 0, 0, 0 },
    { 0, -820, -480, -31 }, { 2, -320, -95, -618 },
    { -1, 0, 0, 0 }, { -1, 0, 0, 0 },
    { -1, 0, 0, 0 }, { -1, 0, 0, 0 },
    { -1, 0, 0, 0 }, { -1, 0, 0, 0 },
    { 0, -168, 68, -30 }, { 2, 22, 180, 114 },
    { 0, -20, 212, 231 }, { 2, 157, 190, -72 },
    { -1, 0, 0, 0 }, { 2, 273, 306, 261 },
    { -1, 0, 0, 0 }, { -1, 0, 0, 0 },
    { 2, -440, -286, -365 }, { 0, -309, -241, -495 },
    { 2, -618, -432, -186 }, { 0, -131, -52, -666 },
    { 0, -134, 90, -385 }, { 2, -334, -306, 21 },
    { -1, 0, 0, 0 }, { 2, -620, -431, 145 },
    { 0, 25, 150, -666 }, { 0, 196, 246, -666 },
    { 2, -620, -560, 300 }, { 0, 352, 424, -511 },
    { -1, 0, 0, 0 }, { 2, -360, -75, 723 },
    { 0, 800, 857, -230 }, { 0, 520, 670, -30 },
    { -1, 0, 0, 0 }, { 2, -202, -160, 388 },
    { -1, 0, 0, 0 }, { 0, 173, 248, -34 },
    { 2, 90, 133, 391 }, { 0, 430, 870, 172 },
    { -1, 0, 0, 0 }, { 2, 212, 262, 553 },
    { -1, 0, 0, 0 }, { -1, 0, 0, 0 },
    { -1, 0, 0, 0 }, { -1, 0, 0, 0 },
    { -1, 0, 0, 0 }, { -1, 0, 0, 0 },
    { -1, 0, 0, 0 }, { -1, 0, 0, 0 },
    { -1, 0, 0, 0 }, { -1, 0, 0, 0 },
    { -1, 0, 0, 0 }, { -1, 0, 0, 0 },
    { -1, 0, 0, 0 }, { -1, 0, 0, 0 },
    { -1, 0, 0, 0 }, { -1, 0, 0, 0 },
};

void StageCrestHall_Leaf_0027(s32 unused_a, s32 unused_b, s32 unused_c, s32 unused_d) {
    (void)unused_a;
    (void)unused_b;
    (void)unused_c;
    (void)unused_d;
}

void StageCrestHall_Leaf_0028(s32 unused_a, s32 unused_b, s32 unused_c, s32 unused_d) {
    (void)unused_a;
    (void)unused_b;
    (void)unused_c;
    (void)unused_d;
}

void StageCrestHall_Leaf_0029(void) {
    sTreeSearchState.found = 0;
    sTreeSearchState.matched_node = NULL;
}

void StageCrestHall_Step_0030(void *tree_base, void *current_node, s16 target_id) {
    CrestHallTreeNode *nodes = tree_base;
    CrestHallTreeNode *node = current_node;
    s32 child_slot;

    if (sTreeSearchState.found == 1) {
        return;
    }

    if ((s32)target_id == node->node_id) {
        sTreeSearchState.found = 1;
        sTreeSearchState.matched_node = node;
        return;
    }

    for (child_slot = 0; child_slot < 3; child_slot++) {
        s32 child_index = node->children[child_slot];

        if (child_index != 0) {
            StageCrestHall_Step_0030(nodes, &nodes[child_index], target_id);
            if (sTreeSearchState.found == 1) {
                return;
            }
        }
    }
}

s16 StageCrestHall_Step_0031(void *tree_base, s16 start_id, s16 dest_id) {
    CrestHallTreeNode *nodes = tree_base;
    CrestHallTreeNode *cursor;
    s16 next_hop;

    if (start_id == dest_id) {
        return 0;
    }

    StageCrestHall_Leaf_0029();
    StageCrestHall_Step_0030(nodes, &nodes[1], dest_id);
    if (sTreeSearchState.found == 0) {
        return -1;
    }

    cursor = sTreeSearchState.matched_node;
    next_hop = 0;
    StageCrestHall_Leaf_0029();
    CoreObj_Leaf_0010(sVisitedNodes, 0x80U);

    for (;;) {
        s32 cur_id = cursor->node_id;
        s32 child_slot;

        if ((s32)start_id == cur_id) {
            sTreeSearchState.found = 1;
            sTreeSearchState.matched_node = cursor;
            return next_hop;
        }

        sVisitedNodes[cur_id] = 1;
        next_hop = (s16)cur_id;

        for (child_slot = 0; child_slot < 3; child_slot++) {
            s32 child_id = cursor->children[child_slot];

            if ((child_id != 0) && (sVisitedNodes[child_id] == 0) && ((s32)start_id >= child_id)) {
                cursor = &nodes[child_id];
                break;
            }
        }

        if (child_slot < 3) {
            continue;
        }

        if (cursor->parent == 0) {
            return -1;
        }

        cursor = &nodes[cursor->parent];
    }
}

s16 StageCrestHall_Step_0032(s16 start_room, s16 dest_room) {
    s16 start_node = 0;
    s16 dest_node = 0;
    s32 idx;
    s16 next_node;

    for (idx = 0; idx < 14; idx++) {
        s16 room_id = sZone1RoomMap[idx].room_id;

        if (start_room == room_id) {
            start_node = sZone1RoomMap[idx].node_id;
        }
        if (dest_room == room_id) {
            dest_node = sZone1RoomMap[idx].node_id;
        }
    }

    next_node = StageCrestHall_Step_0031(sZone1Tree, start_node, dest_node);
    return sZone1RoomMap[next_node].room_id;
}

s16 StageCrestHall_Step_0033(s16 start_room, s16 dest_room) {
    s16 start_node = 0;
    s16 dest_node = 0;
    s32 idx;
    s16 next_node;

    for (idx = 0; idx < 27; idx++) {
        s16 room_id = sZone2RoomMap[idx].room_id;

        if (start_room == room_id) {
            start_node = sZone2RoomMap[idx].node_id;
        }
        if (dest_room == room_id) {
            dest_node = sZone2RoomMap[idx].node_id;
        }
    }

    next_node = StageCrestHall_Step_0031(sZone2Tree, start_node, dest_node);
    return sZone2RoomMap[next_node].room_id;
}

void StageCrestHall_Math_0034(
    s16 src_room,
    s16 src_sub,
    s16 dst_room,
    s16 dst_sub,
    void *out_pos_ptr,
    void *out_next_room_ptr,
    void *out_flag_ptr
) {
    Vec3f *out_pos = out_pos_ptr;
    s16 *out_next_room = out_next_room_ptr;
    s16 *out_flag = out_flag_ptr;
    s16 next_room;
    s32 idx;

    *out_next_room = -1;
    *out_flag = 0;

    if ((dst_room == 5) || (dst_room == 6)) {
        return;
    }

    next_room = StageCrestHall_Step_0032(src_room, dst_room);
    if (next_room != 0) {
        for (idx = 0; idx < 24; idx++) {
            if ((src_room == sZone1PortalTable[idx].from_id) &&
                (next_room == sZone1PortalTable[idx].to_id)) {
                out_pos->x = (f32)sZone1PortalTable[idx].x;
                out_pos->y = (f32)sZone1PortalTable[idx].y;
                out_pos->z = (f32)sZone1PortalTable[idx].z;
                break;
            }
        }

        if (src_room == 9) {
            if (next_room == 2) {
                out_pos->x = (f32)sRoom9ExitTo2[src_sub].x;
                out_pos->y = (f32)sRoom9ExitTo2[src_sub].y;
                out_pos->z = (f32)sRoom9ExitTo2[src_sub].z;
            } else if (next_room == 10) {
                out_pos->x = (f32)sRoom9ExitTo10[src_sub].x;
                out_pos->y = (f32)sRoom9ExitTo10[src_sub].y;
                out_pos->z = (f32)sRoom9ExitTo10[src_sub].z;
            }
        }
    } else if (src_room == 9) {
        u8 packed = sRoom9SubRouteMatrix[src_sub][dst_sub / 2];
        s16 next_sub = ((dst_sub & 1) != 0)
            ? (s16)(packed & 0xFU)
            : (s16)((packed >> 4) & 0xFU);

        for (idx = 0; idx < 36; idx++) {
            if ((src_sub == sRoom9SubPortalTable[idx].from_id) &&
                (next_sub == sRoom9SubPortalTable[idx].to_id)) {
                out_pos->x = (f32)sRoom9SubPortalTable[idx].x;
                out_pos->y = (f32)sRoom9SubPortalTable[idx].y;
                out_pos->z = (f32)sRoom9SubPortalTable[idx].z;
                break;
            }
        }
    }

    *out_next_room = next_room;
}

void StageCrestHall_Math_0035(
    s16 src_room,
    s16 src_sub,
    s16 dst_room,
    s16 dst_sub,
    void *out_pos_ptr,
    void *out_next_room_ptr,
    void *out_flag_ptr
) {
    Vec3f *out_pos = out_pos_ptr;
    s16 *out_next_room = out_next_room_ptr;
    s16 *out_flag = out_flag_ptr;
    s16 next_room;
    s32 idx;

    *out_next_room = -1;
    *out_flag = 0;

    next_room = StageCrestHall_Step_0033(src_room, dst_room);
    if (next_room != 0) {
        for (idx = 0; idx < 50; idx++) {
            if ((src_room == sZone2PortalTable[idx].from_id) &&
                (next_room == sZone2PortalTable[idx].to_id)) {
                out_pos->x = (f32)sZone2PortalTable[idx].x;
                out_pos->y = (f32)sZone2PortalTable[idx].y;
                out_pos->z = (f32)sZone2PortalTable[idx].z;
                break;
            }
        }

        if (src_room == CREST_HALL_ROOM_34) {
            switch (next_room) {
            case CREST_HALL_ROOM_33:
                out_pos->x = (f32)sRoom34ExitTo33[src_sub].x;
                out_pos->y = (f32)sRoom34ExitTo33[src_sub].y;
                out_pos->z = (f32)sRoom34ExitTo33[src_sub].z;
                break;
            case CREST_HALL_ROOM_35:
                out_pos->x = (f32)sRoom34ExitTo35[src_sub].x;
                out_pos->y = (f32)sRoom34ExitTo35[src_sub].y;
                out_pos->z = (f32)sRoom34ExitTo35[src_sub].z;
                break;
            case CREST_HALL_ROOM_37:
                out_pos->x = (f32)sRoom34ExitTo37[src_sub].x;
                out_pos->y = (f32)sRoom34ExitTo37[src_sub].y;
                out_pos->z = (f32)sRoom34ExitTo37[src_sub].z;
                break;
            case CREST_HALL_ROOM_38:
                out_pos->x = (f32)sRoom34ExitTo38[src_sub].x;
                out_pos->y = (f32)sRoom34ExitTo38[src_sub].y;
                out_pos->z = (f32)sRoom34ExitTo38[src_sub].z;
                break;
            default:
                break;
            }
        }

        if (src_room == CREST_HALL_ROOM_30) {
            switch (next_room) {
            case CREST_HALL_ROOM_29:
                out_pos->x = (f32)sRoom30ExitTo29[src_sub].x;
                out_pos->y = (f32)sRoom30ExitTo29[src_sub].y;
                out_pos->z = (f32)sRoom30ExitTo29[src_sub].z;
                break;
            case CREST_HALL_ROOM_31:
                out_pos->x = (f32)sRoom30ExitTo31[src_sub].x;
                out_pos->y = (f32)sRoom30ExitTo31[src_sub].y;
                out_pos->z = (f32)sRoom30ExitTo31[src_sub].z;
                break;
            default:
                break;
            }
        }
    } else {
        if (src_room == 34) {
            u8 packed = sRoom34SubRouteMatrix[src_sub][dst_sub / 2];
            s16 next_sub = ((dst_sub & 1) != 0)
                ? (s16)(packed & 0xFU)
                : (s16)((packed >> 4) & 0xFU);

            for (idx = 0; idx < 34; idx++) {
                if ((src_sub == sRoom34SubPortalTable[idx].from_id) &&
                    (next_sub == sRoom34SubPortalTable[idx].to_id)) {
                    out_pos->x = (f32)sRoom34SubPortalTable[idx].x;
                    out_pos->y = (f32)sRoom34SubPortalTable[idx].y;
                    out_pos->z = (f32)sRoom34SubPortalTable[idx].z;
                    break;
                }
            }
        }

        if (src_room == 30) {
            u8 packed = sRoom30SubRouteMatrix[src_sub][dst_sub / 2];
            s16 next_sub = ((dst_sub & 1) != 0)
                ? (s16)(packed & 0xFU)
                : (s16)((packed >> 4) & 0xFU);

            for (idx = 0; idx < 18; idx++) {
                if ((src_sub == sRoom30SubPortalTable[idx].from_id) &&
                    (next_sub == sRoom30SubPortalTable[idx].to_id)) {
                    out_pos->x = (f32)sRoom30SubPortalTable[idx].x;
                    out_pos->y = (f32)sRoom30SubPortalTable[idx].y;
                    out_pos->z = (f32)sRoom30SubPortalTable[idx].z;
                    break;
                }
            }
        }
    }

    *out_next_room = next_room;
}

void StageCrestHall_Math_0036(
    void *actor_node,
    s32 approach_mode,
    void *target_pos_ptr,
    s32 target_rot_bits,
    void *out_dist_ptr,
    s32 out_speed_bits,
    s32 out_vel_bits,
    s32 out_yaw_bits
) {
    CrestHallActorNode *actor = actor_node;
    CrestHallEntityBody *body = actor->body;
    f32 *out_dist = out_dist_ptr;
    Vec3f goal_pos;
    Vec3f *self_pos = &body->pos;
    s16 goal_zone = 0;
    s16 goal_room = 0;
    s16 goal_sub = 0;
    s16 self_zone = 0;
    s16 self_room = 0;
    s16 self_sub = 0;
    void *target_rot = NULL;
    void *out_speed = NULL;
    void *out_vel = NULL;
    void *out_yaw = NULL;
    size_t copy_size = sizeof(target_rot_bits) < sizeof(target_rot)
        ? sizeof(target_rot_bits)
        : sizeof(target_rot);

    CoreObj_Leaf_0011(target_pos_ptr, &goal_pos, 0xCU);
    *out_dist = GfxVfx_Math_0133(&goal_pos, self_pos);

    StageCrestHall_Math_0025(&goal_pos, &goal_zone, &goal_room, &goal_sub);
    StageCrestHall_Math_0025(self_pos, &self_zone, &self_room, &self_sub);

    if (goal_zone != self_zone) {
        return;
    }

    memcpy(&target_rot, &target_rot_bits, copy_size);
    memcpy(&out_speed, &out_speed_bits, copy_size);
    memcpy(&out_vel, &out_vel_bits, copy_size);
    memcpy(&out_yaw, &out_yaw_bits, copy_size);

    if ((goal_room == self_room) && (goal_sub == self_sub)) {
        StageCrestHall_Math_0038(
            actor_node,
            self_room,
            self_sub,
            goal_room,
            goal_sub,
            (s16)approach_mode,
            &goal_pos,
            target_rot,
            out_speed,
            out_vel,
            out_yaw
        );
        return;
    }

    switch (self_zone) {
    case CREST_HALL_ZONE_1: {
        s16 next_room = 0;
        s16 route_flag = 0;

        StageCrestHall_Math_0034(self_room, self_sub, goal_room, goal_sub, &goal_pos, &next_room, &route_flag);
        if (next_room != -1) {
            StageCrestHall_Math_0037(
                actor_node,
                self_room,
                self_sub,
                goal_room,
                goal_sub,
                &goal_pos,
                target_rot_bits,
                out_speed,
                out_vel,
                out_yaw
            );
        }
        break;
    }
    case CREST_HALL_ZONE_2: {
        s16 next_room = 0;
        s16 route_flag = 0;

        StageCrestHall_Math_0035(self_room, self_sub, goal_room, goal_sub, &goal_pos, &next_room, &route_flag);
        if (next_room != -1) {
            StageCrestHall_Math_0037(
                actor_node,
                self_room,
                self_sub,
                goal_room,
                goal_sub,
                &goal_pos,
                target_rot_bits,
                out_speed,
                out_vel,
                out_yaw
            );
        }
        break;
    }
    default:
        break;
    }
}

s32 StageCrestHall_Math_0037(
    void *actor_node,
    s16 self_room,
    s16 self_sub,
    s16 goal_room,
    s16 goal_sub,
    void *waypoint_ptr,
    s32 target_rot_bits,
    void *out_speed_ptr,
    void *out_vel_ptr,
    void *out_yaw_ptr
) {
    CrestHallActorNode *actor = actor_node;
    CrestHallEntityBody *body = actor->body;
    f32 *out_speed = out_speed_ptr;
    Vec3f *out_vel = out_vel_ptr;
    s16 *out_yaw = out_yaw_ptr;
    Vec3f target_pos;
    Vec3f *self_pos = &body->pos;
    s16 clamp_axis = -1;
    f32 clamp_val = 0.0f;
    s16 desired_yaw;
    s16 steered_yaw;

    (void)target_rot_bits;

    CoreObj_Leaf_0011(waypoint_ptr, &target_pos, 0xCU);
    StageCrestHall_Math_0039(self_pos, &clamp_axis, &clamp_val);

    if (clamp_axis == 0) {
        target_pos.x = clamp_val;
    } else if (clamp_axis == 1) {
        target_pos.y = clamp_val;
    } else if (clamp_axis == 2) {
        target_pos.z = clamp_val;
    }

    if (self_room == 2) {
        if ((body->pos.x > -580.0f) && (body->pos.x < -450.0f)) {
            target_pos.z = -30.0f;
            if ((body->pos.x < -540.0f) && (target_pos.x > -510.0f)) {
                target_pos.x = -510.0f;
            }
        }
    }

    if (self_room == 3) {
        if ((body->pos.z > -190.0f) && (body->pos.z < -70.0f)) {
            target_pos.x = -617.0f;
        }
    }

    if (self_room == 22) {
        if ((body->pos.x < -120.0f) && (body->pos.x > -160.0f)) {
            target_pos.z = -385.0f;
        }
    }

    if ((self_room == 30) && (self_sub == 3) && (goal_room == 30) && (goal_sub == 9)) {
        if ((body->pos.z < -450.0f) && (body->pos.z > -560.0f)) {
            target_pos.x = 850.0f;
        }
    }

    desired_yaw = GfxVfx_Math_0128(&target_pos, self_pos);
    steered_yaw = GfxVfx_Leaf_0125(desired_yaw, body->rot.y, 0x1000);
    GfxVfx_Math_0131(out_vel, steered_yaw, 2.0f);
    out_vel->y = 0.0f;
    *out_speed = 2.0f;
    *out_yaw = steered_yaw;
    return 2;
}

s32 StageCrestHall_Math_0038(
    void *actor_node,
    s16 self_room,
    s16 self_sub,
    s16 goal_room,
    s16 goal_sub,
    s16 approach_mode,
    void *waypoint_ptr,
    void *target_rot_ptr,
    void *out_speed_ptr,
    void *out_vel_ptr,
    void *out_yaw_ptr
) {
    CrestHallActorNode *actor = actor_node;
    CrestHallEntityBody *body = actor->body;
    Vec3s *target_rot = target_rot_ptr;
    f32 *out_speed = out_speed_ptr;
    Vec3f *out_vel = out_vel_ptr;
    s16 *out_yaw = out_yaw_ptr;
    Vec3f target_pos;
    Vec3f goal_pos;
    Vec3f *self_pos = &body->pos;
    s16 clamp_axis = -1;
    f32 clamp_val = 0.0f;
    f32 dist;
    f32 dx;
    f32 dz;
    f32 speed;
    s16 desired_yaw;
    s16 steered_yaw;

    CoreObj_Leaf_0011(waypoint_ptr, &target_pos, 0xCU);
    StageCrestHall_Math_0039(self_pos, &clamp_axis, &clamp_val);

    if (clamp_axis == 0) {
        target_pos.x = clamp_val;
    } else if (clamp_axis == 1) {
        target_pos.y = clamp_val;
    } else if (clamp_axis == 2) {
        target_pos.z = clamp_val;
    }

    if (self_room == 2) {
        if ((body->pos.x > -580.0f) && (body->pos.x < -450.0f)) {
            target_pos.z = -30.0f;
            if ((body->pos.x < -540.0f) && (target_pos.x > -510.0f)) {
                target_pos.x = -510.0f;
            }
        }
    }

    if (self_room == 22) {
        if ((body->pos.x < -120.0f) && (body->pos.x > -160.0f)) {
            target_pos.z = -385.0f;
        }
    }

    if ((self_room == 30) && (goal_room == 30) && (self_sub == 3) && (goal_sub == 3)) {
        f32 self_z = body->pos.z;

        if (((self_z < -480.0f) && (target_pos.z > -480.0f)) ||
            ((self_z > -480.0f) && (target_pos.z < -480.0f)) ||
            ((self_z < -532.0f) && (target_pos.z > -532.0f)) ||
            ((self_z > -532.0f) && (target_pos.z < -532.0f))) {
            target_pos.x = 850.0f;
        }
    }

    if (approach_mode == 0) {
        CoreObj_Leaf_0011(&target_pos, &goal_pos, 0xCU);
    } else {
        Vec3f side_offset;

        GfxVfx_Math_0131(&side_offset, (s16)(target_rot->y + 0x4000), 7.0f);
        goal_pos.x = side_offset.x + target_pos.x;
        goal_pos.y = target_pos.y;
        goal_pos.z = side_offset.z + target_pos.z;
    }

    dist = GfxVfx_Math_0133(&goal_pos, self_pos);
    desired_yaw = GfxVfx_Math_0128(&goal_pos, self_pos);

    dx = (body->pos.x < goal_pos.x) ? -(body->pos.x - goal_pos.x) : (body->pos.x - goal_pos.x);
    if (dx < 2.0f) {
        dz = (body->pos.z < goal_pos.z) ? -(body->pos.z - goal_pos.z) : (body->pos.z - goal_pos.z);
        if (dz < 2.0f) {
            *out_yaw = GfxVfx_Leaf_0125(target_rot->y, body->rot.y, 0x800);
            return 0;
        }
    }

    if (dist < 20.0f) {
        steered_yaw = GfxVfx_Leaf_0125(desired_yaw, body->rot.y, 0x800);
    } else {
        steered_yaw = GfxVfx_Leaf_0125(desired_yaw, body->rot.y, 0x800);
    }

    if (dist < 15.0f) {
        speed = 0.5f;
    } else if (dist < 30.0f) {
        speed = 1.0f;
    } else {
        speed = 1.5f;
    }

    GfxVfx_Math_0131(out_vel, steered_yaw, speed);
    out_vel->y = 0.0f;
    *out_speed = speed;
    *out_yaw = steered_yaw;
    return 1;
}

void *StageCrestHall_Math_0039(void *pos_ptr, void *out_axis_ptr, void *out_val_ptr) {
    Vec3f *pos = pos_ptr;
    s16 *out_axis = out_axis_ptr;
    f32 *out_val = out_val_ptr;
    s16 zone_id = 0;
    s16 room_id = 0;
    s16 sub_id = 0;
    const CrestHallCorridorClamp *clamp;

    StageCrestHall_Math_0025(pos, &zone_id, &room_id, &sub_id);
    *out_axis = -1;

    clamp = &sCorridorClampTable[room_id];
    if (clamp->axis == -1) {
        return NULL;
    }

    switch (room_id) {
    case CREST_HALL_ROOM_02:
        if ((-836.0f <= pos->x) && (pos->x <= -770.0f)) {
            *out_val = -34.0f;
            *out_axis = 2;
        }
        if ((-690.0f <= pos->x) && (pos->x <= -663.0f)) {
            *out_val = -34.0f;
            *out_axis = 2;
        }
        if ((-579.0f <= pos->x) && (pos->x <= -455.0f)) {
            *out_val = -34.0f;
            *out_axis = 2;
        }
        break;
    case CREST_HALL_ROOM_03:
        if ((-200.0f <= pos->z) && (pos->z <= -70.0f)) {
            *out_val = -620.0f;
            *out_axis = 0;
        }
        if (-283.0f <= pos->z) {
            if (pos->z <= -347.0f) {
                *out_val = -620.0f;
                *out_axis = 0;
            }
        }
        break;
    case CREST_HALL_ROOM_10:
        if ((-193.0f <= pos->x) && (pos->x <= 78.0f)) {
            *out_val = -34.0f;
            *out_axis = 2;
        }
        break;
    case CREST_HALL_ROOM_12:
        if ((-36.0f <= pos->x) && (pos->x <= 80.0f)) {
            *out_val = 232.0f;
            *out_axis = 2;
        }
        if ((152.0f <= pos->x) && (pos->x <= 222.0f)) {
            *out_val = 232.0f;
            *out_axis = 2;
        }
        break;
    case CREST_HALL_ROOM_20:
        if ((-625.0f <= pos->z) && (pos->z <= -541.0f)) {
            *out_val = -187.0f;
            *out_axis = 0;
        }
        if ((-451.0f <= pos->z) && (pos->z <= -422.0f)) {
            *out_val = -187.0f;
            *out_axis = 0;
        }
        break;
    case CREST_HALL_ROOM_22:
        if ((-142.0f <= pos->x) && (pos->x <= -19.0f)) {
            *out_val = -385.0f;
            *out_axis = 2;
        }
        if ((57.0f <= pos->x) && (pos->x <= 99.0f)) {
            *out_val = -385.0f;
            *out_axis = 2;
        }
        break;
    case CREST_HALL_ROOM_31:
        if ((-362.0f <= pos->z) && (pos->z <= -267.0f)) {
            *out_val = 722.0f;
            *out_axis = 0;
        }
        if ((-205.0f <= pos->z) && (pos->z <= -73.0f)) {
            *out_val = 722.0f;
            *out_axis = 0;
        }
        break;
    case CREST_HALL_ROOM_39:
        if ((430.0f <= pos->x) && (pos->x <= 511.0f)) {
            *out_val = 176.0f;
            *out_axis = 2;
        }
        if ((593.0f <= pos->x) && (pos->x <= 876.0f)) {
            *out_val = 176.0f;
            *out_axis = 2;
        }
        break;
    default: {
        f32 coord;

        if (clamp->axis == 0) {
            coord = pos->x;
        } else if (clamp->axis == 1) {
            coord = pos->y;
        } else {
            coord = pos->z;
        }

        if (((f32)clamp->min_coord <= coord) && (coord <= (f32)clamp->max_coord)) {
            *out_axis = (s16)(2 - clamp->axis);
            *out_val = (f32)clamp->clamp_coord;
        }
        break;
    }
    }

    return NULL;
}

s32 StageCrestHall_Step_0040(void) {
    void *raw_actor = NULL;
    void *work_handle = NULL;
    CrestHallActorNode *actor;
    size_t actor_copy_size = sizeof(gGameState.state_field_2B6C) < sizeof(raw_actor)
        ? sizeof(gGameState.state_field_2B6C)
        : sizeof(raw_actor);
    size_t work_copy_size = sizeof(gWorkMem_0490) < sizeof(work_handle)
        ? sizeof(gWorkMem_0490)
        : sizeof(work_handle);

    sDemoState.cutscene_flag = 0;
    if ((gGameState.state_field_2BD0 & 1) != 0) {
        return 0;
    }

    memcpy(&raw_actor, &gGameState.state_field_2B6C, actor_copy_size);
    actor = raw_actor;
    if (actor->data->state_id != 0x18) {
        sDemoState.stage_timer = 0;
        PlayerCore_Leaf_0109(actor);

        memcpy(&work_handle, &gWorkMem_0490, work_copy_size);
        PlayerCore_Leaf_0088(work_handle, 0x18);
        PlayerCore_Leaf_0112(work_handle, 1);

        if (sDemoState.phase_count >= 2) {
            Archive_Leaf_0011(0x4000, 8, 0, 0, 0);
        }
        return 1;
    }

    return 0;
}

s32 StageCrestHall_Math_0041(void *actor_node) {
    CrestHallActorNode *actor = actor_node;
    CrestHallActorData *data = actor->data;
    void *raw_player = NULL;
    void *work_handle = NULL;
    CrestHallEntityBody *player_body;
    CrestHallEntityBody *bone_part;
    Vec3f bone_pos;
    Vec3f forward_offset;
    Vec3f dest_pos;
    size_t player_copy_size = sizeof(gWorkMem_0460) < sizeof(raw_player)
        ? sizeof(gWorkMem_0460)
        : sizeof(raw_player);
    size_t work_copy_size = sizeof(gWorkMem_0490) < sizeof(work_handle)
        ? sizeof(gWorkMem_0490)
        : sizeof(work_handle);

    memcpy(&raw_player, &gWorkMem_0460, player_copy_size);
    player_body = raw_player;
    bone_part = player_body->child->child->child;
    CoreObj_Leaf_0011(&bone_part->bone_pos, &bone_pos, 0xCU);

    GfxVfx_Math_0131(&forward_offset, player_body->rot.y, 5.0f);
    dest_pos.x = forward_offset.x + bone_pos.x;
    dest_pos.y = bone_pos.y;
    dest_pos.z = forward_offset.z + bone_pos.z;

    PlayerCore_Step_0043(actor_node, &dest_pos);
    GfxVfx_Leaf_0136(&bone_pos, &bone_pos, &data->anchor_pos);
    Archive_Step_0107(&bone_pos);
    PlayerCore_Step_0095(actor_node, &bone_pos);

    memcpy(&work_handle, &gWorkMem_0490, work_copy_size);
    PlayerCore_Step_0110(work_handle);
    PlayerCore_Leaf_0112(work_handle, 0);
    return 0;
}

void StageCrestHall_Leaf_0042(s32 unused_param) {
    (void)unused_param;
}

void StageCrestHall_Step_0043(void *actor_node, void *out_anchor_pos, void *out_secondary_pos) {
    CrestHallActorNode *actor = actor_node;
    CrestHallActorData *data = actor->data;

    CoreObj_Leaf_0011(&data->anchor_pos, out_anchor_pos, 0xCU);
    CoreObj_Leaf_0011(&data->secondary_pos, out_secondary_pos, 0xCU);
}
