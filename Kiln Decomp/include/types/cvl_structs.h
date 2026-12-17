#ifndef CVL_STRUCTS_H
#define CVL_STRUCTS_H

#include "common.h"
#include "types/cvl_math.h"

/* Core intrusive doubly-linked list node */
typedef struct CvlListNode {
    struct CvlListNode *next;
    struct CvlListNode *prev;
    void *owner;
} CvlListNode;

typedef struct CvlDoublyLinkedNode {
    struct CvlDoublyLinkedNode *next;
    struct CvlDoublyLinkedNode *prev;
} CvlDoublyLinkedNode;

/* Priority queue node */
typedef struct CvlPriorityNode {
    struct CvlPriorityNode *next;
    s32 priority;
    struct CvlPriorityNode *list_head;
} CvlPriorityNode;

/* Message queue header */
typedef struct CvlMesgQueue {
    void *mtqueue;
    void *fullqueue;
    s32 valid_count;
    s32 first;
    s32 msg_count;
    void **msg;
} CvlMesgQueue;

/* Dual-buffered flag slot */
typedef struct CvlFlagSlot {
    u16 flags;
    u16 reserved;
} CvlFlagSlot;

typedef struct CvlDualSlotState {
    u16 selector;
    u16 reserved;
    CvlFlagSlot slots[2];
} CvlDualSlotState;

typedef struct CvlStatusRecord {
    u32 flags;
} CvlStatusRecord;

/* Pool object and system slot descriptors */
typedef struct CvlPoolObject {
    s16 flags;
    s16 kind;
    void *payload;
} CvlPoolObject;

typedef struct CvlSystemSlot {
    u32 slot_id;
    u32 flags;
    void *context;
} CvlSystemSlot;

typedef struct CvlSystemTable {
    s32 active_slot_index;
    CvlSystemSlot slots[16];
} CvlSystemTable;

/* Transform & rendering node descriptors */
typedef struct CvlNodeTarget {
    s16 flags;
    s16 pad_02;
    void *primary_block;
    void *secondary_block;
} CvlNodeTarget;

typedef struct CvlTransformNode {
    u32 flags;
    CvlNodeTarget *owner;
    CvlNodeTarget *secondary;
    void *cached_data;
    u32 context_arg;
} CvlTransformNode;

/* Storage / Controller Pak query */
typedef struct CvlStorageBuffer {
    void *device_handle;
    u32 base_offset;
    u8 fill_value;
    u8 pad_09[3];
} CvlStorageBuffer;

typedef struct CvlControllerPort {
    u8 status;
    u8 error;
    u16 button_mask;
} CvlControllerPort;

typedef struct CvlPakFileQuery {
    u16 company_code;
    u16 pad_02;
    u32 game_code;
    u8 *game_name;
    u8 *ext_name;
} CvlPakFileQuery;

typedef struct CvlLookupRecord {
    u32 key;
    u32 value;
    void *data;
} CvlLookupRecord;

/* Free list node & pool */
typedef struct CvlFreeListNode {
    struct CvlFreeListNode *next;
} CvlFreeListNode;

typedef struct CvlFreeListPool {
    CvlFreeListNode *free_head;
} CvlFreeListPool;

/* Sprite config, descriptor & entity */
typedef struct CvlSpriteConfig {
    s32 primary_value;
    s32 secondary_value;
} CvlSpriteConfig;

typedef struct CvlSpriteDescriptor {
    s32 flags;
    u32 attributes;
} CvlSpriteDescriptor;

typedef struct CvlSpriteEntity {
    u32 flags;
    u32 attributes;
    s32 primary_value;
    s32 secondary_value;
    u32 frame_duration;
    Vec3f pos;
    void *model_data;
} CvlSpriteEntity;

/* KCEK hierarchical scene/module object node */
typedef struct CvlObjectNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    struct CvlObjectNode *parent;
    struct CvlObjectNode *first_child;
    struct CvlObjectNode *next_sibling;
    void *prev_sibling;
    s32 work_param;
    s16 state_index;
    s16 timer;
    void *figure;
    Vec3f pos;
    Vec3s rot;
    s16 pad_46;
    Vec3f scale;
    void *extra_data;
} CvlObjectNode;

/* Overlay table entry */
typedef struct CvlOverlayRomRange {
    u32 rom_start;
    u32 rom_end;
} CvlOverlayRomRange;

