/**
 * stamina_system.h - Stamina and stability management for Storm Courier
 *
 * Tracks the player's stamina (sprint / climb resource) and stability
 * (balance against wind and impacts).  Exhaustion and stumbling states
 * gate player actions until thresholds are met.
 */
#pragma once

#include <stdbool.h>

/*---------------------------------------------------------------------------
 * Stamina State
 *---------------------------------------------------------------------------*/

typedef struct StaminaState {
    /* Stamina */
    float       stamina;                    /* Current stamina     (0 - 100)    */
    float       max_stamina;                /* Upper bound for stamina          */
    float       stamina_regen_rate;         /* Points regenerated per second    */

    /* Stability */
    float       stability;                  /* Current stability   (0 - 100)    */
    float       max_stability;              /* Upper bound for stability        */
    float       stability_regen_rate;       /* Points regenerated per second    */

    /* Status flags */
    bool        is_exhausted;               /* Stamina hit 0; must reach 20     */
    bool        is_stumbling;               /* Stability below 15               */
} StaminaState;

/*---------------------------------------------------------------------------
 * Functions
 *---------------------------------------------------------------------------*/

/**
 * Initialise the stamina system with full bars.
 */
void InitStamina(void);

/**
 * Advance stamina and stability for one frame.
 *
 * Drain rates are determined by the combination of active flags and
 * environmental conditions supplied each frame.
 *
 * @param dt            Frame delta time in seconds.
 * @param sprinting     True if the player is sprinting.
 * @param fighting_wind True if the player is moving against the wind.
 * @param climbing      True if the player is climbing.
 * @param wind_strength Current effective wind strength (0 - 100).
 * @param carry_weight  Weight of carried package in kilograms.
 */
void UpdateStamina(float dt, bool sprinting, bool fighting_wind,
                   bool climbing, float wind_strength, float carry_weight);

/**
 * Instantly drain a flat amount of stamina (clamped to zero).
 *
 * @param amount  Stamina points to remove.
 */
void DrainStamina(float amount);

/**
 * Instantly drain a flat amount of stability (clamped to zero).
 *
 * @param amount  Stability points to remove.
 */
void DrainStability(float amount);

/**
 * Return the current stamina value (0 - max_stamina).
 */
float GetStamina(void);

/**
 * Return the current stability value (0 - max_stability).
 */
float GetStability(void);

/**
 * Check whether the player is in the exhausted state.
 *
 * The player becomes exhausted when stamina reaches 0 and cannot
 * sprint again until stamina regenerates to at least 20.
 */
bool IsExhausted(void);

/**
 * Check whether the player is stumbling.
 *
 * Stumbling occurs when stability drops below 15, impairing movement
 * until stability recovers.
 */
bool IsStumbling(void);
