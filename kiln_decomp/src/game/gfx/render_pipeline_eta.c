/* Projectile trajectory, collision raycast, and surface plane setup helpers. */

#include "game_api.h"
#include "gfx/render_pipeline_eta.h"

void GfxRender_Leaf_0083(void *nodePtr) {
    RenderPipelineEtaGfxRenderNode *node = nodePtr;
    GfxProjState *state = node->proj_state;
    void *workSlotRaw = &gWorkMem_0462;
    GfxWorkFlags * const *workSlot = workSlotRaw;
    GfxWorkFlags *workFlags = *workSlot;
    void *tableRaw = &gLookupRecordTable;
    RenderPipelineEtaGfxLookupEntry *records = tableRaw;
    void *countRaw = gLookupRecordCount;
    const s32 *recordCountPtr = countRaw;
    GfxTrailVfx *vfx = state->vfx;
    u16 clearMask = state->body.flags_02;
    s32 recordCount = *recordCountPtr;
    s32 i;

    workFlags->flags &= ~clearMask;
    for (i = 0; i < recordCount; i++) {
        records[i].flags &= ~clearMask;
        recordCount = *recordCountPtr;
    }

    Flags_SetHighBit16(vfx);
    node->callback(node);
}

void GfxRender_Leaf_0084(void *nodePtr) {
    RenderPipelineEtaGfxRenderNode *node = nodePtr;
    void *tableRaw = &gStaticData_0236;
    const GfxStateHandler *handlers = tableRaw;
    GfxStateSlot *slot;

    node->state_depth += 1;
    slot = &node->state_slots[node->state_depth];
    slot->step += 1;
    handlers[slot->handler_id](node);
    node->state_depth -= 1;
}

