/**
 * hazard_system.c - Environmental hazard management for Storm Courier
 *
 * Manages up to 64 active hazards: flying debris, floods, electrical
 * sparks, ice patches, and collapsing scaffolding.  Each hazard type
 * has unique physics and collision behaviour driven by the current
 * wind vector.
 */

#include "game/systems/hazard_system.h"
#include "game/systems/storm_system.h"
#include "game/systems/wind_system.h"
#include "raymath.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>

/*---------------------------------------------------------------------------
 * Constants
 *---------------------------------------------------------------------------*/

#define GRAVITY             9.81f
#define WORLD_BOUNDS_MIN  -200.0f
#define WORLD_BOUNDS_MAX   200.0f
#define WORLD_FLOOR_Y       0.0f

/* Default lifetimes per type (seconds) */
#define LIFETIME_SHEET_METAL   12.0f
#define LIFETIME_BARREL        15.0f
#define LIFETIME_SIGNAGE       10.0f
#define LIFETIME_FLOOD         25.0f
#define LIFETIME_SCAFFOLD      20.0f
#define LIFETIME_ELECTRICAL    18.0f
#define LIFETIME_ICE           30.0f

/*---------------------------------------------------------------------------
 * Internal State
 *---------------------------------------------------------------------------*/

static HazardState state;

/*---------------------------------------------------------------------------
 * Helper: random float in [lo, hi]
 *---------------------------------------------------------------------------*/

static float RandRange(float lo, float hi)
{
    float t = (float)rand() / (float)RAND_MAX;
    return lo + t * (hi - lo);
}

/*---------------------------------------------------------------------------
 * Helper: build a BoundingBox centred at pos with given half-extents
 *---------------------------------------------------------------------------*/

static BoundingBox MakeBox(Vector3 pos, float half_x, float half_y, float half_z)
{
    BoundingBox box;
    box.min = (Vector3){ pos.x - half_x, pos.y - half_y, pos.z - half_z };
    box.max = (Vector3){ pos.x + half_x, pos.y + half_y, pos.z + half_z };
    return box;
}

/*---------------------------------------------------------------------------
 * Helper: update a hazard's bounding box from its current position
 *---------------------------------------------------------------------------*/

static void RefreshBoundingBox(Hazard *h)
{
    float half = 0.5f;
    switch (h->type) {
        case HAZARD_SHEET_METAL:  half = 0.8f;  break;
        case HAZARD_BARREL:       half = 0.6f;  break;
        case HAZARD_SIGNAGE:      half = 1.0f;  break;
        case HAZARD_FLOOD:        half = 2.0f;  break;  /* grows over time */
        case HAZARD_SCAFFOLD:     half = 1.5f;  break;
        case HAZARD_ELECTRICAL:   half = 1.2f;  break;
        case HAZARD_ICE:          half = 1.5f;  break;
    }
    h->bounding_box = MakeBox(h->position, half, half, half);
}

/*---------------------------------------------------------------------------
 * Helper: check if a position is out of the playable world
 *---------------------------------------------------------------------------*/

static bool OutOfBounds(Vector3 pos)
{
    return pos.x < WORLD_BOUNDS_MIN || pos.x > WORLD_BOUNDS_MAX
        || pos.z < WORLD_BOUNDS_MIN || pos.z > WORLD_BOUNDS_MAX
        || pos.y < -10.0f           || pos.y > 200.0f;
}

/*---------------------------------------------------------------------------
 * InitHazards
 *---------------------------------------------------------------------------*/

void InitHazards(void)
{
    memset(&state, 0, sizeof(state));
}

/*---------------------------------------------------------------------------
 * Per-type update helpers
 *---------------------------------------------------------------------------*/

static void UpdateSheetMetal(Hazard *h, float dt, Vector3 wind)
{
    /* Flies with the wind, spins rapidly */
    float wind_factor = 0.8f;
    h->velocity.x += wind.x * wind_factor * dt;
    h->velocity.z += wind.z * wind_factor * dt;
    h->velocity.y += wind.y * wind_factor * dt - GRAVITY * 0.3f * dt;

    h->position = Vector3Add(h->position, Vector3Scale(h->velocity, dt));
    h->rotation.y += 720.0f * dt;  /* Fast spin */
    h->rotation.x += 180.0f * dt;
}

