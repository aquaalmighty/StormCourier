/**
 * anchor_system.c - Anchor and tether mechanics for Storm Courier
 *
 * Manages the expendable anchor inventory, placement via raycast,
 * tether activation, and the pull-force calculation that keeps the
 * player anchored during storm gusts.
 */

#include "game/systems/anchor_system.h"
#include "game/world/map.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <string.h>

/*---------------------------------------------------------------------------
 * Constants
 *---------------------------------------------------------------------------*/

#define DEFAULT_MAX_ANCHORS     4
#define DEFAULT_TETHER_LENGTH  15.0f
#define DEFAULT_DEPLOY_SPEED   30.0f
#define DEFAULT_RETRACT_SPEED  10.0f
#define ANCHOR_MAX_RANGE       20.0f
#define TETHER_PULL_STRENGTH   25.0f
#define RAYCAST_STEP            0.5f

/*---------------------------------------------------------------------------
 * External map pointer (set by game loop -- NULL-safe below)
 *---------------------------------------------------------------------------*/

extern GameMap *g_current_map;

/*---------------------------------------------------------------------------
 * Static state
 *---------------------------------------------------------------------------*/

static AnchorState s_state;
static int         s_last_placed_index = -1;

/*---------------------------------------------------------------------------
 * Helpers
 *---------------------------------------------------------------------------*/

/** Simple step-based raycast against map geometry. Returns true on hit
 *  and writes the hit point and approximate surface normal. */
static bool RaycastMap(Vector3 origin, Vector3 dir, float max_dist,
                       Vector3 *out_hit, Vector3 *out_normal)
{
    float step = RAYCAST_STEP;
    Vector3 pos = origin;
    Vector3 probe_half = { 0.1f, 0.1f, 0.1f };

    for (float t = 0.0f; t < max_dist; t += step) {
        pos = Vector3Add(origin, Vector3Scale(dir, t));

        /* Ground plane check */
        float ground_y = 0.0f;
        if (g_current_map) {
            ground_y = GetGroundHeight(g_current_map, (Vector2){ pos.x, pos.z });
        }
        if (pos.y <= ground_y) {
            if (out_hit)    *out_hit    = (Vector3){ pos.x, ground_y, pos.z };
            if (out_normal) *out_normal = (Vector3){ 0.0f, 1.0f, 0.0f };
            return true;
        }

        /* Map geometry check */
        if (g_current_map && CheckMapCollision(g_current_map, pos, probe_half)) {
            if (out_hit) *out_hit = pos;
            /* Approximate normal by probing neighbours */
            if (out_normal) {
                Vector3 nx = { 0.0f, 0.0f, 0.0f };
                float d = 0.2f;
                Vector3 probe_small = { 0.05f, 0.05f, 0.05f };
                if (!CheckMapCollision(g_current_map,
                        (Vector3){ pos.x + d, pos.y, pos.z }, probe_small))
                    nx.x += 1.0f;
                if (!CheckMapCollision(g_current_map,
                        (Vector3){ pos.x - d, pos.y, pos.z }, probe_small))
                    nx.x -= 1.0f;
                if (!CheckMapCollision(g_current_map,
                        (Vector3){ pos.x, pos.y + d, pos.z }, probe_small))
                    nx.y += 1.0f;
                if (!CheckMapCollision(g_current_map,
                        (Vector3){ pos.x, pos.y - d, pos.z }, probe_small))
                    nx.y -= 1.0f;
                if (!CheckMapCollision(g_current_map,
                        (Vector3){ pos.x, pos.y, pos.z + d }, probe_small))
                    nx.z += 1.0f;
                if (!CheckMapCollision(g_current_map,
                        (Vector3){ pos.x, pos.y, pos.z - d }, probe_small))
                    nx.z -= 1.0f;

                float len = sqrtf(nx.x*nx.x + nx.y*nx.y + nx.z*nx.z);
                if (len > 0.001f) {
                    *out_normal = Vector3Scale(nx, 1.0f / len);
                } else {
                    *out_normal = (Vector3){ 0.0f, 1.0f, 0.0f };
                }
            }
            return true;
        }
    }
    return false;
}

/** Find the index of the most recently placed active anchor. */
static int FindLastActiveAnchor(void)
{
    /* Search backward from the last placed index. */
    if (s_last_placed_index >= 0 &&
        s_last_placed_index < ANCHOR_MAX_PLACED &&
        s_state.anchors[s_last_placed_index].active)
    {
        return s_last_placed_index;
    }
    /* Fallback: scan all slots. */
    for (int i = ANCHOR_MAX_PLACED - 1; i >= 0; --i) {
        if (s_state.anchors[i].active) return i;
    }
    return -1;
}

/*---------------------------------------------------------------------------
 * Public API
 *---------------------------------------------------------------------------*/

