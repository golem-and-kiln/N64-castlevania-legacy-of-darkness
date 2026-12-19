#ifndef CVL_PORT_HAZARD_RESCUE_H
#define CVL_PORT_HAZARD_RESCUE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CVL_HAZARD_MAX_HP                   10000
#define CVL_HAZARD_PENALTY_DMG              1500
#define CVL_HAZARD_INSTANT_KILL_DMG_THRESHOLD 5000
#define CVL_HAZARD_HISTORY_CAP              32
#define CVL_HAZARD_STABLE_FRAMES            3
#define CVL_HAZARD_MIN_STEP_XZ              6.0f
#define CVL_HAZARD_MIN_STEP_Y               4.0f
#define CVL_HAZARD_RESCUE_COOLDOWN_TICKS    20
#define CVL_HAZARD_IDLE_STATE_DEPTH         ((int16_t)-1)

typedef struct {
    float x;
    float y;
    float z;
    int16_t yaw;
    bool is_static;
    bool valid;
} CvlSafeSpot;

typedef struct {
    CvlSafeSpot spots[CVL_HAZARD_HISTORY_CAP];
    int count;
    int head;
    int16_t last_stage_id;
    uint32_t last_player_obj;
    int stable_frames;
    int rescue_cooldown;
} CvlHazardRescueState;

typedef bool (*CvlHazardProbeFn)(float x, float y, float z, float *out_floor_y, void *user_ctx);

void CvlHazardRescue_Reset(CvlHazardRescueState *st);
void CvlHazardRescue_BuildIdleStateStack(uint8_t out_stack[6], int16_t *out_depth);
bool CvlHazardRescue_IsFloorSurfaceSafe(uint8_t floor_surf);
bool CvlHazardRescue_IsZoneSurfaceSafe(uint8_t zone_surf);
bool CvlHazardRescue_ShouldInterceptDeath(uint32_t player_data_flags,
                                          uint32_t global_flags_28c4,
                                          int16_t cur_hp,
                                          int16_t death_type);
int16_t CvlHazardRescue_ComputePenaltyDamage(int16_t cur_hp, bool *out_survives);
void CvlHazardRescue_TickSafePosition(CvlHazardRescueState *st,
                                      int16_t stage_id,
                                      uint32_t player_obj,
                                      bool eligible,
                                      bool is_static_floor,
                                      float px,
                                      float py,
                                      float pz,
                                      int16_t yaw);
bool CvlHazardRescue_SelectRespawnSpot(const CvlHazardRescueState *st,
                                       float cur_x,
                                       float cur_y,
                                       float cur_z,
                                       CvlHazardProbeFn probe_fn,
                                       void *user_ctx,
                                       CvlSafeSpot *out_spot);

#ifdef __cplusplus
}
#endif

#endif /* CVL_PORT_HAZARD_RESCUE_H */
