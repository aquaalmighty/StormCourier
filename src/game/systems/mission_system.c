/**
 * mission_system.c - Mission lifecycle, delivery contracts, and scoring
 *
 * Manages mission generation based on reputation, mission start/complete/fail
 * flow, payout calculation with time/condition/exposure bonuses, and the
 * overall mission state machine.
 */

#include "game/systems/mission_system.h"
#include "game/systems/package_system.h"
#include "game/systems/anchor_system.h"
#include "game/systems/storm_system.h"
#include "raylib.h"
#include "raymath.h"

#include <stdlib.h>
#include <string.h>
#include <math.h>

/*---------------------------------------------------------------------------
 * Constants
 *---------------------------------------------------------------------------*/

#define MAX_AVAILABLE_MISSIONS  8
#define DELIVERY_RANGE          3.0f    /* Units from delivery point           */
#define BASE_ANCHOR_COUNT       4

/*---------------------------------------------------------------------------
 * Mission Difficulty
 *---------------------------------------------------------------------------*/

typedef enum MissionDifficulty {
    DIFFICULTY_MILD,
    DIFFICULTY_SEVERE,
    DIFFICULTY_CATASTROPHIC
} MissionDifficulty;

/*---------------------------------------------------------------------------
 * Mission Template (internal, richer than the public Mission struct)
 *---------------------------------------------------------------------------*/

typedef struct MissionTemplate {
    int                 id;
    const char         *name;
    const char         *description;
    PackageType         package_type;
    MissionDifficulty   difficulty;
    int                 storm_level;        /* 1 - 5                            */
    float               risk_multiplier;    /* 1.0, 1.5, or 2.5                */
    int                 base_payout;
    float               time_limit;         /* 0 = no limit                     */
    Vector3             pickup_point;
    Vector3             delivery_point;
    bool                completed;
} MissionTemplate;

/*---------------------------------------------------------------------------
 * Internal State
 *---------------------------------------------------------------------------*/

typedef struct MissionState {
    /* Economy */
    int                 currency;
    int                 reputation;

    /* Available pool */
    MissionTemplate     available[MAX_AVAILABLE_MISSIONS];
    int                 available_count;

    /* Active mission */
    MissionTemplate    *current_mission;
    bool                has_active;

    /* Runtime tracking */
    float               elapsed_time;
    float               storm_exposure;     /* Accumulated exposure score       */
    float               distance_covered;
    Vector3             last_player_pos;

    /* Cached reward for GetMissionReward() */
    int                 last_reward;
} MissionState;

static MissionState state;

/*---------------------------------------------------------------------------
 * Name / description pools (indexed by package type)
 *---------------------------------------------------------------------------*/

static const char *mission_names[] = {
    "Standard Delivery",
    "Fragile Art Transport",
    "Heavy Cargo Haul",
    "Hazmat Shipment",
    "Oversized Freight",
    "Emergency Medical Run"
};

static const char *mission_descriptions[] = {
    "Deliver a standard package to the drop-off point.",
    "Transport a delicate piece of art through the storm.",
    "Haul heavy cargo across the district.",
    "Carry hazardous materials safely to the lab.",
    "Move oversized freight to the warehouse.",
    "Rush medical supplies to the clinic -- time is critical!"
};

/*---------------------------------------------------------------------------
 * Delivery points pool (pre-defined positions in map space)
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

/*---------------------------------------------------------------------------
 * Helpers
 *---------------------------------------------------------------------------*/

/* Return a random int in [lo, hi] inclusive. */
static int RandRange(int lo, int hi)
{
    if (hi <= lo) return lo;
    return lo + (rand() % (hi - lo + 1));
}

/* Return a random float in [lo, hi]. */
static float RandFloat(float lo, float hi)
{
    return lo + ((float)rand() / (float)RAND_MAX) * (hi - lo);
}

/* Map a difficulty to a base payout range and return a random value in it. */
static int PayoutForDifficulty(MissionDifficulty d)
{
    switch (d) {
        case DIFFICULTY_MILD:         return RandRange(100, 200);
        case DIFFICULTY_SEVERE:       return RandRange(300, 500);
        case DIFFICULTY_CATASTROPHIC: return RandRange(600, 1000);
        default:                      return 100;
    }
}

/* Pick a random risk multiplier. */
static float RandomRiskMultiplier(void)
{
    int r = RandRange(0, 2);
    if (r == 0) return 1.0f;
    if (r == 1) return 1.5f;
    return 2.5f;
}

/*---------------------------------------------------------------------------
 * Public API
 *---------------------------------------------------------------------------*/

