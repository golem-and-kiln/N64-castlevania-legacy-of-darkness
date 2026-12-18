/* Crystal Cavern stage props (notice marker, spinning crystal, breakable wall,
 * glowing crest) and boss encounter camera controllers. */

#include <string.h>
#include "game_api.h"
#include "stages/stage_crystal_cavern_core.h"

#define CAVERN_BOSS_MODE_A_TIMER_MAX 26
#define CAVERN_BOSS_MODE_A_Y_MAX 50.0f
#define CAVERN_BOSS_MODE_A_DIST_ADD 31.0f
#define CAVERN_BOSS_MODE_A_MOVE_THRESH 0.400000006f
#define CAVERN_BOSS_MODE_B_MOVE_THRESH 0.200000003f

static CavernBossCameraB sBossCameraB;
static CavernBossCameraB sBossCameraC;

void *StageCrystalCavern_Leaf_0001(void *node) {
    CavernNoticeObj *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    CavernStateSlot *slot = &obj->state_slots[depth];

    obj->state_depth = depth;
    slot->step++;

    switch (slot->state) {
    case CAVERN_STATE_INIT:
        StageCrystalCavern_Math_0002(node);
        break;
    case CAVERN_STATE_UPDATE:
        StageCrystalCavern_Math_0003(node);
        break;
    default:
        break;
    }

    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void StageCrystalCavern_Math_0002(void *node) {
    CavernNoticeObj *obj = node;
    void *raw_root = gWorkMem_0321;
    void *const *root_slot = raw_root;
    CavernFigure *fig;
    u32 mat_off;
    void *mat_ptr = NULL;
    u32 dl_off;
    void *dl_ptr = NULL;
    Vec3f light_pos;
    void *light_work;

    fig = CoreObj_Math_0131(0x210, root_slot[0]);
    obj->figure = fig;
    if (fig == NULL) {
        obj->destroy_fn(obj);
        return;
    }

    fig->draw_flags |= 0x800U;
    mat_off = CVL_SEG06_OFF_008BD8;
    memcpy(&mat_ptr, &mat_off, sizeof(mat_off));
    fig->material_list = mat_ptr;

    dl_off = CVL_SEG06_OFF_005700 | 0x40000000U;
    memcpy(&dl_ptr, &dl_off, sizeof(dl_off));
    fig->display_list = dl_ptr;

    fig->anim_frame = 0;
    fig->render_layer = 2;
    fig->draw_flags |= 0x80U;
    fig->prim_color = 0xFFFFFFFFU;
    fig->asset_bank = (s32)gWorkMem_0474;

    WorldGen_Leaf_0036(obj, fig);

    light_pos.x = fig->pos.x;
    light_pos.y = (f32)((f64)fig->pos.y + 7.0);
    light_pos.z = fig->pos.z;

    light_work = UiSprite_Step_0114(0, 0x15, 0x15, &light_pos, NULL, 0x20000000);
    if (light_work != NULL) {
        obj->light_effect = light_work;
    }

    obj->prev_destroy_fn = obj->destroy_fn;
    obj->destroy_fn = StageCrystalCavern_Leaf_0004;
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
}

void StageCrystalCavern_Math_0003(void *node) {
    CavernNoticeObj *obj = node;
    CavernFigure *fig = obj->figure;
    s16 sin_val;
    s32 alpha;

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->destroy_fn(obj);
        return;
    }

    fig->rot.y = (s16)(fig->rot.y + 0x444);
    sin_val = sins((u16)(fig->rot.y * 2));
    alpha = (s32)((((f64)(f32)sin_val) / 32768.0) * 64.0) + 0xBF;
    fig->prim_color = (fig->prim_color & 0xFFFFFF00U) | ((u32)alpha & 0xFFU);
}

void StageCrystalCavern_Leaf_0004(void *node) {
    CavernNoticeObj *obj = node;

    if (obj->light_effect != NULL) {
        UiSprite_Step_0154(obj->light_effect);
    }
    obj->prev_destroy_fn(obj);
}