/* Master game state struct (located at gGameState) */
typedef struct CvlGameState {
    s16 state_field_0000;
    s16 state_field_0002;
    s16 state_field_0004;
    u8 pad_gs_0006[2];
    s16 state_field_0008;
    s16 state_field_000A;
    f32 state_field_000C;
    s32 state_field_0010;
    s32 state_field_0014;
    s16 state_field_0018;
    s16 state_field_001A;
    s16 state_field_001C;
    u8 pad_gs_001E[2];
    s32 state_field_0020;
    s16 state_field_0024;
    s16 state_field_0026;
    u8 state_field_0028;
    u8 state_field_0029;
    u8 state_field_002A;
    u8 pad_gs_002B[1];
    s16 state_field_002C;
    s16 state_field_002E;
    s16 state_field_0030;
    u8 pad_gs_0032[2];
    s16 state_field_0034;
    s16 state_field_0036;
    s16 state_field_0038;
    u8 pad_gs_003A[2];
    s32 state_field_003C;
    s32 state_field_0040;
    s32 state_field_0044;
    u8 pad_gs_0048[4];
    s16 state_field_004C;
    s16 state_field_004E;
    s16 state_field_0050;
    s16 state_field_0052;
    s16 state_field_0054;
    s16 state_field_0056;
    s16 state_field_0058;
    s16 state_field_005A;
    s16 state_field_005C;
    s16 state_field_005E;
    s16 state_field_0060;
    u8 pad_gs_0062[2];
    f32 state_field_0064;
    s16 state_field_0068;
    s16 state_field_006A;
    s16 state_field_006C;
    u8 pad_gs_006E[2];
    s32 state_field_0070;
    u8 pad_gs_0074[4];
    s16 state_field_0078;
    s16 state_field_007A;
    u8 state_field_007C;
    u8 state_field_007D;
    u8 state_field_007E;
    u8 state_field_007F;
    s16 state_field_0080;
    s16 state_field_0082;
    s16 state_field_0084;
    s16 stage_music_flag;
    s16 state_field_0088;
    u8 pad_gs_008A[2];
    s16 state_field_008C;
    s16 state_field_008E;
    u8 state_field_0090;
    u8 state_field_0091;
    u8 state_field_0092;
    u8 state_field_0093;
    s16 state_field_0094;
    s16 state_field_0096;
    s16 state_field_0098;
    s16 state_field_009A;
    s16 state_field_009C;
    s16 state_field_009E;
    s16 state_field_00A0;
    u8 pad_gs_00A2[78];
    f32 state_field_00F0;
    u8 pad_gs_00F4[28];
    f32 state_field_0110;
    u8 pad_gs_0114[4];
    f32 state_field_0118;
    f32 state_field_011C;
    f32 state_field_0120;
    u8 pad_gs_0124[4];
    s16 state_field_0128;
    u8 pad_gs_012A[1026];
    s16 state_field_052C;
    u8 pad_gs_052E[8];
    u16 state_field_0536;
    u16 state_field_0538;
    s16 state_field_053A;
    s16 state_field_053C;
    u8 pad_gs_053E[20];
    u16 state_field_0552;
    u8 pad_gs_0554[24];
    u8 state_field_056C;
    u8 pad_gs_056D[387];
    s32 state_field_06F0;
    s32 state_field_06F4;
    u8 pad_gs_06F8[8];
    s32 state_field_0700;
    s32 state_field_0704;
    s32 state_field_0708;
    s32 state_field_070C;
    s32 state_field_0710;
    s32 state_field_0714;
    s32 state_field_0718;
    u8 pad_gs_071C[284];
    s32 state_field_0838;
    u8 pad_gs_083C[7522];
    s16 state_field_259E;
    u8 pad_gs_25A0[696];
    s32 state_field_2858;
    s16 state_field_285C;
    s16 state_field_285E;
    s16 state_field_2860;
    s16 state_field_2862;
    s16 state_field_2864;
    s16 state_field_2866;
    s32 state_field_2868;
    s16 state_field_286C;
    s16 state_field_286E;
    u8 pad_gs_2870[4];
    s16 char_overlay_index;
    s16 state_field_2876;
    s16 state_field_2878;
    s16 state_field_287A;
    s16 state_field_287C;
    s16 state_field_287E;
    s32 state_field_2880;
    u8 pad_gs_2884[1];
    s8 state_field_2885;
    u8 pad_gs_2886[1];
    u8 state_field_2887;
    u8 state_field_2888;
    u8 state_field_2889;
    u8 pad_gs_288A[11];
    s8 state_field_2895;
    s8 state_field_2896;
    u8 pad_gs_2897[45];
    s32 state_field_28C4;
    s16 state_field_28C8;
    s16 state_field_28CA;
    u8 pad_gs_28CC[4];
    s16 stage_overlay_index;
    s16 state_field_28D2;
    u8 pad_gs_28D4[4];
    s32 state_field_28D8;
    u8 pad_gs_28DC[36];
    s32 state_field_2900;
    s16 state_field_2904;
    u8 pad_gs_2906[2];
    s32 state_field_2908;
    s32 state_field_290C;
    s32 state_field_2910;
    s32 state_field_2914;
    s32 state_field_2918;
    s32 state_field_291C;
    s32 state_field_2920;
    s32 state_field_2924;
    s32 state_field_2928;
    s32 state_field_292C;
    s32 state_field_2930;
    s32 state_field_2934;
    s32 state_field_2938;
    s32 state_field_293C;
    s32 state_field_2940;
    s32 state_field_2944;
    s32 state_field_2948;
    u8 *state_field_294C;
    s32 state_field_2950;
    s32 state_field_2954;
    u8 pad_gs_2958[4];
    s32 state_field_295C;
    u8 *state_field_2960;
    s32 state_field_2964;
    s32 state_field_2968;
    u8 pad_gs_296C[4];
    s16 state_field_2970;
    s16 state_field_2972;
    u8 pad_gs_2974[360];
    s32 char_overlay_load_misses;
    s32 state_field_2AE0;
    s16 state_field_2AE4;
    s16 state_field_2AE6;
    s16 state_field_2AE8;
    s16 state_field_2AEA;
    s16 state_field_2AEC;
    s16 state_field_2AEE;
    f32 state_field_2AF0;
    f32 state_field_2AF4;
    s32 state_field_2AF8;
    s16 state_field_2AFC;
    u8 pad_gs_2AFE[6];
    s32 state_field_2B04;
    u8 pad_gs_2B08[4];
    u8 state_field_2B0C;
    u8 state_field_2B0D;
    u8 state_field_2B0E;
    u8 pad_gs_2B0F[1];
    s32 state_field_2B10;
    s32 state_field_2B14;
    s32 state_field_2B18;
    u8 pad_gs_2B1C[4];
    s32 state_field_2B20;
    s32 stage_overlay_load_misses;
    s32 state_field_2B28;
    s32 state_field_2B2C;
    s32 state_field_2B30;
    s32 state_field_2B34;
    s16 state_field_2B38;
    u8 pad_gs_2B3A[2];
    s32 state_field_2B3C;
    s32 state_field_2B40;
    s16 state_field_2B44;
    s16 state_field_2B46;
    s32 state_field_2B48;
    s16 state_field_2B4C;
    s16 state_field_2B4E;
    u8 pad_gs_2B50[8];
    s32 state_field_2B58;
    s16 state_field_2B5C;
    u8 pad_gs_2B5E[4];
    s16 state_field_2B62;
    s16 state_field_2B64;
    s16 state_field_2B66;
    u8 pad_gs_2B68[4];
    s32 state_field_2B6C;
    s32 state_field_2B70;
    u8 pad_gs_2B74[4];
    f32 state_field_2B78;
    f32 state_field_2B7C;
    f32 state_field_2B80;
    u8 pad_gs_2B84[4];
    f32 state_field_2B88;
    f32 state_field_2B8C;
    f32 state_field_2B90;
    u8 pad_gs_2B94[4];
    f32 state_field_2B98;
    f32 state_field_2B9C;
    f32 state_field_2BA0;
    u8 pad_gs_2BA4[4];
    f32 state_field_2BA8;
    f32 state_field_2BAC;
    f32 state_field_2BB0;
    u8 pad_gs_2BB4[4];
    s16 state_field_2BB8;
    s16 state_field_2BBA;
    u8 state_field_2BBC;
    u8 state_field_2BBD;
    u8 state_field_2BBE;
    u8 pad_gs_2BBF[1];
    s16 state_field_2BC0;
    s16 state_field_2BC2;
    u8 pad_gs_2BC4[4];
    s32 state_field_2BC8;
    s32 state_field_2BCC;
    s32 state_field_2BD0;
    s32 state_field_2BD4;
    u8 pad_gs_tail[40];
} CvlGameState;