static void UpdateBarrel(Hazard *h, float dt, Vector3 wind)
{
    /* Rolls along the ground with wind */
    float wind_factor = 0.5f;
    h->velocity.x += wind.x * wind_factor * dt;
    h->velocity.z += wind.z * wind_factor * dt;

    /* Ground friction */
    float friction = 0.95f;
    h->velocity.x *= powf(friction, dt * 60.0f);
    h->velocity.z *= powf(friction, dt * 60.0f);

    /* Keep on ground */
    h->position.x += h->velocity.x * dt;
    h->position.z += h->velocity.z * dt;
    if (h->position.y > WORLD_FLOOR_Y + 0.5f) {
        h->velocity.y -= GRAVITY * dt;
        h->position.y += h->velocity.y * dt;
    } else {
        h->position.y  = WORLD_FLOOR_Y + 0.5f;
        h->velocity.y  = 0.0f;
    }

    /* Rolling rotation proportional to speed */
    float speed = sqrtf(h->velocity.x * h->velocity.x
                      + h->velocity.z * h->velocity.z);
    h->rotation.x += speed * 120.0f * dt;
}

static void UpdateSignage(Hazard *h, float dt, Vector3 wind)
{
    /* Phase 1: Falls from above.  Phase 2: Blows sideways once grounded. */
    if (h->position.y > WORLD_FLOOR_Y + 1.0f) {
        /* Falling */
        h->velocity.y -= GRAVITY * dt;
        h->position.y += h->velocity.y * dt;

        /* Slight lateral drift */
        h->velocity.x += wind.x * 0.2f * dt;
        h->velocity.z += wind.z * 0.2f * dt;
        h->position.x += h->velocity.x * dt;
        h->position.z += h->velocity.z * dt;
    } else {
        /* Grounded -- now blows sideways */
        h->position.y = WORLD_FLOOR_Y + 1.0f;
        h->velocity.y = 0.0f;

        float wind_factor = 0.6f;
        h->velocity.x += wind.x * wind_factor * dt;
        h->velocity.z += wind.z * wind_factor * dt;

        float friction = 0.92f;
        h->velocity.x *= powf(friction, dt * 60.0f);
        h->velocity.z *= powf(friction, dt * 60.0f);

        h->position.x += h->velocity.x * dt;
        h->position.z += h->velocity.z * dt;
    }

    h->rotation.z += 45.0f * dt;
}

static void UpdateFlood(Hazard *h, float dt, Vector3 wind)
{
    (void)wind;  /* Floods are stationary */

    /* Grows over time */
    float grow_rate = 0.3f;
    float max_scale = 5.0f;

    float current_scale = (h->bounding_box.max.x - h->bounding_box.min.x) * 0.5f;
    if (current_scale < max_scale) {
        float new_half = current_scale + grow_rate * dt;
        if (new_half > max_scale) new_half = max_scale;
        h->bounding_box = MakeBox(h->position, new_half, 0.3f, new_half);
    }
}

static void UpdateScaffold(Hazard *h, float dt, Vector3 wind)
{
    (void)wind;

    /* Collapses over time: rotation.x goes from 0 (vertical) to 90 (fallen) */
    float collapse_speed = 15.0f;  /* Degrees per second */

    if (h->rotation.x < 90.0f) {
        h->rotation.x += collapse_speed * dt;
        if (h->rotation.x > 90.0f) h->rotation.x = 90.0f;

        /* As it falls, the bounding box elongates horizontally */
        float t = h->rotation.x / 90.0f;
        float half_y = 3.0f * (1.0f - t) + 0.5f * t;
        float half_xz = 1.0f * (1.0f - t) + 3.0f * t;
        h->bounding_box = MakeBox(h->position, half_xz, half_y, half_xz);
    }
}