void GfxRender_Math_0085(void *nodePtr) {
    RenderPipelineEtaGfxRenderNode *node = nodePtr;
    GfxProjState *state;
    GfxProjBody *body;
    GfxProjModel *model;
    GfxTrailVfx *vfx;
    GfxVfxState *vfxState;
    void *gsRaw = &gGameState;
    RenderPipelineEtaGfxGameStateView *gs = gsRaw;
    void *scaleTableRaw = &gStaticData_0239;
    const f32 *scaleTable = scaleTableRaw;
    void *baseSpeedTableRaw = &gStaticData_0237;
    const f32 *baseSpeedTable = baseSpeedTableRaw;
    void *tierMultTableRaw = &gStaticData_0238;
    const f32 *tierMultTable = tierMultTableRaw;
    void *spinBaseRaw = &gStaticData_0907;
    const f64 *spinBase = spinBaseRaw;
    void *spinScaleRaw = &gStaticData_0908;
    const f64 *spinScale = spinScaleRaw;
    void *initModelArgSlotRaw = &gStaticData_1622;
    void * const *initModelArgSlot = initModelArgSlotRaw;
    void *vfxSpawnFnRaw = GfxVfx_Step_0221;
    void *(*vfxSpawnFn)(s16, s16, s16, s16, s16, s16, s32, s32, u8, void *, void *) = vfxSpawnFnRaw;
    void *sqrtFnRaw = __osSdkHelper_118;
    f32 (*sqrtFn)(f32) = sqrtFnRaw;
    void *applyRotFnRaw = CoreMath_Math_0003;
    void (*applyRotFn)(void *, s16, f32, f32, f32) = applyRotFnRaw;
    void *sfxFnRaw = Archive_Math_0176;
    void (*sfxFn)(u16, void *) = sfxFnRaw;
    void *pushStateFnRaw = CoreObj_Leaf_0039;
    void (*pushStateFn)(void *, void *) = pushStateFnRaw;
    GfxHierarchyNode *targetNode;
    Vec3f delta;
    Vec3f dir;
    GfxTransformWork xform;
    f32 distXZ;
    f32 speed;
    f32 effSpeed;
    f32 proj;
    s16 frames;

    if (CoreObj_Step_0067(node, 0, 0xB8U, 0) == 0) {
        node->callback(node);
        return;
    }

    state = node->proj_state;
    body = &state->body;
    body->speed_scale_idx = (s16)node->init_param;
    body->kind_06 = 3;
    body->kind_08 = gs->proj_kind;

    model = CoreObj_Math_0131(0x210, *initModelArgSlot);
    node->model = model;
    if (model == NULL) {
        node->callback(node);
        return;
    }

    model->dlist_offset = CVL_SEG06_OFF_006050;
    model->bank_data = gs->bank_data;

    vfx = GfxVfx_Step_0012(model, 2, 0x100);
    state->vfx = vfx;
    if (vfx == NULL) {
        node->callback(node);
        return;
    }

    vfx->flags = (vfx->flags & 0xF9FFU) | 0x800U;
    vfx->active = 1;
    vfx->duration = 30.0f;
    vfx->flags = (vfx->flags & 0x8FFFU) | 0x4000U;
    vfx->range_scaled = (s16)(scaleTable[body->kind_08] * gStaticData_0903);

    vfxSpawnFn(0, 0, 0, 0, 0x1E, 0, 0x6E406E00, (s32)0xFF009618U, 1, node, &model->vfx_slot);

    vfxState = node->vfx_state;
    if (vfxState != NULL) {
        vfxState->flags &= 0xF0ECU;
        vfxState->param_64 = 0;
        vfxState->param_65 = 0;
        vfxState->flags |= 0x80U;
        vfxState->flags &= 0x7FFFU;
        vfxState->sub_state = 0;
        vfxState->flags &= 0xFFBFU;
        vfxState->mode = 5;

        if (!(vfxState->flags & 0x100U)) {
            vfxState->param_64 = 0;
            vfxState->timer_66 = 0x64U;
            vfxState->flags = (vfxState->flags & 0xFF7FU) | 0x10U;
        }
        if (!(vfxState->flags & 0x200U)) {
            vfxState->param_65 = (u8)(u32)(kFloatConst_0276 * gStaticData_0904);
            vfxState->timer_67 = 0x19U;
            vfxState->flags = (vfxState->flags & 0xFF7FU) | 0x18U;
        }
    }

    if (gs->target_state->flags & 0x40U) {
        targetNode = gs->target_node->first_child->first_child->first_child->next_sibling->first_child->first_child;
    } else {
        targetNode = gs->target_node->first_child->first_child->first_child->next_sibling->next_sibling->first_child->first_child;
    }

    CoreMath_Step_0098(targetNode);

    body->pos = targetNode->aim_pos;
    body->target_pos = body->pos;
    model->pos = body->pos;
    body->trail_a = body->pos;
    body->trail_b = body->pos;
    body->trail_c = body->pos;

    CoreObj_Leaf_0011(&gWorkMem_0164, &body->resolve_flags, 0x24U);

    if ((body->resolve_flags >> 29) != 0) {
        void *resolvedRaw = TransformNode_ResolveBuffer(&body->resolve_flags);
        Vec3f *resolvedPos = resolvedRaw;
        delta.x = resolvedPos->x - body->pos.x;
        delta.y = resolvedPos->y - body->pos.y;
        delta.z = resolvedPos->z - body->pos.z;
    } else {
        f32 cosYaw = (f32)coss(gs->target_node->yaw) / gStaticData_0905;
        f32 sinYaw = (f32)sins(gs->target_node->yaw) / gStaticData_0906;
        f32 offX = gs->target_state->range_spec->dist * cosYaw;
        f32 offY = (f32)((f64)gs->target_state->height * 0.5);
        f32 offZ = gs->target_state->range_spec->dist * -sinYaw;

        delta.x = (offX + gs->target_node->pos.x) - body->pos.x;
        delta.y = (offY + gs->target_node->pos.y) - body->pos.y;
        delta.z = (offZ + gs->target_node->pos.z) - body->pos.z;
    }

    speed = (f32)((f64)baseSpeedTable[gs->speed_tier] * (1.0 / (f64)kFloatConst_0276)) *
            tierMultTable[body->speed_scale_idx];
    distXZ = sqrtFn((delta.z * delta.z) + (delta.x * delta.x));
    effSpeed = speed;

    if (distXZ != 0.0f) {
        f32 invDist = (f32)(1.0 / (f64)distXZ);
        proj = (gs->target_state->vel_x * (delta.x * invDist)) +
               ((delta.z * invDist) * gs->target_state->vel_z);
        if ((f64)proj > 0.0) {
            effSpeed += proj;
        }
    }

    frames = (s16)(distXZ / effSpeed);
    body->frames = frames;
    body->total_frames = frames;
    body->gravity = gs->target_state->gravity;

    dir = delta;
    CoreObj_Math_0100(&dir, 1.0f);

    body->vel.x = dir.x * effSpeed;
    body->vel.y = dir.y * effSpeed;
    body->vel.z = dir.z * effSpeed;
    body->vel.y = (f32)((f64)body->vel.y + ((0.5 * (f64)(-body->gravity)) * (f64)body->frames));

    CoreObj_Math_0092(&xform, 0, delta.x, delta.y, delta.z);
    applyRotFn(model, body->spin_angle, xform.rot.x, xform.rot.y, xform.rot.z);

    body->spin_angle = (s16)((f64)body->spin_angle - ((3.0 * (*spinBase / (f64)kFloatConst_0276)) * *spinScale));

    if (body->speed_scale_idx == 0) {
        sfxFn(0x21AU, &gs->target_node->pos);
    }

    node->flags |= 0x1000U;
    pushStateFn(node->state_slots, &node->state_depth);
}

