/**
 * core.h - Main engine state and lifecycle management for Storm Courier
 *
 * Defines the central Engine struct and game state enumeration.
 * All engine subsystems are initialized and shut down through this interface.
 */
#pragma once

#include "raylib.h"

/*---------------------------------------------------------------------------
 * Game State
 *---------------------------------------------------------------------------*/

typedef enum GameState {
    GAME_STATE_MENU,
    GAME_STATE_PLAYING,
    GAME_STATE_PAUSED,
    GAME_STATE_MISSION_COMPLETE,
    GAME_STATE_GAME_OVER,
    GAME_STATE_UPGRADE_SHOP
} GameState;

/*---------------------------------------------------------------------------
 * Engine
 *---------------------------------------------------------------------------*/

typedef struct Engine {
    /* Rendering */
    Camera3D        camera;
    RenderTexture2D framebuffer;        /* Off-screen target for post-processing */

    /* Timing */
    float           delta_time;         /* Frame time in seconds                 */
    float           total_time;         /* Elapsed time since engine init        */

    /* Screen */
    int             screen_width;
    int             screen_height;

    /* State */
    GameState      *game_state;         /* Pointer to the active game state      */

    /* Flags */
    bool            should_close;       /* True when the engine should shut down */
} Engine;

/*---------------------------------------------------------------------------
 * Lifecycle Functions
 *---------------------------------------------------------------------------*/

/**
 * Initialise the engine, create the window, and allocate internal resources.
 *
 * @param width   Desired window width in pixels.
 * @param height  Desired window height in pixels.
 * @param title   Window title string.
 * @return        Fully initialised Engine instance.
 */
Engine EngineInit(int width, int height, const char *title);

/**
 * Shut down the engine, release GPU resources, and close the window.
 */
void EngineShutdown(Engine *engine);

/**
 * Run one frame of engine-level logic (timing, input polling, state checks).
 */
void EngineUpdate(Engine *engine);

/**
 * Execute the engine-level draw pass (clear, post-process, present).
 */
void EngineDraw(Engine *engine);
