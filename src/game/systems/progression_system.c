/**
 * progression_system.c - Upgrade shop and player progression
 *
 * Tracks currency, courier rank, and purchased upgrades across three
 * categories: storm suit, anchor gear, and field tools.  Each category
 * has tiered levels with cumulative stat bonuses.
 */

#include "game/systems/progression_system.h"

#include <string.h>

/*---------------------------------------------------------------------------
 * Constants
 *---------------------------------------------------------------------------*/

#define MAX_SUIT_LEVEL      4
#define MAX_ANCHOR_LEVEL    4
#define MAX_TOOLS           4
#define MAX_UPGRADE_LEVEL   5       /* Levels 0 - 4 per generic slot       */

/*---------------------------------------------------------------------------
 * Tool Types
 *---------------------------------------------------------------------------*/

typedef enum ToolType {
    TOOL_WIND_SHIELD,
    TOOL_TEMP_COVER,
    TOOL_WIND_METER,
    TOOL_STORM_RADAR,
    TOOL_COUNT
} ToolType;

/*---------------------------------------------------------------------------
 * Suit Upgrade Tier
 *---------------------------------------------------------------------------*/

typedef struct SuitTier {
    float   wind_res;
    float   waterproof;
    float   shock;
    float   grip;
    int     cost;
} SuitTier;

static const SuitTier suit_upgrades[5] = {
    /* Level 0 */ { 0.0f, 0.0f, 0.0f,  0.0f,    0 },
    /* Level 1 */ { 0.1f, 0.0f, 0.0f,  0.0f,  200 },
    /* Level 2 */ { 0.2f, 0.1f, 0.0f,  0.0f,  400 },
    /* Level 3 */ { 0.3f, 0.2f, 0.15f, 0.0f,  700 },
    /* Level 4 */ { 0.4f, 0.3f, 0.25f, 0.2f, 1000 }
};

/*---------------------------------------------------------------------------
 * Anchor Upgrade Tier
 *---------------------------------------------------------------------------*/

typedef struct AnchorTier {
    float   deploy_speed;
    float   tether_length;
    int     extra_anchors;
    float   retract_speed;
    int     cost;
} AnchorTier;

static const AnchorTier anchor_upgrades[5] = {
    /* Level 0 */ { 0.0f, 0.0f, 0, 0.0f,   0 },
    /* Level 1 */ { 0.2f, 0.0f, 0, 0.0f, 150 },
    /* Level 2 */ { 0.4f, 3.0f, 0, 0.0f, 350 },
    /* Level 3 */ { 0.6f, 5.0f, 1, 0.0f, 600 },
    /* Level 4 */ { 0.8f, 8.0f, 2, 5.0f, 900 }
};

/*---------------------------------------------------------------------------
 * Tool Definition
 *---------------------------------------------------------------------------*/

typedef struct ToolDef {
    ToolType    type;
    const char *name;
    int         cost;
} ToolDef;

static const ToolDef tool_defs[TOOL_COUNT] = {
    { TOOL_WIND_SHIELD, "Wind Shield",  300 },
    { TOOL_TEMP_COVER,  "Temp Cover",   250 },
    { TOOL_WIND_METER,  "Wind Meter",   150 },
    { TOOL_STORM_RADAR, "Storm Radar",  500 }
};

/*---------------------------------------------------------------------------
 * Internal Progression State
 *---------------------------------------------------------------------------*/

typedef struct InternalProgression {
    ProgressionState    pub;            /* Public-facing state                */
    int                 suit_level;     /* 0 - MAX_SUIT_LEVEL                */
    int                 anchor_level;   /* 0 - MAX_ANCHOR_LEVEL              */
    bool                tools_owned[TOOL_COUNT];
} InternalProgression;

static InternalProgression prog;

/*---------------------------------------------------------------------------
 * Generic upgrade cost table per slot (maps UpgradeSlot to a flat
 * cost-per-level array).  This is queried by GetUpgradeCost().
 * Costs increase per level: 150, 300, 500, 750, 1000.
 *---------------------------------------------------------------------------*/

static const int generic_costs[MAX_UPGRADE_LEVEL] = {
    150, 300, 500, 750, 1000
};

/*---------------------------------------------------------------------------
 * Helper: Can we afford a given cost?
 *---------------------------------------------------------------------------*/

