/*
 * Breakable stage mechanism containers, hit-collapse handlers, and item drop spawners.
 */

#include "game_api.h"
#include "world/stage_mechanisms_gamma.h"

#define MECH_FALL_ACCEL (1.0 / 90.0)
#define MECH_GLOW_UNIT (1.0 / 256.0)
#define MECH_SCATTER_UNIT 0.0001
#define MECH_GLOW_COLOR_BITS 0xE6148CFFU

void WorldMech_Math_0078(void *node) {
    WorldMechObject *obj = node;
    WorldMechState *mech_state = obj->mech_state;
    WorldMechCollider *col = mech_state->collider;
    WorldMechPlacement *placement = mech_state->placement;
    StageMechanismsGammaWorldMechFigure *fig = obj->fig;
    void *raw_defs = gStaticData_1543;
    const WorldMechSingleMeshDef *defs = raw_defs;
    const WorldMechSingleMeshDef *def = &defs[placement->table_index];
    void *player_fig = NULL;

    if (UiSprite_Step_0162(mech_state->glow_sprite) == NULL) {
        mech_state->glow_sprite = NULL;
    }

    memcpy(&player_fig, &gWorkMem_0460, sizeof(player_fig));
    if (WorldMech_Leaf_0099(player_fig, fig, 500.0f) != 0) {
        if ((mech_state->glow_sprite == NULL) && (def->flags_18 & 2)) {
            Vec3f glow_pos;
            void *sprite;

            glow_pos.x = fig->pos.x;
            glow_pos.y = (f32)(fig->pos.y + ((f64)(def->glow_packed & 0xFFFFU) * MECH_GLOW_UNIT));
            glow_pos.z = fig->pos.z;
            sprite = UiSprite_Step_0113(0x13, 0x13, &glow_pos, 0x20800000);
            mech_state->glow_sprite = sprite;
            if (sprite != NULL) {
                f32 scale = (f32)((f64)(def->glow_packed >> 16) * MECH_GLOW_UNIT);
                Vec3f glow_scale;
                s32 color_bits = 0;
                u32 raw_color = MECH_GLOW_COLOR_BITS;

                glow_scale.x = scale;
                glow_scale.y = scale;
                glow_scale.z = scale;
                memcpy(&color_bits, &raw_color, sizeof(color_bits));
                UiSprite_Step_0140(mech_state->glow_sprite, 0x20, 0x40);
                UiSprite_Math_0138(mech_state->glow_sprite, &glow_scale, 0x8000);
                UiSprite_Step_0144(mech_state->glow_sprite, -1, 0x800);
                UiSprite_Step_0144(mech_state->glow_sprite, color_bits, 0x400);
            }
        }
    }

    if (WorldMech_Math_0098(obj) != 0) {
        mech_state->saved_collider_flags = col->flags_00;
        col->flags_00 &= 0xF5FF;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 4);
        return;
    }

    if (col->hit_flag != 0) {
        f32 vfx_height;

        Archive_Math_0176(def->sfx_id, &fig->pos);
        GfxVfx_Step_0051(col);
        if (mech_state->glow_sprite != NULL) {
            void (*cleanup_fn)(void) = WorldMech_Leaf_0102;
            void *cleanup_ptr = NULL;

            memcpy(&cleanup_ptr, &cleanup_fn, sizeof(cleanup_ptr));
            UiSprite_Step_0152(mech_state->glow_sprite, cleanup_ptr);
            UiSprite_Step_0147(mech_state->glow_sprite, 0xC);
            UiSprite_Step_0153(mech_state->glow_sprite);
            mech_state->glow_sprite = NULL;
        }
        mech_state->fade_timer = 0xFFFF;
        col->flags_00 &= 0xF5FF;
        vfx_height = (f32)((f64)def->vfx_param_16 / 10.0);
        WorldMech_Leaf_0100(
            fig,
            (f32)((f64)def->vfx_param_14 / 10.0),
            vfx_height,
            def->vfx_count,
            (s32)((f64)vfx_height * 0.5)
        );
        fig->dlist_phys = osVirtualToPhysical(def->dlist_ptr);

        if ((placement->bitflag_id == 0) || (CoreObj_Leaf_0106(gWorkMem_0431, placement->bitflag_id) == 0)) {
            if (placement->drop_item_id != 0) {
                f32 forward_offset = 0.0f;
                StageMechanismsGammaWorldMechDropSlot *drop = mech_state->drop_slots;
                Vec3f drop_pos;
                u16 angle;

                if ((placement->table_index == 0xA) || (placement->table_index == 0xB) || (placement->table_index == 0xC)) {
                    forward_offset = 3.0f;
                }
                angle = (u16)((fig->rot.y + 0x4000) & 0xFFFF);
                drop_pos.x = fig->pos.x - (((f32)coss(angle) / 32768.0f) * forward_offset);
                drop_pos.y = fig->pos.y + (f32)def->drop_y_offset;
                angle = (u16)((fig->rot.y + 0x4000) & 0xFFFF);
                drop_pos.z = (((f32)sins(angle) / 32768.0f) * forward_offset) + fig->pos.z;
                drop->drop_handle = WorldMech_Math_0103(
                    obj,
                    &drop_pos,
                    placement->drop_item_id,
                    placement->drop_param,
                    placement->bitflag_id
                );
                drop->peak_y = fig->pos.y + (f32)def->drop_y_offset;
                drop->base_y = fig->pos.y;
            }
        }
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void WorldMech_Leaf_0079(void *node) {
    WorldMechObject *obj = node;
    WorldMechState *mech_state = obj->mech_state;
    StageMechanismsGammaWorldMechFigure *fig = obj->fig;

    if (mech_state->fade_timer == 0) {
        fig->flags_00 |= 0x8000U;
        obj->callback(obj);
        return;
    }

    mech_state->fall_speed = (f32)((f64)mech_state->fall_speed + MECH_FALL_ACCEL);
    fig->pos.y -= mech_state->fall_speed;
    fig->color_18.a = (u8)(mech_state->fade_timer >> 8);
    mech_state->fade_timer -= 0x888;
    if (mech_state->fade_timer < 0) {
        mech_state->fade_timer = 0;
    }
}

void *WorldMech_Step_0080(void *node) {
    WorldMechObject *obj = node;
    WorldMechState *mech_state = obj->mech_state;
    StageMechanismsGammaWorldMechFigure *fig = obj->fig;
    void *raw_gs = &gGameState;
    WorldMechGameStateView *gs = raw_gs;
    void *raw_table = gStaticData_1550;
    WorldMechStateFn3 *state_table = raw_table;
    StageMechanismsGammaWorldMechStateSlot *slot;

    if (mech_state->glow_sprite != NULL) {
        if (UiSprite_Step_0162(mech_state->glow_sprite) == NULL) {
            mech_state->glow_sprite = NULL;
        }
    }

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->callback(obj);
        return NULL;
    }

    fig->color_18 = gs->fog_color;
    fig->color_24 = gs->ambient_color;
    obj->state_depth++;
    slot = &obj->state_stack[obj->state_depth];
    slot->substate++;
    state_table[slot->state_id](obj, &gGameState, fig);
    obj->state_depth--;
    return NULL;
}

