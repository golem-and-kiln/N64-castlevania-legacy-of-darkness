#ifndef GAME_API_H
#define GAME_API_H

#include "common.h"
#include <string.h>
#include <stdio.h>
#include "types/cvl_math.h"
#include "types/cvl_constants.h"
#include "types/cvl_structs.h"
#include "types/cvl_sdk.h"
#include "types/cvl_globals.h"

/* src/game/boot/boot_and_loader_core.c */
void entrypoint(void);
s32 Boot_Leaf_0001(void);
void Boot_Step_0002(void);
void Boot_Leaf_0003(s32, u32, u32, s32, s32);
void Boot_Step_0004(void);
void Boot_Step_0005(void *);
void Boot_Math_0006(void *);
void Boot_Step_0007(void);
void Boot_Leaf_0008(void);
void Boot_Math_0009(void);
void Boot_Leaf_0010(void);
void * Boot_Step_0011(u32, void *);
void Boot_Step_0012(void *, u8, u8);
void * Boot_Leaf_0013(void *);
void * Boot_Leaf_0014(void *);
s32 Boot_Leaf_0015(void *);
void Boot_Step_0016(void *);
void Boot_Step_0017(void *, void *, void *);
void Boot_Step_0018(void *, void *);
void Boot_Step_0019(void *, void *);
void Boot_Step_0020(void *);
void Boot_Step_0021(void *);
void Boot_Step_0022(void *);
u32 Boot_Leaf_0023(void *);
void Boot_Step_0024(void *, void *, void *);
void Boot_Leaf_0025(void *);

/* src/game/boot/boot_and_loader_alpha.c */
void Boot_Leaf_0026(s32, s32, s32, s32);
void Boot_Leaf_0027(void);
void Boot_Step_0028(void);
void Boot_Math_0029(void);
void Boot_Leaf_0030(void);
void Boot_Leaf_0031(void);
void Boot_Step_0032(void);
void Boot_Step_0033(void);
void Boot_Leaf_0034(void);
void Boot_Leaf_0035(void *);
s32 Boot_Leaf_0036(s32, s32, void *, s32);
s32 Boot_Leaf_0037(s32, s32, void *, s32);
void Boot_Leaf_0038(void);
void * Boot_Step_0039(u32, void *, s32);
void * Boot_Step_0040(void *);
void Boot_Step_0041(void);
void * Boot_Step_0042(u32, void *, s32);
void Boot_Step_0043(void);
void * Boot_Step_0044(s32, s32);
s32 Boot_Leaf_0045(void *);
void Boot_Step_0046(void);
void Boot_Step_0047(void);
void Boot_Step_0048(s32, s32, void *, void *, s32);
void Engine_DispatchWithGlobalTarget(void *, void *, s32);
void Boot_Step_0049(void *, f32, f32, f32);
void Boot_Step_0050(void);

/* src/game/boot/boot_and_loader_beta.c */
void Boot_Leaf_0051(s32, s32, s32, s32);
void Boot_Leaf_0052(void);
void Boot_Step_0053(void);
void Boot_Leaf_0054(void *);
void Boot_Leaf_0055(void *);
void Boot_Step_0056(s32);
void Boot_Step_0057(void *);
void Boot_Leaf_0058(void *);
void Boot_Step_0059(s32);
void Boot_Step_0060(void *);
void Boot_Leaf_0061(void *);
void Boot_Leaf_0062(void *);
void Boot_Step_0063(s32);
void Boot_Step_0064(void *);
void Boot_Step_0065(s32);
void Boot_Leaf_0066(s32);
void Boot_Leaf_0067(void *);
void Boot_Leaf_0068(s32);
void Boot_Leaf_0069(s32);
void Boot_Leaf_0070(void *);
void Boot_Step_0071(void *);
void Boot_Step_0072(void *);
void Boot_Step_0073(s32);
void Boot_Step_0074(s32);
void Boot_Leaf_0075(s32);
void Boot_Leaf_0076(void *);

/* src/game/boot/boot_and_loader_gamma.c */
void Boot_Step_0077(void *);
void Boot_Math_0078(void *);
void Boot_Leaf_0079(void *);
void Boot_Leaf_0080(void *);
void Boot_Step_0081(void *);
void Boot_Step_0082(void *);
void Boot_Step_0083(void *);
void Boot_Leaf_0084(void);
void Boot_Leaf_0085(void *);
void Boot_Step_0086(void);
void Boot_Step_0087(void);
u32 Boot_Step_0088(void);
void Boot_Step_0089(u8);
s32 Boot_Step_0090(u8);
void Boot_Step_0091(u8);
s32 Boot_Step_0092(s32, u8);
void Boot_Step_0093(void);
s32 Boot_Step_0094(u8);
void Boot_Step_0095(u8);
u32 Boot_Step_0096(s32);
s32 Boot_Step_0097(void);
s32 Boot_Leaf_0098(void *);
s32 Boot_Leaf_0099(void *);
u32 Boot_Step_0100(void);
void Boot_Leaf_0101(s32);
s32 Boot_Leaf_0102(void *, s32);

/* src/game/boot/boot_and_loader_delta.c */
void * Boot_Leaf_0103(void *);
u32 Boot_Step_0104(void);
void Boot_Step_0105(u8);
void Boot_Step_0106(void);
void Boot_Step_0107(void);
u32 Boot_Step_0108(u8);
s32 Boot_ZlibAlloc(void);
s32 Boot_ZlibFree(void);

/* src/game/core/object_tree_core.c */
void CoreObj_Step_0001(s32);
void CoreObj_Leaf_0002(s32);
void CoreObj_Step_0003(void *);
void CoreObj_Step_0004(s32);
void CoreObj_Step_0005(s32);
void CoreObj_Step_0006(void);
void CoreObj_Step_0007(void);
void CoreObj_Math_0008(s32);
void CoreObj_Math_0009(void);
void CoreObj_Leaf_0010(void *, u32);
void CoreObj_Leaf_0011(void *, void *, u32);
void CoreObj_Leaf_0012(s32, void *, s32, s32);
void CoreObj_Leaf_0013(s32);
void CoreObj_Step_0014(void);
void CoreObj_Leaf_0015(void);
void CoreObj_Leaf_0016(s32, s32);
s32 CoreObj_Leaf_0017(s32);
u32 CoreObj_Step_0018(s32, u32);
void * CoreObj_Step_0019(s32, s32, u32);
u32 CoreObj_Leaf_0020(s32, s32);
s32 CoreObj_Step_0021(u32);
void CoreObj_Leaf_0022(void *);
void CoreObj_Leaf_0023(void *);
void CoreObj_Leaf_0024(void);
void * CoreObj_Leaf_0025(void *);
void CoreObj_Step_0026(void *, void *);

/* src/game/core/object_tree_alpha.c */
void CoreObj_Step_0027(void *, void *);
s32 CoreObj_Leaf_0028(void *);
void * CoreObj_Leaf_0029(void *);
s32 CoreObj_Leaf_0030(void *, s32);
s32 CoreObj_Leaf_0031(void *, s32);
void CoreObj_Leaf_0032(void *, void *);
void CoreObj_Leaf_0033(void *, void *);
void CoreObj_Leaf_0034(void *, void *);
void CoreObj_Leaf_0035(void *, void *);
void CoreObj_Leaf_0036(s32, void *);
void CoreObj_Leaf_0037(void *, void *);
void CoreObj_Leaf_0038(s32, void *);
void CoreObj_Leaf_0039(void *, void *);
void CoreObj_Leaf_0040(s32, void *);
void CoreObj_Leaf_0041(s32, void *);
void CoreObj_Leaf_0042(s32, void *);
void CoreObj_Leaf_0043(s32, void *);
void CoreObj_Leaf_0044(void *, void *, s16);
void CoreObj_Leaf_0045(void *, void *, s16, s16);
void CoreObj_Leaf_0046(s32, void *, s16);
void CoreObj_Leaf_0047(void *, void *, s16);
s32 CoreObj_Step_0048(s32);
s32 Memory_IsInArenaBounds(void *);
void * CoreObj_Leaf_0049(void *, void *, void *, s32);
void CoreObj_Step_0050(void *);
void CoreObj_Leaf_0051(void);

/* src/game/core/object_tree_beta.c */
void * CoreObj_Step_0052(s32);
void CoreObj_Leaf_0053(void);
void * CoreObj_Step_0054(void *, s32);
void * ObjectNode_CreateChild(void *, s32);
void * CoreObj_Leaf_0055(s32, void *);
void * CoreObj_Step_0056(s32);
void * CoreObj_Leaf_0057(s32, s32, s32);
void CoreObj_Step_0058(void);
void * CoreObj_Leaf_0059(s32, s32);
void CoreObj_Step_0060(void);
s32 CoreObj_Leaf_0061(void *, s16);
s32 CoreObj_Leaf_0062(void *, s32);
void CoreObj_Step_0063(void);
void CoreObj_Step_0064(void *);
void * CoreObj_Step_0065(s32);
void * CoreObj_Step_0066(void *, s32, u32, s32);
void * CoreObj_Step_0067(void *, s32, u32, s32);
void * CoreObj_Step_0068(void *, u32, s32, s32);
void CoreObj_Step_0069(void *, s32);
void CoreObj_Step_0070(void *);
void CoreObj_Step_0071(void *);
void CoreObj_Step_0072(void *);
void CoreObj_Step_0073(void *);
void CoreObj_Leaf_0074(void *);
void CoreObj_Step_0075(void *);
void CoreObj_Leaf_0076(s32);

/* src/game/core/object_tree_gamma.c */
void CoreObj_Step_0077(void *, u32, void *);
void CoreObj_Step_0078(void *);
void * CoreObj_Leaf_0079(void *, void *, void *);
void * CoreObj_Leaf_0080(void *, void *, void *);
void * CoreObj_Math_0081(void *, void *, void *);
void CoreObj_Leaf_0082(s32, s32, s32);
void CoreObj_Math_0083(void *, void *);
void CoreObj_Math_0084(void *, void *, void *);
void CoreObj_Math_0085(void *, void *, void *);
void CoreObj_Math_0086(void *, void *, void *, void *);
void CoreObj_Step_0087(s32, void *, void *);
void CoreObj_Math_0088(void *, void *, void *, void *);
void CoreObj_Math_0089(void *, void *, void *);
void CoreObj_Math_0090(void *, void *, void *);
void CoreObj_Math_0091(void *);
void CoreObj_Math_0092(void *, u16, f32, f32, f32);
void CoreObj_Math_0093(void *, u16, f32, f32, f32, void *, void *);
void CoreObj_Math_0094(void *, s16, f32, f32, f32);
void CoreObj_Math_0095(void *, s16, f32, f32, f32, void *, void *);
f32 CoreObj_Math_0096(void *, void *, void *, void *);
s32 CoreObj_Leaf_0097(s32);
f32 CoreObj_Leaf_0098(f32);
f32 CoreObj_Math_0099(void *, void *);
void CoreObj_Math_0100(void *, f32);
void CoreObj_Leaf_0101(void);
s32 CoreObj_Leaf_0102(s32);

/* src/game/core/object_tree_delta.c */
void CoreObj_Step_0103(void);
void CoreObj_Step_0104(void);
void CoreObj_Math_0105(void);
s32 CoreObj_Leaf_0106(void *, s32);
void Bitset_SetBit(void *, s32);
void Bitset_ClearBit(void *, s32);
void CoreObj_Leaf_0107(s32, s32);
s32 CoreObj_Leaf_0108(void *, s32, s32);
s32 CoreObj_Leaf_0109(s32, s32, s32);
s32 CoreObj_Leaf_0110(s32, s32);
s16 CoreObj_Math_0111(f32, f32);
s16 CoreObj_Math_0112(f32, f32);
s32 CoreObj_Step_0113(s32, s32, s32);
s32 CoreObj_Leaf_0114(u32);
void CoreObj_Leaf_0115(void *, void *, s32, s32);
void CoreObj_Step_0116(void *);
void CoreObj_Step_0117(void *, u16);
void CoreObj_Leaf_0118(void);
s32 CoreObj_Leaf_0119(u32);
void * CoreObj_Step_0120(void *);
void CoreObj_Step_0121(s32);
void * CoreObj_Step_0122(s32);
void CoreObj_Leaf_0123(void *, s32);
void * CoreObj_Step_0124(s32, s32);
void * CoreObj_Step_0125(void);
void * CoreObj_Leaf_0126(void *, void *);

/* src/game/core/object_tree_epsilon.c */
void * CoreObj_Leaf_0127(void *, void *);
void * CoreObj_Leaf_0128(void *, void *);
void CoreObj_Leaf_0129(void *);
void * CoreObj_Math_0130(s32, void *);
void * CoreObj_Math_0131(s32, void *);
void * CoreObj_Math_0132(s32, void *);
void * CoreObj_Math_0133(void *, void *);
void * CoreObj_Math_0134(void *);
void * CoreObj_Math_0135(s32, void *, void *);
void CoreObj_Leaf_0136(void *, s32, s32);
void CoreObj_Leaf_0137(void);
void CoreObj_Leaf_0138(void *, s32, s32);
void CoreObj_Leaf_0139(void);
void CoreObj_Leaf_0140(void *, s32, s32);

/* src/game/core/math_and_lists_core.c */
void CoreMath_Math_0001(void *, s16, f32, f32, f32);
void CoreMath_Math_0002(void *, s16, void *, u16, void *);
void CoreMath_Math_0003(void *, s16, f32, f32, f32);
void CoreMath_Math_0004(void *, s16, f32, f32, f32);
void CoreMath_Leaf_0005(void);
void CoreMath_Step_0006(void);
void CoreMath_Leaf_0007(void *);
void CoreMath_Step_0008(void *);
void CoreMath_Leaf_0009(void *, s32);
void CoreMath_Step_0010(void *);
void CoreMath_Step_0011(void *);
void CoreMath_Step_0012(void *);
void CoreMath_Step_0013(void *);
void CoreMath_Step_0014(void *, void *);

/* src/game/core/math_and_lists_alpha.c */
void * CoreMath_Math_0015(void *);
s32 CoreMath_Leaf_0016(void *, void *);
void CoreMath_Step_0017(void *);
void CoreMath_Math_0018(void *);
void CoreMath_Step_0019(s32);
void * CoreMath_Math_0020(void *, void *, s32, void *);

/* src/game/core/math_and_lists_beta.c */
void CoreMath_Step_0021(void *, s32);
void CoreMath_Step_0022(void *, void *, s32);
void * CoreMath_Math_0023(void *, void *, u16, void *);
void CoreMath_Math_0024(f32, void *, u16);
void CoreMath_Math_0025(void *, f32, void *, u16);
void * CoreMath_Math_0026(void *, void *, void *, u16, void *);
void CoreMath_Math_0027(void *, f32, void *, u16);
void CoreMath_Math_0028(void *, void *, f32, void *, u16);
void CoreMath_Math_0029(void *, s32);
void CoreMath_Step_0030(void *, s32);
void CoreMath_Math_0031(void *, void *, s32);
void CoreMath_Math_0032(f32, void *, s32);
void CoreMath_Step_0033(void *, f32, s32);
void CoreMath_Math_0034(void *, void *, void *, u16);
void CoreMath_Math_0035(void *, f32, void *, u16);
void CoreMath_Step_0036(void *, void *, u16);
s32 CoreMath_Leaf_0037(void *, s32, s32);
s32 CoreMath_Leaf_0038(void *, u8, s32);
s32 CoreMath_Step_0039(void *);
s32 CoreMath_Leaf_0040(void *, s32, s32);
s32 CoreMath_Leaf_0041(void *, u8, s32);
s32 CoreMath_Step_0042(void *);
void CoreMath_Step_0043(void *, s32, u16);
void CoreMath_Leaf_0044(void *, f32);
void CoreMath_Leaf_0045(void *, f32);
s32 CoreMath_Leaf_0046(void *, s32, s32);

/* src/game/core/math_and_lists_gamma.c */
void CoreMath_Leaf_0047(void *, void *, f32);
void CoreMath_Leaf_0048(void *, void *, f32);
void CoreMath_Step_0049(void *, s32, void *, void *);
void CoreMath_Step_0050(void *, s32, void *, s32, void *);
void CoreMath_Step_0051(void *);
void CoreMath_Step_0052(void *, void *);
void CoreMath_Step_0053(void *, u8);
void CoreMath_Step_0054(void *, void *, u8);
void CoreMath_Step_0055(void *, s32, s8, s32, u16);
void CoreMath_Leaf_0056(void *, s8);
s32 CoreMath_Leaf_0057(void *, s32, s32);
void * CoreMath_Step_0058(void *, void *);
void * CoreMath_Step_0059(void *);
void * CoreMath_Step_0060(void *, void *, void *, void *);
s32 CoreMath_Step_0061(void *, s32, void *, void *);
s32 DualSlot_TestActiveFlags(void *, s32);
s32 CoreMath_Leaf_0062(void *, s32);
s32 CoreMath_Leaf_0063(void *, s32);
s32 CoreMath_Leaf_0064(void *, s32);
s32 CoreMath_Leaf_0065(void *, s32);
s32 CoreMath_Leaf_0066(void *, s32);
s32 CoreMath_Leaf_0067(void *, s32);
void CoreMath_Step_0068(s32);
s32 CoreMath_Step_0069(s32);
void CoreMath_Step_0070(s32);
s32 CoreMath_Step_0071(s32);

/* src/game/core/math_and_lists_delta.c */
void CoreMath_Step_0072(s32);
s32 CoreMath_Step_0073(s32);
void CoreMath_Step_0074(s32);
s32 CoreMath_Step_0075(s32);
s32 CoreMath_Step_0076(void *);
s32 CoreMath_Step_0077(void *);
s32 CoreMath_Step_0078(void *);
void * CoreMath_Step_0079(void *, void *, void *, f32);
void * CoreMath_Step_0080(void *, s32, void *, f32);
void * CoreMath_Step_0081(void *, void *, void *, f32, void *);
void * CoreMath_Step_0082(void *, s32, void *, f32, void *);
void CoreMath_Step_0083(s32, void *, s32, void *);
void CoreMath_Step_0084(s32, void *, s32, s32);
s32 CoreMath_Math_0085(s32, void *, s32, void *, f32, void *);
s32 CoreMath_Math_0086(s32, void *, s32, s32, f32, void *);
void CoreMath_Step_0087(void *);
void CoreMath_Step_0088(s32, s32);
s16 CoreMath_Math_0089(void *, s32, void *, void *);
void CoreMath_Step_0090(void *);
void CoreMath_Step_0091(void);
s32 CoreMath_Math_0092(void *, void *);
void CoreMath_Math_0093(void *, void *);
void CoreMath_Math_0094(void *, void *);
void CoreMath_Step_0095(void *, void *);
void CoreMath_Leaf_0096(void);
void CoreMath_Step_0097(void);

/* src/game/core/math_and_lists_epsilon.c */
void CoreMath_Step_0098(void *);
void CoreMath_Leaf_0099(void *, void *, void *);
void CoreMath_Leaf_0100(void *, void *);
void CoreMath_Math_0101(void *);
void CoreMath_Leaf_0102(void *, void *, void *, void *);
void * Color_UnpackRgba5551ToRgb16(void *, void *);
void * CoreMath_Leaf_0103(void *, void *);
void CoreMath_Math_0104(void *, f32, void *, void *);
void * CoreMath_Step_0105(void *, f32, void *, void *);
void CoreMath_Step_0106(void *, s32, void *);
void CoreMath_Leaf_0107(void *, s32);
void CoreMath_Step_0108(void *, s32, void *);
void CoreMath_Leaf_0109(void *, s32);
void CoreMath_Step_0110(void *, s32, void *);
void CoreMath_Leaf_0111(void *, s32);
void CoreMath_Step_0112(void *, s32, void *);
void CoreMath_Leaf_0113(void *, s32);
void CoreMath_Step_0114(void *, s32, s32);
void CoreMath_Leaf_0115(void *);
void CoreMath_Step_0116(void *, s32, s32);
void CoreMath_Leaf_0117(void *);
void CoreMath_Step_0118(void *, s32, void *);
void CoreMath_Leaf_0119(void *, s32);
void CoreMath_Step_0120(void *, s32, void *);
void CoreMath_Leaf_0121(void *, s32);
void CoreMath_Step_0122(void *, s32, void *);

/* src/game/core/math_and_lists_zeta.c */
void CoreMath_Leaf_0123(void *, s32, void *);
void CoreMath_Step_0124(void *, s32, void *);
void CoreMath_Leaf_0125(void *, s32, void *);
void CoreMath_Step_0126(void *, s32, void *);
void CoreMath_Leaf_0127(void *, s32, void *);
void CoreMath_Step_0128(void *, s32, void *);
void CoreMath_Leaf_0129(void *, s32, void *);
void CoreMath_Step_0130(void *, s32, void *);
void CoreMath_Leaf_0131(void *, s32, f32, void *, void *);
void CoreMath_Step_0132(void *, s32, void *);
void CoreMath_Leaf_0133(void *, s32, void *, void *);
void CoreMath_Step_0134(void *, s32, void *);
void CoreMath_Leaf_0135(void *, s32, void *, void *);
void CoreMath_Step_0136(void *, s32, void *);
void CoreMath_Leaf_0137(void *, s32, void *, void *);
f32 CoreMath_Leaf_0138(void *, void *, void *);
void CoreMath_Step_0139(void *, s32);
void CoreMath_Step_0140(void *, s32);
void CoreMath_Step_0141(void *, s32);
void CoreMath_Step_0142(void *, s32);
void CoreMath_Step_0143(void *, s32, void *);
void CoreMath_Math_0144(void *, void *, f32);
void CoreMath_Step_0145(void *, s32, void *);
void CoreMath_Math_0146(void *, void *, f32);
void CoreMath_Step_0147(void *, s32, void *);
void CoreMath_Math_0148(void *, void *, f32);

/* src/game/core/math_and_lists_eta.c */
void CoreMath_Step_0149(void *, s32, void *);
void CoreMath_Math_0150(void *, void *, f32);
void CoreMath_Leaf_0151(void *, void *, void *);
void * CoreMath_Leaf_0152(void *, void *);
void * CoreMath_Leaf_0153(void *, void *);
void * CoreMath_Leaf_0154(void *, f32, void *, void *);
void * CoreMath_Step_0155(void *, f32, void *, void *);
void CoreMath_Step_0156(void *, s32, void *);
void CoreMath_Leaf_0157(void *, s32);
void CoreMath_Step_0158(void *, s32, void *);
void CoreMath_Leaf_0159(void *, s32);
void CoreMath_Step_0160(s32, f32, void *);
void CoreMath_Step_0161(void *, s32, void *);
void CoreMath_Leaf_0162(void *, s32, void *);
void CoreMath_Step_0163(void *, s32, void *);
void CoreMath_Leaf_0164(void *, s32, void *);
void CoreMath_Step_0165(void *, s32, void *);
void CoreMath_Leaf_0166(void *, s32, void *, void *);
void CoreMath_Step_0167(void *, s32, void *);
void CoreMath_Leaf_0168(void *, s32, void *, void *);
f32 CoreMath_Leaf_0169(void *, void *, void *);
void CoreMath_Step_0170(s32);
void CoreMath_Step_0171(void *, s32);
void CoreMath_Step_0172(void *, s32);
void CoreMath_Step_0173(s32, f32);
void CoreMath_Step_0174(void *, s32, void *);

/* src/game/core/math_and_lists_theta.c */
void CoreMath_Math_0175(s32, s32, s32);
void CoreMath_Step_0176(void *, s32, void *);
void CoreMath_Math_0177(s32, s32, s32);
void * CoreMath_Leaf_0178(void *, void *);
void * CoreMath_Leaf_0179(void *, void *);
void * CoreMath_Leaf_0180(void *, f32, void *, void *);
void * CoreMath_Step_0181(void *, f32, void *, void *);
void CoreMath_Leaf_0182(void *, f32, u8);
void CoreMath_Leaf_0183(void *, s32);
void CoreMath_Leaf_0184(void *, s32);
void CoreMath_Step_0185(void *, s32, s32);
void CoreMath_Step_0186(void *, s32, s32);
void CoreMath_Leaf_0187(void *, s32, s32);
void CoreMath_Step_0188(void *, s32, s32, u8);
void * CoreMath_Step_0189(void *, s32, void *, u8);
void CoreMath_Step_0190(void *, s32, u8, s32);
void CoreMath_Math_0191(f32, s32, u16);
void * CoreMath_Step_0192(void *, s32, void *, s32);
void CoreMath_Math_0193(f32, s32, u16);
void CoreMath_Step_0194(void *, s32, s16, s32);
void * CoreMath_Step_0195(void *, s32, void *, s32);
void CoreMath_Step_0196(void *, s32, u16);
void CoreMath_Leaf_0197(void *, void *, f32);
void CoreMath_Step_0198(void *, void *);
void CoreMath_Math_0199(void *, void *);
s32 CoreMath_Math_0200(void *, s32, void *);

/* src/game/core/math_and_lists_iota.c */
void CoreMath_Step_0201(void *, u16);
void CoreMath_Leaf_0202(void *, u8, f32);

/* src/game/boot/archive_and_memory_core.c */
void Archive_Step_0001(void *, void *, u8, f32);
void Archive_Step_0002(void *, void *, u8, f32);
s32 Archive_Step_0003(void *, void *);
void Archive_Step_0004(void *, s32);
s32 Archive_Step_0005(void *, void *, s32);
s32 Archive_Math_0006(void *, void *);
void Archive_Leaf_0007(s16);
void Archive_Leaf_0008(s16);
void Archive_Leaf_0009(s16);
void Archive_Leaf_0010(s8, s8, s8);
void Archive_Leaf_0011(s16, s32, s32, s32, u8);
s32 Archive_Leaf_0012(void);
void Archive_Leaf_0013(void);
void Archive_Leaf_0014(s32);
void Archive_Leaf_0015(void *);
void Archive_Leaf_0016(void *);
void Archive_Leaf_0017(void *);
void Archive_Leaf_0018(void *);
void Archive_Leaf_0019(void *);
void Archive_Leaf_0020(s32);
void Archive_Leaf_0021(s32);
void Archive_Leaf_0022(s32);
void Archive_Leaf_0023(s32);
void Archive_Leaf_0024(s32);
void Archive_Leaf_0025(s32);
void Archive_Leaf_0026(s32);

/* src/game/boot/archive_and_memory_alpha.c */
void Archive_Step_0027(s32);
void Archive_Step_0028(s32);
void Archive_Step_0029(s32);
void Archive_Step_0030(s32, s32);
s32 Archive_Step_0031(void *, void *, void *);
s32 Archive_Step_0032(void *, void *);
void Archive_Step_0033(void *);
void Archive_Step_0034(s32);
s32 Archive_Step_0035(s32);
s32 Archive_Step_0036(s32);
void Archive_Step_0037(void *);
void Archive_Step_0038(void *);
void Archive_Leaf_0039(void *);
u16 Archive_Leaf_0040(void *);
s32 Archive_Leaf_0041(void *, s32);
s32 Archive_Leaf_0042(void *, s32, s32, s32, void *);
s32 Archive_Step_0043(void *, s32, s32, void *);
void Archive_Step_0044(void);
void Archive_Step_0045(s32, s32, void *, void *);
s32 Archive_Step_0046(void *, void *, s32, void *);
void Archive_Step_0047(void *);
void Archive_Step_0048(void *);
void Archive_Leaf_0049(void *);
void Archive_Leaf_0050(void *);
void Archive_Step_0051(void *);
void Archive_Step_0052(void *);

/* src/game/boot/archive_and_memory_beta.c */
void Archive_Leaf_0053(void *);
void Archive_Step_0054(void *);
void Archive_Step_0055(void *);
void Archive_Leaf_0056(void *);
void Archive_Step_0057(void *);
void Archive_Step_0058(void *);
void Archive_Step_0059(void *);
void Archive_Leaf_0060(void *);
void Archive_Step_0061(void *);
void Archive_Step_0062(void *);
void Archive_Step_0063(void *);
s32 Archive_Step_0064(void *, void *);
void * Archive_Step_0065(void *, s32, s32, s32, void *);
void Archive_Leaf_0066(void *, void *);
void Archive_Step_0067(void *, s32);
void Archive_Step_0068(void *, void *);
void Archive_Step_0069(void *);
void Archive_Leaf_0070(s32);
void Archive_Leaf_0071(void *, s32);
void Archive_Leaf_0072(void *, s32, s32, u8);
s8 Archive_Leaf_0073(void *, s32, u8);
void Archive_Leaf_0074(void *, s32);
void Archive_Step_0075(void *);
void Archive_Step_0076(void *);
void Archive_Leaf_0077(void *);
void Archive_Step_0078(void *);

/* src/game/boot/archive_and_memory_gamma.c */
void Archive_Leaf_0079(s32);
void * Archive_Step_0080(void *);
void Archive_Leaf_0081(void *);
void Archive_Step_0082(void *);
void Archive_Step_0083(void);
void Archive_Leaf_0084(s32);
s32 Archive_Leaf_0085(s32, s32, s32);
void Archive_Leaf_0086(void *);
void Archive_Step_0087(void *);
void Archive_Math_0088(void *);
void Archive_Leaf_0089(s32);
s16 Archive_Math_0090(f32);
void Archive_Math_0091(f32);
f32 Archive_Step_0092(void *, void *);
f32 Archive_Math_0093(void *);
f32 Archive_Math_0094(void *, void *, f32);
void Archive_Leaf_0095(void *, void *, void *);
void Archive_Leaf_0096(void *, void *, void *);
void Archive_Leaf_0097(void *, void *);
void Archive_Step_0098(void *, void *);
void Archive_Leaf_0099(void *, void *, f32);
void Archive_Leaf_0100(void *, void *, f32);
void Archive_Leaf_0101(void *, void *);
f32 Archive_Math_0102(void *, void *);
f32 Archive_Leaf_0103(void *, void *);
void Archive_Leaf_0104(void *, void *, void *);

/* src/game/boot/archive_and_memory_delta.c */
s32 Archive_Math_0105(void *, void *);
void Archive_Leaf_0106(void *, f32, f32, f32);
void Archive_Step_0107(void *);
void Archive_Math_0108(void *, void *, void *, f32);
void Archive_Math_0109(void *, void *, void *);
void Archive_Leaf_0110(void *, void *, void *);
void Archive_Math_0111(void *, void *, void *, s32);
void Archive_Math_0112(void *, void *, void *);
void Archive_Math_0113(void *, void *, void *, void *);
f32 Archive_Leaf_0114(f32);
f32 Archive_Leaf_0115(f32);
f32 Archive_Leaf_0116(f32);
f32 Archive_Leaf_0117(f32, f32, f32);
f32 Archive_Leaf_0118(f32, f32, f32);
s32 Archive_Leaf_0119(s32, s32);
void Archive_Math_0120(void *, f32, s32, f32, f32, f32, f32, f32, f32, f32);
void Archive_Math_0121(void);
void Archive_Leaf_0122(void *, f32);
void Archive_Leaf_0123(void *, void *, void *);
void Archive_Math_0124(void *, void *, void *, void *);
s32 Archive_Math_0125(void *, void *);
void Archive_Step_0126(void);
void Archive_Leaf_0127(void);
void Archive_Step_0128(void);
void Archive_Step_0129(void);
void Archive_Step_0130(void);

/* src/game/boot/archive_and_memory_epsilon.c */
void Archive_Step_0131(void);
void Archive_Step_0132(void);
void Archive_Step_0133(void);
void Archive_Step_0134(void);
void Archive_Step_0135(void);
s32 Archive_Step_0136(u16);
s32 Range_IsWithin16To255(s32);
void * System_GetActiveSlot(void);
void Archive_Leaf_0137(void *, s8, u16, f32, f32);
s32 Archive_Step_0138(void);
void Archive_Step_0139(void *);
void Archive_Math_0140(void *);
void Archive_Math_0141(void *);
void Archive_Math_0142(void *);
void Archive_Math_0143(void *);
void Archive_Math_0144(void *);
void Archive_Math_0145(void *);
void Archive_Math_0146(void *);
void Archive_Leaf_0147(void *);
s32 Archive_Leaf_0148(void *);
s32 Math_WrapMod33(s32);
s32 Archive_Step_0149(void *, void *);
s32 Archive_Step_0150(void *, void *);
s32 Archive_Step_0151(void *);
s32 Archive_Step_0152(void *);
void * Archive_Leaf_0153(void *);

/* src/game/boot/archive_and_memory_zeta.c */
void * Archive_Step_0154(void *);
void * Archive_Leaf_0155(void);
void Archive_Leaf_0156(void *);
void Archive_Leaf_0157(s32);
void * Archive_Step_0158(void);
void * Archive_Leaf_0159(void);
void * Archive_Step_0160(void);
void * Archive_Step_0161(void);
void Archive_Step_0162(s32);
s32 Archive_Leaf_0163(void);
void Archive_Step_0164(s32);
void Archive_Step_0165(s32);
void Archive_Step_0166(s32, s32);
void Archive_Step_0167(void);
void Archive_Step_0168(s32);
f32 Archive_Math_0169(f32, void *);
f32 Archive_Math_0170(void *, void *);
s32 Archive_Math_0171(void *, void *, s32, void *);
s32 Archive_Math_0172(void *, void *, s32, s32, void *);
void Archive_Math_0173(s32, s32, f32);
void Archive_Math_0174(u16);
void Archive_Math_0175(u16, f32, f32);
void Archive_Math_0176(u16, void *);
void Archive_Math_0177(u16, s32);
void Archive_Math_0178(u16, s32);
void Archive_Math_0179(u16, s32, f32);

/* src/game/boot/archive_and_memory_eta.c */
s32 Archive_Math_0180(u16, s32);
void Archive_Math_0181(s32, void *);
void Archive_Math_0182(u16, void *);
void Archive_Math_0183(u16, void *);
void Archive_Step_0184(s32);
void Archive_Leaf_0185(void *);
s32 StatusRecord_IsActiveBitSet(void *);
void Archive_Leaf_0186(void *, s32);
void Archive_Step_0187(void *);
void Archive_Step_0188(void *);
void Archive_Step_0189(void *, s32);
void Archive_Math_0190(void *, f32);
void Archive_Leaf_0191(void *, s32);
void Archive_Math_0192(void *);
void Archive_Step_0193(void *);
void Archive_Step_0194(void *);
void Archive_Step_0195(void *);
void Archive_Step_0196(void *);
void Archive_Leaf_0197(void *);
void Archive_Step_0198(void *);
void Archive_Leaf_0199(void *);
s32 Archive_Step_0200(s32);
u32 Archive_Leaf_0201(u32);
void * Archive_Leaf_0202(void *);
void * Archive_Leaf_0203(void);
u32 Archive_Leaf_0204(void);

/* src/game/boot/archive_and_memory_theta.c */
void Archive_Step_0205(void);
s32 Archive_Step_0206(void *);
void Archive_Leaf_0207(void);
s32 Archive_Step_0208(void *);
s32 Archive_Step_0209(u16, void *);
s32 Archive_Step_0210(u16, void *, void *);
s32 Archive_Step_0211(s32);
s32 Archive_Step_0212(s32, s32);
s32 Archive_Step_0213(s32, s32);
s32 Archive_Math_0214(s32, f32, f32);
s32 Archive_Math_0215(s32, f32, f32);
s32 Archive_Step_0216(s32);
s32 Archive_Step_0217(s32);
s32 Archive_Step_0218(s32, void *);
s32 Archive_Step_0219(s32);
s32 Archive_Step_0220(s32);
s32 Archive_Step_0221(s32, s32);
s32 Archive_Step_0222(s32);
void Archive_Leaf_0223(void);
void Archive_Step_0224(s32);
s32 Archive_Step_0225(u16);
s32 Archive_Step_0226(void);
s32 Archive_Step_0227(void);
s32 Archive_Step_0228(u16);
s32 Archive_Leaf_0229(void);
s32 Archive_Step_0230(u16);

/* src/game/boot/archive_and_memory_iota.c */
s32 Archive_Leaf_0231(void);
void Archive_Step_0232(s32);
void Archive_Step_0233(s32);
void Archive_Step_0234(s32);
u16 Archive_Leaf_0235(void);
s32 Archive_Leaf_0236(s32);
s32 Archive_Step_0237(void);

