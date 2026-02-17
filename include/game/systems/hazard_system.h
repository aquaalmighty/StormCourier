/**
 * hazard_system.h - Environmental hazard spawning and collision
 *
 * Manages wind-blown debris and other environmental dangers that
 * threaten the courier.  Up to 64 hazards may exist at once.
 */
#pragma once

#include "raylib.h"
#include <stdbool.h>

/*---------------------------------------------------------------------------
 * Constants
 *---------------------------------------------------------------------------*/

#define HAZARD_MAX_ACTIVE 64

/*---------------------------------------------------------------------------
 * Hazard Type
 *---------------------------------------------------------------------------*/

typedef enum HazardType {
    HAZARD_SHEET_METAL,
    HAZARD_BARREL,
    HAZARD_SIGNAGE,
    HAZARD_FLOOD,
    HAZARD_SCAFFOLD,
    HAZARD_ELECTRICAL,
    HAZARD_ICE
} HazardType;

/*---------------------------------------------------------------------------
 * Hazard
 *---------------------------------------------------------------------------*/

typedef struct Hazard {
    HazardType  type;
    Vector3     position;                   /* World-space position             */
    Vector3     velocity;                   /* Current movement vector          */
    Vector3     rotation;                   /* Euler rotation (degrees)         */
    bool        active;                     /* True while in play               */
    float       damage;                     /* Damage dealt on collision        */
    BoundingBox bounding_box;               /* Axis-aligned collision volume    */
} Hazard;

/*---------------------------------------------------------------------------
 * Hazard State
 *---------------------------------------------------------------------------*/

typedef struct HazardState {
    Hazard      hazards[HAZARD_MAX_ACTIVE]; /* Pool of hazard instances         */
    int         active_count;               /* Number currently in play         */
    float       spawn_timer;                /* Countdown to next spawn event    */
} HazardState;

/*---------------------------------------------------------------------------
 * Functions
 *---------------------------------------------------------------------------*/

/**
 * Initialise the hazard system, clearing all active hazards.
 */
void InitHazards(void);

/**
 * Advance every active hazard by one time step, applying wind forces.
 *
 * @param dt    Frame delta time in seconds.
 * @param wind  Current wind velocity vector.
 */
void UpdateHazards(float dt, Vector3 wind);

/**
 * Spawn a new hazard of the given type at a world position.
 *
 * @param type  Kind of hazard to create.
 * @param pos   Initial world-space position.
 * @return      Index of the new hazard, or -1 if the pool is full.
 */
int SpawnHazard(HazardType type, Vector3 pos);

/**
 * Test the player's bounding box against every active hazard.
 *
 * @param player_box  Axis-aligned bounding box of the player.
 * @return            Total damage from all overlapping hazards, or
 *                    0.0f if no collision occurred.
 */
float CheckHazardCollision(BoundingBox player_box);

/**
 * Deactivate and remove all hazards from the world.
 */
void ClearHazards(void);
