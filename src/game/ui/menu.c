/**
 * menu.c - Menu system for Storm Courier
 */

#include "game/ui/menu.h"
#include "engine/input_manager.h"
#include "raylib.h"
#include <string.h>
#include <stdio.h>

/* Action codes matching main.c defines */
#define ACTION_NONE            0
#define ACTION_START_MISSION   1
#define ACTION_RESUME          2
#define ACTION_RESTART         3
#define ACTION_UPGRADE_SHOP    4
#define ACTION_MAIN_MENU       5
#define ACTION_QUIT            6

static int s_last_action = ACTION_NONE;

static void AddItem(MenuState *menu, const char *text, bool enabled)
{
    if (menu->item_count >= MENU_MAX_ITEMS) return;
    MenuItem *it = &menu->items[menu->item_count++];
    strncpy(it->text, text, MENU_ITEM_TEXT_LEN - 1);
    it->enabled  = enabled;
    it->selected = false;
}

void InitMenu(MenuState *menu)
{
    memset(menu, 0, sizeof(*menu));
    s_last_action = ACTION_NONE;
    SetMenuScreen(menu, MENU_MAIN);
}

void SetMenuScreen(MenuState *menu, MenuScreen screen)
{
    menu->current_screen = screen;
    menu->item_count     = 0;
    menu->selected_index = 0;
    s_last_action        = ACTION_NONE;

    switch (screen) {
    case MENU_MAIN:
        AddItem(menu, "New Game",  true);
        AddItem(menu, "Continue",  true);
        AddItem(menu, "Quit",      true);
        break;
    case MENU_MISSION_SELECT:
        AddItem(menu, "Mission 1 - Standard",    true);
        AddItem(menu, "Mission 2 - Medical",     true);
        AddItem(menu, "Mission 3 - Fragile Art", true);
        AddItem(menu, "Mission 4 - Hazmat",      true);
        AddItem(menu, "Mission 5 - Oversized",   true);
        AddItem(menu, "Back",                    true);
        break;
    case MENU_LOADOUT:
        AddItem(menu, "Deploy", true);
        AddItem(menu, "Back",   true);
        break;
    case MENU_UPGRADE_SHOP:
        AddItem(menu, "Suit Upgrade",   true);
        AddItem(menu, "Anchor Upgrade", true);
        AddItem(menu, "Wind Shield",    true);
        AddItem(menu, "Temp Cover",     true);
        AddItem(menu, "Wind Meter",     true);
        AddItem(menu, "Storm Radar",    true);
        AddItem(menu, "Back",           true);
        break;
    case MENU_PAUSE:
        AddItem(menu, "Resume",       true);
        AddItem(menu, "Restart",      true);
        AddItem(menu, "Upgrade Shop", true);
        AddItem(menu, "Quit to Menu", true);
        break;
    case MENU_RESULTS:
        AddItem(menu, "Continue",  true);
        AddItem(menu, "Main Menu", true);
        break;
    }

    if (menu->item_count > 0) menu->items[0].selected = true;
}