/* src/game/input/controller_and_save_core.c */
s32 InputSave_Step_0001(void);
u32 InputSave_Step_0002(s32, s32);
u32 InputSave_Step_0003(void);
s32 InputSave_Leaf_0004(void *, void *);
u32 InputSave_Step_0005(void);
void InputSave_Leaf_0006(s32, s32, u32);
void InputSave_Step_0007(void);
void InputSave_Step_0008(void *);
void InputSave_Step_0009(void);
void InputSave_Step_0010(s32);
void InputSave_Step_0011(u8, void *, s32, void *);
void InputSave_Step_0012(u8, void *);
void ControllerPak_FindFile(u8, void *, void *);
void InputSave_Step_0013(s32);
void InputSave_Step_0014(s32);
void InputSave_Step_0015(s32);
void InputSave_Step_0016(void *);
void InputSave_Step_0017(u8, u32, s32, s32);
void InputSave_Step_0018(u8, u32, s32, s32);
s32 InputSave_Step_0019(s32);
s32 Controller_GetPortStatusCode(u8);
void InputSave_Leaf_0020(s32);
void InputSave_Leaf_0021(s32);
void InputSave_Step_0022(s32);
void InputSave_Step_0023(void);
void InputSave_Step_0024(void *, void *, s32, s32);

/* src/game/input/controller_and_save_alpha.c */
void InputSave_Step_0025(void *, void *, s32, s32);
void InputSave_Step_0026(void *, void *, s32, s32);
s32 InputSave_Step_0027(s32, void *, s32);
void InputSave_Leaf_0028(u8);
void InputSave_Leaf_0029(void *);
s32 InputSave_Step_0030(s32, void *, s32);
void InputSave_Step_0031(void *, void *, s32, s32);
void InputSave_Step_0032(void *);
void InputSave_Leaf_0033(void *, void *);
void InputSave_Step_0034(s32);
void InputSave_Step_0035(void);
void InputSave_Step_0036(void *);
void InputSave_Leaf_0037(void);
void InputSave_Step_0038(s32, s32, void *);
void InputSave_Step_0039(s32, s32, s32);
s32 InputSave_Leaf_0040(s32, s32);
void * InputSave_Leaf_0041(s32);
void InputSave_Step_0042(void *);
void InputSave_Math_0043(void *);
void InputSave_Leaf_0044(f32);
void InputSave_Math_0045(s32);
void InputSave_Math_0046(void *);
void InputSave_Leaf_0047(void *, f32);
void InputSave_Leaf_0048(void *, s32, f32, s32);
void InputSave_Leaf_0049(void *);
void InputSave_Step_0050(void *);

/* src/game/input/controller_and_save_beta.c */
s32 InputSave_Leaf_0051(void *, void *, s32);
s32 InputSave_Leaf_0052(s32);
void InputSave_Math_0053(void *, void *);
void InputSave_Leaf_0054(s32);
void InputSave_Leaf_0055(void *, void *);
void InputSave_Leaf_0056(void *, void *);
void InputSave_Leaf_0057(s32);
void InputSave_Step_0058(void *);
void InputSave_Step_0059(void *);
void InputSave_Step_0060(s32);
void InputSave_Leaf_0061(s32);
void InputSave_Step_0062(void *);
void InputSave_Step_0063(void *);
void InputSave_Step_0064(s32);
void InputSave_Step_0065(s32, u16);
void * InputSave_Step_0066(void *, void *, s32, s32);
void * InputSave_Step_0067(void *, void *, s32, s32);
void * InputSave_Step_0068(void *, void *, s32, s32);
void * InputSave_Step_0069(void *, void *, s32, s32);
void * InputSave_Step_0070(void *, void *, s32, s32);
void * InputSave_Step_0071(void *, void *, s32, s32);
void * InputSave_Step_0072(void *, void *, s32, s32);
void * InputSave_Step_0073(void *, void *, s32, s32);
void * InputSave_Step_0074(void *, void *, s32, s32);
void * InputSave_Step_0075(void *, void *, s32, s32);
void * InputSave_Step_0076(void *, void *, s32, s32);

/* src/game/input/controller_and_save_gamma.c */
void * InputSave_Step_0077(void *, void *, s32, s32);

/* src/game/gfx/display_list_and_model_core.c */
void * GfxModel_Step_0001(void *, void *, s32, s32);
void * GfxModel_Step_0002(void *, void *, s32, s32);
void * GfxModel_Step_0003(void *, void *, void *, s32, s32);
void * GfxModel_Step_0004(void *, void *, void *, s32, s32);
void * GfxModel_Step_0005(void *, void *, void *, s32, s32);
void * GfxModel_Step_0006(void *, void *, void *, s32, s32);
void * GfxModel_Math_0007(void *, void *, void *, s32, f32);
void * GfxModel_Math_0008(void *, void *, void *, s32, f32);
void * GfxModel_Math_0009(void *, void *, void *, s32, f32);
void * GfxModel_Math_0010(void *, void *, void *, s32, f32);
s32 GfxModel_Step_0011(void);
s32 GfxModel_Math_0012(s32);
void GfxModel_Leaf_0013(void *);
s32 GfxModel_Leaf_0014(void);
void * GfxModel_Leaf_0015(s32);
f32 GfxModel_Leaf_0016(void *);
f32 GfxModel_Leaf_0017(void *, f32, f32);
void * TransformNode_ResolveBuffer(void *);
s32 GfxModel_Leaf_0018(void *);
s16 GfxModel_Math_0019(void *, void *, s16, s16, s16, void *, s16);
void GfxModel_Leaf_0020(void *, s16, s16);
s32 GfxModel_Math_0021(void *, void *, f32, void *);
s32 GfxModel_Math_0022(void *, void *, f32, s32);
s16 GfxModel_Step_0023(void *);
void GfxModel_Leaf_0024(void *);
void * GfxModel_Leaf_0025(void *, s32);

/* src/game/gfx/display_list_and_model_alpha.c */
void GfxModel_Leaf_0026(void *);
void Audio_TriggerIndexedEntry(void *, s32);
void GfxModel_Math_0027(void *, void *);
void GfxModel_Math_0028(s32, void *, void *, void *, void *);
void GfxModel_Math_0029(void *, void *, void *, void *, void *, void *);
void GfxModel_Math_0030(void *, void *, void *, void *, void *, void *);

/* src/game/gfx/display_list_and_model_beta.c */
void GfxModel_Math_0031(void *, void *, void *, void *);
void GfxModel_Math_0032(void *);
void GfxModel_Math_0033(void *);
void GfxModel_Math_0034(void *, s32);
void GfxModel_Leaf_0035(void *);

/* src/game/gfx/display_list_and_model_gamma.c */
void GfxModel_Leaf_0036(void *);
void GfxModel_Math_0037(void *);
void GfxModel_Math_0038(void *);
void GfxModel_Leaf_0039(void *);
void GfxModel_Math_0040(void *);
void GfxModel_Leaf_0041(void *);
void GfxModel_Leaf_0042(void *);
void GfxModel_Leaf_0043(void *);
s32 GfxModel_Step_0044(void);
void GfxModel_Leaf_0045(void *);
void GfxModel_Leaf_0046(void *);
void GfxModel_Math_0047(void *);
void GfxModel_Leaf_0048(void *);
void GfxModel_Leaf_0049(void *);
void GfxModel_Step_0050(void *);
void GfxModel_Leaf_0051(void *);
void GfxModel_Math_0052(void *);
void GfxModel_Math_0053(void *);

/* src/game/gfx/display_list_and_model_delta.c */
void GfxModel_Leaf_0054(void *);
void GfxModel_Leaf_0055(void *);
void GfxModel_Leaf_0056(void *);
void GfxModel_Math_0057(void *);
void GfxModel_Step_0058(s32);
s32 GfxModel_Leaf_0059(void *);
void GfxModel_Leaf_0060(void *);
void GfxModel_Leaf_0061(void *);
void GfxModel_Leaf_0062(void *);
s32 GfxModel_Leaf_0063(void);
void GfxModel_Math_0064(void *);
void GfxModel_Math_0065(void *);
void GfxModel_Math_0066(void *);
void GfxModel_Math_0067(void *);
void GfxModel_Math_0068(void *);

/* src/game/gfx/display_list_and_model_epsilon.c */
void GfxModel_Math_0069(void *);
void GfxModel_Math_0070(void *);
void GfxModel_Math_0071(void *);
void GfxModel_Math_0072(void *);
void GfxModel_Math_0073(void *);
void GfxModel_Math_0074(void *);
void GfxModel_Math_0075(void *);
void GfxModel_Leaf_0076(void *);
void GfxModel_Leaf_0077(void *);
void GfxModel_Math_0078(void *);
void GfxModel_Math_0079(void *);
void GfxModel_Math_0080(void *);
void GfxModel_Leaf_0081(void *);
void GfxModel_Leaf_0082(void *);
void GfxModel_Leaf_0083(void *);
s32 GfxModel_Step_0084(void);

/* src/game/gfx/display_list_and_model_zeta.c */
s32 GfxModel_Math_0085(void *);
s16 GfxModel_Leaf_0086(void *, void *);
void GfxModel_Leaf_0087(void *, void *);
void GfxModel_Leaf_0088(void *);
void GfxModel_Math_0089(void *);
s32 GfxModel_Leaf_0090(void *);

/* src/game/gfx/display_list_and_model_eta.c */
void GfxModel_Leaf_0091(void *);
void GfxModel_Math_0092(void *);
void GfxModel_Leaf_0093(void *);
void GfxModel_Step_0094(void *);
void GfxModel_Step_0095(s32);
void GfxModel_Leaf_0096(void *);
void GfxModel_Step_0097(void *);
void GfxModel_Step_0098(s32);
void GfxModel_Leaf_0099(void *);
void GfxModel_Math_0100(void *);
void GfxModel_Leaf_0101(void *);
void GfxModel_Math_0102(void *);
void GfxModel_Math_0103(void *);
void GfxModel_Math_0104(void *);
void GfxModel_Math_0105(void *);
void GfxModel_Math_0106(void *);
void GfxModel_Leaf_0107(void *);
void GfxModel_Leaf_0108(void *);
void GfxModel_Leaf_0109(void *);
void GfxModel_Leaf_0110(void *);
void GfxModel_Leaf_0111(void *);

/* src/game/gfx/display_list_and_model_theta.c */
void GfxModel_Math_0112(void *);
void GfxModel_Math_0113(void *);
void GfxModel_Math_0114(void *);
void GfxModel_Leaf_0115(void *);
void GfxModel_Step_0116(void *);
void GfxModel_Math_0117(void *);
void GfxModel_Math_0118(void *);
void GfxModel_Math_0119(void *);
void GfxModel_Math_0120(void *);
void GfxModel_Step_0121(void *);
void GfxModel_Math_0122(void *);
void GfxModel_Math_0123(void *);
void GfxModel_Math_0124(void *);
void GfxModel_Math_0125(void *);

/* src/game/gfx/display_list_and_model_iota.c */
s32 GfxModel_Math_0126(void *);
s32 GfxModel_Math_0127(f32, s32);

/* src/game/gfx/render_pipeline_core.c */
void GfxRender_Math_0001(void *);
void GfxRender_Math_0002(void *, void *);
void GfxRender_Math_0003(void *, void *);
void GfxRender_Leaf_0004(void);
void GfxRender_Math_0005(void *);
s16 GfxRender_Math_0006(void *);
s32 GfxRender_Math_0007(void *);
void GfxRender_Step_0008(void *);
void GfxRender_Leaf_0009(void *);
void GfxRender_Math_0010(void *);
void GfxRender_Leaf_0011(void *);
void GfxRender_Math_0012(void *);
void GfxRender_Math_0013(void *);
void GfxRender_Leaf_0014(void *);

/* src/game/gfx/render_pipeline_alpha.c */
void GfxRender_Math_0015(void *, s32);
s32 GfxRender_Leaf_0016(void *);
void GfxRender_Leaf_0017(void *);
s32 GfxRender_Leaf_0018(void *);
void GfxRender_Math_0019(void *);
s32 GfxRender_Leaf_0020(void *);
void GfxRender_Math_0021(void *);
s32 GfxRender_Leaf_0022(void *);
void GfxRender_Leaf_0023(void *);
void GfxRender_Leaf_0024(void *);
void GfxRender_Leaf_0025(void *, s32, s32, s32);
s32 GfxRender_Leaf_0026(void *);
s32 GfxRender_Leaf_0027(void *);
s32 GfxRender_Math_0028(void *);
void GfxRender_Leaf_0029(void *);
s32 GfxRender_Leaf_0030(void *, s32, s32, s32);

/* src/game/gfx/render_pipeline_beta.c */
void GfxRender_Math_0031(void *);
s32 GfxRender_Leaf_0032(void);
void GfxRender_Leaf_0033(void *);
void GfxRender_Math_0034(void *);
void GfxRender_Leaf_0035(void *);
void GfxRender_Math_0036(void *);
void GfxRender_Math_0037(void *);
void GfxRender_Leaf_0038(void *);
void GfxRender_Math_0039(void *);
void GfxRender_Leaf_0040(void *);
void GfxRender_Leaf_0041(void *);
s32 GfxRender_Math_0042(void *);
void GfxRender_Leaf_0043(void *);
void GfxRender_Leaf_0044(void);
void GfxRender_Leaf_0045(void *, void *);
void GfxRender_Math_0046(s32);

/* src/game/gfx/render_pipeline_gamma.c */
void * GfxRender_Leaf_0047(void *, s32, s32, void *);
void GfxRender_Leaf_0048(void *);
void GfxRender_Leaf_0049(void *);
void GfxRender_Math_0050(s32, f32, f32, f32, f32);
void GfxRender_Leaf_0051(void *);
s32 GfxRender_Leaf_0052(void *);
void GfxRender_Math_0053(void *);
void GfxRender_Leaf_0054(void *);
s32 GfxRender_Step_0055(void);
void GfxRender_Step_0056(void *);
void GfxRender_Math_0057(void *);
void GfxRender_Leaf_0058(void *);
void GfxRender_Leaf_0059(void *);
void GfxRender_Leaf_0060(void *);
s32 GfxRender_Leaf_0061(void *);
void GfxRender_Math_0062(void *);

/* src/game/gfx/render_pipeline_delta.c */
void GfxRender_Math_0063(void *);
void GfxRender_Leaf_0064(void *);
void GfxRender_Leaf_0065(void *, void *);
s32 GfxRender_Leaf_0066(void *, void *);
void GfxRender_Leaf_0067(void);
void * GfxRender_Step_0068(void *, void *);

/* src/game/gfx/render_pipeline_epsilon.c */
void * GfxRender_Step_0069(void *, void *, u32);
void * GfxRender_Math_0070(void *, void *, u16);
void GfxRender_Leaf_0071(void *);
void GfxRender_Math_0072(void *);
void GfxRender_Math_0073(void *);
void GfxRender_Leaf_0074(void *);
void GfxRender_Leaf_0075(void *);
void GfxRender_Math_0076(void *);
void GfxRender_Math_0077(void *);
void GfxRender_Leaf_0078(void *);

/* src/game/gfx/render_pipeline_zeta.c */
void GfxRender_Math_0079(void *);
void GfxRender_Leaf_0080(void *);
void GfxRender_Math_0081(void *);
void GfxRender_Math_0082(void *);

/* src/game/gfx/render_pipeline_eta.c */
void GfxRender_Leaf_0083(void *);
void GfxRender_Leaf_0084(void *);
void GfxRender_Math_0085(void *);
void GfxRender_Math_0086(void *);
void GfxRender_Leaf_0087(void *);
s32 GfxRender_Math_0088(void *, s32);
void GfxRender_Math_0089(void *, void *, void *, s32);
void GfxRender_Math_0090(void *, void *);

/* src/game/gfx/render_pipeline_theta.c */
void GfxRender_Math_0091(void *, void *);
void GfxRender_Math_0092(void *, void *, s32, s32, void *);
void GfxRender_Math_0093(void *, void *, void *);
void GfxRender_Math_0094(void *, void *, void *);
void GfxRender_Math_0095(void *, void *, s32, s32, void *);
void GfxRender_Math_0096(void *, s32, s32, s32, void *);
void GfxRender_Step_0097(void *, void *, s16);
void GfxRender_Leaf_0098(s32, s32);
void GfxRender_Leaf_0099(s32, s32);
void GfxRender_Leaf_0100(s32, s32, s32);
void GfxRender_Leaf_0101(s32, s32, s32);
void GfxRender_Leaf_0102(void *);
void GfxRender_Leaf_0103(s32);
void GfxRender_Leaf_0104(s32);
s16 GfxRender_Leaf_0105(s16);
void GfxRender_Step_0106(s16, s16, void *);
void GfxRender_Step_0107(s16, s16, void *);
void GfxRender_Step_0108(s16, s16, void *);
f32 GfxRender_Math_0109(s16);
void GfxRender_Math_0110(void *, void *, f32);
void GfxRender_Step_0111(s16, s32);
void GfxRender_Leaf_0112(s32, s32, s32);
u16 GfxRender_Math_0113(void *, void *);

/* src/game/gfx/effects_and_particles_core.c */
u16 GfxVfx_Math_0001(void *, void *);
s32 GfxVfx_Math_0002(void *, void *, void *);
s32 GfxVfx_Math_0003(void *, void *, void *);
s32 GfxVfx_Math_0004(void *, void *, s32, s32, void *);
s32 GfxVfx_Math_0005(void *, void *, s32, s32, void *);
s32 GfxVfx_Math_0006(void *, s32, s32, s32, void *);
void GfxVfx_Leaf_0007(void);
void * GfxVfx_Step_0008(void *);
void GfxVfx_Leaf_0009(void *, void *);
void * GfxVfx_Step_0010(void *, s16);
void GfxVfx_Leaf_0011(void *, void *, s16);
void * GfxVfx_Step_0012(void *, s16, s32);
void GfxVfx_Leaf_0013(void *, void *, s16, s32);
s32 GfxVfx_Leaf_0014(void *, void *, s32);
void Flags_SetHighBit16(void *);
void GfxVfx_Leaf_0015(void *);
void GfxVfx_Leaf_0016(void);
void GfxVfx_Step_0017(void);
void GfxVfx_Leaf_0018(void);
s16 GfxVfx_Leaf_0019(void *);
s32 GfxVfx_Leaf_0020(void *, void *, s16);
s16 GfxVfx_Math_0021(void *, s16);
s16 GfxVfx_Math_0022(void *, s16);
s32 GfxVfx_Math_0023(void *, s16);
s16 GfxVfx_Leaf_0024(s32, s16);
s16 GfxVfx_Leaf_0025(s32, s16);

/* src/game/gfx/effects_and_particles_alpha.c */
s16 GfxVfx_Leaf_0026(s32, s16);
void GfxVfx_Step_0027(void);
void GfxVfx_Math_0028(void *, void *, s16, s16, u16, u16);
void GfxVfx_Math_0029(void *, s32, void *, s32, void *, void *, s16, void *, u16, void *, void *, void *, void *, u16, s16, s16);
void GfxVfx_Math_0030(void *, s32, void *, s32, void *, void *, s16, void *, void *, s16, u16, void *, void *, void *, void *, u16, s16, s16);
void GfxVfx_Leaf_0031(s32, s32, s32, s32);
void GfxVfx_Leaf_0032(s32, s32, s32, s32);
void GfxVfx_Leaf_0033(void *, s16, void *, void *, void *, void *, void *, u16, s16, s16);
void GfxVfx_Leaf_0034(void *, s16, void *, void *, s16);
void GfxVfx_Leaf_0035(void *, void *, s16, void *, void *, void *, void *, void *, u16, s16, s16);
void GfxVfx_Leaf_0036(void *, void *, s16, void *, s16);
u16 GfxVfx_Step_0037(void *, void *, s16, void *, s16, u16);
s32 GfxVfx_Leaf_0038(void);
void GfxVfx_Leaf_0039(void *, void *, s16, void *, s16, s32, u16);
void GfxVfx_Math_0040(void);
void GfxVfx_Leaf_0041(void *, void *, s16, s16);
f32 GfxVfx_Math_0042(void *, void *, s16, s16);
f32 GfxVfx_Math_0043(void *, void *, s16, s16);
f32 GfxVfx_Math_0044(void *, void *, s16, s16);
f32 GfxVfx_Math_0045(void *, void *, s16, s16);

/* src/game/gfx/effects_and_particles_beta.c */
void GfxVfx_Leaf_0046(void *, void *, void *);
void GfxVfx_Math_0047(void *, void *, void *, void *);
void * GfxVfx_Math_0048(void *, void *);
void * GfxVfx_Step_0049(void *, s32, void *);
void * GfxVfx_Math_0050(void *, void *, s32);
void GfxVfx_Step_0051(void *);
void GfxVfx_Step_0052(void *);
void GfxVfx_Math_0053(void *, s32);
void GfxVfx_Math_0054(void *, s32);
s16 GfxVfx_Leaf_0055(s16);
void GfxVfx_Step_0056(void *);
void GfxVfx_Math_0057(void *, s32);
void GfxVfx_Math_0058(void *, s32);
s32 GfxVfx_Leaf_0059(void *);
s16 GfxVfx_Leaf_0060(f32);
s32 GfxVfx_Leaf_0061(void);
s32 GfxVfx_Leaf_0062(void *, s16, s16, f32, f32, s32, s32);
s16 GfxVfx_Math_0063(void *);
void GfxVfx_Math_0064(void *, void *, f32, f32, s32);
s32 GfxVfx_Math_0065(void *, void *, f32, s16);
void GfxVfx_Leaf_0066(void *, f32, f32, s32);
void GfxVfx_Step_0067(void);
void * GfxVfx_Step_0068(void *, u16);
void * LookupTable_FindByKey(s32);
s32 GfxVfx_Step_0069(void *);
void * GfxVfx_Step_0070(s32);

/* src/game/gfx/effects_and_particles_gamma.c */
void GfxVfx_Step_0071(void);
void * GfxVfx_Step_0072(s32);
s32 GfxVfx_Step_0073(void);
s32 GfxVfx_Step_0074(void);
void * GfxVfx_Step_0075(void);
void GfxVfx_Step_0076(void);
void GfxVfx_Step_0077(void);
void * GfxVfx_Step_0078(u32, s32);
void GfxVfx_Step_0079(void);
void GfxVfx_Step_0080(void);
void * GfxVfx_Step_0081(void *, s32, s32);
void GfxVfx_Step_0082(void);
s32 GfxVfx_Leaf_0083(s32);
s32 GfxVfx_Leaf_0084(s32, f32, s32);
s32 GfxVfx_Leaf_0085(s32);
s32 GfxVfx_Leaf_0086(f32, s32);
void GfxVfx_Step_0087(void *);
s32 GfxVfx_Step_0088(void *, void *);
void GfxVfx_Leaf_0089(void *);
s32 GfxVfx_Leaf_0090(s32);
void GfxVfx_Leaf_0091(void);
void GfxVfx_Leaf_0092(s32, void *);
void GfxVfx_Leaf_0093(void);
void GfxVfx_Leaf_0094(s32);
void GfxVfx_Step_0095(void);
s32 GfxVfx_Leaf_0096(void);

/* src/game/gfx/effects_and_particles_delta.c */
s32 GfxVfx_Math_0097(void *, f32, f32);
s32 GfxVfx_Leaf_0098(void);
void * GfxVfx_Step_0099(s32);
void * GfxVfx_Leaf_0100(void);
s32 GfxVfx_Step_0101(s32);
s32 GfxVfx_Leaf_0102(void);
s32 GfxVfx_Math_0103(void *);
s32 GfxVfx_Leaf_0104(void);
s32 GfxVfx_Leaf_0105(void);
s32 GfxVfx_Leaf_0106(void);
s16 GfxVfx_Leaf_0107(void);
s32 GfxVfx_Leaf_0108(void *, void *);
s32 GfxVfx_Leaf_0109(s32, s32, s32);
s32 GfxVfx_Leaf_0110(void);
s32 GfxVfx_Leaf_0111(void);
void GfxVfx_Math_0112(void *);
void * GfxVfx_Leaf_0113(void);
void GfxVfx_Step_0114(void);
void GfxVfx_Step_0115(void *, void *, s16);
void GfxVfx_Step_0116(void *, s16);
void GfxVfx_Math_0117(void *);
void GfxVfx_Math_0118(void *, void *);
void GfxVfx_Math_0119(void *);
s32 GfxVfx_Leaf_0120(void);
void GfxVfx_Leaf_0121(void *, void *);
void GfxVfx_Leaf_0122(f32, f32, f32);

/* src/game/gfx/effects_and_particles_epsilon.c */
void * GfxVfx_Math_0123(void *, f32);
void * GfxVfx_Math_0124(void *, f32);
s16 GfxVfx_Leaf_0125(s16, s16, s16);
s32 GfxVfx_Leaf_0126(s32, s32, s32);
s16 GfxVfx_Leaf_0127(s16, s16);
s16 GfxVfx_Math_0128(void *, void *);
s16 GfxVfx_Math_0129(void *, void *);
s16 GfxVfx_Math_0130(void *, void *);
void GfxVfx_Math_0131(void *, s16, f32);
f32 GfxVfx_Step_0132(void *, void *);
f32 GfxVfx_Math_0133(void *, void *);
f32 GfxVfx_Math_0134(void *);
void GfxVfx_Leaf_0135(void *, void *, void *);
void GfxVfx_Leaf_0136(void *, void *, void *);
void GfxVfx_Leaf_0137(void *, void *);
void GfxVfx_Leaf_0138(void *);
void * GfxVfx_Math_0139(void *, void *, s16);
void * GfxVfx_Math_0140(void *, void *, s16);
f32 GfxVfx_Leaf_0141(void *, void *);
void * GfxVfx_Leaf_0142(void *, void *, void *);
void * GfxVfx_Math_0143(void *);
void * GfxVfx_Leaf_0144(void *, f32);
void * GfxVfx_Leaf_0145(void *, void *, void *, void *);
void * GfxVfx_Math_0146(void *, void *, void *, void *);
f32 GfxVfx_Leaf_0147(void *, void *);
s32 GfxVfx_Math_0148(void *);

/* src/game/gfx/effects_and_particles_zeta.c */
s32 GfxVfx_Step_0149(void);
void GfxVfx_Math_0150(void *, void *);
s32 GfxVfx_Math_0151(void *, void *);
s32 GfxVfx_Leaf_0152(void *);
s32 GfxVfx_Leaf_0153(void *);
void GfxVfx_Math_0154(void *);
s16 GfxVfx_Math_0155(f32, s16, s16, void *, void *, void *);
s16 GfxVfx_Math_0156(void *, void *, void *);
s16 GfxVfx_Math_0157(s16, void *, void *);
f32 GfxVfx_Math_0158(void *, void *, void *);

/* src/game/gfx/effects_and_particles_eta.c */
f32 GfxVfx_Math_0159(void *, void *);
f32 GfxVfx_Math_0160(s16, s16, void *, void *);
s32 GfxVfx_Step_0161(s32, void *, void *, void *);
s16 GfxVfx_Step_0162(void *);
s16 GfxVfx_Math_0163(void *, void *);
f32 GfxVfx_Leaf_0164(void *, void *, void *, s32);

/* src/game/gfx/effects_and_particles_theta.c */
s32 GfxVfx_Math_0165(void *, void *, void *);
void GfxVfx_Step_0166(void *);
void * GfxVfx_Leaf_0167(void *);
void GfxVfx_Math_0168(void *, void *);
void GfxVfx_Step_0169(void *);
s32 GfxVfx_Math_0170(void *);
s32 GfxVfx_Leaf_0171(void *);
s32 GfxVfx_Math_0172(void *, s16, void *);
void GfxVfx_Step_0173(s16, void *, void *);
void GfxVfx_Leaf_0174(s32, s32, void *);
s32 GfxVfx_Math_0175(void *, void *, s16, f32, void *);
void GfxVfx_Step_0176(void *, void *, f32, void *);
s16 GfxVfx_Leaf_0177(s16, s16, s16);
s16 GfxVfx_Leaf_0178(void *, s16, s16, s16);
s16 Angle_QuantizeQuadrant(s16);
s16 GfxVfx_Leaf_0179(s16);
u16 GfxVfx_Leaf_0180(s32);
u16 GfxVfx_Leaf_0181(s32);
u16 GfxVfx_Leaf_0182(s32);
void GfxVfx_Step_0183(void *, s32);
void GfxVfx_Step_0184(void *, s32);
void GfxVfx_Leaf_0185(void *, s32);
void GfxVfx_Step_0186(void *);
void GfxVfx_Step_0187(void *);
void GfxVfx_Leaf_0188(void *);
void GfxVfx_Leaf_0189(void *);

/* src/game/gfx/effects_and_particles_iota.c */
void GfxVfx_Leaf_0190(void *, f32, void *, void *);
s32 GfxVfx_Math_0191(void *, void *);
void * GfxVfx_Leaf_0192(void *, void *);
void * GfxVfx_Leaf_0193(void *, s32);
s32 GfxVfx_Math_0194(f32, void *);
void GfxVfx_Step_0195(void *);

/* src/game/gfx/effects_and_particles_kappa.c */
void GfxVfx_Step_0196(void *);
void GfxVfx_Leaf_0197(f32, s32, void *, f32);
s32 GfxVfx_Leaf_0198(void);
s32 GfxVfx_Leaf_0199(s32, s32);
void GfxVfx_Step_0200(void *, s16, s16);
s32 GfxVfx_Math_0201(void *, s16, s16);
s32 GfxVfx_Leaf_0202(void *, void *, void *);
void GfxVfx_Step_0203(void *);
void * GfxVfx_Leaf_0204(void *);
void * GfxVfx_Leaf_0205(void *, void *, f32, f32, s16);
void GfxVfx_Step_0206(void *, void *);
s32 GfxVfx_Leaf_0207(void *, s32);
s32 GfxVfx_Leaf_0208(void *, f32);
s32 GfxVfx_Math_0209(void *, void *, s32, void *);
void GfxVfx_Math_0210(f32, void *);
void GfxVfx_Leaf_0211(void *);
void GfxVfx_Leaf_0212(void *);

/* src/game/gfx/effects_and_particles_lambda.c */
void GfxVfx_Math_0213(void *);
s32 GfxVfx_Leaf_0214(void *);
s16 GfxVfx_Leaf_0215(s16, s16, s16);
s16 GfxVfx_Leaf_0216(void *, s16, s16, s16);
void GfxVfx_Leaf_0217(void *);
void GfxVfx_Step_0218(void *);

/* src/game/gfx/effects_and_particles_mu.c */
void GfxVfx_Math_0219(void *);
void GfxVfx_Step_0220(void *, void *, s32, s32, u8, void *, s32);
void * GfxVfx_Step_0221(s16, s16, s16, s16, s16, s16, s32, s32, u8, void *, s32);
s32 GfxVfx_Leaf_0222(void *, void *, s32);
void GfxVfx_Leaf_0223(s32, s32, void *);
s32 GfxVfx_Math_0224(void);

/* src/game/ui/sprite_and_hud_core.c */
s32 UiSprite_Step_0001(void *);
void * UiSprite_Math_0002(void *, void *, f32, s32, s32, f32, void *, void *);
s32 UiSprite_Step_0003(void *);
s32 UiSprite_Math_0004(void *, s32, s32, s32, f32, void *, void *);
void UiSprite_Step_0005(void *, s32, s32, void *);
void UiSprite_Step_0006(void *, void *, f32, s32, void *);
s32 UiSprite_Math_0007(void *, void *, f32, f32, f32, s32, s32, void *);
s32 UiSprite_Math_0008(void *, void *, f32, s32, s32);
s32 UiSprite_Math_0009(void *, void *, f32, f32, f32, s32, s32, void *);
s32 UiSprite_Math_0010(void *, void *, f32, f32, f32, s32, s32);
s32 UiSprite_Math_0011(void *, void *, f32, f32, s32, void *);
void UiSprite_Leaf_0012(s32);
void UiSprite_Leaf_0013(s32);
void UiSprite_Leaf_0014(s32);
s16 UiSprite_Math_0015(void *, s32, s32, s32);
s16 UiSprite_Math_0016(void *);
s16 UiSprite_Math_0017(f32, f32, f32, f32, f32, f32);
s32 UiSprite_Math_0018(f32, f32, f32, f32, f32, f32);
s16 UiSprite_Math_0019(f32, f32, f32, f32);
s16 UiSprite_Math_0020(f32, f32, f32, f32, f32, f32);
s16 UiSprite_Math_0021(f32, f32, f32, f32);
s32 UiSprite_Step_0022(u16, u16, f32, f32, f32, f32);
s32 UiSprite_Math_0023(u16, u16, f32, f32, f32, f32, f32, f32);
s32 UiSprite_Step_0024(u16, u16, f32, f32, f32, f32);
s32 UiSprite_Math_0025(u16, u16, f32, f32, f32, f32, f32, f32);
void UiSprite_Leaf_0026(void *);

/* src/game/ui/sprite_and_hud_alpha.c */
void * UiSprite_Step_0027(void *, s32, s32, s32, u32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32);
s32 UiSprite_Step_0028(s8);
s32 UiSprite_Leaf_0029(s32);
s32 UiSprite_Step_0030(s8, u8);
s32 UiSprite_Math_0031(f32);
s32 UiSprite_Math_0032(f32, s32, s32);
void UiSprite_Math_0033(void *, s32, f32);
void UiSprite_Math_0034(f32, f32, f32, f32, s32, f32);
void * UiSprite_Leaf_0035(void *, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32);
void * UiSprite_Leaf_0036(void *, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32);
void UiSprite_Leaf_0037(void *, void *, void *, void *);
void UiSprite_Leaf_0038(void *, void *, void *, void *);
s32 UiSprite_Step_0039(void *);
s32 UiSprite_Step_0040(void *, void *);
s32 UiSprite_Step_0041(void *);
void * UiSprite_Step_0042(void *, void *, void *, s32, s32);
s32 UiSprite_Leaf_0043(void *);
void UiSprite_Leaf_0044(void *, void *, void *);
void UiSprite_Math_0045(void *);
void UiSprite_Step_0046(void *, void *);
void * UiSprite_Math_0047(void *, void *);
void UiSprite_Step_0048(void *, void *, void *);

/* src/game/ui/sprite_and_hud_beta.c */
void UiSprite_Math_0049(void *, void *, s32, void *, void *, void *);
void UiSprite_Math_0050(void *, void *, s32, void *, void *, void *);
void UiSprite_Leaf_0051(void *, void *);
void UiSprite_Leaf_0052(void *, f32, f32, f32, s16);
void UiSprite_Leaf_0053(void *, s16, void *, f32);
void UiSprite_Step_0054(void *, s32, void *, f32);
s32 UiSprite_Leaf_0055(void *);
s32 UiSprite_Leaf_0056(void *);
u32 UiSprite_Step_0057(void *, s32, void *, void *);
void UiSprite_Leaf_0058(void *, s32, void *);
s32 UiSprite_Leaf_0059(void *, void *, void *);
void UiSprite_Leaf_0060(void *, u16, void *);
void UiSprite_Leaf_0061(void *, void *, void *);
s32 UiSprite_Math_0062(void *, void *, f32, void *);
void UiSprite_Math_0063(void *, void *, f32, void *);
s32 UiSprite_Step_0064(void *);
void UiSprite_Step_0065(void *, s32, void *, void *);
void UiSprite_Step_0066(void *, s32, void *);
void * UiSprite_Step_0067(void *, void *, void *, s32);
void UiSprite_Leaf_0068(void *);
s32 UiSprite_Leaf_0069(void *, void *);

/* src/game/ui/sprite_and_hud_gamma.c */
void UiSprite_Math_0070(void *, void *);
s32 UiSprite_Leaf_0071(void *, void *);
void UiSprite_Leaf_0072(s32, void *, void *, void *);

/* src/game/ui/sprite_and_hud_delta.c */
s32 UiSprite_Leaf_0073(void *, s32, void *);
s32 UiSprite_Leaf_0074(void *, s32, u16, s32, void *);
s32 UiSprite_Leaf_0075(void *, s32, s32, s32);
void UiSprite_Math_0076(void *, void *, f32, void *, u16);
s32 UiSprite_Step_0077(void *, void *, s32);
void UiSprite_Leaf_0078(void *);
void * UiSprite_Step_0079(void *, void *);
void * UiSprite_Step_0080(void *, void *);
u32 UiSprite_Leaf_0081(void *, void *, void *, void *);
void UiSprite_Step_0082(void *, void *, void *, void *);
s32 UiSprite_Leaf_0083(void *);
void UiSprite_Leaf_0084(void *, void *, s32, void *, void *, void *);
void UiSprite_Leaf_0085(void *, f32, void *);
void UiSprite_Leaf_0086(void *);
s32 UiSprite_Leaf_0087(void *, void *);
void UiSprite_Leaf_0088(void *);
void UiSprite_Leaf_0089(void *, s32, void *);
void UiSprite_Leaf_0090(s32, s32, void *, void *, f32);
void UiSprite_Leaf_0091(s32, s32, void *, u16, f32);
s32 UiSprite_Leaf_0092(void *, void *, void *, void *);
void UiSprite_Leaf_0093(void *, s32, void *);
s32 UiSprite_Leaf_0094(void *, void *, void *, void *);
s32 UiSprite_Leaf_0095(void *, void *, void *);
void UiSprite_Leaf_0096(void *);
void UiSprite_Step_0097(void *);
void UiSprite_Step_0098(s32);

