#ifndef CHAR_CARRIE_ALPHA_H
#define CHAR_CARRIE_ALPHA_H

#include "common.h"
#include "types/cvl_constants.h"
#include "types/cvl_math.h"

#define CARRIE_STATE_BLOCK_MASK (CVL_FLAG_HIGH_BIT32 | 0x0003C000U)

/* State-machine phase indices for the four Carrie dispatch tables */
typedef enum CarrieRootPhase {
    CARRIE_ROOT_PHASE_0 = 0,
    CARRIE_ROOT_PHASE_1 = 1,
    CARRIE_ROOT_PHASE_2 = 2,
    CARRIE_ROOT_PHASE_3 = 3
} CarrieRootPhase;

typedef enum CarrieBeamPhase {
    CARRIE_BEAM_PHASE_0 = 0,
    CARRIE_BEAM_PHASE_1 = 1,
    CARRIE_BEAM_PHASE_2 = 2,
    CARRIE_BEAM_PHASE_3 = 3,
    CARRIE_BEAM_PHASE_4 = 4
} CarrieBeamPhase;

typedef enum CarrieChargePhase {
    CARRIE_CHARGE_PHASE_0 = 0,
    CARRIE_CHARGE_PHASE_1 = 1,
    CARRIE_CHARGE_PHASE_2 = 2,
    CARRIE_CHARGE_PHASE_3 = 3,
    CARRIE_CHARGE_PHASE_4 = 4
} CarrieChargePhase;

typedef enum CarrieAltPhase {
    CARRIE_ALT_PHASE_0 = 0,
    CARRIE_ALT_PHASE_1 = 1,
    CARRIE_ALT_PHASE_2 = 2,
    CARRIE_ALT_PHASE_3 = 3,
    CARRIE_ALT_PHASE_4 = 4
} CarrieAltPhase;

/* Input state overlay mapped onto gWorkMem_0110 */
typedef struct CarrieInputState {
    u8 pad_00[4];
    u16 active;
    u16 pressed;
    u16 held;
    u8 pad_0A[8];
    u16 alt_active;
    u16 alt_held;
} CarrieInputState;

/* Four-column item cost row mapped onto gStaticData_0162 */
typedef struct CarrieItemCostRow {
    s16 cols[4];
} CarrieItemCostRow;

/* VFX descriptor returned by GfxVfx_Step_0012 */
typedef struct CarrieVfxDesc {
    u16 flags_00;
    s16 mode_02;
    u8 pad_04[2];
    s16 duration_06;
    u8 pad_08[2];
    u16 flags_0A;
    u8 pad_0C[0x48];
    f32 param_54;
    u8 pad_58[8];
    f32 param_60;
} CarrieVfxDesc;

/* Dual-buffered animation slot inside CarrieActorState (0x1C bytes) */
typedef struct CarrieAnimSlot {
    u8 flags_00;
    u8 pad_01;
    u8 speed_02;
    u8 frame_idx_03;
    u8 pad_04;
    u8 timer_05;
    u8 sub_idx_06;
    u8 pad_07;
    s32 param_08;
    void *anim_data_0C;
    u8 pad_10[4];
    s32 saved_14;
    s32 saved_18;
} CarrieAnimSlot;

/* Animation blend result returned by CoreMath_Step_0079 / CoreMath_Step_0080 */
typedef struct CarrieAnimRet {
    u8 pad_00[0x14];
    s32 saved_14;
    s32 saved_18;
} CarrieAnimRet;

/* 64-byte animation keyframe entry */
typedef struct CarrieAnimKeyframe {
    u32 words[15];
    u32 flags;
} CarrieAnimKeyframe;

/* Actor reach/radius descriptor at offset 0x150 */
typedef struct CarrieRadiusInfo {
    u8 pad_00[8];
    f32 reach_08;
} CarrieRadiusInfo;

/* Player/Carrie actor work state at gWorkMem_0462 and gGameState.state_field_2968 */
typedef struct CarrieActorState {
    u8 pad_00[0x0C];
    u16 flags_0C;
    u16 flags_0E;
    u8 pad_10[0x80];
    u16 flags_90;
    u8 pad_92[6];
    u8 slot_index_98;
    u8 pad_99[7];
    CarrieAnimSlot slots[2];
    u8 pad_D8[0x50];
    s16 action_128;
    s16 level_12A;
    u8 pad_12C[8];
    u32 state_flags_134;
    u8 pad_138[0x18];
    CarrieRadiusInfo *radius_150;
    u8 work_buf_154[0x120];
    f32 height_274;
    u8 pad_278[0x50];
    s32 state_flags_2C8;
} CarrieActorState;

/* Outer actor wrapper whose +0x08 payload is CarrieActorState */
typedef struct CarrieOuterActor {
    u32 flags_00;
    u8 pad_04[4];
    CarrieActorState actor;
} CarrieOuterActor;

/* Player command / status node at gGameState.state_field_295C and CharCarrie_Step_0021 */
typedef struct CarrieCommandNode {
    u8 pad_00[9];
    u8 mode_09;
    u8 pad_0A;
    u8 sub_mode_0B;
    u8 pad_0C[0x28];
    CarrieOuterActor *outer_34;
} CarrieCommandNode;

/* Magic beam figure created by CoreObj_Math_0131 */
typedef struct CarrieBeamFigure {
    u16 flags_00;
    u16 flags_02;
    u8 pad_04[8];
    void *parent_bone_0C;
    u8 pad_10[0x2C];
    u32 seg_offset_3C;
    s32 type_40;
    u8 pad_44[0x24];
    Vec3f scale_68;
} CarrieBeamFigure;

/* Carrie orb object node used by state-machine handlers */
typedef struct CarrieOrbNode {
    u16 type_00;
    u16 flags_02;
    u32 attr_04;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x10];
    CarrieBeamFigure *beam_fig;
} CarrieOrbNode;

/* Skeleton hierarchy node for gWorkMem_0460 and gGameState.state_field_2960 */
typedef struct CarrieBoneNode {
    u8 pad_00[0x10];
    struct CarrieBoneNode *next_sibling_10;
    struct CarrieBoneNode *first_child_14;
    u8 pad_18[0x38];
    Vec3f pos_50;
    u8 pad_5C[2];
    s16 yaw_5E;
    u8 pad_60[0x18];
    Vec3f vec_78;
    u8 pad_84[0x24];
    Vec3f world_pos_A8;
} CarrieBoneNode;

/* Timing header overlay on gGameState exposing the frame delta float at 0x08 */
typedef struct CarrieGameStateTiming {
    u8 pad_00[8];
    f32 dt_08;
} CarrieGameStateTiming;

/* Target lock-on buffer flags at gWorkMem_0160 */
typedef struct CarrieTargetBuffer {
    u32 flags_00;
} CarrieTargetBuffer;

#endif /* CHAR_CARRIE_ALPHA_H */
