#ifndef STAGE_CREST_HALL_ALPHA_H
#define STAGE_CREST_HALL_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* Crest Hall navigation zones and room identifiers */
typedef enum CrestHallZoneId {
    CREST_HALL_ZONE_1 = 1,
    CREST_HALL_ZONE_2 = 2
} CrestHallZoneId;

typedef enum CrestHallRoomId {
    CREST_HALL_ROOM_02 = 2,
    CREST_HALL_ROOM_03 = 3,
    CREST_HALL_ROOM_09 = 9,
    CREST_HALL_ROOM_10 = 10,
    CREST_HALL_ROOM_12 = 12,
    CREST_HALL_ROOM_20 = 20,
    CREST_HALL_ROOM_22 = 22,
    CREST_HALL_ROOM_29 = 29,
    CREST_HALL_ROOM_30 = 30,
    CREST_HALL_ROOM_31 = 31,
    CREST_HALL_ROOM_33 = 33,
    CREST_HALL_ROOM_34 = 34,
    CREST_HALL_ROOM_35 = 35,
    CREST_HALL_ROOM_37 = 37,
    CREST_HALL_ROOM_38 = 38,
    CREST_HALL_ROOM_39 = 39
} CrestHallRoomId;

/* Room-graph tree node for Crest Hall navigation */
typedef struct CrestHallTreeNode {
    s32 node_id;
    s32 children[3];
    s32 parent;
} CrestHallTreeNode;

/* Active tree search state */
typedef struct CrestHallTreeSearchState {
    s32 found;
    CrestHallTreeNode *matched_node;
} CrestHallTreeSearchState;

/* Mapping between room-graph node index and stage room ID */
typedef struct CrestHallRoomNodeMap {
    s16 node_id;
    s16 room_id;
} CrestHallRoomNodeMap;

/* Directed transition waypoint between two rooms or sub-zones */
typedef struct CrestHallPortalEntry {
    s16 from_id;
    s16 to_id;
    s16 x;
    s16 y;
    s16 z;
} CrestHallPortalEntry;

/* Exit waypoint table entry indexed by sub-zone */
typedef struct CrestHallSubWaypoint {
    s16 next_sub;
    s16 x;
    s16 y;
    s16 z;
} CrestHallSubWaypoint;

/* Corridor axis clamp bounds per room */
typedef struct CrestHallCorridorClamp {
    s16 axis;
    s16 min_coord;
    s16 max_coord;
    s16 clamp_coord;
} CrestHallCorridorClamp;

/* Stage-specific actor payload referenced at offset 0x34 */
typedef struct CrestHallActorData {
    s32 header_00;
    s32 state_id;
    s32 reserved_08[4];
    Vec3f anchor_pos;
    Vec3f secondary_pos;
} CrestHallActorData;

/* Stage-specific entity body referenced at offset 0x24 and work memory */
typedef struct CrestHallEntityBody {
    u8 header_00[0x14];
    struct CrestHallEntityBody *child;
    u8 body_18[0x38];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    u8 body_64[0x44];
    Vec3f bone_pos;
} CrestHallEntityBody;

/* Stage-specific actor node header */
typedef struct CrestHallActorNode {
    u8 header_00[0x24];
    CrestHallEntityBody *body;
    u8 middle_28[0x0C];
    CrestHallActorData *data;
} CrestHallActorNode;

/* Overlay-local demo state fields */
typedef struct CrestHallDemoState {
    s16 phase_count;
    s16 pad_02;
    s16 stage_timer;
    s16 pad_06;
    s16 cutscene_flag;
    s16 pad_0A;
} CrestHallDemoState;

#endif /* STAGE_CREST_HALL_ALPHA_H */