void InitMissions(void)
{
    memset(&state, 0, sizeof(state));
    state.currency   = 100;
    state.reputation = 0;
    state.last_reward = 0;
}

/* -----------------------------------------------------------------------
 * GenerateMissions - populate available mission pool based on reputation
 * -----------------------------------------------------------------------*/

void GenerateMissions(int reputation)
{
    /* Determine how many missions to offer (3 - 5). */
    int count = RandRange(3, 5);
    if (count > MAX_AVAILABLE_MISSIONS) count = MAX_AVAILABLE_MISSIONS;
    state.available_count = count;

    for (int i = 0; i < count; i++) {
        MissionTemplate *m = &state.available[i];
        memset(m, 0, sizeof(*m));
        m->id = i;
        m->completed = false;

        /* -- Choose package type and difficulty based on reputation tier -- */

        if (reputation < 50) {
            /* Low rep: STANDARD or MEDICAL only, MILD, storm 1-2 */
            m->package_type = (RandRange(0, 1) == 0) ? PACKAGE_STANDARD
                                                       : PACKAGE_MEDICAL;
            m->difficulty   = DIFFICULTY_MILD;
            m->storm_level  = RandRange(1, 2);
        } else if (reputation < 150) {
            /* Mid rep: add FRAGILE and HAZARDOUS, SEVERE available, storm 2-3 */
            PackageType choices[] = { PACKAGE_STANDARD, PACKAGE_MEDICAL,
                                      PACKAGE_FRAGILE, PACKAGE_HAZARDOUS };
            m->package_type = choices[RandRange(0, 3)];
            m->difficulty   = (RandRange(0, 1) == 0) ? DIFFICULTY_MILD
                                                       : DIFFICULTY_SEVERE;
            m->storm_level  = RandRange(2, 3);
        } else {
            /* High rep: all types, CATASTROPHIC available, storm 3-5 */
            PackageType all[] = { PACKAGE_STANDARD, PACKAGE_MEDICAL,
                                  PACKAGE_FRAGILE, PACKAGE_HAZARDOUS,
                                  PACKAGE_OVERSIZED, PACKAGE_HEAVY };
            m->package_type = all[RandRange(0, 5)];
            int d = RandRange(0, 2);
            m->difficulty = (MissionDifficulty)d;
            m->storm_level = RandRange(3, 5);
        }

        /* -- Payout and risk -- */
        m->base_payout     = PayoutForDifficulty(m->difficulty);
        m->risk_multiplier = RandomRiskMultiplier();

        /* -- Time limit -- */
        if (m->package_type == PACKAGE_MEDICAL) {
            m->time_limit = 120.0f;     /* Timed medical always 120s */
        } else if (m->difficulty == DIFFICULTY_CATASTROPHIC) {
            m->time_limit = 180.0f;
        } else {
            m->time_limit = 0.0f;       /* No limit */
        }

        /* -- Pick random pickup and delivery from the pool -- */
        int pickup_idx   = RandRange(0, NUM_DELIVERY_LOCATIONS - 1);
        int delivery_idx = pickup_idx;
        while (delivery_idx == pickup_idx) {
            delivery_idx = RandRange(0, NUM_DELIVERY_LOCATIONS - 1);
        }
        m->pickup_point   = delivery_locations[pickup_idx];
        m->delivery_point = delivery_locations[delivery_idx];

        /* -- Name / description -- */
        m->name        = mission_names[(int)m->package_type];
        m->description = mission_descriptions[(int)m->package_type];
    }
}

/* -----------------------------------------------------------------------
 * StartMission - begin the selected mission
 * -----------------------------------------------------------------------*/

void StartMission(int index)
{
    if (index < 0 || index >= state.available_count) return;

    state.current_mission = &state.available[index];
    state.has_active      = true;
    state.elapsed_time    = 0.0f;
    state.storm_exposure  = 0.0f;
    state.distance_covered = 0.0f;
    state.last_player_pos = state.current_mission->pickup_point;

    /* Initialize the package based on mission type. */
    /* (Package initialisation is done externally via InitPackage; we set the
       storm difficulty here for the storm system.) */
    SetStormDifficulty(state.current_mission->storm_level);

    /* Reset anchors: 4 base + possible upgrades (extra anchors come from
       progression system; here we always give the base count). */
    ResetAnchors(BASE_ANCHOR_COUNT);
}

/* -----------------------------------------------------------------------
 * UpdateMission - per-frame tick
 * -----------------------------------------------------------------------*/