void *StageCrystalCavern_Leaf_0005(void *node) {
    CavernCrystalObj *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    CavernStateSlot *slot = &obj->state_slots[depth];

    obj->state_depth = depth;
    slot->step++;

    switch (slot->state) {
    case CAVERN_STATE_INIT:
        StageCrystalCavern_Step_0006(node);
        break;
    case CAVERN_STATE_UPDATE:
        StageCrystalCavern_Step_0007(node);
        break;
    default:
        break;
    }

    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void StageCrystalCavern_Step_0006(void *node) {
    CavernCrystalObj *obj = node;
    CavernFigure *fig;
    u32 dl_off;
    void *dl_ptr = NULL;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->figure = fig;
    if (fig == NULL) {
        obj->destroy_fn(obj);
        return;
    }

    fig->kind_flags |= 0x200U;
    fig->draw_flags |= 0x800U;

    dl_off = CVL_SEG06_OFF_020648;
    memcpy(&dl_ptr, &dl_off, sizeof(dl_off));
    fig->display_list = dl_ptr;

    fig->draw_flags |= 0x400U;
    fig->asset_bank = (s32)gWorkMem_0473;
    fig->collision_mesh = WorldGen_Step_0104(dl_ptr, (s32)gWorkMem_0473, 8);
    fig->prim_color = 0x99CCE5CCU;
    fig->alt_color = 0xFFFFFFFFU;

    WorldGen_Leaf_0036(obj, fig);
    obj->flags |= 0x1000U;
    obj->collision_data = WorldGen_Step_0103(fig->display_list, fig->asset_bank);

    obj->prev_destroy_fn = obj->destroy_fn;
    obj->destroy_fn = StageCrystalCavern_Leaf_0010;
    obj->phase = 0;
    obj->red_angle = 0;
    obj->green_angle = 0;
    obj->blue_angle = 0;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0xE7) != 0) {
        obj->phase = 1;
    }

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
}

void StageCrystalCavern_Step_0007(void *node) {
    CavernCrystalObj *obj = node;

    if (WorldGen_Step_0034(obj, &obj->figure->pos) != 0) {
        obj->destroy_fn(obj);
        return;
    }

    switch (obj->phase) {
    case CAVERN_CRYSTAL_IDLE:
        StageCrystalCavern_Leaf_0008(obj);
        break;
    case CAVERN_CRYSTAL_ACTIVE:
        StageCrystalCavern_Math_0009(obj);
        break;
    default:
        break;
    }
}

s32 StageCrystalCavern_Leaf_0008(void *node) {
    CavernCrystalObj *obj = node;
    CavernFigure *fig = obj->figure;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0xE7) != 0) {
        Archive_Step_0228(0x1E);
        obj->phase = 1;
    }

    fig->prim_color = 0x99CCE5CCU;
    fig->alt_color = 0xFFFFFFFFU;
    obj->spin_speed = 0x40;
    fig->rot.y = (s16)(fig->rot.y + 0x40);
    return 0;
}

void StageCrystalCavern_Math_0009(void *node) {
    CavernCrystalObj *obj = node;
    CavernFigure *fig = obj->figure;
    f64 next_speed;
    u32 red_ch;
    u32 green_ch;
    u32 blue_ch;

    next_speed = (f64)obj->spin_speed + 2.0;
    obj->spin_speed = (u16)next_speed;
    if ((f64)obj->spin_speed >= 384.0) {
        obj->spin_speed = 0x180;
    }

    fig->rot.y = (s16)(fig->rot.y + (s16)obj->spin_speed);
    obj->red_angle = (u16)(obj->red_angle + 0x100U);
    obj->green_angle = (u16)(obj->green_angle + 0x80U);
    obj->blue_angle = (u16)(obj->blue_angle + 0x40U);

    red_ch = (u32)(((((f32)sins(obj->red_angle) / 32768.0f) + 1.0f) / 2.0f) * 255.0f);
    green_ch = (u32)(((((f32)sins(obj->green_angle) / 32768.0f) + 1.0f) / 2.0f) * 255.0f);
    blue_ch = (u32)(((((f32)sins(obj->blue_angle) / 32768.0f) + 1.0f) / 2.0f) * 255.0f);
    fig->prim_color = ((red_ch & 0xFFU) << 24) |
                      ((green_ch & 0xFFU) << 16) |
                      ((blue_ch & 0xFFU) << 8) |
                      0x80U;
}