void GfxRender_Math_0086(void *nodePtr) {
    RenderPipelineEtaGfxRenderNode *node = nodePtr;
    GfxProjState *state = node->proj_state;
    GfxProjBody *body = &state->body;
    GfxProjModel *model = node->model;
    void *resolvedRaw = TransformNode_ResolveBuffer(&body->resolve_flags);
    Vec3f *targetPos = resolvedRaw;
    void *tableRaw = &gStaticData_0236;
    const GfxStateHandler *handlers = tableRaw;
    void *bounceSfxRaw = &gStaticData_0240;
    const u16 *bounceSfxTable = bounceSfxRaw;
    void *impactSfxRaw = &gStaticData_0241;
    const u16 *impactSfxTable = impactSfxRaw;
    void *colRadiusRaw = &gStaticData_0242;
    const f32 *colRadiusTable = colRadiusRaw;
    void *impactCounterRaw = &gStaticData_0243;
    s32 *impactCounter = impactCounterRaw;
    void *spinBaseRaw = &gStaticData_0910;
    const f64 *spinBase = spinBaseRaw;
    void *spinScaleRaw = &gStaticData_0911;
    const f64 *spinScale = spinScaleRaw;
    void *sqrtFnRaw = __osSdkHelper_118;
    f32 (*sqrtFn)(f32) = sqrtFnRaw;
    void *setStateFnRaw = CoreObj_Leaf_0044;
    void (*setStateFn)(void *, void *, s16) = setStateFnRaw;
    void *pushStateFnRaw = CoreObj_Leaf_0039;
    void (*pushStateFn)(void *, void *) = pushStateFnRaw;
    void *applyRotFnRaw = CoreMath_Math_0003;
    void (*applyRotFn)(void *, s16, f32, f32, f32) = applyRotFnRaw;
    void *sfxFnRaw = Archive_Math_0176;
    void (*sfxFn)(u16, void *) = sfxFnRaw;
    GfxTransformWork xform;
    Vec3f predErr;
    Vec3f nextPos;
    Vec3f delta;
    s16 frames = body->frames;
    f32 framesF = (f32)frames;
    f32 blend;
    s32 hitResult;

    predErr.x = targetPos->x - (body->target_pos.x + (body->vel.x * framesF));
    predErr.y = targetPos->y - (f32)((f64)(body->target_pos.y + (body->vel.y * framesF)) +
                                      ((0.5 * (f64)body->gravity) * (f64)(u32)(frames * frames)));
    predErr.z = targetPos->z - (body->target_pos.z + (body->vel.z * framesF));

    if (frames != 0) {
        if ((f64)sqrtFn((predErr.x * predErr.x) + (predErr.z * predErr.z)) < 10.0) {
            blend = 0.5f;
            if (body->total_frames != 0) {
                blend = (f32)(0.5 + ((0.5 * (f64)body->frames) / (f64)body->total_frames));
            }
            body->target_pos.x += predErr.x * blend;
            body->target_pos.y = (f32)((f64)body->target_pos.y + ((f64)(predErr.y * blend) * 0.5));
            body->target_pos.z += predErr.z * blend;
        }
    }

    body->pos.x += body->vel.x;
    body->pos.y += body->vel.y;
    body->pos.z += body->vel.z;
    body->target_pos.x += body->vel.x;
    body->target_pos.y += body->vel.y;
    body->target_pos.z += body->vel.z;
    body->vel.y += body->gravity;

    blend = 1.0f;
    if (body->total_frames != 0) {
        blend = 1.0f - ((f32)body->frames / (f32)body->total_frames);
    }

    nextPos.x = ((body->target_pos.x - body->pos.x) * blend) + body->pos.x;
    nextPos.y = ((body->target_pos.y - body->pos.y) * blend) + body->pos.y;
    nextPos.z = ((body->target_pos.z - body->pos.z) * blend) + body->pos.z;

    delta.x = nextPos.x - model->pos.x;
    delta.y = nextPos.y - model->pos.y;
    delta.z = nextPos.z - model->pos.z;

    model->pos = nextPos;

    hitResult = GfxRender_Math_0088(node, body->step_count++);
    if (hitResult < 0) {
        GfxStateSlot *slot;
        setStateFn(node->state_slots, &node->state_depth, 2);
        slot = &node->state_slots[node->state_depth];
        slot->step += 1;
        handlers[slot->handler_id](node);
        return;
    }

    if (hitResult != 0) {
        CoreObj_Math_0100(&delta, 1.0f);
        model->pos.x = body->hit_pos.x - delta.x;
        model->pos.y = body->hit_pos.y - delta.y;
        model->pos.z = body->hit_pos.z - delta.z;

        if ((f64)body->hit_normal.y <= 0.0) {
            s32 effectKind = (body->hit_surface == 4) ? 2 : 0;
            f32 dot2;

            ActorCore_Math_0053(effectKind, &model->pos, &body->vel, &body->hit_normal,
                                3.0f, 1.0f, GFX_RGBA_TRAIL_PRIMARY, GFX_RGBA_TRAIL_SECONDARY);

            body->target_pos = model->pos;
            body->pos = body->target_pos;

            dot2 = (f32)(2.0 * (f64)((body->vel.z * body->hit_normal.z) +
                                     ((body->vel.x * body->hit_normal.x) + (body->vel.y * body->hit_normal.y))));
            body->vel.x -= body->hit_normal.x * dot2;
            body->vel.y -= body->hit_normal.y * dot2;
            body->vel.z -= body->hit_normal.z * dot2;
            body->frames = 0;
            body->step_count = 0;
            body->trail_a = body->target_pos;
            body->trail_b = body->target_pos;
            body->trail_c = body->target_pos;

            sfxFn(bounceSfxTable[body->kind_08], &model->pos);
        } else {
            s32 count;

            if (body->kind_08 != 0) {
                WorldCol_Leaf_0104(&model->pos, (u8)body->kind_08,
                                   colRadiusTable[body->kind_08] * gStaticData_0909);
            } else {
                s32 effectKind = (body->hit_surface == 4) ? 2 : 0;
                ActorCore_Math_0053(effectKind, &model->pos, &body->vel, &body->hit_normal,
                                    3.0f, 1.0f, GFX_RGBA_TRAIL_PRIMARY, GFX_RGBA_TRAIL_SECONDARY);
            }

            count = *impactCounter + 1;
            *impactCounter = count;
            sfxFn(impactSfxTable[((count & 1) * 3) + body->kind_08], &model->pos);
            if (body->kind_08 != 0) {
                sfxFn(0x383U, &model->pos);
            }
            pushStateFn(node->state_slots, &node->state_depth);
        }
    }

    CoreObj_Math_0092(&xform, 0, delta.x, delta.y, delta.z);
    applyRotFn(model, body->spin_angle, xform.rot.x, xform.rot.y, xform.rot.z);

    body->spin_angle = (s16)((f64)body->spin_angle - ((3.0 * (*spinBase / (f64)kFloatConst_0276)) * *spinScale));
    if (body->frames != 0) {
        body->frames -= 1;
    }
}

