/* Saw boss stage rock hazards, rock spawner controller, and boss actor setup. */

#include "game_api.h"
#include "stages/stage_saw_boss_alpha.h"

static const s16 kSawRockFallY = 290;
static const s16 kSawRockSlideX = 1130;
static const s16 kSawRockDropZ = 1115;
static const s16 kSawRockDropEndX = 1153;
static const s16 kSawRockFinalMaxX = 1170;
static const s16 kSawRockFinalMinY = 210;

static void StageSawBoss_CopyPackedGameStateFields(StageSawBossFigure *fig) {
    u8 state_bytes_2b0c[4] = {
        gGameState.state_field_2B0C,
        gGameState.state_field_2B0D,
        gGameState.state_field_2B0E,
        gGameState.pad_gs_2B0F[0],
    };
    u8 state_bytes_007c[4] = {
        gGameState.state_field_007C,
        gGameState.state_field_007D,
        gGameState.state_field_007E,
        gGameState.state_field_007F,
    };

    memcpy(&fig->state_word_18, state_bytes_2b0c, sizeof(fig->state_word_18));
    memcpy(&fig->state_word_24, state_bytes_007c, sizeof(fig->state_word_24));
}

void * StageSawBoss_Step_0027(void *node) {
    StageSawBossRock *rock = node;
    StageSawBossFigure *fig = rock->figure;
    StageSawBossFigure *child = fig->first_child;
    StageSawBossStateSlot *slot;

    rock->state_depth++;
    slot = &rock->state_stack[rock->state_depth];
    slot->step++;

    switch (slot->state) {
        case STAGE_SAW_ROCK_STATE_0:
            StageSawBoss_Leaf_0028(rock);
            break;
        case STAGE_SAW_ROCK_STATE_1:
            StageSawBoss_Leaf_0029(rock);
            break;
        case STAGE_SAW_ROCK_STATE_2:
            StageSawBoss_Leaf_0030(rock);
            break;
        case STAGE_SAW_ROCK_STATE_3:
            StageSawBoss_Math_0031(rock);
            break;
        case STAGE_SAW_ROCK_STATE_4:
            StageSawBoss_Math_0032(rock);
            break;
        case STAGE_SAW_ROCK_STATE_5:
            StageSawBoss_Math_0033(rock);
            break;
        case STAGE_SAW_ROCK_STATE_6:
            StageSawBoss_Math_0034(rock);
            break;
        case STAGE_SAW_ROCK_STATE_7:
            StageSawBoss_Math_0035(rock);
            break;
        case STAGE_SAW_ROCK_STATE_8:
            StageSawBoss_Leaf_0036(rock);
            break;
        default:
            break;
    }

    rock->state_depth--;
    StageSawBoss_CopyPackedGameStateFields(child);
    StageSawBoss_Leaf_0042(rock);
    return NULL;
}

void StageSawBoss_Leaf_0028(void *node) {
    StageSawBossRock *rock = node;
    StageSawBossFigure *fig = rock->figure;
    f32 target_y = (f32)kSawRockFallY;

    fig->pos.y = (f32)((f64)fig->pos.y + 3.0);
    if (fig->pos.y >= target_y) {
        fig->pos.y = target_y;
        rock->timer = 0;
        Archive_Math_0176(0x375, &fig->pos);
        CoreObj_Leaf_0039(rock->state_stack, &rock->state_depth);
    }
}

void StageSawBoss_Leaf_0029(void *node) {
    StageSawBossRock *rock = node;
    StageSawBossFigure *fig = rock->figure;

    rock->timer++;
    if ((f64)rock->timer >= 30.0) {
        rock->timer = 0;
        Archive_Math_0176(0x2F2, &fig->pos);
        CoreObj_Leaf_0039(rock->state_stack, &rock->state_depth);
    }
}

void StageSawBoss_Leaf_0030(void *node) {
    StageSawBossRock *rock = node;
    StageSawBossFigure *fig = rock->figure;
    f32 step_x = (f32)rock->timer * 0.0666666701f;
    f32 target_x = (f32)kSawRockSlideX;

    fig->pos.x += step_x;
    fig->rot.z -= (s16)(u32)(step_x * 512.0f);
    rock->timer++;
    if (fig->pos.x >= target_x) {
        fig->pos.x = target_x;
        rock->timer = 0;
        Archive_Math_0176(0x3A0, &fig->pos);
        CoreObj_Leaf_0039(rock->state_stack, &rock->state_depth);
    }
}

