/**
 * package_system.c - Package physics and condition tracking
 */

#include "game/systems/package_system.h"
#include "raymath.h"
#include <string.h>

#define GRAVITY -9.81f

void InitPackage(Package *pkg, PackageType type)
{
    memset(pkg, 0, sizeof(*pkg));
    pkg->type      = type;
    pkg->condition = 100.0f;
    pkg->secured   = false;

    switch (type) {
        case PACKAGE_STANDARD:
            pkg->weight    = 5.0f;  pkg->wind_drag  = 0.3f;
            pkg->fragility = 0.3f;  pkg->waterproof = 0.5f;
            break;
        case PACKAGE_FRAGILE:
            pkg->weight    = 3.0f;  pkg->wind_drag  = 0.3f;
            pkg->fragility = 0.9f;  pkg->waterproof = 0.3f;
            break;
        case PACKAGE_HEAVY:
            pkg->weight    = 15.0f; pkg->wind_drag  = 0.1f;
            pkg->fragility = 0.1f;  pkg->waterproof = 0.7f;
            break;
        case PACKAGE_HAZARDOUS:
            pkg->weight    = 8.0f;  pkg->wind_drag  = 0.2f;
            pkg->fragility = 0.7f;  pkg->waterproof = 0.9f;
            break;
        case PACKAGE_OVERSIZED:
            pkg->weight    = 20.0f; pkg->wind_drag  = 0.8f;
            pkg->fragility = 0.4f;  pkg->waterproof = 0.4f;
            break;
        case PACKAGE_MEDICAL:
            pkg->weight    = 4.0f;  pkg->wind_drag  = 0.2f;
            pkg->fragility = 0.6f;  pkg->waterproof = 0.8f;
            break;
        default:
            pkg->weight    = 5.0f;  pkg->wind_drag  = 0.3f;
            pkg->fragility = 0.3f;  pkg->waterproof = 0.5f;
            break;
    }
}

void UpdatePackage(Package *pkg, float dt, Vector3 wind, Vector3 player_pos)
{
    if (pkg->secured) {
        pkg->position.x = player_pos.x;
        pkg->position.y = player_pos.y + 2.0f;
        pkg->position.z = player_pos.z;
        pkg->velocity   = (Vector3){0.0f, 0.0f, 0.0f};
        return;
    }

    pkg->velocity.x += (wind.x * pkg->wind_drag / pkg->weight) * dt;
    pkg->velocity.z += (wind.z * pkg->wind_drag / pkg->weight) * dt;
    pkg->velocity.y += GRAVITY * dt;

    pkg->position.x += pkg->velocity.x * dt;
    pkg->position.y += pkg->velocity.y * dt;
    pkg->position.z += pkg->velocity.z * dt;

    if (pkg->position.y < 0.2f) {
        float impact = pkg->velocity.y < 0.0f ? -pkg->velocity.y : 0.0f;
        if (impact > 2.0f) DamagePackage(pkg, impact * 2.0f);
        pkg->position.y = 0.2f;
        pkg->velocity.y = 0.0f;
        pkg->velocity.x *= 0.85f;
        pkg->velocity.z *= 0.85f;
    }
}

void DamagePackage(Package *pkg, float amount)
{
    pkg->condition -= amount * pkg->fragility;
    if (pkg->condition < 0.0f) pkg->condition = 0.0f;
}

void SecurePackage(Package *pkg)
{
    pkg->secured  = true;
    pkg->velocity = (Vector3){0.0f, 0.0f, 0.0f};
}

void ReleasePackage(Package *pkg)
{
    pkg->secured = false;
}

float GetPackageCondition(const Package *pkg)
{
    return pkg->condition;
}

bool IsPackageLost(const Package *pkg)
{
    if (pkg->condition <= 0.0f) return true;
    if (pkg->position.y < -20.0f) return true;
    return false;
}
