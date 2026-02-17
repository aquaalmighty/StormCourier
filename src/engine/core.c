/**
 * core.c - Engine lifecycle for Storm Courier
 */

#include "engine/core.h"
#include "raylib.h"
#include <string.h>

Engine EngineInit(int width, int height, const char *title)
{
    Engine engine;
    memset(&engine, 0, sizeof(engine));

    InitWindow(width, height, title);
    SetTargetFPS(60);
    SetExitKey(0);  /* Disable ESC to close window - we handle it ourselves */

    engine.framebuffer   = LoadRenderTexture(width, height);
    engine.screen_width  = width;
    engine.screen_height = height;
    engine.total_time    = 0.0f;
    engine.delta_time    = 0.0f;
    engine.should_close  = false;
    engine.game_state    = NULL;

    return engine;
}

void EngineShutdown(Engine *engine)
{
    UnloadRenderTexture(engine->framebuffer);
    CloseWindow();
}

void EngineUpdate(Engine *engine)
{
    engine->delta_time = GetFrameTime();
    engine->total_time += engine->delta_time;

    if (IsWindowResized()) {
        engine->screen_width  = GetScreenWidth();
        engine->screen_height = GetScreenHeight();
    }

    if (WindowShouldClose()) {
        engine->should_close = true;
    }
}

void EngineDraw(Engine *engine)
{
    (void)engine;
}
