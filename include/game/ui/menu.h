/**
 * menu.h - Menu system for Storm Courier
 *
 * Provides a screen-based menu flow covering the main title, mission
 * select, loadout, upgrade shop, pause overlay, and post-mission
 * results screen.
 */
#pragma once

#include <stdbool.h>

/* Forward declaration -- full definition lives in engine/input_manager.h */
typedef struct InputState InputState;

/*---------------------------------------------------------------------------
 * Menu Screen
 *---------------------------------------------------------------------------*/

typedef enum MenuScreen {
    MENU_MAIN,
    MENU_MISSION_SELECT,
    MENU_LOADOUT,
    MENU_UPGRADE_SHOP,
    MENU_PAUSE,
    MENU_RESULTS
} MenuScreen;

/*---------------------------------------------------------------------------
 * Menu Item
 *---------------------------------------------------------------------------*/

#define MENU_ITEM_TEXT_LEN  64
#define MENU_MAX_ITEMS      16

typedef struct MenuItem {
    char    text[MENU_ITEM_TEXT_LEN];
    bool    selected;
    bool    enabled;
} MenuItem;

/*---------------------------------------------------------------------------
 * Menu State
 *---------------------------------------------------------------------------*/

typedef struct MenuState {
    MenuScreen  current_screen;
    MenuItem    items[MENU_MAX_ITEMS];
    int         item_count;
    int         selected_index;

    /* Context carried between screens */
    int         mission_id;

    /* Results screen data */
    float       result_time;            /* Seconds taken to complete         */
    float       result_condition;       /* Final package condition (0 - 1)   */
    int         result_payout;          /* Currency earned                   */
} MenuState;

/*---------------------------------------------------------------------------
 * Functions
 *---------------------------------------------------------------------------*/

/**
 * Initialise the menu system and set the starting screen to MENU_MAIN.
 */
void InitMenu(MenuState *menu);

/**
 * Process menu input for the current frame (navigation, selection).
 *
 * @param menu   Menu state.
 * @param input  Current frame input.
 */
void UpdateMenu(MenuState *menu, InputState *input);

/**
 * Render the active menu screen.
 *
 * @param menu  Menu state to draw.
 */
void DrawMenu(const MenuState *menu);

/**
 * Switch to a specific menu screen, rebuilding the item list.
 *
 * @param menu    Menu state.
 * @param screen  Target screen.
 */
void SetMenuScreen(MenuState *menu, MenuScreen screen);

/**
 * Return the mission ID currently highlighted on the mission-select screen.
 */
int GetSelectedMission(const MenuState *menu);

/**
 * Return a numeric action code representing the user's last confirmed
 * menu action (e.g. start game, open shop, resume, quit).
 * Returns 0 when no action has been committed this frame.
 *
 * @param menu  Menu state.
 */
int GetMenuAction(const MenuState *menu);
