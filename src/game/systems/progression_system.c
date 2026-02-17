/**
 * progression_system.c - Upgrades and progression for Storm Courier
 */

#include "game/systems/progression_system.h"
#include <string.h>

/*---------------------------------------------------------------------------
 * Upgrade tier tables
 *---------------------------------------------------------------------------*/

static const SuitUpgrade suit_upgrades[5] = {
    /* Level 0 - base */
    { 0.0f,  0.0f,  0.0f,  0.0f,  0    },
    /* Level 1 */
    { 0.1f,  0.1f,  0.05f, 0.05f, 200  },
    /* Level 2 */
    { 0.2f,  0.2f,  0.1f,  0.1f,  400  },
    /* Level 3 */
    { 0.35f, 0.35f, 0.2f,  0.2f,  700  },
    /* Level 4 */
    { 0.5f,  0.5f,  0.3f,  0.35f, 1200 },
};

static const AnchorUpgrade anchor_upgrades[5] = {
    /* Level 0 - base */
    { 0.0f, 0.0f, 0.0f, 0.0f, 0    },
    /* Level 1 */
    { 0.2f, 2.0f, 0.0f, 0.2f, 250  },
    /* Level 2 */
    { 0.4f, 4.0f, 1.0f, 0.4f, 500  },
    /* Level 3 */
    { 0.6f, 6.0f, 1.0f, 0.6f, 800  },
    /* Level 4 */
    { 1.0f, 10.0f,2.0f, 1.0f, 1500 },
};

static const int tool_costs[PROGRESSION_TOOL_COUNT] = {
    300,    /* TOOL_WIND_SHIELD  */
    250,    /* TOOL_TEMP_COVER   */
    150,    /* TOOL_WIND_METER   */
    500,    /* TOOL_STORM_RADAR  */
};

/* Movement upgrade tables - 10 tiers for speed and jump */
static const MovementUpgrade speed_upgrades[11] = {
    {0.0f, 0},      /* Level 0 - base */
    {0.1f, 100},    /* Level 1 */
    {0.2f, 150},    /* Level 2 */
    {0.3f, 225},    /* Level 3 */
    {0.4f, 340},    /* Level 4 */
    {0.5f, 500},    /* Level 5 */
    {0.6f, 700},    /* Level 6 */
    {0.7f, 950},    /* Level 7 */
    {0.8f, 1250},   /* Level 8 */
    {0.9f, 1600},   /* Level 9 */
    {1.0f, 2000},   /* Level 10 */
};

static const MovementUpgrade jump_upgrades[11] = {
    {0.0f, 0},      /* Level 0 - base */
    {0.1f, 100},    /* Level 1 */
    {0.2f, 150},    /* Level 2 */
    {0.3f, 225},    /* Level 3 */
    {0.4f, 340},    /* Level 4 */
    {0.5f, 500},    /* Level 5 */
    {0.6f, 700},    /* Level 6 */
    {0.7f, 950},    /* Level 7 */
    {0.8f, 1250},   /* Level 8 */
    {0.9f, 1600},   /* Level 9 */
    {1.0f, 2000},   /* Level 10 */
};

/*---------------------------------------------------------------------------
 * Public API
 *---------------------------------------------------------------------------*/

void InitProgression(ProgressionState *state)
{
    memset(state, 0, sizeof(*state));
    state->suit_level   = 0;
    state->anchor_level = 0;
    state->currency     = 100;
    state->reputation   = 0;
}

SuitUpgrade GetSuitUpgrade(int level)
{
    if (level < 0) level = 0;
    if (level > PROGRESSION_MAX_SUIT_LEVEL) level = PROGRESSION_MAX_SUIT_LEVEL;
    return suit_upgrades[level];
}

AnchorUpgrade GetAnchorUpgrade(int level)
{
    if (level < 0) level = 0;
    if (level > PROGRESSION_MAX_ANCHOR_LEVEL) level = PROGRESSION_MAX_ANCHOR_LEVEL;
    return anchor_upgrades[level];
}

bool PurchaseSuitUpgrade(ProgressionState *state)
{
    if (state->suit_level >= PROGRESSION_MAX_SUIT_LEVEL) return false;
    int next_level = state->suit_level + 1;
    int cost = suit_upgrades[next_level].cost;
    if (state->currency < cost) return false;
    state->currency -= cost;
    state->suit_level = next_level;
    return true;
}

bool PurchaseAnchorUpgrade(ProgressionState *state)
{
    if (state->anchor_level >= PROGRESSION_MAX_ANCHOR_LEVEL) return false;
    int next_level = state->anchor_level + 1;
    int cost = anchor_upgrades[next_level].cost;
    if (state->currency < cost) return false;
    state->currency -= cost;
    state->anchor_level = next_level;
    return true;
}

bool PurchaseTool(ProgressionState *state, ToolType tool)
{
    if (tool < 0 || tool >= PROGRESSION_TOOL_COUNT) return false;
    if (state->tools_owned[tool]) return false;
    int cost = tool_costs[tool];
    if (state->currency < cost) return false;
    state->currency -= cost;
    state->tools_owned[tool] = true;
    return true;
}

bool CanAfford(const ProgressionState *state, int cost)
{
    return state->currency >= cost;
}

CurrentBonuses GetCurrentBonuses(const ProgressionState *state)
{
    CurrentBonuses b;
    memset(&b, 0, sizeof(b));

    SuitUpgrade   su = GetSuitUpgrade(state->suit_level);
    AnchorUpgrade au = GetAnchorUpgrade(state->anchor_level);

    b.wind_resistance  = su.wind_resistance_bonus;
    b.waterproof       = su.waterproof_bonus;
    b.shock_absorption = su.shock_absorption_bonus;
    b.grip             = su.grip_bonus;

    b.deploy_speed  = au.deploy_speed_bonus;
    b.tether_length = au.tether_length_bonus;
    b.max_anchors   = au.max_anchor_bonus;
    b.retract_speed = au.retract_speed_bonus;

    b.has_wind_shield  = state->tools_owned[TOOL_WIND_SHIELD];
    b.has_temp_cover   = state->tools_owned[TOOL_TEMP_COVER];
    b.has_wind_meter   = state->tools_owned[TOOL_WIND_METER];
    b.has_storm_radar  = state->tools_owned[TOOL_STORM_RADAR];

    return b;
}

MovementUpgrade GetMovementUpgrade(MovementUpgradeType type, int level)
{
    MovementUpgrade empty = {0.0f, 0};
    if (level < 0) level = 0;
    if (level > 10) level = 10;
    
    switch (type) {
        case MOVE_SPEED: return speed_upgrades[level];
        case MOVE_JUMP:  return jump_upgrades[level];
        default:         return empty;
    }
}

bool PurchaseMovementUpgrade(ProgressionState *state, MovementUpgradeType type)
{
    if (type < 0 || type >= MOVE_MAX) return false;
    
    int current_level = state->move_levels[type];
    if (current_level >= 10) return false;
    
    int next_level = current_level + 1;
    MovementUpgrade upg = GetMovementUpgrade(type, next_level);
    
    if (state->currency < upg.cost) return false;
    
    state->currency -= upg.cost;
    state->move_levels[type] = next_level;
    return true;
}

float GetMovementBonus(const ProgressionState *state, MovementUpgradeType type)
{
    if (type < 0 || type >= MOVE_MAX) return 0.0f;
    int level = state->move_levels[type];
    return GetMovementUpgrade(type, level).bonus;
}