void StageCrystalCavern_Leaf_0010(void *node) {
    CavernCrystalObj *obj = node;

    obj->prev_destroy_fn(obj);
}

void *StageCrystalCavern_Leaf_0011(void *node) {
    CavernWallObj *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    CavernStateSlot *slot = &obj->state_slots[depth];

    obj->state_depth = depth;
    slot->step++;

    switch (slot->state) {
    case CAVERN_STATE_INIT:
        StageCrystalCavern_Step_0012(node);
        break;
    case CAVERN_STATE_UPDATE:
        StageCrystalCavern_Step_0013(node);
        break;
    default:
        break;
    }

    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void StageCrystalCavern_Step_0012(void *node) {
    CavernWallObj *obj = node;
    CavernFigure *fig;
    u32 dl_off;
    void *dl_ptr = NULL;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->figure = fig;
    if (fig == NULL) {
        obj->destroy_fn(obj);
        return;
    }

    fig->asset_bank = (s32)gWorkMem_0473;
    if (CoreObj_Leaf_0106(gWorkMem_0431, 0xF3) != 0) {
        dl_off = CVL_SEG06_OFF_0251A0;
        obj->is_broken = 1;
    } else {
        dl_off = CVL_SEG06_OFF_024F28;
        obj->is_broken = 0;
    }
    memcpy(&dl_ptr, &dl_off, sizeof(dl_off));
    fig->display_list = dl_ptr;

    fig->draw_flags |= 0x800U;
    fig->draw_flags |= 0x100U;
    fig->collision_mesh = WorldGen_Step_0104(fig->display_list, fig->asset_bank, 1);

    fig->prim_color = ((u32)gGameState.state_field_2B0C << 24) |
                      ((u32)gGameState.state_field_2B0D << 16) |
                      ((u32)gGameState.state_field_2B0E << 8) |
                      (u32)gGameState.pad_gs_2B0F[0];
    fig->env_color = ((u32)gGameState.state_field_007C << 24) |
                     ((u32)gGameState.state_field_007D << 16) |
                     ((u32)gGameState.state_field_007E << 8) |
                     (u32)gGameState.state_field_007F;

    WorldGen_Leaf_0036(obj, fig);
    obj->flags |= 0x1000U;
    obj->collision_data = WorldGen_Step_0103(fig->display_list, fig->asset_bank);
    WorldGen_Step_0123(obj);

    obj->prev_destroy_fn = obj->destroy_fn;
    obj->destroy_fn = StageCrystalCavern_Step_0015;
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
}

void *StageCrystalCavern_Step_0013(void *node) {
    CavernWallObj *obj = node;
    CavernFigure *fig = obj->figure;

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->destroy_fn(obj);
        return NULL;
    }

    fig->prim_color = ((u32)gGameState.state_field_2B0C << 24) |
                      ((u32)gGameState.state_field_2B0D << 16) |
                      ((u32)gGameState.state_field_2B0E << 8) |
                      (u32)gGameState.pad_gs_2B0F[0];
    fig->env_color = ((u32)gGameState.state_field_007C << 24) |
                     ((u32)gGameState.state_field_007D << 16) |
                     ((u32)gGameState.state_field_007E << 8) |
                     (u32)gGameState.state_field_007F;

    if (obj->is_broken == 0) {
        s16 depth = (s16)(obj->state_depth + 1);
        CavernStateSlot *slot = &obj->state_slots[depth];

        obj->state_depth = depth;
        slot->step++;
        if (slot->state == 0) {
            StageCrystalCavern_Step_0014(obj);
        }
        obj->state_depth = (s16)(obj->state_depth - 1);
    }

    return NULL;
}

