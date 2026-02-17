/**
 * player.c - Player entity implementation for Storm Courier
 *
 * Full player state machine covering movement, wind interaction, stance
 * changes (crouch, prone, slide, vault, climb), and collision response.
 */

#include "game/entities/player.h"
#include "engine/input_manager.h"
#include "game/world/map.h"
#include "game/systems/stamina_system.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stdbool.h>

/*---------------------------------------------------------------------------
 * Constants
 *---------------------------------------------------------------------------*/

#define GRAVITY             -20.0f
#define JUMP_FORCE           8.0f
#define GROUND_CHECK_DIST    0.1f
#define VAULT_DETECT_DIST    1.5f
#define VAULT_MAX_HEIGHT     1.2f
#define VAULT_DURATION       0.4f
#define SLIDE_DURATION_MIN   1.0f
#define SLIDE_DURATION_MAX   2.0f
#define SLIDE_FRICTION       0.6f
#define CLIMB_SPEED          2.0f
#define CLIMB_DETECT_DIST    0.8f
#define PRONE_MOVE_MULT      0.2f
#define STUMBLE_DURATION_MIN 1.0f
#define STUMBLE_DURATION_MAX 2.0f
#define STUMBLE_RECOVER_THRESHOLD 15.0f
#define WIND_HEADWIND_THRESHOLD  60.0f
#define WIND_HEADWIND_FACTOR     1.0f
#define WIND_TAILWIND_BONUS      0.0f
#define WIND_STRONG_THRESHOLD    30.0f
#define CROUCH_WIND_REDUCTION    0.4f
#define SLIDE_WIND_REDUCTION     0.6f
#define PRONE_WIND_REDUCTION     0.8f
#define PLAYER_RADIUS            0.4f

/*---------------------------------------------------------------------------
 * External map pointer (set by the game loop -- NULL-safe below)
 *---------------------------------------------------------------------------*/

extern GameMap *g_current_map;

/*---------------------------------------------------------------------------
 * Internal state for timed actions
 *---------------------------------------------------------------------------*/

static float s_slide_timer   = 0.0f;
static float s_vault_timer   = 0.0f;
static float s_stumble_timer = 0.0f;
static Vector3 s_slide_dir   = { 0 };

/*---------------------------------------------------------------------------
 * Helpers
 *---------------------------------------------------------------------------*/

/** Compute the flat-forward direction from a yaw angle (degrees). */
static Vector3 YawToForward(float yaw_deg)
{
    float rad = yaw_deg * DEG2RAD;
    return (Vector3){ sinf(rad), 0.0f, cosf(rad) };
}

/** Right vector from yaw (perpendicular on the XZ plane). */
static Vector3 YawToRight(float yaw_deg)
{
    float rad = yaw_deg * DEG2RAD;
    return (Vector3){ cosf(rad), 0.0f, -sinf(rad) };
}