static void UpdateElectrical(Hazard *h, float dt, Vector3 wind)
{
    (void)wind;
    (void)dt;

    /* Stationary spark zone -- no physics to update.
     * Damage is periodic; handled during collision check. */
    /* Flicker the damage on/off using a timer */
    h->rotation.y += 360.0f * dt;  /* Re-purpose as flicker cycle */
}

static void UpdateIce(Hazard *h, float dt, Vector3 wind)
{
    (void)wind;
    (void)dt;
    (void)h;
    /* Stationary, no updates needed. Collision reduces player grip. */
}

/*---------------------------------------------------------------------------
 * UpdateHazards
 *---------------------------------------------------------------------------*/

void UpdateHazards(float dt, Vector3 wind)
{
    state.active_count = 0;

    for (int i = 0; i < HAZARD_MAX_ACTIVE; i++) {
        Hazard *h = &state.hazards[i];
        if (!h->active) continue;

        /* Per-type update */
        switch (h->type) {
            case HAZARD_SHEET_METAL:  UpdateSheetMetal(h, dt, wind);  break;
            case HAZARD_BARREL:       UpdateBarrel(h, dt, wind);      break;
            case HAZARD_SIGNAGE:      UpdateSignage(h, dt, wind);     break;
            case HAZARD_FLOOD:        UpdateFlood(h, dt, wind);       break;
            case HAZARD_SCAFFOLD:     UpdateScaffold(h, dt, wind);    break;
            case HAZARD_ELECTRICAL:   UpdateElectrical(h, dt, wind);  break;
            case HAZARD_ICE:          UpdateIce(h, dt, wind);         break;
        }

        /* Refresh collision box for mobile hazards */
        if (h->type != HAZARD_FLOOD && h->type != HAZARD_SCAFFOLD) {
            RefreshBoundingBox(h);
        }

        /* Bounds check */
        if (OutOfBounds(h->position)) {
            h->active = false;
            continue;
        }

        state.active_count++;
    }

    /*-----------------------------------------------------------------------
     * Auto-spawn based on storm system's debris spawn rate
     *-----------------------------------------------------------------------*/
    float spawn_rate = GetStormIntensity() * 1.5f;  /* Scale with intensity */
    if (spawn_rate > 0.0f) {
        state.spawn_timer += dt;
        float spawn_interval = 1.0f / spawn_rate;

        while (state.spawn_timer >= spawn_interval) {
            state.spawn_timer -= spawn_interval;

            /* Pick a random debris type (only mobile types for auto-spawn) */
            int roll = rand() % 4;
            HazardType type;
            switch (roll) {
                case 0:  type = HAZARD_SHEET_METAL; break;
                case 1:  type = HAZARD_BARREL;      break;
                case 2:  type = HAZARD_SIGNAGE;     break;
                default: type = HAZARD_SHEET_METAL;  break;
            }

            /* Spawn at a random position around the play area edge */
            Vector3 spawn_pos;
            if (type == HAZARD_SIGNAGE) {
                /* Signage falls from above */
                spawn_pos = (Vector3){
                    RandRange(-60.0f, 60.0f),
                    RandRange(25.0f, 40.0f),
                    RandRange(-60.0f, 60.0f)
                };
            } else {
                /* Others come from the wind direction's source edge */
                spawn_pos = (Vector3){
                    RandRange(-80.0f, 80.0f),
                    RandRange(2.0f, 15.0f),
                    RandRange(-80.0f, 80.0f)
                };
            }

            SpawnHazard(type, spawn_pos);
        }
    }
}

/*---------------------------------------------------------------------------
 * SpawnHazard
 *---------------------------------------------------------------------------*/

