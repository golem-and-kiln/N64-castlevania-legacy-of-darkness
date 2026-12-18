/* Spherical orbit (radius, pitch, yaw) integration, clamping, and position projection. */

#include "game_api.h"
#include "player/player_common_theta.h"

#define THETA_RAD_TO_DEG         180.0
#define THETA_PI                 3.14159265359
#define THETA_TWO_PI             6.28318530718
#define THETA_HALF_PI            1.57079632679
#define THETA_THREE_HALVES_PI    4.71238898038
#define THETA_DEG_TO_BIN_ANGLE   182.044448853
#define THETA_TRIG_SCALE         32767.0f

#define THETA_DAMPING_DEFAULT    0.75f
#define THETA_DAMPING_OFFSET     0.800000012f
#define THETA_EPSILON            0.00100000005f

#define THETA_YAW_STEP_LIMIT     0.209439516f
#define THETA_YAW_STEP_LIMIT_D   0.209439510239
#define THETA_PITCH_STEP_LIMIT   0.52359879f
#define THETA_PITCH_STEP_LIMIT_D 0.523598775598
#define THETA_PITCH_MAX          1.22173047f
#define THETA_PITCH_MAX_D        1.2217304764
#define THETA_PITCH_MIN          (-0.34906584f)
#define THETA_PITCH_MIN_D        (-0.349065850399)
#define THETA_RADIUS_VEL_LIMIT   5.0f

static u16 PlayerTheta_RadToAngle(f32 radians) {
    f64 scaled = (((f64)radians * THETA_RAD_TO_DEG) / THETA_PI) * THETA_DEG_TO_BIN_ANGLE;

    if (scaled <= -1.0) {
        return 0xFFFFU;
    }
    if (scaled < 0.0) {
        return 0U;
    }
    return (u16)(u32)scaled;
}

static f32 PlayerTheta_ClampFloat(f32 value, f32 min_val, f32 max_val) {
    if (value > max_val) {
        return max_val;
    }
    if (value < min_val) {
        return min_val;
    }
    return value;
}

static f32 PlayerTheta_ClampYawStep(f32 value) {
    f64 wide = (f64)value;

    if (wide > THETA_YAW_STEP_LIMIT_D) {
        return THETA_YAW_STEP_LIMIT;
    }
    if (wide < -THETA_YAW_STEP_LIMIT_D) {
        return -THETA_YAW_STEP_LIMIT;
    }
    return value;
}

static f32 PlayerTheta_FoldPitch(f32 angle) {
    f32 abs_angle = (angle < 0.0f) ? -angle : angle;
    f64 wide;

    if ((f64)abs_angle <= THETA_HALF_PI) {
        return angle;
    }
    wide = (f64)angle;
    if (wide < THETA_THREE_HALVES_PI) {
        return (f32)(THETA_PI - wide);
    }
    return (f32)(wide - THETA_TWO_PI);
}

static f32 PlayerTheta_ClampPitchValue(f32 angle) {
    f32 folded = PlayerTheta_FoldPitch(angle);
    f64 wide = (f64)folded;

    if (wide > THETA_PITCH_MAX_D) {
        return THETA_PITCH_MAX;
    }
    if (wide < THETA_PITCH_MIN_D) {
        return THETA_PITCH_MIN;
    }
    return folded;
}

static f32 PlayerTheta_ClampPitchStep(f32 value) {
    f32 folded = PlayerTheta_FoldPitch(value);
    f64 wide = (f64)folded;

    if (wide > THETA_PITCH_STEP_LIMIT_D) {
        return THETA_PITCH_STEP_LIMIT;
    }
    if (wide < -THETA_PITCH_STEP_LIMIT_D) {
        return -THETA_PITCH_STEP_LIMIT;
    }
    return folded;
}