void WorldMech_Math_0081(void *node) {
    WorldMechObject *obj = node;
    WorldMechState *mech_state = obj->mech_state;
    StageMechanismsGammaWorldMechFigure *fig = obj->fig;
    StageMechanismsGammaWorldMechFigure *secondary_fig;
    WorldMechPlacement *placement = mech_state->placement;
    void *raw_defs = gStaticData_1544;
    const WorldMechPairDef *defs = raw_defs;
    const WorldMechPairDef *def = &defs[placement->table_index - 13];
    void *raw_gs = &gGameState;
    WorldMechGameStateView *gs = raw_gs;
    WorldMechCollider *col;
    s32 col_type;

    WorldGen_Leaf_0036(obj, fig);
    fig->model_id = def->model_id;
    fig->dlist_phys = osVirtualToPhysical(def->dlist_04);
    fig->flags_02 |= 0x940;
    fig->bank_ptr = def->bank_0C;
    fig->color_18 = gs->fog_color;
    fig->color_18.a = 0xFF;
    fig->color_24 = gs->ambient_color;

    secondary_fig = CoreObj_Math_0131(0x10, gWorkMem_0319[0]);
    obj->secondary_fig = secondary_fig;
    WorldGen_Leaf_0036(obj, secondary_fig);
    secondary_fig->model_id = def->model_id;
    secondary_fig->dlist_phys = osVirtualToPhysical(def->dlist_04);
    secondary_fig->flags_02 |= 0x900;
    secondary_fig->bank_ptr = def->bank_10;
    secondary_fig->color_18 = gs->fog_color;
    secondary_fig->color_18.a = 0xFF;
    secondary_fig->color_24 = gs->ambient_color;

    col_type = (def->flags_1C & 4) ? 2 : 0xA;
    col = GfxVfx_Step_0012(secondary_fig, 1, (col_type << 8) & 0xFFFF);
    if (col != NULL) {
        mech_state->collider = col;
        col->active_0D = 1;
        col->kind_04 = 1;
        col->flags_0A = (u16)((col->flags_0A & 0xF9FF) | 0x200);
        col->flags_0A = (u16)((col->flags_0A & 0xFFFC) | 3);
        col->weight_08 = 0x3E8;
        col->offset_x = 0;
        col->offset_y = 0;
        col->offset_z = 0;
        col->center_x = 0.0f;
        col->center_z = 0.0f;
        col->radius_x = (f32)def->col_radius_x;
        col->radius_y = (f32)def->col_radius_y;
        col->radius_z = (f32)def->col_radius_z;
    }

    if (def->flags_1C & 2) {
        Vec3f glow_pos;
        void *sprite;

        glow_pos.x = secondary_fig->pos.x;
        glow_pos.y = (f32)(secondary_fig->pos.y + ((f64)(def->glow_packed & 0xFFFFU) * MECH_GLOW_UNIT));
        glow_pos.z = secondary_fig->pos.z;
        sprite = UiSprite_Step_0113(0xD, 0xD, &glow_pos, 0x20800000);
        mech_state->glow_sprite = sprite;
        if (sprite != NULL) {
            f32 scale = (f32)((f64)(def->glow_packed >> 16) * MECH_GLOW_UNIT);
            Vec3f glow_scale;

            glow_scale.x = scale;
            glow_scale.y = scale;
            glow_scale.z = scale;
            UiSprite_Math_0138(mech_state->glow_sprite, &glow_scale, 0x8000);
            UiSprite_Step_0142(mech_state->glow_sprite, 0x14, 0, 0x32);
            UiSprite_Step_0140(mech_state->glow_sprite, 0x20, 0x40);
        }
    }

    mech_state->saved_callback = obj->callback;
    obj->callback = WorldMech_Step_0097;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void WorldMech_Math_0082(void *node) {
    WorldMechObject *obj = node;
    WorldMechState *mech_state = obj->mech_state;
    WorldMechCollider *col = mech_state->collider;
    WorldMechPlacement *placement = mech_state->placement;
    StageMechanismsGammaWorldMechFigure *fig = obj->fig;
    void *raw_defs = gStaticData_1544;
    const WorldMechPairDef *defs = raw_defs;
    const WorldMechPairDef *def = &defs[placement->table_index - 13];
    void *player_fig = NULL;

    if (UiSprite_Step_0162(mech_state->glow_sprite) == NULL) {
        mech_state->glow_sprite = NULL;
    }

    memcpy(&player_fig, &gWorkMem_0460, sizeof(player_fig));
    if (WorldMech_Leaf_0099(player_fig, fig, 500.0f) != 0) {
        if ((mech_state->glow_sprite == NULL) && (def->flags_1C & 2)) {
            Vec3f glow_pos;
            void *sprite;

            glow_pos.x = fig->pos.x;
            glow_pos.y = (f32)(fig->pos.y + ((f64)(def->glow_packed & 0xFFFFU) * MECH_GLOW_UNIT));
            glow_pos.z = fig->pos.z;
            sprite = UiSprite_Step_0113(0xD, 0xD, &glow_pos, 0x20800000);
            mech_state->glow_sprite = sprite;
            if (sprite != NULL) {
                f32 scale = (f32)((f64)(def->glow_packed >> 16) * MECH_GLOW_UNIT);
                Vec3f glow_scale;

                glow_scale.x = scale;
                glow_scale.y = scale;
                glow_scale.z = scale;
                UiSprite_Step_0140(mech_state->glow_sprite, 0x20, 0x40);
                UiSprite_Math_0138(mech_state->glow_sprite, &glow_scale, 0x8000);
                UiSprite_Step_0142(mech_state->glow_sprite, 0x14, 0, 0x32);
            }
        }
    }

    if (WorldMech_Math_0098(obj) != 0) {
        mech_state->saved_collider_flags = col->flags_00;
        col->flags_00 &= 0xF5FF;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 4);
        return;
    }

    if (col->hit_flag != 0) {
        StageMechanismsGammaWorldMechFigure *secondary_fig = obj->secondary_fig;
        f32 vfx_height;
        u32 dlist_phys;

        fig = obj->fig;
        Archive_Math_0176(def->sfx_id, &fig->pos);
        GfxVfx_Step_0051(col);
        if (mech_state->glow_sprite != NULL) {
            void (*cleanup_fn)(void) = WorldMech_Leaf_0102;
            void *cleanup_ptr = NULL;

            memcpy(&cleanup_ptr, &cleanup_fn, sizeof(cleanup_ptr));
            UiSprite_Step_0152(mech_state->glow_sprite, cleanup_ptr);
            UiSprite_Step_0147(mech_state->glow_sprite, 0xC);
            UiSprite_Step_0153(mech_state->glow_sprite);
            mech_state->glow_sprite = NULL;
        }
        mech_state->fade_timer = 0xFFFF;
        col->flags_00 &= 0xF5FF;
        vfx_height = (f32)((f64)def->col_radius_z / 10.0);
        WorldMech_Leaf_0100(
            fig,
            (f32)((f64)def->col_radius_y / 10.0),
            vfx_height,
            def->vfx_count,
            (s32)((f64)vfx_height * 0.5)
        );
        dlist_phys = osVirtualToPhysical(def->dlist_08);
        secondary_fig->dlist_phys = dlist_phys;
        fig->dlist_phys = dlist_phys;

        if ((placement->bitflag_id == 0) || (CoreObj_Leaf_0106(gWorkMem_0431, placement->bitflag_id) == 0)) {
            if (placement->drop_item_id != 0) {
                StageMechanismsGammaWorldMechDropSlot *drop = mech_state->drop_slots;
                Vec3f drop_pos;

                drop_pos.x = fig->pos.x;
                drop_pos.y = fig->pos.y + (f32)def->drop_y_offset;
                drop_pos.z = fig->pos.z;
                drop->drop_handle = WorldMech_Math_0103(
                    obj,
                    &drop_pos,
                    placement->drop_item_id,
                    placement->drop_param,
                    placement->bitflag_id
                );
                drop->peak_y = fig->pos.y + (f32)def->drop_y_offset;
                drop->base_y = fig->pos.y;
            }
        }
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void WorldMech_Leaf_0083(void *node) {
    WorldMechObject *obj = node;
    WorldMechState *mech_state = obj->mech_state;
    StageMechanismsGammaWorldMechFigure *fig = obj->fig;
    StageMechanismsGammaWorldMechFigure *secondary_fig = obj->secondary_fig;

    if (mech_state->fade_timer == 0) {
        fig->flags_00 |= 0x8000U;
        secondary_fig->flags_00 |= 0x8000U;
        obj->callback(obj);
        return;
    }

    mech_state->fall_speed = (f32)((f64)mech_state->fall_speed + MECH_FALL_ACCEL);
    fig->pos.y -= mech_state->fall_speed;
    fig->color_18.a = (u8)(mech_state->fade_timer >> 8);
    secondary_fig->pos.y -= mech_state->fall_speed;
    secondary_fig->color_18.a = (u8)(mech_state->fade_timer >> 8);
    mech_state->fade_timer -= 0x888;
    if (mech_state->fade_timer < 0) {
        mech_state->fade_timer = 0;
    }
}

void *WorldMech_Leaf_0084(void *node) {
    WorldMechObject *obj = node;
    void *raw_table = gStaticData_1551;
    WorldMechStateFn1 *state_table = raw_table;
    StageMechanismsGammaWorldMechStateSlot *slot;

    obj->state_depth++;
    slot = &obj->state_stack[obj->state_depth];
    slot->substate++;
    state_table[slot->state_id](obj);
    obj->state_depth--;
    return NULL;
}

void WorldMech_Leaf_0085(void *node) {
    WorldMechObject *obj = node;

    if (CoreObj_Step_0067(obj, 0, 0x28, 0) == NULL) {
        obj->callback(obj);
        return;
    }
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void WorldMech_Step_0086(void *node) {
    WorldMechObject *obj = node;
    WorldMechState *mech_state = obj->mech_state;
    WorldMechMapActor *map_actor = obj->map_actor;
    s16 stage_idx = 0;
    void *raw_stage_tables = gStaticData_1547;
    const WorldMechClusterPlacement * const *stage_tables = raw_stage_tables;
    const WorldMechClusterPlacement *entry;
    StageMechanismsGammaWorldMechFigure *fig;

    memcpy(&stage_idx, &gWorkMem_0445, sizeof(stage_idx));
    entry = &stage_tables[stage_idx][map_actor->entry_index];
    mech_state->drop_slots = NULL;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->fig = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return;
    }

    WorldGen_Leaf_0036(obj, fig);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);

    switch (entry->table_index) {
        case MECH_CLUSTER_PAIRED_0:
            obj->secondary_fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
            if (obj->secondary_fig == NULL) {
                obj->callback(obj);
                return;
            }
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);
            break;
        case MECH_CLUSTER_VARIANT_1:
        case MECH_CLUSTER_VARIANT_2:
        case MECH_CLUSTER_VARIANT_3:
        case MECH_CLUSTER_VARIANT_4:
        case MECH_CLUSTER_VARIANT_5:
        case MECH_CLUSTER_VARIANT_6:
        case MECH_CLUSTER_VARIANT_7:
        case MECH_CLUSTER_VARIANT_8:
        case MECH_CLUSTER_VARIANT_9:
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 3);
            break;
        default:
            obj->callback(obj);
            break;
    }

    WorldGen_Leaf_0039(obj);
}

