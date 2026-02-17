/**
 * mission_system.h - Mission / delivery contract system for Storm Courier
 *
 * Manages the pool of available delivery missions, tracks the active
 * mission state, and computes payouts based on time, package condition,
 * and storm exposure.
 */
#pragma once

#include "raylib.h"
#include "game/systems/package_system.h"
#include <stdbool.h>

/*---------------------------------------------------------------------------
 * Constants
 *---------------------------------------------------------------------------*/

#define MISSION_MAX_AVAILABLE    8
#define MISSION_DESC_MAX_LEN   256

/*---------------------------------------------------------------------------
 * Mission Difficulty
 *---------------------------------------------------------------------------*/

typedef enum MissionDifficulty {
    DIFF_MILD,
    DIFF_SEVERE,
    DIFF_CATASTROPHIC
} MissionDifficulty;

/*---------------------------------------------------------------------------
 * Mission Type
 *---------------------------------------------------------------------------*/

typedef enum MissionType {
    MISSION_STANDARD,
    MISSION_TIMED_MEDICAL,
    MISSION_FRAGILE_ART,
    MISSION_HAZMAT,
    MISSION_OVERSIZED,
    MISSION_RESCUE
} MissionType;

/*---------------------------------------------------------------------------
 * Mission
 *---------------------------------------------------------------------------*/

typedef struct Mission {
    MissionType       type;
    MissionDifficulty difficulty;
    PackageType       package_type;

    int               storm_level;          /* 1 - 5                         */
    float             time_limit;           /* Seconds; 0 = no time limit    */
    int               base_payout;          /* Currency units                */
    float             risk_multiplier;      /* Bonus multiplier for danger   */

    char              description[MISSION_DESC_MAX_LEN];

    Vector3           pickup_point;
    Vector3           delivery_point;

    bool              completed;
} Mission;

/*---------------------------------------------------------------------------
 * Mission State
 *---------------------------------------------------------------------------*/

typedef struct MissionState {
    /* Available contracts */
    Mission     available_missions[MISSION_MAX_AVAILABLE];
    int         available_count;

    /* Active mission */
    Mission    *current_mission;            /* NULL when no mission is active */
    float       mission_timer;              /* Elapsed time on current run   */
    float       total_exposure_time;        /* Cumulative storm exposure     */
    float       distance_traveled;

    /* Player progression context */
    int         reputation;
    int         currency;
} MissionState;

/*---------------------------------------------------------------------------
 * Functions
 *---------------------------------------------------------------------------*/

/**
 * Initialise the mission system (clears all state).
 */
void InitMissions(MissionState *state);

/**
 * Populate the available missions pool based on the player's reputation.
 *
 * @param state       Mission state.
 * @param reputation  Current player reputation score.
 */
void GenerateMissions(MissionState *state, int reputation);

/**
 * Accept and begin a mission from the available pool.
 *
 * @param state  Mission state.
 * @param index  Index into available_missions.
 * @return       True if the mission was started successfully.
 */
bool StartMission(MissionState *state, int index);

/**
 * Mark the current mission as completed and award payout.
 *
 * @param state  Mission state.
 */
void CompleteMission(MissionState *state);

/**
 * Fail the current mission (package destroyed, time expired, etc.).
 *
 * @param state  Mission state.
 */
void FailMission(MissionState *state);

/**
 * Return a read-only pointer to the active mission, or NULL.
 */
const Mission *GetCurrentMission(const MissionState *state);

/**
 * Compute the final payout for a completed delivery.
 *
 * @param state      Mission state (provides base_payout, risk_multiplier).
 * @param time       Seconds taken to deliver.
 * @param condition  Final package condition (0 = destroyed, 1 = pristine).
 * @param exposure   Cumulative storm exposure time in seconds.
 * @return           Calculated currency payout.
 */
int CalculatePayout(const MissionState *state, float time, float condition,
                    float exposure);