void PlayerCore_Math_0206(void *origin_pos, void *out_pos, void *theta_ptr, void *out_ptr, void *offset_ptr) {
    PlayerThetaState *theta = theta_ptr;
    PlayerThetaOffset *offset = offset_ptr;
    Vec3f pos;
    s16 sin_or_cos_yaw;
    s16 cos_pitch;
    s16 sin_pitch;

    if ((origin_pos == NULL) || (out_pos == NULL) || (theta == NULL)) {
        return;
    }

    PlayerCore_Leaf_0207(theta, out_ptr, offset);
    PlayerCore_Leaf_0208(theta, out_ptr, offset);
    PlayerCore_Leaf_0209(theta, out_ptr);
    Archive_Leaf_0097(&pos, origin_pos);

    sin_or_cos_yaw = coss(PlayerTheta_RadToAngle(theta->yaw));
    cos_pitch = coss(PlayerTheta_RadToAngle(theta->pitch));
    pos.x += theta->radius * ((f32)cos_pitch / THETA_TRIG_SCALE) * ((f32)sin_or_cos_yaw / THETA_TRIG_SCALE);

    sin_or_cos_yaw = sins(PlayerTheta_RadToAngle(theta->yaw));
    cos_pitch = coss(PlayerTheta_RadToAngle(theta->pitch));
    pos.z += theta->radius * ((f32)cos_pitch / THETA_TRIG_SCALE) * -((f32)sin_or_cos_yaw / THETA_TRIG_SCALE);

    sin_pitch = sins(PlayerTheta_RadToAngle(theta->pitch));
    pos.y += theta->radius * ((f32)sin_pitch / THETA_TRIG_SCALE);

    Archive_Leaf_0097(out_pos, &pos);
    PlayerCore_Leaf_0211(theta);
    PlayerCore_Leaf_0214(theta, 0.0f);
    PlayerCore_Leaf_0219(theta, 0.0f);
    PlayerCore_Leaf_0228(theta, 0.0f);

    if (offset != NULL) {
        PlayerCore_Leaf_0215(offset, 0.0f);
        PlayerCore_Leaf_0220(offset, 0.0f);
    }
}

void PlayerCore_Leaf_0207(void *theta_ptr, void *out_ptr, void *offset_ptr) {
    PlayerThetaState *theta = theta_ptr;
    PlayerThetaOutput *out = out_ptr;
    PlayerThetaOffset *offset = offset_ptr;
    f32 vel;
    f32 abs_vel;
    f32 yaw;

    if (theta == NULL) {
        return;
    }

    vel = theta->yaw_vel + theta->yaw_accel;
    if ((theta->flags & THETA_FLAG_YAW_OUT) == 0) {
        vel *= THETA_DAMPING_DEFAULT;
    }

    if (offset != NULL) {
        offset->yaw_vel = (offset->yaw_vel + offset->yaw_accel) * THETA_DAMPING_OFFSET;
        vel += offset->yaw_vel;
    }

    vel = PlayerTheta_ClampYawStep(vel);
    abs_vel = (vel < 0.0f) ? -vel : vel;
    if (abs_vel < THETA_EPSILON) {
        vel = 0.0f;
    }
    theta->yaw_vel = vel;

    yaw = theta->yaw + vel;
    if (yaw < 0.0f) {
        yaw = (f32)((f64)yaw + THETA_TWO_PI);
    }
    if ((f64)yaw > THETA_TWO_PI) {
        yaw = (f32)((f64)yaw - THETA_TWO_PI);
    }
    theta->yaw = yaw;

    if (((theta->flags & THETA_FLAG_YAW_OUT) != 0) && (out != NULL)) {
        out->yaw = yaw;
    }
}

void PlayerCore_Leaf_0208(void *theta_ptr, void *out_ptr, void *offset_ptr) {
    PlayerThetaState *theta = theta_ptr;
    PlayerThetaOutput *out = out_ptr;
    PlayerThetaOffset *offset = offset_ptr;
    f32 vel;
    f32 abs_vel;
    f32 pitch;

    if (theta == NULL) {
        return;
    }

    vel = theta->pitch_vel + theta->pitch_accel;
    if ((theta->flags & THETA_FLAG_PITCH_OUT) == 0) {
        vel *= THETA_DAMPING_DEFAULT;
    }

    if ((f64)vel > THETA_PITCH_STEP_LIMIT_D) {
        vel = THETA_PITCH_STEP_LIMIT;
    } else if ((f64)vel < -THETA_PITCH_STEP_LIMIT_D) {
        vel = -THETA_PITCH_STEP_LIMIT;
    }

    abs_vel = (vel < 0.0f) ? -vel : vel;
    if (abs_vel < THETA_EPSILON) {
        vel = 0.0f;
    }
    theta->pitch_vel = vel;

    pitch = theta->pitch + vel;
    if ((f64)pitch > THETA_PITCH_MAX_D) {
        pitch = THETA_PITCH_MAX;
    } else if ((f64)pitch < THETA_PITCH_MIN_D) {
        pitch = THETA_PITCH_MIN;
    }
    theta->pitch = pitch;

    if (((theta->flags & THETA_FLAG_PITCH_OUT) != 0) && (out != NULL)) {
        out->pitch = pitch;
    }

    if (offset != NULL) {
        offset->pitch = offset->pitch_next;
        if (out != NULL) {
            out->pitch += offset->pitch;
        }
    }
}