void StageSawBoss_Math_0031(void *node) {
    StageSawBossRock *rock = node;
    StageSawBossFigure *fig = rock->figure;
    StageSawBossFigure *child = fig->first_child;
    f32 target_y = (f32)kSawRockFallY;
    f32 pos_out[4];
    Vec3f scale_out;
    Vec3s rot_out;

    fig->rot.z += 0x80;
    fig->pos.y += 0.400000006f - (0.326666653f * (f32)rock->timer);
    rock->timer++;
    if (fig->pos.y <= target_y) {
        rock->timer = 0;
        fig->pos.y = target_y;
        CoreObj_Math_0088(child->mtx_78, pos_out, &rot_out, &scale_out);
        child->rot = rot_out;
        fig->rot.x = 0;
        fig->rot.y = 0;
        fig->rot.z = 0;
        CoreObj_Leaf_0039(rock->state_stack, &rock->state_depth);
    }
}

void StageSawBoss_Math_0032(void *node) {
    StageSawBossRock *rock = node;
    StageSawBossFigure *fig = rock->figure;

    rock->timer++;
    if ((f64)rock->timer >= 15.0) {
        rock->timer = 0;
        rock->sfx_handle = Archive_Step_0209(0x1C0, &fig->pos);
        if (Archive_Step_0220(rock->sfx_handle) != 0) {
            Archive_Math_0214(rock->sfx_handle, 50.0f, 400.0f);
            Archive_Math_0215(rock->sfx_handle, 2.0f, 0.0f);
        }
        CoreObj_Leaf_0039(rock->state_stack, &rock->state_depth);
    }
}

void StageSawBoss_Math_0033(void *node) {
    StageSawBossRock *rock = node;
    StageSawBossFigure *fig = rock->figure;
    f32 step_z = (f32)rock->timer * 0.0666666701f;

    fig->pos.z += step_z;
    fig->rot.x += (s16)(u32)(step_z * 512.0f);
    if (Archive_Step_0220(rock->sfx_handle) != 0) {
        Archive_Step_0218(rock->sfx_handle, &fig->pos);
    }
    rock->timer++;
    if ((f64)fig->pos.z >= (f64)kSawRockDropZ + 3.0) {
        rock->timer = 0;
        if (Archive_Step_0220(rock->sfx_handle) != 0) {
            Archive_Step_0211(rock->sfx_handle);
            rock->sfx_handle = 0;
        }
        Archive_Math_0176(0x105, &fig->pos);
        Archive_Math_0176(0x35F, &fig->pos);
        CoreObj_Leaf_0039(rock->state_stack, &rock->state_depth);
    }
}

void StageSawBoss_Math_0034(void *node) {
    StageSawBossRock *rock = node;
    StageSawBossFigure *fig = rock->figure;
    StageSawBossFigure *child = fig->first_child;
    f32 target_y = (f32)kSawRockFallY;
    f32 pos_out[4];
    Vec3f scale_out;
    Vec3s rot_out;

    if (fig->pos.z > (f32)kSawRockDropZ) {
        fig->pos.z = (f32)((f64)fig->pos.z - 0.25);
    }
    fig->rot.x += 0x80;
    fig->pos.y += 1.5333333f - (0.326666653f * (f32)rock->timer);
    rock->timer++;
    if (fig->pos.y <= target_y) {
        rock->timer = 0;
        fig->pos.y = target_y;
        CoreObj_Math_0088(child->mtx_78, pos_out, &rot_out, &scale_out);
        child->rot = rot_out;
        fig->rot.x = 0;
        fig->rot.y = 0;
        fig->rot.z = 0;
        Archive_Math_0176(0x2F2, &fig->pos);
        CoreObj_Leaf_0039(rock->state_stack, &rock->state_depth);
    }
}

void StageSawBoss_Math_0035(void *node) {
    StageSawBossRock *rock = node;
    StageSawBossFigure *fig = rock->figure;

    rock->step_dx = (f32)rock->timer * 0.0666666701f;
    fig->pos.x += rock->step_dx;
    fig->rot.z -= (s16)(u32)(rock->step_dx * 512.0f);
    rock->timer++;
    if (fig->pos.x >= (f32)kSawRockDropEndX) {
        rock->timer = 0;
        StageSawBoss_Leaf_0043(rock);
        Archive_Math_0176(0x27D, &fig->pos);
        CoreObj_Leaf_0039(rock->state_stack, &rock->state_depth);
    }
}

void StageSawBoss_Leaf_0036(void *node) {
    StageSawBossRock *rock = node;
    StageSawBossFigure *fig = rock->figure;

    if (fig->pos.x < (f32)kSawRockFinalMaxX) {
        fig->pos.x += rock->step_dx;
    }
    fig->pos.y -= 0.326666653f * (f32)rock->timer;
    fig->rot.z -= (s16)(u32)(rock->step_dx * 512.0f);
    rock->timer++;
    if (fig->pos.y <= (f32)kSawRockFinalMinY) {
        rock->callback(rock);
    }
}

