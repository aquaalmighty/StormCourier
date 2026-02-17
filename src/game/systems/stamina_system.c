/**
 * stamina_system.c - Stamina and stability management for Storm Courier
 */

#include "game/systems/stamina_system.h"
#include <string.h>

static StaminaState g_stamina;

void InitStamina(void)
{
    memset(&g_stamina, 0, sizeof(g_stamina));
    g_stamina.stamina              = 100.0f;
    g_stamina.max_stamina          = 100.0f;
    g_stamina.stamina_regen_rate   =   8.0f;
    g_stamina.stability            = 100.0f;
    g_stamina.max_stability        = 100.0f;
    g_stamina.stability_regen_rate =   5.0f;
    g_stamina.is_exhausted         = false;
    g_stamina.is_stumbling         = false;
}

void UpdateStamina(float dt, bool sprinting, bool fighting_wind,
                   bool climbing, float wind_strength, float carry_weight)
{
    bool draining = false;

    if (sprinting && !g_stamina.is_exhausted) {
        g_stamina.stamina -= 15.0f * dt;
        draining = true;
    }
    if (fighting_wind) {
        g_stamina.stamina -= 10.0f * (wind_strength / 100.0f) * dt;
        draining = true;
    }
    if (climbing) {
        g_stamina.stamina -= 20.0f * dt;
        draining = true;
    }

    if (!draining) {
        float regen = g_stamina.stamina_regen_rate;
        if (carry_weight > 10.0f) regen *= 0.5f;
        g_stamina.stamina += regen * dt;
    }

    if (g_stamina.stamina < 0.0f) g_stamina.stamina = 0.0f;
    if (g_stamina.stamina > g_stamina.max_stamina) g_stamina.stamina = g_stamina.max_stamina;

    if (g_stamina.stamina <= 0.0f)  g_stamina.is_exhausted = true;
    if (g_stamina.stamina >= 20.0f) g_stamina.is_exhausted = false;

    bool stability_draining = false;
    if (wind_strength > 40.0f) {
        g_stamina.stability -= (wind_strength - 40.0f) * 0.05f * dt;
        stability_draining = true;
    }
    if (carry_weight > 10.0f) {
        g_stamina.stability -= (carry_weight - 10.0f) * 0.1f * dt;
        stability_draining = true;
    }

    if (!stability_draining || wind_strength < 20.0f) {
        g_stamina.stability += g_stamina.stability_regen_rate * dt;
    }

    if (g_stamina.stability < 0.0f) g_stamina.stability = 0.0f;
    if (g_stamina.stability > g_stamina.max_stability) g_stamina.stability = g_stamina.max_stability;

    if (g_stamina.stability <= 0.0f)  g_stamina.is_stumbling = true;
    if (g_stamina.stability >= 15.0f) g_stamina.is_stumbling = false;
}

void DrainStamina(float amount)
{
    g_stamina.stamina -= amount;
    if (g_stamina.stamina < 0.0f) g_stamina.stamina = 0.0f;
    if (g_stamina.stamina <= 0.0f) g_stamina.is_exhausted = true;
}

void DrainStability(float amount)
{
    g_stamina.stability -= amount;
    if (g_stamina.stability < 0.0f) g_stamina.stability = 0.0f;
    if (g_stamina.stability <= 0.0f) g_stamina.is_stumbling = true;
}

float GetStamina(void)   { return g_stamina.stamina; }
float GetStability(void) { return g_stamina.stability; }
bool  IsExhausted(void)  { return g_stamina.is_exhausted; }
bool  IsStumbling(void)  { return g_stamina.is_stumbling; }