/* src/game/ui/sprite_and_hud_epsilon.c */
void UiSprite_Step_0099(void *);
void UiSprite_Leaf_0100(void *);
void * UiSprite_Step_0101(void *);
void * UiSprite_Step_0102(s32, s16, void *, s32, s32, void *, s32);
void * UiSprite_Step_0103(void *);
void * UiSprite_Step_0104(void *);
void * UiSprite_Step_0105(void *);
void * UiSprite_Step_0106(void *);
void * UiSprite_Leaf_0107(void);
void * UiSprite_Leaf_0108(void *);
void * UiSprite_Step_0109(void *, s32, u16);
void UiSprite_Step_0110(void *);
void UiSprite_Step_0111(void *);
void * UiSprite_Step_0112(s16, s16);
void * UiSprite_Step_0113(s32, s16, void *, s32);
void * UiSprite_Step_0114(s32, s16, s16, void *, void *, s32);
void * UiSprite_Step_0115(s32, s16, void *, void *, void *, s32);
void * UiSprite_Leaf_0116(s16, void *);
void * UiSprite_Leaf_0117(s32, s16, s16, void *, void *, void *, u16, s16, s32, s32, void *, f32);
void * UiSprite_Step_0118(s32, s16, s16, void *, void *, u16, s16, void *, s32);
void * UiSprite_Leaf_0119(void *);
void * UiSprite_Math_0120(void *, void *, u16, s16);
void * UiSprite_Leaf_0121(s32, void *, void *);
void UiSprite_Leaf_0122(void *);
void UiSprite_Leaf_0123(void *, void *);
void UiSprite_Leaf_0124(void *, void *);

/* src/game/ui/sprite_and_hud_zeta.c */
void * SpriteEntity_InitFromTables(void *, s16, s32);
void * UiSprite_Leaf_0125(void *, s32);
void * UiSprite_Math_0126(void *, void *);
void * UiSprite_Step_0127(s32, s32);
void * UiSprite_Step_0128(void *, void *);
void UiSprite_Leaf_0129(void *);

/* src/game/ui/sprite_and_hud_eta.c */
void UiSprite_Step_0130(void *);
void UiSprite_Math_0131(void *);
void UiSprite_Math_0132(void *);
void UiSprite_Leaf_0133(void *);
void * UiSprite_Step_0134(void *);
s16 UiSprite_Math_0135(void *);
void * UiSprite_Math_0136(void *, void *, u16);
void * UiSprite_Step_0137(void *, void *, u16);
void * UiSprite_Math_0138(void *, void *, u16);
void * UiSprite_Step_0139(void *, s16, u16);
void * UiSprite_Step_0140(void *, u16, u16);
void * UiSprite_Math_0141(void *);
void * UiSprite_Step_0142(void *, s16, s16, s16);
s32 UiSprite_Step_0143(void *, u16);
void * UiSprite_Step_0144(void *, s32, u16);
void * UiSprite_Step_0145(void *, u8);
void * UiSprite_Step_0146(void *, u16);
void * UiSprite_Step_0147(void *, u16);
void * UiSprite_Step_0148(void *, u16);
void * UiSprite_Step_0149(void *, u16);
u32 UiSprite_Step_0150(void *, u16);
void * UiSprite_Step_0151(void *, s32, u16);
u32 UiSprite_Step_0152(void *, void *);
s32 UiSprite_Step_0153(void *);
s32 UiSprite_Step_0154(void *);
void * UiSprite_Math_0155(void *, f32);

/* src/game/ui/sprite_and_hud_theta.c */
void * UiSprite_Step_0156(void *, s32);
s32 UiSprite_Step_0157(void *);
u32 PoolObject_ValidateActive(void *);
s32 UiSprite_Step_0158(void *);
void * UiSprite_Step_0159(void *);
void * UiSprite_Step_0160(void *);
void * UiSprite_Step_0161(void *);
void * UiSprite_Step_0162(void *);
void * UiSprite_Step_0163(void *);
void * UiSprite_Math_0164(void *, void *);
void * UiSprite_Step_0165(void *, s32, s32, u16);
void UiSprite_Step_0166(void *, s32);
s32 UiSprite_Leaf_0167(void *);
s32 UiSprite_Step_0168(void *, u16);
void UiSprite_Step_0169(void *);
void * UiSprite_Step_0170(void *, void *);
void * UiSprite_Step_0171(void *);
s32 UiSprite_Math_0172(void *, void *, void *, void *, s32, s32, s32, s32, s32, void *, s32);
void * UiSprite_Step_0173(void *, void *, void *, void *, s32, s32, u16, u16, s32, void *);
void UiSprite_Step_0174(s32, s32, void *, void *, u16);
void * UiSprite_Step_0175(s32, u16, s16, s16, void *, u16, void *);
void UiSprite_Step_0176(void *, s16, s16, s16, u16);
void * UiSprite_Step_0177(void *, void *, f32, void *);
s32 UiSprite_Math_0178(void *, void *, f32);
void * UiSprite_Math_0179(void *, s32, f32, f32, void *, f32);
void * UiSprite_Step_0180(void *, s32, s32);

/* src/game/ui/sprite_and_hud_iota.c */
void * UiSprite_Math_0181(void *, f32);
void * UiSprite_Math_0182(void *, f32);
void * UiSprite_Math_0183(void *, f32);
void * UiSprite_Math_0184(void *, void *);
void UiSprite_Step_0185(void *, s32, s32);
void UiSprite_Step_0186(void *, s16, s16, s32, s32, u16);
void * UiSprite_Leaf_0187(void *, void *, s32, void *);
void UiSprite_Leaf_0188(void *);
void UiSprite_Leaf_0189(void *);
s32 UiSprite_Math_0190(f32, void *, void *);
void UiSprite_Math_0191(f32, void *, void *);
void UiSprite_Leaf_0192(void *, void *, void *, s32);
void UiSprite_Leaf_0193(void);
s32 UiSprite_Math_0194(void *, f32, f32, f32, u16);
s32 UiSprite_Step_0195(void *, s16, s16, s16, u16);
s32 UiSprite_Math_0196(void *, f32, f32, f32, u16);
void UiSprite_Leaf_0197(void *, void *, void *, void *);
void UiSprite_Math_0198(void *, f32, s16, u16);
void UiSprite_Leaf_0199(s32);
void UiSprite_Leaf_0200(s32);
void UiSprite_Leaf_0201(s32);
void UiSprite_Leaf_0202(s32);
void UiSprite_Leaf_0203(s32);
void UiSprite_Leaf_0204(s32);
void UiSprite_Leaf_0205(s32);
void UiSprite_Leaf_0206(s32);

/* src/game/ui/sprite_and_hud_kappa.c */
void UiSprite_Leaf_0207(s32);
void UiSprite_Leaf_0208(s32);
void UiSprite_Leaf_0209(s32);
void UiSprite_Leaf_0210(s32);
void UiSprite_Leaf_0211(s32);
void UiSprite_Leaf_0212(s32);
void UiSprite_Leaf_0213(s32);
void UiSprite_Leaf_0214(s32);
void UiSprite_Leaf_0215(s32);
void UiSprite_Leaf_0216(s32);
void UiSprite_Leaf_0217(s32);
void UiSprite_Leaf_0218(s32);
void UiSprite_Leaf_0219(s32);
void UiSprite_Leaf_0220(void *);
s32 UiSprite_Leaf_0221(void *);
s32 UiSprite_Leaf_0222(void *);

/* src/game/world/scene_and_collision_core.c */
void WorldCol_Leaf_0001(void *);
void WorldCol_Leaf_0002(void *, s32);
void WorldCol_Leaf_0003(void *);
void WorldCol_Leaf_0004(void *);
void WorldCol_Math_0005(void *);
void WorldCol_Math_0006(void *);

/* src/game/world/scene_and_collision_alpha.c */
void WorldCol_Math_0007(void *);
void WorldCol_Math_0008(void *);
void WorldCol_Math_0009(void *);
void WorldCol_Leaf_0010(void *);
void WorldCol_Math_0011(void *);
void WorldCol_Step_0012(void *);
void WorldCol_Leaf_0013(void *);
void WorldCol_Math_0014(void *);
void WorldCol_Leaf_0015(void *);
void WorldCol_Leaf_0016(void *);
void WorldCol_Leaf_0017(void *);
s32 WorldCol_Leaf_0018(void *);
s32 WorldCol_Leaf_0019(void *);
void * WorldCol_Leaf_0020(void *);
void * WorldCol_Leaf_0021(void *);
void WorldCol_Leaf_0022(void *);
void WorldCol_Math_0023(void *);
s32 WorldCol_Leaf_0024(void *);
void WorldCol_Leaf_0025(void *);
void WorldCol_Math_0026(void *);
s32 WorldCol_Math_0027(void *);
void WorldCol_Leaf_0028(void *);
void WorldCol_Leaf_0029(void *);
void WorldCol_Math_0030(void *);
s32 WorldCol_Leaf_0031(void *);
s32 WorldCol_Leaf_0032(void *);

/* src/game/world/scene_and_collision_beta.c */
void WorldCol_Leaf_0033(void *);
void WorldCol_Leaf_0034(void *);
void WorldCol_Leaf_0035(void *);

/* src/game/world/scene_and_collision_gamma.c */
void WorldCol_Math_0036(void *);

/* src/game/world/scene_and_collision_delta.c */
s32 WorldCol_Math_0037(void *);
void WorldCol_Math_0038(void *);
void WorldCol_Math_0039(void *);
s32 WorldCol_Leaf_0040(void *, s16, s16, u8);
s32 WorldCol_Leaf_0041(void *, void *);
s32 WorldCol_Leaf_0042(void *, void *);
void WorldCol_Leaf_0043(void *);
void WorldCol_Leaf_0044(void *);
void WorldCol_Math_0045(void *);
s32 WorldCol_Math_0046(void *);
void WorldCol_Leaf_0047(void *);
void * WorldCol_Leaf_0048(void *, void *, void *, void *, s16);
void WorldCol_Leaf_0049(void *);
s32 WorldCol_Leaf_0050(void *);

/* src/game/world/scene_and_collision_epsilon.c */
void WorldCol_Math_0051(void *);
void * WorldCol_Leaf_0052(void *, f32, s32);
void * WorldCol_Step_0053(void *, f32, s32);
void * WorldCol_Step_0054(void *, f32, s32, s32);
void * WorldCol_Step_0055(void *, f32, s32, s32);
void * WorldCol_Step_0056(void *, s32, f32, s32, s32);

/* src/game/world/scene_and_collision_zeta.c */
void WorldCol_Step_0057(void *);
void * WorldCol_Math_0058(void *, void *, void *, f32, s32, s32, s32);
void * WorldCol_Math_0059(void *, void *, f32, f32, f32, s32, s32, s32, s32);
void * WorldCol_Math_0060(void *, void *, f32, f32, f32, s32, s32, s32);
void * WorldCol_Math_0061(void *, void *, void *, f32, f32, s32, s32, s32, s32);
void * WorldCol_Math_0062(void *, void *, void *, f32, f32, s32, s32, s32);
void * WorldCol_Math_0063(void *, s16, f32, f32, f32, f32, s32, s32, s32, s32);
void * WorldCol_Math_0064(void *, s16, f32, f32, f32, f32, s32, s32, s32);
void * WorldCol_Math_0065(void *, void *, f32, f32, f32, s32, s32, s32, s32);
void * WorldCol_Math_0066(void *, void *, f32, f32, f32, s32, s32, s32);
void WorldCol_Step_0067(void *, void *, void *);
void WorldCol_Math_0068(void *);
void * WorldCol_Math_0069(void *, s16, f32, s16, f32);
void WorldCol_Step_0070(void *);
s32 WorldCol_Step_0071(void *);
void WorldCol_Step_0072(void *);
void WorldCol_Step_0073(void *);
void WorldCol_Leaf_0074(void *);
void WorldCol_Math_0075(void *);
void WorldCol_Math_0076(void *);
s32 WorldCol_Leaf_0077(void *);
void * WorldCol_Step_0078(void *, s16, s32, f32, u8);
void * WorldCol_Leaf_0079(void *, s16, u8, f32, u8);
void * WorldCol_Step_0080(void *, s16, u8);
void * WorldCol_Step_0081(void *, s16, u8);
void * WorldCol_Step_0082(void *, s16, u8);

/* src/game/world/scene_and_collision_eta.c */
void * WorldCol_Math_0083(void *, s16, u8);
void * WorldCol_Leaf_0084(void *, s16, u8);
void * WorldCol_Leaf_0085(void *, f32, void *, void *);
void WorldCol_Math_0086(void *);
s32 WorldCol_Math_0087(f32, void *, void *);
s32 WorldCol_Leaf_0088(void *, s8, s8, s8, s32);
s32 WorldCol_Leaf_0089(void *, s32);
s32 WorldCol_Leaf_0090(void *);
u8 WorldCol_Leaf_0091(void *);
u8 WorldCol_Leaf_0092(void *);
u8 WorldCol_Leaf_0093(void *);
void * WorldCol_Math_0094(s32, f32, f32, f32, s16, s16, s16, f32, f32, f32, u8, u8, u8, s32);
void WorldCol_Math_0095(void *, f32, s16, u16);
void WorldCol_Leaf_0096(void *, void *, void *, void *);
void WorldCol_Leaf_0097(void *, void *, void *, void *);
s16 WorldCol_Math_0098(void *, void *);
void WorldCol_Leaf_0099(void *, s32, void *, s32, s32, u16, u8);
s32 WorldCol_Leaf_0100(s32, void *, s32, s32, s16, void *, s16, s16, void *);
void WorldCol_Leaf_0101(s32, void *, void *, s32, s32, s16);
s32 WorldCol_Leaf_0102(s32, void *, s16);
void * WorldCol_Step_0103(void *);

/* src/game/world/scene_and_collision_theta.c */
s32 WorldCol_Leaf_0104(void *, u8, f32);
void WorldCol_Leaf_0105(void *);

/* src/game/world/scene_and_collision_iota.c */
void * WorldCol_Math_0106(void *);

/* src/game/world/scene_and_collision_kappa.c */
s32 WorldCol_Leaf_0107(void *);
void * WorldCol_Leaf_0108(void *, u8);
void WorldCol_Leaf_0109(void *);
void WorldCol_Math_0110(void *);
s32 WorldCol_Leaf_0111(void *);
void WorldCol_Leaf_0112(void *);

/* src/game/world/scene_and_collision_lambda.c */
void WorldCol_Math_0113(void *);
void WorldCol_Math_0114(void *);
void WorldCol_Leaf_0115(void *);
void WorldCol_Math_0116(void *);
void WorldCol_Math_0117(void *);
void * WorldCol_Leaf_0118(void *, void *, s32, void *, f32, f32, u8, void *, s32);

/* src/game/actor/entity_behavior_core.c */
s32 ActorCore_Leaf_0001(void *, s32, f32);
void * ActorCore_Leaf_0002(s32, s32, f32);
s32 ActorCore_Leaf_0003(s32, s32);
void * ActorCore_Leaf_0004(void *, void *);
s32 ActorCore_Leaf_0005(s16, s16, void *, f32, f32, f32, f32, f32, f32, void *, void *, s32, s32);
s32 ActorCore_Leaf_0006(s32, f32, f32, f32, s32, s32, void *, f32, f32);
void ActorCore_Leaf_0007(void *, f32);
void ActorCore_Math_0008(void *, f32);
void * ActorCore_Leaf_0009(void *);
void ActorCore_Step_0010(void *);
s32 ActorCore_Math_0011(void *, void *);
void * ActorCore_Leaf_0012(void *, s16);
void ActorCore_Leaf_0013(void *);
s32 ActorCore_Leaf_0014(void *);
void ActorCore_Math_0015(void *);

/* src/game/actor/entity_behavior_alpha.c */
s32 ActorCore_Math_0016(void *);
void * ActorCore_Leaf_0017(s16, void *, void *, f32);
void ActorCore_Leaf_0018(void *);
void ActorCore_Leaf_0019(void *);
void ActorCore_Leaf_0020(void *);
void ActorCore_Leaf_0021(void *);
s32 ActorCore_Leaf_0022(void *, f32, f32, f32);
void ActorCore_Leaf_0023(void *, void *);
void * ActorCore_Leaf_0024(s16, void *, f32, f32);
void ActorCore_Leaf_0025(void *);
void ActorCore_Leaf_0026(void *);
void ActorCore_Leaf_0027(void *, f32);
void ActorCore_Leaf_0028(void *, void *);
void * ActorCore_Leaf_0029(void *, s16, f32);
void ActorCore_Leaf_0030(void *);

/* src/game/actor/entity_behavior_beta.c */
void ActorCore_Math_0031(void *);
void * ActorCore_Leaf_0032(void *, s16, f32, s16, s16);
void ActorCore_Leaf_0033(void *);
void ActorCore_Leaf_0034(void *);
s32 ActorCore_Leaf_0035(void *);
s32 ActorCore_Leaf_0036(void *, f32, f32, f32);
s32 ActorCore_Leaf_0037(void *, f32);
s16 ActorCore_Leaf_0038(f32, f32);
void ActorCore_Leaf_0039(void *, void *, void *, s32);
s32 ActorCore_Leaf_0040(void *);
void * ActorCore_Leaf_0041(s32, s16, s16, s32, void *);
void * ActorCore_Leaf_0042(void *, f32, f32, f32, f32);
void ActorCore_Math_0043(void *, void *, f32);
void ActorCore_Leaf_0044(void *);

/* src/game/actor/entity_behavior_gamma.c */
void * ActorCore_Leaf_0045(void *, s16, f32, void *);
s32 ActorCore_Leaf_0046(void *, f32, f32, f32);
void ActorCore_Leaf_0047(void *);
void * ActorCore_Leaf_0048(s32, s16, s16, void *, void *, s32, s16, void *);
void * ActorCore_Leaf_0049(s32, s16, s16, void *, void *, s32, s16, void *);
s32 ActorCore_Leaf_0050(void *, s16, void *);
s32 ActorCore_Leaf_0051(void *, s16, void *);
s32 ActorCore_Leaf_0052(void *, void *, void *);

/* src/game/actor/entity_behavior_delta.c */
s32 ActorCore_Math_0053(s32, void *, void *, void *, f32, f32, s32, s32);
void * ActorCore_Leaf_0054(s32, void *, s32, f32);
s32 ActorCore_Leaf_0055(void *);
s32 ActorCore_Leaf_0056(void *);

/* src/game/actor/entity_behavior_epsilon.c */
s32 ActorCore_Leaf_0057(s32, void *, void *, f32);
void ActorCore_Leaf_0058(void);
s32 ActorCore_Math_0059(void *, void *, f32);
s32 ActorCore_Step_0060(void *);
void ActorCore_Leaf_0061(void *);
void ActorCore_Leaf_0062(void *);

/* src/game/actor/entity_behavior_zeta.c */
void ActorCore_Leaf_0063(void *);
void ActorCore_Leaf_0064(void *);
void * ActorCore_Leaf_0065(void *);
s32 ActorCore_Leaf_0066(void *);
s32 ActorCore_Leaf_0067(void *);
s32 ActorCore_Math_0068(void *);
void * ActorCore_Leaf_0069(void *);
s32 ActorCore_Leaf_0070(void *);
s32 ActorCore_Math_0071(void *);
void ActorCore_Math_0072(void *);
void ActorCore_Math_0073(void *);
void ActorCore_Math_0074(void *);
s32 ActorCore_Leaf_0075(void *);
void ActorCore_Leaf_0076(void *);
void ActorCore_Leaf_0077(void *);
void ActorCore_Leaf_0078(void *);

/* src/game/actor/entity_behavior_eta.c */
s32 ActorCore_Math_0079(void *, s32, s32);
void * ActorCore_Leaf_0080(void *);
s32 ActorCore_Math_0081(void *, f32);
s32 ActorCore_Leaf_0082(s32, void *, f32, f32, f32, void *);
void * ActorCore_Leaf_0083(void *, f32, f32);
s32 ActorCore_Leaf_0084(s32, void *, f32, f32, s32);
s32 ActorCore_Leaf_0085(void *, s32, f32, void *);
void ActorCore_Leaf_0086(void *, void *, void *);
void ActorCore_Math_0087(void *, void *, void *);
void ActorCore_Leaf_0088(void *);
s32 ActorCore_Leaf_0089(void *, void *, void *);
void * ActorCore_Leaf_0090(void *, void *, f32, f32, f32);
void * ActorCore_Leaf_0091(void *, void *, f32, f32);
void * ActorCore_Leaf_0092(void *);

/* src/game/actor/entity_behavior_theta.c */
void ActorCore_Math_0093(void *);
void ActorCore_Step_0094(void *, s32);
s32 ActorCore_Leaf_0095(void *);
void ActorCore_Math_0096(void *, s32);
void * ActorCore_Math_0097(void *);
void * ActorCore_Math_0098(void *);
s32 ActorCore_Step_0099(void *);
u16 ActorCore_Step_0100(void *);
s32 ActorCore_Leaf_0101(void *, void *);
s32 ActorCore_Leaf_0102(void *);
s32 ActorCore_Leaf_0103(void *);
void ActorCore_Step_0104(void *, s32, s32);
void ActorCore_Step_0105(void *, s32, s32);

/* src/game/actor/entity_behavior_iota.c */
s32 ActorCore_Math_0106(void *, s32, s32, s32);

/* src/game/combat/combat_and_hitboxes_core.c */
s32 CombatCore_Leaf_0001(void *, void *);
s32 CombatCore_Leaf_0002(void *);
s32 CombatCore_Math_0003(void *, s32);
s32 CombatCore_Step_0004(void *, u16);
s32 CombatCore_Leaf_0005(u8);
s32 CombatCore_Leaf_0006(u8);

/* src/game/combat/combat_and_hitboxes_alpha.c */
s32 CombatCore_Leaf_0007(u8);
s32 CombatCore_Leaf_0008(s32);
s32 CombatCore_Math_0009(void *);
s32 CombatCore_Step_0010(void *);
s32 CombatCore_Leaf_0011(void *);
s32 CombatCore_Step_0012(void *);
s32 CombatCore_Leaf_0013(void *);
s32 CombatCore_Leaf_0014(void *);
s32 CombatCore_Step_0015(void *);
void CombatCore_Math_0016(void *);
s32 CombatCore_Leaf_0017(void *);
s32 CombatCore_Leaf_0018(void *);
s32 CombatCore_Leaf_0019(void *);
void * CombatCore_Leaf_0020(void *);
s32 CombatCore_Leaf_0021(void *, void *, s32, f32, f32, u8, u8);
s32 CombatCore_Leaf_0022(void *, void *, s32, f32, f32, u8, u8);
s32 CombatCore_Math_0023(void *, u32, u8, f32, f32, u8, u8);
s32 CombatCore_Leaf_0024(void *, void *);
s32 CombatCore_Leaf_0025(void *, void *);
s32 CombatCore_Step_0026(void *, s32);
s32 CombatCore_Leaf_0027(void *);
s32 CombatCore_Leaf_0028(void *);

/* src/game/combat/combat_and_hitboxes_beta.c */
s32 CombatCore_Leaf_0029(void *, f32, f32);
f32 CombatCore_Leaf_0030(void *, f32);
s32 CombatCore_Leaf_0031(void *, f32, f32);
s32 CombatCore_Leaf_0032(void *, s32);
s32 CombatCore_Leaf_0033(void *, void *, u32, u8, u8);
s32 CombatCore_Leaf_0034(void *, f32, f32);
s32 CombatCore_Leaf_0035(void *, f32);
s32 CombatCore_Leaf_0036(void *);
s32 CombatCore_Leaf_0037(void *, s32);
void * CombatCore_Leaf_0038(void *, s32);
s32 CombatCore_Leaf_0039(void *);
s32 CombatCore_Leaf_0040(void *, s32);
s32 CombatCore_Leaf_0041(void *, s32);
s32 CombatCore_Leaf_0042(void *, s32, s32);
u8 CombatCore_Leaf_0043(void *);
s32 CombatCore_Leaf_0044(void *, s32);
s32 CombatCore_Leaf_0045(void *, s32, s32);
s32 CombatCore_Leaf_0046(void *, s32, s32);
s32 CombatCore_Leaf_0047(void *, s32);
s32 CombatCore_Leaf_0048(void *, s32);
s32 CombatCore_Leaf_0049(void *, s32);
s32 CombatCore_Leaf_0050(void *, s32, s32, s32);
s32 CombatCore_Leaf_0051(void *, s32, s32, s32);
s32 CombatCore_Math_0052(void *, u32, u8, u8, u8);
s32 CombatCore_Leaf_0053(void *, s32, s32);
s32 CombatCore_Leaf_0054(void *, s32, s32);

/* src/game/combat/combat_and_hitboxes_gamma.c */
s32 CombatCore_Step_0055(void *, void *, u8);
s32 CombatCore_Leaf_0056(void *, s32, s32);
s32 CombatCore_Leaf_0057(void *, s32);
s32 CombatCore_Leaf_0058(void *, s32);
s32 CombatCore_Leaf_0059(void *);
s32 CombatCore_Leaf_0060(void *, s32, s32);
f32 CombatCore_Leaf_0061(void *, f32, f32);
void * CombatCore_Leaf_0062(void *);
void CombatCore_Step_0063(void *);
void CombatCore_Math_0064(void *);
void CombatCore_Step_0065(void *);
s32 CombatCore_Step_0066(void *);
s32 CombatCore_Leaf_0067(void *);
s32 CombatCore_Leaf_0068(void *);
s32 CombatCore_Step_0069(void *);
s32 CombatCore_Leaf_0070(void *);
void * CombatCore_Leaf_0071(void *);
void CombatCore_Step_0072(void *);
void CombatCore_Math_0073(void *);
void CombatCore_Step_0074(void *);
void CombatCore_Leaf_0075(void *);
void CombatCore_Step_0076(void *);
void CombatCore_Math_0077(void *);
s32 CombatCore_Step_0078(void *);
s32 CombatCore_Step_0079(void *);
s32 CombatCore_Math_0080(void *);

/* src/game/combat/combat_and_hitboxes_delta.c */
s32 CombatCore_Math_0081(void *);
s32 CombatCore_Math_0082(void *);
s32 CombatCore_Leaf_0083(s32);
s32 CombatCore_Leaf_0084(void);
s32 CombatCore_Math_0085(void *, s16, f32, f32, s16);
s32 CombatCore_Step_0086(void *, s16);
s32 CombatCore_Math_0087(s32);
s32 CombatCore_Math_0088(u16);
s32 CombatCore_Step_0089(void);
s32 CombatCore_Step_0090(void);
s32 CombatCore_Step_0091(void);
s32 CombatCore_Step_0092(void);
s32 CombatCore_Step_0093(u8);
void CombatCore_Math_0094(s32);
void * CombatCore_Leaf_0095(void *);
void CombatCore_Leaf_0096(void *);
void CombatCore_Math_0097(void *);
void CombatCore_Leaf_0098(void *);

/* src/game/ui/menu_and_frontend_core.c */
void UiMenu_Math_0001(void *);
void UiMenu_Step_0002(void *);
void UiMenu_Math_0003(void *);
void UiMenu_Leaf_0004(void *);
s32 UiMenu_Leaf_0005(void *, f32);
s32 UiMenu_Leaf_0006(void *, f32);
s32 UiMenu_Leaf_0007(void *);
s32 UiMenu_Leaf_0008(void *, f32, f32);
void * UiMenu_Math_0009(void *);

/* src/game/ui/menu_and_frontend_alpha.c */
s32 UiMenu_Math_0010(void *, u16, u16);
void * UiMenu_Leaf_0011(void *, void *, void *);
void UiMenu_Leaf_0012(void *);
void UiMenu_Leaf_0013(void *);
void UiMenu_Math_0014(void *);
void UiMenu_Step_0015(void *);
s32 UiMenu_Leaf_0016(void *);
s32 UiMenu_Leaf_0017(void *);
s32 UiMenu_Leaf_0018(void *);

/* src/game/ui/menu_and_frontend_beta.c */
s32 UiMenu_Leaf_0019(void *);
s32 UiMenu_Step_0020(void *);
s32 UiMenu_Leaf_0021(void *);
s32 UiMenu_Leaf_0022(void *, s32);
s32 UiMenu_Math_0023(void *, s32);
void UiMenu_Leaf_0024(void *, f32, f32, f32, f32, f32, f32);
void UiMenu_Leaf_0025(void *);
void UiMenu_Leaf_0026(void *);
s32 UiMenu_Leaf_0027(void *);

/* src/game/ui/menu_and_frontend_gamma.c */
void UiMenu_Math_0028(void *);
void UiMenu_Math_0029(void *);
void UiMenu_Leaf_0030(void *);
s32 UiMenu_Leaf_0031(void);
s32 UiMenu_Step_0032(void *, s32, s32);
s32 UiMenu_Step_0033(void *, s32, s32);

/* src/game/ui/menu_and_frontend_delta.c */
void UiMenu_Leaf_0034(void *);
void UiMenu_Leaf_0035(void *);
void UiMenu_Leaf_0036(void *);
void UiMenu_Leaf_0037(void *);
void UiMenu_Leaf_0038(void *);
void * UiMenu_Step_0039(void *, void *, void *);

/* src/game/ui/menu_and_frontend_epsilon.c */
s32 UiMenu_Leaf_0040(void *, void *);
void UiMenu_Leaf_0041(void *);
void UiMenu_Leaf_0042(void *, void *);
void * UiMenu_Leaf_0043(void *, s32, s32);
void UiMenu_Leaf_0044(void *, f32, f32, f32);
void UiMenu_Leaf_0045(void *, f32, s32);
void UiMenu_Leaf_0046(void *, f32, f32, f32);
s32 UiMenu_Leaf_0047(void *);
void UiMenu_Leaf_0048(void *, s32);
void UiMenu_Leaf_0049(void *, s32, s32);
s32 UiMenu_Leaf_0050(void *, s32);
void * UiMenu_Leaf_0051(s32);
void * UiMenu_Leaf_0052(void *);
void * UiMenu_Leaf_0053(void *);
void * UiMenu_Leaf_0054(void *);
void * UiMenu_Leaf_0055(void *);
void * UiMenu_Leaf_0056(void *);
s8 UiMenu_Leaf_0057(s32, s32);
s32 UiMenu_Leaf_0058(s32, s32);
s8 UiMenu_Leaf_0059(s32);
s8 UiMenu_Leaf_0060(s32);
void * UiMenu_Math_0061(s32, void *);
void UiMenu_Math_0062(u8, s32, s16);
void * UiMenu_Step_0063(void);
void * UiMenu_Step_0064(s16, s32);
void * UiMenu_Math_0065(void);

/* src/game/ui/menu_and_frontend_zeta.c */
void UiMenu_Step_0066(s16, s32, s32);
void UiMenu_Step_0067(void);
s32 UiMenu_Step_0068(void);
void UiMenu_Step_0069(void);
void UiMenu_Step_0070(void);
void * UiMenu_Step_0071(void *, s32, s32);
s32 UiMenu_Leaf_0072(void *);
void UiMenu_Leaf_0073(void *, s32);

/* src/game/boot/scheduler_and_tasks.c */
void Sched_Math_0001(void *, s32, void *);
void Sched_Step_0002(s32);
s32 Sched_Step_0003(void *, void *);
void Sched_Step_0004(void *);
s32 Sched_Step_0005(u32, s32, s32);
CvlDmaCallback Sched_Leaf_0006(void);
void Sched_Step_0007(void);
void Sched_Step_0008(void);

/* src/game/audio/sound_driver_core.c */
void Audio_Step_0001(void *);
s32 Audio_Step_0002(s32);
void Audio_Math_0003(void);
void Audio_Step_0004(s32);
void Audio_Step_0005(s32);
void Audio_Step_0006(s32, s32);
void Audio_Step_0007(s32, s32);
void Audio_EnqueueSoundCommand(s32, s32, s32);
void Audio_Leaf_0008(s32, s32, s16);
s16 Audio_Leaf_0009(s32, s32);
void Audio_Step_0010(s32);
void Audio_Leaf_0011(s32, s32);
void Audio_Leaf_0012(void);
s32 Audio_Leaf_0013(void);
s16 Audio_Leaf_0014(s32);
void Audio_Step_0015(void);
void Audio_Step_0016(void);
s32 Audio_Step_0017(void);
void Audio_Step_0018(u32);
void Audio_Leaf_0019(s32, s32);
void Audio_Step_0020(s32);
void Audio_Step_0021(void);
s32 Audio_Leaf_0022(s32);
void Audio_Step_0023(void);
s32 Audio_Leaf_0024(u8, void *);
void Audio_Step_0025(void);

/* src/game/audio/sound_driver_alpha.c */
void Audio_Step_0026(u16, void *);
void Audio_Step_0027(s32);
void Audio_Step_0028(void);
void Audio_Step_0029(void);
void Audio_Step_0030(s32);
void Audio_Step_0031(void);
void Audio_Step_0032(void);
void Audio_Step_0033(void);
void Audio_Step_0034(void);
void Audio_Step_0035(u8);
void Audio_Leaf_0036(void);
void Audio_Leaf_0037(void);
void Audio_Leaf_0038(void);
void Audio_Leaf_0039(void);
void Audio_Leaf_0040(void);
void Audio_Leaf_0041(void);
void Audio_Step_0042(u16);
void Audio_Step_0043(void);
void Audio_Step_0044(s32);
void Audio_Step_0045(void);
void Audio_Step_0046(void);
void Audio_Step_0047(void);
void Audio_Step_0048(void);
void Audio_Math_0049(void);
void Audio_Step_0050(void);
u16 Audio_Leaf_0051(s32, u8, s8);

/* src/game/audio/sound_driver_beta.c */
void Audio_Step_0052(void);
void Audio_Step_0053(void);
void Audio_Step_0054(void);
void Audio_Step_0055(void);
void Audio_Step_0056(void);
void Audio_Step_0057(void);
void Audio_Leaf_0058(void);
void Audio_Leaf_0059(void);
void Audio_Leaf_0060(void);
void Audio_Step_0061(void);
void Audio_Step_0062(void *);
void Audio_Step_0063(void);
void Audio_Step_0064(void);
void Audio_Step_0065(void);
void Audio_Leaf_0066(void);
void Audio_Leaf_0067(void);
void Audio_Leaf_0068(void);
void Audio_Leaf_0069(void);
void Audio_Leaf_0070(void);
void Audio_Leaf_0071(void);
void Audio_Step_0072(void);
void Audio_Step_0073(void);
void Audio_Leaf_0074(void);
void Audio_Step_0075(void);
void Audio_Leaf_0076(void);
void Audio_Leaf_0077(void);

/* src/game/audio/sound_driver_gamma.c */
void Audio_Leaf_0078(void);
void Audio_Leaf_0079(void);
void Audio_Step_0080(void);
void Audio_Leaf_0081(void);
void Audio_Leaf_0082(void);
void Audio_Leaf_0083(void);
void Audio_Leaf_0084(void);
void Audio_Leaf_0085(void);
void Audio_Leaf_0086(void);
void Audio_Step_0087(void);
void Audio_Step_0088(void);
void Audio_Step_0089(void);
void Audio_Leaf_0090(void);
void Audio_Step_0091(void);
void Audio_Leaf_0092(void);
void Audio_Leaf_0093(void);
void Audio_Leaf_0094(void);
void Audio_Leaf_0095(void);
void Audio_Leaf_0096(void);
void Audio_Leaf_0097(void);
void Audio_Leaf_0098(void);
void Audio_Leaf_0099(void);
void Audio_Leaf_0100(void);
void Audio_Leaf_0101(void);
void Audio_Step_0102(void);
void Audio_Leaf_0103(void);

/* src/game/audio/sound_driver_delta.c */
void Audio_Leaf_0104(void);
void Audio_Step_0105(void);
void Audio_Step_0106(void);
void Audio_Leaf_0107(void);
void Audio_Leaf_0108(void);
void Audio_Step_0109(void);
void Audio_Step_0110(void);
void Audio_Step_0111(void);
void Audio_Step_0112(void);
void Audio_Step_0113(void);
void Audio_Leaf_0114(u8, u8, u8, s16);
void Audio_Step_0115(s32);
void Audio_Step_0116(void);
void Audio_Leaf_0117(void);
void Audio_Leaf_0118(void);
void Audio_Leaf_0119(void);