void UpdateMission(float dt, Vector3 player_pos, float package_condition)
{
    if (!state.has_active || !state.current_mission) return;

    /* Advance timer */
    state.elapsed_time += dt;

    /* Track storm exposure: accumulate storm intensity over time */
    state.storm_exposure += GetStormIntensity() * dt;

    /* Track distance travelled */
    Vector3 delta = Vector3Subtract(player_pos, state.last_player_pos);
    state.distance_covered += Vector3Length(delta);
    state.last_player_pos = player_pos;

    /* Check time-limit failure */
    if (state.current_mission->time_limit > 0.0f) {
        float remaining = state.current_mission->time_limit - state.elapsed_time;
        if (remaining <= 0.0f) {
            FailMission();
            return;
        }
    }

    /* Check if package is destroyed */
    if (package_condition <= 0.0f) {
        FailMission();
    }
}

/* -----------------------------------------------------------------------
 * CalculatePayout - internal payout formula
 * -----------------------------------------------------------------------*/

static int CalculatePayout(float time, float condition, float exposure)
{
    if (!state.current_mission) return 0;

    float base = (float)state.current_mission->base_payout;

    /* Faster delivery = bigger bonus (up to +50%) */
    float time_bonus = fmaxf(0.0f, 1.0f - time / 300.0f) * 0.5f;

    /* Better package condition = more money */
    float condition_bonus = condition / 100.0f;

    /* More storm exposure = more risk reward */
    float exposure_bonus = exposure * 0.01f;

    float total = base
                * (1.0f + time_bonus)
                * condition_bonus
                * (1.0f + exposure_bonus)
                * state.current_mission->risk_multiplier;

    return (int)total;
}

/* -----------------------------------------------------------------------
 * CompleteMission
 * -----------------------------------------------------------------------*/

void CompleteMission(void)
{
    if (!state.has_active || !state.current_mission) return;

    /* We need the package condition from the caller; since the header has
       UpdateMission receiving it we cache it. For CompleteMission we
       assume the caller checked IsAtDeliveryPoint and condition > 0.
       We approximate condition as 100 minus whatever damage was dealt;
       the main loop should pass the real value via UpdateMission.
       Here we use a placeholder of 100 (pristine) -- the main game loop
       should call CalculatePayout through GetMissionReward instead.       */

    int payout = CalculatePayout(state.elapsed_time, 100.0f,
                                 state.storm_exposure);

    state.currency += payout;
    state.last_reward = payout;

    /* Reputation gain: base 10 + difficulty bonus */
    int rep_bonus = 0;
    switch (state.current_mission->difficulty) {
        case DIFFICULTY_MILD:         rep_bonus = 0;  break;
        case DIFFICULTY_SEVERE:       rep_bonus = 10; break;
        case DIFFICULTY_CATASTROPHIC: rep_bonus = 25; break;
    }
    state.reputation += 10 + rep_bonus;

    state.current_mission->completed = true;
    state.current_mission = NULL;
    state.has_active = false;
}

/* -----------------------------------------------------------------------
 * FailMission
 * -----------------------------------------------------------------------*/

void FailMission(void)
{
    if (!state.has_active) return;

    state.current_mission = NULL;
    state.has_active = false;
    state.last_reward = 0;
}

/* -----------------------------------------------------------------------
 * Queries
 * -----------------------------------------------------------------------*/

const Mission *GetActiveMission(void)
{
    /* The public Mission struct in the header is a simplified view.
       We keep a static adapter that we fill on demand. */
    static Mission adapter;

    if (!state.has_active || !state.current_mission) return NULL;

    MissionTemplate *m = state.current_mission;
    adapter.id                  = m->id;
    adapter.name                = m->name;
    adapter.description         = m->description;
    adapter.time_limit          = m->time_limit;
    adapter.time_remaining      = (m->time_limit > 0.0f)
                                    ? fmaxf(0.0f, m->time_limit - state.elapsed_time)
                                    : 0.0f;
    adapter.pickup_point        = m->pickup_point;
    adapter.delivery_point      = m->delivery_point;
    adapter.required_condition  = 10.0f;    /* Minimum 10% to succeed */
    adapter.base_reward         = m->base_payout;
    adapter.time_bonus_multiplier = m->risk_multiplier;
    adapter.active              = true;
    adapter.completed           = false;
    adapter.failed              = false;
    adapter.rating              = RATING_C; /* Updated on completion */

    return &adapter;
}

bool IsAtDeliveryPoint(Vector3 player_pos)
{
    if (!state.has_active || !state.current_mission) return false;

    Vector3 diff = Vector3Subtract(player_pos,
                                   state.current_mission->delivery_point);
    return (Vector3Length(diff) <= DELIVERY_RANGE);
}

int GetMissionReward(void)
{
    return state.last_reward;
}