void GfxRender_Leaf_0087(void *nodePtr) {
    RenderPipelineEtaGfxRenderNode *node = nodePtr;

    Flags_SetHighBit16(node->proj_state->vfx);
    node->callback(node);
}

s32 GfxRender_Math_0088(void *nodePtr, s32 stepIndex) {
    RenderPipelineEtaGfxRenderNode *node = nodePtr;
    GfxProjModel *model = node->model;
    GfxProjState *state = node->proj_state;
    GfxProjBody *body = &state->body;
    void *camSlotRaw = &gWorkMem_0460;
    GfxCamTarget * const *camSlot = camSlotRaw;
    GfxCamTarget *cam = *camSlot;
    void *maxDistRaw = &gStaticData_0912;
    const f64 *maxDist = maxDistRaw;
    void *spawnTmplRaw = &gStaticData_0328;
    const GfxSpriteSpawnDesc *spawnTmpl = spawnTmplRaw;
    void *sprayScaleRaw = &gStaticData_0244;
    const f32 *sprayScaleTable = sprayScaleRaw;
    void *sqrtFnRaw = __osSdkHelper_118;
    f32 (*sqrtFn)(f32) = sqrtFnRaw;
    void *spawnSpriteFnRaw = UiSprite_Step_0115;
    void *(*spawnSpriteFn)(s16, s32, void *, void *, void *, s32) = spawnSpriteFnRaw;
    void *sfxFnRaw = Archive_Math_0176;
    void (*sfxFn)(u16, void *) = sfxFnRaw;
    GfxRayHitInfo hitInfo;
    Vec3f rayDelta;
    Vec3f camDelta;
    s32 phase;

    camDelta.x = model->pos.x - cam->pos.x;
    camDelta.y = model->pos.y - cam->pos.y;
    camDelta.z = model->pos.z - cam->pos.z;

    if (*maxDist < (f64)sqrtFn((camDelta.z * camDelta.z) +
                               ((camDelta.x * camDelta.x) + (camDelta.y * camDelta.y)))) {
        return -1;
    }

    phase = stepIndex % 3;
    if (phase == 0) {
        rayDelta.x = model->pos.x - body->trail_a.x;
        rayDelta.y = model->pos.y - body->trail_a.y;
        rayDelta.z = model->pos.z - body->trail_a.z;
        GfxRender_Math_0093(&body->trail_a, &rayDelta, &hitInfo);
        body->trail_a = model->pos;

        if (hitInfo.extra_flags & 0x8000U) {
            u16 surfaceId = (*hitInfo.extra_surface_ptr) & 0xFFU;
            if ((surfaceId == 0x15U) || (surfaceId == 0x16U) || (surfaceId == 0x17U)) {
                GfxSpriteSpawnDesc spawnDesc = *spawnTmpl;
                void *sprite;

                spawnDesc.flags |= 0x100000U;
                sprite = spawnSpriteFn(0, 0xE, hitInfo.sprite_ctx, NULL, &spawnDesc, 0x20000000);
                if (sprite != NULL) {
                    f32 horizSpeed = sqrtFn((body->vel.x * body->vel.x) + (body->vel.z * body->vel.z));
                    f32 absVelY = (body->vel.y < 0.0f) ? -body->vel.y : body->vel.y;
                    f64 yMult = (body->kind_06 == 5) ? 7.0 : 2.0;
                    Vec3f spriteScale;

                    spriteScale.x = sprayScaleTable[body->kind_06] * horizSpeed;
                    spriteScale.y = sprayScaleTable[body->kind_06] * (f32)(yMult * (f64)absVelY);
                    spriteScale.z = sprayScaleTable[body->kind_06] * horizSpeed;
                    UiSprite_Math_0138(sprite, &spriteScale, 0x2000U);

                    if (surfaceId == 0x17U) {
                        UiSprite_Step_0144(sprite, (s32)0xD8282850U, 0x800U);
                        sfxFn(0x3A4U, &model->pos);
                    } else {
                        UiSprite_Step_0144(sprite, (s32)0xA0A8A050U, 0x800U);
                        sfxFn(0x28EU, &model->pos);
                    }
                }
                body->flags_00 |= 1U;
            }
        }

        if ((hitInfo.flags & 0x10000000U) &&
            (((rayDelta.z * hitInfo.normal_primary.z) +
              ((hitInfo.normal_primary.x * rayDelta.x) + (hitInfo.normal_primary.y * rayDelta.y))) < 0.0f)) {
            body->hit_pos = hitInfo.hit_pos;
            body->hit_normal = hitInfo.normal_primary;
            body->hit_surface = (s16)((*hitInfo.surface_ptr) & 0xFFU);
            return 1;
        }
    } else if (phase == 1) {
        rayDelta.x = model->pos.x - body->trail_b.x;
        rayDelta.y = model->pos.y - body->trail_b.y;
        rayDelta.z = model->pos.z - body->trail_b.z;
        GfxRender_Math_0095(&body->trail_b, &rayDelta, 0x3DCCCCCD, (s32)0xBDCCCCCDU, &hitInfo);
        body->trail_b = model->pos;

        if ((hitInfo.flags & 0x10000000U) &&
            (((rayDelta.z * hitInfo.normal_alt.z) +
              ((hitInfo.normal_alt.x * rayDelta.x) + (hitInfo.normal_alt.y * rayDelta.y))) < 0.0f)) {
            body->hit_pos = hitInfo.hit_pos;
            body->hit_normal = hitInfo.normal_primary;
            body->hit_surface = (s16)((*hitInfo.surface_ptr) & 0xFFU);
            return 1;
        }
    } else if (phase == 2) {
        rayDelta.x = model->pos.x - body->trail_c.x;
        rayDelta.y = model->pos.y - body->trail_c.y;
        rayDelta.z = model->pos.z - body->trail_c.z;
        GfxRender_Math_0094(&body->trail_c, &rayDelta, &hitInfo);
        body->trail_c = model->pos;

        if ((hitInfo.flags & 0x10000000U) &&
            (((rayDelta.z * hitInfo.normal_primary.z) +
              ((hitInfo.normal_primary.x * rayDelta.x) + (hitInfo.normal_primary.y * rayDelta.y))) < 0.0f)) {
            body->hit_pos = hitInfo.hit_pos;
            body->hit_normal = hitInfo.normal_primary;
            body->hit_surface = (s16)((*hitInfo.surface_ptr) & 0xFFU);
            return 1;
        }
    }

    if (hitInfo.flags & 0x80000000U) {
        return -1;
    }
    return 0;
}