void * StageSawBoss_Leaf_0037(void *node) {
    StageSawBossRock *rock = node;
    StageSawBossController *parent;
    s32 i;

    if (rock->vfx != NULL) {
        Flags_SetHighBit16(rock->vfx);
    }
    parent = rock->parent;
    if (parent != NULL) {
        for (i = 0; i < 5; i++) {
            if (parent->children[i] == rock) {
                parent->children[i] = NULL;
                break;
            }
        }
    }
    rock->saved_callback(rock);
    return NULL;
}

s32 StageSawBoss_Leaf_0038(void *node) {
    StageSawBossRock *rock = node;
    StageSawBossVoidPtrFn destroy_fn = StageSawBoss_Leaf_0037;
    StageSawBossVfx *vfx;
    u32 diff_flags = 0;

    rock->saved_callback = rock->callback;
    memcpy(&rock->callback, &destroy_fn, sizeof(rock->callback));
    vfx = GfxVfx_Step_0012(rock->figure, 1, 0);
    if (vfx == NULL) {
        return 0;
    }
    rock->vfx = vfx;
    vfx->kind = 0x4000;
    vfx->attr_flags = (vfx->attr_flags & ~3U) | 3U;
    vfx->attr_flags = (vfx->attr_flags & ~0x600U) | 0x400U;

    memcpy(&diff_flags, &gWorkMem_0432, sizeof(diff_flags));
    if (diff_flags & 0x10U) {
        vfx->damage = 1000;
    } else if (diff_flags & 0x40U) {
        vfx->damage = 3000;
    } else {
        vfx->damage = 2000;
    }

    vfx->scale_x = 400.0f;
    vfx->scale_y = 400.0f;
    vfx->rot.x = 0;
    vfx->rot.y = 0;
    vfx->rot.z = 0;
    vfx->offset.x = 0.0f;
    vfx->offset.z = 0.0f;
    vfx->offset.y = -200.0f;
    return 1;
}

s32 StageSawBoss_Leaf_0039(void *node) {
    StageSawBossRock *rock = node;

    rock->vfx->flags |= 0xD00;
    return 0;
}

void StageSawBoss_Leaf_0040(void) {
}

void StageSawBoss_Math_0041(void *node) {
    StageSawBossRock *rock = node;
    StageSawBossFigure *fig = rock->figure;
    StageSawBossSprite *sprite;
    Vec3f pos;
    Vec3f scale;
    Vec3s rot;

    pos.x = fig->pos.x;
    pos.y = 270.125f;
    pos.z = fig->pos.z;
    sprite = UiSprite_Step_0113(0xF, 0xF, &pos, 0x20000000);
    rock->sprite = sprite;
    if (sprite != NULL) {
        UiSprite_Step_0140(sprite, 0x60, 0x40);
        scale.x = 8.0f;
        scale.y = 8.0f;
        scale.z = 8.0f;
        UiSprite_Math_0138(sprite, &scale, 0x2000);
        rot.x = -0x4000;
        rot.y = 0;
        rot.z = 0;
        UiSprite_Step_0137(sprite, &rot, 0x8000);
        UiSprite_Step_0144(sprite, 0x20202040, 0x800);
        UiSprite_Step_0144(sprite, 0xC0, 0x400);
        UiSprite_Leaf_0125(sprite->render_node, 0x10000100);
    }
}

void StageSawBoss_Leaf_0042(void *node) {
    StageSawBossRock *rock = node;
    StageSawBossFigure *fig = rock->figure;
    Vec3f pos;

    if (rock->sprite != NULL) {
        pos.x = fig->pos.x;
        pos.y = 270.125f;
        pos.z = fig->pos.z;
        UiSprite_Math_0136(rock->sprite, &pos, 0x8000);
    }
}

s32 StageSawBoss_Leaf_0043(void *node) {
    StageSawBossRock *rock = node;

    UiSprite_Step_0154(rock->sprite);
    rock->sprite = NULL;
    return 0;
}

static void StageSawBoss_DispatchController(StageSawBossController *ctrl, u8 state) {
    switch (state) {
        case STAGE_SAW_CTRL_STATE_0:
            StageSawBoss_Step_0045(ctrl);
            break;
        case STAGE_SAW_CTRL_STATE_1:
            StageSawBoss_Leaf_0046(ctrl);
            break;
        case STAGE_SAW_CTRL_STATE_2:
            StageSawBoss_Leaf_0049(ctrl);
            break;
        default:
            break;
    }
}

