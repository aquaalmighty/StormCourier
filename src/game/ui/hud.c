/**
 * hud.c - HUD rendering for Storm Courier
 */

#include "game/ui/hud.h"
#include "raylib.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

void InitHud(HudState *hud)
{
    memset(hud, 0, sizeof(*hud));
    hud->show_hud          = true;
    hud->payout_multiplier = 1.0f;
}

void UpdateHud(HudState *hud, float dt)
{
    if (hud->notification_timer > 0.0f) {
        hud->notification_timer -= dt;
        if (hud->notification_timer < 0.0f) hud->notification_timer = 0.0f;
    }
}

#define BUILD_NUMBER "Build 1.0"

void DrawHud(const HudState *hud)
{
    if (!hud->show_hud) return;

    int sw = GetScreenWidth();
    int sh = GetScreenHeight();

    /* Top-left: Build number */
    DrawText(BUILD_NUMBER, 20, sh - 30, 10, (Color){150, 150, 150, 180});

    /* Bottom-left: Stamina and Stability bars */
    {
        int bar_w = 200, bar_h = 10;
        int bar_x = 20, bar_y = sh - 60;

        DrawRectangleRounded((Rectangle){(float)bar_x - 4, (float)bar_y - 4,
                              (float)bar_w + 8, (float)(bar_h * 2 + 20)},
                             0.2f, 4, (Color){0, 0, 0, 120});

        float stam_w = hud->stamina_display * bar_w;
        DrawRectangle(bar_x, bar_y, bar_w, bar_h, (Color){60, 40, 20, 180});
        DrawRectangle(bar_x, bar_y, (int)stam_w, bar_h, (Color){230, 140, 20, 220});
        DrawText("STA", bar_x + bar_w + 6, bar_y, 9, (Color){200, 140, 60, 200});

        float stab_w = hud->stability_display * bar_w;
        DrawRectangle(bar_x, bar_y + bar_h + 6, bar_w, bar_h, (Color){20, 30, 60, 180});
        DrawRectangle(bar_x, bar_y + bar_h + 6, (int)stab_w, bar_h, (Color){60, 140, 230, 220});
        DrawText("BAL", bar_x + bar_w + 6, bar_y + bar_h + 6, 9, (Color){60, 140, 200, 200});
    }

    /* Bottom-right: Anchor count */
    {
        char buf[16];
        snprintf(buf, sizeof(buf), "ANCH: %d", hud->anchors_display);
        DrawText(buf, sw - 80, sh - 50, 18, (Color){220, 220, 100, 220});
    }

    /* Top-right: Package condition bar */
    {
        int bar_w = 160, bar_h = 12;
        int bar_x = sw - bar_w - 20, bar_y = 20;

        DrawRectangleRounded((Rectangle){(float)bar_x - 4, (float)bar_y - 4,
                              (float)bar_w + 8, (float)bar_h + 28},
                             0.2f, 4, (Color){0, 0, 0, 120});
        DrawText("PKG", bar_x, bar_y, 9, WHITE);

        float cond   = hud->package_condition_display;
        float cond_w = cond * bar_w;
        DrawRectangle(bar_x, bar_y + 12, bar_w, bar_h, (Color){40, 20, 20, 180});

        Color bar_color;
        if (cond > 0.6f) {
            bar_color = (Color){(unsigned char)((1.0f - cond) * 2.0f * 255), 200, 40, 220};
        } else {
            bar_color = (Color){230, (unsigned char)(cond / 0.6f * 180), 20, 220};
        }
        DrawRectangle(bar_x, bar_y + 12, (int)cond_w, bar_h, bar_color);
    }

    /* Top-center: Compass */
    {
        int cx = sw / 2, cy = 20, comp_w = 200;
        DrawRectangleRounded((Rectangle){(float)(cx - comp_w/2), (float)cy,
                              (float)comp_w, 20},
                             0.3f, 4, (Color){0, 0, 0, 120});

        const char *dirs[] = {"N","NE","E","SE","S","SW","W","NW"};
        int dir_idx = (int)((hud->compass_angle + 22.5f) / 45.0f) % 8;
        if (dir_idx < 0) dir_idx += 8;

        char buf[32];
        snprintf(buf, sizeof(buf), "%s  %.0f\xb0", dirs[dir_idx], hud->compass_angle);
        int tw = MeasureText(buf, 14);
        DrawText(buf, cx - tw / 2, cy + 3, 14, (Color){220, 220, 180, 220});
    }

    /* Top-left: Objective and Timer */
    {
        int tx = 20, ty = 20;
        
        /* Draw objective box */
        DrawRectangleRounded((Rectangle){(float)tx - 4, (float)ty - 4, 250, 80},
                             0.2f, 4, (Color){0, 0, 0, 140});
        
        /* Objective title */
        DrawText("OBJECTIVE:", tx, ty, 14, (Color){255, 200, 50, 255});
        
        /* Show current objective */
        if (hud->mission_active) {
            DrawText(hud->mission_objective, tx, ty + 18, 16, WHITE);
            
            /* Progress bar */
            int bar_w = 200, bar_h = 8;
            DrawRectangle(tx, ty + 40, bar_w, bar_h, (Color){40, 40, 40, 200});
            DrawRectangle(tx, ty + 40, (int)(hud->mission_progress * bar_w), bar_h, (Color){50, 200, 50, 220});
        } else {
            DrawText("No active mission", tx, ty + 18, 14, (Color){150, 150, 150, 200});
        }

        /* Timer and distance below objective */
        if (hud->timer_seconds > 0.0f) {
            int mins = (int)(hud->timer_seconds / 60.0f);
            int secs = (int)hud->timer_seconds % 60;
            Color tcol = (hud->timer_seconds < 30.0f) ? RED : WHITE;
            char buf[16];
            snprintf(buf, sizeof(buf), "%02d:%02d", mins, secs);
            DrawText(buf, tx, ty + 55, 20, tcol);
        }

        char buf[32];
        snprintf(buf, sizeof(buf), "%.0fm to target", hud->distance_to_target);
        DrawText(buf, tx, ty + 55 + (hud->timer_seconds > 0.0f ? 22 : 0), 12, (Color){180, 220, 180, 200});
    }

    /* Center-bottom: Payout multiplier */
    {
        char buf[16];
        snprintf(buf, sizeof(buf), "x%.1f", hud->payout_multiplier);
        int tw = MeasureText(buf, 20);
        DrawText(buf, sw / 2 - tw / 2, sh - 35, 20, (Color){220, 200, 80, 180});
    }

    /* Storm phase dot (top-right corner) */
    {
        static const Color phase_colors[] = {
            {60,  180, 60,  255},
            {180, 180, 60,  255},
            {220, 140, 40,  255},
            {220, 60,  40,  255},
            {160, 40,  220, 255},
        };
        int phase = hud->storm_phase_display;
        if (phase < 0) phase = 0;
        if (phase > 4) phase = 4;
        DrawCircle(sw - 15, 15, 8.0f, phase_colors[phase]);
        DrawCircleLines(sw - 15, 15, 8.0f, WHITE);
    }

    /* Center notification */
    if (hud->notification_timer > 0.0f && hud->notification_text[0] != '\0') {
        float alpha_f = hud->notification_timer > 1.0f ? 1.0f : hud->notification_timer;
        unsigned char alpha = (unsigned char)(alpha_f * 255);
        int tw = MeasureText(hud->notification_text, 22);
        DrawRectangleRounded(
            (Rectangle){(float)(sw/2 - tw/2 - 10), (float)(sh/2 - 20),
                        (float)(tw + 20), 36},
            0.3f, 4, (Color){0, 0, 0, (unsigned char)(alpha_f * 180)});
        DrawText(hud->notification_text, sw/2 - tw/2, sh/2 - 11, 22,
                 (Color){255, 255, 200, alpha});
    }
}

void ShowNotification(HudState *hud, const char *text, float duration)
{
    strncpy(hud->notification_text, text, HUD_NOTIFICATION_MAX_LEN - 1);
    hud->notification_text[HUD_NOTIFICATION_MAX_LEN - 1] = '\0';
    hud->notification_timer = duration;
}

void SetHudVisible(HudState *hud, bool visible)
{
    hud->show_hud = visible;
}
