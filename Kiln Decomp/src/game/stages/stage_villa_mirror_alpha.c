/* Villa mirror room stage actors, waving curtain vertices, door triggers, and time-of-day fade logic. */

#include <string.h>

#include "game_api.h"
#include "stages/stage_villa_mirror_alpha.h"

/* Minimal RSP display list (pipe sync, geometry mode, end display list) */
static u32 sMirrorDummyDl[6] = {
    0xE7000000U, 0x00000000U,
    0xD9FFFFFFU, 0x00030000U,
    0xDF000000U, 0x00000000U
};

/* Base vertex coordinates (two identical 15-vertex grids) for the waving mirror/curtain mesh */
static const Vec3s sMirrorWaveVerts[30] = {
    { -160, 340,  10 }, { -100, 340,  30 }, {  -30, 340,  20 }, {   40, 340,  30 }, {  100, 340,  10 },
    { -170, 180,  20 }, { -100, 180,  60 }, {  -30, 180,  40 }, {   40, 180,  60 }, {  110, 180,  20 },
    { -180,   0,  30 }, { -100,   0, 100 }, {  -30,   0,  60 }, {   40,   0, 100 }, {  120,   0,  30 },
    { -160, 340,  10 }, { -100, 340,  30 }, {  -30, 340,  20 }, {   40, 340,  30 }, {  100, 340,  10 },
    { -170, 180,  20 }, { -100, 180,  60 }, {  -30, 180,  40 }, {   40, 180,  60 }, {  110, 180,  20 },
    { -180,   0,  30 }, { -100,   0, 100 }, {  -30,   0,  60 }, {   40,   0, 100 }, {  120,   0,  30 }
};

/* Track IDs queried when initializing the mirror room door controller */
static const u16 sDoorTrackIds[2] = { 5, 1 };

static void *SegOffsetToPtr(u32 seg_addr) {
    void *ptr = NULL;

    memcpy(&ptr, &seg_addr, sizeof(seg_addr) < sizeof(ptr) ? sizeof(seg_addr) : sizeof(ptr));
    return ptr;
}

static s16 *ResolveSegHalfword(u32 seg_addr, s32 work_mem) {
    return WorldGen_Leaf_0139(SegOffsetToPtr(seg_addr), work_mem);
}

void * StageVillaMirror_Leaf_0027(void *node) {
    VillaMirrorActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);
    VillaMirrorStateSlot *slot = &actor->state_stack[depth];

    actor->state_depth = depth;
    slot->sub_step++;

    switch (slot->state_id) {
        case VILLA_MIRROR_WAVE_INIT:
            StageVillaMirror_Leaf_0028(actor);
            break;
        case VILLA_MIRROR_WAVE_SPAWN:
            StageVillaMirror_Math_0029(actor);
            break;
        case VILLA_MIRROR_WAVE_IDLE:
            StageVillaMirror_Leaf_0030(actor);
            break;
        case VILLA_MIRROR_WAVE_SPAWN_CURTAIN:
            StageVillaMirror_Math_0031(actor);
            break;
        case VILLA_MIRROR_WAVE_ANIMATE:
            StageVillaMirror_Math_0032(actor);
            break;
        default:
            break;
    }

    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void StageVillaMirror_Leaf_0028(void *node) {
    VillaMirrorActor *actor = node;
    u16 type = actor->spawn_data->type;

    if ((type == 1) || (type == 2)) {
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        return;
    }
    CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 3);
}