void *WorldMech_Step_0087(void *node) {
    WorldMechObject *obj = node;
    StageMechanismsGammaWorldMechFigure *fig = obj->fig;
    StageMechanismsGammaWorldMechFigure *secondary_fig = obj->secondary_fig;
    void *raw_gs = &gGameState;
    WorldMechGameStateView *gs = raw_gs;
    void *raw_table = gStaticData_1552;
    WorldMechStateFn4 *state_table = raw_table;
    StageMechanismsGammaWorldMechStateSlot *slot;

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->callback(obj);
        return NULL;
    }

    fig->color_18 = gs->fog_color;
    fig->color_24 = gs->ambient_color;
    secondary_fig->color_18 = gs->fog_color;
    secondary_fig->color_24 = gs->ambient_color;
    obj->state_depth++;
    slot = &obj->state_stack[obj->state_depth];
    slot->substate++;
    state_table[slot->state_id](obj, &gGameState, fig, secondary_fig);
    obj->state_depth--;
    return NULL;
}

s32 WorldMech_Math_0088(void *node) {
    WorldMechObject *obj = node;
    WorldMechState *mech_state = obj->mech_state;
    StageMechanismsGammaWorldMechFigure *fig = obj->fig;
    StageMechanismsGammaWorldMechFigure *secondary_fig = obj->secondary_fig;
    s16 stage_idx = 0;
    void *raw_stage_tables = gStaticData_1547;
    const WorldMechClusterPlacement * const *stage_tables = raw_stage_tables;
    const WorldMechClusterPlacement *entry;
    void *raw_defs = gStaticData_1545;
    const WorldMechClusterDef *defs = raw_defs;
    const WorldMechClusterDef *def;
    void *raw_gs = &gGameState;
    WorldMechGameStateView *gs = raw_gs;
    WorldMechCollider *col;
    StageMechanismsGammaWorldMechDropSlot *drop_slots;
    s32 col_type;
    s32 i;

    memcpy(&stage_idx, &gWorkMem_0445, sizeof(stage_idx));
    entry = &stage_tables[stage_idx][obj->map_actor->entry_index];
    def = &defs[entry->table_index];

    if ((entry->bitflag_id != 0) && (CoreObj_Leaf_0106(gWorkMem_0431, entry->bitflag_id) != 0)) {
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 3);
        return 0;
    }

    fig->flags_00 |= 0x200;
    WorldGen_Leaf_0036(obj, fig);
    fig->model_id = def->model_id;
    fig->dlist_phys = osVirtualToPhysical(def->dlist_0C);
    fig->flags_02 |= 0x900;
    fig->bank_ptr = def->bank_14;
    fig->color_18 = gs->fog_color;
    fig->color_18.a = 0xFF;
    fig->color_24 = gs->ambient_color;
    WorldGen_Step_0138(fig, def->bank_14);

    WorldGen_Leaf_0036(obj, secondary_fig);
    secondary_fig->model_id = def->model_id;
    secondary_fig->dlist_phys = osVirtualToPhysical(def->dlist_0C);
    secondary_fig->flags_02 |= 0x940;
    secondary_fig->bank_ptr = def->bank_18;
    memcpy(&secondary_fig->color_18, &gWorkMem_0471, sizeof(secondary_fig->color_18));
    secondary_fig->color_18.a = 0xFF;
    memcpy(&secondary_fig->color_24, &gWorkMem_0410, sizeof(secondary_fig->color_24));
    WorldGen_Step_0138(secondary_fig, def->bank_18);

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);

    if ((entry->bitflag_id != 0) && (CoreObj_Leaf_0106(gWorkMem_0431, entry->bitflag_id) != 0)) {
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 3);
        return 0;
    }

    if ((entry->bitflag_id != 0) && (CoreObj_Leaf_0106(gWorkMem_0431, entry->bitflag_id) != 0)) {
        col_type = 8;
    } else {
        col_type = (def->flags_24 & 4) ? 2 : 0xA;
    }

    col = GfxVfx_Step_0012(fig, 1, (col_type << 8) & 0xFFFF);
    if (col != NULL) {
        mech_state->collider = col;
        col->flags_0A = (u16)((col->flags_0A & 0xF9FF) | 0x200);
        col->flags_0A = (u16)((col->flags_0A & 0xFFFC) | 3);
        col->active_0D = 1;
        col->kind_04 = 1;
        col->weight_08 = 0x3E8;
        col->offset_x = 0;
        col->offset_y = 0;
        col->offset_z = 0;
        col->center_x = 0.0f;
        col->center_z = 0.0f;
        col->radius_x = (f32)def->col_radius_x;
        col->radius_y = (f32)def->col_radius_y;
        col->radius_z = (f32)def->col_radius_z;
    }

    mech_state->saved_callback = obj->callback;
    obj->callback = WorldMech_Step_0097;
    mech_state->hit_delay = 3;

    drop_slots = CoreObj_Step_0067(obj, 0, (u32)entry->drop_count * 0x18U, 1);
    if (drop_slots == NULL) {
        obj->callback(obj);
        return 0;
    }

    mech_state->drop_slots = drop_slots;
    mech_state->drop_count = entry->drop_count;
    for (i = 0; i < (s32)entry->drop_count; i++) {
        drop_slots[i].state_06 = 0;
        drop_slots[i].drop_handle = 0;
        drop_slots[i].item_id = entry->drop_items[i];
    }
    return 0;
}

