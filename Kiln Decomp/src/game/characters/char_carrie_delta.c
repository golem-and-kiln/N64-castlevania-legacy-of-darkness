/* Carrie aura/shield visual effect setup, texture scroll, pulse, and particle updates. */

#include "game_api.h"
#include "characters/char_carrie_delta.h"

static void *carrie_encode_scroll(u16 coord) {
    void *ptr = NULL;
    size_t bits = coord;

    memcpy(&ptr, &bits, sizeof(ptr));
    return ptr;
}

s32 CharCarrie_Math_0076(void *obj) {
    CarrieEffectObj *effect = obj;
    CarrieSceneNode *root = effect->root_node;
    CarrieSceneNode *inner;
    CarrieSceneNode *outer;
    CarrieSceneNode *halo;
    CarrieSceneNode *sprite_a;
    CarrieSceneNode *sprite_b;
    CarrieBufferSlot *slot;
    void *static_ptr;
    size_t static_bits;
    u32 vtx_addr;
    u32 i;
    f32 half_rate;
    u32 rand_val;

    root->type_flags |= 0x200U;
    root->flags |= 0x1080U;

    inner = CoreObj_Math_0132(0x10, root);
    if (inner == NULL) {
        UiSprite_Step_0154(effect);
        return 0;
    }

    outer = CoreObj_Math_0132(0x10, root);
    if (outer == NULL) {
        UiSprite_Step_0154(effect);
        return 0;
    }

    halo = CoreObj_Math_0132(0x10, root);
    if (halo == NULL) {
        UiSprite_Step_0154(effect);
        return 0;
    }

    sprite_a = CoreObj_Math_0132(0x10, root);
    if (sprite_a == NULL) {
        UiSprite_Step_0154(effect);
        return 0;
    }

    sprite_b = CoreObj_Math_0132(0x10, root);
    if (sprite_b == NULL) {
        UiSprite_Step_0154(effect);
        return 0;
    }

    for (i = 0; i < 8U; i++) {
        if (CoreObj_Math_0132(0x10, root) == NULL) {
            break;
        }
    }

    for (i = 0; i < 3U; i++) {
        if (UiSprite_Step_0165(effect, 0xA0, (s32)(i + 1U), 1) == 0) {
            UiSprite_Step_0154(effect);
            return 0;
        }
    }

    static_ptr = &gStaticData_0296;
    static_bits = 0;
    memcpy(&static_bits, &static_ptr, sizeof(static_bits));
    vtx_addr = (u32)(static_bits & 0xFFFFFFU);

    inner->dlist_seg = CVL_SEG06_OFF_03E5C8;
    inner->matrix_ptr = root->matrix_ptr;
    inner->vtx_addr = vtx_addr;
    inner->type_flags |= 0x200U;
    inner->flags |= 0x1C80U;
    inner->prim_color = CARRIE_COLOR_WHITE;
    inner->env_color = CARRIE_COLOR_INNER_ENV;

    outer->dlist_seg = CVL_SEG06_OFF_03E5C8;
    outer->vtx_addr = vtx_addr;
    outer->flags |= 0x0C00U;
    outer->prim_color = CARRIE_COLOR_WHITE;
    outer->env_color = CARRIE_COLOR_OUTER_ENV;
    outer->matrix_ptr = root->matrix_ptr;

    halo->dlist_seg = CVL_SEG06_OFF_03E670;
    halo->matrix_ptr = root->matrix_ptr;
    halo->flags |= 0x0C00U;
    halo->prim_color = CARRIE_COLOR_HALO_PRIM;
    halo->env_color = CARRIE_COLOR_HALO_ENV;
    halo->matrix_ptr = inner->matrix_ptr;

    SpriteEntity_InitFromTables(sprite_a, 0xF, 0x20000100);
    sprite_a->flags &= 0xFF9FU;
    sprite_a->prim_color = CARRIE_COLOR_WHITE_TRANSP;
    sprite_a->env_color = CARRIE_COLOR_SPRITE_A_ENV;
    sprite_a->flags |= 0x0080U;
    sprite_a->rot_z = -0x4000;
    sprite_a->frame_index = 0;

    SpriteEntity_InitFromTables(sprite_b, 0x1E, 0x40000100);
    sprite_b->flags &= 0xFF9FU;
    sprite_b->prim_color = CARRIE_COLOR_WHITE_TRANSP;
    sprite_b->env_color = CARRIE_COLOR_SPRITE_B_ENV;
    sprite_b->flags |= 0x0080U;
    sprite_b->rot_z = -0x4000;
    sprite_b->frame_index = 2;

    sprite_a->fade_val = 0;
    sprite_a->phase_timer = 0;

    CharCarrie_Leaf_0078(inner, carrie_encode_scroll(effect->tex_coord_b), CARRIE_DL_MODE_AURA, 1, effect);
    CharCarrie_Leaf_0078(outer, carrie_encode_scroll(effect->tex_coord_b), CARRIE_DL_MODE_AURA, 2, effect);
    CharCarrie_Leaf_0078(halo, carrie_encode_scroll(effect->tex_coord_a), CARRIE_DL_MODE_HALO, 3, effect);

    slot = effect->owner->slots[1];
    for (i = 0; i < 3U; i++) {
        CoreObj_Leaf_0011(slot->buffers[gGameState.state_field_002C],
                          slot->buffers[gGameState.state_field_002E], 0xA0U);
        if (gGameState.state_field_0024 != 2) {
            CoreObj_Leaf_0011(slot->buffers[gGameState.state_field_002C],
                              slot->buffers[gGameState.state_field_0030], 0xA0U);
        }
    }

    root->scale.x = 0.200000003f;
    root->scale.y = 0.200000003f;
    root->scale.z = 0.200000003f;

    inner->scale.y *= 1.60000002f;
    outer->scale.x *= 1.29999995f;
    outer->scale.y *= 1.20000005f;
    outer->scale.z *= 1.29999995f;

    sprite_a->scale.x = 3.0f;
    sprite_a->scale.y = 3.0f;
    sprite_a->scale.z = 3.0f;

    sprite_b->scale.x = 4.75f;
    sprite_b->scale.y = 4.75f;
    sprite_b->scale.z = 4.75f;

    effect->base_scale_a = inner->scale.y;
    effect->pulse_timer = 0;
    effect->base_scale_b = outer->scale.y;

    half_rate = kFloatConst_0276 * 0.5f;
    rand_val = (u32)CoreObj_Leaf_0102((s32)((u32)half_rate & 0xFFFFU));

    effect->aura_phase = 0;
    effect->tex_coord_c = 0;
    effect->state_count++;
    effect->pulse_period = (s16)((f32)rand_val + half_rate);
    return 0;
}

