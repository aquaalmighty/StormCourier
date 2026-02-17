/**
 * storm_system.c - Storm escalation and weather phase management
 *
 * Drives a five-phase storm cycle (CALM -> LIGHT -> HEAVY -> SEVERE ->
 * CATASTROPHIC).  Each phase increases wind, rain, debris, and lightning
 * frequency.  The difficulty setting controls how fast the storm
 * escalates and how intense the peak phase becomes.
 */

#include "game/systems/storm_system.h"
#include "game/systems/wind_system.h"
#include "game/systems/hazard_system.h"
#include "raymath.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>

/*---------------------------------------------------------------------------
 * Internal State
 *---------------------------------------------------------------------------*/

static StormState storm;

/* Difficulty-dependent tuning ------------------------------------------------
 * These are set by SetStormDifficulty() and control how quickly the storm
 * progresses and how strong the peak intensity becomes.
 */
static float phase_durations[5];       /* Duration of each phase in seconds  */
static float max_wind_strength;        /* Cap on wind at CATASTROPHIC        */

/* Lightning flash duration */
#define LIGHTNING_FLASH_DURATION 0.3f

/*---------------------------------------------------------------------------
 * Helper: random float in [lo, hi]
 *---------------------------------------------------------------------------*/

static float RandRange(float lo, float hi)
{
    float t = (float)rand() / (float)RAND_MAX;
    return lo + t * (hi - lo);
}

/*---------------------------------------------------------------------------
 * Helper: schedule next lightning strike for the current phase
 *---------------------------------------------------------------------------*/

static void ScheduleNextLightning(void)
{
    switch (storm.current_phase) {
        case STORM_HEAVY:
            storm.next_lightning_time = RandRange(10.0f, 20.0f);
            break;
        case STORM_SEVERE:
            storm.next_lightning_time = RandRange(10.0f, 20.0f);
            break;
        case STORM_CATASTROPHIC:
            storm.next_lightning_time = RandRange(5.0f, 10.0f);
            break;
        default:
            storm.next_lightning_time = 999.0f;  /* Effectively disabled */
            break;
    }
    storm.lightning_timer = storm.next_lightning_time;
}

/*---------------------------------------------------------------------------
 * Helper: configure systems for the current phase
 *---------------------------------------------------------------------------*/

static void ApplyPhaseSettings(void)
{
    storm.phase_timer    = 0.0f;
    storm.phase_duration = phase_durations[storm.current_phase];

    switch (storm.current_phase) {
        case STORM_CALM:
            storm.intensity        = 0.0f;
            storm.rain_intensity   = 0.0f;
            storm.fog_density      = 0.0f;
            storm.debris_spawn_rate = 0.0f;
            SetWindBaseStrength(0.0f);
            break;

        case STORM_LIGHT:
            storm.intensity        = 0.25f;
            storm.rain_intensity   = 0.3f;
            storm.fog_density      = 0.15f;
            storm.debris_spawn_rate = 0.0f;
            SetWindBaseStrength(0.0f);
            break;

        case STORM_HEAVY:
            storm.intensity        = 0.5f;
            storm.rain_intensity   = 0.6f;
            storm.fog_density      = 0.35f;
            storm.debris_spawn_rate = 0.3f;  /* ~1 every 3 seconds */
            SetWindBaseStrength(0.0f);
            SetGustParams(1.0f, 0.0f, 99999.0f);
            break;

        case STORM_SEVERE:
            storm.intensity        = 0.75f;
            storm.rain_intensity   = 0.85f;
            storm.fog_density      = 0.6f;
            storm.debris_spawn_rate = 0.8f;  /* ~1 every 1.25 seconds */
            SetWindBaseStrength(0.0f);
            SetGustParams(1.0f, 0.0f, 99999.0f);
            break;

        case STORM_CATASTROPHIC:
            storm.intensity        = 1.0f;
            storm.rain_intensity   = 1.0f;
            storm.fog_density      = 0.9f;
            storm.debris_spawn_rate = 1.5f;  /* ~1.5 per second */
            SetWindBaseStrength(0.0f);
            SetGustParams(1.0f, 0.0f, 99999.0f);
            break;
    }

    ScheduleNextLightning();
}