static bool CanAfford(int cost)
{
    return prog.pub.currency >= cost;
}

/*---------------------------------------------------------------------------
 * Public API
 *---------------------------------------------------------------------------*/

void InitProgression(void)
{
    memset(&prog, 0, sizeof(prog));
    prog.pub.currency           = 100;  /* Starting currency (same as mission) */
    prog.pub.missions_completed = 0;
    prog.pub.courier_rank       = 1;
    prog.suit_level             = 0;
    prog.anchor_level           = 0;

    for (int i = 0; i < UPGRADE_COUNT; i++)
        prog.pub.upgrade_levels[i] = 0;

    for (int i = 0; i < TOOL_COUNT; i++)
        prog.tools_owned[i] = false;
}

/* -----------------------------------------------------------------------
 * Currency
 * -----------------------------------------------------------------------*/

void AddCurrency(int amount)
{
    prog.pub.currency += amount;
}

int GetCurrency(void)
{
    return prog.pub.currency;
}

/* -----------------------------------------------------------------------
 * Suit Upgrade
 * -----------------------------------------------------------------------*/

static bool PurchaseSuitUpgrade(void)
{
    if (prog.suit_level >= MAX_SUIT_LEVEL) return false;

    int next = prog.suit_level + 1;
    int cost = suit_upgrades[next].cost;

    if (!CanAfford(cost)) return false;

    prog.pub.currency -= cost;
    prog.suit_level = next;

    /* Mirror into the public slot array */
    prog.pub.upgrade_levels[UPGRADE_WIND_RESISTANCE] = next;
    prog.pub.upgrade_levels[UPGRADE_WATERPROOFING]   = next;
    prog.pub.upgrade_levels[UPGRADE_SHOCK_ABSORPTION]= next;
    prog.pub.upgrade_levels[UPGRADE_GRIP]            = next;
    return true;
}

/* -----------------------------------------------------------------------
 * Anchor Upgrade
 * -----------------------------------------------------------------------*/

static bool PurchaseAnchorUpgrade(void)
{
    if (prog.anchor_level >= MAX_ANCHOR_LEVEL) return false;

    int next = prog.anchor_level + 1;
    int cost = anchor_upgrades[next].cost;

    if (!CanAfford(cost)) return false;

    prog.pub.currency -= cost;
    prog.anchor_level = next;

    prog.pub.upgrade_levels[UPGRADE_ANCHOR_COUNT] = next;
    return true;
}

/* -----------------------------------------------------------------------
 * Tool Purchase
 * -----------------------------------------------------------------------*/

static bool PurchaseTool(ToolType tool)
{
    if (tool < 0 || tool >= TOOL_COUNT) return false;
    if (prog.tools_owned[tool]) return false;

    int cost = tool_defs[tool].cost;
    if (!CanAfford(cost)) return false;

    prog.pub.currency -= cost;
    prog.tools_owned[tool] = true;
    return true;
}

/* -----------------------------------------------------------------------
 * PurchaseUpgrade - unified purchase entry point
 *
 * Maps UpgradeSlot to the correct internal purchase path.
 * Suit stats (WIND_RESISTANCE through GRIP) are tied to the suit tier.
 * ANCHOR_COUNT is tied to the anchor tier.
 * STAMINA uses the generic cost table.
 * -----------------------------------------------------------------------*/

bool PurchaseUpgrade(UpgradeSlot slot)
{
    switch (slot) {
        case UPGRADE_WIND_RESISTANCE:
        case UPGRADE_WATERPROOFING:
        case UPGRADE_SHOCK_ABSORPTION:
        case UPGRADE_GRIP:
            return PurchaseSuitUpgrade();

        case UPGRADE_ANCHOR_COUNT:
            return PurchaseAnchorUpgrade();

        case UPGRADE_STAMINA: {
            int level = prog.pub.upgrade_levels[UPGRADE_STAMINA];
            if (level >= MAX_UPGRADE_LEVEL) return false;
            int cost = generic_costs[level];
            if (!CanAfford(cost)) return false;
            prog.pub.currency -= cost;
            prog.pub.upgrade_levels[UPGRADE_STAMINA]++;
            return true;
        }

        default:
            return false;
    }
}

