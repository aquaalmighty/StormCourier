/**
 * renderer.c - Rendering helpers for Storm Courier
 */

#include "engine/renderer.h"
#include "raylib.h"
#include "raymath.h"
#include <string.h>
#include <math.h>

Renderer RendererInit(int screen_width, int screen_height)
{
    Renderer r;
    memset(&r, 0, sizeof(r));

    r.target      = LoadRenderTexture(screen_width, screen_height);
    r.initialized = true;

    r.post_process.wind_distortion   = 0.0f;
    r.post_process.rain_overlay_alpha = 0.0f;
    r.post_process.vignette_strength  = 0.3f;

    return r;
}

void RendererShutdown(Renderer *renderer)
{
    if (renderer->initialized) {
        UnloadRenderTexture(renderer->target);
        renderer->initialized = false;
    }
}

void RendererBeginGameRender(Renderer *renderer)
{
    BeginTextureMode(renderer->target);
    ClearBackground((Color){15, 18, 28, 255});
}

void RendererEndGameRender(Renderer *renderer)
{
    (void)renderer;
    EndTextureMode();
}

void RendererDrawSkybox(Renderer *renderer, Camera3D camera)
{
    (void)renderer;
    (void)camera;
    DrawPlane((Vector3){0.0f, 0.0f, 0.0f},
              (Vector2){200.0f, 200.0f},
              (Color){35, 40, 50, 255});
}

void RendererDrawParticles(ParticleSystem *system, float delta_time, Camera3D camera)
{
    (void)camera;
    for (int i = 0; i < system->max_count; i++) {
        Particle *p = &system->particles[i];
        if (!p->active) continue;

        p->position.x += p->velocity.x * delta_time;
        p->position.y += p->velocity.y * delta_time;
        p->position.z += p->velocity.z * delta_time;
        p->lifetime   -= delta_time;

        if (p->lifetime <= 0.0f) {
            p->active = false;
            system->count--;
            continue;
        }

        float t = p->lifetime / p->max_lifetime;
        Color c = p->color;
        c.a = (unsigned char)(c.a * t);

        DrawSphere(p->position, p->size * t, c);
    }
}

void RendererDrawPostProcess(Renderer *renderer)
{
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();

    Rectangle src = { 0, 0, (float)renderer->target.texture.width,
                      -(float)renderer->target.texture.height };
    Rectangle dst = { 0, 0, (float)sw, (float)sh };

    DrawTexturePro(renderer->target.texture, src, dst,
                   (Vector2){0, 0}, 0.0f, WHITE);

    /* Rain overlay */
    float rain = renderer->post_process.rain_overlay_alpha;
    if (rain > 0.01f) {
        unsigned char alpha = (unsigned char)(rain * 60.0f);
        DrawRectangle(0, 0, sw, sh, (Color){180, 200, 255, alpha});
    }

    /* Vignette */
    float vig = renderer->post_process.vignette_strength;
    if (vig > 0.01f) {
        unsigned char va = (unsigned char)(vig * 180.0f);
        DrawRectangleGradientV(0, 0, sw, sh / 3, (Color){0,0,0,va}, (Color){0,0,0,0});
        DrawRectangleGradientV(0, sh * 2 / 3, sw, sh / 3, (Color){0,0,0,0}, (Color){0,0,0,va});
        DrawRectangleGradientH(0, 0, sw / 4, sh, (Color){0,0,0,va}, (Color){0,0,0,0});
        DrawRectangleGradientH(sw * 3 / 4, 0, sw / 4, sh, (Color){0,0,0,0}, (Color){0,0,0,va});
    }
}

/*---------------------------------------------------------------------------
 * Particle system helpers
 *---------------------------------------------------------------------------*/

ParticleSystem ParticleSystemCreate(int max_count, Vector3 origin, Color color)
{
    ParticleSystem sys;
    memset(&sys, 0, sizeof(sys));

    if (max_count > PARTICLE_MAX_COUNT) max_count = PARTICLE_MAX_COUNT;
    sys.max_count         = max_count;
    sys.origin            = origin;
    sys.base_color        = color;
    sys.emit_rate         = 10.0f;
    sys.particle_lifetime = 2.0f;
    sys.looping           = true;

    return sys;
}

void ParticleSystemEmit(ParticleSystem *system, float delta_time)
{
    system->emit_accumulator += system->emit_rate * delta_time;

    while (system->emit_accumulator >= 1.0f && system->count < system->max_count) {
        system->emit_accumulator -= 1.0f;

        for (int i = 0; i < system->max_count; i++) {
            if (!system->particles[i].active) {
                Particle *p = &system->particles[i];
                p->active       = true;
                p->position     = system->origin;
                p->velocity     = system->emit_velocity;
                p->color        = system->base_color;
                p->lifetime     = system->particle_lifetime;
                p->max_lifetime = system->particle_lifetime;
                p->size         = 0.05f;
                system->count++;
                break;
            }
        }
    }
}

void ParticleSystemUpdate(ParticleSystem *system, float delta_time)
{
    for (int i = 0; i < system->max_count; i++) {
        Particle *p = &system->particles[i];
        if (!p->active) continue;

        p->position.x += p->velocity.x * delta_time;
        p->position.y += p->velocity.y * delta_time;
        p->position.z += p->velocity.z * delta_time;
        p->lifetime   -= delta_time;

        if (p->lifetime <= 0.0f) {
            p->active = false;
            system->count--;
        }
    }
}

void ParticleSystemReset(ParticleSystem *system)
{
    for (int i = 0; i < system->max_count; i++) {
        system->particles[i].active = false;
    }
    system->count            = 0;
    system->emit_accumulator = 0.0f;
}