void * StageSawBoss_Leaf_0044(void *node) {
    StageSawBossController *ctrl = node;
    StageSawBossStateSlot *slot;

    ctrl->state_depth++;
    slot = &ctrl->state_stack[ctrl->state_depth];
    slot->step++;
    StageSawBoss_DispatchController(ctrl, slot->state);
    ctrl->state_depth--;
    return NULL;
}

void * StageSawBoss_Step_0045(void *node) {
    StageSawBossController *ctrl = node;
    StageSawBossStateSlot *slot;
    s32 i;

    ctrl->saved_callback = ctrl->callback;
    ctrl->callback = StageSawBoss_Leaf_0049;
    for (i = 0; i < 5; i++) {
        ctrl->children[i] = NULL;
    }
    ctrl->spawn_timer = 0;
    if (ctrl->inst_data != NULL) {
        WorldGen_Leaf_0039(ctrl);
    }
    CoreObj_Leaf_0044(ctrl->state_stack, &ctrl->state_depth, 1);
    slot = &ctrl->state_stack[ctrl->state_depth];
    slot->step++;
    StageSawBoss_DispatchController(ctrl, slot->state);
    return NULL;
}

void * StageSawBoss_Leaf_0046(void *node) {
    StageSawBossController *ctrl = node;
    StageSawBossStateSlot *slot;

    if (WorldGen_Step_0034(ctrl, &ctrl->inst_data->body) != 0) {
        CoreObj_Leaf_0044(ctrl->state_stack, &ctrl->state_depth, 2);
        slot = &ctrl->state_stack[ctrl->state_depth];
        slot->step++;
        StageSawBoss_DispatchController(ctrl, slot->state);
        return NULL;
    }

    ctrl->state_depth++;
    slot = &ctrl->state_stack[ctrl->state_depth];
    slot->step++;
    switch (slot->state) {
        case STAGE_SAW_SPAWN_WAIT:
            StageSawBoss_Leaf_0047(ctrl);
            break;
        case STAGE_SAW_SPAWN_ROCK:
            StageSawBoss_Leaf_0048(ctrl);
            break;
        default:
            break;
    }
    ctrl->state_depth--;
    return NULL;
}

void StageSawBoss_Leaf_0047(void *node) {
    StageSawBossController *ctrl = node;
    u32 diff_flags = 0;

    if (ctrl->spawn_timer != 0) {
        ctrl->spawn_timer--;
        return;
    }

    memcpy(&diff_flags, &gWorkMem_0432, sizeof(diff_flags));
    if (diff_flags & 0x10U) {
        ctrl->spawn_timer = 0x96;
    } else if (diff_flags & 0x40U) {
        ctrl->spawn_timer = 0x4E;
    } else {
        ctrl->spawn_timer = 0x63;
    }
    CoreObj_Leaf_0039(ctrl->state_stack, &ctrl->state_depth);
}

void StageSawBoss_Leaf_0048(void *node) {
    StageSawBossController *ctrl = node;
    s32 i;

    for (i = 0; i < 5; i++) {
        if (ctrl->children[i] == NULL) {
            ctrl->children[i] = CoreObj_Step_0054(ctrl, 0x27E);
            break;
        }
    }
    CoreObj_Leaf_0044(ctrl->state_stack, &ctrl->state_depth, 0);
}

void StageSawBoss_Leaf_0049(void *node) {
    StageSawBossController *ctrl = node;
    s32 active_count = 0;
    s32 i;

    for (i = 0; i < 5; i++) {
        StageSawBossRock *child = ctrl->children[i];
        if (child != NULL) {
            child->callback(child);
            active_count++;
        }
    }
    if (active_count == 0) {
        ctrl->saved_callback(ctrl);
    }
}

static void StageSawBoss_DispatchActorInit(StageSawBossActor *actor, u8 state) {
    switch (state) {
        case STAGE_SAW_ACTOR_STATE_0:
            StageSawBoss_Step_0051(actor);
            break;
        case STAGE_SAW_ACTOR_STATE_1:
            StageSawBoss_Math_0052(actor);
            break;
        default:
            break;
    }
}

void * StageSawBoss_Leaf_0050(void *node) {
    StageSawBossActor *actor = node;
    StageSawBossStateSlot *slot;

    actor->state_depth++;
    slot = &actor->state_stack[actor->state_depth];
    slot->step++;
    StageSawBoss_DispatchActorInit(actor, slot->state);
    actor->state_depth--;
    return NULL;
}

