/* Crumbling wall stage prop lifecycle, proximity detection, and dust particle emitters. */

#include "game_api.h"
#include "stages/stage_crumbling_wall.h"

static const StageWallStateFn s_wall_handlers[4] = {
    StageCrumblingWall_Step_0002,
    StageCrumblingWall_Leaf_0003,
    StageCrumblingWall_Step_0006,
    StageCrumblingWall_Math_0007,
};

static const StageWallStateFn s_effect_handlers[2] = {
    StageCrumblingWall_Step_0006,
    StageCrumblingWall_Math_0007,
};

static const StageWallDustSpawn s_dust_spawns[6] = {
    { { 261.0f, 68.0f, -41.0f },  { 0.0f, 0.0f, 3.0f } },
    { { 261.0f, 78.0f, -18.0f },  { 0.0f, 0.0f, -3.0f } },
    { { 186.0f, 78.0f, -41.0f },  { 0.0f, 0.0f, 3.0f } },
    { { 186.0f, 68.0f, -18.0f },  { 0.0f, 0.0f, -3.0f } },
    { { 41.0f, 68.0f, -262.0f },  { -3.0f, 0.0f, 0.0f } },
    { { 18.0f, 78.0f, -262.0f },  { 3.0f, 0.0f, 0.0f } },
};

static StageWallRegion s_wall_regions[3] = {
    { 227.0f, -55.0f, 298.0f, -4.0f },
    { 152.0f, -55.0f, 222.0f, -4.0f },
    { 4.0f, -295.0f, 55.0f, -225.0f },
};

void * StageCrumblingWall_Leaf_0001(void *obj_ptr) {
    StageWallObject *obj = obj_ptr;
    s16 depth = obj->state_depth + 1;

    obj->state_depth = depth;
    obj->state_stack[depth].step++;
    s_wall_handlers[obj->state_stack[depth].handler_idx](obj_ptr);
    obj->state_depth--;
    return NULL;
}

void StageCrumblingWall_Step_0002(void *obj_ptr) {
    StageWallObject *obj = obj_ptr;
    StageWallModel *model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    u32 seg_addr = CVL_SEG06_OFF_021270;
    void *seg_ptr = NULL;
    u32 primary_color = 0;
    u32 secondary_color = 0;
    StageWallStepFn next_cb = StageCrumblingWall_Step_0004;
    StageWallStateFn prev_cb;

    obj->model = model;
    WorldGen_Leaf_0036(obj_ptr, model);

    memcpy(&seg_ptr, &seg_addr, sizeof(seg_addr) < sizeof(seg_ptr) ? sizeof(seg_addr) : sizeof(seg_ptr));
    model->dl_seg_addr = seg_ptr;
    model->flags |= 0x900U;
    model->instance_id = gGameState.state_field_2B14;

    memcpy(&primary_color, &gGameState.state_field_2B0C, sizeof(primary_color));
    model->primary_color = primary_color;

    memcpy(&secondary_color, &gGameState.state_field_007C, sizeof(secondary_color));
    model->secondary_color = secondary_color;

    obj->flags |= 0x1000;
    obj->bg_instance = WorldGen_Step_0103(model->dl_seg_addr, model->instance_id);
    model->extra_handle = WorldGen_Step_0104(model->dl_seg_addr, model->instance_id, 1);

    WorldGen_Step_0123(obj_ptr);

    prev_cb = obj->callback;
    memcpy(&obj->callback, &next_cb, sizeof(obj->callback));
    obj->saved_callback = prev_cb;

    WorldGen_Leaf_0039(obj_ptr);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageCrumblingWall_Leaf_0003(void *obj_ptr) {
    StageWallObject *obj = obj_ptr;
    StageWallModel *model = obj->model;
    u32 primary_color = 0;
    u32 secondary_color = 0;

    memcpy(&primary_color, &gGameState.state_field_2B0C, sizeof(primary_color));
    model->primary_color = primary_color;

    memcpy(&secondary_color, &gGameState.state_field_007C, sizeof(secondary_color));
    model->secondary_color = secondary_color;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x11D) != 0) {
        obj->callback(obj_ptr);
    }
}

s32 StageCrumblingWall_Step_0004(void *obj_ptr) {
    StageWallObject *obj = obj_ptr;
    s32 result = WorldGen_Leaf_0125(obj_ptr);

    obj->saved_callback(obj_ptr);
    return result;
}

void * StageCrumblingWall_Leaf_0005(void *obj_ptr) {
    StageWallEffectObject *effect = obj_ptr;
    s16 depth = effect->state_depth + 1;

    effect->state_depth = depth;
    effect->state_stack[depth].step++;
    s_effect_handlers[effect->state_stack[depth].handler_idx](obj_ptr);
    effect->state_depth--;
    return NULL;
}

void StageCrumblingWall_Step_0006(void *obj_ptr) {
    StageWallEffectObject *effect = obj_ptr;

    if (CoreObj_Step_0067(obj_ptr, 0, 0x12U, 0) == NULL) {
        effect->callback(obj_ptr);
        return;
    }

    WorldGen_Leaf_0039(obj_ptr);
    CoreObj_Leaf_0039(effect->state_stack, &effect->state_depth);
}