void StageVillaMirror_Math_0029(void *node) {
    VillaMirrorActor *actor = node;
    VillaMirrorSpawnData *spawn_data = actor->spawn_data;
    VillaMirrorFigure *fig;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->fig = fig;
    if (fig == NULL) {
        actor->callback(actor);
        return;
    }

    WorldGen_Leaf_0036(actor, fig);
    fig->work_mem = gWorkMem_0473;
    fig->draw_list = osVirtualToPhysical(sMirrorDummyDl);
    fig->asset_addr = CVL_SEG06_OFF_024C20;
    WorldGen_Step_0138(fig, SegOffsetToPtr(CVL_SEG06_OFF_024C20));

    if (spawn_data->type & 1) {
        fig->scale.x = -0.100000001f;
        fig->pos.x = (f32)(fig->pos.x + 8.0);
    } else {
        fig->pos.x = (f32)(fig->pos.x - 8.0);
    }

    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

void StageVillaMirror_Leaf_0030(void *node) {
    VillaMirrorActor *actor = node;
    VillaMirrorFigure *fig = actor->fig;
    u32 env_color = 0;
    s32 room_id = 0;

    memcpy(&env_color, &gGameState.state_field_2B0C, sizeof(env_color));
    memcpy(&fig->color_bytes, &env_color, sizeof(env_color));
    memcpy(&room_id, &gGameState.state_field_007C, sizeof(room_id));
    fig->active_room = room_id;

    if (WorldGen_Step_0034(actor, &fig->pos) != 0) {
        actor->callback(actor);
    }
}

void StageVillaMirror_Math_0031(void *node) {
    VillaMirrorActor *actor = node;
    VillaMirrorSpawnData *spawn_data = actor->spawn_data;
    VillaMirrorFigure *fig;
    VillaMirrorFigure *sub_fig;
    Vec3f audio_pos;
    s32 audio_handle;

    fig = CoreObj_Math_0131(0x10, gWorkMem_0319[0]);
    actor->fig = fig;
    if (fig == NULL) {
        actor->callback(actor);
        return;
    }

    WorldGen_Leaf_0036(actor, fig);
    fig->flags |= 0x80U;
    fig->asset_addr = CVL_SEG06_OFF_0249D0;
    fig->work_mem = gWorkMem_0473;

    sub_fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->sub_fig = sub_fig;
    if (sub_fig == NULL) {
        return;
    }

    WorldGen_Leaf_0036(actor, sub_fig);
    sub_fig->pos.y = (f32)(sub_fig->pos.y + 34.0);
    sub_fig->asset_addr = CVL_SEG06_OFF_024B28;
    sub_fig->work_mem = gWorkMem_0473;
    WorldGen_Step_0138(sub_fig, SegOffsetToPtr(CVL_SEG06_OFF_024B28));

    audio_pos.x = spawn_data->pos.x;
    audio_pos.y = 100.0f;
    audio_pos.z = -310.0f;
    audio_handle = Archive_Step_0209(0x23FU, &audio_pos);
    actor->audio_handle = audio_handle;
    if (Archive_Step_0220(audio_handle) != 0) {
        Archive_Math_0214(actor->audio_handle, 10.0f, 100.0f);
        Archive_Math_0215(actor->audio_handle, 2.0f, 0.0f);
        actor->saved_callback = actor->callback;
        actor->callback = StageVillaMirror_Step_0033;
    }

    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

s32 StageVillaMirror_Math_0032(void *node) {
    VillaMirrorActor *actor = node;
    VillaMirrorFigure *fig = actor->fig;
    u32 timer;
    f32 z_amp;

    if (WorldGen_Step_0034(actor, &fig->pos) != 0) {
        actor->callback(actor);
    }

    timer = actor->timer;
    z_amp = (timer < 0xCDU) ? 20.0f : 10.0f;

    if (timer < 0x100U) {
        u32 front_z_addr = CVL_SEG06_OFF_018664;
        u32 front_y_addr = CVL_SEG06_OFF_018662;
        u32 back_z_addr = CVL_SEG06_OFF_018754;
        u32 back_y_addr = CVL_SEG06_OFF_018752;
        s32 phase_step = 0x280;
        s32 idx;
        f32 z_amp_bottom;

        for (idx = 0; idx < 5; idx++) {
            const Vec3s *base_front = &sMirrorWaveVerts[5 + idx];
            const Vec3s *base_back = &sMirrorWaveVerts[20 + idx];
            s16 *vtx_coord;

            vtx_coord = ResolveSegHalfword(front_z_addr, fig->work_mem);
            *vtx_coord = (s16)(base_front->z + (s32)(z_amp * (sins((u16)(phase_step * actor->timer)) / 32768.0f)));

            vtx_coord = ResolveSegHalfword(back_z_addr, fig->work_mem);
            *vtx_coord = (s16)(base_back->z + (s32)(z_amp * (sins((u16)(phase_step * actor->timer)) / 32768.0f)));

            vtx_coord = ResolveSegHalfword(front_y_addr, fig->work_mem);
            *vtx_coord = (s16)(base_front->y + (s32)(5.0 * (sins((u16)(actor->timer << 7)) / 32768.0f)));

            vtx_coord = ResolveSegHalfword(back_y_addr, fig->work_mem);
            *vtx_coord = (s16)(base_back->y + (s32)(5.0 * (sins((u16)(actor->timer << 7)) / 32768.0f)));

            front_z_addr += 0x10U;
            front_y_addr += 0x10U;
            back_z_addr += 0x10U;
            back_y_addr += 0x10U;
            phase_step += 0x80;
        }

        z_amp_bottom = z_amp * 2.0f;
        front_z_addr = CVL_SEG06_OFF_0186B4;
        front_y_addr = CVL_SEG06_OFF_0186B2;
        back_z_addr = CVL_SEG06_OFF_0187A4;
        back_y_addr = CVL_SEG06_OFF_0187A2;

        for (idx = 0; back_y_addr != CVL_SEG06_OFF_0187F2; idx++) {
            const Vec3s *base_front = &sMirrorWaveVerts[10 + idx];
            const Vec3s *base_back = &sMirrorWaveVerts[25 + idx];
            s16 *vtx_coord;

            vtx_coord = ResolveSegHalfword(front_z_addr, fig->work_mem);
            *vtx_coord = (s16)(base_front->z + (s32)(z_amp_bottom * (sins((u16)(0x500U * actor->timer)) / 32768.0f)));

            vtx_coord = ResolveSegHalfword(back_z_addr, fig->work_mem);
            *vtx_coord = (s16)(base_back->z + (s32)(z_amp_bottom * (sins((u16)(0x500U * actor->timer)) / 32768.0f)));

            vtx_coord = ResolveSegHalfword(front_y_addr, fig->work_mem);
            *vtx_coord = (s16)(base_front->y + (s32)(10.0 * (sins((u16)(actor->timer << 7)) / 32768.0f)));

            vtx_coord = ResolveSegHalfword(back_y_addr, fig->work_mem);
            *vtx_coord = (s16)(base_back->y + (s32)(10.0 * (sins((u16)(actor->timer << 7)) / 32768.0f)));

            front_z_addr += 0x10U;
            front_y_addr += 0x10U;
            back_z_addr += 0x10U;
            back_y_addr += 0x10U;
        }

        timer = actor->timer;
    }

    if (timer == 0x198U) {
        actor->timer = 0U;
        timer = 0U;
    }
    actor->timer = timer + 1U;
    return 0;
}

void StageVillaMirror_Step_0033(void *node) {
    VillaMirrorActor *actor = node;

    if (Archive_Step_0220(actor->audio_handle) != 0) {
        Archive_Step_0211(actor->audio_handle);
    }
    actor->saved_callback(actor);
}

void * StageVillaMirror_Leaf_0034(void *node) {
    VillaMirrorDoorActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);
    VillaMirrorStateSlot *slot = &actor->state_stack[depth];

    actor->state_depth = depth;
    slot->sub_step++;

    switch (slot->state_id) {
        case VILLA_MIRROR_DOOR_ALLOC:
            StageVillaMirror_Leaf_0035(actor);
            break;
        case VILLA_MIRROR_DOOR_SETUP:
            StageVillaMirror_Step_0036(actor);
            break;
        case VILLA_MIRROR_DOOR_WATCH:
            StageVillaMirror_Step_0037(actor);
            break;
        default:
            break;
    }

    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void StageVillaMirror_Leaf_0035(void *node) {
    VillaMirrorDoorActor *actor = node;

    if (CoreObj_Step_0067(actor, 0, 0x14U, 0) == NULL) {
        actor->callback(actor);
        return;
    }
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

s32 StageVillaMirror_Step_0036(void *node) {
    VillaMirrorDoorActor *actor = node;
    VillaMirrorDoorWork *work = actor->door_work;
    s32 i;

    for (i = 0; i < 2; i++) {
        work->tracks[i] = WorldGen_Step_0030((s32)sDoorTrackIds[i]);
    }
    work->door_handle = WorldGen_Step_0137(0x1CE, 0);

    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    WorldGen_Leaf_0039(actor);
    return 0;
}

void StageVillaMirror_Step_0037(void *node) {
    VillaMirrorDoorActor *actor = node;
    VillaMirrorDoorWork *work = actor->door_work;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (WorldGen_Leaf_0028(work->tracks[i]) != 0) {
            WorldMech_Leaf_0110(work->door_handle);
            return;
        }
        WorldMech_Leaf_0111(work->door_handle);
    }
}

void * StageVillaMirror_Leaf_0038(void *node) {
    VillaMirrorTimeActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);
    VillaMirrorStateSlot *slot = &actor->state_stack[depth];

    actor->time_ticks = (((((gGameState.state_field_285C * 7) + gGameState.state_field_285E + 1) & 1) * 0x278D00)
        + (gGameState.state_field_2860 * 0x1A5E0)
        + (gGameState.state_field_2862 * 0x708)
        + (gGameState.state_field_2864 * 0x1E)) / 100;

    actor->state_depth = depth;
    slot->sub_step++;

    switch (slot->state_id) {
        case VILLA_MIRROR_TIME_SYNC:
            StageVillaMirror_Step_0039(actor);
            break;
        case VILLA_MIRROR_TIME_WATCH:
            StageVillaMirror_Leaf_0040(actor);
            break;
        default:
            break;
    }

    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

s32 StageVillaMirror_Step_0039(void *node) {
    VillaMirrorTimeActor *actor = node;
    s32 ticks;

    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    ticks = actor->time_ticks;

    if (ticks < 0x14BE) {
        gWorkMem_0480 = 2U;
    } else if (ticks < 0x4B96) {
        gWorkMem_0480 = 0U;
        CoreObj_Leaf_0047(actor->state_stack, &actor->state_depth, 1);
    } else if (ticks < 0x79FE) {
        gWorkMem_0480 = 1U;
        CoreObj_Leaf_0047(actor->state_stack, &actor->state_depth, 2);
    } else if (ticks < 0xB0D6) {
        gWorkMem_0480 = 0U;
        CoreObj_Leaf_0047(actor->state_stack, &actor->state_depth, 3);
    } else {
        gWorkMem_0480 = 2U;
    }

    WorldGen_Leaf_0039(actor);
    return 0;
}

void * StageVillaMirror_Leaf_0040(void *node) {
    VillaMirrorTimeActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);
    VillaMirrorStateSlot *slot = &actor->state_stack[depth];

    actor->state_depth = depth;
    slot->sub_step++;

    switch (slot->state_id) {
        case VILLA_MIRROR_DAY_MORNING:
            StageVillaMirror_Leaf_0041(actor);
            break;
        case VILLA_MIRROR_DAY_AFTERNOON:
            StageVillaMirror_Leaf_0042(actor);
            break;
        case VILLA_MIRROR_DAY_EVENING:
            StageVillaMirror_Leaf_0043(actor);
            break;
        case VILLA_MIRROR_DAY_NIGHT:
            StageVillaMirror_Leaf_0044(actor);
            break;
        default:
            break;
    }

    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void StageVillaMirror_Leaf_0041(void *node) {
    VillaMirrorTimeActor *actor = node;

    if ((actor->time_ticks < 0xB0D6) && (actor->time_ticks >= 0x14BF)) {
        gWorkMem_0480 = 0U;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageVillaMirror_Leaf_0042(void *node) {
    VillaMirrorTimeActor *actor = node;

    if (actor->time_ticks >= 0x4B97) {
        gWorkMem_0480 = 1U;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageVillaMirror_Leaf_0043(void *node) {
    VillaMirrorTimeActor *actor = node;

    if (actor->time_ticks >= 0x79FF) {
        gWorkMem_0480 = 0U;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageVillaMirror_Leaf_0044(void *node) {
    VillaMirrorTimeActor *actor = node;

    if (actor->time_ticks >= 0xB0D7) {
        gWorkMem_0480 = 2U;
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 0);
    }
}

void * StageVillaMirror_Leaf_0045(void *node) {
    VillaMirrorActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);
    VillaMirrorStateSlot *slot = &actor->state_stack[depth];

    actor->state_depth = depth;
    slot->sub_step++;

    switch (slot->state_id) {
        case VILLA_MIRROR_GLOW_SPAWN:
            StageVillaMirror_Math_0046(actor);
            break;
        case VILLA_MIRROR_GLOW_RUN:
            StageVillaMirror_Math_0047(actor);
            break;
        case VILLA_MIRROR_GLOW_DONE:
            StageVillaMirror_Leaf_0052(actor);
            break;
        default:
            break;
    }

    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void StageVillaMirror_Math_0046(void *node) {
    VillaMirrorActor *actor = node;
    VillaMirrorSpawnData *spawn_data = actor->spawn_data;
    u32 raw_model_ptr = 0;
    void *model_ptr = NULL;
    VillaMirrorFigure *fig;
    s32 full_color = -1;

    memcpy(&raw_model_ptr, gStaticData_1621, sizeof(raw_model_ptr));
    memcpy(&model_ptr, &raw_model_ptr,
           sizeof(raw_model_ptr) < sizeof(model_ptr) ? sizeof(raw_model_ptr) : sizeof(model_ptr));

    fig = CoreObj_Math_0131(4, model_ptr);
    actor->fig = fig;
    if (fig == NULL) {
        actor->callback(actor);
        return;
    }

    fig->flags |= 0x8E0U;
    fig->pos.x = spawn_data->pos.x;
    fig->pos.y = spawn_data->pos.y;
    fig->scale.x = 0.0599999987f;
    fig->scale.y = 0.0599999987f;
    fig->scale.z = 0.0599999987f;
    fig->pos.z = spawn_data->pos.z;
    memcpy(&fig->color_bytes, &full_color, sizeof(full_color));
    fig->asset_addr = CVL_SEG06_OFF_003AC8 | 0x40000000U;
    fig->work_mem = gWorkMem_0475;

    actor->alpha = 255.0f;
    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

void * StageVillaMirror_Math_0047(void *node) {
    VillaMirrorActor *actor = node;
    VillaMirrorFigure *fig = actor->fig;
    s16 depth = (s16)(actor->state_depth + 1);
    VillaMirrorStateSlot *slot = &actor->state_stack[depth];
    f32 alpha_f;
    u8 alpha_byte;

    actor->state_depth = depth;
    slot->sub_step++;

    switch (slot->state_id) {
        case VILLA_MIRROR_FADE_IN:
            StageVillaMirror_Leaf_0048(actor);
            break;
        case VILLA_MIRROR_FADE_WAIT_EXIT:
            StageVillaMirror_Leaf_0049(actor);
            break;
        case VILLA_MIRROR_FADE_OUT:
            StageVillaMirror_Leaf_0050(actor);
            break;
        case VILLA_MIRROR_FADE_WAIT_ACTIVE:
            StageVillaMirror_Leaf_0051(actor);
            break;
        default:
            break;
    }

    alpha_f = actor->alpha;
    actor->state_depth = (s16)(actor->state_depth - 1);

    if (alpha_f < 0.0f) {
        alpha_byte = 0xFFU;
    } else {
        alpha_byte = (u8)(u32)alpha_f;
    }
    fig->color_bytes[3] = alpha_byte;

    if (gWorkMem_0480 != 1U) {
        fig->type_id |= CVL_FLAG_HIGH_BIT16;
    } else {
        s16 mech_state = WorldMech_Leaf_0039();

        if (mech_state >= 0) {
            fig->type_id &= (u16)(~CVL_FLAG_HIGH_BIT16);
        } else {
            mech_state = 0;
            fig->type_id |= CVL_FLAG_HIGH_BIT16;
        }
        fig->mech_state = mech_state;
    }

    return NULL;
}

void StageVillaMirror_Leaf_0048(void *node) {
    VillaMirrorActor *actor = node;

    actor->alpha += 1.70000005f;
    if (255.0 < actor->alpha) {
        actor->alpha = 255.0f;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageVillaMirror_Leaf_0049(void *node) {
    VillaMirrorActor *actor = node;

    if (gWorkMem_0480 != 1U) {
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageVillaMirror_Leaf_0050(void *node) {
    VillaMirrorActor *actor = node;

    actor->alpha -= 1.70000005f;
    if (actor->alpha < 0.0) {
        actor->alpha = 0.0f;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageVillaMirror_Leaf_0051(void *node) {
    VillaMirrorActor *actor = node;

    if (gWorkMem_0480 == 1U) {
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 0);
    }
}

void StageVillaMirror_Leaf_0052(void *node) {
    VillaMirrorActor *actor = node;

    actor->callback(actor);
}