void WorldMech_Math_0089(void *node) {
    WorldMechObject *obj = node;
    WorldMechState *mech_state = obj->mech_state;
    WorldMechMapActor *map_actor = obj->map_actor;
    WorldMechCollider *col = mech_state->collider;

    if (WorldMech_Math_0098(obj) != 0) {
        mech_state->saved_collider_flags = col->flags_00;
        col->flags_00 &= 0xF5FF;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 4);
        return;
    }

    if (col->hit_flag != 0) {
        GfxVfx_Step_0051(col);
        mech_state->hit_delay--;
        if (mech_state->hit_delay <= 0) {
            s16 stage_idx = 0;
            void *raw_stage_tables = gStaticData_1547;
            const WorldMechClusterPlacement * const *stage_tables = raw_stage_tables;
            const WorldMechClusterPlacement *entry;
            void *raw_defs = gStaticData_1545;
            const WorldMechClusterDef *defs = raw_defs;
            const WorldMechClusterDef *def;
            StageMechanismsGammaWorldMechFigure *fig;
            StageMechanismsGammaWorldMechFigure *secondary_fig;
            f32 vfx_height;
            u32 dlist_phys;

            memcpy(&stage_idx, &gWorkMem_0445, sizeof(stage_idx));
            entry = &stage_tables[stage_idx][map_actor->entry_index];
            def = &defs[entry->table_index];

            Bitset_SetBit(gWorkMem_0431, entry->bitflag_id);
            fig = obj->fig;
            secondary_fig = obj->secondary_fig;
            Archive_Math_0176(def->sfx_id, &fig->pos);
            mech_state->fade_timer = 0xFFFF;
            col->flags_00 &= 0xF5FF;
            vfx_height = (f32)((f64)def->col_radius_z / 10.0);
            WorldMech_Leaf_0100(
                fig,
                (f32)((f64)def->col_radius_y / 10.0),
                vfx_height,
                def->vfx_count,
                (s32)((f64)vfx_height * 0.5)
            );
            dlist_phys = osVirtualToPhysical(def->dlist_10);
            fig->dlist_phys = dlist_phys;
            secondary_fig->dlist_phys = dlist_phys;

            if (entry->drop_count != 0) {
                StageMechanismsGammaWorldMechDropSlot *drop_slots = mech_state->drop_slots;
                f32 drop_y_offset = (f32)((f64)def->col_radius_x / 10.0);
                s32 i;

                for (i = 0; i < (s32)entry->drop_count; i++) {
                    Vec3f drop_pos;
                    f64 rand_x = (f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * MECH_SCATTER_UNIT;
                    f64 rand_z;

                    drop_pos.x = (f32)((rand_x * (f64)def->scatter_range) / 2.0) + fig->pos.x;
                    drop_pos.y = fig->pos.y + drop_y_offset;
                    rand_z = (f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * MECH_SCATTER_UNIT;
                    drop_pos.z = (f32)((rand_z * (f64)def->scatter_range) / 2.0) + fig->pos.z;
                    drop_slots[i].drop_handle = WorldMech_Math_0103(
                        obj,
                        &drop_pos,
                        entry->drop_items[i],
                        0x4001,
                        0
                    );
                    drop_slots[i].peak_y = fig->pos.y + drop_y_offset;
                    drop_slots[i].base_y = fig->pos.y;
                }
            }
            CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        }
    }
}

void WorldMech_Leaf_0090(void *node) {
    WorldMechObject *obj = node;
    WorldMechState *mech_state = obj->mech_state;
    StageMechanismsGammaWorldMechFigure *fig = obj->fig;
    StageMechanismsGammaWorldMechFigure *secondary_fig = obj->secondary_fig;

    if (mech_state->fade_timer == 0) {
        fig->flags_00 |= 0x8000U;
        secondary_fig->flags_00 |= 0x8000U;
        obj->callback(obj);
        return;
    }

    mech_state->fall_speed = (f32)((f64)mech_state->fall_speed + MECH_FALL_ACCEL);
    fig->pos.y -= mech_state->fall_speed;
    fig->pos.y -= mech_state->fall_speed;
    fig->color_18.a = (u8)(mech_state->fade_timer >> 8);
    secondary_fig->color_18.a = (u8)(mech_state->fade_timer >> 8);
    mech_state->fade_timer -= 0x888;
    if (mech_state->fade_timer < 0) {
        mech_state->fade_timer = 0;
    }
}

void *WorldMech_Step_0091(void *node) {
    WorldMechObject *obj = node;
    StageMechanismsGammaWorldMechFigure *fig = obj->fig;
    void *raw_gs = &gGameState;
    WorldMechGameStateView *gs = raw_gs;
    void *raw_table = gStaticData_1553;
    WorldMechStateFn3 *state_table = raw_table;
    StageMechanismsGammaWorldMechStateSlot *slot;

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->callback(obj);
        return NULL;
    }

    fig->color_18 = gs->fog_color;
    fig->color_24 = gs->ambient_color;
    obj->state_depth++;
    slot = &obj->state_stack[obj->state_depth];
    slot->substate++;
    state_table[slot->state_id](obj, &gGameState, fig);
    obj->state_depth--;
    return NULL;
}

