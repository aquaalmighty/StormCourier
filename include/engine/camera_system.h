/**
 * camera_system.h - Third-person camera system for Storm Courier
 *
 * Manages a chase camera that follows the player while reacting to
 * environmental wind, creating a natural sway that reinforces the
 * storm atmosphere.
 */
#pragma once

#include "raylib.h"

/*---------------------------------------------------------------------------
 * Camera State
 *---------------------------------------------------------------------------*/

typedef struct CameraState {
    /* Orbit parameters */
    float   yaw;                        /* Horizontal angle in degrees          */
    float   pitch;                      /* Vertical angle in degrees            */
    float   distance;                   /* Distance from the target             */

    /* Target tracking */
    Vector3 target_offset;              /* Offset from the player's origin      */
    Vector3 smoothed_target;            /* Smoothly interpolated target pos     */

    /* Wind sway */
    Vector3 current_sway;               /* Current camera sway offset           */
    float   sway_intensity;             /* Multiplier for wind-driven sway      */
    float   sway_time;                  /* Internal timer for sway oscillation  */

    /* Limits */
    float   pitch_min;                  /* Lower pitch clamp (degrees)          */
    float   pitch_max;                  /* Upper pitch clamp (degrees)          */
    float   distance_min;
    float   distance_max;

    /* Smoothing */
    float   follow_smoothness;          /* Lerp factor for target tracking      */
    float   rotation_smoothness;        /* Lerp factor for yaw/pitch input      */
} CameraState;

/*---------------------------------------------------------------------------
 * Functions
 *---------------------------------------------------------------------------*/

/**
 * Create a CameraState with sensible defaults for a third-person view.
 *
 * @return  Initialised CameraState.
 */
CameraState CameraInit(void);

/**
 * Update the camera each frame, tracking the player and applying wind sway.
 *
 * @param state        Camera state to update.
 * @param player_pos   Current world position of the player.
 * @param wind_vector  World-space wind direction and magnitude.
 * @param look_input   Mouse / stick look delta for this frame.
 * @param delta_time   Frame time in seconds.
 * @param out_camera   Raylib Camera3D to write the computed view into.
 */
void CameraUpdate(CameraState *state,
                  Vector3      player_pos,
                  Vector3      wind_vector,
                  Vector2      look_input,
                  float        delta_time,
                  Camera3D    *out_camera);

/**
 * Return the current sway offset being applied by wind.
 * Useful for HUD effects that should mirror the camera shake.
 *
 * @param state  Camera state to query.
 * @return       World-space sway offset vector.
 */
Vector3 CameraGetSwayOffset(const CameraState *state);