void StageCrystalCavern_Step_0014(void *node) {
    CavernWallObj *obj = node;
    CavernFigure *fig = obj->figure;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0xF3) != 0) {
        u32 dl_off = CVL_SEG06_OFF_0251A0;
        void *dl_ptr = NULL;

        memcpy(&dl_ptr, &dl_off, sizeof(dl_off));
        fig->display_list = dl_ptr;
        fig->collision_mesh = WorldGen_Step_0104(dl_ptr, fig->asset_bank, 1);
        obj->collision_data = WorldGen_Step_0103(fig->display_list, fig->asset_bank);
        obj->is_broken = 1;
    }
}

s32 StageCrystalCavern_Step_0015(void *node) {
    CavernWallObj *obj = node;

    WorldGen_Leaf_0125(obj);
    return obj->prev_destroy_fn(obj);
}

void *StageCrystalCavern_Leaf_0016(void *node) {
    CavernCrestObj *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    CavernStateSlot *slot = &obj->state_slots[depth];

    obj->state_depth = depth;
    slot->step++;

    switch (slot->state) {
    case CAVERN_STATE_INIT:
        StageCrystalCavern_Math_0017(node);
        break;
    case CAVERN_STATE_UPDATE:
        StageCrystalCavern_Step_0018(node);
        break;
    default:
        break;
    }

    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void StageCrystalCavern_Math_0017(void *node) {
    CavernCrestObj *obj = node;
    CavernFigure *fig;
    u32 dl_off;
    void *dl_ptr = NULL;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0xE8) != 0) {
        obj->destroy_fn(obj);
        return;
    }

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->figure = fig;
    if (fig == NULL) {
        obj->destroy_fn(obj);
        return;
    }

    fig->kind_flags |= 0x200U;
    dl_off = CVL_SEG06_OFF_020058;
    memcpy(&dl_ptr, &dl_off, sizeof(dl_off));
    fig->display_list = dl_ptr;
    fig->draw_flags |= 0x800U;
    fig->asset_bank = (s32)gWorkMem_0473;
    fig->collision_mesh = WorldGen_Step_0104(dl_ptr, (s32)gWorkMem_0473, 8);
    fig->prim_color = 0x999999FFU;

    WorldGen_Leaf_0036(obj, fig);
    fig->pos.x = (f32)((f64)fig->pos.x - 1.0);
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
}