void StageCrumblingWall_Math_0007(void *obj_ptr) {
    StageWallEffectObject *effect = obj_ptr;
    StageWallWorkData *work = effect->work;
    StageWallTarget *target = NULL;
    s16 region;

    memcpy(&target, &gWorkMem_0460, sizeof(target) < sizeof(gWorkMem_0460) ? sizeof(target) : sizeof(gWorkMem_0460));
    region = StageCrumblingWall_Leaf_0008(s_wall_regions, target->pos_x, target->pos_z);
    if (region < 0) {
        work->dust.region_index = region;
        return;
    }

    if (region != work->dust.region_index) {
        work->dust.cycle_timer = 0x4B;
        work->dust.burst_timer = 0;
        work->dust.phase_count = 0;
    } else {
        work->dust.cycle_timer--;
    }

    work->dust.region_index = region;
    if (work->dust.cycle_timer == 0) {
        work->dust.phase_count++;
        if (work->dust.phase_count == 4) {
            work->dust.cycle_timer = 0xF;
            work->dust.phase_count = 0;
        } else {
            work->dust.burst_timer = 0x15;
            work->dust.cycle_timer = 0x60;
        }
    }

    work->dust.pair_index = (s16)(region * 2);
    if (work->dust.burst_timer == 0) {
        f32 scale_yz = 0.200000003f;
        Vec3f start_pos;
        Vec3f end_pos;
        Vec3f velocity;
        Vec3f scale;
        s32 i;

        for (i = 0; i < 2; i++) {
            const StageWallDustSpawn *spawn = &s_dust_spawns[work->dust.pair_index + i];
            void *sprite;

            start_pos = spawn->start;
            end_pos = spawn->end;
            StageCrumblingWall_Math_0009(&start_pos, &end_pos);

            velocity.x = start_pos.x - end_pos.x;
            velocity.y = start_pos.y - end_pos.y;
            velocity.z = start_pos.z - end_pos.z;

            sprite = UiSprite_Step_0113(0x1E, 0x1E, &velocity, 0x20000000);
            if (sprite != NULL) {
                u32 rgba_bits = 0xFF804000U;
                s32 color_arg = 0;

                scale.x = 0.25f;
                scale.y = scale_yz;
                scale.z = scale_yz;
                UiSprite_Math_0138(sprite, &scale, 0x8000U);

                memcpy(&color_arg, &rgba_bits, sizeof(color_arg));
                UiSprite_Step_0144(sprite, color_arg, 0x800U);
            }
        }

        Archive_Math_0176(0x217U, &start_pos);
        work->dust.burst_timer = 0xF;
    }

    work->dust.burst_timer--;
}

s16 StageCrumblingWall_Leaf_0008(void *regions_ptr, f32 x, f32 z) {
    const StageWallRegion *regions = regions_ptr;
    s16 matched = -1;
    s16 i;

    for (i = 0; i < 3; i++) {
        if ((regions[i].min_x <= x) && (x <= regions[i].max_x) &&
            (regions[i].min_z <= z) && (z <= regions[i].max_z)) {
            matched = i;
        }
    }

    return matched;
}

s32 StageCrumblingWall_Math_0009(void *pos_ptr, void *dir_ptr) {
    StageWallParticleParams params;
    Vec3f *dir = dir_ptr;
    f32 speed_val = 3.26666665f;
    f32 zero_val = 0.0f;
    s32 speed_bits = 0;
    s32 zero_bits = 0;
    void *sprite;

    CoreObj_Leaf_0010(&params, 0x9CU);
    params.kind_flags = 0x4002;
    params.mode_flags = (u16)((((params.mode_flags & 0xF9FFU) | 0x400U) & 0xFFFCU) | 3U);
    params.radius = 15.0f;
    params.angle_step = GfxVfx_Leaf_0060(10.0f);
    params.lifetime = 0x3E8;

    memcpy(&speed_bits, &speed_val, sizeof(speed_bits));
    memcpy(&zero_bits, &zero_val, sizeof(zero_bits));

    sprite = UiSprite_Leaf_0117(0, 0x2C, 0x2C, pos_ptr, NULL, &params, 0x8000U, 9,
                                speed_bits, zero_bits, dir_ptr, 0.930000007f);
    if (sprite != NULL) {
        Vec3f scale;
        Vec3s rot;
        s16 pitch;

        scale.x = 0.349999994f;
        scale.y = 0.349999994f;
        scale.z = 0.349999994f;
        UiSprite_Math_0138(sprite, &scale, 0x8000U);

        pitch = 0x4000;
        if (dir->z >= 0.0) {
            rot.x = -32768;
        } else {
            rot.x = 0;
        }
        if (dir->x == 0.0) {
            pitch = 0;
        }
        rot.y = pitch;
        if (pitch == 0x4000) {
            if (dir->x > 0.0) {
                rot.x = -32768;
            } else {
                rot.x = 0;
            }
        }
        rot.z = 0;

        UiSprite_Step_0137(sprite, &rot, 0x8000U);
        UiSprite_Step_0150(sprite, 0x15U);
        return 1;
    }

    return 0;
}
