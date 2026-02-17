/**
 * progression_system.h - Upgrades and progression for Storm Courier
 *
 * Manages suit upgrades, anchor upgrades, purchasable tools, and the
 * player's currency / reputation balances.  Each upgrade tier is a
 * fixed stat block that can be queried by level.
 */
#pragma once

#include <stdbool.h>

/*---------------------------------------------------------------------------
 * Constants
 *---------------------------------------------------------------------------*/

#define PROGRESSION_MAX_SUIT_LEVEL    10
#define PROGRESSION_MAX_ANCHOR_LEVEL 4
#define PROGRESSION_TOOL_COUNT        4

/*---------------------------------------------------------------------------
 * Movement Upgrade Types
 *---------------------------------------------------------------------------*/

typedef enum MovementUpgradeType {
    MOVE_SPEED,
    MOVE_JUMP,
    MOVE_MAX
} MovementUpgradeType;

/*---------------------------------------------------------------------------
 * Upgrade Category
 *---------------------------------------------------------------------------*/

typedef enum UpgradeCategory {
    UPGRADE_SUIT,
    UPGRADE_ANCHOR,
    UPGRADE_TOOL
} UpgradeCategory;

/*---------------------------------------------------------------------------
 * Suit Upgrade
 *---------------------------------------------------------------------------*/

typedef struct SuitUpgrade {
    float   wind_resistance_bonus;
    float   waterproof_bonus;
    float   shock_absorption_bonus;
    float   grip_bonus;
    int     cost;
} SuitUpgrade;

/*---------------------------------------------------------------------------
 * Anchor Upgrade
 *---------------------------------------------------------------------------*/

typedef struct AnchorUpgrade {
    float   deploy_speed_bonus;
    float   tether_length_bonus;
    float   max_anchor_bonus;
    float   retract_speed_bonus;
    int     cost;
} AnchorUpgrade;

/*---------------------------------------------------------------------------
 * Tool Type
 *---------------------------------------------------------------------------*/

typedef enum ToolType {
    TOOL_WIND_SHIELD,
    TOOL_TEMP_COVER,
    TOOL_WIND_METER,
    TOOL_STORM_RADAR
} ToolType;

/*---------------------------------------------------------------------------
 * Aggregate Bonuses
 *
 * Snapshot of all active bonuses derived from the current upgrade levels
 * and equipped tools.  Returned by GetCurrentBonuses().
 *---------------------------------------------------------------------------*/

typedef struct CurrentBonuses {
    /* Suit */
    float   wind_resistance;
    float   waterproof;
    float   shock_absorption;
    float   grip;

    /* Anchor */
    float   deploy_speed;
    float   tether_length;
    float   max_anchors;
    float   retract_speed;

    /* Tools (true if owned) */
    bool    has_wind_shield;
    bool    has_temp_cover;
    bool    has_wind_meter;
    bool    has_storm_radar;
} CurrentBonuses;

/*---------------------------------------------------------------------------
 * Movement Upgrade
 *---------------------------------------------------------------------------*/

typedef struct MovementUpgrade {
    float   bonus;     /* Stat multiplier (e.g., 1.0 = +100%) */
    int     cost;      /* Price for this tier */
} MovementUpgrade;

/*---------------------------------------------------------------------------
 * Progression State
 *---------------------------------------------------------------------------*/

typedef struct ProgressionState {
    int     suit_level;                         /* 0 .. PROGRESSION_MAX_SUIT_LEVEL   */
    int     anchor_level;                       /* 0 .. PROGRESSION_MAX_ANCHOR_LEVEL */
    int     move_levels[MOVE_MAX];              /* Movement upgrade levels           */
    bool    tools_owned[PROGRESSION_TOOL_COUNT]; /* Indexed by ToolType              */
    int     currency;
    int     reputation;
} ProgressionState;

/*---------------------------------------------------------------------------
 * Functions
 *---------------------------------------------------------------------------*/

/**
 * Initialise the progression system to baseline values (level 0, no tools).
 */
void InitProgression(ProgressionState *state);

/**
 * Return the stat block for a given suit upgrade level.
 *
 * @param level  Upgrade tier (0 = base, up to PROGRESSION_MAX_SUIT_LEVEL).
 */
SuitUpgrade GetSuitUpgrade(int level);

/**
 * Return the stat block for a given anchor upgrade level.
 *
 * @param level  Upgrade tier (0 = base, up to PROGRESSION_MAX_ANCHOR_LEVEL).
 */
AnchorUpgrade GetAnchorUpgrade(int level);

/**
 * Purchase the next suit upgrade level if affordable.
 *
 * @param state  Progression state.
 * @return       True if the purchase succeeded.
 */
bool PurchaseSuitUpgrade(ProgressionState *state);

/**
 * Purchase the next anchor upgrade level if affordable.
 *
 * @param state  Progression state.
 * @return       True if the purchase succeeded.
 */
bool PurchaseAnchorUpgrade(ProgressionState *state);

/**
 * Purchase a tool if not already owned and affordable.
 *
 * @param state  Progression state.
 * @param tool   Tool to purchase.
 * @return       True if the purchase succeeded.
 */
bool PurchaseTool(ProgressionState *state, ToolType tool);

/**
 * Check whether the player can afford a given cost.
 *
 * @param state  Progression state.
 * @param cost   Price to check against.
 * @return       True if currency >= cost.
 */
bool CanAfford(const ProgressionState *state, int cost);

/**
 * Compute the aggregate bonuses from the player's current upgrade levels
 * and owned tools.
 *
 * @param state  Progression state.
 * @return       Snapshot of all active bonuses.
 */
CurrentBonuses GetCurrentBonuses(const ProgressionState *state);

/**
 * Get movement upgrade info for a specific type and level.
 */
MovementUpgrade GetMovementUpgrade(MovementUpgradeType type, int level);

/**
 * Purchase movement upgrade if affordable.
 */
bool PurchaseMovementUpgrade(ProgressionState *state, MovementUpgradeType type);

/**
 * Get current movement bonus for a type.
 */
float GetMovementBonus(const ProgressionState *state, MovementUpgradeType type);
