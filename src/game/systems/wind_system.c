/**
 * wind_system.c - Core wind simulation for Storm Courier
 *
 * Manages global wind direction and strength, periodic gusting, simple
 * Perlin-like turbulence, and localised wind zones that modify the
 * global flow.
 */

#include "game/systems/wind_system.h"
#include "raymath.h"
#include <math.h>
#include <string.h>

/*---------------------------------------------------------------------------
 * Internal State
 *---------------------------------------------------------------------------*/

static WindState  wind_state;
static WindZone   wind_zones[WIND_MAX_ZONES];
static bool       zone_active[WIND_MAX_ZONES];
static float      accumulated_time;

/* Gust-cycle bookkeeping */
static bool       gust_in_progress;
static float      gust_elapsed;
static float      target_strength;

/*---------------------------------------------------------------------------
 * InitWind
 *---------------------------------------------------------------------------*/

void InitWind(void)
{
    memset(&wind_state, 0, sizeof(wind_state));
    memset(wind_zones, 0, sizeof(wind_zones));
    memset(zone_active, 0, sizeof(zone_active));

    /* Default wind direction: (1, 0, 0.5) normalised */
    wind_state.direction = Vector3Normalize((Vector3){ 1.0f, 0.0f, 0.5f });
    wind_state.base_strength     = 0.0f;
    wind_state.current_strength  = 0.0f;

    /* Gust defaults - disabled for player comfort */
    wind_state.gust_timer              = 99999.0f;
    wind_state.gust_duration           = 0.0f;
    wind_state.gust_cooldown           = 99999.0f;
    wind_state.gust_strength_multiplier = 1.0f;

    /* Turbulence - reduced */
    wind_state.turbulence_intensity = 0.0f;

    accumulated_time  = 0.0f;
    gust_in_progress  = false;
    gust_elapsed      = 0.0f;
    target_strength   = wind_state.base_strength;
}

/*---------------------------------------------------------------------------
 * UpdateWind
 *---------------------------------------------------------------------------*/

void UpdateWind(float dt)
{
    accumulated_time += dt;

    /*-----------------------------------------------------------------------
     * Gust cycle
     *-----------------------------------------------------------------------*/
    if (gust_in_progress) {
        /* Currently gusting -- count down the gust duration */
        gust_elapsed += dt;
        if (gust_elapsed >= wind_state.gust_duration) {
            /* Gust finished -- enter cooldown */
            gust_in_progress = false;
            gust_elapsed     = 0.0f;
            wind_state.gust_timer = wind_state.gust_cooldown;
            target_strength       = wind_state.base_strength;
        } else {
            /* Gust active -- ramp toward peak strength */
            target_strength = wind_state.base_strength
                            * wind_state.gust_strength_multiplier;
        }
    } else {
        /* Waiting for the next gust */
        wind_state.gust_timer -= dt;
        if (wind_state.gust_timer <= 0.0f) {
            gust_in_progress = true;
            gust_elapsed     = 0.0f;
            target_strength  = wind_state.base_strength
                             * wind_state.gust_strength_multiplier;
        }
    }

    /*-----------------------------------------------------------------------
     * Smooth interpolation of current strength toward target
     *-----------------------------------------------------------------------*/
    {
        float lerp_speed = 3.0f; /* How quickly strength ramps */
        float t = 1.0f - expf(-lerp_speed * dt);
        wind_state.current_strength = wind_state.current_strength
                                    + (target_strength - wind_state.current_strength) * t;
    }

    /*-----------------------------------------------------------------------
     * Perlin-like directional noise (simple sin/cos approximation)
     *-----------------------------------------------------------------------*/
    {
        float noise_scale = wind_state.turbulence_intensity;
        float nx = sinf(accumulated_time * 0.7f) * cosf(accumulated_time * 1.3f);
        float ny = cosf(accumulated_time * 0.5f) * sinf(accumulated_time * 0.9f);
        float nz = sinf(accumulated_time * 1.1f) * cosf(accumulated_time * 0.6f);

        Vector3 base_dir = wind_state.direction;
        Vector3 noisy_dir = {
            base_dir.x + nx * noise_scale,
            base_dir.y + ny * noise_scale * 0.3f,  /* Less vertical noise */
            base_dir.z + nz * noise_scale
        };

        wind_state.direction = Vector3Normalize(noisy_dir);
    }
}