void CharCarrie_Math_0077(void *obj) {
    CarrieEffectObj *effect = obj;
    CarrieSceneNode *inner = effect->root_node->child;
    CarrieSceneNode *outer = inner->next;
    CarrieSceneNode *halo = outer->next;
    f32 half_rate;
    u32 rand_val;
    u32 angle;
    f32 pulse_scale;

    CharCarrie_Leaf_0079(halo);
    CharCarrie_Math_0080(effect);
    CharCarrie_Leaf_0081(effect);

    effect->tex_coord_b = (u16)(effect->tex_coord_b + 6U);
    effect->tex_coord_c = (s16)(effect->tex_coord_c + 1);
    effect->tex_coord_a = (u16)(effect->tex_coord_a - 5U);

    CharCarrie_Leaf_0078(inner, carrie_encode_scroll(effect->tex_coord_b), CARRIE_DL_MODE_AURA, 1, effect);
    CharCarrie_Leaf_0078(outer, carrie_encode_scroll((u16)effect->tex_coord_c), CARRIE_DL_MODE_AURA, 2, effect);
    CharCarrie_Leaf_0078(halo, carrie_encode_scroll(effect->tex_coord_a), CARRIE_DL_MODE_HALO, 3, effect);

    effect->pulse_timer = (s16)(effect->pulse_timer + 1);
    if (effect->pulse_timer >= effect->pulse_period) {
        effect->pulse_timer = 0;
        effect->pulse_amp = 0.300000012f;
        half_rate = kFloatConst_0276 * 0.5f;
        rand_val = (u32)CoreObj_Leaf_0102((s32)((u32)half_rate & 0xFFFFU));
        effect->pulse_period = (s16)((f32)rand_val + half_rate);
        if (CoreObj_Leaf_0102((s32)((u16)(s16)(kFloatConst_0276 * 0.5f))) == 0) {
            effect->pulse_amp = 2.0f * effect->pulse_amp;
        }
    }

    angle = (u32)(32768.0f * ((f32)effect->pulse_timer / (f32)effect->pulse_period)) & 0xFFFFU;
    pulse_scale = (((f32)sins((s32)angle) / 32768.0f) * effect->pulse_amp) + 1.0f;
    inner->scale.y = effect->base_scale_a * pulse_scale;
    outer->scale.y = effect->base_scale_b * pulse_scale;
}