/*---------------------------------------------------------------------------
 * InitStorm
 *---------------------------------------------------------------------------*/

void InitStorm(void)
{
    memset(&storm, 0, sizeof(storm));

    /* Default difficulty (level 3 = medium) */
    SetStormDifficulty(3);

    storm.current_phase     = STORM_CALM;
    storm.lightning_active  = false;

    ApplyPhaseSettings();
}

/*---------------------------------------------------------------------------
 * UpdateStorm
 *---------------------------------------------------------------------------*/

void UpdateStorm(float dt)
{
    /*-----------------------------------------------------------------------
     * Phase progression
     *-----------------------------------------------------------------------*/
    storm.phase_timer += dt;

    if (storm.phase_timer >= storm.phase_duration) {
        /* Advance to the next phase (cap at CATASTROPHIC) */
        if (storm.current_phase < STORM_CATASTROPHIC) {
            storm.current_phase = (StormPhase)(storm.current_phase + 1);
            ApplyPhaseSettings();
        }
    }

    /* Smoothly interpolate intensity within a phase based on elapsed time */
    {
        float phase_t = storm.phase_timer / storm.phase_duration;
        if (phase_t > 1.0f) phase_t = 1.0f;

        float lo = 0.0f, hi = 0.0f;
        switch (storm.current_phase) {
            case STORM_CALM:         lo = 0.00f; hi = 0.10f; break;
            case STORM_LIGHT:        lo = 0.10f; hi = 0.35f; break;
            case STORM_HEAVY:        lo = 0.35f; hi = 0.60f; break;
            case STORM_SEVERE:       lo = 0.60f; hi = 0.85f; break;
            case STORM_CATASTROPHIC: lo = 0.85f; hi = 1.00f; break;
        }
        storm.intensity = lo + (hi - lo) * phase_t;
    }

    /*-----------------------------------------------------------------------
     * Lightning
     *-----------------------------------------------------------------------*/
    if (storm.current_phase >= STORM_HEAVY) {
        storm.lightning_timer -= dt;
        if (storm.lightning_timer <= 0.0f) {
            TriggerLightning();
        }
    }

    /* Decay the lightning flash */
    if (storm.lightning_active) {
        storm.lightning_timer -= dt; /* Re-use as flash decay timer */
        /* The flash is managed by TriggerLightning setting it active, and
         * we just keep it on for LIGHTNING_FLASH_DURATION.  Use a small
         * separate check here: */
    }

    /* Wind nudge disabled for player comfort */

    /*-----------------------------------------------------------------------
     * Update debris spawn rate (used externally by hazard system)
     * Rate already set in ApplyPhaseSettings, but gently modulate it.
     *-----------------------------------------------------------------------*/
    storm.debris_spawn_rate += sinf(storm.phase_timer * 0.5f) * 0.01f * dt;
    if (storm.debris_spawn_rate < 0.0f) storm.debris_spawn_rate = 0.0f;
    
    /*-----------------------------------------------------------------------
     * Update closing storm radius
     *-----------------------------------------------------------------------*/
    if (storm.closing_storm_active) {
        storm.closing_storm_timer += dt;
        
        /* Calculate progress (0 to 1) */
        float progress = storm.closing_storm_timer / storm.closing_storm_duration;
        if (progress > 1.0f) progress = 1.0f;
        
        /* Shrink radius from max to min */
        storm.closing_storm_radius = storm.closing_storm_max_radius - 
            (storm.closing_storm_max_radius - storm.closing_storm_min_radius) * progress;
    }
}

/*---------------------------------------------------------------------------
 * GetStormPhase
 *---------------------------------------------------------------------------*/