int SpawnHazard(HazardType type, Vector3 pos)
{
    /* Find a free slot */
    int slot = -1;
    for (int i = 0; i < HAZARD_MAX_ACTIVE; i++) {
        if (!state.hazards[i].active) {
            slot = i;
            break;
        }
    }
    if (slot < 0) return -1;

    Hazard *h = &state.hazards[slot];
    memset(h, 0, sizeof(Hazard));

    h->active   = true;
    h->type     = type;
    h->position = pos;
    h->velocity = (Vector3){ 0.0f, 0.0f, 0.0f };
    h->rotation = (Vector3){ 0.0f, 0.0f, 0.0f };

    /* Type-specific defaults */
    switch (type) {
        case HAZARD_SHEET_METAL:
            h->damage = 25.0f;
            /* Give initial velocity from current wind */
            {
                Vector3 wind = GetWindAtPosition(pos);
                h->velocity = Vector3Scale(wind, 0.5f);
            }
            break;

        case HAZARD_BARREL:
            h->damage = 15.0f;
            break;

        case HAZARD_SIGNAGE:
            h->damage = 20.0f;
            h->velocity.y = -2.0f;  /* Start falling */
            break;

        case HAZARD_FLOOD:
            h->damage    = 5.0f;   /* Low damage, mainly slows the player */
            h->position.y = WORLD_FLOOR_Y + 0.1f;
            break;

        case HAZARD_SCAFFOLD:
            h->damage = 30.0f;
            break;

        case HAZARD_ELECTRICAL:
            h->damage = 10.0f;     /* Periodic, not one-hit */
            break;

        case HAZARD_ICE:
            h->damage    = 0.0f;   /* No direct damage, reduces grip */
            h->position.y = WORLD_FLOOR_Y + 0.05f;
            break;
    }

    RefreshBoundingBox(h);
    state.active_count++;
    return slot;
}

/*---------------------------------------------------------------------------
 * CheckHazardCollision
 *---------------------------------------------------------------------------*/

float CheckHazardCollision(BoundingBox player_box)
{
    float total_damage = 0.0f;

    for (int i = 0; i < HAZARD_MAX_ACTIVE; i++) {
        Hazard *h = &state.hazards[i];
        if (!h->active) continue;

        /* AABB overlap test */
        bool overlap =
            (player_box.min.x <= h->bounding_box.max.x) &&
            (player_box.max.x >= h->bounding_box.min.x) &&
            (player_box.min.y <= h->bounding_box.max.y) &&
            (player_box.max.y >= h->bounding_box.min.y) &&
            (player_box.min.z <= h->bounding_box.max.z) &&
            (player_box.max.z >= h->bounding_box.min.z);

        if (!overlap) continue;

        switch (h->type) {
            case HAZARD_SHEET_METAL:
                /* One-hit debris -- deal damage and deactivate */
                total_damage += h->damage;
                h->active = false;
                state.active_count--;
                break;

            case HAZARD_BARREL:
                total_damage += h->damage;
                h->active = false;
                state.active_count--;
                break;

            case HAZARD_SIGNAGE:
                total_damage += h->damage;
                h->active = false;
                state.active_count--;
                break;

            case HAZARD_FLOOD:
                /* Continuous low damage while standing in water */
                total_damage += h->damage * 0.016f;  /* Per-frame at ~60fps */
                break;

            case HAZARD_SCAFFOLD:
                /* Damage when it falls on you */
                if (h->rotation.x < 85.0f) {
                    total_damage += h->damage;
                    /* Only hit once during the collapse */
                    h->damage = 0.0f;
                }
                break;

            case HAZARD_ELECTRICAL:
                /* Periodic shock: damage when the flicker cycle is "on" */
                {
                    float cycle = sinf(h->rotation.y * DEG2RAD);
                    if (cycle > 0.5f) {
                        total_damage += h->damage * 0.016f;
                    }
                }
                break;

            case HAZARD_ICE:
                /* No damage -- grip reduction is handled elsewhere by
                 * checking for overlap with ICE hazards directly.
                 * Return a tiny token value so the caller knows
                 * contact occurred. */
                total_damage += 0.001f;
                break;
        }
    }

    return total_damage;
}

/*---------------------------------------------------------------------------
 * ClearHazards
 *---------------------------------------------------------------------------*/

void ClearHazards(void)
{
    for (int i = 0; i < HAZARD_MAX_ACTIVE; i++) {
        state.hazards[i].active = false;
    }
    state.active_count = 0;
    state.spawn_timer  = 0.0f;
}