void PlayerCore_Leaf_0209(void *theta_ptr, void *out_ptr) {
    PlayerThetaState *theta = theta_ptr;
    PlayerThetaOutput *out = out_ptr;
    f32 vel;
    f32 abs_vel;
    f32 radius;

    if (theta == NULL) {
        return;
    }

    vel = theta->radius_vel + theta->radius_accel;
    if ((theta->flags & THETA_FLAG_RADIUS_OUT) == 0) {
        vel *= THETA_DAMPING_DEFAULT;
    }

    vel = PlayerTheta_ClampFloat(vel, -THETA_RADIUS_VEL_LIMIT, THETA_RADIUS_VEL_LIMIT);
    abs_vel = (vel < 0.0f) ? -vel : vel;
    if (abs_vel < THETA_EPSILON) {
        vel = 0.0f;
    }
    theta->radius_vel = vel;

    radius = PlayerTheta_ClampFloat(theta->radius + vel, theta->radius_min, theta->radius_max);
    theta->radius = radius;

    if (((theta->flags & THETA_FLAG_RADIUS_OUT) != 0) && (out != NULL)) {
        out->radius = radius;
    }
}

void PlayerCore_Leaf_0210(void *theta_ptr, s32 flag_bits) {
    PlayerThetaState *theta = theta_ptr;

    if (theta != NULL) {
        theta->flags |= (u8)(flag_bits & 0xFF);
    }
}

void PlayerCore_Leaf_0211(void *theta_ptr) {
    PlayerThetaState *theta = theta_ptr;

    if (theta != NULL) {
        theta->flags = 0U;
    }
}

void PlayerCore_Leaf_0212(void *theta_ptr, f32 yaw) {
    PlayerThetaState *theta = theta_ptr;

    if (theta == NULL) {
        return;
    }
    if (yaw < 0.0f) {
        theta->yaw = (f32)((f64)yaw + THETA_TWO_PI);
        return;
    }
    if ((f64)yaw > THETA_TWO_PI) {
        theta->yaw = (f32)((f64)yaw - THETA_TWO_PI);
        return;
    }
    theta->yaw = yaw;
}

void PlayerCore_Leaf_0213(void *theta_ptr, f32 yaw_vel) {
    PlayerThetaState *theta = theta_ptr;

    if (theta != NULL) {
        theta->yaw_vel = PlayerTheta_ClampYawStep(yaw_vel);
    }
}

void PlayerCore_Leaf_0214(void *theta_ptr, f32 yaw_accel) {
    PlayerThetaState *theta = theta_ptr;

    if (theta != NULL) {
        theta->yaw_accel = PlayerTheta_ClampYawStep(yaw_accel);
    }
}

void PlayerCore_Leaf_0215(void *offset_ptr, f32 yaw_accel) {
    PlayerThetaOffset *offset = offset_ptr;

    if (offset != NULL) {
        offset->yaw_accel = PlayerTheta_ClampYawStep(yaw_accel);
    }
}

s32 PlayerCore_Math_0216(void *theta_ptr, f32 target_yaw, f32 rate) {
    PlayerThetaState *theta = theta_ptr;
    f32 cur_yaw;
    f32 diff;
    f32 abs_diff;

    if (theta == NULL) {
        return 0;
    }

    cur_yaw = theta->yaw;
    diff = cur_yaw - target_yaw;
    abs_diff = (cur_yaw < target_yaw) ? -diff : diff;
    if (abs_diff < THETA_EPSILON) {
        PlayerCore_Leaf_0212(theta, target_yaw);
        return 0;
    }

    if ((f64)diff > THETA_PI) {
        theta->yaw = (f32)((f64)cur_yaw - THETA_TWO_PI);
        cur_yaw = theta->yaw;
        diff = cur_yaw - target_yaw;
    } else if ((f64)diff < -THETA_PI) {
        theta->yaw = (f32)((f64)cur_yaw + THETA_TWO_PI);
        cur_yaw = theta->yaw;
        diff = cur_yaw - target_yaw;
    }

    PlayerCore_Leaf_0212(theta, cur_yaw - (diff * rate));
    return 1;
}

void PlayerCore_Leaf_0217(void *theta_ptr, f32 pitch) {
    PlayerThetaState *theta = theta_ptr;

    if (theta != NULL) {
        theta->pitch = PlayerTheta_ClampPitchValue(pitch);
    }
}

void PlayerCore_Leaf_0218(void *theta_ptr, f32 pitch_vel) {
    PlayerThetaState *theta = theta_ptr;

    if (theta != NULL) {
        theta->pitch_vel = PlayerTheta_ClampPitchStep(pitch_vel);
    }
}