void * StageSawBoss_Step_0051(void *node) {
    StageSawBossActor *actor = node;
    void *work_arg = NULL;
    StageSawBossFigure *fig;
    StageSawBossStateSlot *slot;
    u32 seg_off = CVL_SEG06_OFF_01A328;
    StageSawBossS32Fn step_fn = StageSawBoss_Step_0057;

    memcpy(&work_arg, &gWorkMem_0319, sizeof(work_arg));
    fig = CoreObj_Math_0131(1, work_arg);
    actor->figure = fig;
    if (fig == NULL) {
        actor->callback(actor);
        return NULL;
    }

    fig->flags |= 0x800;
    fig->flags |= 0x100;
    fig->seg_data = NULL;
    memcpy(&fig->seg_data, &seg_off, sizeof(seg_off));
    fig->anim_bank = gGameState.state_field_2B14;
    StageSawBoss_CopyPackedGameStateFields(fig);
    WorldGen_Leaf_0036(actor, fig);

    actor->flags |= 0x1000;
    actor->col_data = WorldGen_Step_0103(fig->seg_data, fig->anim_bank);
    actor->flags |= 0x800;
    actor->hit_handler = StageSawBoss_Step_0058;
    fig->anim_state = WorldGen_Step_0104(fig->seg_data, fig->anim_bank, 1);
    WorldGen_Step_0123(actor);

    actor->saved_callback = actor->callback;
    memcpy(&actor->callback, &step_fn, sizeof(actor->callback));
    actor->hit_flags = 0;
    actor->phase_4C = 0;
    actor->knockback_timer = 0;

    if (actor->inst_data != NULL) {
        WorldGen_Leaf_0039(actor);
    }
    CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 1);
    slot = &actor->state_stack[actor->state_depth];
    slot->step++;
    StageSawBoss_DispatchActorInit(actor, slot->state);
    return NULL;
}

void * StageSawBoss_Math_0052(void *node) {
    StageSawBossActor *actor = node;
    StageSawBossFigure *fig = actor->figure;
    StageSawBossPlayerFlags *player_flags = NULL;
    StageSawBossStateSlot *slot;
    f32 check_val;
    s32 body_hit;
    s32 floor_hit;
    u16 flags;
    s32 bit12;

    memcpy(&player_flags, &gWorkMem_0461, sizeof(player_flags));
    Archive_Leaf_0097(&check_val, &actor->inst_data->body);
    body_hit = WorldGen_Step_0034(actor, &check_val);
    check_val = -1195.0f;
    floor_hit = WorldGen_Step_0034(actor, &check_val);
    if ((body_hit != 0) && (floor_hit != 0)) {
        actor->callback(actor);
        return NULL;
    }
    if (WorldGen_Leaf_0134(0x10) != 0) {
        actor->callback(actor);
        return NULL;
    }

    StageSawBoss_CopyPackedGameStateFields(fig);
    WorldGen_Leaf_0159(fig, &actor->prev_pos);

    actor->state_depth++;
    slot = &actor->state_stack[actor->state_depth];
    slot->step++;
    switch (slot->state) {
        case STAGE_SAW_BOSS_STEP_0:
            StageSawBoss_Math_0053(actor);
            break;
        case STAGE_SAW_BOSS_STEP_1:
            StageSawBoss_Math_0054(actor);
            break;
        case STAGE_SAW_BOSS_STEP_2:
            StageSawBoss_Math_0055(actor);
            break;
        case STAGE_SAW_BOSS_STEP_3:
            StageSawBoss_Math_0056(actor);
            break;
        default:
            break;
    }
    actor->state_depth--;

    flags = actor->hit_flags;
    bit12 = flags & 0x1000U;
    if ((bit12 == 0) && (flags & 0x2000U) && (player_flags->flags & 0x2000U) && (actor->knockback_timer == 0)) {
        StageSawBossPlayerPos *player_pos = NULL;
        memcpy(&player_pos, &gWorkMem_0462, sizeof(player_pos));
        player_pos->x -= actor->prev_pos.x - fig->pos.x;
        player_pos->z -= actor->prev_pos.z - fig->pos.z;
        actor->knockback_timer = 10;
        bit12 = actor->hit_flags & 0x1000U;
    } else if (actor->knockback_timer != 0) {
        actor->knockback_timer--;
        bit12 = actor->hit_flags & 0x1000U;
    }

    if (bit12 != 0) {
        actor->hit_flags |= 0x2000U;
    } else {
        actor->hit_flags &= ~0x2000U;
    }
    actor->hit_flags &= ~0x1000U;
    return NULL;
}
