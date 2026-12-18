/* Outer Wall boss camera tracking module. */

#include "game_api.h"
#include "stages/stage_outer_wall_epsilon.h"

static const CvlMtx4f sRotRightMtx = {{
    { 0.0f, 0.0f, -1.0f, 0.0f },
    { 0.0f, 1.0f,  0.0f, 0.0f },
    { 1.0f, 0.0f,  0.0f, 0.0f },
    { 0.0f, 0.0f,  0.0f, 1.0f },
}};

static const CvlMtx4f sRotLeftMtx = {{
    {  0.0f, 0.0f, 1.0f, 0.0f },
    {  0.0f, 1.0f, 0.0f, 0.0f },
    { -1.0f, 0.0f, 0.0f, 0.0f },
    {  0.0f, 0.0f, 0.0f, 1.0f },
}};

static StageOuterWallBossNode *sBossTargetNode = NULL;

void StageOuterWall_Math_0127(void *node) {
    StageOuterWallCamObj *camObj = node;
    StageOuterWallCamState *camState = camObj->cam_state;
    StageOuterWallActor *bossActor;
    Vec3f playerPos;
    Vec3f bossPos;
    Vec3f bossToPlayer;
    Vec3f midPos;
    Vec3f midToCam;
    Vec3f playerToCam;
    Vec3f sideOffset;
    Vec3f camEye;
    Vec3f midToPlayer;
    Vec3f camLook;
    CvlMtx4f rotRight;
    CvlMtx4f rotLeft;
    f32 slopeDiff;
    f32 eyeScale;
    f32 dist;
    f32 clampedDist;
    f32 lookBlend;
    s32 useRightSide;

    if (sBossTargetNode == NULL) {
        sBossTargetNode = CoreObj_Step_0056(0x20EF);
    }

    if (sBossTargetNode == NULL || gGameState.state_field_2968 == 0) {
        return;
    }

    bossActor = sBossTargetNode->actor;
    if (bossActor == NULL) {
        return;
    }

    GfxVfx_Leaf_0137(&playerPos, gGameState.state_field_2960 + 0x50);
    GfxVfx_Leaf_0137(&bossPos, &bossActor->pos);
    playerPos.y = 20.0f;
    bossPos.y = 20.0f;

    Archive_Leaf_0096(&bossToPlayer, &bossPos, &playerPos);
    Archive_Leaf_0095(&midPos, &bossPos, &playerPos);
    Archive_Leaf_0099(&midPos, &midPos, 0.5f);

    Archive_Leaf_0096(&midToCam, &midPos, &camState->eye_pos);
    Archive_Leaf_0096(&playerToCam, &playerPos, &camState->eye_pos);

    if (midToCam.x == 0.0f) {
        midToCam.x = 0.1f;
    }

    slopeDiff = -playerToCam.z - ((-midToCam.z * playerToCam.x) / midToCam.x);
    useRightSide = 1;
    if ((slopeDiff >= 0.0f && midToCam.x >= 0.0f) || (slopeDiff <= 0.0f && midToCam.x <= 0.0f)) {
        useRightSide = 0;
    }

    rotRight = sRotRightMtx;
    rotLeft = sRotLeftMtx;

    if (useRightSide != 0) {
        Archive_Leaf_0110(&sideOffset, &bossToPlayer, &rotRight);
    } else {
        Archive_Leaf_0110(&sideOffset, &bossToPlayer, &rotLeft);
    }

    eyeScale = (f32)((Archive_Step_0092(&sideOffset, &midToCam) * 0.03) + 1.0);
    if (eyeScale > 3.0) {
        eyeScale = 3.0f;
    }

    Archive_Leaf_0099(&sideOffset, &sideOffset, 1.2f);
    dist = Archive_Math_0093(&sideOffset);
    if (dist < 50.0) {
        Archive_Math_0094(&sideOffset, &sideOffset, 50.0f);
        dist = 50.0f;
    }
    if (dist > 120.0) {
        Archive_Math_0094(&sideOffset, &sideOffset, 120.0f);
        dist = 120.0f;
    }

    Archive_Leaf_0095(&camEye, &midPos, &sideOffset);
    camEye.y = (f32)((dist * 0.5) + 20.0);
    if (camEye.y > 80.0) {
        camEye.y = 80.0f;
    }

    GfxVfx_Leaf_0136(&camEye, &camEye, &camState->eye_pos);
    GfxVfx_Math_0123(&camEye, eyeScale);
    Archive_Step_0107(&camEye);
    PlayerCore_Step_0095(camObj, &camEye);

    Archive_Leaf_0096(&midToPlayer, &midPos, &playerPos);
    clampedDist = (dist < 90.0f) ? 90.0f : dist;
    lookBlend = (f32)(1.0 - ((clampedDist - 90.0f) * 0.01));
    if (lookBlend < 0.5) {
        lookBlend = 0.5f;
    }

    Archive_Leaf_0099(&midToPlayer, &midToPlayer, lookBlend);
    Archive_Leaf_0095(&midToPlayer, &midToPlayer, &playerPos);
    GfxVfx_Leaf_0137(&camLook, &midToPlayer);
    camLook.y = 35.0f;

    GfxVfx_Leaf_0136(&camLook, &camLook, &camState->look_pos);
    GfxVfx_Math_0123(&camLook, 2.0f);
    Archive_Step_0107(&camLook);
    GfxVfx_Leaf_0135(&camLook, &camLook, &camState->look_pos);
    PlayerCore_Step_0043(camObj, &camLook);
}
