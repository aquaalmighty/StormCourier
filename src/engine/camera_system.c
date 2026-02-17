/**
 * camera_system.c - Third-person chase camera for Storm Courier
 */

#include "engine/camera_system.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <string.h>

CameraState CameraInit(void)
{
    CameraState state;
    memset(&state, 0, sizeof(state));

    state.yaw               =   0.0f;
    state.pitch             = -20.0f;
    state.distance          =   8.0f;
    state.target_offset     = (Vector3){ 0.0f, 2.5f, 0.0f };
    state.smoothed_target   = (Vector3){ 0.0f, 0.0f, 0.0f };
    state.pitch_min         = -60.0f;
    state.pitch_max         =  10.0f;
    state.distance_min      =   3.0f;
    state.distance_max      =  15.0f;
    state.follow_smoothness =   0.1f;
    state.rotation_smoothness = 0.15f;
    state.sway_intensity    =   0.3f;

    return state;
}

void CameraUpdate(CameraState *state,
                  Vector3      player_pos,
                  Vector3      wind_vector,
                  Vector2      look_input,
                  float        delta_time,
                  Camera3D    *out_camera)
{
    /* Apply look input - inverted yaw for correct left/right */
    state->yaw   -= look_input.x;
    state->pitch -= look_input.y;

    /* Clamp pitch */
    if (state->pitch < state->pitch_min) state->pitch = state->pitch_min;
    if (state->pitch > state->pitch_max) state->pitch = state->pitch_max;

    /* Smooth target toward player + offset */
    Vector3 desired_target = Vector3Add(player_pos, state->target_offset);
    float alpha = 1.0f - powf(state->follow_smoothness, delta_time * 10.0f);
    if (alpha > 1.0f) alpha = 1.0f;
    state->smoothed_target = Vector3Lerp(state->smoothed_target, desired_target, alpha);

    /* Compute camera position from spherical coords */
    float yaw_rad   = state->yaw   * DEG2RAD;
    float pitch_rad = state->pitch * DEG2RAD;

    Vector3 cam_offset = {
        state->distance * cosf(pitch_rad) * sinf(yaw_rad),
        state->distance * sinf(pitch_rad) * -1.0f,
        state->distance * cosf(pitch_rad) * cosf(yaw_rad)
    };
    Vector3 cam_pos = Vector3Add(state->smoothed_target, cam_offset);

    /* Wind sway - disabled */
    state->current_sway = (Vector3){ 0 };

    /* Write output camera */
    out_camera->position   = cam_pos;
    out_camera->target     = state->smoothed_target;
    out_camera->up         = (Vector3){ 0.0f, 1.0f, 0.0f };
    out_camera->fovy       = 65.0f;
    out_camera->projection = CAMERA_PERSPECTIVE;
}

Vector3 CameraGetSwayOffset(const CameraState *state)
{
    return state->current_sway;
}
