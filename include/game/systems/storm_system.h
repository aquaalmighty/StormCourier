/**
 * storm_system.h - Storm escalation and weather phase management
 *
 * Drives a five-phase storm cycle (calm through catastrophic) that
 * governs lightning, debris, rain intensity, and fog density.  The
 * difficulty setting controls how quickly the storm escalates.
 */
#pragma once

#include "raylib.h"
#include <stdbool.h>

/*---------------------------------------------------------------------------
 * Storm Phase
 *---------------------------------------------------------------------------*/

typedef enum StormPhase {
    STORM_CALM,
    STORM_LIGHT,
    STORM_HEAVY,
    STORM_SEVERE,
    STORM_CATASTROPHIC
} StormPhase;

/*---------------------------------------------------------------------------
 * Storm State
 *---------------------------------------------------------------------------*/

typedef struct StormState {
    /* Phase progression */
    StormPhase  current_phase;              /* Active storm phase                */
    float       phase_timer;                /* Time spent in current phase       */
    float       phase_duration;             /* Total duration of current phase   */
    float       intensity;                  /* Normalised storm strength (0 - 1) */

    /* Lightning */
    float       lightning_timer;            /* Countdown to next strike          */
    bool        lightning_active;           /* True while a flash is playing     */
    float       next_lightning_time;      /* Scheduled time of next strike     */

    /* Environmental effects */
    float       debris_spawn_rate;          /* Debris pieces per second          */
    float       rain_intensity;             /* Rain particle density (0 - 1)      */
    float       fog_density;               /* Volumetric fog opacity (0 - 1)    */
    
    /* Closing storm zone (for timed missions) */
    bool        closing_storm_active;       /* Is the closing storm active       */
    Vector3     closing_storm_center;      /* Center of the closing storm       */
    float       closing_storm_radius;       /* Current radius of safe zone       */
    float       closing_storm_max_radius;   /* Starting radius                  */
    float       closing_storm_min_radius;   /* Minimum radius (delivery point)   */
    float       closing_storm_duration;     /* Total time for storm to close     */
    float       closing_storm_timer;       /* Time elapsed                     */
} StormState;

/*---------------------------------------------------------------------------
 * Functions
 *---------------------------------------------------------------------------*/

/**
 * Initialise the storm system in the CALM phase.
 */
void InitStorm(void);

/**
 * Advance the storm simulation by one time step.
 *
 * @param dt  Frame delta time in seconds.
 */
void UpdateStorm(float dt);

/**
 * Return the current storm phase.
 */
StormPhase GetStormPhase(void);

/**
 * Return the current normalised storm intensity (0 - 1).
 */
float GetStormIntensity(void);

/**
 * Force an immediate lightning strike.
 */
void TriggerLightning(void);

/**
 * Set the overall difficulty which controls escalation speed.
 *
 * @param level  Difficulty from 1 (easy) to 5 (extreme).
 */
void SetStormDifficulty(int level);

/**
 * Activate the closing storm zone for timed missions.
 *
 * @param center    Center position (delivery point)
 * @param max_radius  Starting radius
 * @param min_radius  Minimum radius (delivery point area)
 * @param duration   Time in seconds for storm to close
 */
void ActivateClosingStorm(Vector3 center, float max_radius, float min_radius, float duration);

/**
 * Deactivate the closing storm.
 */
void DeactivateClosingStorm(void);

/**
 * Get the current closing storm radius.
 */
float GetClosingStormRadius(void);

/**
 * Check if a position is outside the closing storm zone.
 *
 * @param position  World position to check
 * @return         True if outside the safe zone
 */
bool IsOutsideClosingStorm(Vector3 position);

/**
 * Check if closing storm is currently active.
 */
bool IsClosingStormActive(void);