/* -----------------------------------------------------------------------
 * GetUpgradeCost
 * -----------------------------------------------------------------------*/

int GetUpgradeCost(UpgradeSlot slot)
{
    switch (slot) {
        case UPGRADE_WIND_RESISTANCE:
        case UPGRADE_WATERPROOFING:
        case UPGRADE_SHOCK_ABSORPTION:
        case UPGRADE_GRIP: {
            int next = prog.suit_level + 1;
            if (next > MAX_SUIT_LEVEL) return -1;
            return suit_upgrades[next].cost;
        }

        case UPGRADE_ANCHOR_COUNT: {
            int next = prog.anchor_level + 1;
            if (next > MAX_ANCHOR_LEVEL) return -1;
            return anchor_upgrades[next].cost;
        }

        case UPGRADE_STAMINA: {
            int level = prog.pub.upgrade_levels[UPGRADE_STAMINA];
            if (level >= MAX_UPGRADE_LEVEL) return -1;
            return generic_costs[level];
        }

        default:
            return -1;
    }
}

/* -----------------------------------------------------------------------
 * GetUpgradeLevel / GetCourierRank
 * -----------------------------------------------------------------------*/

int GetUpgradeLevel(UpgradeSlot slot)
{
    if (slot < 0 || slot >= UPGRADE_COUNT) return 0;
    return prog.pub.upgrade_levels[slot];
}

int GetCourierRank(void)
{
    return prog.pub.courier_rank;
}

/* -----------------------------------------------------------------------
 * RecordMissionComplete
 * -----------------------------------------------------------------------*/

void RecordMissionComplete(void)
{
    prog.pub.missions_completed++;

    /* Rank up every 5 completed missions */
    prog.pub.courier_rank = 1 + prog.pub.missions_completed / 5;
}

/* -----------------------------------------------------------------------
 * GetCurrentBonuses - aggregate bonuses from current suit tier
 *
 * Returns the four suit stats that should be applied to the player
 * via SetPlayerUpgrades().
 * -----------------------------------------------------------------------*/

void GetCurrentBonuses(float *out_wind_res, float *out_waterproof,
                       float *out_shock, float *out_grip)
{
    const SuitTier *tier = &suit_upgrades[prog.suit_level];
    if (out_wind_res)  *out_wind_res  = tier->wind_res;
    if (out_waterproof)*out_waterproof = tier->waterproof;
    if (out_shock)     *out_shock      = tier->shock;
    if (out_grip)      *out_grip       = tier->grip;
}

/* -----------------------------------------------------------------------
 * GetAnchorBonuses - aggregate bonuses from current anchor tier
 * -----------------------------------------------------------------------*/

void GetAnchorBonuses(float *out_deploy_speed, float *out_tether_length,
                      int *out_extra_anchors, float *out_retract_speed)
{
    const AnchorTier *tier = &anchor_upgrades[prog.anchor_level];
    if (out_deploy_speed)  *out_deploy_speed  = tier->deploy_speed;
    if (out_tether_length) *out_tether_length = tier->tether_length;
    if (out_extra_anchors) *out_extra_anchors = tier->extra_anchors;
    if (out_retract_speed) *out_retract_speed = tier->retract_speed;
}

/* -----------------------------------------------------------------------
 * Tool queries
 * -----------------------------------------------------------------------*/

bool HasTool(int tool_index)
{
    if (tool_index < 0 || tool_index >= TOOL_COUNT) return false;
    return prog.tools_owned[tool_index];
}

bool BuyTool(int tool_index)
{
    if (tool_index < 0 || tool_index >= TOOL_COUNT) return false;
    return PurchaseTool((ToolType)tool_index);
}

int GetToolCost(int tool_index)
{
    if (tool_index < 0 || tool_index >= TOOL_COUNT) return -1;
    return tool_defs[tool_index].cost;
}

const char *GetToolName(int tool_index)
{
    if (tool_index < 0 || tool_index >= TOOL_COUNT) return "Unknown";
    return tool_defs[tool_index].name;
}

int GetToolCount(void)
{
    return TOOL_COUNT;
}

int GetSuitLevel(void)
{
    return prog.suit_level;
}

int GetAnchorUpgradeLevel(void)
{
    return prog.anchor_level;
}
