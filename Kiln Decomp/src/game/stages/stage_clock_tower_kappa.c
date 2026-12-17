/* Clock Tower stage spark particle spawners, rotating sound triggers, and stage mode setup. */
#include "game_api.h"
#include "stages/stage_clock_tower_kappa.h"

static const u16 s_clock_tower_sfx_quad[4] = {
    0x02C0U,
    0x02C1U,
    0x02C2U,
    0x02C3U,
};

static const u16 s_clock_tower_sfx_pair[2] = {
    0x01D0U,
    0x01D1U,
};

static s16 s_clock_tower_sfx_quad_idx = 0;
static s16 s_clock_tower_sfx_pair_idx = 0;
static ClockTowerStageWork s_clock_tower_work;

void StageClockTower_Step_0215(void *node) {
    CvlFigureNode *root = node;
    CvlFigureNode *target = NULL;
    u32 cycle_index = 0;
    s32 target_handle = 0;

    if (root == NULL) {
        return;
    }

    memcpy(&cycle_index, &gWorkMem_0450, sizeof(cycle_index));
    cycle_index %= 7U;

    switch (cycle_index) {
        case CLOCK_TOWER_NODE_SLOT_0:
            target = root->first_child;
            break;
        case CLOCK_TOWER_NODE_SLOT_1:
            target = root->first_child->first_child;
            break;
        case CLOCK_TOWER_NODE_SLOT_2:
            target = root->first_child->first_child->first_child;
            break;
        case CLOCK_TOWER_NODE_SLOT_3:
            target = root->first_child->first_child->first_child->next_sibling->first_child;
            break;
        case CLOCK_TOWER_NODE_SLOT_4:
            target = root->first_child->first_child->next_sibling->next_sibling->first_child;
            break;
        case CLOCK_TOWER_NODE_SLOT_5:
            target = root->first_child->next_sibling->first_child;
            break;
        case CLOCK_TOWER_NODE_SLOT_6:
            target = root->first_child->next_sibling->next_sibling->first_child;
            break;
        default:
            return;
    }

    memcpy(&target_handle, &target, sizeof(target_handle) < sizeof(target) ? sizeof(target_handle) : sizeof(target));
    StageClockTower_Leaf_0216(target_handle, 3.0f, 2.0f);
}

void StageClockTower_Leaf_0216(s32 parent_node, f32 spread, f32 scale) {
    Vec3f offset;
    Vec3f sprite_scale;
    Vec3s angle;
    f64 spread_d = (f64)spread;
    f64 factor = 0.0001;
    void *sprite;
    u32 rand_angle;

    offset.x = (f32)((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * factor * spread_d);
    offset.y = (f32)((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * factor * spread_d);
    offset.z = (f32)((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * factor * spread_d);

    sprite_scale.x = scale;
    sprite_scale.y = scale;
    sprite_scale.z = scale;

    sprite = UiSprite_Step_0114(parent_node, 0x23, 0x23, &offset, 0, 0x20000000);
    if (sprite != NULL) {
        UiSprite_Math_0138(sprite, &sprite_scale, 0x8000);
        UiSprite_Step_0144(sprite, -0x80, 0x800);
        UiSprite_Step_0144(sprite, 0x40C0FFFF, 0x400);

        angle.x = 0;
        angle.y = 0;
        rand_angle = (u32)CoreObj_Leaf_0102(0x2710);
        angle.z = (s16)(s32)((f64)(f32)rand_angle * factor * 65536.0);
        UiSprite_Step_0137(sprite, &angle, 0x8000);
    }
}

void StageClockTower_Leaf_0217(void *context) {
    s_clock_tower_sfx_quad_idx += 1;
    if (s_clock_tower_sfx_quad_idx >= 4) {
        s_clock_tower_sfx_quad_idx = 0;
    }
    Archive_Math_0176(s_clock_tower_sfx_quad[s_clock_tower_sfx_quad_idx], context);
}

void StageClockTower_Leaf_0218(void *context) {
    s_clock_tower_sfx_pair_idx += 1;
    if (s_clock_tower_sfx_pair_idx >= 2) {
        s_clock_tower_sfx_pair_idx = 0;
    }
    Archive_Math_0176(s_clock_tower_sfx_pair[s_clock_tower_sfx_pair_idx], context);
}

void * StageClockTower_Step_0219(void) {
    void *player_ctx = NULL;
    s32 i;

    memcpy(&player_ctx, &gWorkMem_0490, sizeof(player_ctx) < sizeof(gWorkMem_0490) ? sizeof(player_ctx) : sizeof(gWorkMem_0490));
    PlayerCore_Leaf_0109(player_ctx);
    PlayerCore_Leaf_0088(player_ctx, 0x1D);

    s_clock_tower_work.active = 1;
    s_clock_tower_work.duration = 0x78;
    s_clock_tower_work.mode = 0;
    s_clock_tower_work.sub_mode = 0;
    s_clock_tower_work.timer = 0x1E;

    for (i = 0; i < 7; i++) {
        s_clock_tower_work.values_a[i] = 0;
        s_clock_tower_work.values_b[i] = 0;
    }

    gGameState.state_field_2908 |= 0x40;
    return &s_clock_tower_work.timer;
}

s32 StageClockTower_Step_0220(void) {
    void *player_ctx = NULL;

    memcpy(&player_ctx, &gWorkMem_0490, sizeof(player_ctx) < sizeof(gWorkMem_0490) ? sizeof(player_ctx) : sizeof(gWorkMem_0490));
    return PlayerCore_Step_0110(player_ctx);
}