s32 WorldMech_Math_0092(void *node) {
    WorldMechObject *obj = node;
    StageMechanismsGammaWorldMechFigure *fig = obj->fig;
    WorldMechState *mech_state = obj->mech_state;
    void *raw_gs = &gGameState;
    WorldMechGameStateView *gs = raw_gs;
    void *raw_stage_tables = gStaticData_1547;
    const WorldMechClusterPlacement * const *stage_tables = raw_stage_tables;
    const WorldMechClusterPlacement *entry = &stage_tables[gGameState.stage_overlay_index][obj->map_actor->entry_index];
    void *raw_defs = gStaticData_1546;
    const WorldMechMultiPartDef *defs = raw_defs;
    const WorldMechMultiPartDef *def = &defs[entry->table_index - 1];
    WorldMechCollider *col;
    StageMechanismsGammaWorldMechDropSlot *drop_slots;
    s32 i;

    WorldGen_Leaf_0036(obj, fig);
    fig->model_id = def->model_id;
    fig->dlist_phys = osVirtualToPhysical(def->dlist_04);
    fig->flags_02 |= 0x900;
    fig->bank_ptr = def->bank_0C;
    if (def->flags_18 & 1) {
        fig->flags_02 |= 0x40;
    }
    fig->color_18 = gs->fog_color;
    fig->color_18.a = 0xFF;
    fig->color_24 = gs->ambient_color;

    obj->kind_id |= 0x1000;
    obj->room_handle = WorldGen_Step_0103(fig->bank_ptr, fig->model_id);
    fig->extra_74 = WorldGen_Step_0104(fig->bank_ptr, fig->model_id, 1);
    WorldGen_Step_0123(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);

    if ((entry->bitflag_id != 0) && (CoreObj_Leaf_0106(gWorkMem_0431, entry->bitflag_id) != 0)) {
        mech_state->saved_callback = obj->callback;
        obj->callback = WorldMech_Step_0097;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 3);
        return 0;
    }

    col = GfxVfx_Step_0008(fig);
    if (col == NULL) {
        obj->callback(obj);
        return 0;
    }

    mech_state->saved_callback = obj->callback;
    obj->callback = WorldMech_Step_0097;
    mech_state->collider = col;
    col->flags_0A = (u16)((col->flags_0A & 0xF9FF) | 0x200);
    col->flags_0A = (u16)((col->flags_0A & 0xFFFC) | 3);
    col->active_0D = 1;
    col->kind_04 = 1;
    col->weight_08 = 0x3E8;

    for (i = 0; i < def->sub_part_count; i++) {
        WorldMechSubCollider *sub_col = GfxVfx_Step_0010(fig, 1);
        const WorldMechSubPartDef *part;

        if (sub_col == NULL) {
            obj->callback(obj);
            return 0;
        }
        GfxVfx_Leaf_0014(col, sub_col, 2);
        part = &def->sub_parts[i];
        sub_col->part_00 = part->part_00;
        sub_col->part_02 = part->part_02;
        sub_col->part_04 = part->part_04;
        sub_col->part_08 = part->part_08;
        sub_col->part_0C = part->part_0C;
        sub_col->part_10 = part->part_10;
        sub_col->part_14 = part->part_14;
        sub_col->part_18 = part->part_18;
    }

    mech_state->hit_delay = 3;
    drop_slots = CoreObj_Step_0067(obj, 0, (u32)entry->drop_count * 0x18U, 1);
    if (drop_slots == NULL) {
        obj->callback(obj);
        return 0;
    }

    mech_state->drop_slots = drop_slots;
    mech_state->drop_count = entry->drop_count;
    for (i = 0; i < (s32)entry->drop_count; i++) {
        drop_slots[i].state_06 = 0;
        drop_slots[i].drop_handle = 0;
        drop_slots[i].item_id = entry->drop_items[i];
    }
    return 0;
}
