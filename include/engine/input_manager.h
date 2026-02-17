/**
 * input_manager.h - Input abstraction layer for Storm Courier
 *
 * Translates raw keyboard, mouse, and gamepad input into a single
 * InputState structure that the rest of the game can query each frame.
 */
#pragma once

#include "raylib.h"
#include <stdbool.h>

/*---------------------------------------------------------------------------
 * Input State
 *---------------------------------------------------------------------------*/

typedef struct InputState {
    /* Movement (normalised) */
    Vector2 move_direction;             /* WASD / left stick                    */
    Vector2 look_direction;             /* Mouse delta / right stick            */

    /* Actions -- true on the frame the key/button was pressed */
    bool    jump;
    bool    sprint;
    bool    crouch;
    bool    anchor_shoot;               /* Fire grapple / tether anchor        */
    bool    anchor_retract;             /* Retract / release anchor            */
    bool    interact;                   /* Pick up / deliver package            */
    bool    pause;                      /* Toggle pause menu                   */
    bool    quit;                       /* Quit the game (ESC key)             */

    /* Held state -- true while the key/button is held down */
    bool    sprint_held;
    bool    crouch_held;
} InputState;

/*---------------------------------------------------------------------------
 * Functions
 *---------------------------------------------------------------------------*/

/**
 * Poll all input devices and populate the InputState for this frame.
 *
 * Should be called once per frame, before any gameplay logic.
 *
 * @param state  Pointer to the InputState to fill.
 */
void InputPoll(InputState *state);

/**
 * Reset all fields in the given InputState to their defaults (zero / false).
 */
void InputReset(InputState *state);