/* src/game/world/stage_generator_core.c */
void WorldGen_Leaf_0001(void *);
void * WorldGen_Leaf_0002(void *);
void * WorldGen_Math_0003(void *);
void * WorldGen_Leaf_0004(void *);
s32 WorldGen_Step_0005(void *);
s32 WorldGen_Step_0006(void *);
void WorldGen_Step_0007(void *);
s32 WorldGen_Step_0008(void *);
void WorldGen_Step_0009(void *);
s32 WorldGen_Leaf_0010(void *);
s32 WorldGen_Leaf_0011(void *);
s32 WorldGen_Step_0012(void *);
s32 WorldGen_Leaf_0013(void *);
void * WorldGen_Leaf_0014(void *);
void * WorldGen_Step_0015(void *);
void * WorldGen_Leaf_0016(void *);
s32 WorldGen_Step_0017(void *);
void * WorldGen_Leaf_0018(void *);
s32 WorldGen_Step_0019(void *);
void WorldGen_Step_0020(void *);
s32 WorldGen_Step_0021(void *);
void WorldGen_Step_0022(void *);
s32 WorldGen_Leaf_0023(void *);
u16 WorldGen_Step_0024(void);
void * WorldGen_Step_0025(void);
s32 WorldGen_Leaf_0026(void *);

/* src/game/world/stage_generator_alpha.c */
s32 WorldGen_Leaf_0027(void *);
s32 WorldGen_Leaf_0028(void *);
s32 WorldGen_Step_0029(void *);
void * WorldGen_Step_0030(s32);
void WorldGen_Leaf_0031(f32);
f32 WorldGen_Leaf_0032(void);
void * WorldGen_Step_0033(void *, s16, void *, void *);
s32 WorldGen_Step_0034(void *, void *);
s32 WorldGen_Leaf_0035(void *, void *);
void * WorldGen_Leaf_0036(void *, void *);
s32 WorldGen_Leaf_0037(void *, void *, s32);
s32 WorldGen_Leaf_0038(void *);
s32 WorldGen_Leaf_0039(void *);
s32 WorldGen_Leaf_0040(void *);
s32 WorldGen_Step_0041(void *);
s32 WorldGen_Step_0042(void *);
void WorldGen_Leaf_0043(s32);
void WorldGen_Leaf_0044(s32);
void * WorldGen_Leaf_0045(void *);
s32 WorldGen_Step_0046(void *);
s32 WorldGen_Math_0047(void *);
void WorldGen_Leaf_0048(void *);
void WorldGen_Leaf_0049(s32);
void * WorldGen_Leaf_0050(void *);
s32 WorldGen_Step_0051(void *);
void WorldGen_Math_0052(void *);

/* src/game/world/stage_generator_beta.c */
void * WorldGen_Leaf_0053(void *);
s32 WorldGen_Step_0054(void *);
void * WorldGen_Step_0055(void *);
s32 WorldGen_Math_0056(void *);
s32 WorldGen_Step_0057(void *);
void * WorldGen_Leaf_0058(void *);
void WorldGen_Leaf_0059(void *);
void WorldGen_Math_0060(void *);
void * WorldGen_Step_0061(void *);
void WorldGen_Step_0062(void *);
void WorldGen_Math_0063(void *);
void WorldGen_Leaf_0064(void *);
void WorldGen_Leaf_0065(s32);
void WorldGen_Step_0066(void *);
void WorldGen_Step_0067(void *);
s32 WorldGen_Math_0068(void *, void *);
s32 WorldGen_Leaf_0069(s32);
s32 WorldGen_Leaf_0070(s32);
void WorldGen_Leaf_0071(void);
void WorldGen_Math_0072(void *, u16, u16, u16, u16, s16, s16, s16);
void WorldGen_Math_0073(void *, u16, u16, u16, u16, s16, s16, s16);
void WorldGen_Leaf_0074(void);
void WorldGen_Step_0075(void *);
s32 WorldGen_Math_0076(void *, f32, f32, f32);
s32 WorldGen_Math_0077(f32, f32, f32, void *);
f32 WorldGen_Math_0078(f32, f32, f32);

/* src/game/world/stage_generator_gamma.c */
s32 WorldGen_Leaf_0079(f32, f32, f32, f32);
void WorldGen_Leaf_0080(void);
void * WorldGen_Leaf_0081(void *, s32);
void WorldGen_Leaf_0082(void *);
s32 WorldGen_Leaf_0083(void *);
s32 WorldGen_Leaf_0084(s32);
f32 WorldGen_Leaf_0085(void);
s32 WorldGen_Leaf_0086(void *);
s32 WorldGen_Leaf_0087(void *, s32);
s32 WorldGen_Math_0088(void *);
void WorldGen_Leaf_0089(void *, f32, s32, s32, s32);
void WorldGen_Leaf_0090(s32);
s32 WorldGen_Leaf_0091(void *, void *, f32);
void * WorldGen_Leaf_0092(void *);
void * WorldGen_Leaf_0093(void *);
void * WorldGen_Math_0094(void *);
void WorldGen_Step_0095(s32);
void * WorldGen_Step_0096(void *);
void * WorldGen_Leaf_0097(void *);
void * WorldGen_Step_0098(void *);
void WorldGen_Leaf_0099(void *);
void WorldGen_Leaf_0100(s32);
s32 WorldGen_Math_0101(void);
void * WorldGen_Step_0102(void *);
void * WorldGen_Step_0103(void *, s32);
void * WorldGen_Step_0104(void *, s32, s32);

/* src/game/world/stage_generator_delta.c */
void * WorldGen_Leaf_0105(s16);
s32 WorldGen_Leaf_0106(void *, s32, s32);
void * WorldGen_Leaf_0107(u16);
s32 WorldGen_Step_0108(void *, s32);
void WorldGen_Step_0109(void *, s32);
void WorldGen_Leaf_0110(s32, s32);
void WorldGen_Leaf_0111(s32);
void WorldGen_Leaf_0112(void);
void WorldGen_Leaf_0113(s32, s32, s32);
void WorldGen_Leaf_0114(void);
void WorldGen_Leaf_0115(void);
void WorldGen_Leaf_0116(void);
void WorldGen_Leaf_0117(void);
void WorldGen_Leaf_0118(void);
void WorldGen_Leaf_0119(void);
void WorldGen_Leaf_0120(s32);
s16 WorldGen_Leaf_0121(s32);
void WorldGen_Step_0122(void);
s32 WorldGen_Step_0123(void *);
void * WorldGen_Leaf_0124(void);
s32 WorldGen_Leaf_0125(void *);
void * WorldGen_Leaf_0126(s32);

/* src/game/world/stage_generator_epsilon.c */
s32 WorldGen_Math_0127(void *);
void * WorldGen_Step_0128(void *, void *, s32);
void WorldGen_Step_0129(void *);
void WorldGen_Leaf_0130(void *, void *);
s32 WorldGen_Leaf_0131(s32);
s32 WorldGen_Leaf_0132(s32);

/* src/game/world/stage_generator_zeta.c */
s32 WorldGen_Leaf_0133(s32);
s32 WorldGen_Leaf_0134(s32);
s32 WorldGen_Leaf_0135(s32);
void WorldGen_Math_0136(void *);
void * WorldGen_Step_0137(s32, s32);
void WorldGen_Step_0138(void *, void *);
void * WorldGen_Leaf_0139(void *, s32);
void WorldGen_Step_0140(void *);
s32 WorldGen_Leaf_0141(s32);
s32 WorldGen_Leaf_0142(s32, s32);
f32 WorldGen_Leaf_0143(f32, f32);
void WorldGen_Leaf_0144(void *);
s32 WorldGen_Step_0145(void);
s32 WorldGen_Leaf_0146(void);
s32 WorldGen_Math_0147(void *, void *);
f32 WorldGen_Math_0148(void *, void *);
s32 WorldGen_Math_0149(void *, s32, s32, s32);
s32 WorldGen_Math_0150(void *, s32, s32, s32);
u16 WorldGen_Math_0151(void *, void *, s32, s32);
f32 WorldGen_Leaf_0152(u16, s16);
s32 WorldGen_Step_0153(void);
s32 WorldGen_Math_0154(void *, void *);
void WorldGen_Math_0155(void);
s32 WorldGen_Leaf_0156(void *, void *);
s32 WorldGen_Leaf_0157(void *, void *, void *);
s32 WorldGen_Math_0158(void *, void *, void *);

/* src/game/world/stage_generator_eta.c */
void WorldGen_Leaf_0159(void *, void *);
void WorldGen_Leaf_0160(void *, void *);
s32 WorldGen_Math_0161(void *, void *, void *);
s32 WorldGen_Math_0162(void *, void *, void *);
void * WorldGen_Leaf_0163(void *);
void WorldGen_Math_0164(void *);
s32 WorldGen_Step_0165(void *);
void WorldGen_Math_0166(void *);
void WorldGen_Math_0167(void *);
void WorldGen_Step_0168(void *);
void WorldGen_Leaf_0169(s32);
void WorldGen_Leaf_0170(s32);
void WorldGen_Step_0171(void *);
void WorldGen_Step_0172(void *);
s32 WorldGen_Leaf_0173(void *, f32);
void WorldGen_Leaf_0174(f32);
s32 WorldGen_Leaf_0175(void);
void WorldGen_Leaf_0176(void *, void *, f32, void *);
void WorldGen_Step_0177(void *);
void WorldGen_Step_0178(void *);
void WorldGen_Step_0179(void *, u32);
u32 WorldGen_Leaf_0180(u32, u32);
s32 WorldGen_Leaf_0181(u32, f32);
s32 WorldGen_Math_0182(u16, u16);
s32 WorldGen_Step_0183(void);
s32 WorldGen_Leaf_0184(void);

/* src/game/world/stage_generator_theta.c */
void WorldGen_Leaf_0185(u16, u32);
void WorldGen_Leaf_0186(void *);
void WorldGen_Leaf_0187(s32);
void WorldGen_Leaf_0188(s32);
void WorldGen_Leaf_0189(s32, s16, s16);
void WorldGen_Leaf_0190(s32, s16, s16);
void * WorldGen_Leaf_0191(void *);
void WorldGen_Math_0192(void *);
void * WorldGen_Leaf_0193(void *);
void WorldGen_Math_0194(void *);
void WorldGen_Math_0195(void *);
void WorldGen_Math_0196(void *);
void WorldGen_Math_0197(void *);
void WorldGen_Math_0198(void *);
s32 WorldGen_Step_0199(void *);
void WorldGen_Leaf_0200(void);
s32 WorldGen_Leaf_0201(void);
s32 WorldGen_Leaf_0202(void);
f64 WorldGen_Math_0203(void);
void * WorldGen_Leaf_0204(void *);
void WorldGen_Math_0205(void *);
s32 WorldGen_Math_0206(void *);
void WorldGen_Step_0207(void *);
void WorldGen_Math_0208(void *, void *, void *);
s32 WorldGen_Step_0209(void *, void *);
s32 WorldGen_Leaf_0210(void *, s32, f32);

/* src/game/world/stage_generator_iota.c */
s32 WorldGen_Leaf_0211(void *, f32);
s32 WorldGen_Leaf_0212(void *);

/* src/game/world/doors_and_gates_core.c */
s32 WorldDoor_Leaf_0001(void *, void *);
s32 WorldDoor_Math_0002(void *);
void * WorldDoor_Leaf_0003(s32);
void WorldDoor_Leaf_0004(s32);
void WorldDoor_Leaf_0005(void *);
void WorldDoor_Leaf_0006(void *);
void WorldDoor_Leaf_0007(void *);
void WorldDoor_Leaf_0008(void *);
void * WorldDoor_Leaf_0009(void *);
void WorldDoor_Leaf_0010(void *);
void * WorldDoor_Math_0011(void *);
void WorldDoor_Step_0012(void *);
s32 WorldDoor_Step_0013(void *);
s32 WorldDoor_Leaf_0014(void *);
void WorldDoor_Step_0015(void *);
s32 WorldDoor_Step_0016(void *);
void * WorldDoor_Leaf_0017(void *);
void * WorldDoor_Leaf_0018(void *);
void * WorldDoor_Leaf_0019(void *);
void * WorldDoor_Leaf_0020(void *);
void * WorldDoor_Leaf_0021(void *);
void * WorldDoor_Leaf_0022(void *);
void * WorldDoor_Leaf_0023(void *);
void WorldDoor_Step_0024(void *);
void WorldDoor_Leaf_0025(void);
void WorldDoor_Leaf_0026(void *);

/* src/game/world/doors_and_gates_alpha.c */
s32 WorldDoor_Leaf_0027(void *);
void WorldDoor_Leaf_0028(void);
void WorldDoor_Leaf_0029(void *);
s32 WorldDoor_Leaf_0030(void *);
void WorldDoor_Leaf_0031(void *);
s32 WorldDoor_Step_0032(void *);
void * WorldDoor_Leaf_0033(void *);
void * WorldDoor_Leaf_0034(void *);
void * WorldDoor_Leaf_0035(void *);
void * WorldDoor_Leaf_0036(void *);
void * WorldDoor_Leaf_0037(void *);
void WorldDoor_Leaf_0038(void);
void WorldDoor_Leaf_0039(void *);
s32 WorldDoor_Leaf_0040(void *);
void WorldDoor_Leaf_0041(void);
void WorldDoor_Leaf_0042(void *);
s32 WorldDoor_Leaf_0043(void *);
void WorldDoor_Leaf_0044(void *);
s32 WorldDoor_Step_0045(void *);
void * WorldDoor_Leaf_0046(void *);
void * WorldDoor_Leaf_0047(void *);
void * WorldDoor_Leaf_0048(void *);
void * WorldDoor_Leaf_0049(void *);
void * WorldDoor_Leaf_0050(void *);
s32 WorldDoor_Leaf_0051(void *);
void WorldDoor_Leaf_0052(void);

/* src/game/world/doors_and_gates_beta.c */
void WorldDoor_Leaf_0053(void *);
s32 WorldDoor_Leaf_0054(void *);
void WorldDoor_Leaf_0055(void);
void WorldDoor_Leaf_0056(void *);
s32 WorldDoor_Leaf_0057(void *);
void WorldDoor_Leaf_0058(void *);
void * WorldDoor_Step_0059(void *);
s32 WorldDoor_Step_0060(void *);
void * WorldDoor_Step_0061(void *);
void * WorldDoor_Step_0062(void *);
void * WorldDoor_Step_0063(void *);
void * WorldDoor_Step_0064(void *);
void * WorldDoor_Step_0065(void *);
void WorldDoor_Math_0066(void *);
void WorldDoor_Leaf_0067(void);
void WorldDoor_Leaf_0068(void *);
s32 WorldDoor_Leaf_0069(void *);
void WorldDoor_Leaf_0070(void);
void WorldDoor_Leaf_0071(void *);
s32 WorldDoor_Leaf_0072(void *);
void WorldDoor_Leaf_0073(void *);
void * WorldDoor_Leaf_0074(void *);
void * WorldDoor_Leaf_0075(void *);
s32 WorldDoor_Leaf_0076(void *);
s32 WorldDoor_Leaf_0077(void *);
void * WorldDoor_Leaf_0078(void *);

/* src/game/world/doors_and_gates_gamma.c */
s32 WorldDoor_Step_0079(void *);
void WorldDoor_Step_0080(s32);
s32 WorldDoor_Step_0081(s32);
s32 WorldDoor_Leaf_0082(void *);
s32 WorldDoor_Step_0083(void *, void *);
s32 WorldDoor_Step_0084(void *, void *);
s32 WorldDoor_Step_0085(void *);
s32 WorldDoor_Step_0086(void *);
s32 WorldDoor_Step_0087(void *);
s32 WorldDoor_Step_0088(void *);
s32 WorldDoor_Step_0089(void *);
void * WorldDoor_Leaf_0090(void *);
s32 WorldDoor_Step_0091(void *);
s32 WorldDoor_Step_0092(void *);
s32 WorldDoor_Step_0093(void *);
void WorldDoor_Leaf_0094(void *);
u8 WorldDoor_Leaf_0095(void *);
u8 WorldDoor_Leaf_0096(void *);
s32 WorldDoor_Leaf_0097(void *);
u8 WorldDoor_Step_0098(void *);
s32 WorldDoor_Step_0099(void *);
u8 WorldDoor_Leaf_0100(void *);
u8 WorldDoor_Leaf_0101(void *);
u8 WorldDoor_Leaf_0102(void *);
u8 WorldDoor_Leaf_0103(void *);
u8 WorldDoor_Leaf_0104(void *);

/* src/game/world/doors_and_gates_delta.c */
u8 WorldDoor_Leaf_0105(void *);
u8 WorldDoor_Step_0106(void *);
u8 WorldDoor_Leaf_0107(void *);
u8 WorldDoor_Leaf_0108(void *);
void * WorldDoor_Leaf_0109(void *);
void * WorldDoor_Leaf_0110(void *);
void * WorldDoor_Math_0111(void *);
void WorldDoor_Step_0112(void *);
s32 WorldDoor_Step_0113(void *);
void WorldDoor_Step_0114(void *);
void WorldDoor_Step_0115(void *);
void WorldDoor_Step_0116(void *);
void WorldDoor_Leaf_0117(void *);
void WorldDoor_Step_0118(void *);
void * WorldDoor_Leaf_0119(void *);
void * WorldDoor_Leaf_0120(void *);
void * WorldDoor_Leaf_0121(void *);
void * WorldDoor_Leaf_0122(void *);
s32 WorldDoor_Leaf_0123(void *);
void WorldDoor_Leaf_0124(void *);
void WorldDoor_Leaf_0125(void *);
void WorldDoor_Leaf_0126(void *);
void WorldDoor_Leaf_0127(void *);
void WorldDoor_Step_0128(void *);
void * WorldDoor_Leaf_0129(void *);
void * WorldDoor_Leaf_0130(void *);

/* src/game/world/doors_and_gates_epsilon.c */
void * WorldDoor_Leaf_0131(void *);
void * WorldDoor_Leaf_0132(void *);
void WorldDoor_Leaf_0133(void *);
void WorldDoor_Leaf_0134(void *);
void WorldDoor_Leaf_0135(void *);
void WorldDoor_Leaf_0136(void *);
void WorldDoor_Step_0137(void *);
void * WorldDoor_Leaf_0138(void *);
void * WorldDoor_Leaf_0139(void *);
void * WorldDoor_Leaf_0140(void *);
void * WorldDoor_Leaf_0141(void *);
s32 WorldDoor_Leaf_0142(void *);
void WorldDoor_Leaf_0143(void *);
void WorldDoor_Leaf_0144(void *);
void WorldDoor_Leaf_0145(void *);
void WorldDoor_Leaf_0146(void *);
void WorldDoor_Step_0147(void *);
void * WorldDoor_Leaf_0148(void *);
void * WorldDoor_Leaf_0149(void *);
s32 WorldDoor_Leaf_0150(void *);
void * WorldDoor_Step_0151(void *);
void WorldDoor_Step_0152(void *);
void * WorldDoor_Leaf_0153(void *);
void * WorldDoor_Leaf_0154(void *);
void * WorldDoor_Leaf_0155(void *);
void * WorldDoor_Leaf_0156(void *);

/* src/game/world/doors_and_gates_zeta.c */
void WorldDoor_Leaf_0157(void *);
void WorldDoor_Leaf_0158(void *);
void WorldDoor_Leaf_0159(void *);
void WorldDoor_Leaf_0160(void *);
s32 WorldDoor_Step_0161(void *, void *);
s32 WorldDoor_Step_0162(void *, void *);
s32 WorldDoor_Step_0163(void *);
s32 WorldDoor_Step_0164(void *);
s32 WorldDoor_Step_0165(void *);
s32 WorldDoor_Step_0166(void *);
void WorldDoor_Step_0167(void *);
void WorldDoor_Leaf_0168(void *);
u8 WorldDoor_Leaf_0169(void *);
u8 WorldDoor_Leaf_0170(void *);
s32 WorldDoor_Leaf_0171(void *);
s32 WorldDoor_Leaf_0172(void *);
s32 WorldDoor_Leaf_0173(void *);
s32 WorldDoor_Leaf_0174(void *);
void * WorldDoor_Leaf_0175(void *);
void * WorldDoor_Step_0176(void *);
void * WorldDoor_Step_0177(void *);
void * WorldDoor_Leaf_0178(void *);
void * WorldDoor_Leaf_0179(void *);
void * WorldDoor_Step_0180(void *);
void * WorldDoor_Leaf_0181(void *);
void * WorldDoor_Leaf_0182(void *);

/* src/game/world/doors_and_gates_eta.c */
void * WorldDoor_Leaf_0183(void *);
void WorldDoor_Leaf_0184(void *);
void WorldDoor_Leaf_0185(void *);
void WorldDoor_Leaf_0186(void);
void * WorldDoor_Leaf_0187(void *);
void * WorldDoor_Leaf_0188(void *);
void WorldDoor_Leaf_0189(void);
void * WorldDoor_Math_0190(void *);
void * WorldDoor_Leaf_0191(void *);
void * WorldDoor_Math_0192(void *);
void WorldDoor_Step_0193(void *, s32);
void WorldDoor_Leaf_0194(void *);
void WorldDoor_Math_0195(void *);
void WorldDoor_Step_0196(void *, s32);
void WorldDoor_Leaf_0197(void *);
void WorldDoor_Leaf_0198(void);
void WorldDoor_Math_0199(void *, s32);
void WorldDoor_Math_0200(void *);
void WorldDoor_Leaf_0201(void *);
void WorldDoor_Math_0202(void *);
void WorldDoor_Leaf_0203(void *);
void WorldDoor_Leaf_0204(void *);
void WorldDoor_Step_0205(void *);
s32 WorldDoor_Leaf_0206(void *);
s32 WorldDoor_Leaf_0207(void *);
s32 WorldDoor_Leaf_0208(void *);

/* src/game/world/doors_and_gates_theta.c */
s32 WorldDoor_Leaf_0209(void *);
s32 WorldDoor_Leaf_0210(void *, s32);
void WorldDoor_Leaf_0211(void *);
void WorldDoor_Leaf_0212(void *);
void * WorldDoor_Math_0213(void *);
void WorldDoor_Leaf_0214(void *);
s32 WorldDoor_Leaf_0215(void *);
void WorldDoor_Leaf_0216(void *);
void * WorldDoor_Leaf_0217(void *);
void * WorldDoor_Math_0218(void *);
void * WorldDoor_Math_0219(void *);
void * WorldDoor_Leaf_0220(void *);
void WorldDoor_Leaf_0221(s32);
void * WorldDoor_Leaf_0222(void *);
void WorldDoor_Math_0223(void *);
void WorldDoor_Math_0224(void *);
void * WorldDoor_Leaf_0225(void *);
void WorldDoor_Math_0226(void *);
void WorldDoor_Math_0227(void *);
void WorldDoor_Math_0228(void *);
void WorldDoor_Leaf_0229(void *);
void WorldDoor_Math_0230(void *);
f32 WorldDoor_Leaf_0231(void *, f32);
s32 WorldDoor_Math_0232(void *);
s32 WorldDoor_Step_0233(void *, void *);

/* src/game/world/doors_and_gates_iota.c */
u8 WorldDoor_Math_0234(void *);
s32 WorldDoor_Leaf_0235(f32, f32, f32);
s32 WorldDoor_Leaf_0236(void *);
void * WorldDoor_Leaf_0237(void *);
void * WorldDoor_Step_0238(void *);
void WorldDoor_Math_0239(void *);
void WorldDoor_Step_0240(void *);
void * WorldDoor_Leaf_0241(void *);
void WorldDoor_Leaf_0242(void *);
void * WorldDoor_Math_0243(void *);
void * WorldDoor_Leaf_0244(void *);
void * WorldDoor_Step_0245(void *);
void WorldDoor_Math_0246(void *);
void WorldDoor_Math_0247(void *);
void WorldDoor_Leaf_0248(void *);
s32 WorldDoor_Leaf_0249(void *);
void WorldDoor_Step_0250(void *);

/* src/game/world/doors_and_gates_kappa.c */
s32 WorldDoor_Leaf_0251(void *, f32);
s32 WorldDoor_Step_0252(void *, void *);
s32 WorldDoor_Leaf_0253(void *);
s32 WorldDoor_Leaf_0254(void *);
s32 WorldDoor_Math_0255(void *);
s32 WorldDoor_Leaf_0256(void *);
void WorldDoor_Leaf_0257(void *);
void WorldDoor_Leaf_0258(void *);
void WorldDoor_Leaf_0259(void *);
void WorldDoor_Leaf_0260(void *);
void * WorldDoor_Leaf_0261(void *);
void * WorldDoor_Math_0262(void *);
void * WorldDoor_Math_0263(void *);
void WorldDoor_Math_0264(void *);
s32 WorldDoor_Step_0265(void *);
s32 WorldDoor_Leaf_0266(void *);
s32 WorldDoor_Leaf_0267(void *);
s32 WorldDoor_Leaf_0268(void *);
void WorldDoor_Math_0269(void *);
void WorldDoor_Math_0270(void *);
void WorldDoor_Leaf_0271(void *);
s32 WorldDoor_Math_0272(void *);
s32 WorldDoor_Leaf_0273(void *);
void WorldDoor_Leaf_0274(void *);
void WorldDoor_Leaf_0275(void *);

/* src/game/world/doors_and_gates_lambda.c */
void * WorldDoor_Leaf_0276(void *);
void * WorldDoor_Math_0277(void *);
void * WorldDoor_Leaf_0278(void *);
s32 WorldDoor_Leaf_0279(void *);
void WorldDoor_Leaf_0280(void *);
void * WorldDoor_Leaf_0281(void *);
s32 WorldDoor_Leaf_0282(void *);
s32 WorldDoor_Leaf_0283(void *);
void * WorldDoor_Leaf_0284(void *);
void * WorldDoor_Math_0285(void *);
void * WorldDoor_Math_0286(void *);
s32 WorldDoor_Leaf_0287(void *);
s32 WorldDoor_Leaf_0288(void *, f32);
void WorldDoor_Leaf_0289(void *);

/* src/game/world/stage_mechanisms_core.c */
s32 WorldMech_Leaf_0001(void *);
void WorldMech_Leaf_0002(void *);
void WorldMech_Leaf_0003(void *);
void * WorldMech_Leaf_0004(void *);
s32 WorldMech_Leaf_0005(void *);
s32 WorldMech_Step_0006(void *);
s32 WorldMech_Step_0007(void *, void *);
s32 WorldMech_Leaf_0008(void *);
void * WorldMech_Leaf_0009(void *);
void * WorldMech_Math_0010(void *);
void * WorldMech_Math_0011(void *);
void * WorldMech_Leaf_0012(void *);
void * WorldMech_Leaf_0013(void *);
void * WorldMech_Math_0014(void *);
void WorldMech_Math_0015(void *);
void WorldMech_Leaf_0016(void *);
void * WorldMech_Leaf_0017(void *);
s32 WorldMech_Step_0018(void *, void *);
s32 WorldMech_Step_0019(void *);
void * WorldMech_Leaf_0020(void *);
void * WorldMech_Step_0021(void *);
void * WorldMech_Leaf_0022(void *);
s32 WorldMech_Leaf_0023(void *);
s32 WorldMech_Leaf_0024(void *);
s32 WorldMech_Leaf_0025(void *);
s32 WorldMech_Leaf_0026(void *);

/* src/game/world/stage_mechanisms_alpha.c */
void WorldMech_Leaf_0027(void *);
s32 WorldMech_Leaf_0028(void *);
void WorldMech_Leaf_0029(void *);
void * WorldMech_Leaf_0030(void *);
void * WorldMech_Leaf_0031(void *);
void * WorldMech_Math_0032(void *);
void WorldMech_Leaf_0033(void *);
void WorldMech_Leaf_0034(void *);
s32 WorldMech_Leaf_0035(void *);
s32 WorldMech_Leaf_0036(void *);
void WorldMech_Leaf_0037(void *);
void WorldMech_Math_0038(void *);
s16 WorldMech_Leaf_0039(void);
void * WorldMech_Leaf_0040(f32, f32, f32, f32, s16);
void * WorldMech_Leaf_0041(void *);
void * WorldMech_Leaf_0042(void *);
void * WorldMech_Step_0043(void *);
void * WorldMech_Step_0044(void *);
s32 WorldMech_Step_0045(void *);
void WorldMech_Leaf_0046(void *);
void WorldMech_Math_0047(void *);
s32 WorldMech_Step_0048(void *, void *);
s32 WorldMech_Step_0049(void *);
void * WorldMech_Leaf_0050(void *);
void * WorldMech_Step_0051(void *);
void * WorldMech_Step_0052(void *);

/* src/game/world/stage_mechanisms_beta.c */
void WorldMech_Leaf_0053(void *);
s32 WorldMech_Math_0054(void *);
void WorldMech_Leaf_0055(void *);
void WorldMech_Leaf_0056(void *);
s32 WorldMech_Step_0057(void *, void *);
s32 WorldMech_Step_0058(void *);
void * WorldMech_Leaf_0059(void *);
void WorldMech_Leaf_0060(void *);
void WorldMech_Step_0061(void *);
void WorldMech_Leaf_0062(void *);
void WorldMech_Step_0063(void *);
s32 WorldMech_Step_0064(void *);
void * WorldMech_Leaf_0065(void *);
void WorldMech_Math_0066(void *);
void * WorldMech_Leaf_0067(void *);
void WorldMech_Leaf_0068(void *);
void WorldMech_Math_0069(void *);
void WorldMech_Leaf_0070(s32);
s32 WorldMech_Step_0071(void *);
s32 WorldMech_Leaf_0072(void *, void *);
void * WorldMech_Leaf_0073(void *);
void * WorldMech_Leaf_0074(void *);
void * WorldMech_Step_0075(void *);
void * WorldMech_Step_0076(void *);
void WorldMech_Leaf_0077(void *);

/* src/game/world/stage_mechanisms_gamma.c */
void WorldMech_Math_0078(void *);
void WorldMech_Leaf_0079(void *);
void * WorldMech_Step_0080(void *);
void WorldMech_Math_0081(void *);
void WorldMech_Math_0082(void *);
void WorldMech_Leaf_0083(void *);
void * WorldMech_Leaf_0084(void *);
void WorldMech_Leaf_0085(void *);
void WorldMech_Step_0086(void *);
void * WorldMech_Step_0087(void *);
s32 WorldMech_Math_0088(void *);
void WorldMech_Math_0089(void *);
void WorldMech_Leaf_0090(void *);
void * WorldMech_Step_0091(void *);
s32 WorldMech_Math_0092(void *);

/* src/game/world/stage_mechanisms_delta.c */
void WorldMech_Math_0093(void *);
void WorldMech_Leaf_0094(void *);
void WorldMech_Leaf_0095(s32);
void WorldMech_Step_0096(void *);
void WorldMech_Step_0097(void *);
s32 WorldMech_Math_0098(void *);
s32 WorldMech_Leaf_0099(void *, void *, f32);
void WorldMech_Leaf_0100(void *, f32, f32, s32, s32);
void WorldMech_Leaf_0101(void *);
void WorldMech_Leaf_0102(void);
s32 WorldMech_Math_0103(void *, void *, u16, u16, s32);
void WorldMech_Leaf_0104(void *);
void WorldMech_Leaf_0105(void *);
s32 WorldMech_Step_0106(void *);
void WorldMech_Leaf_0107(void *);
void WorldMech_Leaf_0108(void *);
void WorldMech_Step_0109(void *);
s32 WorldMech_Leaf_0110(void *);
s32 WorldMech_Leaf_0111(void *);
void WorldMech_Leaf_0112(void *);
void WorldMech_Leaf_0113(void *);
void WorldMech_Leaf_0114(void *);
void WorldMech_Leaf_0115(void *);
void WorldMech_Leaf_0116(void *);
void WorldMech_Leaf_0117(void *);
s32 WorldMech_Leaf_0118(void *);

/* src/game/world/stage_mechanisms_epsilon.c */
void * WorldMech_Leaf_0119(void *);
void * WorldMech_Math_0120(void *);
void WorldMech_Math_0121(void *);
void * WorldMech_Leaf_0122(void *);
void * WorldMech_Step_0123(void *);
void * WorldMech_Step_0124(void *);
void * WorldMech_Math_0125(void *);
void WorldMech_Step_0126(void *);
void WorldMech_Step_0127(void *);
void * WorldMech_Leaf_0128(void *);
void * WorldMech_Step_0129(void *);
void * WorldMech_Leaf_0130(void *);
s32 WorldMech_Leaf_0131(void *);
s32 WorldMech_Leaf_0132(void *);
s32 WorldMech_Leaf_0133(void *);
s32 WorldMech_Leaf_0134(void *);
s32 WorldMech_Step_0135(void *);
void * WorldMech_Leaf_0136(void *);
void * WorldMech_Math_0137(void *);
void * WorldMech_Math_0138(void *);
void WorldMech_Leaf_0139(void *);
void * WorldMech_Leaf_0140(void *);
void * WorldMech_Leaf_0141(void *);
void * WorldMech_Math_0142(void *);
void * WorldMech_Step_0143(void *);
f32 WorldMech_Math_0144(void *);

/* src/game/world/stage_mechanisms_zeta.c */
void WorldMech_Leaf_0145(void *);
f32 WorldMech_Math_0146(f32);
f32 WorldMech_Leaf_0147(void);
s32 WorldMech_Math_0148(void *);
f32 WorldMech_Leaf_0149(void *);
void * WorldMech_Leaf_0150(void *);
void * WorldMech_Math_0151(void *);
void * WorldMech_Leaf_0152(void *);
void * WorldMech_Leaf_0153(void *);
void WorldMech_Leaf_0154(void *);
void WorldMech_Step_0155(void *);
void WorldMech_Leaf_0156(s32);
void WorldMech_Step_0157(void *);
void WorldMech_Math_0158(void *);
void WorldMech_Leaf_0159(void *);
void WorldMech_Leaf_0160(void *);
void * WorldMech_Leaf_0161(void *);
s32 WorldMech_Leaf_0162(void *);
s32 WorldMech_Leaf_0163(void *);
s32 WorldMech_Leaf_0164(u8);
s32 WorldMech_Step_0165(void);
s32 WorldMech_Step_0166(void *);
s32 WorldMech_Step_0167(void *);
s32 WorldMech_Math_0168(void *, s32);

/* src/game/world/stage_mechanisms_eta.c */
void * WorldMech_Math_0169(void *, void *, void *);
void WorldMech_Leaf_0170(void);
void WorldMech_Leaf_0171(void);
void WorldMech_Leaf_0172(void);
void WorldMech_Leaf_0173(void);
void WorldMech_Leaf_0174(void);

/* src/game/world/stage_mechanisms_theta.c */
void WorldMech_Leaf_0175(s32, s32, s32);
void WorldMech_Leaf_0176(s32, s32);
void WorldMech_Leaf_0177(s32, s32, s32);
void WorldMech_Leaf_0178(s32, s32, s32);
void WorldMech_Math_0179(void *, void *, void *, void *);
s32 WorldMech_Math_0180(f32, f32, s32, s32);
void * WorldMech_Math_0181(void *, void *, s32);
s32 WorldMech_Step_0182(void *, s32);
s32 WorldMech_Step_0183(void *, s32);
void WorldMech_Math_0184(void *, s32, s32);
void WorldMech_Leaf_0185(s32);
void WorldMech_Step_0186(void *, s32);
void * WorldMech_Math_0187(s16, void *, s32, s32);
void WorldMech_Math_0188(void *, void *);
void WorldMech_Math_0189(void *, void *);

/* src/game/enemy/enemy_ai_core_core.c */
void EnemyCore_Math_0001(s16, void *, s32, void *);
s32 EnemyCore_Math_0002(void);
s32 EnemyCore_Leaf_0003(void *, s32, void *);
s32 EnemyCore_Leaf_0004(void *, void *);
void EnemyCore_Math_0005(void *, void *);
void EnemyCore_Leaf_0006(void *, void *);
s32 EnemyCore_Math_0007(void *, void *, void *);
s32 EnemyCore_Leaf_0008(s32, s16, void *, void *, void *, void *);
s32 EnemyCore_Leaf_0009(void *, void *, void *, void *);
s32 EnemyCore_Leaf_0010(void *, void *, void *, void *);
f32 EnemyCore_Leaf_0011(void *, void *);