void GfxRender_Math_0089(void *actorPtr, void *posPtr, void *outBufPtr, s32 mode) {
    GfxMechPlaneBuffer *outBuf = outBufPtr;
    void *flagTableRaw = &gStaticData_0249;
    const u32 *flagTable = flagTableRaw;
    void *tagBaseTableRaw = &gStaticData_0250;
    const u16 *tagBaseTable = tagBaseTableRaw;
    void *resolveMechFnRaw = WorldMech_Math_0181;
    void *(*resolveMechFn)(void *, void *, s32) = resolveMechFnRaw;
    void *colliderRaw;
    GfxMechCollider *collider;
    s32 setIdx;
    s32 planeIdx;

    CoreObj_Leaf_0010(outBuf, 0x258U);
    if (gWorkMem_0337 == NULL) {
        return;
    }

    colliderRaw = resolveMechFn(actorPtr, posPtr, mode);
    collider = colliderRaw;
    if (collider == NULL) {
        return;
    }

    for (setIdx = 0; setIdx < 2; setIdx++) {
        GfxMechPlaneSet *dstSet = &outBuf->sets[setIdx];

        for (planeIdx = 0; planeIdx < 3; planeIdx++) {
            GfxSourcePlane *src = (setIdx == 0)
                                      ? &collider->group_a[planeIdx * 2]
                                      : &collider->group_b[planeIdx * 2];

            if (src->active != 0) {
                GfxPlaneEntry *dst = &dstSet->planes[planeIdx];
                u32 flags = flagTable[planeIdx] | 0x30808000U;

                dst->dist = src->dist;
                dst->point = src->pos;
                if (src->rot_flag == 0) {
                    dst->normal = src->normal;
                } else {
                    GfxRender_Step_0097(&dst->normal, &src->normal, src->rot_flag);
                }
                dst->plane_d = -((dst->normal.x * dst->point.x) +
                                 (dst->normal.y * dst->point.y) +
                                 (dst->normal.z * dst->point.z));
                CoreObj_Leaf_0011(&dst->normal, dst->copy_buf, 0x10U);

                dst->tag_ptr = &dst->tag_id;
                dst->tag_id = tagBaseTable[planeIdx] + src->owner->tag_base;
                dst->owner = src->owner;
                dst->payload = src->payload;
                if (src->payload != NULL) {
                    flags |= 0x2000U;
                }
                dstSet->flags[planeIdx] = flags;
            }
        }
    }

    for (planeIdx = 0; planeIdx < 3; planeIdx++) {
        if ((outBuf->sets[0].flags[planeIdx] & 0x8000U) &&
            (outBuf->sets[1].flags[planeIdx] & 0x8000U)) {
            if (outBuf->sets[0].planes[planeIdx].dist < outBuf->sets[1].planes[planeIdx].dist) {
                outBuf->sets[1].flags[planeIdx] &= ~0x8000U;
            }
        }
    }
}