StormPhase GetStormPhase(void)
{
    return storm.current_phase;
}

/*---------------------------------------------------------------------------
 * GetStormIntensity
 *---------------------------------------------------------------------------*/

float GetStormIntensity(void)
{
    return storm.intensity;
}

/*---------------------------------------------------------------------------
 * TriggerLightning
 *---------------------------------------------------------------------------*/

void TriggerLightning(void)
{
    storm.lightning_active = true;

    /* The visual flash will be driven through the weather system.
     * Here we handle the gameplay consequences:
     *   - Possibly spawn debris near the play area.
     */

    if (storm.current_phase >= STORM_HEAVY) {
        /* 40 % chance of spawning debris with each strike */
        if (RandRange(0.0f, 1.0f) < 0.4f) {
            /* Spawn a piece of sheet metal or signage at a high position */
            Vector3 spawn_pos = {
                RandRange(-80.0f, 80.0f),
                RandRange(20.0f, 40.0f),
                RandRange(-80.0f, 80.0f)
            };
            HazardType debris = (RandRange(0.0f, 1.0f) < 0.5f)
                              ? HAZARD_SHEET_METAL
                              : HAZARD_SIGNAGE;
            SpawnHazard(debris, spawn_pos);
        }
    }

    /* Schedule the next strike */
    ScheduleNextLightning();

    /* The flash itself lasts LIGHTNING_FLASH_DURATION seconds.
     * A simple approach: set a timer that the caller (or weather
     * system) reads.  We just mark it active; the weather system
     * will call TriggerLightningFlash on its WeatherState.       */
}

/*---------------------------------------------------------------------------
 * SetStormDifficulty
 *---------------------------------------------------------------------------*/

void SetStormDifficulty(int level)
{
    /* Clamp 1..5 */
    if (level < 1) level = 1;
    if (level > 5) level = 5;

    /* Base phase duration in seconds -- lower difficulty = longer calm */
    float base_duration = 30.0f;

    /* Difficulty scaling factor: level 1 = 1.8x longer phases,
     * level 5 = 0.5x (much faster escalation). */
    float scale = 2.0f - (float)(level - 1) * 0.375f;
    /* level 1 -> 2.0, level 3 -> 1.25, level 5 -> 0.5 */

    phase_durations[STORM_CALM]         = base_duration * scale;
    phase_durations[STORM_LIGHT]        = base_duration * scale;
    phase_durations[STORM_HEAVY]        = base_duration * scale * 0.8f;
    phase_durations[STORM_SEVERE]       = base_duration * scale * 0.6f;
    phase_durations[STORM_CATASTROPHIC] = 9999.0f;  /* Stays forever */

    /* Max wind strength: level 1 = 60, level 5 = 100 */
    max_wind_strength = 60.0f + (float)(level - 1) * 10.0f;
}

/*---------------------------------------------------------------------------
 * Closing Storm Functions
 *---------------------------------------------------------------------------*/

void ActivateClosingStorm(Vector3 center, float max_radius, float min_radius, float duration)
{
    storm.closing_storm_active = true;
    storm.closing_storm_center = center;
    storm.closing_storm_max_radius = max_radius;
    storm.closing_storm_min_radius = min_radius;
    storm.closing_storm_radius = max_radius;
    storm.closing_storm_duration = duration;
    storm.closing_storm_timer = 0.0f;
}

void DeactivateClosingStorm(void)
{
    storm.closing_storm_active = false;
}

float GetClosingStormRadius(void)
{
    return storm.closing_storm_radius;
}

bool IsOutsideClosingStorm(Vector3 position)
{
    if (!storm.closing_storm_active) return false;
    
    float dist = Vector3Distance(position, storm.closing_storm_center);
    return dist > storm.closing_storm_radius;
}

bool IsClosingStormActive(void)
{
    return storm.closing_storm_active;
}
