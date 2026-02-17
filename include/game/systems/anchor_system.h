/**
 * anchor_system.h - Anchor and tether mechanics for Storm Courier
 *
 * Allows the player to shoot anchors into surfaces and retract via
 * a tether line.  Up to 8 anchors may be placed at once.
 */
#pragma once

#include "raylib.h"
#include <stdbool.h>

/*---------------------------------------------------------------------------
 * Constants
 *---------------------------------------------------------------------------*/

#define ANCHOR_MAX_PLACED 8

/*---------------------------------------------------------------------------
 * Anchor
 *---------------------------------------------------------------------------*/

typedef struct Anchor {
    bool        active;                     /* True if this slot holds an anchor */
    Vector3     position;                   /* World-space anchor point          */
    Vector3     surface_normal;             /* Normal of the surface at impact   */
    float       tether_length;              /* Current length of the tether line */
} Anchor;

/*---------------------------------------------------------------------------
 * Anchor State
 *---------------------------------------------------------------------------*/

typedef struct AnchorState {
    Anchor      anchors[ANCHOR_MAX_PLACED]; /* Placed anchor slots              */
    int         max_anchors;                /* Maximum anchors allowed           */
    int         anchors_remaining;          /* Anchors available to deploy       */

    /* Tether */
    bool        tether_active;              /* True while retracting on a line   */
    int         tether_anchor_index;        /* Index of the tether target anchor */
    float       retract_speed;              /* Speed when pulling toward anchor  */
    float       deploy_speed;               /* Projectile speed of fired anchor  */
} AnchorState;

/*---------------------------------------------------------------------------
 * Functions
 *---------------------------------------------------------------------------*/

/**
 * Initialise the anchor system with default parameters.
 */
void InitAnchors(void);

/**
 * Fire an anchor from a position in a given direction.
 *
 * @param from  World-space origin of the shot.
 * @param dir   Normalised fire direction.
 * @return      Index of the new anchor, or -1 on failure.
 */
int ShootAnchor(Vector3 from, Vector3 dir);

/**
 * Begin retracting the tether toward the most recently placed anchor.
 */
void RetractAnchor(void);

/**
 * Compute the force the active tether exerts on the player.
 *
 * @param player_pos  Current player position.
 * @return            Force vector pulling toward the anchor.
 */
Vector3 GetTetherForce(Vector3 player_pos);

/**
 * Return the number of anchors the player can still deploy.
 */
int GetAnchorsRemaining(void);

/**
 * Reset the anchor inventory to a given count and deactivate all placed
 * anchors.
 *
 * @param count  Number of anchors to grant.
 */
void ResetAnchors(int count);
