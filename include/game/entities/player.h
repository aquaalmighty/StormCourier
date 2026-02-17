/**
 * player.h - Player entity for Storm Courier
 *
 * Defines the player state machine, physical properties, storm-resistance
 * stats, and the full set of movement / upgrade functions.
 */
#pragma once

#include "raylib.h"
#include <stdbool.h>

/* Forward declaration -- full definition lives in engine/input_manager.h */
typedef struct InputState InputState;

/*---------------------------------------------------------------------------
 * Player State
 *---------------------------------------------------------------------------*/

typedef enum PlayerState {
    PLAYER_IDLE,
    PLAYER_RUNNING,
    PLAYER_SPRINTING,
    PLAYER_CROUCHING,
    PLAYER_SLIDING,
    PLAYER_CLIMBING,
    PLAYER_VAULTING,
    PLAYER_ZIPLINE,
    PLAYER_GRAPPLING,
    PLAYER_PRONE,
    PLAYER_STUMBLING,
    PLAYER_RAGDOLL
} PlayerState;

/*---------------------------------------------------------------------------
 * Player
 *---------------------------------------------------------------------------*/

typedef struct Player {
    /* Transform */
    Vector3     position;
    Vector3     velocity;
    float       rotation;               /* Yaw in degrees                    */

    /* State machine */
    PlayerState state;

    /* Movement tuning */
    float       move_speed;
    float       sprint_multiplier;
    float       crouch_multiplier;
    float       jump_force;

    /* Dimensions */
    float       height;
    float       crouch_height;

    /* Ground / slope contact */
    bool        grounded;
    bool        on_slope;
    Vector3     slope_normal;

    /* Collision */
    BoundingBox bounding_box;

    /* Storm-resistance upgrades (all 0 - 1) */
    float       wind_resistance;
    float       waterproof;
    float       shock_absorption;
    float       grip;
} Player;

/*---------------------------------------------------------------------------
 * Lifecycle
 *---------------------------------------------------------------------------*/

/**
 * Create and return a Player initialised at the default spawn position
 * with base stats and PLAYER_IDLE state.
 */
Player InitPlayer(void);

/**
 * Advance the player simulation by one time step.
 *
 * @param player  Player to update.
 * @param dt      Frame delta time in seconds.
 * @param input   Current frame input state.
 * @param wind    Wind velocity vector acting on the player.
 */
void UpdatePlayer(Player *player, float dt, InputState *input, Vector3 wind);

/*---------------------------------------------------------------------------
 * Actions
 *---------------------------------------------------------------------------*/

/** Trigger a jump if the player is grounded. */
void PlayerJump(Player *player);

/** Toggle crouch state. */
void PlayerCrouch(Player *player);

/** Begin a slide from a sprint. */
void PlayerSlide(Player *player);

/** Toggle prone state. */
void PlayerProne(Player *player);

/*---------------------------------------------------------------------------
 * Queries
 *---------------------------------------------------------------------------*/

/** Return the player's current world-space position. */
Vector3 GetPlayerPosition(const Player *player);

/** Return the player's current axis-aligned bounding box. */
BoundingBox GetPlayerBoundingBox(const Player *player);

/*---------------------------------------------------------------------------
 * Environmental / Upgrade Helpers
 *---------------------------------------------------------------------------*/

/**
 * Apply an external wind force to the player, modulated by wind_resistance.
 *
 * @param player  Target player.
 * @param wind    Raw wind velocity vector.
 */
void ApplyWindForce(Player *player, Vector3 wind);

/**
 * Set the player's storm-resistance stats (typically after purchasing upgrades).
 *
 * @param player     Target player.
 * @param wind_res   Wind resistance   (0 - 1).
 * @param waterproof Waterproofing     (0 - 1).
 * @param shock      Shock absorption  (0 - 1).
 * @param grip       Surface grip      (0 - 1).
 */
void SetPlayerUpgrades(Player *player, float wind_res, float waterproof,
                       float shock, float grip);