void PlayerCore_Leaf_0219(void *theta_ptr, f32 pitch_accel) {
    PlayerThetaState *theta = theta_ptr;

    if (theta != NULL) {
        theta->pitch_accel = PlayerTheta_ClampPitchStep(pitch_accel);
    }
}

void PlayerCore_Leaf_0220(void *offset_ptr, f32 pitch_next) {
    PlayerThetaOffset *offset = offset_ptr;

    if (offset != NULL) {
        offset->pitch_next = PlayerTheta_ClampPitchStep(pitch_next);
    }
}

s32 PlayerCore_Math_0221(void *theta_ptr, f32 target_pitch, f32 rate) {
    PlayerThetaState *theta = theta_ptr;
    f32 cur_pitch;
    f32 diff;
    f32 abs_diff;

    if (theta == NULL) {
        return 0;
    }

    cur_pitch = theta->pitch;
    diff = cur_pitch - target_pitch;
    abs_diff = (cur_pitch < target_pitch) ? -diff : diff;
    if (abs_diff < THETA_EPSILON) {
        PlayerCore_Leaf_0217(theta, target_pitch);
        return 0;
    }

    PlayerCore_Leaf_0217(theta, cur_pitch - (diff * rate));
    return 1;
}

void PlayerCore_Leaf_0222(void *offset_ptr, f32 pitch) {
    PlayerThetaOffset *offset = offset_ptr;

    if (offset != NULL) {
        offset->pitch = PlayerTheta_ClampPitchValue(pitch);
    }
}

f32 PlayerCore_Leaf_0223(void *theta_ptr) {
    PlayerThetaState *theta = theta_ptr;

    if (theta == NULL) {
        return 0.0f;
    }
    return theta->yaw;
}

f32 PlayerCore_Leaf_0224(void *theta_ptr) {
    PlayerThetaState *theta = theta_ptr;

    if (theta == NULL) {
        return 0.0f;
    }
    return theta->yaw_vel;
}

f32 PlayerCore_Leaf_0225(void *theta_ptr, f32 radius) {
    PlayerThetaState *theta = theta_ptr;
    f32 clamped;

    if (theta == NULL) {
        return 0.0f;
    }
    clamped = PlayerTheta_ClampFloat(radius, theta->radius_min, theta->radius_max);
    theta->radius = clamped;
    return clamped;
}

f32 PlayerCore_Leaf_0226(void *theta_ptr, f32 radius_target) {
    PlayerThetaState *theta = theta_ptr;
    f32 clamped;

    if (theta == NULL) {
        return 0.0f;
    }
    clamped = PlayerTheta_ClampFloat(radius_target, theta->radius_min, theta->radius_max);
    theta->radius_target = clamped;
    return clamped;
}

f32 PlayerCore_Leaf_0227(void *theta_ptr, f32 radius_vel) {
    PlayerThetaState *theta = theta_ptr;
    f32 clamped;

    if (theta == NULL) {
        return 0.0f;
    }
    clamped = PlayerTheta_ClampFloat(radius_vel, -THETA_RADIUS_VEL_LIMIT, THETA_RADIUS_VEL_LIMIT);
    theta->radius_vel = clamped;
    return clamped;
}

f32 PlayerCore_Leaf_0228(void *theta_ptr, f32 radius_accel) {
    PlayerThetaState *theta = theta_ptr;
    f32 clamped;

    if (theta == NULL) {
        return 0.0f;
    }
    clamped = PlayerTheta_ClampFloat(radius_accel, -THETA_RADIUS_VEL_LIMIT, THETA_RADIUS_VEL_LIMIT);
    theta->radius_accel = clamped;
    return clamped;
}

void PlayerCore_Leaf_0229(void *theta_ptr, f32 radius_min) {
    PlayerThetaState *theta = theta_ptr;

    if (theta != NULL) {
        theta->radius_min = radius_min;
    }
}

void PlayerCore_Leaf_0230(void *theta_ptr, f32 radius_max) {
    PlayerThetaState *theta = theta_ptr;

    if (theta != NULL) {
        theta->radius_max = radius_max;
    }
}

s32 PlayerCore_Math_0231(void *theta_ptr, f32 target_radius, f32 rate) {
    PlayerThetaState *theta = theta_ptr;
    f32 cur_radius;
    f32 diff;
    f32 abs_diff;

    if (theta == NULL) {
        return 0;
    }

    cur_radius = theta->radius;
    diff = cur_radius - target_radius;
    abs_diff = (cur_radius < target_radius) ? -diff : diff;
    if (abs_diff < THETA_EPSILON) {
        PlayerCore_Leaf_0225(theta, target_radius);
        return 0;
    }

    PlayerCore_Leaf_0225(theta, cur_radius - (diff * rate));
    return 1;
}