/*---------------------------------------------------------------------------
 * GetWindAtPosition
 *---------------------------------------------------------------------------*/

Vector3 GetWindAtPosition(Vector3 pos)
{
    /* Start with the global wind */
    Vector3 result = Vector3Scale(wind_state.direction,
                                  wind_state.current_strength);

    /* Modify by active wind zones */
    for (int i = 0; i < WIND_MAX_ZONES; i++) {
        if (!zone_active[i]) continue;

        WindZone *zone = &wind_zones[i];
        Vector3 diff   = Vector3Subtract(pos, zone->position);
        float   dist   = Vector3Length(diff);

        if (dist >= zone->radius) continue;

        /* Linear falloff from centre to edge */
        float influence = 1.0f - (dist / zone->radius);

        if (zone->turbulence_override) {
            /* Turbulence zone: add random-ish variation based on position */
            float turb = zone->turbulence_value * influence;
            float px = sinf(pos.x * 0.5f + accumulated_time * 2.0f);
            float py = cosf(pos.y * 0.3f + accumulated_time * 1.5f);
            float pz = sinf(pos.z * 0.4f + accumulated_time * 1.8f);
            Vector3 turb_vec = { px * turb, py * turb * 0.5f, pz * turb };
            result = Vector3Add(result, Vector3Scale(turb_vec,
                                                     wind_state.current_strength));
        } else {
            /* Strength-modifier zone: scale the wind within the zone */
            float mod = 1.0f + (zone->strength_modifier - 1.0f) * influence;
            result = Vector3Scale(result, mod);
        }
    }

    return result;
}

/*---------------------------------------------------------------------------
 * GetWindStrength
 *---------------------------------------------------------------------------*/

float GetWindStrength(void)
{
    return wind_state.current_strength;
}

/*---------------------------------------------------------------------------
 * AddWindZone
 *---------------------------------------------------------------------------*/

int AddWindZone(WindZone zone)
{
    for (int i = 0; i < WIND_MAX_ZONES; i++) {
        if (!zone_active[i]) {
            wind_zones[i]  = zone;
            zone_active[i] = true;
            return i;
        }
    }
    return -1;  /* No free slot */
}

/*---------------------------------------------------------------------------
 * RemoveWindZone
 *---------------------------------------------------------------------------*/

void RemoveWindZone(int index)
{
    if (index >= 0 && index < WIND_MAX_ZONES) {
        zone_active[index] = false;
        memset(&wind_zones[index], 0, sizeof(WindZone));
    }
}

/*---------------------------------------------------------------------------
 * SetWindBaseStrength
 *---------------------------------------------------------------------------*/

void SetWindBaseStrength(float strength)
{
    if (strength < 0.0f)   strength = 0.0f;
    if (strength > 100.0f) strength = 100.0f;

    wind_state.base_strength = strength;

    /* Also nudge the target so the change is felt immediately */
    if (!gust_in_progress) {
        target_strength = strength;
    }
}

/*---------------------------------------------------------------------------
 * SetWindDirection
 *---------------------------------------------------------------------------*/

void SetWindDirection(Vector3 dir)
{
    float len = Vector3Length(dir);
    if (len > 0.0001f) {
        wind_state.direction = Vector3Normalize(dir);
    }
}

/*---------------------------------------------------------------------------
 * SetGustParams
 *---------------------------------------------------------------------------*/

void SetGustParams(float multiplier, float duration, float cooldown)
{
    wind_state.gust_strength_multiplier = (multiplier > 1.0f) ? multiplier : 1.0f;
    wind_state.gust_duration            = (duration  > 0.0f) ? duration  : 0.1f;
    wind_state.gust_cooldown            = (cooldown  > 0.0f) ? cooldown  : 0.1f;
}