void *StageCrystalCavern_Step_0018(void *node) {
    CavernCrestObj *obj = node;
    s16 depth;
    CavernStateSlot *slot;

    if (WorldGen_Step_0034(obj, &obj->figure->pos) != 0) {
        obj->destroy_fn(obj);
        return NULL;
    }

    depth = (s16)(obj->state_depth + 1);
    slot = &obj->state_slots[depth];
    obj->state_depth = depth;
    slot->step++;

    switch (slot->state) {
    case CAVERN_CREST_ACTIVE:
        StageCrystalCavern_Leaf_0019(obj);
        break;
    case CAVERN_CREST_FADEOUT:
        StageCrystalCavern_Leaf_0020(obj);
        break;
    default:
        break;
    }

    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void StageCrystalCavern_Leaf_0019(void *node) {
    CavernCrestObj *obj = node;
    s32 cmd = obj->command;
    CavernFigure *fig = obj->figure;

    if (cmd == 6) {
        obj->pulse_active = 1;
        obj->command = 0;
        cmd = 0;
    }
    if (cmd == 5) {
        fig->prim_color = 0x999999FFU;
        obj->pulse_active = 0;
        obj->command = 0;
    }

    if (obj->pulse_active == 1) {
        u32 phase = obj->pulse_phase + 0x444U;
        s16 sin_val;
        s32 mag;
        s16 alpha;

        obj->pulse_phase = phase;
        if (phase >= 0x10001U) {
            phase -= 0x10000U;
            obj->pulse_phase = phase;
        }
        sin_val = sins((u16)(phase & 0xFFFFU));
        mag = (sin_val < 0) ? -sin_val : sin_val;
        alpha = (s16)(0xFF - ((mag & 0x7F00) >> 7));
        fig->prim_color = ((u32)alpha & 0xFFU) | 0x99999900U;
    } else {
        obj->pulse_phase = 0;
        fig->prim_color = 0x999999FFU;
    }

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0xE8) != 0) {
        obj->pulse_phase = 0xFFFFU;
        fig->prim_color = 0x999999FFU;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

s32 StageCrystalCavern_Leaf_0020(void *node) {
    CavernCrestObj *obj = node;
    u32 fade = obj->pulse_phase - 0x444U;

    obj->pulse_phase = fade;
    if (fade < 0x444U) {
        obj->destroy_fn(obj);
        return 0;
    }

    obj->figure->prim_color = (obj->pulse_phase >> 8) | 0x99999900U;
    return 0;
}

s32 StageCrystalCavern_Math_0021(void) {
    void *raw_cam = gWorkMem_0531;
    CavernBossCameraA *cam = raw_cam;
    void *cam_mgr = NULL;

    cam->pitch_angle = 0x4B0;
    cam->yaw_offset = 0;
    cam->prev_yaw = 0;
    cam->mode = 0;
    cam->timer = 0;
    cam->yaw_initialized = 0;
    cam->cam_pos_initialized = 0;
    cam->reserved_10 = 0;
    cam->prev_dist = 50.0f;
    cam->target_override.x = 0.0f;
    cam->target_override.y = 0.0f;
    cam->target_override.z = 0.0f;
    cam->dist_divisor = 25.0f;
    cam->orbit_gain = 112.0f;
    cam->active_flag = 0;

    memcpy(&cam_mgr, &gWorkMem_0490, sizeof(gWorkMem_0490));
    return PlayerCore_Leaf_0088(cam_mgr, 8);
}

void StageCrystalCavern_Math_0022(void *node) {
    CavernCameraObj *cam_obj = node;
    CavernCameraWork *cam_work = cam_obj->cam_work;
    CavernGenericObj *boss;
    CavernFigure *boss_fig;
    void *raw_cam = gWorkMem_0531;
    CavernBossCameraA *cam = raw_cam;
    void *raw_player;
    CavernFigure *player_fig;
    Vec3f *player_pos;
    Vec3f *ref_pos;
    Vec3f boss_pos;
    Vec3f look_target;
    Vec3f fallback_pos;
    Vec3f move_vec;
    Vec3f eye_pos;
    Vec3f look_delta;
    f32 target_y;
    f32 dist;
    f32 base_dist;
    f32 clamped_dist;
    f32 cam_dist;
    s16 yaw;
    s16 angle_diff;
    s16 clamped_diff;
    s16 turn_step;
    s16 yaw_off;

    boss = CoreObj_Step_0056(0x20CB);
    if (boss == NULL || gGameState.state_field_2968 == 0 ||
        boss->state_slots[0].state < 2 || boss->figure == NULL) {
        return;
    }

    boss_fig = boss->figure;
    if (cam->active_flag == 0) {
        GfxVfx_Leaf_0138(&eye_pos);
        PlayerCore_Step_0095(node, &eye_pos);
        PlayerCore_Step_0043(node, &cam_work->look_pos);
        return;
    }

    cam->active_flag = 0;
    if (cam->mode == 1) {
        cam->timer++;
        if (cam->timer > CAVERN_BOSS_MODE_A_TIMER_MAX) {
            cam->mode = 0;
            cam->timer = 0;
        }
    } else {
        cam->timer = 0;
    }

    raw_player = gGameState.state_field_2960;
    player_fig = raw_player;
    player_pos = &player_fig->pos;

    GfxVfx_Leaf_0137(&boss_pos, &boss_fig->pos);
    GfxVfx_Leaf_0137(&look_target, &boss_pos);

    target_y = look_target.y + 20.0f;
    if (cam->target_override.y != 0.0f) {
        target_y = cam->target_override.y;
        if (target_y > CAVERN_BOSS_MODE_A_Y_MAX) {
            target_y = CAVERN_BOSS_MODE_A_Y_MAX;
        }
    }
    if (target_y < 22.0f) {
        target_y = 22.0f;
    }
    look_target.y = target_y;

    if (cam->cam_pos_initialized == 0) {
        GfxVfx_Leaf_0137(&fallback_pos, player_pos);
        ref_pos = &fallback_pos;
        cam->cam_pos_initialized = 1;
    } else {
        void *raw_cam_fig = NULL;
        CavernFigure *cam_fig;

        memcpy(&raw_cam_fig, &gWorkMem_0460, sizeof(gWorkMem_0460));
        cam_fig = raw_cam_fig;
        ref_pos = &cam_fig->pos;
    }

    dist = GfxVfx_Math_0133(player_pos, &boss_pos);
    yaw = GfxVfx_Math_0128(player_pos, &boss_pos);
    base_dist = dist;

    if (cam->yaw_initialized == 0) {
        cam->prev_yaw = yaw;
        cam->yaw_initialized = 1;
        cam->prev_dist = dist;
    }

    if (dist < 10.0f) {
        yaw = cam->prev_yaw;
    }

    angle_diff = GfxVfx_Leaf_0127(yaw, cam->prev_yaw);
    clamped_diff = (angle_diff > 0x400) ? 0x400 : angle_diff;
    clamped_dist = (dist > 60.0f) ? 60.0f : dist;
    turn_step = (s16)((s16)(((f32)clamped_diff * clamped_dist) / 60.0f) + 1);
    yaw = GfxVfx_Leaf_0125(yaw, cam->prev_yaw, turn_step);

    if (angle_diff > 0x800) {
        s16 delta_yaw = (s16)(yaw - cam->prev_yaw);
        s16 target_off = ((delta_yaw & 0x8000) != 0) ? 0x800 : -0x800;

        cam->yaw_offset = GfxVfx_Leaf_0125(target_off, cam->yaw_offset, 0x80);
    }

    if (dist != cam->prev_dist) {
        f32 delta_dist = dist - cam->prev_dist;
        f32 abs_dist = (dist < cam->prev_dist) ? -delta_dist : delta_dist;

        if (abs_dist <= 10.0f) {
            cam->prev_dist = dist;
        }
    }

    move_vec.x = ref_pos->x - player_pos->x;
    move_vec.y = 0.0f;
    move_vec.z = ref_pos->z - player_pos->z;

    if (cam->mode != 1) {
        if (GfxVfx_Math_0134(&move_vec) >= CAVERN_BOSS_MODE_A_MOVE_THRESH) {
            Vec3f rotated_move;
            Vec3f zero_vec;
            s16 move_angle;
            s16 half_angle;
            f32 ratio;
            s16 next_off;
            s32 abs_off;

            GfxVfx_Math_0139(&rotated_move, &move_vec, yaw);
            GfxVfx_Leaf_0138(&zero_vec);
            move_angle = GfxVfx_Math_0128(&rotated_move, &zero_vec);
            half_angle = (s16)(move_angle & 0x7FFF);
            if (half_angle > 0x4000) {
                half_angle = (s16)(0x8000 - half_angle);
            }
            ratio = (f32)half_angle / 16384.0f;
            if ((move_angle & 0x8000) == 0) {
                ratio = -ratio;
            }
            next_off = (s16)(cam->yaw_offset + (s32)(ratio * cam->orbit_gain));
            cam->yaw_offset = next_off;
            abs_off = (next_off < 0) ? -next_off : next_off;
            if (abs_off > 0x800) {
                cam->yaw_offset = (next_off >= 0) ? 0x800 : -0x800;
            }
        }
        yaw_off = cam->yaw_offset;
    } else {
        yaw_off = GfxVfx_Leaf_0125(0, cam->yaw_offset, 0x800);
    }

    cam->prev_yaw = yaw;
    cam->yaw_offset = yaw_off;

    cam_dist = dist + (((dist / cam->dist_divisor) + 3.0f) * 10.0f);
    if (cam_dist < 70.0f) {
        cam_dist = 70.0f;
    }
    if (cam->mode == 1) {
        cam_dist = base_dist + CAVERN_BOSS_MODE_A_DIST_ADD;
    }

    GfxVfx_Math_0131(&eye_pos, (s16)(yaw + yaw_off), cam_dist);
    eye_pos.x += boss_pos.x;
    eye_pos.z += boss_pos.z;

    if (cam->mode == 1) {
        eye_pos.y = player_pos->y + 5.0f;
    } else {
        s16 pitch_sin = sins(cam->pitch_angle);
        s16 pitch_cos = coss(cam->pitch_angle);

        eye_pos.y = ((((f32)pitch_sin / 32768.0f) * cam_dist) / ((f32)pitch_cos / 32768.0f)) + boss_pos.y;
    }

    GfxVfx_Leaf_0136(&eye_pos, &eye_pos, &cam_work->eye_pos);
    if (cam->mode != 1) {
        GfxVfx_Math_0123(&eye_pos, 10.0f);
    }
    Archive_Step_0107(&eye_pos);

    GfxVfx_Leaf_0136(&look_delta, &look_target, &cam_work->look_pos);
    GfxVfx_Math_0123(&look_delta, 8.0f);
    Archive_Step_0107(&look_delta);

    look_delta.x += cam_work->look_pos.x;
    look_delta.y += cam_work->look_pos.y;
    look_delta.z += cam_work->look_pos.z;

    PlayerCore_Step_0095(node, &eye_pos);
    PlayerCore_Step_0043(node, &look_target);
}

s32 StageCrystalCavern_Math_0023(void) {
    void *cam_mgr = NULL;

    sBossCameraB.pitch_angle = 0x480;
    sBossCameraB.yaw_offset = 0;
    sBossCameraB.prev_yaw = 0;
    sBossCameraB.yaw_initialized = 0;
    sBossCameraB.dist_divisor = 35.0f;
    sBossCameraB.orbit_gain = 96.0f;

    memcpy(&cam_mgr, &gWorkMem_0490, sizeof(gWorkMem_0490));
    return PlayerCore_Leaf_0088(cam_mgr, 9);
}

void StageCrystalCavern_Math_0024(void *node) {
    CavernCameraObj *cam_obj = node;
    CavernCameraWork *cam_work = cam_obj->cam_work;
    CavernGenericObj *boss;
    void *raw_player;
    CavernFigure *player_fig;
    Vec3f *player_pos;
    void *raw_cam_fig = NULL;
    CavernFigure *cam_fig;
    Vec3f *cam_pos;
    Vec3f boss_pos;
    Vec3f look_target;
    Vec3f move_vec;
    Vec3f eye_pos;
    Vec3f look_delta;
    f32 dist;
    f32 min_dist;
    s16 raw_yaw;
    s16 yaw;
    s16 cos_val;
    s16 sin_val;
    s16 pitch_sin;
    s16 pitch_cos;

    boss = CoreObj_Step_0056(0x20CA);
    if (boss == NULL || gGameState.state_field_2968 == 0 ||
        boss->state_slots[0].state < 2 || boss->figure == NULL) {
        return;
    }

    raw_player = gGameState.state_field_2960;
    player_fig = raw_player;
    player_pos = &player_fig->pos;

    GfxVfx_Leaf_0137(&boss_pos, &boss->figure->pos);

    memcpy(&raw_cam_fig, &gWorkMem_0460, sizeof(gWorkMem_0460));
    cam_fig = raw_cam_fig;
    cam_pos = &cam_fig->pos;

    GfxVfx_Leaf_0137(&look_target, &boss_pos);
    look_target.y -= 5.0f;

    dist = GfxVfx_Math_0133(player_pos, &boss_pos);
    raw_yaw = GfxVfx_Math_0128(player_pos, &boss_pos);
    if (sBossCameraB.yaw_initialized == 0) {
        sBossCameraB.prev_yaw = raw_yaw;
        sBossCameraB.yaw_initialized = 1;
    }

    yaw = GfxVfx_Leaf_0125(raw_yaw, sBossCameraB.prev_yaw, 0x300);
    sBossCameraB.prev_yaw = yaw;

    move_vec.x = cam_pos->x - player_pos->x;
    move_vec.y = 0.0f;
    move_vec.z = cam_pos->z - player_pos->z;

    boss_pos.y += 20.0f;
    dist += ((dist / sBossCameraB.dist_divisor) + 3.0f) * 10.0f;

    cos_val = coss(0x1A00);
    sin_val = sins(0x1A00);
    min_dist = ((boss_pos.y * ((f32)cos_val / 32768.0f)) / ((f32)sin_val / 32768.0f)) + 30.0f;
    if (dist < min_dist) {
        dist = min_dist;
    }

    if (GfxVfx_Math_0134(&move_vec) >= CAVERN_BOSS_MODE_B_MOVE_THRESH) {
        Vec3f rotated_move;
        Vec3f zero_vec;
        s16 move_angle;
        s16 half_angle;
        f32 ratio;
        s32 abs_off;

        GfxVfx_Math_0139(&rotated_move, &move_vec, yaw);
        GfxVfx_Leaf_0138(&zero_vec);
        move_angle = GfxVfx_Math_0128(&rotated_move, &zero_vec);
        half_angle = (s16)(move_angle & 0x7FFF);
        if (half_angle > 0x4000) {
            half_angle = (s16)(0x8000 - half_angle);
        }
        ratio = (f32)half_angle / 16384.0f;
        if ((move_angle & 0x8000) == 0) {
            ratio = -ratio;
        }
        sBossCameraB.yaw_offset = (s16)(sBossCameraB.yaw_offset + (s32)(ratio * sBossCameraB.orbit_gain));
        abs_off = (sBossCameraB.yaw_offset < 0) ? -sBossCameraB.yaw_offset : sBossCameraB.yaw_offset;
        if (abs_off > 0x800) {
            sBossCameraB.yaw_offset = (sBossCameraB.yaw_offset >= 0) ? 0x800 : -0x800;
        }
    }

    GfxVfx_Math_0131(&eye_pos, (s16)(yaw + sBossCameraB.yaw_offset), dist);
    eye_pos.x += boss_pos.x;
    eye_pos.z += boss_pos.z;

    pitch_sin = sins(sBossCameraB.pitch_angle);
    pitch_cos = coss(sBossCameraB.pitch_angle);
    eye_pos.y = (((((f32)pitch_sin / 32768.0f) * dist) / ((f32)pitch_cos / 32768.0f)) + 10.0f) + player_pos->y;

    GfxVfx_Leaf_0136(&eye_pos, &eye_pos, &cam_work->eye_pos);
    GfxVfx_Math_0123(&eye_pos, 8.0f);
    Archive_Step_0107(&eye_pos);
    PlayerCore_Step_0095(node, &eye_pos);

    GfxVfx_Leaf_0136(&look_delta, &look_target, &cam_work->look_pos);
    GfxVfx_Math_0123(&look_delta, 8.0f);
    Archive_Step_0107(&look_delta);

    look_delta.x += cam_work->look_pos.x;
    look_delta.y += cam_work->look_pos.y;
    look_delta.z += cam_work->look_pos.z;

    PlayerCore_Step_0043(node, &look_target);
}

s32 StageCrystalCavern_Math_0025(void) {
    void *cam_mgr = NULL;

    sBossCameraC.pitch_angle = 0x700;
    sBossCameraC.yaw_offset = 0;
    sBossCameraC.prev_yaw = 0;
    sBossCameraC.yaw_initialized = 0;
    sBossCameraC.dist_divisor = 35.0f;
    sBossCameraC.orbit_gain = 96.0f;

    memcpy(&cam_mgr, &gWorkMem_0490, sizeof(gWorkMem_0490));
    return PlayerCore_Leaf_0088(cam_mgr, 0xA);
}
