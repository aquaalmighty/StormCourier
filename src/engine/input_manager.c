 /**
 * input_manager.c - Input polling for Storm Courier
 */

#include "engine/input_manager.h"
#include "raylib.h"
#include <string.h>
#include <math.h>

#define LOOK_SENSITIVITY 0.3f

/* Static variables to track key release state */
static bool s_p_was_released = true;
static bool s_esc_was_released = true;

void InputPoll(InputState *state)
{
    memset(state, 0, sizeof(*state));

    /* Movement: WASD -> normalised Vector2 */
    float mx = 0.0f, my = 0.0f;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  mx -= 1.0f;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) mx += 1.0f;
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    my -= 1.0f;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  my += 1.0f;

    /* Normalise diagonal movement */
    float len = sqrtf(mx * mx + my * my);
    if (len > 1.0f) { mx /= len; my /= len; }
    state->move_direction.x = mx;
    state->move_direction.y = my;

    /* Mouse look */
    Vector2 mouse_delta = GetMouseDelta();
    state->look_direction.x = mouse_delta.x * LOOK_SENSITIVITY;
    state->look_direction.y = mouse_delta.y * LOOK_SENSITIVITY;

    /* Actions */
    state->jump            = IsKeyPressed(KEY_SPACE);
    state->sprint          = IsKeyPressed(KEY_LEFT_SHIFT);
    state->sprint_held     = IsKeyDown(KEY_LEFT_SHIFT);
    state->crouch          = IsKeyPressed(KEY_LEFT_CONTROL) || IsKeyPressed(KEY_C);
    state->crouch_held     = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_C);
    state->anchor_shoot    = IsKeyPressed(KEY_Q) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    state->anchor_retract  = IsKeyPressed(KEY_R);
    state->interact        = IsKeyPressed(KEY_E);
    
    /* P key toggle - only trigger on initial press, not held */
    bool p_pressed = IsKeyDown(KEY_P);
    if (p_pressed && s_p_was_released) {
        state->pause = true;
        s_p_was_released = false;
    } else if (!p_pressed) {
        s_p_was_released = true;
    }
    
    /* ESC key toggle - only trigger on initial press, not held */
    bool esc_pressed = IsKeyDown(KEY_ESCAPE);
    if (esc_pressed && s_esc_was_released) {
        state->quit = true;
        s_esc_was_released = false;
    } else if (!esc_pressed) {
        s_esc_was_released = true;
    }
}

void InputReset(InputState *state)
{
    memset(state, 0, sizeof(*state));
}
