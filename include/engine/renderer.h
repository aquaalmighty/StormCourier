/**
 * renderer.h - 3D rendering helpers for Storm Courier
 *
 * Provides particle systems, skybox drawing, and post-processing passes
 * (wind distortion, rain overlay) that give the game its stormy atmosphere.
 */
#pragma once

#include "raylib.h"

/*---------------------------------------------------------------------------
 * Forward declarations
 *---------------------------------------------------------------------------*/

typedef struct Engine Engine;           /* Defined in engine/core.h             */

/*---------------------------------------------------------------------------
 * Particle
 *---------------------------------------------------------------------------*/

typedef struct Particle {
    Vector3 position;
    Vector3 velocity;
    Color   color;
    float   lifetime;                   /* Remaining lifetime in seconds        */
    float   max_lifetime;               /* Original lifetime (for alpha fade)   */
    float   size;
    bool    active;
} Particle;

/*---------------------------------------------------------------------------
 * Particle System
 *---------------------------------------------------------------------------*/

#define PARTICLE_MAX_COUNT 2048

typedef struct ParticleSystem {
    Particle particles[PARTICLE_MAX_COUNT];
    int      count;                     /* Number of active particles           */
    int      max_count;                 /* Capacity (<= PARTICLE_MAX_COUNT)     */
    Vector3  origin;                    /* Emitter world position               */
    Vector3  emit_velocity;             /* Base velocity for new particles      */
    Color    base_color;                /* Default colour for new particles     */
    float    emit_rate;                 /* Particles per second                 */
    float    emit_accumulator;          /* Fractional particle accumulator      */
    float    particle_lifetime;         /* Default lifetime for new particles   */
    bool     looping;                   /* Restart particles when they expire   */
} ParticleSystem;

/*---------------------------------------------------------------------------
 * Post-Process Settings
 *---------------------------------------------------------------------------*/

typedef struct PostProcessSettings {
    float   wind_distortion;            /* 0.0 = none, 1.0 = full distortion   */
    float   rain_overlay_alpha;         /* 0.0 = clear, 1.0 = heavy rain       */
    float   vignette_strength;          /* Darkened screen edges                */
    Shader  wind_shader;                /* Screen-space wind warp shader        */
    Shader  rain_shader;                /* Rain streaks overlay shader          */
} PostProcessSettings;

/*---------------------------------------------------------------------------
 * Renderer State
 *---------------------------------------------------------------------------*/

typedef struct Renderer {
    Model              skybox;
    Shader             skybox_shader;
    PostProcessSettings post_process;
    RenderTexture2D    target;          /* Intermediate render target           */
    bool               initialized;
} Renderer;

/*---------------------------------------------------------------------------
 * Lifecycle
 *---------------------------------------------------------------------------*/

/**
 * Create and configure the renderer (load skybox, compile shaders, etc.).
 *
 * @param screen_width   Window width in pixels.
 * @param screen_height  Window height in pixels.
 * @return               Initialised Renderer.
 */
Renderer RendererInit(int screen_width, int screen_height);

/**
 * Release all GPU resources owned by the renderer.
 */
void RendererShutdown(Renderer *renderer);

/*---------------------------------------------------------------------------
 * Rendering Passes
 *---------------------------------------------------------------------------*/

/**
 * Begin the off-screen game render (call before any 3D drawing).
 */
void RendererBeginGameRender(Renderer *renderer);

/**
 * End the off-screen game render (call after all 3D drawing).
 */
void RendererEndGameRender(Renderer *renderer);

/**
 * Draw the skybox around the camera.
 *
 * @param camera  Active camera (skybox follows camera position).
 */
void RendererDrawSkybox(Renderer *renderer, Camera3D camera);

/**
 * Advance and draw all active particles in a particle system.
 *
 * @param system      Particle system to update and render.
 * @param delta_time  Frame time in seconds.
 * @param camera      Active camera (for billboard orientation).
 */
void RendererDrawParticles(ParticleSystem *system, float delta_time, Camera3D camera);

/**
 * Apply post-processing effects (wind distortion, rain overlay, vignette)
 * and present the final image to the screen.
 */
void RendererDrawPostProcess(Renderer *renderer);

/*---------------------------------------------------------------------------
 * Particle Helpers
 *---------------------------------------------------------------------------*/

/**
 * Initialise a particle system with the given capacity and defaults.
 */
ParticleSystem ParticleSystemCreate(int max_count, Vector3 origin, Color color);

/**
 * Emit new particles based on the system's emit_rate and the elapsed time.
 */
void ParticleSystemEmit(ParticleSystem *system, float delta_time);

/**
 * Advance particle positions and expire dead particles.
 */
void ParticleSystemUpdate(ParticleSystem *system, float delta_time);

/**
 * Deactivate all particles in the system.
 */
void ParticleSystemReset(ParticleSystem *system);
