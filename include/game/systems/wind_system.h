/**
 * wind_system.h - Core wind simulation for Storm Courier
 *
 * Manages global wind state, gusting behaviour, turbulence, and
 * localised wind zones that modify the global flow.  Up to 32 wind
 * zones may be active simultaneously.
 */
#pragma once

#include "raylib.h"
#include <stdbool.h>

/*---------------------------------------------------------------------------
 * Constants
 *---------------------------------------------------------------------------*/

#define WIND_MAX_ZONES 32

/*---------------------------------------------------------------------------
 * Wind State
 *---------------------------------------------------------------------------*/

typedef struct WindState {
    /* Base parameters */
    Vector3     direction;                  /* Normalised world-space wind dir   */
    float       base_strength;              /* Constant strength  (0 - 100)      */
    float       current_strength;           /* Effective strength this frame      */

    /* Gust cycle */
    float       gust_timer;                 /* Time until next gust begins       */
    float       gust_duration;              /* How long the current gust lasts   */
    float       gust_cooldown;              /* Minimum gap between gusts         */
    float       gust_strength_multiplier;   /* Peak multiplier during a gust     */

    /* Turbulence */
    float       turbulence_intensity;       /* Global turbulence amount (0 - 1)  */
} WindState;

/*---------------------------------------------------------------------------
 * Wind Zone
 *---------------------------------------------------------------------------*/

typedef struct WindZone {
    Vector3     position;                   /* Centre of the zone in world space */
    float       radius;                     /* Spherical influence radius        */
    float       strength_modifier;          /* Multiplier applied within zone    */
    bool        turbulence_override;        /* True to replace global turbulence */
    float       turbulence_value;           /* Override value when flag is set   */
} WindZone;

/*---------------------------------------------------------------------------
 * Functions
 *---------------------------------------------------------------------------*/

/**
 * Initialise the wind system to sensible defaults.
 */
void InitWind(void);

/**
 * Advance the wind simulation by one time step.
 *
 * @param dt  Frame delta time in seconds.
 */
void UpdateWind(float dt);

/**
 * Sample the effective wind vector at a world-space position, taking
 * all active wind zones into account.
 *
 * @param pos  World-space query point.
 * @return     Combined wind velocity vector at that point.
 */
Vector3 GetWindAtPosition(Vector3 pos);

/**
 * Return the current global wind strength (after gust modulation).
 */
float GetWindStrength(void);

/**
 * Register a new wind zone.
 *
 * @param zone  Descriptor for the zone to add.
 * @return      Index of the new zone, or -1 if the limit is reached.
 */
int AddWindZone(WindZone zone);

/**
 * Remove a previously added wind zone by index.
 *
 * @param index  Index returned by AddWindZone.
 */
void RemoveWindZone(int index);

/**
 * Override the base wind strength.
 *
 * @param strength  New base strength (0 - 100).
 */
void SetWindBaseStrength(float strength);

/**
 * Override the global wind direction.
 *
 * @param dir  New direction (will be normalised internally).
 */
void SetWindDirection(Vector3 dir);

/**
 * Configure gust parameters.
 *
 * @param multiplier  Strength multiplier during a gust (e.g. 1.5).
 * @param duration    How long each gust lasts in seconds.
 * @param cooldown    Minimum gap between gusts in seconds.
 */
void SetGustParams(float multiplier, float duration, float cooldown);
