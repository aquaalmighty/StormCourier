/**
 * hud.h - Minimal immersive HUD for Storm Courier
 *
 * Displays compass, package condition, stamina, stability meter,
 * anchor count, delivery timer, distance-to-target, payout
 * multiplier, storm phase, and transient notification text.
 */
#pragma once

#include <stdbool.h>

/*---------------------------------------------------------------------------
 * Constants
 *---------------------------------------------------------------------------*/

#define HUD_NOTIFICATION_MAX_LEN 128

/*---------------------------------------------------------------------------
 * HUD State
 *---------------------------------------------------------------------------*/

typedef struct HudState {
    bool    show_hud;

    /* Navigation */
    float   compass_angle;              /* Degrees, 0 = north                */
    float   distance_to_target;         /* Metres to active delivery point   */

    /* Package / player condition */
    float   package_condition_display;  /* 0 = destroyed, 1 = pristine       */
    float   stamina_display;            /* 0 = exhausted, 1 = full           */
    float   stability_display;          /* 0 = falling, 1 = planted          */
    int     anchors_display;            /* Remaining deployable anchors      */

    /* Mission */
    float   timer_seconds;             /* Countdown for timed missions       */
    float   payout_multiplier;         /* Current live payout multiplier     */
    int     storm_phase_display;       /* Active storm escalation phase      */

    /* Mission objectives - NEW */
    bool    mission_active;            /* Is a mission currently active     */
    int     mission_type;              /* Type of current mission           */
    char    mission_objective[64];     /* Current objective text            */
    float   mission_progress;           /* 0-1 progress toward goal        */

    /* Notifications */
    char    notification_text[HUD_NOTIFICATION_MAX_LEN];
    float   notification_timer;        /* Seconds remaining for the notice   */
} HudState;

/*---------------------------------------------------------------------------
 * Functions
 *---------------------------------------------------------------------------*/

/**
 * Initialise the HUD to its default (visible, zeroed) state.
 */
void InitHud(HudState *hud);

/**
 * Tick HUD animations and notification timers.
 *
 * @param hud  HUD state to update.
 * @param dt   Frame delta time in seconds.
 */
void UpdateHud(HudState *hud, float dt);

/**
 * Render the HUD overlay onto the screen.
 *
 * @param hud  HUD state to draw.
 */
void DrawHud(const HudState *hud);

/**
 * Display a transient notification on screen.
 *
 * @param hud       HUD state.
 * @param text      Notification string (truncated to HUD_NOTIFICATION_MAX_LEN).
 * @param duration  Display duration in seconds.
 */
void ShowNotification(HudState *hud, const char *text, float duration);

/**
 * Show or hide the entire HUD.
 *
 * @param hud      HUD state.
 * @param visible  True to show, false to hide.
 */
void SetHudVisible(HudState *hud, bool visible);