/* KCEK scene graph FIG node (0x00..0x50) */
typedef struct CvlFigureNode {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    struct CvlFigureNode *parent;
    void *owner_link;
    struct CvlFigureNode *next_sibling;
    struct CvlFigureNode *first_child;
    void *matrix_ptr;
    void *draw_list;
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    Vec3f scale;
    void *extra_ptr;
} CvlFigureNode;

/* Bitstream / byte reader state */
typedef struct CvlBitStreamState {
    u8 cur_byte;
    u8 bit_mask;
    u8 bit_count;
    u8 mode;
    u8 remaining;
    u8 step_value;
    u16 data_offset;
} CvlBitStreamState;

/* Generic work block for polymorphic subsystem contexts */
typedef struct CvlWorkBlock {
    u32 words[128];
} CvlWorkBlock;

STATIC_ASSERT(sizeof(CvlDualSlotState) == 12, "CvlDualSlotState size");
STATIC_ASSERT(sizeof(CvlStatusRecord) == 4, "CvlStatusRecord size");
STATIC_ASSERT(sizeof(CvlSpriteConfig) == 8, "CvlSpriteConfig size");
STATIC_ASSERT(sizeof(CvlSpriteDescriptor) == 8, "CvlSpriteDescriptor size");
STATIC_ASSERT(sizeof(CvlOverlayRomRange) == 8, "CvlOverlayRomRange size");

#endif /* CVL_STRUCTS_H */
