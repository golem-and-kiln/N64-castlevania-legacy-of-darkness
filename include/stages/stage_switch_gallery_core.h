#ifndef STAGE_SWITCH_GALLERY_CORE_H
#define STAGE_SWITCH_GALLERY_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* Callback signature for particle behavior hooks */
typedef void *(*SwitchGalleryParticleCallback)(void *);

/* Hierarchical state-stack entry stored at object offset 0x08..0x0D */
typedef struct SwitchGalleryStateSlot {
    u8 step_count;
    u8 state_id;
} SwitchGalleryStateSlot;

/* Stage spawn parameters referenced from object offset 0x70 */
typedef struct SwitchGallerySpawnParams {
    u32 header_flags;
    Vec3f initial_pos;
    u32 reserved_10[2];
    u16 variant_id;
    u16 pad_1A;
} SwitchGallerySpawnParams;

/* Renderable 3D figure node allocated via CoreObj_Math_0131 */
typedef struct SwitchGalleryFigure {
    u16 flags;
    u16 render_flags;
    u32 reserved_04[4];
    struct SwitchGalleryFigure *child;
    u32 color_word;
    u32 reserved_1C[2];
    u32 env_word;
    u32 reserved_28[5];
    void *display_list;
    s32 segment_base;
    u32 reserved_44[3];
    Vec3f pos;
    u32 reserved_5C[6];
    void *collision_handle;
} SwitchGalleryFigure;

/* Static configuration record for each gallery floor switch */
typedef struct SwitchGallerySwitchConfig {
    u32 display_list_offset;
    u32 reserved_04;
    f32 press_depth;
    s32 flag_bit;
} SwitchGallerySwitchConfig;

/* Inline switch mechanism state at object offset 0x34..0x57 */
typedef struct SwitchGallerySwitchState {
    s32 (*prev_destroy_callback)(void *);
    const SwitchGallerySwitchConfig *config_table;
    Vec3f prev_pos;
    s32 is_pressed;
    f32 press_offset;
    f32 base_y;
    s32 sound_handle;
} SwitchGallerySwitchState;

/* Heap-allocated work block (0x20 bytes) for falling gallery blocks */
typedef struct SwitchGalleryFallBlockWork {
    u32 header_words[2];
    s32 (*prev_destroy_callback)(void *);
    Vec3f prev_pos;
    s32 hit_flag;
    u8 already_fallen;
    u8 pad_1D[3];
} SwitchGalleryFallBlockWork;

/* Player kinematics block referenced via gGameState.state_field_2968 */
typedef struct SwitchGalleryPlayerState {
    u32 reserved_00[5];
    Vec3f pos;
    u32 reserved_20[3];
    Vec3f vel;
} SwitchGalleryPlayerState;

/* Base stage object layout shared by dispatchers and backdrop objects */
typedef struct SwitchGalleryBaseObj {
    u16 flags;
    u16 kind_id;
    u32 frame_timer;
    SwitchGalleryStateSlot state_stack[3];
    s16 state_depth;
    s32 (*destroy_callback)(void *);
    u32 header_links[4];
    SwitchGalleryFigure *figure;
    u32 body_reserved[3];
    u32 work_slots[11];
    s32 (*collision_callback)(void *, void *);
    u32 pad_64;
    void *collision_handle;
    u32 pad_6C;
    SwitchGallerySpawnParams *spawn_params;
} SwitchGalleryBaseObj;

/* Floor switch stage object layout */
typedef struct SwitchGallerySwitchObj {
    u16 flags;
    u16 kind_id;
    u32 frame_timer;
    SwitchGalleryStateSlot state_stack[3];
    s16 state_depth;
    s32 (*destroy_callback)(void *);
    u32 header_links[4];
    SwitchGalleryFigure *figure;
    u32 body_reserved[3];
    SwitchGallerySwitchState switch_state;
    u32 pad_58[2];
    s32 (*collision_callback)(void *, void *);
    u32 pad_64;
    void *collision_handle;
    u32 pad_6C;
    SwitchGallerySpawnParams *spawn_params;
} SwitchGallerySwitchObj;

/* Falling stone block stage object layout */
typedef struct SwitchGalleryFallBlockObj {
    u16 flags;
    u16 kind_id;
    u32 frame_timer;
    SwitchGalleryStateSlot state_stack[3];
    s16 state_depth;
    s32 (*destroy_callback)(void *);
    u32 header_links[4];
    SwitchGalleryFigure *figure;
    u32 body_reserved[3];
    SwitchGalleryFallBlockWork *fall_work;
    u32 pad_38[10];
    s32 (*collision_callback)(void *, void *);
    u32 pad_64;
    void *collision_handle;
    u32 pad_6C;
    SwitchGallerySpawnParams *spawn_params;
} SwitchGalleryFallBlockObj;

#endif /* STAGE_SWITCH_GALLERY_CORE_H */
