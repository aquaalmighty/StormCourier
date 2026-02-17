/**
 * mission_system.c - Mission lifecycle, delivery contracts, and scoring
 */

#include "game/systems/mission_system.h"
#include "game/systems/storm_system.h"
#include "raylib.h"

#include <stdlib.h>
#include <string.h>
#include <math.h>

/*---------------------------------------------------------------------------
 * Delivery points pool
 *---------------------------------------------------------------------------*/

#define NUM_DELIVERY_LOCATIONS 8

static const Vector3 delivery_locations[NUM_DELIVERY_LOCATIONS] = {
    {  40.0f, 0.0f,  40.0f },
    { 120.0f, 0.0f,  60.0f },
    { 200.0f, 0.0f, 100.0f },
    { 160.0f, 0.0f, 200.0f },
    {  80.0f, 0.0f, 240.0f },
    { 260.0f, 0.0f, 160.0f },
    { 100.0f, 0.0f, 140.0f },
    { 220.0f, 0.0f, 280.0f }
};

static const char *mission_descriptions[] = {
    "Deliver a standard package to the drop-off point.",
    "Rush medical supplies to the clinic -- time is critical!",
    "Transport a delicate piece of art through the storm.",
    "Carry hazardous materials safely to the lab.",
    "Move oversized freight to the warehouse.",
    "Haul heavy cargo across the district."
};

/*---------------------------------------------------------------------------
 * Helpers
 *---------------------------------------------------------------------------*/

static int RandRange(int lo, int hi)
{
    if (hi <= lo) return lo;
    return lo + (rand() % (hi - lo + 1));
}

static float RandFloat(float lo, float hi)
{
    return lo + ((float)rand() / (float)RAND_MAX) * (hi - lo);
}

/*---------------------------------------------------------------------------
 * Public API
 *---------------------------------------------------------------------------*/

void InitMissions(MissionState *state)
{
    memset(state, 0, sizeof(*state));
    state->currency   = 100;
    state->reputation = 0;
}

void GenerateMissions(MissionState *state, int reputation)
{
    int count = RandRange(3, 5);
    if (count > MISSION_MAX_AVAILABLE) count = MISSION_MAX_AVAILABLE;
    state->available_count = count;

    for (int i = 0; i < count; i++) {
        Mission *m = &state->available_missions[i];
        memset(m, 0, sizeof(*m));
        m->completed = false;

        if (reputation < 50) {
            m->package_type = (RandRange(0, 1) == 0) ? PACKAGE_STANDARD : PACKAGE_MEDICAL;
            m->difficulty   = DIFF_MILD;
            m->storm_level  = RandRange(1, 2);
        } else if (reputation < 150) {
            PackageType choices[] = { PACKAGE_STANDARD, PACKAGE_MEDICAL,
                                      PACKAGE_FRAGILE, PACKAGE_HAZARDOUS };
            m->package_type = choices[RandRange(0, 3)];
            m->difficulty   = (RandRange(0, 1) == 0) ? DIFF_MILD : DIFF_SEVERE;
            m->storm_level  = RandRange(2, 3);
        } else {
            PackageType all[] = { PACKAGE_STANDARD, PACKAGE_MEDICAL,
                                  PACKAGE_FRAGILE, PACKAGE_HAZARDOUS,
                                  PACKAGE_OVERSIZED, PACKAGE_HEAVY };
            m->package_type = all[RandRange(0, 5)];
            int d = RandRange(0, 2);
            m->difficulty   = (MissionDifficulty)d;
            m->storm_level  = RandRange(3, 5);
        }

        /* Payout based on difficulty */
        switch (m->difficulty) {
            case DIFF_MILD:         m->base_payout = RandRange(100, 200); break;
            case DIFF_SEVERE:       m->base_payout = RandRange(300, 500); break;
            case DIFF_CATASTROPHIC: m->base_payout = RandRange(600, 1000); break;
            default:                m->base_payout = 100; break;
        }

        /* Risk multiplier */
        int r = RandRange(0, 2);
        m->risk_multiplier = (r == 0) ? 1.0f : (r == 1) ? 1.5f : 2.5f;

        /* Time limit */
        if (m->package_type == PACKAGE_MEDICAL) {
            m->time_limit = 120.0f;
        } else if (m->difficulty == DIFF_CATASTROPHIC) {
            m->time_limit = 180.0f;
        } else {
            m->time_limit = 0.0f;
        }

        /* Mission type */
        switch (m->package_type) {
            case PACKAGE_STANDARD:   m->type = MISSION_STANDARD;     break;
            case PACKAGE_MEDICAL:    m->type = MISSION_TIMED_MEDICAL; break;
            case PACKAGE_FRAGILE:    m->type = MISSION_FRAGILE_ART;   break;
            case PACKAGE_HAZARDOUS:  m->type = MISSION_HAZMAT;        break;
            case PACKAGE_OVERSIZED:  m->type = MISSION_OVERSIZED;     break;
            default:                 m->type = MISSION_STANDARD;      break;
        }

        /* Pickup and delivery points */
        int pickup_idx   = RandRange(0, NUM_DELIVERY_LOCATIONS - 1);
        int delivery_idx = pickup_idx;
        while (delivery_idx == pickup_idx) {
            delivery_idx = RandRange(0, NUM_DELIVERY_LOCATIONS - 1);
        }
        m->pickup_point   = delivery_locations[pickup_idx];
        m->delivery_point = delivery_locations[delivery_idx];

        /* Description */
        strncpy(m->description,
                mission_descriptions[(int)m->package_type % 6],
                MISSION_DESC_MAX_LEN - 1);
    }
}

bool StartMission(MissionState *state, int index)
{
    if (index < 0 || index >= state->available_count) return false;

    state->current_mission       = &state->available_missions[index];
    state->mission_timer         = 0.0f;
    state->total_exposure_time   = 0.0f;
    state->distance_traveled     = 0.0f;
    return true;
}

void CompleteMission(MissionState *state)
{
    if (!state->current_mission) return;
    state->current_mission->completed = true;
}

void FailMission(MissionState *state)
{
    state->current_mission = NULL;
}

const Mission *GetCurrentMission(const MissionState *state)
{
    return state->current_mission;
}

int CalculatePayout(const MissionState *state, float time, float condition,
                    float exposure)
{
    if (!state->current_mission) return 0;

    float base = (float)state->current_mission->base_payout;

    /* Faster delivery = up to +50% bonus */
    float time_bonus = fmaxf(0.0f, 1.0f - time / 300.0f) * 0.5f;

    /* Better condition = more money (condition is 0-1 here) */
    float condition_mult = condition;

    /* Storm exposure risk reward */
    float exposure_bonus = exposure * 0.01f;

    float total = base
                * (1.0f + time_bonus)
                * condition_mult
                * (1.0f + exposure_bonus)
                * state->current_mission->risk_multiplier;

    return (int)total;
}