/* src/game/enemy/enemy_ai_core_alpha.c */
void * EnemyCore_Math_0012(void *, s32);
s32 EnemyCore_Step_0013(void *, s32);
s32 EnemyCore_Step_0014(void *, s32);
void EnemyCore_Math_0015(void *, s32, s32);
void EnemyCore_Leaf_0016(s32);
void EnemyCore_Math_0017(void *, s32);
void * EnemyCore_Math_0018(s16, s32);
void EnemyCore_Step_0019(void *, void *);
void EnemyCore_Step_0020(void *, void *);
void EnemyCore_Math_0021(s16);
s32 EnemyCore_Math_0022(void);
s32 EnemyCore_Leaf_0023(void *, s32, s32);
void EnemyCore_Leaf_0024(void *);
void EnemyCore_Math_0025(void *, void *, s32);
s32 EnemyCore_Leaf_0026(void *, void *, void *);

/* src/game/enemy/enemy_ai_core_beta.c */
s32 EnemyCore_Leaf_0027(void *, void *, void *);
void * EnemyCore_Math_0028(void *, void *, f32, f32);
s32 EnemyCore_Step_0029(void *, s32);
s32 EnemyCore_Step_0030(void *, s32);
void EnemyCore_Math_0031(void *, s32, s32);
void EnemyCore_Leaf_0032(s32);
void EnemyCore_Step_0033(void *, s32);
void * EnemyCore_Math_0034(s16, void *);
void EnemyCore_Math_0035(void *, void *);
void EnemyCore_Math_0036(void *, void *);
void EnemyCore_Math_0037(s16, void *);
s32 EnemyCore_Math_0038(void);

/* src/game/enemy/enemy_ai_core_gamma.c */
s32 EnemyCore_Leaf_0039(void *, void *);
s32 EnemyCore_Leaf_0040(void *, s32);
s32 EnemyCore_Leaf_0041(void *, void *, f32, f32);
s32 EnemyCore_Math_0042(void *, s32);
s32 EnemyCore_Leaf_0043(void *, void *, void *, f32);
s32 EnemyCore_Leaf_0044(s32, s32, void *, void *, void *, f32, void *);

/* src/game/enemy/enemy_ai_core_delta.c */
void * EnemyCore_Math_0045(void *, f32, f32, f32);
s32 EnemyCore_Step_0046(void *, s32);
s32 EnemyCore_Step_0047(void *, s32);
void EnemyCore_Math_0048(void *, s32, s32);
void EnemyCore_Leaf_0049(s32);
void EnemyCore_Math_0050(void *, s32);
void * EnemyCore_Math_0051(s16);
void * EnemyCore_Math_0052(void *, void *);
void EnemyCore_Math_0053(void *, void *);
void EnemyCore_Math_0054(s16);

/* src/game/enemy/enemy_ai_core_epsilon.c */
s32 EnemyCore_Math_0055(void);
s32 EnemyCore_Math_0056(void *, void *, void *, void *, f32);
s32 EnemyCore_Math_0057(void *, void *, void *, void *);
s32 EnemyCore_Leaf_0058(void *, s32, f32, void *, f32, f32);
s32 EnemyCore_Leaf_0059(void *, s32);
void EnemyCore_Leaf_0060(void *, f32, f32, f32);

/* src/game/enemy/enemy_ai_core_zeta.c */
void EnemyCore_Math_0061(void *, s32);
s32 EnemyCore_Leaf_0062(f32, void *, void *, void *);
void EnemyCore_Step_0063(void *, void *, s16);
void EnemyCore_Step_0064(s32, void *);
void EnemyCore_Step_0065(s32, void *);
void EnemyCore_Step_0066(s16);
void EnemyCore_Step_0067(void *, s32);
void EnemyCore_Step_0068(s16);
f32 EnemyCore_Math_0069(f32, f32, s32, s32);
f32 EnemyCore_Leaf_0070(void *, void *);
void EnemyCore_Leaf_0071(void *, void *, void *);
void EnemyCore_Math_0072(void *, void *, void *, void *);
void EnemyCore_Math_0073(void *, s16, f32);
s32 EnemyCore_Math_0074(void *, f32);
f32 EnemyCore_Step_0075(f32);
f32 EnemyCore_Math_0076(void *);
void EnemyCore_Leaf_0077(void *, void *, void *);
void EnemyCore_Leaf_0078(void *, void *, void *);
f32 EnemyCore_Leaf_0079(void *);
void EnemyCore_Leaf_0080(void *, void *);
void EnemyCore_Step_0081(void *, void *, s32);
void * EnemyCore_Math_0082(void *);
void * EnemyCore_Leaf_0083(void *, void *, void *, void *);
void * EnemyCore_Math_0084(void *, void *, void *, void *);
f32 EnemyCore_Leaf_0085(void *, void *);
s32 EnemyCore_Leaf_0086(void *, void *, void *, void *);

/* src/game/enemy/enemy_ai_core_eta.c */
void EnemyCore_Leaf_0087(void *);
void EnemyCore_Leaf_0088(void *, s32, void *);
void EnemyCore_Leaf_0089(void *, f32, f32, f32, void *, void *, void *);
void EnemyCore_Leaf_0090(void *, void *, void *);
void EnemyCore_Math_0091(void *, void *);
void EnemyCore_Math_0092(void *, void *);
void EnemyCore_Math_0093(void *, s16);
void EnemyCore_Math_0094(void *, s16);
void EnemyCore_Math_0095(void *, s16);
void EnemyCore_Math_0096(void *, f32, f32, f32);
void EnemyCore_Math_0097(void *, f32);
void EnemyCore_Math_0098(void *, f32);
void EnemyCore_Math_0099(void *, f32);
void EnemyCore_Leaf_0100(void *, void *);
void * EnemyCore_Leaf_0101(void *);
void EnemyCore_Step_0102(void *);
void EnemyCore_Step_0103(void *);
void EnemyCore_Step_0104(void *);
void * EnemyCore_Leaf_0105(void *);
void EnemyCore_Step_0106(void *);
void EnemyCore_Step_0107(void *);
void * EnemyCore_Leaf_0108(void *);
void EnemyCore_Step_0109(void *);
void EnemyCore_Math_0110(s32);
void * EnemyCore_Leaf_0111(void *);
void * EnemyCore_Leaf_0112(void *);

/* src/game/enemy/enemy_ai_core_theta.c */
void * EnemyCore_Leaf_0113(void *);
void EnemyCore_Leaf_0114(void *);
void EnemyCore_Step_0115(void *);
void EnemyCore_Leaf_0116(void *);
void EnemyCore_Step_0117(void *);
void EnemyCore_Step_0118(void *);
void EnemyCore_Math_0119(void *);
s32 EnemyCore_Step_0120(void *);
void EnemyCore_Step_0121(void *);
void EnemyCore_Math_0122(void *);

/* src/game/player/player_common_core.c */
void * PlayerCore_Leaf_0001(void *);
s32 PlayerCore_Math_0002(void *);
void * PlayerCore_Math_0003(void *);
void PlayerCore_Step_0004(void *);
void PlayerCore_Math_0005(void *);
void * PlayerCore_Math_0006(void *);
void PlayerCore_Step_0007(void *);
void PlayerCore_Step_0008(void *);
void * PlayerCore_Step_0009(void *);
void PlayerCore_Math_0010(void *);
void PlayerCore_Step_0011(void *);
void * PlayerCore_Leaf_0012(void *);
void * PlayerCore_Leaf_0013(void *);
void PlayerCore_Step_0014(void *);
void PlayerCore_Math_0015(void *);
void * PlayerCore_Math_0016(void *);
void * PlayerCore_Step_0017(void *);
void * PlayerCore_Leaf_0018(void *);
void PlayerCore_Leaf_0019(void *);
void PlayerCore_Leaf_0020(void *);
void PlayerCore_Leaf_0021(void *);
void * PlayerCore_Leaf_0022(void *);
void * PlayerCore_Leaf_0023(void *);
void PlayerCore_Leaf_0024(void);
void * PlayerCore_Leaf_0025(void *);
void PlayerCore_Leaf_0026(void *);

/* src/game/player/player_common_alpha.c */
void * PlayerCore_Leaf_0027(void *);
void PlayerCore_Leaf_0028(void *);
void * PlayerCore_Leaf_0029(void *);
void PlayerCore_Leaf_0030(void *);
void PlayerCore_Leaf_0031(void *);
void * PlayerCore_Leaf_0032(void *);
void PlayerCore_Step_0033(void *);
void * PlayerCore_Leaf_0034(void *);
void PlayerCore_Step_0035(void *);
void * PlayerCore_Leaf_0036(void *);
void PlayerCore_Math_0037(s32);
void * PlayerCore_Leaf_0038(void *);
void PlayerCore_Step_0039(void *);
void * PlayerCore_Leaf_0040(void *);
void * PlayerCore_Leaf_0041(void *);
void PlayerCore_Leaf_0042(void);
void PlayerCore_Step_0043(void *, void *);
void PlayerCore_Step_0044(void *, void *);
s32 PlayerCore_Step_0045(void *, s32);
u32 PlayerCore_Leaf_0046(void *);
void * PlayerCore_Leaf_0047(void *);
void PlayerCore_Math_0048(void *);
void * PlayerCore_Math_0049(void *);
void PlayerCore_Step_0050(void *);
void PlayerCore_Step_0051(void *);
void PlayerCore_Math_0052(void *);

/* src/game/player/player_common_beta.c */
void PlayerCore_Step_0053(void *);
s32 PlayerCore_Step_0054(void *);
void PlayerCore_Step_0055(void *);
void PlayerCore_Math_0056(void *);
f32 PlayerCore_Leaf_0057(f32);
f32 PlayerCore_Leaf_0058(f32);
f32 PlayerCore_Leaf_0059(f32);
f32 PlayerCore_Step_0060(s32, s32);
void PlayerCore_Math_0061(void *);
void PlayerCore_Step_0062(void *);
void PlayerCore_Step_0063(void *);
s32 PlayerCore_Leaf_0064(void *);
s32 PlayerCore_Leaf_0065(void *);
s32 PlayerCore_Math_0066(void *, void *, s32);
s32 PlayerCore_Math_0067(void *, void *, f32);
s32 PlayerCore_Step_0068(void *, void *, s32);
s32 PlayerCore_Math_0069(void *, void *, void *, void *, void *);
s32 PlayerCore_Math_0070(void *, void *, s32);
void PlayerCore_Step_0071(void *);
s32 PlayerCore_Leaf_0072(void *);
void PlayerCore_Step_0073(void *);
void PlayerCore_Step_0074(void *);
s32 PlayerCore_Step_0075(void *);
s32 PlayerCore_Math_0076(void *);
s32 PlayerCore_Math_0077(void *);
void PlayerCore_Step_0078(void *);

/* src/game/player/player_common_gamma.c */
void PlayerCore_Math_0079(void *);
void PlayerCore_Math_0080(void *);
void PlayerCore_Step_0081(void *);
void PlayerCore_Leaf_0082(s32);
void PlayerCore_Math_0083(void *);
void PlayerCore_Step_0084(void *);
void PlayerCore_Step_0085(void);
void PlayerCore_Math_0086(void *);
void PlayerCore_Math_0087(void *);
s32 PlayerCore_Leaf_0088(void *, s32);
s32 PlayerCore_Leaf_0089(void *, s32);
s32 PlayerCore_Leaf_0090(void *, s32);
s32 PlayerCore_Leaf_0091(void *);
void PlayerCore_Step_0092(void *, s32);
void PlayerCore_Step_0093(void *, void *);
void PlayerCore_Step_0094(void *, void *);
void PlayerCore_Step_0095(void *, void *);
void PlayerCore_Step_0096(void *, void *);
s32 PlayerCore_Leaf_0097(void *, void *, void *);
s32 PlayerCore_Leaf_0098(void *, f32, f32);
s32 PlayerCore_Math_0099(void *, f32, f32, s32);
void PlayerCore_Step_0100(void *, void *);
void PlayerCore_Step_0101(void *, void *);
void PlayerCore_Math_0102(void *, void *);
s32 PlayerCore_Step_0103(void *);
void PlayerCore_Step_0104(void *, s32);

/* src/game/player/player_common_delta.c */
void PlayerCore_Step_0105(void *);
void PlayerCore_Step_0106(void *, s32);
s32 PlayerCore_Leaf_0107(void *, s32);
u8 PlayerCore_Leaf_0108(void *);
s32 PlayerCore_Leaf_0109(void *);
s32 PlayerCore_Step_0110(void *);
void PlayerCore_Step_0111(void *, s32);
s32 PlayerCore_Leaf_0112(void *, s32);
s32 PlayerCore_Math_0113(void *, void *, f32);
void PlayerCore_Step_0114(void);
void PlayerCore_Step_0115(void);
s32 PlayerCore_Step_0116(void);
void PlayerCore_Step_0117(void);
void * PlayerCore_Math_0118(s32, void *, void *);
void PlayerCore_Math_0119(s32, f32, void *);
void PlayerCore_Step_0120(s32, s32, void *, void *);
void PlayerCore_Math_0121(s32, f32, void *);
void PlayerCore_Math_0122(s32, f32, void *);
s32 PlayerCore_Leaf_0123(void);
s32 PlayerCore_Leaf_0124(void);
void PlayerCore_Leaf_0125(void *, s32);
void PlayerCore_Leaf_0126(void *, s32);
s32 PlayerCore_Leaf_0127(void *);
s32 PlayerCore_Leaf_0128(void *);
s32 PlayerCore_Leaf_0129(s32);
void * PlayerCore_Leaf_0130(void *);

/* src/game/player/player_common_epsilon.c */
s32 PlayerCore_Step_0131(void *);
void PlayerCore_Leaf_0132(s32);
void PlayerCore_Math_0133(void *, s32);
void PlayerCore_Step_0134(s32);
s32 PlayerCore_Leaf_0135(void);
s32 PlayerCore_Leaf_0136(void *);
f32 PlayerCore_Leaf_0137(void);
s32 PlayerCore_Math_0138(void *);
s32 PlayerCore_Leaf_0139(void);
s32 PlayerCore_Step_0140(void);
s32 PlayerCore_Step_0141(void);
s32 PlayerCore_Step_0142(void);
s16 PlayerCore_Leaf_0143(void);
f32 PlayerCore_Math_0144(void);
void PlayerCore_Math_0145(void);
void PlayerCore_Math_0146(void *);
void * PlayerCore_Step_0147(void *);
s32 PlayerCore_Step_0148(void *, void *);
s32 PlayerCore_Step_0149(void);
s32 PlayerCore_Leaf_0150(void *);
s32 PlayerCore_Step_0151(void *, void *);
f32 PlayerCore_Leaf_0152(void *);
void PlayerCore_Math_0153(void *, void *);
s32 PlayerCore_Step_0154(void *, void *);
s32 PlayerCore_Step_0155(void *);
s32 PlayerCore_Math_0156(void *);

/* src/game/player/player_common_zeta.c */
s32 PlayerCore_Math_0157(void *, void *);
s32 PlayerCore_Step_0158(void *, void *);
s32 PlayerCore_Math_0159(void *, void *, f32);
void PlayerCore_Step_0160(void *);
void PlayerCore_Leaf_0161(void *);
void PlayerCore_Leaf_0162(void *);
void PlayerCore_Step_0163(void *);
void PlayerCore_Leaf_0164(void *, s32);
void * PlayerCore_Math_0165(void);
void PlayerCore_Leaf_0166(void *, s32);
s32 PlayerCore_Leaf_0167(void *);
void PlayerCore_Leaf_0168(void *);
void PlayerCore_Leaf_0169(void *);
void PlayerCore_Leaf_0170(void *, s32);
s32 PlayerCore_Leaf_0171(void *);
s32 PlayerCore_Leaf_0172(void *);
void PlayerCore_Step_0173(void *);
void PlayerCore_Step_0174(void *);
void PlayerCore_Math_0175(void *);
void PlayerCore_Math_0176(void *);
void PlayerCore_Math_0177(void *);
void PlayerCore_Math_0178(void *);
void PlayerCore_Math_0179(void *);
void PlayerCore_Math_0180(void *);
void PlayerCore_Math_0181(void *);
void PlayerCore_Leaf_0182(void);

/* src/game/player/player_common_eta.c */
void PlayerCore_Math_0183(void *, s32, void *, f32, f32, f32, f32);
void PlayerCore_Math_0184(void *);
void PlayerCore_Math_0185(void *);
void PlayerCore_Math_0186(void *);
f32 PlayerCore_Math_0187(void *, void *);
s32 PlayerCore_Math_0188(void *);
s32 PlayerCore_Math_0189(void *, void *);
void PlayerCore_Step_0190(void *);
void PlayerCore_Step_0191(void *, void *);
void PlayerCore_Step_0192(void *, void *);
void PlayerCore_Step_0193(void *, void *);
void * PlayerCore_Leaf_0194(void *);
void PlayerCore_Math_0195(void *);
void PlayerCore_Step_0196(void *);
s32 PlayerCore_Leaf_0197(void *);
void PlayerCore_Leaf_0198(void *);
void PlayerCore_Leaf_0199(void *);
void PlayerCore_Math_0200(void *);
void PlayerCore_Math_0201(void *);
void PlayerCore_Math_0202(void *);
void PlayerCore_Step_0203(void *);
void PlayerCore_Step_0204(void *);
void PlayerCore_Math_0205(void *, f32, f32);

/* src/game/player/player_common_theta.c */
void PlayerCore_Math_0206(void *, void *, void *, void *, void *);
void PlayerCore_Leaf_0207(void *, void *, void *);
void PlayerCore_Leaf_0208(void *, void *, void *);
void PlayerCore_Leaf_0209(void *, void *);
void PlayerCore_Leaf_0210(void *, s32);
void PlayerCore_Leaf_0211(void *);
void PlayerCore_Leaf_0212(void *, f32);
void PlayerCore_Leaf_0213(void *, f32);
void PlayerCore_Leaf_0214(void *, f32);
void PlayerCore_Leaf_0215(void *, f32);
s32 PlayerCore_Math_0216(void *, f32, f32);
void PlayerCore_Leaf_0217(void *, f32);
void PlayerCore_Leaf_0218(void *, f32);
void PlayerCore_Leaf_0219(void *, f32);
void PlayerCore_Leaf_0220(void *, f32);
s32 PlayerCore_Math_0221(void *, f32, f32);
void PlayerCore_Leaf_0222(void *, f32);
f32 PlayerCore_Leaf_0223(void *);
f32 PlayerCore_Leaf_0224(void *);
f32 PlayerCore_Leaf_0225(void *, f32);
f32 PlayerCore_Leaf_0226(void *, f32);
f32 PlayerCore_Leaf_0227(void *, f32);
f32 PlayerCore_Leaf_0228(void *, f32);
void PlayerCore_Leaf_0229(void *, f32);
void PlayerCore_Leaf_0230(void *, f32);
s32 PlayerCore_Math_0231(void *, f32, f32);

/* src/game/camera/camera_controller_core.c */
s32 Camera_Math_0001(void *, f32, f32);
f32 Camera_Leaf_0002(void *, void *, f32);
s32 Camera_Leaf_0003(void *, f32);
void Camera_Leaf_0004(void *, void *);
void Camera_Leaf_0005(void *, void *);
void Camera_Math_0006(void *);
void Camera_Math_0007(void *);
void Camera_Math_0008(void *, s32, s32);
void Camera_Math_0009(void *, f32, f32);
void Camera_Math_0010(void *, s32);
s32 Camera_Step_0011(void *);
s32 Camera_Step_0012(void *, s32);
s32 Camera_Math_0013(void *, s32);
s32 Camera_Leaf_0014(void *);
s32 Camera_Step_0015(void);
void Camera_Math_0016(void *);
s32 Camera_Leaf_0017(void *);
s32 Camera_Leaf_0018(void *);
s32 Camera_Math_0019(void *);
s32 Camera_Leaf_0020(void);
f32 Camera_Math_0021(f32, f32);
void Camera_Step_0022(void *);
void Camera_Step_0023(void *);
void Camera_Math_0024(void *);
void Camera_Math_0025(void *);
f32 Camera_Math_0026(void *);

/* src/game/camera/camera_controller_alpha.c */
s8 Camera_Leaf_0027(void *);
u8 Camera_Leaf_0028(void *);
void Camera_Math_0029(void *);
void Camera_Step_0030(void *, s32);
s32 Camera_Math_0031(void);
void Camera_Math_0032(void *, void *);
void Camera_Math_0033(void *, void *);
s32 Camera_Math_0034(void *, void *);
void Camera_Leaf_0035(s32, s32);
s32 Camera_Leaf_0036(void *);
void * Camera_Math_0037(void *, s32, void *);
void Camera_Step_0038(void);
s32 Camera_Step_0039(s32, void *, s32);
void Camera_Math_0040(void *, void *, f32);
s32 Camera_Math_0041(void *, void *, void *, f32);
s32 Camera_Leaf_0042(void *, void *, f32);
f32 Camera_Leaf_0043(void *, void *, f32, f32);
f32 Camera_Leaf_0044(void *, void *, f32, f32);
s32 Camera_Leaf_0045(void *, void *, f32);
s32 Camera_Step_0046(void *);
s32 Camera_Leaf_0047(void *);
void Camera_Step_0048(void *);
s32 Camera_Math_0049(void *, void *);
u8 Camera_Leaf_0050(void *);
s32 Camera_Math_0051(void *, u32, s16, s32, u8, s32);
void Camera_Leaf_0052(void *, void *, f32, f32);

/* src/game/camera/camera_controller_beta.c */
void Camera_Leaf_0053(void *, void *, f32, f32);
s32 Camera_Math_0054(void *, void *, f32);
s32 Camera_Math_0055(void *, void *, f32);
void Camera_Leaf_0056(void *, void *, f32, f32);
void Camera_Leaf_0057(void *, void *, f32, f32);
s32 Camera_Math_0058(void *, void *, f32);
s32 Camera_Math_0059(void *, void *, f32);
f32 Camera_Math_0060(void *);
f32 Camera_Leaf_0061(void *, s32);
s32 Camera_Math_0062(void *, s32, f32, f32, void *, void *);
s32 Camera_Math_0063(void *, s32, f32, f32, void *, void *, void *);
f32 Camera_Math_0064(void *, s32, f32);
s32 Camera_Math_0065(void *, s32, f32, void *);
f32 Camera_Math_0066(void *, s32, f32, f32, void *);
f32 Camera_Math_0067(void *, s32, f32, f32, f32, void *);
void Camera_Step_0068(void *, f32);
void Camera_Step_0069(void *, f32);
s32 Camera_Step_0070(void *, f32);
s32 Camera_Math_0071(void *, void *, s32);
s32 Camera_Math_0072(void *, void *, f32);
s32 Camera_Math_0073(void *, void *, f32);
void Camera_Math_0074(void *);
void Camera_Step_0075(void *, s32);
s32 Camera_Math_0076(void *, void *, f32);
s32 Camera_Math_0077(void *, void *, f32);
void Camera_Math_0078(void *, f32);

/* src/game/camera/camera_controller_gamma.c */
s32 Camera_Math_0079(void *, void *, void *);
void Camera_Step_0080(void *, f32);
s32 Camera_Math_0081(void *, void *, f32);
void Camera_Leaf_0082(void);
void Camera_Math_0083(void *);
f32 Camera_Math_0084(f32, f32, f32, void *);
s32 Camera_Step_0085(void *, void *);
s32 Camera_Leaf_0086(void *, s32);
s32 Camera_Leaf_0087(void *);
s32 Camera_Leaf_0088(void *, s32);
void Camera_Leaf_0089(void);
void Camera_Math_0090(void *, void *, s32, f32, f32, s32, f32, f32, void *);
void Camera_Math_0091(s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, void *, s32, void *);
void Camera_Math_0092(s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, void *);
void Camera_Math_0093(void *, void *, void *, void *, void *, void *);
void Camera_Leaf_0094(void);
void Camera_Leaf_0095(void);
s32 Camera_Leaf_0096(void);
void Camera_Math_0097(void *, void *, void *, void *);
f32 Camera_Leaf_0098(f32, f32);
void Camera_Math_0099(void *, s32, f32, s32, void *);
void Camera_Math_0100(void *, void *, s32);
void Camera_Leaf_0101(void);
s32 Camera_Leaf_0102(void *, s32);
s32 Camera_Leaf_0103(void *);
s32 Camera_Leaf_0104(void *, s32);

/* src/game/camera/camera_controller_delta.c */
void * Camera_Leaf_0105(void *);
void * Camera_Math_0106(s32);
void * Camera_Math_0107(void *, s32, void *);
void Camera_Step_0108(void *);
void * Camera_Step_0109(void *);

/* src/game/ui/hud_and_pause_core.c */
void UiHud_Step_0001(void *);
s32 UiHud_Step_0002(void *);
void UiHud_Leaf_0003(void *);
s32 UiHud_Math_0004(void *);
void * UiHud_Math_0005(void);
void * UiHud_Math_0006(void *, void *);
s32 UiHud_Math_0007(f32, f32, f32, void *);
s32 UiHud_Leaf_0008(void *);
void UiHud_Leaf_0009(void *);
void * UiHud_Step_0010(void *, void *);
void UiHud_Leaf_0011(void *, f32, f32, f32);
void UiHud_Leaf_0012(void *, f32, f32);
void UiHud_Leaf_0013(void *, s16);
void * UiHud_Leaf_0014(void *);
void UiHud_Leaf_0015(void *);
s32 UiHud_Leaf_0016(void *);
void UiHud_Math_0017(void *);
void UiHud_Step_0018(void *);
s32 UiHud_Step_0019(void *);
s32 UiHud_Step_0020(void *);
void UiHud_Leaf_0021(void *);
s32 UiHud_Step_0022(void *);
void UiHud_Leaf_0023(void *);
void UiHud_Step_0024(void *);
void UiHud_Leaf_0025(void *);
void UiHud_Leaf_0026(void *);

/* src/game/ui/hud_and_pause_alpha.c */
s32 UiHud_Leaf_0027(void *);
void * UiHud_Step_0028(u16);
void UiHud_Leaf_0029(void *, f32, f32, f32);
void UiHud_Leaf_0030(void *, void *);
void UiHud_Math_0031(void *, void *, s32, s32);
void * UiHud_Step_0032(s16, u16, s32);
void UiHud_Math_0033(void *, f32, f32, s32);
s32 UiHud_Leaf_0034(f32, void *);
s32 UiHud_Leaf_0035(f32, void *, f32);
void UiHud_Step_0036(void *, f32, f32, void *);
s32 UiHud_Leaf_0037(void *, s32, s32, s8, u16);
void UiHud_Math_0038(void *, void *);
s32 UiHud_Leaf_0039(s16);
void UiHud_Leaf_0040(void *, s32, void *);
void UiHud_Math_0041(s32, void *, void *, void *, u8);
void UiHud_Math_0042(s32, void *, void *, void *, void *, u8);
void UiHud_Math_0043(s32, void *, void *, void *, u8);
s32 UiHud_Math_0044(void *, void *, void *, void *, u8);
s32 UiHud_Math_0045(void *, void *, void *, void *, u8);
s32 UiHud_Math_0046(s32, void *, void *, void *, u8);
s32 UiHud_Step_0047(void *, void *, void *, void *, u8);
void UiHud_Math_0048(s32, void *);

/* src/game/ui/hud_and_pause_beta.c */
void UiHud_Math_0049(s32, void *, s16);
void UiHud_Math_0050(void *, void *, void *, s32);
void UiHud_Math_0051(s32, void *, void *, s32, f32);
void UiHud_Step_0052(void *, void *, void *, void *, s32);
void UiHud_Step_0053(void *, void *, void *, void *);
void * UiHud_Leaf_0054(void *, u32, u32, s32, f32);
void * UiHud_Leaf_0055(void *, s16, s16);

/* src/game/characters/char_cornell_a_core.c */
void * CharCornellA_Math_0001(void *);
void * CharCornellA_Leaf_0002(void *);
void * CharCornellA_Leaf_0003(void *);
void CharCornellA_Step_0004(void *);
void * CharCornellA_Step_0005(void *);
void * CharCornellA_Leaf_0006(void *);
void * CharCornellA_Math_0007(void *);
s16 CharCornellA_Leaf_0008(void *);
s32 CharCornellA_Leaf_0009(void);
s32 CharCornellA_Leaf_0010(void *, s32, void *);
s32 CharCornellA_Leaf_0011(void *, s32);
s32 CharCornellA_Step_0012(void *);
void * CharCornellA_Leaf_0013(void *, void *);
void * CharCornellA_Leaf_0014(void *);
void * CharCornellA_Leaf_0015(void *);
s32 CharCornellA_Leaf_0016(void *);
void * CharCornellA_Leaf_0017(void *);
s32 CharCornellA_Leaf_0018(void *);
void * CharCornellA_Leaf_0019(void *);
s32 CharCornellA_Leaf_0020(void *);

/* src/game/characters/char_cornell_a_alpha.c */
u16 CharCornellA_Step_0021(void *);
void * CharCornellA_Leaf_0022(void *);
s32 CharCornellA_Step_0023(void *);
void * CharCornellA_Math_0024(void *);
void * CharCornellA_Math_0025(void *);
s32 CharCornellA_Math_0026(void *);
void * CharCornellA_Math_0027(void *);
void * CharCornellA_Math_0028(void *);
void CharCornellA_Step_0029(s32);
s32 CharCornellA_Math_0030(void *);
s32 CharCornellA_Leaf_0031(void *);
void CharCornellA_Leaf_0032(void *, s32, void *);
s32 CharCornellA_Leaf_0033(void *);
s32 CharCornellA_Leaf_0034(void *);

/* src/game/characters/char_cornell_a_beta.c */
void * CharCornellA_Math_0035(void *);
void * CharCornellA_Step_0036(void *);
s32 CharCornellA_Math_0037(void *);
void * CharCornellA_Math_0038(void *);
void * CharCornellA_Math_0039(void *);
void CharCornellA_Step_0040(s32);
s32 CharCornellA_Math_0041(void *);
s32 CharCornellA_Leaf_0042(void *);
s32 CharCornellA_Leaf_0043(void *);
void * CharCornellA_Leaf_0044(void *);
void * CharCornellA_Step_0045(void *);
void CharCornellA_Math_0046(void *);
void * CharCornellA_Math_0047(void *);
void * CharCornellA_Math_0048(void *);
void CharCornellA_Step_0049(s32);
void CharCornellA_Math_0050(void *);
void CharCornellA_Step_0051(void *);
void CharCornellA_Step_0052(void *, void *);
void * CharCornellA_Leaf_0053(void *);
void * CharCornellA_Leaf_0054(void *);
void CharCornellA_Step_0055(void *);
void CharCornellA_Step_0056(void *);
void CharCornellA_Leaf_0057(void *);
void * CharCornellA_Leaf_0058(void *);
void CharCornellA_Leaf_0059(void *);
void CharCornellA_Math_0060(void *);

/* src/game/characters/char_cornell_a_gamma.c */
void CharCornellA_Leaf_0061(void *);
void CharCornellA_Math_0062(void *);
s32 CharCornellA_Step_0063(void *, f32, void *, void *, void *);
void CharCornellA_Leaf_0064(void *, void *, void *);
void * CharCornellA_Leaf_0065(void *);
void CharCornellA_Leaf_0066(void *);
void CharCornellA_Math_0067(void *);
void CharCornellA_Leaf_0068(void *);
void CharCornellA_Step_0069(void *);
s32 CharCornellA_Leaf_0070(void *);
void CharCornellA_Leaf_0071(void *);
void * CharCornellA_Leaf_0072(void *);
void CharCornellA_Leaf_0073(void *);
void CharCornellA_Math_0074(void *);
void CharCornellA_Leaf_0075(void *);
void CharCornellA_Step_0076(void *);
s32 CharCornellA_Leaf_0077(void *);
s32 CharCornellA_Leaf_0078(void *);

/* src/game/characters/char_cornell_b_core.c */
void * CharCornellB_Math_0001(void *);
void * CharCornellB_Leaf_0002(void *);
void * CharCornellB_Leaf_0003(void *);
void CharCornellB_Step_0004(void *);
void * CharCornellB_Step_0005(void *);
void * CharCornellB_Leaf_0006(void *);
void * CharCornellB_Math_0007(void *);
s16 CharCornellB_Leaf_0008(void *);
s32 CharCornellB_Leaf_0009(void);
s32 CharCornellB_Leaf_0010(void *, s32, void *);
s32 CharCornellB_Leaf_0011(void *, s32);
s32 CharCornellB_Step_0012(void *);
void * CharCornellB_Leaf_0013(void *, void *);
void * CharCornellB_Leaf_0014(void *);
void * CharCornellB_Leaf_0015(void *);
s32 CharCornellB_Leaf_0016(void *);
void * CharCornellB_Leaf_0017(void *);
s32 CharCornellB_Leaf_0018(void *);
void * CharCornellB_Leaf_0019(void *);
s32 CharCornellB_Leaf_0020(void *);

/* src/game/characters/char_cornell_b_alpha.c */
u16 CharCornellB_Step_0021(void *);
void * CharCornellB_Leaf_0022(void *);
s32 CharCornellB_Step_0023(void *);
void * CharCornellB_Leaf_0024(void *);
void CharCornellB_Leaf_0025(void *);
void * CharCornellB_Step_0026(void *);
s32 CharCornellB_Math_0027(void *);
void * CharCornellB_Math_0028(void *);
void * CharCornellB_Math_0029(void *);
void CharCornellB_Step_0030(s32);
s32 CharCornellB_Math_0031(void *);
s32 CharCornellB_Leaf_0032(void *);
s32 CharCornellB_Leaf_0033(void *);
s32 CharCornellB_Leaf_0034(void *);
s32 CharCornellB_Leaf_0035(void *);
void * CharCornellB_Math_0036(void *);
void * CharCornellB_Step_0037(void *);
s32 CharCornellB_Math_0038(void *);
void * CharCornellB_Math_0039(void *);
void * CharCornellB_Math_0040(void *);
void CharCornellB_Step_0041(s32);

/* src/game/characters/char_cornell_b_beta.c */
s32 CharCornellB_Math_0042(void *);
s32 CharCornellB_Leaf_0043(void *);
s32 CharCornellB_Leaf_0044(void *);
void * CharCornellB_Leaf_0045(void *);
void * CharCornellB_Step_0046(void *);
void CharCornellB_Math_0047(void *);
void * CharCornellB_Math_0048(void *);
void * CharCornellB_Math_0049(void *);
void CharCornellB_Step_0050(s32);
void CharCornellB_Math_0051(void *);
void CharCornellB_Step_0052(void *);
void CharCornellB_Step_0053(void *, void *);
void * CharCornellB_Leaf_0054(void *);
void * CharCornellB_Leaf_0055(void *);
void CharCornellB_Step_0056(void *);
void CharCornellB_Step_0057(void *);
void CharCornellB_Leaf_0058(void *);
void * CharCornellB_Leaf_0059(void *);
void CharCornellB_Math_0060(void *);
void CharCornellB_Math_0061(void *);
void CharCornellB_Math_0062(void *);
void CharCornellB_Math_0063(void *);
s32 CharCornellB_Step_0064(void *);

/* src/game/characters/char_cornell_b_gamma.c */
void CharCornellB_Math_0065(void *);
void CharCornellB_Math_0066(void *);
void CharCornellB_Math_0067(void *);
s32 CharCornellB_Math_0068(void *, void *, void *, void *, u8, void *);
u8 CharCornellB_Math_0069(void *);
void CharCornellB_Leaf_0070(void *);
void CharCornellB_Math_0071(void *);
f32 CharCornellB_Leaf_0072(void *);
void CharCornellB_Leaf_0073(void *);

/* src/game/characters/char_cornell_b_delta.c */
s32 CharCornellB_Math_0074(void *);
void CharCornellB_Leaf_0075(void *, void *, s32, s32);
s32 CharCornellB_Leaf_0076(void *);
void CharCornellB_Math_0077(void *);
s32 CharCornellB_Leaf_0078(void *);
s32 CharCornellB_Leaf_0079(void *);