void CharCarrie_Leaf_0078(void *node_ptr, void *scroll_val, s32 mode, s32 slot_idx, void *owner_obj) {
    CarrieSceneNode *node = node_ptr;
    CarrieEffectObj *effect = owner_obj;
    CarrieBufferSlot *slot = effect->owner->slots[slot_idx & 0xFFFF];
    CarrieGfxCmd *cmds = slot->buffers[gWorkMem_0400];
    size_t scroll_bits = 0;
    u32 tile;

    memcpy(&scroll_bits, &scroll_val, sizeof(scroll_bits));
    tile = (u32)(scroll_bits & 0xFFU);

    switch (mode & 0xFFFF) {
    case CARRIE_DL_MODE_HALO:
        cmds[0].w0 = 0xE7000000U;
        cmds[0].w1 = 0U;
        cmds[1].w0 = 0xE3000A01U;
        cmds[1].w1 = 0x00100000U;
        cmds[2].w0 = 0xFD700000U;
        cmds[2].w1 = CVL_SEG06_OFF_011200;
        cmds[3].w0 = 0xF5700000U;
        cmds[3].w1 = 0x07014060U;
        cmds[4].w0 = 0xE6000000U;
        cmds[4].w1 = 0U;
        cmds[5].w0 = 0xF3000000U;
        cmds[5].w1 = 0x077FF080U;
        cmds[6].w0 = 0xE7000000U;
        cmds[6].w1 = 0U;
        cmds[7].w0 = 0xF5702000U;
        cmds[7].w1 = 0x00014060U;
        cmds[8].w0 = 0xF2000000U;
        cmds[8].w1 = 0x000FC07CU;
        cmds[9].w0 = ((tile & 0xFFFU) << 12) | 0xF2000000U;
        cmds[9].w1 = (((tile - 1U) & 0xFFU) << 12) | 0x7CU;
        cmds[10].w0 = 0xF5702000U;
        cmds[10].w1 = 0x01014060U;
        cmds[11].w0 = 0xF2000000U;
        cmds[11].w1 = 0x010FC07CU;
        cmds[12].w0 = 0xE200001CU;
        cmds[12].w1 = 0xC8104A50U;
        cmds[13].w0 = 0xFC152AA0U;
        cmds[13].w1 = 0xF3FD7EF8U;
        cmds[14].w0 = 0xDF000000U;
        cmds[14].w1 = 0U;
        cmds = effect->owner->slots[slot_idx & 0xFFFF]->buffers[gWorkMem_0400];
        break;
    case CARRIE_DL_MODE_AURA:
        cmds[0].w0 = 0xE7000000U;
        cmds[0].w1 = 0U;
        cmds[1].w0 = 0xE3000A01U;
        cmds[1].w1 = 0x00100000U;
        cmds[2].w0 = 0xFD900000U;
        cmds[2].w1 = CVL_SEG06_OFF_038C00;
        cmds[3].w0 = 0xF5900000U;
        cmds[3].w1 = 0x07018060U;
        cmds[4].w0 = 0xE6000000U;
        cmds[4].w1 = 0U;
        cmds[5].w0 = 0xF3000000U;
        cmds[5].w1 = 0x077FF100U;
        cmds[6].w0 = 0xE7000000U;
        cmds[6].w1 = 0U;
        cmds[7].w0 = 0xF5881000U;
        cmds[7].w1 = 0x00018060U;
        cmds[8].w0 = 0xF2000000U;
        cmds[8].w1 = 0x000FC0FCU;
        cmds[9].w0 = ((tile & 0xFFFU) << 12) | 0xF2000000U;
        cmds[9].w1 = (((tile - 1U) & 0xFFU) << 12) | 0xFCU;
        cmds[10].w0 = 0xDF000000U;
        cmds[10].w1 = 0U;
        cmds = effect->owner->slots[slot_idx & 0xFFFF]->buffers[gWorkMem_0400];
        break;
    default:
        break;
    }

    node->dlist_phys = osVirtualToPhysical(cmds);
}