void InitAnchors(void)
{
    memset(&s_state, 0, sizeof(s_state));

    s_state.max_anchors       = DEFAULT_MAX_ANCHORS;
    s_state.anchors_remaining = DEFAULT_MAX_ANCHORS;
    s_state.tether_active     = false;
    s_state.tether_anchor_index = -1;
    s_state.deploy_speed      = DEFAULT_DEPLOY_SPEED;
    s_state.retract_speed     = DEFAULT_RETRACT_SPEED;

    for (int i = 0; i < ANCHOR_MAX_PLACED; ++i) {
        s_state.anchors[i].active        = false;
        s_state.anchors[i].tether_length = DEFAULT_TETHER_LENGTH;
    }

    s_last_placed_index = -1;
}

int ShootAnchor(Vector3 from, Vector3 dir)
{
    /* Check remaining anchors */
    if (s_state.anchors_remaining <= 0) return -1;

    /* Normalise direction */
    float len = sqrtf(dir.x*dir.x + dir.y*dir.y + dir.z*dir.z);
    if (len < 0.001f) return -1;
    dir = Vector3Scale(dir, 1.0f / len);

    /* Raycast */
    Vector3 hit_point  = { 0 };
    Vector3 hit_normal = { 0 };
    if (!RaycastMap(from, dir, ANCHOR_MAX_RANGE, &hit_point, &hit_normal)) {
        return -1;  /* Nothing hit within range */
    }

    /* Find a free slot */
    int slot = -1;
    for (int i = 0; i < ANCHOR_MAX_PLACED; ++i) {
        if (!s_state.anchors[i].active) {
            slot = i;
            break;
        }
    }
    if (slot < 0) return -1;  /* All slots occupied */

    /* Place anchor */
    s_state.anchors[slot].active         = true;
    s_state.anchors[slot].position       = hit_point;
    s_state.anchors[slot].surface_normal = hit_normal;
    s_state.anchors[slot].tether_length  = DEFAULT_TETHER_LENGTH;

    s_state.anchors_remaining--;
    s_last_placed_index = slot;

    return slot;
}

void RetractAnchor(void)
{
    /* Remove the most recently placed anchor (expendable -- not refunded) */
    int idx = FindLastActiveAnchor();
    if (idx < 0) return;

    /* If this was the tether target, deactivate the tether */
    if (s_state.tether_active && s_state.tether_anchor_index == idx) {
        s_state.tether_active       = false;
        s_state.tether_anchor_index = -1;
    }

    s_state.anchors[idx].active = false;

    /* Update last-placed tracker */
    s_last_placed_index = FindLastActiveAnchor();
}

Vector3 GetTetherForce(Vector3 player_pos)
{
    Vector3 force = { 0.0f, 0.0f, 0.0f };

    if (!s_state.tether_active) return force;

    int idx = s_state.tether_anchor_index;
    if (idx < 0 || idx >= ANCHOR_MAX_PLACED) return force;
    if (!s_state.anchors[idx].active) {
        /* Anchor was removed while tethered -- release */
        s_state.tether_active = false;
        return force;
    }

    Vector3 anchor_pos = s_state.anchors[idx].position;
    Vector3 to_anchor  = Vector3Subtract(anchor_pos, player_pos);
    float   dist       = sqrtf(to_anchor.x*to_anchor.x +
                                to_anchor.y*to_anchor.y +
                                to_anchor.z*to_anchor.z);

    if (dist <= s_state.anchors[idx].tether_length) {
        /* Within slack -- no pull */
        return force;
    }

    /* Pull force: proportional to overshoot, capped */
    float overshoot = dist - s_state.anchors[idx].tether_length;
    float pull_mag  = overshoot * TETHER_PULL_STRENGTH;

    /* Direction toward anchor */
    if (dist > 0.001f) {
        Vector3 dir = Vector3Scale(to_anchor, 1.0f / dist);
        force = Vector3Scale(dir, pull_mag);
    }

    return force;
}

int GetAnchorsRemaining(void)
{
    return s_state.anchors_remaining;
}

void ResetAnchors(int count)
{
    /* Deactivate all placed anchors */
    for (int i = 0; i < ANCHOR_MAX_PLACED; ++i) {
        s_state.anchors[i].active = false;
    }

    s_state.tether_active       = false;
    s_state.tether_anchor_index = -1;
    s_state.anchors_remaining   = count;
    s_state.max_anchors         = count;
    s_last_placed_index         = -1;
}

/*---------------------------------------------------------------------------
 * Tether activation / deactivation (not declared in header -- add if needed,
 * or call from game logic that knows the anchor index)
 *---------------------------------------------------------------------------*/

void ActivateTether(int anchor_index)
{
    if (anchor_index < 0 || anchor_index >= ANCHOR_MAX_PLACED) return;
    if (!s_state.anchors[anchor_index].active) return;

    s_state.tether_active       = true;
    s_state.tether_anchor_index = anchor_index;
}

void DeactivateTether(void)
{
    s_state.tether_active       = false;
    s_state.tether_anchor_index = -1;
}