/** Return the length of a Vector3. */
static float Vec3Len(Vector3 v)
{
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

/** Clamp a float to [lo, hi]. */
static float Clampf(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

/** Sample ground height using map system or fall back to y=0 plane. */
static float SampleGroundHeight(Vector3 pos)
{
    if (g_current_map) {
        return GetGroundHeight(g_current_map, (Vector2){ pos.x, pos.z });
    }
    return 0.0f;
}

/** Check map collision for a box centred at pos with given half-extents. */
static bool MapCollision(Vector3 pos, Vector3 half_extents)
{
    if (g_current_map) {
        return CheckMapCollision(g_current_map, pos, half_extents);
    }
    return false;
}

/** Find building collision and return wall normal (for sliding). 
    Returns true if collision found, fills normal and penetration. */
static bool FindBuildingCollision(Vector3 pos, Vector3 half_extents, Vector3 *normal, float *penetration)
{
    if (!g_current_map) return false;
    
    for (int i = 0; i < g_current_map->building_count; i++) {
        MapBuilding *b = &g_current_map->buildings[i];
        
        /* Building AABB */
        float b_min_x = b->position.x - b->size.x * 0.5f;
        float b_max_x = b->position.x + b->size.x * 0.5f;
        float b_min_z = b->position.z - b->size.z * 0.5f;
        float b_max_z = b->position.z + b->size.z * 0.5f;
        
        /* Player AABB */
        float p_min_x = pos.x - half_extents.x;
        float p_max_x = pos.x + half_extents.x;
        float p_min_z = pos.z - half_extents.z;
        float p_max_z = pos.z + half_extents.z;
        
        /* Check overlap on X and Z */
        if (p_max_x > b_min_x && p_min_x < b_max_x &&
            p_max_z > b_min_z && p_min_z < b_max_z) {
            
            /* Calculate penetration on each axis */
            float overlap_x = (b_max_x - b_min_x) * 0.5f + half_extents.x - fabsf(pos.x - b->position.x);
            float overlap_z = (b_max_z - b_min_z) * 0.5f + half_extents.z - fabsf(pos.z - b->position.z);
            
            /* Determine which axis has smaller penetration - that's the collision axis */
            if (overlap_x < overlap_z) {
                /* Collision on X axis */
                *penetration = overlap_x;
                if (pos.x < b->position.x) {
                    *normal = (Vector3){-1.0f, 0.0f, 0.0f};  /* Hit from left */
                } else {
                    *normal = (Vector3){1.0f, 0.0f, 0.0f};   /* Hit from right */
                }
            } else {
                /* Collision on Z axis */
                *penetration = overlap_z;
                if (pos.z < b->position.z) {
                    *normal = (Vector3){0.0f, 0.0f, -1.0f};  /* Hit from front */
                } else {
                    *normal = (Vector3){0.0f, 0.0f, 1.0f};   /* Hit from back */
                }
            }
            return true;
        }
    }
    return false;
}

/** Clip velocity - remove component pointing into wall (Half-Life style) */
static Vector3 ClipVelocity(Vector3 vel, Vector3 normal)
{
    float backoff = vel.x * normal.x + vel.z * normal.z;
    
    /* If moving away from wall, don't clip */
    if (backoff > 0.0f) {
        return vel;
    }
    
    backoff *= 1.0f;  /* overbounce - 1.0 for pure sliding */
    
    Vector3 result;
    result.x = vel.x - normal.x * backoff;
    result.y = vel.y;
    result.z = vel.z - normal.z * backoff;
    
    return result;
}

/** Update the bounding box based on player position and current height. */
static void UpdateBoundingBox(Player *player, float current_height)
{
    float half_w = PLAYER_RADIUS;
    player->bounding_box.min = (Vector3){
        player->position.x - half_w,
        player->position.y,
        player->position.z - half_w
    };
    player->bounding_box.max = (Vector3){
        player->position.x + half_w,
        player->position.y + current_height,
        player->position.z + half_w
    };
}

/** Return the current effective height for the player's state. */
static float GetCurrentHeight(const Player *player)
{
    switch (player->state) {
        case PLAYER_CROUCHING:
        case PLAYER_SLIDING:
            return player->crouch_height;
        case PLAYER_PRONE:
            return player->crouch_height * 0.4f;
        default:
            return player->height;
    }
}

/** Determine the wind-drag reduction multiplier for the current stance. */
static float GetWindDragReduction(const Player *player)
{
    switch (player->state) {
        case PLAYER_CROUCHING:  return 1.0f - CROUCH_WIND_REDUCTION;
        case PLAYER_SLIDING:    return 1.0f - SLIDE_WIND_REDUCTION;
        case PLAYER_PRONE:      return 1.0f - PRONE_WIND_REDUCTION;
        default:                return 1.0f;
    }
}

/** Detect if there is a vaultable surface in front of the player. */
static bool DetectVaultable(const Player *player, Vector3 forward)
{
    Vector3 check_pos = Vector3Add(player->position, Vector3Scale(forward, VAULT_DETECT_DIST));
    check_pos.y += VAULT_MAX_HEIGHT * 0.5f;
    Vector3 half = { PLAYER_RADIUS, VAULT_MAX_HEIGHT * 0.5f, PLAYER_RADIUS };

    if (MapCollision(check_pos, half)) {
        /* Check if the space above the obstacle is clear. */
        Vector3 above = check_pos;
        above.y += VAULT_MAX_HEIGHT;
        return !MapCollision(above, half);
    }
    return false;
}

/** Detect if there is a climbable wall in front of the player. */
static bool DetectClimbable(const Player *player, Vector3 forward)
{
    Vector3 check_pos = Vector3Add(player->position, Vector3Scale(forward, CLIMB_DETECT_DIST));
    check_pos.y += player->height * 0.5f;
    Vector3 half = { PLAYER_RADIUS, player->height * 0.5f, PLAYER_RADIUS };
    return MapCollision(check_pos, half);
}

/*---------------------------------------------------------------------------
 * State handlers
 *---------------------------------------------------------------------------*/

static void HandleIdleRunSprint(Player *player, float dt, InputState *input, Vector3 wind)
{
    /* ---- Movement direction from input ---- */
    Vector3 forward = YawToForward(player->rotation);
    Vector3 right   = YawToRight(player->rotation);

    Vector3 move_dir = { 0 };
    move_dir = Vector3Add(move_dir, Vector3Scale(forward, input->move_direction.y));
    move_dir = Vector3Add(move_dir, Vector3Scale(right,   input->move_direction.x));

    float move_len = Vec3Len(move_dir);
    if (move_len > 0.001f) {
        move_dir = Vector3Scale(move_dir, 1.0f / move_len);
    }

    /* ---- Speed calculation ---- */
    float speed = player->move_speed;

    if (player->state == PLAYER_SPRINTING) {
        speed *= player->sprint_multiplier;
    }
    if (player->state == PLAYER_CROUCHING) {
        speed *= player->crouch_multiplier;
    }

    /* ---- Wind influence ---- */
    float wind_strength = Vec3Len(wind);
    if (wind_strength > 0.001f) {
        Vector3 wind_dir = Vector3Scale(wind, 1.0f / wind_strength);
        float facing_dot = Vector3DotProduct(forward, wind_dir);

        /* Headwind: slow down significantly */
        if (facing_dot < -0.5f && wind_strength > WIND_HEADWIND_THRESHOLD) {
            speed *= WIND_HEADWIND_FACTOR;
        }
        /* Tailwind: speed boost */
        else if (facing_dot > 0.5f) {
            speed *= (1.0f + WIND_TAILWIND_BONUS);
        }
    }

    /* ---- Apply horizontal velocity ---- */
    player->velocity.x = move_dir.x * speed;
    player->velocity.z = move_dir.z * speed;

    /* ---- Wind push (disabled) ---- */
    /* Wind push removed - player is immune to wind */

    /* ---- Look / yaw ---- */
    player->rotation += input->look_direction.x;
    if (player->rotation > 360.0f) player->rotation -= 360.0f;
    if (player->rotation < 0.0f)   player->rotation += 360.0f;

    /* ---- State transitions ---- */
    if (move_len < 0.1f) {
        player->state = PLAYER_IDLE;
    } else if (input->sprint_held && !IsExhausted()) {
        player->state = PLAYER_SPRINTING;
    } else if (input->crouch_held) {
        player->state = PLAYER_CROUCHING;
    } else {
        player->state = PLAYER_RUNNING;
    }

    /* Slide: sprint + crouch with tailwind or on downslope */
    if (player->state == PLAYER_SPRINTING && input->crouch) {
        float facing_dot = 0.0f;
        if (wind_strength > 0.001f) {
            Vector3 wind_dir = Vector3Scale(wind, 1.0f / wind_strength);
            facing_dot = Vector3DotProduct(forward, wind_dir);
        }
        bool tailwind   = facing_dot > 0.3f;
        bool on_slope   = player->on_slope && player->slope_normal.y < 0.95f;
        if (tailwind || on_slope) {
            PlayerSlide(player);
        }
    }

    /* Vault detection */
    if (input->jump && move_len > 0.1f && DetectVaultable(player, forward)) {
        player->state = PLAYER_VAULTING;
        s_vault_timer = VAULT_DURATION;
        player->velocity.y = 3.0f;
        return;
    }

    /* Climb detection */
    if (input->jump && DetectClimbable(player, forward) && !player->grounded) {
        player->state = PLAYER_CLIMBING;
        player->velocity.y = 0.0f;
        return;
    }

    /* Jump */
    if (input->jump && player->grounded) {
        PlayerJump(player);
    }

    /* Prone */
    if (input->crouch && input->sprint) {
        /* Prone is triggered by a special combination; spec says Z key.
           We treat "prone" as the dedicated flag if InputState gets one,
           but currently map sprint+crouch as fallback. */
    }
}

static void HandleSliding(Player *player, float dt, Vector3 wind)
{
    s_slide_timer -= dt;

    /* Maintain slide momentum with friction */
    float friction = SLIDE_FRICTION * dt;
    player->velocity.x *= (1.0f - friction);
    player->velocity.z *= (1.0f - friction);

    /* Wind assistance: if wind is in slide direction, maintain speed */
    float wind_strength = Vec3Len(wind);
    if (wind_strength > 0.001f) {
        Vector3 wind_dir = Vector3Scale(wind, 1.0f / wind_strength);
        float slide_len = sqrtf(s_slide_dir.x * s_slide_dir.x + s_slide_dir.z * s_slide_dir.z);
        if (slide_len > 0.001f) {
            Vector3 slide_norm = Vector3Scale(s_slide_dir, 1.0f / slide_len);
            float alignment = Vector3DotProduct(slide_norm, wind_dir);
            if (alignment > 0.3f) {
                float boost = wind_strength * alignment * (1.0f - SLIDE_WIND_REDUCTION) * dt * 0.1f;
                player->velocity.x += s_slide_dir.x * boost;
                player->velocity.z += s_slide_dir.z * boost;
            }
        }
    }

    /* Slide end -> transition to crouch */
    if (s_slide_timer <= 0.0f) {
        player->state = PLAYER_CROUCHING;
    }
}

static void HandleClimbing(Player *player, float dt, InputState *input, Vector3 wind)
{
    /* Vertical movement */
    float climb_input = input->move_direction.y;
    player->velocity = (Vector3){ 0.0f, climb_input * CLIMB_SPEED, 0.0f };

    /* Stamina drain handled externally via UpdateStamina climbing flag */

    /* Wind stability check: strong wind can push player off */
    float wind_strength = Vec3Len(wind);
    float push_force = wind_strength * (1.0f - player->wind_resistance) * (1.0f - player->grip);
    if (push_force > 40.0f) {
        /* Blown off the wall */
        Vector3 forward = YawToForward(player->rotation);
        player->velocity = Vector3Scale(forward, -3.0f);
        player->velocity.y = 1.0f;
        player->state = PLAYER_IDLE;
        DrainStability(30.0f);
        return;
    }

    /* Release from climb */
    if (input->jump) {
        /* Jump off wall */
        Vector3 forward = YawToForward(player->rotation);
        player->velocity = Vector3Scale(forward, -2.0f);
        player->velocity.y = JUMP_FORCE * 0.6f;
        player->state = PLAYER_IDLE;
    }
    if (input->crouch) {
        /* Drop down */
        player->state = PLAYER_IDLE;
    }

    /* Check if we reached the top (no more wall above) */
    Vector3 forward = YawToForward(player->rotation);
    Vector3 check_top = Vector3Add(player->position, Vector3Scale(forward, CLIMB_DETECT_DIST));
    check_top.y += player->height;
    Vector3 half = { PLAYER_RADIUS, 0.2f, PLAYER_RADIUS };
    if (!MapCollision(check_top, half)) {
        /* Mantle over the top */
        player->position = Vector3Add(player->position, Vector3Scale(forward, 0.5f));
        player->position.y += 0.3f;
        player->velocity = (Vector3){ 0 };
        player->state = PLAYER_IDLE;
    }
}

static void HandleVaulting(Player *player, float dt)
{
    s_vault_timer -= dt;

    /* Brief invulnerability to wind is implicit: we don't apply wind during vault */
    Vector3 forward = YawToForward(player->rotation);
    player->velocity.x = forward.x * player->move_speed * player->sprint_multiplier;
    player->velocity.z = forward.z * player->move_speed * player->sprint_multiplier;

    if (s_vault_timer <= 0.0f) {
        player->state = PLAYER_IDLE;
        player->velocity.y = 0.0f;
    }
}

static void HandleProne(Player *player, float dt, InputState *input, Vector3 wind)
{
    /* Very slow movement */
    Vector3 forward = YawToForward(player->rotation);
    Vector3 right   = YawToRight(player->rotation);

    Vector3 move_dir = { 0 };
    move_dir = Vector3Add(move_dir, Vector3Scale(forward, input->move_direction.y));
    move_dir = Vector3Add(move_dir, Vector3Scale(right,   input->move_direction.x));

    float move_len = Vec3Len(move_dir);
    if (move_len > 0.001f) {
        move_dir = Vector3Scale(move_dir, 1.0f / move_len);
    }

    float speed = player->move_speed * PRONE_MOVE_MULT;
    player->velocity.x = move_dir.x * speed;
    player->velocity.z = move_dir.z * speed;

    /* Minimal wind drag (80% reduction) */
    float resist = 1.0f - player->wind_resistance;
    float drag_factor = 1.0f - PRONE_WIND_REDUCTION;
    Vector3 wind_push = Vector3Scale(wind, resist * drag_factor * dt);
    player->velocity.x += wind_push.x;
    player->velocity.z += wind_push.z;

    /* Yaw */
    player->rotation += input->look_direction.x;

    /* Exit prone */
    if (input->crouch) {
        player->state = PLAYER_CROUCHING;
    }
    if (input->jump) {
        player->state = PLAYER_IDLE;
    }
}

static void HandleStumbling(Player *player, float dt, Vector3 wind)
{
    s_stumble_timer -= dt;

    /* Uncontrolled movement in wind direction */
    float wind_strength = Vec3Len(wind);
    if (wind_strength > 0.001f) {
        Vector3 wind_dir = Vector3Scale(wind, 1.0f / wind_strength);
        float push = wind_strength * 0.15f;
        player->velocity.x = wind_dir.x * push;
        player->velocity.z = wind_dir.z * push;
    } else {
        player->velocity.x *= 0.9f;
        player->velocity.z *= 0.9f;
    }

    /* Recovery check */
    if (GetStability() >= STUMBLE_RECOVER_THRESHOLD || s_stumble_timer <= 0.0f) {
        player->state = PLAYER_IDLE;
        s_stumble_timer = 0.0f;
    }
}

/*---------------------------------------------------------------------------
 * Public API
 *---------------------------------------------------------------------------*/

Player InitPlayer(void)
{
    Player p = { 0 };

    p.position          = (Vector3){ 0.0f, 0.0f, 0.0f };
    p.velocity          = (Vector3){ 0.0f, 0.0f, 0.0f };
    p.rotation          = 0.0f;

    p.state             = PLAYER_IDLE;

    p.move_speed        = 5.0f;
    p.sprint_multiplier = 1.8f;
    p.crouch_multiplier = 0.5f;
    p.jump_force        = 8.0f;

    p.height            = 1.8f;
    p.crouch_height     = 0.9f;

    p.grounded          = true;
    p.on_slope          = false;
    p.slope_normal      = (Vector3){ 0.0f, 1.0f, 0.0f };

    p.wind_resistance   = 1.0f;
    p.waterproof        = 0.5f;
    p.shock_absorption  = 0.5f;
    p.grip              = 0.5f;

    UpdateBoundingBox(&p, p.height);

    return p;
}

void UpdatePlayer(Player *player, float dt, InputState *input, Vector3 wind)
{
    if (!player || !input) return;

    /*--- State machine dispatch ---*/
    switch (player->state) {
        case PLAYER_IDLE:
        case PLAYER_RUNNING:
        case PLAYER_SPRINTING:
        case PLAYER_CROUCHING:
            HandleIdleRunSprint(player, dt, input, wind);
            break;

        case PLAYER_SLIDING:
            HandleSliding(player, dt, wind);
            break;

        case PLAYER_CLIMBING:
            HandleClimbing(player, dt, input, wind);
            break;

        case PLAYER_VAULTING:
            HandleVaulting(player, dt);
            break;

        case PLAYER_PRONE:
            HandleProne(player, dt, input, wind);
            break;

        case PLAYER_STUMBLING:
            HandleStumbling(player, dt, wind);
            break;

        /* ZIPLINE, GRAPPLING, RAGDOLL -- handled by their own systems */
        default:
            break;
    }

    /* Prone key (Z mapped externally; we check a combo here) */
    /* Spec says "hit prone key (Z)".  If InputState gains a `prone` field,
       wire it here.  For now we treat crouch while already crouching: */
    if (input->crouch && player->state == PLAYER_CROUCHING) {
        /* Double-tap crouch -> prone as a placeholder for the Z key */
    }

    /*--- Gravity ---*/
    if (!player->grounded && player->state != PLAYER_CLIMBING) {
        player->velocity.y += GRAVITY * dt;
    }

    /*--- Integrate position ---*/
    player->position.x += player->velocity.x * dt;
    player->position.y += player->velocity.y * dt;
    player->position.z += player->velocity.z * dt;

    /*--- Ground check ---*/
    float ground_y = SampleGroundHeight(player->position);
    if (player->position.y <= ground_y) {
        player->position.y = ground_y;
        player->velocity.y = 0.0f;
        player->grounded    = true;

        /* Slope detection */
        float gx = SampleGroundHeight((Vector3){ player->position.x + 0.5f, 0, player->position.z });
        float gz = SampleGroundHeight((Vector3){ player->position.x, 0, player->position.z + 0.5f });
        Vector3 normal = Vector3Normalize((Vector3){
            -(gx - ground_y) / 0.5f,
            1.0f,
            -(gz - ground_y) / 0.5f
        });
        player->slope_normal = normal;
        player->on_slope = (normal.y < 0.97f);
    } else {
        player->grounded = false;
    }

    /*--- Map collision (ClipVelocity sliding - Half-Life style) ---*/
    float current_h = GetCurrentHeight(player);
    Vector3 half = { PLAYER_RADIUS, current_h * 0.5f, PLAYER_RADIUS };
    Vector3 check_pos = player->position;
    check_pos.y += current_h * 0.5f;
    
    Vector3 wall_normal;
    float penetration;
    
    if (FindBuildingCollision(check_pos, half, &wall_normal, &penetration)) {
        /* Apply ClipVelocity to slide along wall */
        player->velocity = ClipVelocity(player->velocity, wall_normal);
        
        /* Push player out of building */
        player->position.x += wall_normal.x * penetration;
        player->position.z += wall_normal.z * penetration;
    }

    /*--- Stumble trigger from stamina system ---*/
    if (IsStumbling() && player->state != PLAYER_STUMBLING) {
        player->state = PLAYER_STUMBLING;
        s_stumble_timer = STUMBLE_DURATION_MIN +
            ((float)GetRandomValue(0, 100) / 100.0f) *
            (STUMBLE_DURATION_MAX - STUMBLE_DURATION_MIN);
    }

    /*--- Update bounding box ---*/
    UpdateBoundingBox(player, current_h);
}

/*---------------------------------------------------------------------------
 * Actions
 *---------------------------------------------------------------------------*/

void PlayerJump(Player *player)
{
    if (!player) return;
    if (!player->grounded) return;

    player->velocity.y = player->jump_force;
    player->grounded   = false;
}

void PlayerCrouch(Player *player)
{
    if (!player) return;

    if (player->state == PLAYER_CROUCHING) {
        player->state = PLAYER_IDLE;
    } else {
        player->state = PLAYER_CROUCHING;
    }
}

void PlayerSlide(Player *player)
{
    if (!player) return;
    if (player->state != PLAYER_SPRINTING && player->state != PLAYER_RUNNING) return;

    player->state = PLAYER_SLIDING;
    s_slide_dir = (Vector3){ player->velocity.x, 0.0f, player->velocity.z };
    s_slide_timer = SLIDE_DURATION_MIN +
        ((float)GetRandomValue(0, 100) / 100.0f) *
        (SLIDE_DURATION_MAX - SLIDE_DURATION_MIN);
}

void PlayerProne(Player *player)
{
    if (!player) return;

    if (player->state == PLAYER_PRONE) {
        player->state = PLAYER_IDLE;
    } else {
        player->state = PLAYER_PRONE;
        player->velocity.x *= 0.3f;
        player->velocity.z *= 0.3f;
    }
}

/*---------------------------------------------------------------------------
 * Queries
 *---------------------------------------------------------------------------*/

Vector3 GetPlayerPosition(const Player *player)
{
    if (!player) return (Vector3){ 0 };
    return player->position;
}

BoundingBox GetPlayerBoundingBox(const Player *player)
{
    if (!player) {
        BoundingBox empty = { 0 };
        return empty;
    }
    return player->bounding_box;
}

/*---------------------------------------------------------------------------
 * Environmental / Upgrade Helpers
 *---------------------------------------------------------------------------*/

void ApplyWindForce(Player *player, Vector3 wind)
{
    if (!player) return;

    float wind_strength = Vec3Len(wind);
    if (wind_strength < 0.001f) return;

    /* Effective resistance factor */
    float resist = 1.0f - player->wind_resistance;

    /* Stance-based drag reduction */
    float drag_reduction = GetWindDragReduction(player);

    /* Facing direction factor: wind hitting from the front has more effect */
    Vector3 forward = YawToForward(player->rotation);
    Vector3 wind_dir = Vector3Scale(wind, 1.0f / wind_strength);
    float facing_dot = Vector3DotProduct(forward, wind_dir);
    float facing_factor = 1.0f + Clampf(-facing_dot, 0.0f, 1.0f) * 0.5f;

    /* Final force */
    Vector3 force = Vector3Scale(wind, resist * drag_reduction * facing_factor);
    player->velocity = Vector3Add(player->velocity, force);
}

void SetPlayerUpgrades(Player *player, float wind_res, float waterproof,
                       float shock, float grip)
{
    if (!player) return;

    player->wind_resistance  = Clampf(wind_res,  0.0f, 1.0f);
    player->waterproof       = Clampf(waterproof, 0.0f, 1.0f);
    player->shock_absorption = Clampf(shock,      0.0f, 1.0f);
    player->grip             = Clampf(grip,       0.0f, 1.0f);
}