s32 CharCarrie_Leaf_0079(void *obj) {
    CarrieEffectObj *effect = obj;
    CarrieSceneNode *phase_node = effect->root_node->child->next->next->next;
    CarrieSceneNode *sprite_node = phase_node->next;
    u8 timer;
    s16 duration;
    u8 alpha;

    timer = (u8)(phase_node->phase_timer + 1U);
    phase_node->phase_timer = timer;

    if (phase_node->fade_val == 0) {
        duration = (s16)(kFloatConst_0276 * 0.300000012f);
        alpha = (u8)(u32)((1.0f - ((f32)timer / (f32)duration)) * 255.0f);
        if (duration == (s32)timer) {
            alpha = 0xFFU;
            sprite_node->frame_index++;
            phase_node->phase_timer = 0;
            if (sprite_node->frame_index >= 7U) {
                sprite_node->frame_index--;
                alpha = 0;
                phase_node->fade_val = 1;
            }
        }
    } else {
        timer = phase_node->phase_timer;
        duration = (s16)(kFloatConst_0276 * 0.300000012f);
        alpha = (u8)(u32)(((f32)timer / (f32)duration) * 255.0f);
        if (duration == (s32)timer) {
            alpha = 0;
            sprite_node->frame_index--;
            phase_node->phase_timer = 0;
            if (sprite_node->frame_index < 3U) {
                sprite_node->frame_index++;
                alpha = 0xFFU;
                phase_node->fade_val = 0;
            }
        }
    }

    sprite_node->prim_color = (sprite_node->prim_color & 0xFFFFFF00U) | (u32)alpha;
    return 0;
}

void CharCarrie_Math_0080(void *obj) {
    CarrieEffectObj *effect = obj;
    CarrieSceneNode *node = effect->root_node->child->next->next->next->next->next;
    s16 period;
    s32 color_choice;
    u16 angle;
    f32 speed;
    f32 scale_val;

    period = (s16)(kFloatConst_0276 * 0.200000003f);
    if ((CoreObj_Leaf_0102(0x8000) % period) == 0) {
        while (node != NULL) {
            if ((node->type_flags & 0x8000U) != 0) {
                break;
            }
            node = node->next;
        }
        if (node != NULL) {
            CoreObj_Leaf_0102(0x8000);
            color_choice = CoreObj_Leaf_0102(0x8000) % 3;
            switch (color_choice) {
            default:
            case CARRIE_SPARK_BLUE:
                node->prim_color = CARRIE_COLOR_WHITE;
                node->env_color = CARRIE_COLOR_INNER_ENV;
                break;
            case CARRIE_SPARK_VIOLET:
                node->prim_color = CARRIE_COLOR_WHITE;
                node->env_color = CARRIE_COLOR_OUTER_ENV;
                break;
            case CARRIE_SPARK_GOLD:
                node->prim_color = CARRIE_COLOR_WHITE;
                node->env_color = CARRIE_COLOR_SPARK_ENV;
                break;
            }

            SpriteEntity_InitFromTables(node, 0x15, 0x20C00200);
            node->frame_index = (u16)CoreObj_Leaf_0102(2);
            angle = (u16)(CoreObj_Leaf_0102(0x8000) * 2);
            speed = (f32)(((f64)(f32)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * 10.0) + 5.0);

            node->vel.x = ((f32)sins((s32)angle) / 32768.0f) * speed;
            node->vel.y = 0.0f;
            node->vel.z = ((f32)coss((s32)angle) / 32768.0f) * speed;

            node->env_color = (node->env_color & 0xFFFFFF00U) | 0xFFU;
            scale_val = 0.100000001f + (f32)((f64)(f32)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * 0.15000000596);
            node->scale.x = scale_val;
            node->scale.y = scale_val;
            node->scale.z = scale_val;

            node->fade_val = 0xFFU;
            node->age = 0;
            node->type_flags &= 0x7FFFU;
            node->speed = (f32)(((f64)(f32)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * 3.0) + 1.0);
        }
    }
}

s32 CharCarrie_Leaf_0081(void *obj) {
    CarrieEffectObj *effect = obj;
    CarrieSceneNode *node = effect->root_node->child->next->next->next->next->next;
    u32 count = 0;
    u8 fade_val;
    f32 fade_f;
    f32 ratio;
    u8 alpha;

    while (node != NULL && count < 8U) {
        count++;
        if ((node->type_flags & 0x8000U) == 0) {
            fade_val = node->fade_val;
            node->age++;
            node->frame_index = (u16)(node->age & 1);
            fade_f = (f32)fade_val;
            ratio = fade_f / 255.0f;
            node->vel.y += node->speed * ratio;
            if (node->vel.y > 80.0f) {
                node->fade_val = (u8)(u32)(fade_f * 0.949999988f);
            }
            alpha = (u8)(u32)(255.0f * ratio);
            node->env_color = (node->env_color & 0xFFFFFF00U) | (u32)alpha;
            if (alpha < 8U) {
                node->type_flags |= 0x8000U;
            }
        }
        node = node->next;
    }

    return 0;
}