void UpdateMenu(MenuState *menu, InputState *input)
{
    s_last_action = ACTION_NONE;
    if (menu->item_count == 0) return;

    bool nav_up  = IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP);
    bool nav_dn  = IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN);
    bool confirm = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_E) || IsKeyPressed(KEY_SPACE);
    bool back    = IsKeyPressed(KEY_ESCAPE);

    if (input) {
        if (input->interact) confirm = true;
        if (input->pause)    back    = true;
    }

    if (nav_up) {
        menu->items[menu->selected_index].selected = false;
        menu->selected_index--;
        if (menu->selected_index < 0) menu->selected_index = menu->item_count - 1;
        menu->items[menu->selected_index].selected = true;
    }
    if (nav_dn) {
        menu->items[menu->selected_index].selected = false;
        menu->selected_index++;
        if (menu->selected_index >= menu->item_count) menu->selected_index = 0;
        menu->items[menu->selected_index].selected = true;
    }

    if (confirm && menu->items[menu->selected_index].enabled) {
        int sel = menu->selected_index;
        switch (menu->current_screen) {
        case MENU_MAIN:
            if (sel == 0 || sel == 1) SetMenuScreen(menu, MENU_MISSION_SELECT);
            else if (sel == 2)        s_last_action = ACTION_QUIT;
            break;
        case MENU_MISSION_SELECT:
            if (sel < menu->item_count - 1) {
                menu->mission_id = sel;
                s_last_action    = ACTION_START_MISSION;
            } else {
                SetMenuScreen(menu, MENU_MAIN);
            }
            break;
        case MENU_LOADOUT:
            if (sel == 0) s_last_action = ACTION_START_MISSION;
            else          SetMenuScreen(menu, MENU_MISSION_SELECT);
            break;
        case MENU_UPGRADE_SHOP:
            if (sel == menu->item_count - 1) s_last_action = ACTION_MAIN_MENU;
            break;
        case MENU_PAUSE:
            if      (sel == 0) s_last_action = ACTION_RESUME;
            else if (sel == 1) s_last_action = ACTION_RESTART;
            else if (sel == 2) s_last_action = ACTION_UPGRADE_SHOP;
            else if (sel == 3) s_last_action = ACTION_MAIN_MENU;
            break;
        case MENU_RESULTS:
            s_last_action = ACTION_MAIN_MENU;
            break;
        }
    }

    if (back) {
        switch (menu->current_screen) {
        case MENU_MISSION_SELECT:
        case MENU_LOADOUT:
            SetMenuScreen(menu, MENU_MAIN);
            break;
        case MENU_UPGRADE_SHOP:
            s_last_action = ACTION_MAIN_MENU;
            break;
        case MENU_PAUSE:
            s_last_action = ACTION_RESUME;
            break;
        default:
            break;
        }
    }
}

void DrawMenu(const MenuState *menu)
{
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();

    int panel_w = 360;
    int panel_h = 60 + menu->item_count * 48;
    int panel_x = sw / 2 - panel_w / 2;
    int panel_y = sh / 2 - panel_h / 2;

    DrawRectangleRounded(
        (Rectangle){(float)panel_x - 10, (float)panel_y - 10,
                    (float)panel_w + 20, (float)panel_h + 20},
        0.08f, 8, (Color){10, 15, 25, 210});
    DrawRectangleRoundedLines(
        (Rectangle){(float)panel_x - 10, (float)panel_y - 10,
                    (float)panel_w + 20, (float)panel_h + 20},
        0.08f, 8, (Color){60, 80, 120, 200});

    const char *titles[] = {
        "STORM COURIER", "SELECT MISSION", "LOADOUT",
        "UPGRADE SHOP",  "PAUSED",         "MISSION RESULTS"
    };
    const char *title = titles[(int)menu->current_screen];
    int tw = MeasureText(title, 28);
    DrawText(title, sw / 2 - tw / 2, panel_y + 8, 28, (Color){200, 220, 255, 230});

    for (int i = 0; i < menu->item_count; i++) {
        const MenuItem *it = &menu->items[i];
        int iy = panel_y + 52 + i * 48;
        int ix = panel_x + 20;

        if (it->selected) {
            DrawRectangleRounded(
                (Rectangle){(float)(ix - 8), (float)(iy - 4),
                            (float)(panel_w - 24), 36},
                0.2f, 4, (Color){40, 80, 140, 180});
        }

        Color text_col = it->enabled
            ? (it->selected ? (Color){255, 255, 200, 255}
                            : (Color){180, 190, 210, 200})
            : (Color){90, 90, 100, 150};

        DrawText(it->text, ix, iy, 22, text_col);
        if (it->selected) DrawText(">", ix - 16, iy, 22, (Color){220, 180, 60, 255});
    }

    /* Results extras */
    if (menu->current_screen == MENU_RESULTS) {
        char buf[64];
        int rx = sw / 2 - 120;
        int ry = panel_y + panel_h + 30;
        snprintf(buf, sizeof(buf), "Time:      %.1fs",  menu->result_time);
        DrawText(buf, rx, ry,      20, WHITE);
        snprintf(buf, sizeof(buf), "Condition: %.0f%%", menu->result_condition * 100.0f);
        DrawText(buf, rx, ry + 26, 20, WHITE);
        snprintf(buf, sizeof(buf), "Payout:    %d credits", menu->result_payout);
        DrawText(buf, rx, ry + 52, 20, GOLD);
    }
}

int GetSelectedMission(const MenuState *menu) { return menu->mission_id; }
int GetMenuAction(const MenuState *menu)       { (void)menu; return s_last_action; }