/* src/game/characters/char_cornell_b_epsilon.c */
s32 CharCornellB_Leaf_0080(void *, s16);
s16 CharCornellB_Leaf_0081(void *);
s32 CharCornellB_Step_0082(void *);
void CharCornellB_Leaf_0083(void *, void *);
s32 CharCornellB_Leaf_0084(void *, s32, s32, s32);
s32 CharCornellB_Leaf_0085(void *, s32, s32, s32);
void CharCornellB_Math_0086(void *);
void CharCornellB_Leaf_0087(void *);
void CharCornellB_Leaf_0088(void *);
void * CharCornellB_Leaf_0089(void *);
void CharCornellB_Leaf_0090(void *);
void CharCornellB_Math_0091(void *);
void CharCornellB_Leaf_0092(void *);
void CharCornellB_Math_0093(void *);
s32 CharCornellB_Step_0094(void *, void *, f32, void *, void *);
void CharCornellB_Leaf_0095(void *);
void CharCornellB_Leaf_0096(void *, void *);
void * CharCornellB_Leaf_0097(void *);
void CharCornellB_Leaf_0098(void *);
void CharCornellB_Math_0099(void *);
void CharCornellB_Leaf_0100(void *);
void CharCornellB_Math_0101(void *);
void CharCornellB_Leaf_0102(void *);
void * CharCornellB_Leaf_0103(void *);
void CharCornellB_Leaf_0104(void *);
void CharCornellB_Math_0105(void *);

/* src/game/characters/char_cornell_b_zeta.c */
void CharCornellB_Leaf_0106(void *);
void CharCornellB_Math_0107(void *);
void CharCornellB_Leaf_0108(void *);
void * CharCornellB_Leaf_0109(void *);
void CharCornellB_Leaf_0110(void *);
void CharCornellB_Math_0111(void *);
void CharCornellB_Leaf_0112(void *);
void CharCornellB_Step_0113(void *);
s32 CharCornellB_Leaf_0114(void *);
s32 CharCornellB_Leaf_0115(void *);
void * CharCornellB_Leaf_0116(void *);
void CharCornellB_Leaf_0117(void *);
void CharCornellB_Math_0118(void *);
void CharCornellB_Leaf_0119(void *);
void CharCornellB_Step_0120(void *);
s32 CharCornellB_Leaf_0121(void *);
s32 CharCornellB_Leaf_0122(void *);
void * CharCornellB_Leaf_0123(void *);
void CharCornellB_Leaf_0124(void *);
void CharCornellB_Math_0125(void *);
void CharCornellB_Leaf_0126(void *);
void CharCornellB_Step_0127(void *);
s32 CharCornellB_Leaf_0128(void *);

/* src/game/characters/char_cornell_b_eta.c */
s32 CharCornellB_Leaf_0129(void *);

/* src/game/characters/char_reinhardt_core.c */
void * CharReinhardt_Math_0001(void *);
void * CharReinhardt_Leaf_0002(void *);
void * CharReinhardt_Leaf_0003(void *);
void CharReinhardt_Step_0004(void *);
void * CharReinhardt_Step_0005(void *);
void * CharReinhardt_Leaf_0006(void *);
void * CharReinhardt_Math_0007(void *);
s16 CharReinhardt_Leaf_0008(void *);
s32 CharReinhardt_Leaf_0009(void);
s32 CharReinhardt_Leaf_0010(void *, s32, void *);
s32 CharReinhardt_Leaf_0011(void *, s32);
s32 CharReinhardt_Step_0012(void *);
void * CharReinhardt_Leaf_0013(void *, void *);
void * CharReinhardt_Leaf_0014(void *);
void * CharReinhardt_Math_0015(void *);
s32 CharReinhardt_Leaf_0016(void *);
void * CharReinhardt_Math_0017(void *);
s32 CharReinhardt_Leaf_0018(void *);

/* src/game/characters/char_reinhardt_alpha.c */
void * CharReinhardt_Math_0019(void *);
s32 CharReinhardt_Leaf_0020(void *);
u16 CharReinhardt_Step_0021(void *);
void * CharReinhardt_Leaf_0022(void *);
s32 CharReinhardt_Step_0023(void *);
void * CharReinhardt_Math_0024(void *);
void * CharReinhardt_Leaf_0025(void *);
void * CharReinhardt_Math_0026(void *);
s32 CharReinhardt_Math_0027(void *);
void * CharReinhardt_Math_0028(void *);
void * CharReinhardt_Math_0029(void *);
void CharReinhardt_Step_0030(void *);
s32 CharReinhardt_Math_0031(void *);
s32 CharReinhardt_Leaf_0032(void *);
s32 CharReinhardt_Leaf_0033(void *);
void * CharReinhardt_Leaf_0034(void *);
void * CharReinhardt_Math_0035(void *);

/* src/game/characters/char_reinhardt_beta.c */
s32 CharReinhardt_Math_0036(void *);
void * CharReinhardt_Math_0037(void *);
void * CharReinhardt_Math_0038(void *);
void CharReinhardt_Step_0039(void *);
s32 CharReinhardt_Math_0040(void *);
s32 CharReinhardt_Leaf_0041(void *);
s32 CharReinhardt_Leaf_0042(void *);
void * CharReinhardt_Leaf_0043(void *);
void * CharReinhardt_Step_0044(void *);
void CharReinhardt_Math_0045(void *);
void * CharReinhardt_Math_0046(void *);
void * CharReinhardt_Math_0047(void *);
void CharReinhardt_Step_0048(s32);
void CharReinhardt_Math_0049(void *);
void CharReinhardt_Step_0050(void *);
void CharReinhardt_Step_0051(void *, void *);
void * CharReinhardt_Leaf_0052(void *);
void CharReinhardt_Math_0053(void *);

/* src/game/characters/char_reinhardt_gamma.c */
void * CharReinhardt_Math_0054(void *);
void * CharReinhardt_Step_0055(void *);
void CharReinhardt_Math_0056(void *);
void * CharReinhardt_Leaf_0057(void *);
void * CharReinhardt_Leaf_0058(void *);
void * CharReinhardt_Leaf_0059(void *);
void CharReinhardt_Step_0060(void *);
void CharReinhardt_Step_0061(void *);
void CharReinhardt_Leaf_0062(void *);
s32 CharReinhardt_Leaf_0063(void);
void CharReinhardt_Leaf_0064(void *);
void CharReinhardt_Math_0065(void *);
s32 CharReinhardt_Math_0066(void *);
void CharReinhardt_Math_0067(void *);
s32 CharReinhardt_Leaf_0068(void *);
void CharReinhardt_Math_0069(void *);
s32 CharReinhardt_Leaf_0070(void *);
void CharReinhardt_Math_0071(void *);
void CharReinhardt_Leaf_0072(void *);
void * CharReinhardt_Leaf_0073(void *);
void CharReinhardt_Math_0074(void *);
void CharReinhardt_Leaf_0075(void *);
void CharReinhardt_Leaf_0076(void *);

/* src/game/characters/char_reinhardt_delta.c */
void CharReinhardt_Leaf_0077(void *);
void CharReinhardt_Leaf_0078(void *);
void CharReinhardt_Leaf_0079(void *);
void CharReinhardt_Leaf_0080(void *);
void * CharReinhardt_Leaf_0081(void *, void *, s16, s16, s16, f32);
void * CharReinhardt_Leaf_0082(void *, s32);
void * CharReinhardt_Leaf_0083(void *, s32);
s32 CharReinhardt_Leaf_0084(void *, s32);
void * CharReinhardt_Leaf_0085(void *, s16, s32, s16);
s32 CharReinhardt_Math_0086(s32, void *, void *, void *, f32, s32);

/* src/game/characters/char_carrie_core.c */
void * CharCarrie_Math_0001(void *);
void * CharCarrie_Leaf_0002(void *);
void * CharCarrie_Leaf_0003(void *);
void CharCarrie_Step_0004(void *);
void * CharCarrie_Step_0005(void *);
void * CharCarrie_Leaf_0006(void *);
void * CharCarrie_Math_0007(void *);
s16 CharCarrie_Leaf_0008(void *);
s32 CharCarrie_Leaf_0009(void);
s32 CharCarrie_Leaf_0010(void *, s32, void *);
s32 CharCarrie_Leaf_0011(void *, s32);
s32 CharCarrie_Step_0012(void *);
void * CharCarrie_Leaf_0013(void *, void *);
void * CharCarrie_Step_0014(void *);
void * CharCarrie_Leaf_0015(void *);
s32 CharCarrie_Leaf_0016(void *);
void * CharCarrie_Leaf_0017(void *);
s32 CharCarrie_Leaf_0018(void *);
void * CharCarrie_Leaf_0019(void *);
s32 CharCarrie_Leaf_0020(void *);

/* src/game/characters/char_carrie_alpha.c */
u16 CharCarrie_Step_0021(void *);
void * CharCarrie_Leaf_0022(void *);
s32 CharCarrie_Step_0023(void *);
void * CharCarrie_Math_0024(void *);
void * CharCarrie_Step_0025(void *);
s32 CharCarrie_Math_0026(void *);
void * CharCarrie_Step_0027(void *);
void * CharCarrie_Step_0028(void *);
void CharCarrie_Math_0029(void *);
void * CharCarrie_Leaf_0030(void *);
void CharCarrie_Step_0031(void *);
void CharCarrie_Leaf_0032(void *);
void CharCarrie_Leaf_0033(void *);
void * CharCarrie_Math_0034(void *);
void CharCarrie_Step_0035(s32);
s32 CharCarrie_Math_0036(void *);
s32 CharCarrie_Leaf_0037(void *);
s32 CharCarrie_Leaf_0038(void *);

/* src/game/characters/char_carrie_beta.c */
void * CharCarrie_Math_0039(void *);
void * CharCarrie_Step_0040(void *);
s32 CharCarrie_Math_0041(void *);
void * CharCarrie_Math_0042(void *);
void * CharCarrie_Math_0043(void *);
void CharCarrie_Step_0044(s32);
s32 CharCarrie_Math_0045(void *);
s32 CharCarrie_Leaf_0046(void *);
s32 CharCarrie_Leaf_0047(void *);
void * CharCarrie_Leaf_0048(void *);
void * CharCarrie_Step_0049(void *);
void CharCarrie_Math_0050(void *);
void * CharCarrie_Math_0051(void *);
void * CharCarrie_Math_0052(void *);
void CharCarrie_Step_0053(s32);
void CharCarrie_Math_0054(void *);
void CharCarrie_Step_0055(void *);
void CharCarrie_Step_0056(void *, void *);
void * CharCarrie_Leaf_0057(void *);
void * CharCarrie_Math_0058(void *);

/* src/game/characters/char_carrie_gamma.c */
void * CharCarrie_Math_0059(void *);
void CharCarrie_Leaf_0060(void *);
s32 CharCarrie_Math_0061(void *, void *);
void * CharCarrie_Leaf_0062(void *);
void CharCarrie_Leaf_0063(void *);
void CharCarrie_Math_0064(void *);
void CharCarrie_Leaf_0065(void *);
void CharCarrie_Step_0066(void *);
s32 CharCarrie_Leaf_0067(void *);
s32 CharCarrie_Leaf_0068(void *);
void CharCarrie_Step_0069(s16);
void CharCarrie_Math_0070(void *);
s32 CharCarrie_Math_0071(void *);
void CharCarrie_Math_0072(void *);
void CharCarrie_Math_0073(void *);
void * CharCarrie_Leaf_0074(s32, void *);
void CharCarrie_Leaf_0075(void *);

/* src/game/characters/char_carrie_delta.c */
s32 CharCarrie_Math_0076(void *);
void CharCarrie_Math_0077(void *);
void CharCarrie_Leaf_0078(void *, void *, s32, s32, void *);
s32 CharCarrie_Leaf_0079(void *);
void CharCarrie_Math_0080(void *);
s32 CharCarrie_Leaf_0081(void *);

/* src/game/stages/stage_monsyo_bridge_core.c */
void * StageMonsyoBridge_Leaf_0001(void *);
void StageMonsyoBridge_Leaf_0002(void *);
void StageMonsyoBridge_Math_0003(void *);
void * StageMonsyoBridge_Leaf_0004(void *);
void StageMonsyoBridge_Leaf_0005(void *);
void StageMonsyoBridge_Leaf_0006(void *);
void StageMonsyoBridge_Leaf_0007(void *);
s32 StageMonsyoBridge_Leaf_0008(void *);
s32 StageMonsyoBridge_Leaf_0009(void *);
void * StageMonsyoBridge_Leaf_0010(void *);
void StageMonsyoBridge_Leaf_0011(void *);
void StageMonsyoBridge_Math_0012(void *);
void * StageMonsyoBridge_Leaf_0013(void *);
void StageMonsyoBridge_Leaf_0014(void *);
void StageMonsyoBridge_Math_0015(void *);
void StageMonsyoBridge_Leaf_0016(void *);
void StageMonsyoBridge_Leaf_0017(s32);
void StageMonsyoBridge_Step_0018(void *);
s32 StageMonsyoBridge_Leaf_0019(void *, void *);
void * StageMonsyoBridge_Leaf_0020(void *);
void StageMonsyoBridge_Step_0021(void *);
void * StageMonsyoBridge_Step_0022(void *);
void StageMonsyoBridge_Leaf_0023(void *);
void StageMonsyoBridge_Leaf_0024(void *);
void StageMonsyoBridge_Leaf_0025(void *);
void StageMonsyoBridge_Leaf_0026(s32);

/* src/game/stages/stage_monsyo_bridge_alpha.c */
s32 StageMonsyoBridge_Step_0027(void *);
s32 StageMonsyoBridge_Leaf_0028(void *, void *, s32, s32);
void * StageMonsyoBridge_Leaf_0029(void *);
void StageMonsyoBridge_Leaf_0030(void *);
void StageMonsyoBridge_Math_0031(void *);
void * StageMonsyoBridge_Leaf_0032(void *);
void StageMonsyoBridge_Math_0033(void *);
s32 StageMonsyoBridge_Leaf_0034(void *, s32);
void StageMonsyoBridge_Math_0035(void *);
void StageMonsyoBridge_Leaf_0036(s32);
s32 StageMonsyoBridge_Step_0037(void *);
void * StageMonsyoBridge_Leaf_0038(void *);
void StageMonsyoBridge_Math_0039(void *);
void StageMonsyoBridge_Leaf_0040(void *);
void StageMonsyoBridge_Leaf_0041(void *);
void StageMonsyoBridge_Leaf_0042(void *);
void * StageMonsyoBridge_Leaf_0043(void *);
void StageMonsyoBridge_Leaf_0044(void *);
void StageMonsyoBridge_Math_0045(void *);
void * StageMonsyoBridge_Leaf_0046(void *);
void StageMonsyoBridge_Leaf_0047(void *);
void StageMonsyoBridge_Leaf_0048(void *);
void StageMonsyoBridge_Leaf_0049(s32);
s32 StageMonsyoBridge_Leaf_0050(void *);
void * StageMonsyoBridge_Leaf_0051(void *);
void StageMonsyoBridge_Leaf_0052(void *);

/* src/game/stages/stage_monsyo_bridge_beta.c */
void StageMonsyoBridge_Math_0053(void *);
void * StageMonsyoBridge_Leaf_0054(void *);
void StageMonsyoBridge_Leaf_0055(void *);
void StageMonsyoBridge_Leaf_0056(void *);
s32 StageMonsyoBridge_Step_0057(void *);
void * StageMonsyoBridge_Leaf_0058(void *);
void StageMonsyoBridge_Leaf_0059(void *);
void StageMonsyoBridge_Math_0060(void *);
void * StageMonsyoBridge_Step_0061(void *);
void StageMonsyoBridge_Math_0062(void *);
void StageMonsyoBridge_Leaf_0063(void *);
void StageMonsyoBridge_Leaf_0064(void *);
void StageMonsyoBridge_Math_0065(void *);
s32 StageMonsyoBridge_Leaf_0066(void *);
void StageMonsyoBridge_Step_0067(void *);
void * StageMonsyoBridge_Leaf_0068(void *);
void StageMonsyoBridge_Math_0069(void *);
void StageMonsyoBridge_Leaf_0070(void *);
void StageMonsyoBridge_Math_0071(void *);
void StageMonsyoBridge_Leaf_0072(void *);
s32 StageMonsyoBridge_Step_0073(void *);
void * StageMonsyoBridge_Leaf_0074(void *);
void StageMonsyoBridge_Math_0075(void *);

/* src/game/stages/stage_monsyo_bridge_gamma.c */
void StageMonsyoBridge_Leaf_0076(void *);
void StageMonsyoBridge_Math_0077(void *);
void StageMonsyoBridge_Math_0078(void *);
void StageMonsyoBridge_Math_0079(void *);
s32 StageMonsyoBridge_Step_0080(void *);
void * StageMonsyoBridge_Leaf_0081(void *);
void StageMonsyoBridge_Leaf_0082(void *);
void * StageMonsyoBridge_Leaf_0083(void *);
void StageMonsyoBridge_Leaf_0084(void *);
void StageMonsyoBridge_Leaf_0085(void *);
void StageMonsyoBridge_Leaf_0086(void *);
s32 StageMonsyoBridge_Leaf_0087(void *);
void * StageMonsyoBridge_Leaf_0088(void *);
s32 StageMonsyoBridge_Step_0089(void *);
void * StageMonsyoBridge_Leaf_0090(void *);
void StageMonsyoBridge_Leaf_0091(void *);
void StageMonsyoBridge_Leaf_0092(void *);
void StageMonsyoBridge_Leaf_0093(void *);
void StageMonsyoBridge_Leaf_0094(void *);
void StageMonsyoBridge_Leaf_0095(void);
void * StageMonsyoBridge_Leaf_0096(void *);
void * StageMonsyoBridge_Leaf_0097(void *);
void StageMonsyoBridge_Leaf_0098(void *);
void StageMonsyoBridge_Leaf_0099(void *);
void StageMonsyoBridge_Leaf_0100(void *);
void StageMonsyoBridge_Leaf_0101(void *);

/* src/game/stages/stage_monsyo_bridge_delta.c */
void StageMonsyoBridge_Leaf_0102(void *);
void StageMonsyoBridge_Leaf_0103(s32);
s32 StageMonsyoBridge_Leaf_0104(void *, void *, f32);
s32 StageMonsyoBridge_Leaf_0105(s32);
void StageMonsyoBridge_Step_0106(void *);
void StageMonsyoBridge_Leaf_0107(void);
void StageMonsyoBridge_Step_0108(void *);
void StageMonsyoBridge_Step_0109(s32);
void StageMonsyoBridge_Step_0110(void);
void StageMonsyoBridge_Leaf_0111(void);
s32 StageMonsyoBridge_Step_0112(void *);
void StageMonsyoBridge_Math_0113(void *);
void StageMonsyoBridge_Math_0114(void *);
void StageMonsyoBridge_Step_0115(void *);
void StageMonsyoBridge_Step_0116(void *);
s32 StageMonsyoBridge_Math_0117(void *);
void StageMonsyoBridge_Step_0118(s32);
void StageMonsyoBridge_Leaf_0119(s32);
f32 StageMonsyoBridge_Leaf_0120(f32, f32, u32);
s32 StageMonsyoBridge_Step_0121(void);
s32 StageMonsyoBridge_Step_0122(void);
void StageMonsyoBridge_Math_0123(void *);

/* src/game/stages/stage_rot_stairway_core.c */
void * StageRotStairway_Leaf_0001(void *);
void * StageRotStairway_Step_0002(void *);
void * StageRotStairway_Math_0003(void *);
void StageRotStairway_Leaf_0004(void *);
void StageRotStairway_Leaf_0005(void *);
void StageRotStairway_Leaf_0006(void *);
void StageRotStairway_Leaf_0007(void *);
void StageRotStairway_Leaf_0008(void *);
s32 StageRotStairway_Leaf_0009(void *);
s32 StageRotStairway_Step_0010(void *);
s32 StageRotStairway_Leaf_0011(void *);
s32 StageRotStairway_Leaf_0012(void *);
s32 StageRotStairway_Leaf_0013(void *);
s32 StageRotStairway_Leaf_0014(void *, void *);
void StageRotStairway_Step_0015(void *);
void * StageRotStairway_Leaf_0016(void *);
void * StageRotStairway_Math_0017(void *);
void * StageRotStairway_Math_0018(void *);
void StageRotStairway_Math_0019(void *, s32, s32, s32);
void StageRotStairway_Step_0020(void *, s32, s32, s32);
void StageRotStairway_Leaf_0021(void *);
void StageRotStairway_Leaf_0022(void *);
void StageRotStairway_Leaf_0023(void *);
s32 StageRotStairway_Step_0024(void *);
s32 StageRotStairway_Leaf_0025(void *);
s32 StageRotStairway_Leaf_0026(void *);

/* src/game/stages/stage_rot_stairway_alpha.c */
s32 StageRotStairway_Leaf_0027(void *);
void * StageRotStairway_Leaf_0028(void *);
void * StageRotStairway_Step_0029(void *);
void * StageRotStairway_Math_0030(void *);
void StageRotStairway_Leaf_0031(void *);
void StageRotStairway_Leaf_0032(void *);
void StageRotStairway_Leaf_0033(void *);
void StageRotStairway_Leaf_0034(void *);
void StageRotStairway_Leaf_0035(void *);
void StageRotStairway_Leaf_0036(void *);
void * StageRotStairway_Leaf_0037(void *);
s32 StageRotStairway_Leaf_0038(void *);
s32 StageRotStairway_Step_0039(void *);
s32 StageRotStairway_Step_0040(void *, void *);
void StageRotStairway_Leaf_0041(void *);

/* src/game/stages/stage_castle_gate_core.c */
void * StageCastleGate_Leaf_0001(void *);
void * StageCastleGate_Step_0002(void *);
void * StageCastleGate_Leaf_0003(void *);
void StageCastleGate_Leaf_0004(void *);
void StageCastleGate_Leaf_0005(void *);
void StageCastleGate_Leaf_0006(void *);
void StageCastleGate_Leaf_0007(void *);
void StageCastleGate_Leaf_0008(s32);
void StageCastleGate_Leaf_0009(void *);
void * StageCastleGate_Leaf_0010(void *);
void * StageCastleGate_Leaf_0011(void *);
void * StageCastleGate_Leaf_0012(void *);
s32 StageCastleGate_Math_0013(void *);
void StageCastleGate_Leaf_0014(void *);
void StageCastleGate_Leaf_0015(void);
void * StageCastleGate_Leaf_0016(void *);
void * StageCastleGate_Step_0017(void *);
void * StageCastleGate_Step_0018(void *);
void StageCastleGate_Leaf_0019(void *);
s32 StageCastleGate_Leaf_0020(void *);
void StageCastleGate_Leaf_0021(s32);
void StageCastleGate_Leaf_0022(void *);
s32 StageCastleGate_Leaf_0023(void *, void *, s32, s32);
s32 StageCastleGate_Step_0024(void *);
s32 StageCastleGate_Step_0025(void *);
void * StageCastleGate_Leaf_0026(void *);

/* src/game/stages/stage_castle_gate_alpha.c */
void * StageCastleGate_Leaf_0027(void *);
void StageCastleGate_Leaf_0028(void *);
void StageCastleGate_Leaf_0029(void *);
void StageCastleGate_Leaf_0030(void *);
void StageCastleGate_Leaf_0031(void *);
void StageCastleGate_Leaf_0032(void *);
void StageCastleGate_Leaf_0033(void *);
void StageCastleGate_Leaf_0034(void *);
void StageCastleGate_Leaf_0035(void *);
s32 StageCastleGate_Math_0036(void *);
void StageCastleGate_Step_0037(void *);
void * StageCastleGate_Math_0038(void *);
void * StageCastleGate_Math_0039(void *);
void * StageCastleGate_Math_0040(void *);
void * StageCastleGate_Math_0041(void *);
void StageCastleGate_Leaf_0042(void *);
void StageCastleGate_Leaf_0043(void *);
void StageCastleGate_Leaf_0044(void *);
void StageCastleGate_Leaf_0045(void *);
void * StageCastleGate_Leaf_0046(void *);
s32 StageCastleGate_Math_0047(void);

/* src/game/stages/stage_castle_gate_beta.c */
void StageCastleGate_Math_0048(void *);
s32 StageCastleGate_Math_0049(void *, void *, void *, void *);
s32 StageCastleGate_Leaf_0050(void *, void *, void *, void *);
s32 StageCastleGate_Math_0051(void *, void *, void *);

/* src/game/stages/stage_graveyard.c */
void StageGraveyard_Math_0001(void *);
void * StageGraveyard_Leaf_0002(void *);
void * StageGraveyard_Leaf_0003(void *);
void StageGraveyard_Math_0004(void *);
void StageGraveyard_Leaf_0005(void *);
void * StageGraveyard_Leaf_0006(void *);
s32 StageGraveyard_Step_0007(void *);
void * StageGraveyard_Leaf_0008(void *);
void StageGraveyard_Step_0009(void *);
void StageGraveyard_Step_0010(void *);
void StageGraveyard_Step_0011(void *);
void StageGraveyard_Step_0012(void *);
void * StageGraveyard_Leaf_0013(void *);
void StageGraveyard_Math_0014(void *);
void StageGraveyard_Step_0015(void *);

/* src/game/stages/stage_rose_garden_core.c */
void * StageRoseGarden_Leaf_0001(void *);
void * StageRoseGarden_Step_0002(void *);
void StageRoseGarden_Leaf_0003(void *);
void * StageRoseGarden_Leaf_0004(void *);
void * StageRoseGarden_Math_0005(void *);
void StageRoseGarden_Step_0006(void *);
void StageRoseGarden_Step_0007(void *);
void StageRoseGarden_Leaf_0008(void *);
void StageRoseGarden_Leaf_0009(void *);
void StageRoseGarden_Leaf_0010(void *);
void StageRoseGarden_Leaf_0011(void *);
void StageRoseGarden_Leaf_0012(void *);
void * StageRoseGarden_Leaf_0013(void *);
void StageRoseGarden_Step_0014(void *);
void StageRoseGarden_Leaf_0015(void *);
void * StageRoseGarden_Leaf_0016(void *);
void * StageRoseGarden_Step_0017(void *);
void StageRoseGarden_Step_0018(void *);
void * StageRoseGarden_Leaf_0019(void *);
s32 StageRoseGarden_Step_0020(void *);
void * StageRoseGarden_Leaf_0021(void *);
void StageRoseGarden_Leaf_0022(void *);
void StageRoseGarden_Leaf_0023(void *);
void StageRoseGarden_Leaf_0024(void *);
void StageRoseGarden_Leaf_0025(void *);
void * StageRoseGarden_Leaf_0026(void *);

/* src/game/stages/stage_rose_garden_alpha.c */
void StageRoseGarden_Math_0027(void *);
void * StageRoseGarden_Leaf_0028(void *);
void StageRoseGarden_Leaf_0029(void *);
void StageRoseGarden_Leaf_0030(void *);
void StageRoseGarden_Leaf_0031(void *);
void StageRoseGarden_Leaf_0032(void *);
void StageRoseGarden_Leaf_0033(void *);

/* src/game/stages/stage_villa_mirror_core.c */
void * StageVillaMirror_Leaf_0001(void *);
void StageVillaMirror_Math_0002(void *);
void * StageVillaMirror_Leaf_0003(void *);
void StageVillaMirror_Leaf_0004(void *);
void StageVillaMirror_Leaf_0005(void *);
void StageVillaMirror_Leaf_0006(void *);
s32 StageVillaMirror_Leaf_0007(void *);
void * StageVillaMirror_Leaf_0008(void *);
s32 StageVillaMirror_Step_0009(void *);
void StageVillaMirror_Leaf_0010(s32);
void * StageVillaMirror_Leaf_0011(void *);
void StageVillaMirror_Step_0012(void *);
void StageVillaMirror_Leaf_0013(void *);
void StageVillaMirror_Leaf_0014(void *);
s32 StageVillaMirror_Step_0015(void *);
void * StageVillaMirror_Leaf_0016(void *);
void StageVillaMirror_Leaf_0017(void *);
void StageVillaMirror_Math_0018(void *);
void * StageVillaMirror_Leaf_0019(void *);
void StageVillaMirror_Leaf_0020(void *);
void StageVillaMirror_Leaf_0021(void *);
void StageVillaMirror_Leaf_0022(s32);
s32 StageVillaMirror_Leaf_0023(void *);
void * StageVillaMirror_Leaf_0024(void *);
void StageVillaMirror_Leaf_0025(void *);
void StageVillaMirror_Leaf_0026(void *);

/* src/game/stages/stage_villa_mirror_alpha.c */
void * StageVillaMirror_Leaf_0027(void *);
void StageVillaMirror_Leaf_0028(void *);
void StageVillaMirror_Math_0029(void *);
void StageVillaMirror_Leaf_0030(void *);
void StageVillaMirror_Math_0031(void *);
s32 StageVillaMirror_Math_0032(void *);
void StageVillaMirror_Step_0033(void *);
void * StageVillaMirror_Leaf_0034(void *);
void StageVillaMirror_Leaf_0035(void *);
s32 StageVillaMirror_Step_0036(void *);
void StageVillaMirror_Step_0037(void *);
void * StageVillaMirror_Leaf_0038(void *);
s32 StageVillaMirror_Step_0039(void *);
void * StageVillaMirror_Leaf_0040(void *);
void StageVillaMirror_Leaf_0041(void *);
void StageVillaMirror_Leaf_0042(void *);
void StageVillaMirror_Leaf_0043(void *);
void StageVillaMirror_Leaf_0044(void *);
void * StageVillaMirror_Leaf_0045(void *);
void StageVillaMirror_Math_0046(void *);
void * StageVillaMirror_Math_0047(void *);
void StageVillaMirror_Leaf_0048(void *);
void StageVillaMirror_Leaf_0049(void *);
void StageVillaMirror_Leaf_0050(void *);
void StageVillaMirror_Leaf_0051(void *);
void StageVillaMirror_Leaf_0052(void *);

/* src/game/stages/stage_villa_mirror_beta.c */
void * StageVillaMirror_Leaf_0053(void *);
void StageVillaMirror_Step_0054(void *);
s32 StageVillaMirror_Step_0055(void *);
void StageVillaMirror_Leaf_0056(void *, void *, void *);
void StageVillaMirror_Leaf_0057(void *, void *, void *);
void StageVillaMirror_Math_0058(void *, void *, void *);
void * StageVillaMirror_Step_0059(void *, void *);
s32 StageVillaMirror_Step_0060(void *, void *);
void * StageVillaMirror_Step_0061(void *);
void * StageVillaMirror_Math_0062(void *);
void * StageVillaMirror_Step_0063(void *);
void StageVillaMirror_Step_0064(void *);
void * StageVillaMirror_Step_0065(void *);
s32 StageVillaMirror_Step_0066(void *, void *);
void * StageVillaMirror_Step_0067(void *);
void StageVillaMirror_Leaf_0068(void);
s32 StageVillaMirror_Step_0069(void *, void *, void *);

/* src/game/stages/stage_crest_hall_core.c */
void * StageCrestHall_Leaf_0001(void *);
void * StageCrestHall_Step_0002(void *);
void StageCrestHall_Step_0003(void *);
s32 StageCrestHall_Step_0004(void *);
void StageCrestHall_Leaf_0005(void *);
void StageCrestHall_Leaf_0006(void *);
void * StageCrestHall_Leaf_0007(void *);
s32 StageCrestHall_Step_0008(void *);
void * StageCrestHall_Leaf_0009(void *);
void StageCrestHall_Step_0010(void *);
void StageCrestHall_Step_0011(void *);
void StageCrestHall_Step_0012(void *);
void StageCrestHall_Step_0013(void *);
s32 StageCrestHall_Leaf_0014(void);
s32 StageCrestHall_Leaf_0015(s32);
s32 StageCrestHall_Leaf_0016(s32);
s32 StageCrestHall_Leaf_0017(s32);
s32 StageCrestHall_Leaf_0018(s32);
s32 StageCrestHall_Leaf_0019(s32);
s32 StageCrestHall_Step_0020(void *);
s32 StageCrestHall_Step_0021(void *);
s32 StageCrestHall_Step_0022(void *);
s32 StageCrestHall_Step_0023(void *);
s32 StageCrestHall_Step_0024(void *);
void * StageCrestHall_Math_0025(void *, void *, void *, void *);
s32 StageCrestHall_Leaf_0026(void *, void *, void *);

/* src/game/stages/stage_crest_hall_alpha.c */
void StageCrestHall_Leaf_0027(s32, s32, s32, s32);
void StageCrestHall_Leaf_0028(s32, s32, s32, s32);
void StageCrestHall_Leaf_0029(void);
void StageCrestHall_Step_0030(void *, void *, s16);
s16 StageCrestHall_Step_0031(void *, s16, s16);
s16 StageCrestHall_Step_0032(s16, s16);
s16 StageCrestHall_Step_0033(s16, s16);
void StageCrestHall_Math_0034(s16, s16, s16, s16, void *, void *, void *);
void StageCrestHall_Math_0035(s16, s16, s16, s16, void *, void *, void *);
void StageCrestHall_Math_0036(void *, s32, void *, s32, void *, s32, s32, s32);
s32 StageCrestHall_Math_0037(void *, s16, s16, s16, s16, void *, s32, void *, void *, void *);
s32 StageCrestHall_Math_0038(void *, s16, s16, s16, s16, s16, void *, void *, void *, void *, void *);
void * StageCrestHall_Math_0039(void *, void *, void *);
s32 StageCrestHall_Step_0040(void);
s32 StageCrestHall_Math_0041(void *);
void StageCrestHall_Leaf_0042(s32);
void StageCrestHall_Step_0043(void *, void *, void *);

/* src/game/stages/stage_crest_hall_beta.c */
void StageCrestHall_Math_0044(void *);

/* src/game/stages/stage_gondola_core.c */
void * StageGondola_Leaf_0001(void *);
void * StageGondola_Leaf_0002(void *);
void StageGondola_Math_0003(void *);
void * StageGondola_Math_0004(void *);
void StageGondola_Math_0005(void *);
void StageGondola_Math_0006(void *);
void StageGondola_Step_0007(void *);
s32 StageGondola_Leaf_0008(void *, void *);
s32 StageGondola_Math_0009(void *);
s32 StageGondola_Step_0010(void *, void *);
s32 StageGondola_Step_0011(void *);
void * StageGondola_Leaf_0012(void *);
void StageGondola_Math_0013(void *);
void StageGondola_Math_0014(void *);
s32 StageGondola_Math_0015(void *, void *);
s32 StageGondola_Step_0016(void *);
void * StageGondola_Leaf_0017(void *);
void StageGondola_Math_0018(void *);
s32 StageGondola_Leaf_0019(void *, void *);
void * StageGondola_Step_0020(void *);
void StageGondola_Leaf_0021(void *);
void StageGondola_Leaf_0022(void *);
s32 StageGondola_Leaf_0023(void *);
void StageGondola_Leaf_0024(void *);
s32 StageGondola_Leaf_0025(void *);
s32 StageGondola_Step_0026(void *);

/* src/game/stages/stage_gondola_alpha.c */
void StageGondola_Step_0027(void *, s32, u16);
void StageGondola_Leaf_0028(void *, f32);
void StageGondola_Leaf_0029(void *, void *, f32);
void StageGondola_Leaf_0030(void *, void *, f32);
void StageGondola_Step_0031(void *, s32, void *, f32);
void StageGondola_Step_0032(void *, s32, void *, s32, s32);
void * StageGondola_Leaf_0033(void *, void *, s32);
s32 StageGondola_Leaf_0034(void *, void *, s32);
s32 StageGondola_Step_0035(void *);
s32 StageGondola_Leaf_0036(void *, void *, s32);
s32 StageGondola_Leaf_0037(void *, void *, s32);
s32 StageGondola_Step_0038(void *);
void * StageGondola_Math_0039(void *, void *);
void StageGondola_Math_0040(void *, void *, u16);
s32 StageGondola_Step_0041(void *);
s32 StageGondola_Step_0042(void *);
void * StageGondola_Leaf_0043(void *);
void * StageGondola_Leaf_0044(void *);
void * StageGondola_Leaf_0045(void *);
void * StageGondola_Leaf_0046(void *);
void * StageGondola_Leaf_0047(void *);
void StageGondola_Leaf_0048(void);
void StageGondola_Leaf_0049(void *);
void StageGondola_Leaf_0050(void *);
void StageGondola_Leaf_0051(void);
void StageGondola_Leaf_0052(void *);

/* src/game/stages/stage_gondola_beta.c */
void StageGondola_Leaf_0053(void *);
void StageGondola_Leaf_0054(void);
s32 StageGondola_Leaf_0055(s32);
s32 StageGondola_Leaf_0056(s32);
s32 StageGondola_Leaf_0057(s32);

/* src/game/stages/stage_waterfall.c */
void * StageWaterfall_Leaf_0001(void *);
void * StageWaterfall_Step_0002(void *);
void StageWaterfall_Math_0003(void *);
void StageWaterfall_Step_0004(void *);
s32 StageWaterfall_Leaf_0005(void *);
s32 StageWaterfall_Leaf_0006(void *, void *, s32);
void * StageWaterfall_Leaf_0007(void *);
s32 StageWaterfall_Leaf_0008(s32);

