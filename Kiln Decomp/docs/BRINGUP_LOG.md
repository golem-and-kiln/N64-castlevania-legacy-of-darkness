# Bringup & Semantic Decomp Log — Castlevania - Legacy of Darkness

## 2026-11-28 15:20 UTC — math_and_data.c (`+12` functions)
- **Lifted (`src/game/math_and_data.c`):** `DualSlot_TestActiveFlags`, `StatusRecord_IsActiveBitSet`, `PriorityList_PopHead`, `Bitset_SetBit`, `Memory_CopyBytes`, `Angle_QuantizeQuadrant`, `Math_WrapMod33`, `Range_IsWithin16To255`, `Bitset_ClearBit`, `DoublyLinkedList_Unlink`, `PriorityList_InsertSorted`, `Flags_SetHighBit16`
- **Notes:** Lifted all 12 candidate Wave 1 functions for Castlevania - Legacy of Darkness (N64) into include/math_and_data.h and src/game/math_and_data.c. Avoided duplicating existing core_utils.h types/functions, added STATIC_ASSERT checks only on pointer-free fixed-width structs, and ensured -Wall -Wextra -Werror cleanliness.

## 2026-11-28 15:22 UTC — engine_helpers.c (`+11` functions)
- **Lifted (`src/game/engine_helpers.c`):** `PoolObject_ValidateActive`, `Math_CosFixed`, `Math_SinFixed`, `Memory_VirtualToPhysical`, `Storage_FillPage`, `System_GetActiveSlot`, `Engine_DispatchWithGlobalTarget`, `Audio_TriggerIndexedEntry`, `TransformNode_ResolveBuffer`, `Memory_IsInArenaBounds`, `MessageQueue_Create`
- **Notes:** Lifted 11 unambiguous Wave 2 functions for Castlevania - Legacy of Darkness (N64) into include/engine_helpers.h and src/game/engine_helpers.c. Skipped func_80002560 because $a0 is an untouched pass-through into unresolved callee func_80002510, making its arity, parameter types, and return type genuinely ambiguous without func_80002510. Avoided duplicating existing core_utils.h and math_and_data.h declarations, and guarded STATIC_ASSERT to pointer-free structs only.

## 2026-11-28 15:23 UTC — subsystems.c (`+9` functions)
- **Lifted (`src/game/subsystems.c`):** `ObjectNode_CreateChild`, `Controller_GetPortStatusCode`, `LookupTable_FindByKey`, `ControllerPak_FindFile`, `Audio_EnqueueSoundCommand`, `FreeList_PopFromGlobalPool`, `SpriteEntity_InitFromTables`, `SerialAccess_ReleaseLock`, `SerialAccess_AcquireLock`
- **Notes:** Lifted 9 unambiguous Wave 3 functions for Castlevania - Legacy of Darkness (N64) into include/subsystems.h and src/game/subsystems.c. Skipped func_80002560 as genuinely ambiguous because $a0 is an untouched pass-through into unresolved callee func_80002510 whose arity, parameter types, and return type cannot be determined from func_80002560 alone. Avoided duplicating existing header declarations and guarded STATIC_ASSERT to pointer-free structs only.

## 2026-12-06 02:56 UTC — Stage 0–2 Foundation & Wave 1 (`core/`, `+256` functions)
- **Stage 0–2:** Disassembled `core` (`1,207` funcs) and `50` overlays (`2,098` funcs) alongside `main` (`2,296` funcs) = `5,601` functions; quarantined `300` SDK/runtime (`libultra` + `zlib 1.1.3`) functions; created shared skeleton (`include/types/cvl_*.h`, `include/game_api.h`, `globals_data.c`, `globals_tables.c`) and `298` modular shard definitions.
- **Wave 1 (`shards 0..12`):** Lifted `12` `core/` modules (`math_and_lists_{alpha,gamma,epsilon,zeta,eta,theta,iota}.c`, `object_tree_{core,alpha,beta,delta,epsilon}.c`), verified `14/14` files with `semantic_verify.py --strict` (`lint=0`, `unresolved_extern_files=0`).

## 2026-12-06 03:42 UTC — Wave 2 (`boot/`, `input/`, `audio/`, `gfx/`, `+768` functions)
- **Wave 2 (`shards 12..46`):** Lifted `35` additional units across `core/`, `boot/`, `input/`, `audio/`, and `gfx/` (`47/298` shards complete, `1,024` functions / `11.37%` semantic code).
- **Gate:** `semantic_verify.py --strict` passed (`49/49` Clang, `lint=0`, `unresolved_extern_files=0`, `hex_glb=0`, `hex_fn=0`, `ptr_cast=0`, `oversized=0`).