void GfxRender_Math_0090(void *actorPtr, void *outBufPtr) {
    Vec3f *actorPos = actorPtr;
    GfxEnemyPlaneBuffer *outBuf = outBufPtr;
    void *bitTableRaw = &gStaticData_0245;
    const u32 *bitTable = bitTableRaw;
    void *payloadBitTableRaw = &gStaticData_0246;
    const u32 *payloadBitTable = payloadBitTableRaw;
    void *countFlagTableRaw = &gStaticData_0248;
    const u32 *countFlagTable = countFlagTableRaw;
    void *colliderRaw;
    GfxMechCollider *collider;
    s32 setIdx;
    s32 planeIdx;

    CoreObj_Leaf_0010(outBuf, 0x188U);
    outBuf->sets[0].flags |= 0x08000000U;

    if (gWorkMem_0337 == NULL) {
        return;
    }

    colliderRaw = EnemyCore_Math_0012(actorPtr, 1);
    collider = colliderRaw;
    if (collider == NULL) {
        return;
    }

    for (setIdx = 0; setIdx < 2; setIdx++) {
        GfxEnemyPlaneSet *dstSet = &outBuf->sets[setIdx];
        s32 activeCount = 0;
        u32 setFlags = 0x08000000U;

        for (planeIdx = 0; planeIdx < 2; planeIdx++) {
            GfxSourcePlane *src = (setIdx == 0)
                                      ? &collider->group_a[planeIdx]
                                      : &collider->group_b[planeIdx];

            if (src->active != 0) {
                GfxPlaneEntry *dst = &dstSet->planes[planeIdx];

                activeCount += 1;
                setFlags = setFlags | 0x20000000U | bitTable[planeIdx];

                dst->dist = src->pos.y - actorPos->y;
                dst->point.x = actorPos->x;
                dst->point.y = src->pos.y;
                dst->point.z = actorPos->z;

                if (src->rot_flag == 0) {
                    dst->normal = src->normal;
                } else {
                    GfxRender_Step_0097(&dst->normal, &src->normal, src->rot_flag);
                }

                dst->plane_d = -((dst->normal.x * dst->point.x) +
                                 (dst->normal.z * dst->point.z) +
                                 (dst->normal.y * dst->point.y));
                CoreObj_Leaf_0011(&dst->normal, dst->copy_buf, 0x10U);

                dst->tag_ptr = &dst->tag_id;
                dst->tag_id = (u16)(src->owner->tag_base + 0x100U);
                dst->owner = src->owner;
                dst->payload = src->payload;
                if (src->payload != NULL) {
                    setFlags |= payloadBitTable[planeIdx];
                }
            }
        }

        dstSet->flags = setFlags | countFlagTable[activeCount];
    }

    if ((outBuf->sets[0].flags & 0x8000U) && (outBuf->sets[1].flags & 0x8000U)) {
        f32 abs0 = (outBuf->sets[0].planes[0].dist < 0.0f)
                       ? -outBuf->sets[0].planes[0].dist
                       : outBuf->sets[0].planes[0].dist;
        f32 abs1 = (outBuf->sets[1].planes[0].dist < 0.0f)
                       ? -outBuf->sets[1].planes[0].dist
                       : outBuf->sets[1].planes[0].dist;
        if (abs0 < abs1) {
            outBuf->sets[1].flags &= ~0x8000U;
        }
    }

    if ((outBuf->sets[0].flags & 0x800U) && (outBuf->sets[1].flags & 0x800U)) {
        f32 abs0 = (outBuf->sets[0].planes[1].dist < 0.0f)
                       ? -outBuf->sets[0].planes[1].dist
                       : outBuf->sets[0].planes[1].dist;
        f32 abs1 = (outBuf->sets[1].planes[1].dist < 0.0f)
                       ? -outBuf->sets[1].planes[1].dist
                       : outBuf->sets[1].planes[1].dist;
        if (abs0 < abs1) {
            outBuf->sets[1].flags &= ~0x800U;
        }
    }
}