/* src/game/stages/stage_crystal_cavern_core.c */
void * StageCrystalCavern_Leaf_0001(void *);
void StageCrystalCavern_Math_0002(void *);
void StageCrystalCavern_Math_0003(void *);
void StageCrystalCavern_Leaf_0004(void *);
void * StageCrystalCavern_Leaf_0005(void *);
void StageCrystalCavern_Step_0006(void *);
void StageCrystalCavern_Step_0007(void *);
s32 StageCrystalCavern_Leaf_0008(void *);
void StageCrystalCavern_Math_0009(void *);
void StageCrystalCavern_Leaf_0010(void *);
void * StageCrystalCavern_Leaf_0011(void *);
void StageCrystalCavern_Step_0012(void *);
void * StageCrystalCavern_Step_0013(void *);
void StageCrystalCavern_Step_0014(void *);
s32 StageCrystalCavern_Step_0015(void *);
void * StageCrystalCavern_Leaf_0016(void *);
void StageCrystalCavern_Math_0017(void *);
void * StageCrystalCavern_Step_0018(void *);
void StageCrystalCavern_Leaf_0019(void *);
s32 StageCrystalCavern_Leaf_0020(void *);
s32 StageCrystalCavern_Math_0021(void);
void StageCrystalCavern_Math_0022(void *);
s32 StageCrystalCavern_Math_0023(void);
void StageCrystalCavern_Math_0024(void *);
s32 StageCrystalCavern_Math_0025(void);

/* src/game/stages/stage_crystal_cavern_alpha.c */
void StageCrystalCavern_Math_0026(void *);

/* src/game/stages/stage_tower_alcove_core.c */
void * StageTowerAlcove_Leaf_0001(void *);
void * StageTowerAlcove_Step_0002(void *);
void * StageTowerAlcove_Leaf_0003(void *);
void StageTowerAlcove_Leaf_0004(void *);
void StageTowerAlcove_Leaf_0005(void *);
void StageTowerAlcove_Leaf_0006(s32);
void StageTowerAlcove_Leaf_0007(void *);
void StageTowerAlcove_Leaf_0008(void *);
void * StageTowerAlcove_Leaf_0009(void *);
void * StageTowerAlcove_Math_0010(void *);
void * StageTowerAlcove_Step_0011(void *);
void StageTowerAlcove_Leaf_0012(void *);
void StageTowerAlcove_Step_0013(void *);
void StageTowerAlcove_Leaf_0014(s32);
void StageTowerAlcove_Leaf_0015(void *);
void * StageTowerAlcove_Step_0016(s16, s32, s32);
void * StageTowerAlcove_Leaf_0017(void *);
void * StageTowerAlcove_Math_0018(void *);
void * StageTowerAlcove_Leaf_0019(void *);
void StageTowerAlcove_Leaf_0020(void *);
void StageTowerAlcove_Leaf_0021(void *);
void StageTowerAlcove_Leaf_0022(s32);
void StageTowerAlcove_Leaf_0023(void *);
void * StageTowerAlcove_Leaf_0024(void *);
void * StageTowerAlcove_Math_0025(void *);
void * StageTowerAlcove_Leaf_0026(void *);

/* src/game/stages/stage_tower_alcove_alpha.c */
void StageTowerAlcove_Leaf_0027(void *);
void * StageTowerAlcove_Leaf_0028(void *);
void * StageTowerAlcove_Math_0029(void *);
void * StageTowerAlcove_Math_0030(void *);
void StageTowerAlcove_Leaf_0031(void *);
void StageTowerAlcove_Leaf_0032(void *);
void StageTowerAlcove_Leaf_0033(void *);
void StageTowerAlcove_Leaf_0034(void *);
void StageTowerAlcove_Leaf_0035(void *);
void StageTowerAlcove_Leaf_0036(void *);
s32 StageTowerAlcove_Leaf_0037(void *, void *);
f32 StageTowerAlcove_Leaf_0038(void *, void *);
s32 StageTowerAlcove_Step_0039(void *);
void * StageTowerAlcove_Leaf_0040(void *);
void * StageTowerAlcove_Step_0041(void *);
void * StageTowerAlcove_Leaf_0042(void *);
void StageTowerAlcove_Leaf_0043(void *);
s32 StageTowerAlcove_Leaf_0044(void *);
void StageTowerAlcove_Leaf_0045(void *);
void StageTowerAlcove_Leaf_0046(void *);
void StageTowerAlcove_Leaf_0047(void *);
void StageTowerAlcove_Leaf_0048(void *);
void StageTowerAlcove_Leaf_0049(void *);
s32 StageTowerAlcove_Step_0050(void *);
s32 StageTowerAlcove_Leaf_0051(void *);

/* src/game/stages/stage_tower_corridor_core.c */
void * StageTowerCorridor_Leaf_0001(void *);
void * StageTowerCorridor_Step_0002(void *);
void * StageTowerCorridor_Leaf_0003(void *);
void StageTowerCorridor_Leaf_0004(void *);
void StageTowerCorridor_Leaf_0005(void *);
void StageTowerCorridor_Leaf_0006(void *);
s32 StageTowerCorridor_Leaf_0007(void *, void *);
s32 StageTowerCorridor_Step_0008(void *);
void * StageTowerCorridor_Leaf_0009(void *);
void * StageTowerCorridor_Math_0010(void *);
void * StageTowerCorridor_Leaf_0011(void *);
void StageTowerCorridor_Leaf_0012(void *);
void StageTowerCorridor_Leaf_0013(void *);
void StageTowerCorridor_Leaf_0014(void *);
void StageTowerCorridor_Leaf_0015(void *);
s32 StageTowerCorridor_Leaf_0016(void *);
void StageTowerCorridor_Leaf_0017(void *);
s32 StageTowerCorridor_Leaf_0018(void *, void *);
s32 StageTowerCorridor_Step_0019(void *);
void * StageTowerCorridor_Leaf_0020(void *);
void * StageTowerCorridor_Math_0021(void *);
void * StageTowerCorridor_Leaf_0022(void *);
void StageTowerCorridor_Leaf_0023(void *);
void StageTowerCorridor_Leaf_0024(void *);
void StageTowerCorridor_Leaf_0025(void *);
void StageTowerCorridor_Math_0026(void *);

/* src/game/stages/stage_tower_corridor_alpha.c */
void StageTowerCorridor_Leaf_0027(void *);
s32 StageTowerCorridor_Leaf_0028(void *, void *);
s32 StageTowerCorridor_Step_0029(void *);
void StageTowerCorridor_Leaf_0030(void *);
void StageTowerCorridor_Step_0031(void *);
void StageTowerCorridor_Leaf_0032(void *);
void StageTowerCorridor_Step_0033(void *);
void StageTowerCorridor_Leaf_0034(void *);
void StageTowerCorridor_Math_0035(void *);
void StageTowerCorridor_Leaf_0036(s32);
void StageTowerCorridor_Leaf_0037(void *);
void StageTowerCorridor_Leaf_0038(void *);
void * StageTowerCorridor_Leaf_0039(void *, s32);

/* src/game/stages/stage_crumbling_wall.c */
void * StageCrumblingWall_Leaf_0001(void *);
void StageCrumblingWall_Step_0002(void *);
void StageCrumblingWall_Leaf_0003(void *);
s32 StageCrumblingWall_Step_0004(void *);
void * StageCrumblingWall_Leaf_0005(void *);
void StageCrumblingWall_Step_0006(void *);
void StageCrumblingWall_Math_0007(void *);
s16 StageCrumblingWall_Leaf_0008(void *, f32, f32);
s32 StageCrumblingWall_Math_0009(void *, void *);

/* src/game/stages/stage_bridge_span.c */
void * StageBridgeSpan_Leaf_0001(void *);
void * StageBridgeSpan_Math_0002(void *);
void * StageBridgeSpan_Leaf_0003(void *);
void StageBridgeSpan_Step_0004(s32, u16);
void StageBridgeSpan_Step_0005(void);
s32 StageBridgeSpan_Step_0006(void *);
s32 StageBridgeSpan_Step_0007(void *, void *);
void StageBridgeSpan_Step_0008(void *);
void * StageBridgeSpan_Leaf_0009(void *);
void * StageBridgeSpan_Leaf_0010(void *);
s32 StageBridgeSpan_Leaf_0011(void *);
void StageBridgeSpan_Leaf_0012(void *);
void StageBridgeSpan_Leaf_0013(void *);
void StageBridgeSpan_Leaf_0014(void *);
void StageBridgeSpan_Leaf_0015(void *);
f32 StageBridgeSpan_Leaf_0016(void *);
void StageBridgeSpan_Math_0017(void *);
void StageBridgeSpan_Math_0018(void *);

/* src/game/stages/stage_trap_chamber.c */
void * StageTrapChamber_Leaf_0001(void *);
void * StageTrapChamber_Step_0002(void *);
void * StageTrapChamber_Leaf_0003(void *);
void StageTrapChamber_Leaf_0004(void *);
void StageTrapChamber_Math_0005(void *);
void StageTrapChamber_Leaf_0006(void *);
void StageTrapChamber_Math_0007(void *, void *, void *, void *, u16);

/* src/game/stages/stage_upper_alcove.c */
void * StageUpperAlcove_Leaf_0001(void *);
void StageUpperAlcove_Step_0002(void *);
void StageUpperAlcove_Step_0003(void *);
s32 StageUpperAlcove_Step_0004(void *);
void * StageUpperAlcove_Leaf_0005(void *);
void * StageUpperAlcove_Step_0006(void *);
void StageUpperAlcove_Step_0007(void *);
s32 StageUpperAlcove_Math_0008(void *);

/* src/game/stages/stage_art_tower_core.c */
void * StageArtTower_Leaf_0001(void *);
void StageArtTower_Step_0002(void *);
void * StageArtTower_Step_0003(void *);
void StageArtTower_Leaf_0004(void *);
void StageArtTower_Math_0005(void *);
void StageArtTower_Leaf_0006(void *);
void * StageArtTower_Leaf_0007(void *);
s32 StageArtTower_Leaf_0008(void *);
s32 StageArtTower_Leaf_0009(void *);
void * StageArtTower_Leaf_0010(void *);
void * StageArtTower_Leaf_0011(void *);
void StageArtTower_Math_0012(void *);
void * StageArtTower_Leaf_0013(void *);
void StageArtTower_Leaf_0014(void *);
void StageArtTower_Leaf_0015(void *, void *, void *, s32);
void * StageArtTower_Leaf_0016(void *);
void * StageArtTower_Leaf_0017(void *);
void * StageArtTower_Step_0018(void *);
void * StageArtTower_Step_0019(void *);
void StageArtTower_Step_0020(void *);
void StageArtTower_Step_0021(void *);
void StageArtTower_Leaf_0022(void *);
void StageArtTower_Leaf_0023(void *);
void StageArtTower_Leaf_0024(void *);
s32 StageArtTower_Step_0025(void *, void *);
void StageArtTower_Step_0026(void *);

/* src/game/stages/stage_art_tower_alpha.c */
void * StageArtTower_Leaf_0027(void *);
void StageArtTower_Math_0028(void *);
void * StageArtTower_Step_0029(void *);
void * StageArtTower_Leaf_0030(void *);
void StageArtTower_Leaf_0031(void *);
void StageArtTower_Leaf_0032(void *, s32, void *);
void StageArtTower_Leaf_0033(void *);
void StageArtTower_Leaf_0034(void *);
void StageArtTower_Leaf_0035(void *);
void * StageArtTower_Leaf_0036(void *);
s32 StageArtTower_Step_0037(void *, void *);
s32 StageArtTower_Step_0038(void *);
void StageArtTower_Leaf_0039(void *);
void StageArtTower_Leaf_0040(void);
void StageArtTower_Leaf_0041(void);
void StageArtTower_Leaf_0042(void);
void StageArtTower_Leaf_0043(void);

/* src/game/stages/stage_science_wing_core.c */
void * StageScienceWing_Leaf_0001(void *);
void StageScienceWing_Step_0002(void *);
void * StageScienceWing_Step_0003(void *);
void StageScienceWing_Leaf_0004(void *);
void StageScienceWing_Math_0005(void *);
void StageScienceWing_Leaf_0006(void *);
void * StageScienceWing_Leaf_0007(void *);
s32 StageScienceWing_Leaf_0008(void *);
s32 StageScienceWing_Leaf_0009(void *);
void * StageScienceWing_Leaf_0010(void *);
void * StageScienceWing_Leaf_0011(void *);
void StageScienceWing_Math_0012(void *);
void * StageScienceWing_Leaf_0013(void *);
void StageScienceWing_Leaf_0014(void *);
void StageScienceWing_Leaf_0015(void *, void *, void *, s32);
void * StageScienceWing_Leaf_0016(void *);
void StageScienceWing_Step_0017(void *);
void StageScienceWing_Step_0018(void *);
void * StageScienceWing_Step_0019(void *);
void StageScienceWing_Leaf_0020(void *);
void StageScienceWing_Math_0021(void *, f32);
void StageScienceWing_Leaf_0022(void *);
s32 StageScienceWing_Step_0023(void *, void *);
s32 StageScienceWing_Step_0024(void *);
void * StageScienceWing_Leaf_0025(void *);
void StageScienceWing_Step_0026(void *);

/* src/game/stages/stage_science_wing_alpha.c */
void * StageScienceWing_Step_0027(void *);
void StageScienceWing_Leaf_0028(void *);
void StageScienceWing_Leaf_0029(void *);
void StageScienceWing_Leaf_0030(void *);
s32 StageScienceWing_Math_0031(void *);
s32 StageScienceWing_Step_0032(void *);
void * StageScienceWing_Leaf_0033(void *);
void StageScienceWing_Step_0034(void *);
void * StageScienceWing_Step_0035(void *);
void StageScienceWing_Leaf_0036(void *);
void * StageScienceWing_Leaf_0037(void *);
void StageScienceWing_Math_0038(void *);
void StageScienceWing_Math_0039(void *);
void * StageScienceWing_Leaf_0040(void *);
s32 StageScienceWing_Leaf_0041(void *);
s32 StageScienceWing_Leaf_0042(void *);
s32 StageScienceWing_Leaf_0043(void *);

/* src/game/stages/stage_crate_warehouse_core.c */
void * StageCrateWarehouse_Leaf_0001(void *);
void StageCrateWarehouse_Step_0002(void *);
void * StageCrateWarehouse_Math_0003(void *);
void StageCrateWarehouse_Leaf_0004(void *, f32);
void StageCrateWarehouse_Leaf_0005(void *);
void StageCrateWarehouse_Leaf_0006(void *);
s32 StageCrateWarehouse_Step_0007(void *, void *);
s32 StageCrateWarehouse_Step_0008(void *);
void * StageCrateWarehouse_Leaf_0009(void *);
void StageCrateWarehouse_Step_0010(void *);
void * StageCrateWarehouse_Math_0011(void *);
void StageCrateWarehouse_Leaf_0012(void *);
void StageCrateWarehouse_Leaf_0013(void *);
s32 StageCrateWarehouse_Step_0014(void *);
void * StageCrateWarehouse_Leaf_0015(void *);
void StageCrateWarehouse_Math_0016(void *);
void * StageCrateWarehouse_Math_0017(void *);
void StageCrateWarehouse_Leaf_0018(void *);
void StageCrateWarehouse_Math_0019(void *);
void StageCrateWarehouse_Leaf_0020(void);
void * StageCrateWarehouse_Leaf_0021(void *);
void StageCrateWarehouse_Leaf_0022(void *);
void * StageCrateWarehouse_Leaf_0023(void *);
void StageCrateWarehouse_Leaf_0024(void *);
void StageCrateWarehouse_Math_0025(void *);
void StageCrateWarehouse_Leaf_0026(void *);

/* src/game/stages/stage_crate_warehouse_alpha.c */
void * StageCrateWarehouse_Leaf_0027(void *);
void * StageCrateWarehouse_Leaf_0028(void *);
void * StageCrateWarehouse_Math_0029(void *, void *);
void * StageCrateWarehouse_Leaf_0030(void *);
void StageCrateWarehouse_Step_0031(void *);
void * StageCrateWarehouse_Math_0032(void *);
void StageCrateWarehouse_Math_0033(void *);
void * StageCrateWarehouse_Leaf_0034(void *);
void StageCrateWarehouse_Leaf_0035(void *);
void StageCrateWarehouse_Leaf_0036(void *);
void * StageCrateWarehouse_Leaf_0037(void *);
void StageCrateWarehouse_Leaf_0038(void *);
void * StageCrateWarehouse_Leaf_0039(void *);
void StageCrateWarehouse_Leaf_0040(void *);
s32 StageCrateWarehouse_Step_0041(void *, void *);
s32 StageCrateWarehouse_Step_0042(void *);
void * StageCrateWarehouse_Leaf_0043(void *);
void * StageCrateWarehouse_Leaf_0044(void *);
void StageCrateWarehouse_Step_0045(void *);
void StageCrateWarehouse_Math_0046(void *);
void StageCrateWarehouse_Step_0047(void);
s32 StageCrateWarehouse_Step_0048(void);
void StageCrateWarehouse_Math_0049(void *);

/* src/game/stages/stage_destruct_wall_core.c */
void * StageDestructWall_Leaf_0001(void *);
void StageDestructWall_Step_0002(void *);
void StageDestructWall_Step_0003(void *);
s32 StageDestructWall_Step_0004(void *);
void StageDestructWall_Step_0005(void);
void StageDestructWall_Step_0006(void);
s32 StageDestructWall_Leaf_0007(s32);
s32 StageDestructWall_Leaf_0008(s32);
s32 StageDestructWall_Step_0009(void);
void StageDestructWall_Step_0010(void *);
void StageDestructWall_Math_0011(void *, void *);
void StageDestructWall_Leaf_0012(void);
void StageDestructWall_Math_0013(void *, void *, void *);
void StageDestructWall_Step_0014(void *);
void StageDestructWall_Leaf_0015(void);
void StageDestructWall_Step_0016(void *);
void StageDestructWall_Step_0017(s32);
void StageDestructWall_Step_0018(void);
void StageDestructWall_Math_0019(void);
s32 StageDestructWall_Step_0020(void *);
void StageDestructWall_Math_0021(void *);
void StageDestructWall_Math_0022(void *);
void StageDestructWall_Step_0023(void *);
void StageDestructWall_Step_0024(void *);
s32 StageDestructWall_Math_0025(void *);
void StageDestructWall_Step_0026(s32);

/* src/game/stages/stage_destruct_wall_alpha.c */
void StageDestructWall_Leaf_0027(s32);

/* src/game/stages/stage_final_stairway_core.c */
void * StageFinalStairway_Leaf_0001(void *);
void * StageFinalStairway_Math_0002(void *);
void StageFinalStairway_Leaf_0003(void *);
void * StageFinalStairway_Leaf_0004(void *);
void * StageFinalStairway_Step_0005(void *);
void * StageFinalStairway_Leaf_0006(void *);
void StageFinalStairway_Step_0007(void *);
s32 StageFinalStairway_Leaf_0008(void *);
void StageFinalStairway_Math_0009(void *);
void StageFinalStairway_Leaf_0010(void *);
void StageFinalStairway_Leaf_0011(void *);
s32 StageFinalStairway_Step_0012(void *);
s32 StageFinalStairway_Leaf_0013(void *, void *);
void * StageFinalStairway_Leaf_0014(void *);
void * StageFinalStairway_Step_0015(void *);
void * StageFinalStairway_Leaf_0016(void *);
void StageFinalStairway_Step_0017(void *);
void StageFinalStairway_Step_0018(void *);
void StageFinalStairway_Leaf_0019(void *);
void StageFinalStairway_Leaf_0020(s32);
void StageFinalStairway_Step_0021(void *);
void StageFinalStairway_Leaf_0022(void *);
s32 StageFinalStairway_Leaf_0023(void *);
void StageFinalStairway_Step_0024(void *);
void * StageFinalStairway_Leaf_0025(void *);
void * StageFinalStairway_Leaf_0026(void *);

/* src/game/stages/stage_final_stairway_alpha.c */
void * StageFinalStairway_Leaf_0027(void *);
void * StageFinalStairway_Leaf_0028(void *);
void * StageFinalStairway_Leaf_0029(void *);
s32 StageFinalStairway_Leaf_0030(void *);
void StageFinalStairway_Leaf_0031(void);
void StageFinalStairway_Leaf_0032(void *);
void StageFinalStairway_Leaf_0033(void *);
void StageFinalStairway_Leaf_0034(void);
void StageFinalStairway_Leaf_0035(void *);
void StageFinalStairway_Leaf_0036(void *);
void StageFinalStairway_Leaf_0037(void *);
s32 StageFinalStairway_Math_0038(void);
void StageFinalStairway_Math_0039(void *);
s32 StageFinalStairway_Math_0040(void);
void StageFinalStairway_Math_0041(void *);
void StageFinalStairway_Math_0042(s16);

/* src/game/stages/stage_final_stairway_beta.c */
void StageFinalStairway_Math_0043(void *);
f32 StageFinalStairway_Leaf_0044(f32, f32, f32, f32, s32);
s32 StageFinalStairway_Math_0045(void *, void *);
s32 StageFinalStairway_Leaf_0046(f32, f32, u32);
s32 StageFinalStairway_Step_0047(void);
s32 StageFinalStairway_Step_0048(void);

/* src/game/stages/stage_final_stairway_gamma.c */
void StageFinalStairway_Math_0049(void *);

/* src/game/stages/stage_coffin_crypt.c */
void * StageCoffinCrypt_Leaf_0001(void *);
void StageCoffinCrypt_Math_0002(void *);
void * StageCoffinCrypt_Step_0003(void *);
void StageCoffinCrypt_Leaf_0004(void *);
void StageCoffinCrypt_Leaf_0005(void *);
void StageCoffinCrypt_Leaf_0006(void *);
void StageCoffinCrypt_Math_0007(void *);
void StageCoffinCrypt_Leaf_0008(void *);
void StageCoffinCrypt_Math_0009(void *);
void StageCoffinCrypt_Leaf_0010(void *);
s32 StageCoffinCrypt_Step_0011(void *);

/* src/game/stages/stage_dummy_crypt.c */
void StageDummyCrypt_Leaf_0001(s32);

/* src/game/stages/stage_clock_gear.c */
void * StageClockGear_Leaf_0001(void *);
void * StageClockGear_Math_0002(void *);
s32 StageClockGear_Math_0003(void *);
s32 StageClockGear_Step_0004(void *, void *);
s32 StageClockGear_Step_0005(void *, void *);
void StageClockGear_Step_0006(void *);
void * StageClockGear_Leaf_0007(void *);
void StageClockGear_Step_0008(void *);
void StageClockGear_Step_0009(void *);
s32 StageClockGear_Leaf_0010(void *);
void StageClockGear_Leaf_0011(void *);
void * StageClockGear_Leaf_0012(void *);
void StageClockGear_Step_0013(void *);
void * StageClockGear_Math_0014(void *);
void StageClockGear_Leaf_0015(void *);
void StageClockGear_Leaf_0016(void *);
void StageClockGear_Leaf_0017(void *);
s32 StageClockGear_Step_0018(void *, void *);
s32 StageClockGear_Step_0019(void *);
void * StageClockGear_Leaf_0020(void *);
void StageClockGear_Step_0021(void *);
void StageClockGear_Step_0022(void *);
void StageClockGear_Step_0023(void *);
void StageClockGear_Step_0024(u16);
s32 StageClockGear_Leaf_0025(s32);

/* src/game/stages/stage_maze_garden.c */
void * StageMazeGarden_Leaf_0001(void *);
void StageMazeGarden_Math_0002(void *);
s32 StageMazeGarden_Leaf_0003(void *);
void StageMazeGarden_Leaf_0004(void *);
void StageMazeGarden_Math_0005(void);
s32 StageMazeGarden_Math_0006(void *);

/* src/game/stages/stage_bell_alcove.c */
void * StageBellAlcove_Leaf_0001(void *);
void * StageBellAlcove_Step_0002(void *);
void * StageBellAlcove_Leaf_0003(void *);
void StageBellAlcove_Leaf_0004(void *);

/* src/game/stages/stage_dracula_coffin_core.c */
void * StageDraculaCoffin_Leaf_0001(void *);
void * StageDraculaCoffin_Math_0002(void *);
void * StageDraculaCoffin_Leaf_0003(void *);
void StageDraculaCoffin_Leaf_0004(void *);
void StageDraculaCoffin_Leaf_0005(void *);
void StageDraculaCoffin_Leaf_0006(void *);
void StageDraculaCoffin_Leaf_0007(void *);
void StageDraculaCoffin_Leaf_0008(s32);
void StageDraculaCoffin_Leaf_0009(void *);
s32 StageDraculaCoffin_Step_0010(void *);
void * StageDraculaCoffin_Leaf_0011(void *);
void StageDraculaCoffin_Leaf_0012(void *);
void StageDraculaCoffin_Math_0013(void *);
s32 StageDraculaCoffin_Leaf_0014(void *);
void StageDraculaCoffin_Leaf_0015(void *);
s32 StageDraculaCoffin_Leaf_0016(void *);
s32 StageDraculaCoffin_Step_0017(void *);
void * StageDraculaCoffin_Leaf_0018(void *);
void StageDraculaCoffin_Step_0019(s16);
s32 StageDraculaCoffin_Step_0020(void);

/* src/game/stages/stage_dracula_coffin_alpha.c */
void StageDraculaCoffin_Math_0021(void *);
s32 StageDraculaCoffin_Leaf_0022(void *, void *);
s32 StageDraculaCoffin_Step_0023(void *, void *);

/* src/game/stages/stage_boss_camera.c */
void StageBossCamera_Leaf_0001(s32);
s32 StageBossCamera_Math_0002(void);
void StageBossCamera_Math_0003(void *);

/* src/game/stages/stage_catacomb_hall.c */
void * StageCatacombHall_Leaf_0001(void *);
void StageCatacombHall_Math_0002(void *);
void * StageCatacombHall_Leaf_0003(void *);
void StageCatacombHall_Leaf_0004(void *);
void StageCatacombHall_Leaf_0005(void *);
void StageCatacombHall_Leaf_0006(void *);
void StageCatacombHall_Leaf_0007(s32);
void * StageCatacombHall_Leaf_0008(void *);
void StageCatacombHall_Math_0009(void *);
void StageCatacombHall_Leaf_0010(void *);
void StageCatacombHall_Leaf_0011(s32);
void * StageCatacombHall_Leaf_0012(void *);
void StageCatacombHall_Math_0013(void *);
s32 StageCatacombHall_Leaf_0014(void *);
void * StageCatacombHall_Leaf_0015(void *);
void StageCatacombHall_Math_0016(void *);
s32 StageCatacombHall_Step_0017(void *);
s32 StageCatacombHall_Leaf_0018(void *);
void StageCatacombHall_Leaf_0019(void *);

/* src/game/stages/stage_crystal_puzzle_core.c */
void * StageCrystalPuzzle_Leaf_0001(void *);
void StageCrystalPuzzle_Math_0002(void *);
void StageCrystalPuzzle_Leaf_0003(s32);
void * StageCrystalPuzzle_Leaf_0004(void *);
void StageCrystalPuzzle_Leaf_0005(void *);
void StageCrystalPuzzle_Math_0006(void *);
void StageCrystalPuzzle_Math_0007(void *);
s32 StageCrystalPuzzle_Math_0008(void *, s32);
void * StageCrystalPuzzle_Leaf_0009(void *);
void StageCrystalPuzzle_Math_0010(void *);
void StageCrystalPuzzle_Leaf_0011(void *);
void StageCrystalPuzzle_Leaf_0012(void);
s32 StageCrystalPuzzle_Step_0013(void *);
void * StageCrystalPuzzle_Leaf_0014(void *);
void StageCrystalPuzzle_Math_0015(void *);
void StageCrystalPuzzle_Leaf_0016(void *);
void * StageCrystalPuzzle_Leaf_0017(void *);
void StageCrystalPuzzle_Leaf_0018(void *);
void StageCrystalPuzzle_Leaf_0019(void *);
void StageCrystalPuzzle_Step_0020(void *);
s32 StageCrystalPuzzle_Leaf_0021(void *);
s32 StageCrystalPuzzle_Step_0022(void *, void *);
s32 StageCrystalPuzzle_Step_0023(void *);
void * StageCrystalPuzzle_Leaf_0024(void *);
void StageCrystalPuzzle_Math_0025(void *);

/* src/game/stages/stage_crystal_puzzle_alpha.c */
void StageCrystalPuzzle_Math_0026(void *);
s32 StageCrystalPuzzle_Step_0027(void *, void *);
s32 StageCrystalPuzzle_Step_0028(void *);
void * StageCrystalPuzzle_Leaf_0029(void *);
void StageCrystalPuzzle_Leaf_0030(void *);
void StageCrystalPuzzle_Math_0031(void *);
void * StageCrystalPuzzle_Step_0032(void *);
s32 StageCrystalPuzzle_Step_0033(void *);
void StageCrystalPuzzle_Math_0034(void *);
void StageCrystalPuzzle_Math_0035(void *);
void StageCrystalPuzzle_Leaf_0036(void *);
s32 StageCrystalPuzzle_Leaf_0037(void *, void *);
s32 StageCrystalPuzzle_Leaf_0038(void *, void *, f32);
void * StageCrystalPuzzle_Leaf_0039(void *);
void StageCrystalPuzzle_Leaf_0040(void *);
void StageCrystalPuzzle_Leaf_0041(void *);
void * StageCrystalPuzzle_Leaf_0042(void *);
void StageCrystalPuzzle_Leaf_0043(void *);
void StageCrystalPuzzle_Math_0044(void *);
void StageCrystalPuzzle_Leaf_0045(void *);

/* src/game/stages/stage_crystal_puzzle_beta.c */
void StageCrystalPuzzle_Math_0046(void *);
void * StageCrystalPuzzle_Leaf_0047(void *);
void StageCrystalPuzzle_Leaf_0048(void *);
void StageCrystalPuzzle_Math_0049(void *);
s32 StageCrystalPuzzle_Math_0050(void *);
void StageCrystalPuzzle_Step_0051(void *);
void StageCrystalPuzzle_Leaf_0052(void *);
void * StageCrystalPuzzle_Leaf_0053(void);
void * StageCrystalPuzzle_Leaf_0054(void *);
void StageCrystalPuzzle_Leaf_0055(void *);
void StageCrystalPuzzle_Math_0056(void *);
void StageCrystalPuzzle_Math_0057(void *);
void StageCrystalPuzzle_Step_0058(void *);
void StageCrystalPuzzle_Leaf_0059(void *);
void StageCrystalPuzzle_Leaf_0060(void *, s32, f32);
s32 StageCrystalPuzzle_Leaf_0061(void *);
void * StageCrystalPuzzle_Leaf_0062(void *);
s32 StageCrystalPuzzle_Leaf_0063(void *, void *);
void StageCrystalPuzzle_Step_0064(void *);

/* src/game/stages/stage_state_check.c */
s32 StageStateCheck_Leaf_0001(s32);
s32 StageStateCheck_Leaf_0002(s32);
s32 StageStateCheck_Leaf_0003(s32);

/* src/game/stages/stage_lava_blade_core.c */
void * StageLavaBlade_Leaf_0001(void *);
void * StageLavaBlade_Math_0002(void *);
void * StageLavaBlade_Step_0003(void *);
void StageLavaBlade_Leaf_0004(void *);
void StageLavaBlade_Leaf_0005(void *);
void StageLavaBlade_Math_0006(void *);
void StageLavaBlade_Leaf_0007(void *);
void StageLavaBlade_Leaf_0008(void *);
void StageLavaBlade_Leaf_0009(void *);
void StageLavaBlade_Leaf_0010(void *);
s32 StageLavaBlade_Leaf_0011(void *);
void StageLavaBlade_Leaf_0012(void *);
s32 StageLavaBlade_Leaf_0013(void *);
s32 StageLavaBlade_Leaf_0014(void *);
void StageLavaBlade_Leaf_0015(void);
s32 StageLavaBlade_Leaf_0016(void *);
s32 StageLavaBlade_Leaf_0017(void *, void *);
void StageLavaBlade_Leaf_0018(void *);
void * StageLavaBlade_Leaf_0019(void *);
void * StageLavaBlade_Step_0020(void *);
void * StageLavaBlade_Step_0021(void *);
void StageLavaBlade_Leaf_0022(void *);
void StageLavaBlade_Leaf_0023(void *);
void StageLavaBlade_Math_0024(void *);
void StageLavaBlade_Math_0025(void *);
s32 StageLavaBlade_Step_0026(void *);

/* src/game/stages/stage_lava_blade_alpha.c */
void StageLavaBlade_Leaf_0027(void *);
void * StageLavaBlade_Leaf_0028(void *);

/* src/game/stages/stage_lava_pit.c */
void * StageLavaPit_Leaf_0001(void *);
void * StageLavaPit_Math_0002(void *);
void * StageLavaPit_Step_0003(void *);
void StageLavaPit_Leaf_0004(void *);
void StageLavaPit_Leaf_0005(void *);
void StageLavaPit_Leaf_0006(void *);
void StageLavaPit_Leaf_0007(void *);
void StageLavaPit_Leaf_0008(void *);
s32 StageLavaPit_Leaf_0009(void *);
void StageLavaPit_Leaf_0010(void *);
s32 StageLavaPit_Leaf_0011(void *);
s32 StageLavaPit_Leaf_0012(void *);
void StageLavaPit_Leaf_0013(void);
s32 StageLavaPit_Leaf_0014(void *);
s32 StageLavaPit_Leaf_0015(void *, void *);

/* src/game/stages/stage_castle_keep_core.c */
void * StageCastleKeep_Leaf_0001(void *);
void * StageCastleKeep_Step_0002(void *);
void * StageCastleKeep_Leaf_0003(void *);
void StageCastleKeep_Leaf_0004(void *);
void * StageCastleKeep_Leaf_0005(void *);
void * StageCastleKeep_Step_0006(void *);
void * StageCastleKeep_Leaf_0007(void *);
void StageCastleKeep_Leaf_0008(void *);
void StageCastleKeep_Leaf_0009(void *);
void * StageCastleKeep_Leaf_0010(void *);
void * StageCastleKeep_Step_0011(void *);
void * StageCastleKeep_Leaf_0012(void *);
void StageCastleKeep_Leaf_0013(void *);
void * StageCastleKeep_Leaf_0014(void *);
void * StageCastleKeep_Step_0015(void *);
void * StageCastleKeep_Leaf_0016(void *);
void StageCastleKeep_Leaf_0017(void *);
void * StageCastleKeep_Leaf_0018(void *);
void * StageCastleKeep_Math_0019(void *);
s32 StageCastleKeep_Leaf_0020(void *);
void StageCastleKeep_Leaf_0021(void *);
s32 StageCastleKeep_Leaf_0022(void *, void *);
s32 StageCastleKeep_Step_0023(void *);
void * StageCastleKeep_Leaf_0024(void *);
void * StageCastleKeep_Math_0025(void *);
void * StageCastleKeep_Leaf_0026(void *);

/* src/game/stages/stage_castle_keep_alpha.c */
void StageCastleKeep_Math_0027(void *);
void StageCastleKeep_Math_0028(void *);
void StageCastleKeep_Leaf_0029(void *);
s32 StageCastleKeep_Leaf_0030(void *);
s32 StageCastleKeep_Leaf_0031(void *);
void * StageCastleKeep_Leaf_0032(void *);
void * StageCastleKeep_Math_0033(void *);
void * StageCastleKeep_Math_0034(void *);
void StageCastleKeep_Leaf_0035(void *);
s32 StageCastleKeep_Leaf_0036(void *);
s32 StageCastleKeep_Leaf_0037(void *);
void * StageCastleKeep_Leaf_0038(void *);
void * StageCastleKeep_Math_0039(void *);
void * StageCastleKeep_Math_0040(void *);
void * StageCastleKeep_Leaf_0041(void *);
void * StageCastleKeep_Leaf_0042(void *);
void StageCastleKeep_Leaf_0043(void *);
void StageCastleKeep_Math_0044(void *);
void StageCastleKeep_Math_0045(void *);
s16 StageCastleKeep_Leaf_0046(void *, s32, s32, s32);
s32 StageCastleKeep_Leaf_0047(void *);
void StageCastleKeep_Leaf_0048(void *);
void StageCastleKeep_Leaf_0049(void *);
s32 StageCastleKeep_Leaf_0050(void *);
s32 StageCastleKeep_Leaf_0051(void *);
void * StageCastleKeep_Leaf_0052(void *);