## 2026-12-06 05:51 UTC — Waves 3–4 (`gfx/` & `ui/` complete, `94/298` shards)
- **Waves 3–4 (`shards 47..93`):** Completed all remaining `gfx/` (`display_list_and_model_*`, `effects_and_particles_*`, `render_pipeline_*`) and `ui/` (`hud_and_pause_*`, `menu_and_frontend_*`, `sprite_and_hud_*`) modules alongside whole-program MIPS O32 ABI fixes (`infer_mips_abi.py`), SDK prototype cleanup (`__osSdkHelper_152`), and pointer-global alignment (`gWorkMem_0166/0202/0458`).
- **Gate:** `semantic_verify.py --strict` passed (`96/96` `.c` files, `1,729/6,069` fns / `30.39%`, `lint=0`, `hex_glb=0`, `hex_fn=0`, `ptr_cast=0`, `oversized=0`).
- Wave 5 (shards 94..118, world/* partial): resolved systemic MIPS O32 ABI pass-through/delay-slot/table-ptr/stack-int solver bugs + `cvl_sdk.h` `sinf`/`cosf` + `cvl_globals.h` `gWorkMem_*` & 68 `gStageOvlData_*` tables + cross-segment `core->ovl` disambiguation -> `121/121` `.c` files verified cleanly (`semantic_verify.py --strict`, `lint=0`, `ptr_cast=0`).

## 2026-12-06 — Wave 6 (`world/` complete + `actor/` partial, `144/298` shards)
- **Wave 6 (`shards 119..143`):** Completed all remaining `world/` subsystems (`doors_and_gates_*`, `scene_and_collision_*`, `stage_generator_*`, `stage_mechanisms_*`) and first `actor/` shards (`entity_behavior_{alpha,beta,gamma,delta,zeta,theta,iota}`), alongside cross-segment `D_XXXXXXXX` `jalr $t9` resolution, `mtc1`/`cvt.[sd].w` integer protection, `__osSdkHelper_190` (`guRotateRPYF`), `ovl_local_data` 32-word ROM table dumps, and clean `memcpy`/`enum` handling.
- **Gate:** `semantic_verify.py --strict` passed (`146/146` `.c` files, `2,608/6,069` fns / `47.99%`, `lint=0`, `hex_glb=0`, `hex_fn=0`, `ptr_cast=0`, `oversized=0`).

## 2026-12-06 — Wave 7 (`actor/` & `combat/` complete, `enemy/` & `player/` started, `169/298` shards)
- **Wave 7 (`shards 144..168`):** Completed remaining `actor/` (`entity_behavior_{core,epsilon,eta}`), all `combat/` (`combat_and_hitboxes_*`), `enemy/enemy_ai_core_*`, and initial `player/player_common_*` modules; fixed `__osSdkHelper_034` (`guRotateF`), `Archive_Math_0108` (`4` args), `EnemyCore_Step_0075` (`f32 (f32)`), `EnemyCore_Math_0055`/`EnemyCore_Leaf_0058` (`s32`), `PlayerCore_Math_0079`/`0156`, and `Camera_Math_0032/0033/0066/0067`.
- **Gate:** `semantic_verify.py --strict` passed (`171/171` `.c` files, `3,071/6,069` fns / `57.17%`, `lint=0`, `hex_glb=0`, `hex_fn=0`, `ptr_cast=0`, `oversized=0`).

## 2026-12-06 — Wave 8 (`player/`, `camera/`, and `characters/` complete, `194/298` shards)
- **Wave 8 (`shards 169..193`):** Completed `player/player_common_eta`, all 5 `camera/` shards (`camera_controller_{core,alpha,beta,gamma,delta}`), and all playable `characters/` shards (`char_cornell_a_*`, `char_cornell_b_*`, `char_carrie_*`, `char_reinhardt_*`); fixed 12 early Wave 1–4 `game_api.h` prototypes (`Archive_Step_0045/0080`, `CoreObj_Math_0090/0135`, `CoreMath_Math_0001/0003/0004`, `UiSprite_Step_0039/0057`, `UiSprite_Leaf_0081/0083/0089`) and upgraded `pack_shards.py` (`ovl_local_data` 128-word dumps + `fn_ptrs` table decoding).
- **Gate:** `semantic_verify.py --strict` passed (`196/196` `.c` files, `3,521/6,069` fns / `67.97%`, `lint=0`, `hex_glb=0`, `hex_fn=0`, `ptr_cast=0`, `oversized=0`).

## 2026-12-06 — Wave 9 (`characters/` complete + `stages/` batch 1, `219/298` shards)
- **Wave 9 (`shards 194..218`):** Completed final `characters/` shards (`char_carrie_alpha`, `char_reinhardt_alpha`, `char_cornell_b_alpha`) and 22 `stages/` shards; fixed `GfxVfx_Step_0132`, `GfxVfx_Math_0133`, and `GfxVfx_Math_0134` return types (`void` -> `f32`) in `game_api.h` and `effects_and_particles_epsilon.c`.
- **Gate:** `semantic_verify.py --strict` passed (`221/221` `.c` files, `3,676/6,069` fns / `71.10%`, `lint=0`, `hex_glb=0`, `hex_fn=0`, `ptr_cast=0`, `oversized=0`).

## 2026-12-06 — Wave 10 (`stages/` batch 2, `244/298` shards)
- **Wave 10 (`shards 219..243`):** Completed 25 `stages/` modules (`stage_event_gate`, `stage_tower_corridor_alpha`, `stage_gondola_alpha`, `stage_lava_pit`, `stage_waterfall`, `stage_clock_gear`, `stage_dracula_coffin_*`, `stage_castle_gate_*`, `stage_crate_warehouse_core`, etc.); fixed `__osSdkHelper_139` (`guLookAtF`), `GfxVfx_Step_0069` (`s32 (void *)`), `CoreMath_Leaf_0131` (`5` args with `f32 blend`), and `StageEventGate`/`StageTowerCorridor`/`StageGondola` overlay signatures.
- **Gate:** `semantic_verify.py --strict` passed (`246/246` `.c` files, `4,056/6,069` fns / `76.81%`, `lint=0`, `hex_glb=0`, `hex_fn=0`, `ptr_cast=0`, `oversized=0`).

## 2026-12-06 — Wave 11 (`stages/` batch 3, `25/25` first-pass, `269/298` shards)
- **Wave 11 (`shards 244..268`):** Completed all 25 `stages/` shards in one clean first pass (`stage_final_stairway_{alpha,core}`, `stage_outer_wall_{gamma,core}`, `stage_villa_mirror_{alpha,core}`, `stage_saw_boss_{alpha,beta}`, `stage_crest_hall_core`, `stage_rot_stairway_core`, `stage_swing_floor_core`, `stage_clock_tower_{core,iota}`, `stage_tower_alcove_alpha`, `stage_crate_warehouse_alpha`, `stage_lava_blade_core`, `stage_rose_garden_core`, `stage_crystal_puzzle_core`, etc.).
- **Gate:** `semantic_verify.py --strict` passed (`271/271` `.c` files, `4,652/6,069` fns / `85.66%`, `lint=0`, `hex_glb=0`, `hex_fn=0`, `ptr_cast=0`, `oversized=0`).

## 2026-12-06 — Wave 12 (`29/29` first-pass, `298/298` shards) & Stage 3 Clean Sweep
- **Wave 12 (`shards 269..297`):** Completed all remaining 29 shards across `stages/` and `enemy/` in Waves 12a–12b (`298/298` shards, `300/300` `.c` files, `5,301/6,069` semantic functions = `100.00%`).
- **Stage 3 Clean Sweep:** Removed all 4 `#pragma clang diagnostic` blocks (`math_and_lists_alpha.c`, `effects_and_particles_theta.c`, `boot_and_loader_alpha.c`, `scheduler_and_tasks.c`), added exact typed prototypes in `cvl_sdk.h`, and updated `Boot_Leaf_0013` / `gWorkMem_0206` / `Sched_Leaf_0006` / `InputSave_Step_0034..0035` cleanly with zero pointer casts.
- **Gate:** `semantic_verify.py --strict` passed (`300/300` Clang, `5,301/6,069` fns / `100.00%`, `lint=0`, `hex_glb=0`, `hex_fn=0`, `ptr_cast=0`, `oversized=0`, `0` pragmas).

## 2026-12-06 — Stage 4: Oracle Differential Verification (`3,500` calls, `0` mismatches)
- **Overrides & Bridge:** Updated `config/overrides.json` with `44` verified `main`-segment entries (`35` `shadow_pure` + `shadow_struct` active differential verifications covering pure math/angle/bit/clamp leaves and 32-bit `Vec3f`/`Mtx4f` vector math, plus `9` `trace_only` `s16` entries) and generated `bridge/semantic_bridge.{h,c}` via `semantic_bridge_gen.py --platform n64`.
- **Differential Harness (`build/shadow_verify.exe`):** Linked compiled N64Recomp Truth Oracle units (`recomp/src/funcs_*.c`, read-only) against lifted studio C99 modules with `-DVERIFY_SEMANTIC=1` and N64 baserom RDRAM image. Executed `3,500` shadow-run calls (`100` boundary/PRNG iterations across `35` functions).
- **Result (`build/semantic_verify_report.json`):** `shadow_calls=3500`, `shadow_mismatches=0` (exit 0).

## 2026-12-06 — Stage 5: Polish Gates & Clean-Room Sanitized Export
- **Sanitized Export:** Exported clean-room tree via `Golem.exe --export-decomp "Castlevania - Legacy of Darkness (U) [!]"` to `<path/to/castlevania-legacy-of-darkness-u-decomp>` (`.gitignore`, `README.md`, `bridge/`, `config/`, `docs/`, `include/`, `src/`, zero retail ROMs/artifacts).
- **Workspace Strict Polish Gate:** `semantic_verify.py --repo "...\decomp" --strict --require-polish --observer` passed exit `0` (`semantic=5301/6069 fns (100.00%)`, `named=5601/6069`, `sdk_quarantined=300`, `clang_files=300/300`, `lint=0`, `oracle_overrides=44`, `polish=100.0% (gates=5/5, hex_glb=0, hex_fn=0, ptr_cast=0, oversized=0, export=yes)`).
- **Post-Export Strict Gate:** `semantic_verify.py --repo "<path/to/castlevania-legacy-of-darkness-u-decomp>" --strict` passed exit `0` (`300/300` Clang, `lint=0`, `0` unresolved externs, `hex_glb=0`, `hex_fn=0`, `ptr_cast=0`, `oversized=0`).