/* src/game/stages/stage_castle_keep_beta.c */
void * StageCastleKeep_Math_0053(void *);
void * StageCastleKeep_Math_0054(void *);
void StageCastleKeep_Leaf_0055(void *);
void StageCastleKeep_Math_0056(void *);
void StageCastleKeep_Math_0057(void *);
void StageCastleKeep_Math_0058(void *);
s32 StageCastleKeep_Leaf_0059(void *);
void StageCastleKeep_Leaf_0060(void *);
void StageCastleKeep_Leaf_0061(void *);
s32 StageCastleKeep_Leaf_0062(void *);
void StageCastleKeep_Step_0063(void *);
s32 StageCastleKeep_Math_0064(void *, void *, void *);
s32 StageCastleKeep_Math_0065(void *, void *);
s32 StageCastleKeep_Leaf_0066(void *, void *, s32);
s32 StageCastleKeep_Leaf_0067(void *, void *);

/* src/game/stages/stage_castle_keep_gamma.c */
s32 StageCastleKeep_Math_0068(void *);
void * StageCastleKeep_Leaf_0069(void *);
void * StageCastleKeep_Step_0070(void *);
void StageCastleKeep_Leaf_0071(s32);
s32 StageCastleKeep_Leaf_0072(void *);
void * StageCastleKeep_Leaf_0073(s32);
void StageCastleKeep_Leaf_0074(void *);
void * StageCastleKeep_Math_0075(void *, f32, void *);
void StageCastleKeep_Leaf_0076(void *);
void StageCastleKeep_Leaf_0077(void *, f32);
void StageCastleKeep_Leaf_0078(void *);

/* src/game/stages/stage_clock_tower_core.c */
void * StageClockTower_Leaf_0001(void *);
void * StageClockTower_Step_0002(void *);
void * StageClockTower_Leaf_0003(void *);
void StageClockTower_Leaf_0004(void *);
void * StageClockTower_Leaf_0005(void *);
void * StageClockTower_Step_0006(void *);
void * StageClockTower_Leaf_0007(void *);
void StageClockTower_Leaf_0008(void *);
s32 StageClockTower_Step_0009(void *);
void * StageClockTower_Leaf_0010(void *);
void * StageClockTower_Step_0011(void *);
void * StageClockTower_Leaf_0012(void *);
void StageClockTower_Leaf_0013(void *);
void * StageClockTower_Leaf_0014(void *);
void * StageClockTower_Step_0015(void *);
void * StageClockTower_Leaf_0016(void *);
void StageClockTower_Step_0017(void *);
void StageClockTower_Leaf_0018(void *);
void StageClockTower_Leaf_0019(void *);
void StageClockTower_Leaf_0020(void *);
void StageClockTower_Leaf_0021(void *);
s32 StageClockTower_Leaf_0022(void *);
void StageClockTower_Leaf_0023(void *);
s32 StageClockTower_Step_0024(void *);
void * StageClockTower_Leaf_0025(void *);
void * StageClockTower_Step_0026(void *);

/* src/game/stages/stage_clock_tower_alpha.c */
void * StageClockTower_Leaf_0027(void *);
void StageClockTower_Math_0028(void *);
void StageClockTower_Math_0029(void *);
void StageClockTower_Leaf_0030(s32);
void StageClockTower_Leaf_0031(void *);
s32 StageClockTower_Leaf_0032(u32, u32, f32);
void * StageClockTower_Leaf_0033(void *);
void * StageClockTower_Math_0034(void *);
void * StageClockTower_Leaf_0035(void *);
void StageClockTower_Step_0036(void *);
void StageClockTower_Leaf_0037(void *);
void StageClockTower_Math_0038(void *);
void * StageClockTower_Leaf_0039(void *);
void * StageClockTower_Leaf_0040(void *);
void * StageClockTower_Math_0041(void *);
void * StageClockTower_Leaf_0042(void *);
u32 StageClockTower_Leaf_0043(void *);
void * StageClockTower_Leaf_0044(void *);
void * StageClockTower_Math_0045(void *);
void * StageClockTower_Leaf_0046(void *);
void * StageClockTower_Math_0047(void *);
void StageClockTower_Leaf_0048(void *);
void StageClockTower_Math_0049(void *);

/* src/game/stages/stage_clock_tower_beta.c */
void StageClockTower_Math_0050(void *);
void StageClockTower_Math_0051(void *);
void StageClockTower_Math_0052(void *);
void * StageClockTower_Math_0053(void *);
void StageClockTower_Leaf_0054(void *);
void StageClockTower_Step_0055(void *);
void StageClockTower_Leaf_0056(void *);
void StageClockTower_Math_0057(void *);
void StageClockTower_Leaf_0058(void *);
void StageClockTower_Leaf_0059(void *);
void * StageClockTower_Step_0060(void *);
void StageClockTower_Math_0061(void *);
void StageClockTower_Math_0062(void *);
void StageClockTower_Math_0063(void *);
void StageClockTower_Math_0064(void *);
s32 StageClockTower_Leaf_0065(void *);
s32 StageClockTower_Leaf_0066(void *);

/* src/game/stages/stage_clock_tower_gamma.c */
s32 StageClockTower_Leaf_0067(void *);
s32 StageClockTower_Leaf_0068(void *);
s32 StageClockTower_Leaf_0069(void *);
s32 StageClockTower_Math_0070(void *);
s32 StageClockTower_Leaf_0071(void *);
void StageClockTower_Math_0072(void *);
void * StageClockTower_Leaf_0073(void *);
void StageClockTower_Leaf_0074(void *);
void StageClockTower_Math_0075(void *);
void StageClockTower_Leaf_0076(void *);
void * StageClockTower_Leaf_0077(void *);
void * StageClockTower_Math_0078(void *);
void * StageClockTower_Math_0079(void *);
void * StageClockTower_Leaf_0080(void *);
void * StageClockTower_Math_0081(void *, s32, s32);
void * StageClockTower_Leaf_0082(void *);
void StageClockTower_Leaf_0083(void *);
void StageClockTower_Leaf_0084(void *);

/* src/game/stages/stage_clock_tower_delta.c */
void StageClockTower_Math_0085(void *);
void StageClockTower_Leaf_0086(void *);
void StageClockTower_Leaf_0087(void *);
void StageClockTower_Leaf_0088(void *);
s16 StageClockTower_Leaf_0089(void);
void StageClockTower_Math_0090(void *);
void StageClockTower_Leaf_0091(void *);
void * StageClockTower_Leaf_0092(void *);
void * StageClockTower_Math_0093(void *);
void * StageClockTower_Step_0094(void *);
void StageClockTower_Math_0095(void *);
void StageClockTower_Math_0096(void *);
void StageClockTower_Math_0097(void *);
s32 StageClockTower_Math_0098(void *);
s32 StageClockTower_Math_0099(void *);

/* src/game/stages/stage_clock_tower_epsilon.c */
s32 StageClockTower_Math_0100(void *);
s32 StageClockTower_Math_0101(void *);
void * StageClockTower_Leaf_0102(void *);
void * StageClockTower_Leaf_0103(void *);
void * StageClockTower_Leaf_0104(void *);
void StageClockTower_Leaf_0105(void *);
void StageClockTower_Leaf_0106(void);
void StageClockTower_Leaf_0107(void *);
void StageClockTower_Math_0108(void *);
void StageClockTower_Math_0109(void *);
void * StageClockTower_Leaf_0110(void *);
void * StageClockTower_Leaf_0111(void *);
void StageClockTower_Math_0112(void *);
void StageClockTower_Math_0113(void *);
void StageClockTower_Step_0114(void *);
s32 StageClockTower_Leaf_0115(void *);
void * StageClockTower_Leaf_0116(void *);
void StageClockTower_Leaf_0117(void *);
void StageClockTower_Math_0118(void *);
s32 StageClockTower_Leaf_0119(void *);
void * StageClockTower_Leaf_0120(void *);
void StageClockTower_Leaf_0121(void *);

/* src/game/stages/stage_clock_tower_zeta.c */
void StageClockTower_Math_0122(void *, s32, s32, s32);
void * StageClockTower_Leaf_0123(void *);
void StageClockTower_Leaf_0124(void *);
s32 StageClockTower_Leaf_0125(void *);
void StageClockTower_Leaf_0126(void *);
void * StageClockTower_Step_0127(void *);
void StageClockTower_Math_0128(void *);
void StageClockTower_Math_0129(void *);
void StageClockTower_Leaf_0130(void *);
void * StageClockTower_Step_0131(void *);
void StageClockTower_Leaf_0132(void *);
void StageClockTower_Leaf_0133(void *);
void StageClockTower_Leaf_0134(void *);
void StageClockTower_Leaf_0135(void *);
void * StageClockTower_Step_0136(void *);
s32 StageClockTower_Leaf_0137(void *);
void StageClockTower_Leaf_0138(void *);
void StageClockTower_Leaf_0139(void *);
void StageClockTower_Leaf_0140(void *);
s16 StageClockTower_Leaf_0141(void);
s32 StageClockTower_Math_0142(void *, void *, s16, void *);
s32 StageClockTower_Math_0143(void *);
void StageClockTower_Math_0144(void *);
void StageClockTower_Math_0145(void *);
void * StageClockTower_Leaf_0146(void *);

/* src/game/stages/stage_clock_tower_eta.c */
void StageClockTower_Math_0147(void *);
void StageClockTower_Leaf_0148(void *);
void StageClockTower_Math_0149(void *);
void StageClockTower_Math_0150(void *);
void StageClockTower_Leaf_0151(void *);
void StageClockTower_Math_0152(void *, s32, s32, s32);
void StageClockTower_Step_0153(void *);
void StageClockTower_Math_0154(void *);
void * StageClockTower_Leaf_0155(void *);
void * StageClockTower_Leaf_0156(void *);
u32 StageClockTower_Leaf_0157(void *);
void * StageClockTower_Leaf_0158(void *);
void StageClockTower_Math_0159(void *);
void StageClockTower_Math_0160(void *);
void StageClockTower_Math_0161(void *, void *, void *);
void * StageClockTower_Leaf_0162(void *);
void * StageClockTower_Step_0163(void *);
void * StageClockTower_Leaf_0164(void *);

/* src/game/stages/stage_clock_tower_theta.c */
s32 StageClockTower_Math_0165(void *);
void StageClockTower_Math_0166(void *);
s32 StageClockTower_Math_0167(void *);
void StageClockTower_Leaf_0168(void *);
void StageClockTower_Leaf_0169(void *);
void * StageClockTower_Leaf_0170(void *);
void * StageClockTower_Math_0171(void *);
void * StageClockTower_Math_0172(void *);
void StageClockTower_Leaf_0173(void *);
void StageClockTower_Leaf_0174(void *);
void StageClockTower_Leaf_0175(void *);
void StageClockTower_Math_0176(void *);
void StageClockTower_Leaf_0177(void *);
void * StageClockTower_Math_0178(void *);
s32 StageClockTower_Step_0179(void *);
s32 StageClockTower_Leaf_0180(void *);
void StageClockTower_Math_0181(void *);
void StageClockTower_Leaf_0182(void *);
void * StageClockTower_Leaf_0183(void *);
void * StageClockTower_Math_0184(void *);
void * StageClockTower_Leaf_0185(void *);
s32 StageClockTower_Leaf_0186(void *);
void StageClockTower_Math_0187(void *);
void StageClockTower_Leaf_0188(void *);

/* src/game/stages/stage_clock_tower_iota.c */
void StageClockTower_Leaf_0189(void *);
void StageClockTower_Leaf_0190(void *);
s32 StageClockTower_Step_0191(void *);
void * StageClockTower_Leaf_0192(void *);
void * StageClockTower_Step_0193(void *);
void * StageClockTower_Leaf_0194(void *);
void * StageClockTower_Step_0195(void *);
void StageClockTower_Leaf_0196(void *);
s32 StageClockTower_Leaf_0197(void *);
s32 StageClockTower_Leaf_0198(void *);
void StageClockTower_Leaf_0199(void *);
s16 StageClockTower_Math_0200(void *);
s32 StageClockTower_Leaf_0201(s16, s16);
s32 StageClockTower_Math_0202(void *, void *);
f32 StageClockTower_Math_0203(s16, s16);
f32 StageClockTower_Step_0204(void *, void *);
s32 StageClockTower_Math_0205(void *, void *, f32, f32, void *);
f32 StageClockTower_Math_0206(void *, s16);
f32 StageClockTower_Math_0207(void *, void *);
void StageClockTower_Leaf_0208(void);
s32 StageClockTower_Math_0209(void *, s16, void *);
void StageClockTower_Math_0210(void *, void *, s16);
s32 StageClockTower_Math_0211(void *, void *, s16, void *);
void StageClockTower_Math_0212(void *, void *, u16);
void StageClockTower_Math_0213(void *, void *, void *);
void * StageClockTower_Math_0214(void *, void *, void *, void *);

/* src/game/stages/stage_clock_tower_kappa.c */
void StageClockTower_Step_0215(void *);
void StageClockTower_Leaf_0216(s32, f32, f32);
void StageClockTower_Leaf_0217(void *);
void StageClockTower_Leaf_0218(void *);
void * StageClockTower_Step_0219(void);
s32 StageClockTower_Step_0220(void);

/* src/game/stages/stage_clock_tower_lambda.c */
void StageClockTower_Math_0221(void *);

/* src/game/stages/stage_room_watch.c */
void * StageRoomWatch_Leaf_0001(void *);
void StageRoomWatch_Leaf_0002(void *);
s32 StageRoomWatch_Step_0003(void *);
void StageRoomWatch_Step_0004(void *);
void StageRoomWatch_Step_0005(void *);

/* src/game/stages/stage_switch_gallery_core.c */
void * StageSwitchGallery_Leaf_0001(void *);
void StageSwitchGallery_Math_0002(void *);
void * StageSwitchGallery_Step_0003(void *);
void StageSwitchGallery_Leaf_0004(void *);
s32 StageSwitchGallery_Leaf_0005(void *);
void StageSwitchGallery_Leaf_0006(void *);
void StageSwitchGallery_Math_0007(void *);
void StageSwitchGallery_Leaf_0008(void *);
s32 StageSwitchGallery_Leaf_0009(void *, void *);
s32 StageSwitchGallery_Step_0010(void *);
void * StageSwitchGallery_Leaf_0011(void *);
void StageSwitchGallery_Leaf_0012(void *);
void StageSwitchGallery_Math_0013(void *);
void * StageSwitchGallery_Leaf_0014(void *);
void StageSwitchGallery_Leaf_0015(void *);
void StageSwitchGallery_Math_0016(void *);
void StageSwitchGallery_Leaf_0017(void *);
void StageSwitchGallery_Leaf_0018(void *);
void StageSwitchGallery_Leaf_0019(void *);
s32 StageSwitchGallery_Step_0020(void *);
s32 StageSwitchGallery_Leaf_0021(void *, void *);
void * StageSwitchGallery_Leaf_0022(void *);
void * StageSwitchGallery_Leaf_0023(void *);
s32 StageSwitchGallery_Step_0024(void *);
s32 StageSwitchGallery_Leaf_0025(void *);
void * StageSwitchGallery_Leaf_0026(void *);

/* src/game/stages/stage_switch_gallery_alpha.c */
void StageSwitchGallery_Leaf_0027(void *);
s32 StageSwitchGallery_Math_0028(void *);
void * StageSwitchGallery_Leaf_0029(void *);
void StageSwitchGallery_Math_0030(void *);
void StageSwitchGallery_Leaf_0031(void *);
s32 StageSwitchGallery_Leaf_0032(void *);
s32 StageSwitchGallery_Leaf_0033(void *);
void * StageSwitchGallery_Leaf_0034(void *);
void StageSwitchGallery_Step_0035(void *);
void StageSwitchGallery_Leaf_0036(void *);
void StageSwitchGallery_Leaf_0037(void *);
void StageSwitchGallery_Leaf_0038(void *);
void StageSwitchGallery_Leaf_0039(void *);
void * StageSwitchGallery_Leaf_0040(void *);
void StageSwitchGallery_Leaf_0041(void *);
s32 StageSwitchGallery_Math_0042(void *);
void StageSwitchGallery_Step_0043(void *);
void StageSwitchGallery_Math_0044(void *);
void StageSwitchGallery_Math_0045(void *);
s32 StageSwitchGallery_Leaf_0046(void *, void *);
s32 StageSwitchGallery_Step_0047(void *);
void * StageSwitchGallery_Leaf_0048(void *);
void StageSwitchGallery_Leaf_0049(void *);
s32 StageSwitchGallery_Math_0050(void *);
void StageSwitchGallery_Step_0051(void *);
void StageSwitchGallery_Math_0052(void *);

/* src/game/stages/stage_switch_gallery_beta.c */
void StageSwitchGallery_Math_0053(void *);
s32 StageSwitchGallery_Leaf_0054(void *, void *);
s32 StageSwitchGallery_Step_0055(void *);
void * StageSwitchGallery_Leaf_0056(void *);
void StageSwitchGallery_Leaf_0057(void *);
s32 StageSwitchGallery_Math_0058(void *);
void StageSwitchGallery_Step_0059(void *);
void StageSwitchGallery_Math_0060(void *);
void StageSwitchGallery_Math_0061(void *);
s32 StageSwitchGallery_Leaf_0062(void *, void *);
s32 StageSwitchGallery_Step_0063(void *);
void * StageSwitchGallery_Leaf_0064(void *);
void StageSwitchGallery_Leaf_0065(void *);
s32 StageSwitchGallery_Step_0066(void *);
void StageSwitchGallery_Leaf_0067(void *);
s32 StageSwitchGallery_Step_0068(void *);
void * StageSwitchGallery_Leaf_0069(void *);
void StageSwitchGallery_Leaf_0070(void *);
s32 StageSwitchGallery_Step_0071(void *);
void * StageSwitchGallery_Step_0072(void *);
s32 StageSwitchGallery_Leaf_0073(void *);
s32 StageSwitchGallery_Leaf_0074(void *);
s32 StageSwitchGallery_Step_0075(void *);
s32 StageSwitchGallery_Leaf_0076(void *, void *);
void * StageSwitchGallery_Leaf_0077(void *);
void * StageSwitchGallery_Leaf_0078(void *);

/* src/game/stages/stage_switch_gallery_gamma.c */
void StageSwitchGallery_Leaf_0079(void *);
void StageSwitchGallery_Math_0080(void *);
void * StageSwitchGallery_Leaf_0081(void *);
void StageSwitchGallery_Leaf_0082(void *);
void StageSwitchGallery_Leaf_0083(void *);
s32 StageSwitchGallery_Step_0084(void *);
void * StageSwitchGallery_Leaf_0085(void *);
void * StageSwitchGallery_Leaf_0086(void *);
void * StageSwitchGallery_Leaf_0087(void *);
void * StageSwitchGallery_Leaf_0088(void *);
void StageSwitchGallery_Leaf_0089(void *);
s32 StageSwitchGallery_Math_0090(void *);
void StageSwitchGallery_Leaf_0091(void *);
void * StageSwitchGallery_Leaf_0092(void *);
s32 StageSwitchGallery_Leaf_0093(void *, void *, f32);
s32 StageSwitchGallery_Leaf_0094(void *);
void StageSwitchGallery_Step_0095(void *);
void StageSwitchGallery_Leaf_0096(void *);

/* src/game/stages/stage_torch_generator_core.c */
void * StageTorchGenerator_Leaf_0001(void *);
void StageTorchGenerator_Step_0002(void *);
void StageTorchGenerator_Step_0003(void *);
void * StageTorchGenerator_Leaf_0004(void *);
void StageTorchGenerator_Math_0005(void *);
void * StageTorchGenerator_Math_0006(void *);
void StageTorchGenerator_Math_0007(void *);
void StageTorchGenerator_Math_0008(void *);
void StageTorchGenerator_Leaf_0009(void *);
s32 StageTorchGenerator_Leaf_0010(void *);
s32 StageTorchGenerator_Step_0011(void *, void *);
void StageTorchGenerator_Step_0012(void *);
void StageTorchGenerator_Leaf_0013(s32);
void * StageTorchGenerator_Leaf_0014(void *);
void StageTorchGenerator_Step_0015(void *);
void StageTorchGenerator_Math_0016(void *);
s32 StageTorchGenerator_Math_0017(void *);

/* src/game/stages/stage_torch_generator_alpha.c */
s32 StageTorchGenerator_Math_0018(void *);
void StageTorchGenerator_Leaf_0019(void *);
s32 StageTorchGenerator_Leaf_0020(void *);
s32 StageTorchGenerator_Step_0021(void *, void *);
void StageTorchGenerator_Step_0022(void *);
void * StageTorchGenerator_Leaf_0023(void *);
void StageTorchGenerator_Step_0024(void *);
void StageTorchGenerator_Leaf_0025(void *);
void StageTorchGenerator_Leaf_0026(void *);
void * StageTorchGenerator_Leaf_0027(void *);
void StageTorchGenerator_Step_0028(void *);
void StageTorchGenerator_Leaf_0029(void *);
void * StageTorchGenerator_Leaf_0030(void *);
void StageTorchGenerator_Step_0031(void *);
void StageTorchGenerator_Leaf_0032(void *);
void StageTorchGenerator_Leaf_0033(void *);
void StageTorchGenerator_Step_0034(s32);
void StageTorchGenerator_Leaf_0035(void *);
void StageTorchGenerator_Leaf_0036(void *);

/* src/game/stages/stage_chandelier_hall.c */
void * StageChandelierHall_Leaf_0001(void *);
void StageChandelierHall_Math_0002(void *);
void StageChandelierHall_Math_0003(void *);
s32 StageChandelierHall_Leaf_0004(void *);
void StageChandelierHall_Step_0005(void *);
void * StageChandelierHall_Leaf_0006(void *);
void * StageChandelierHall_Leaf_0007(void *);
void StageChandelierHall_Math_0008(void *);
void * StageChandelierHall_Math_0009(void *);
void StageChandelierHall_Math_0010(void *);
void StageChandelierHall_Math_0011(void *);
void StageChandelierHall_Math_0012(void *);
void StageChandelierHall_Leaf_0013(void *);
s32 StageChandelierHall_Step_0014(void *, void *);
void StageChandelierHall_Step_0015(void *);
s32 StageChandelierHall_Leaf_0016(void *);
void StageChandelierHall_Step_0017(void *);

/* src/game/stages/stage_outer_wall_core.c */
void * StageOuterWall_Leaf_0001(void *);
void * StageOuterWall_Step_0002(void *);
void * StageOuterWall_Leaf_0003(void *);
void StageOuterWall_Leaf_0004(void *);
s32 StageOuterWall_Leaf_0005(void *);
void * StageOuterWall_Leaf_0006(void *);
void StageOuterWall_Leaf_0007(void *);
void * StageOuterWall_Step_0008(void *);
void StageOuterWall_Math_0009(void *);
void StageOuterWall_Leaf_0010(void *);
s32 StageOuterWall_Leaf_0011(void *, void *);
void StageOuterWall_Leaf_0012(void *);
void * StageOuterWall_Leaf_0013(void *);
void * StageOuterWall_Math_0014(void *);
void * StageOuterWall_Leaf_0015(void *);
void StageOuterWall_Leaf_0016(void *);
void StageOuterWall_Leaf_0017(void *);
void StageOuterWall_Leaf_0018(s32);
void StageOuterWall_Leaf_0019(void *);
s32 StageOuterWall_Step_0020(void *, void *);
void StageOuterWall_Leaf_0021(void *);
s32 StageOuterWall_Step_0022(void *);
void * StageOuterWall_Leaf_0023(void *);
void * StageOuterWall_Math_0024(void *);
void * StageOuterWall_Leaf_0025(void *);
void StageOuterWall_Leaf_0026(void *);

/* src/game/stages/stage_outer_wall_alpha.c */
void StageOuterWall_Leaf_0027(void *);
void StageOuterWall_Leaf_0028(s32);
void StageOuterWall_Leaf_0029(void *);
s32 StageOuterWall_Step_0030(void *, void *);
s32 StageOuterWall_Step_0031(void *);
void * StageOuterWall_Leaf_0032(void *);
void * StageOuterWall_Math_0033(void *);
void * StageOuterWall_Math_0034(void *);
void StageOuterWall_Leaf_0035(void *);
void StageOuterWall_Leaf_0036(void *);
void StageOuterWall_Leaf_0037(void *);
void StageOuterWall_Leaf_0038(void *);
void StageOuterWall_Leaf_0039(void *);
void StageOuterWall_Leaf_0040(void *);
void StageOuterWall_Leaf_0041(s32);
void StageOuterWall_Leaf_0042(void *);
void StageOuterWall_Step_0043(void *);
void * StageOuterWall_Leaf_0044(void *);
void * StageOuterWall_Math_0045(void *);
void * StageOuterWall_Leaf_0046(void *);
void StageOuterWall_Leaf_0047(void *);
void StageOuterWall_Leaf_0048(void *);
void StageOuterWall_Leaf_0049(void *);
void * StageOuterWall_Leaf_0050(void *);
void StageOuterWall_Leaf_0051(void *);
void StageOuterWall_Leaf_0052(void *);

/* src/game/stages/stage_outer_wall_beta.c */
void StageOuterWall_Leaf_0053(s32);
void StageOuterWall_Leaf_0054(void *);
s32 StageOuterWall_Step_0055(void *);
void * StageOuterWall_Leaf_0056(void *);
void * StageOuterWall_Step_0057(void *);
void * StageOuterWall_Leaf_0058(void *);
void StageOuterWall_Leaf_0059(void *);
void StageOuterWall_Step_0060(void *);
void StageOuterWall_Math_0061(void *);
void StageOuterWall_Step_0062(void *);
void StageOuterWall_Math_0063(void *);
void StageOuterWall_Leaf_0064(void *);
s32 StageOuterWall_Math_0065(void *);
s32 StageOuterWall_Leaf_0066(void *);
s32 StageOuterWall_Step_0067(void *);
void StageOuterWall_Math_0068(void *, s32, s32, s32);
s32 StageOuterWall_Math_0069(void *);
s32 StageOuterWall_Leaf_0070(u32, u32, f32);
void * StageOuterWall_Leaf_0071(void *);
void * StageOuterWall_Math_0072(void *);
void * StageOuterWall_Leaf_0073(void *);
void StageOuterWall_Leaf_0074(void *);
void StageOuterWall_Leaf_0075(void *);
void StageOuterWall_Leaf_0076(s32);
void StageOuterWall_Leaf_0077(void *);
s32 StageOuterWall_Step_0078(void *, void *);

/* src/game/stages/stage_outer_wall_gamma.c */
void * StageOuterWall_Leaf_0079(void *);
s32 StageOuterWall_Step_0080(void *);
void * StageOuterWall_Leaf_0081(void *);
void * StageOuterWall_Step_0082(void *);
void * StageOuterWall_Leaf_0083(void *);
void StageOuterWall_Step_0084(void *);
void StageOuterWall_Leaf_0085(void *);
void StageOuterWall_Step_0086(void *);
void StageOuterWall_Step_0087(void *);
void * StageOuterWall_Leaf_0088(void *);
void StageOuterWall_Leaf_0089(void *);
void StageOuterWall_Step_0090(void *);
void StageOuterWall_Step_0091(void *);
void StageOuterWall_Step_0092(void *);
void StageOuterWall_Step_0093(void *);
void * StageOuterWall_Leaf_0094(void *);
s32 StageOuterWall_Step_0095(void *);
void StageOuterWall_Leaf_0096(void *);
void StageOuterWall_Leaf_0097(void *);
void StageOuterWall_Leaf_0098(void *);
void StageOuterWall_Leaf_0099(s32);
s32 StageOuterWall_Leaf_0100(void *);
void StageOuterWall_Step_0101(void *);
void StageOuterWall_Leaf_0102(void *);
void StageOuterWall_Leaf_0103(void *);
void StageOuterWall_Leaf_0104(s32);

/* src/game/stages/stage_outer_wall_delta.c */
void StageOuterWall_Leaf_0105(void *);
void * StageOuterWall_Leaf_0106(s16);
void StageOuterWall_Leaf_0107(void *);
void * StageOuterWall_Leaf_0108(void *);
void * StageOuterWall_Leaf_0109(void *);
void * StageOuterWall_Leaf_0110(void *);
void StageOuterWall_Leaf_0111(void *);
s32 StageOuterWall_Leaf_0112(void *);
void StageOuterWall_Leaf_0113(void *);
void * StageOuterWall_Leaf_0114(void *);
s32 StageOuterWall_Leaf_0115(f32, f32, u32);
s32 StageOuterWall_Step_0116(void);
s32 StageOuterWall_Step_0117(void);
void StageOuterWall_Math_0118(void *);
s32 StageOuterWall_Step_0119(void);
s32 StageOuterWall_Step_0120(void);
void StageOuterWall_Math_0121(void *);
s32 StageOuterWall_Step_0122(void);
s32 StageOuterWall_Step_0123(void);
void StageOuterWall_Math_0124(void *);
s32 StageOuterWall_Step_0125(void);
s32 StageOuterWall_Step_0126(void);

/* src/game/stages/stage_outer_wall_epsilon.c */
void StageOuterWall_Math_0127(void *);

/* src/game/stages/stage_gear_shaft.c */
void * StageGearShaft_Leaf_0001(void *);
void * StageGearShaft_Math_0002(void *);
s32 StageGearShaft_Math_0003(void *);
s32 StageGearShaft_Step_0004(void *, void *);
s32 StageGearShaft_Step_0005(void *, void *);
void StageGearShaft_Step_0006(void *);

/* src/game/stages/stage_swing_floor_core.c */
void * StageSwingFloor_Leaf_0001(void *);
void * StageSwingFloor_Math_0002(void *);
s32 StageSwingFloor_Math_0003(void *);
s32 StageSwingFloor_Step_0004(void *, void *);
s32 StageSwingFloor_Step_0005(void *, void *);
s32 StageSwingFloor_Step_0006(void *, void *);
void StageSwingFloor_Step_0007(void *);
void * StageSwingFloor_Leaf_0008(void *);
void StageSwingFloor_Math_0009(void *);
s32 StageSwingFloor_Math_0010(void *);
s32 StageSwingFloor_Leaf_0011(void *, void *);
s32 StageSwingFloor_Math_0012(void *, void *);
s32 StageSwingFloor_Step_0013(void *);
void * StageSwingFloor_Leaf_0014(void *);
void StageSwingFloor_Step_0015(void *);
void * StageSwingFloor_Step_0016(void *);
void StageSwingFloor_Leaf_0017(void *);
void StageSwingFloor_Math_0018(void *);
void StageSwingFloor_Leaf_0019(void *);
void * StageSwingFloor_Leaf_0020(void *);
void StageSwingFloor_Math_0021(void *);
void * StageSwingFloor_Step_0022(void *);
void StageSwingFloor_Leaf_0023(void *);
void StageSwingFloor_Leaf_0024(void *);
s32 StageSwingFloor_Step_0025(void *);
void * StageSwingFloor_Leaf_0026(void *);

/* src/game/stages/stage_swing_floor_alpha.c */
void StageSwingFloor_Math_0027(void *);
void * StageSwingFloor_Step_0028(void *);
void StageSwingFloor_Leaf_0029(void *);
void StageSwingFloor_Leaf_0030(void *);
void StageSwingFloor_Leaf_0031(void *);
void StageSwingFloor_Step_0032(void *);
void * StageSwingFloor_Leaf_0033(void *);
void StageSwingFloor_Step_0034(void *);
void StageSwingFloor_Step_0035(void *);
void StageSwingFloor_Step_0036(void *);
void StageSwingFloor_Step_0037(void *, u16);

/* src/game/stages/stage_saw_boss_core.c */
void * StageSawBoss_Leaf_0001(void *);
void * StageSawBoss_Math_0002(void *);
void * StageSawBoss_Math_0003(void *);
void StageSawBoss_Leaf_0004(void *);
void StageSawBoss_Math_0005(void *);
void StageSawBoss_Step_0006(void *);
s32 StageSawBoss_Leaf_0007(void *);
u16 StageSawBoss_Leaf_0008(void *, s32, s32);
s32 StageSawBoss_Leaf_0009(void *);
void StageSawBoss_Leaf_0010(void *, u16, f32);
void StageSawBoss_Leaf_0011(void *, void *);
void StageSawBoss_Leaf_0012(void *);
void * StageSawBoss_Leaf_0013(void *);
void * StageSawBoss_Math_0014(void *);
void * StageSawBoss_Math_0015(void *);
void StageSawBoss_Leaf_0016(void *);
void StageSawBoss_Leaf_0017(void *);
void StageSawBoss_Leaf_0018(void *);
void StageSawBoss_Leaf_0019(void *);
void StageSawBoss_Leaf_0020(void *);
void StageSawBoss_Step_0021(void *);
s32 StageSawBoss_Leaf_0022(void *);
s16 StageSawBoss_Math_0023(void *, s32, s32, s32);
s32 StageSawBoss_Leaf_0024(void *);
void * StageSawBoss_Leaf_0025(void *);
void * StageSawBoss_Math_0026(void *);

/* src/game/stages/stage_saw_boss_alpha.c */
void * StageSawBoss_Step_0027(void *);
void StageSawBoss_Leaf_0028(void *);
void StageSawBoss_Leaf_0029(void *);
void StageSawBoss_Leaf_0030(void *);
void StageSawBoss_Math_0031(void *);
void StageSawBoss_Math_0032(void *);
void StageSawBoss_Math_0033(void *);
void StageSawBoss_Math_0034(void *);
void StageSawBoss_Math_0035(void *);
void StageSawBoss_Leaf_0036(void *);
void * StageSawBoss_Leaf_0037(void *);
s32 StageSawBoss_Leaf_0038(void *);
s32 StageSawBoss_Leaf_0039(void *);
void StageSawBoss_Leaf_0040(void);
void StageSawBoss_Math_0041(void *);
void StageSawBoss_Leaf_0042(void *);
s32 StageSawBoss_Leaf_0043(void *);
void * StageSawBoss_Leaf_0044(void *);
void * StageSawBoss_Step_0045(void *);
void * StageSawBoss_Leaf_0046(void *);
void StageSawBoss_Leaf_0047(void *);
void StageSawBoss_Leaf_0048(void *);
void StageSawBoss_Leaf_0049(void *);
void * StageSawBoss_Leaf_0050(void *);
void * StageSawBoss_Step_0051(void *);
void * StageSawBoss_Math_0052(void *);

/* src/game/stages/stage_saw_boss_beta.c */
void StageSawBoss_Math_0053(void *);
void StageSawBoss_Math_0054(void *);
void StageSawBoss_Math_0055(void *);
void StageSawBoss_Math_0056(void *);
s32 StageSawBoss_Step_0057(void *);
s32 StageSawBoss_Step_0058(void *, void *);
void * StageSawBoss_Leaf_0059(void *);
void * StageSawBoss_Step_0060(void *);
void * StageSawBoss_Step_0061(void *);
void StageSawBoss_Leaf_0062(void *);
void StageSawBoss_Leaf_0063(void *);
void StageSawBoss_Leaf_0064(void *);
void StageSawBoss_Leaf_0065(void *);
void StageSawBoss_Leaf_0066(s32);
s32 StageSawBoss_Step_0067(void *);
s32 StageSawBoss_Step_0068(void *, void *);
void * StageSawBoss_Leaf_0069(void *);
void StageSawBoss_Step_0070(void *);
void StageSawBoss_Leaf_0071(void *);
s32 StageSawBoss_Leaf_0072(s32);
void StageSawBoss_Math_0073(s16);

/* src/game/stages/stage_saw_boss_gamma.c */
void StageSawBoss_Math_0074(void *);
f32 StageSawBoss_Leaf_0075(f32, f32, f32, f32, s32);
void StageSawBoss_Leaf_0076(void *, void *);

/* src/game/stages/stage_moon_event.c */
void * StageMoonEvent_Leaf_0001(void *);
void StageMoonEvent_Step_0002(void *);
s32 StageMoonEvent_Step_0003(void *);
void StageMoonEvent_Leaf_0004(void);
void StageMoonEvent_Leaf_0005(void);

/* src/game/stages/stage_event_gate.c */
void StageEventGate_Step_0001(void);
s32 StageEventGate_Step_0002(void);
void StageEventGate_Math_0003(void *);
s32 StageEventGate_Step_0004(void *, void *, void *, void *);
void StageEventGate_Leaf_0005(void *);
void StageEventGate_Leaf_0006(void *, void *);
s32 StageEventGate_Leaf_0007(void *, f32, f32, void *, void *, void *, void *);

/* src/game/stages/stage_custom_check.c */
void StageCustomCheck_Leaf_0001(s32);

#endif /* GAME_API_H */
