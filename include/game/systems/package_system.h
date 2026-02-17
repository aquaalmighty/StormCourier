/**
 * package_system.h - Package physics and condition tracking
 *
 * Defines the various package types a courier may carry, each with
 * unique physical properties.  Packages respond to wind, impacts,
 * and water exposure, degrading their condition over time.
 */
#pragma once

#include "raylib.h"
#include <stdbool.h>

/*---------------------------------------------------------------------------
 * Package Type
 *---------------------------------------------------------------------------*/

typedef enum PackageType {
    PACKAGE_STANDARD,
    PACKAGE_FRAGILE,
    PACKAGE_HEAVY,
    PACKAGE_HAZARDOUS,
    PACKAGE_OVERSIZED,
    PACKAGE_MEDICAL
} PackageType;

/*---------------------------------------------------------------------------
 * Package
 *---------------------------------------------------------------------------*/

typedef struct Package {
    PackageType type;

    /* Physical properties */
    float       weight;                     /* Mass in kilograms                 */
    float       wind_drag;                  /* How much wind affects the package */
    float       fragility;                  /* Damage sensitivity  (0 - 1)      */
    float       waterproof;                 /* Water resistance    (0 - 1)      */

    /* Runtime state */
    float       condition;                  /* Current condition   (0 - 100)    */
    bool        secured;                    /* True when attached to player     */
    Vector3     position;                   /* World-space position             */
    Vector3     velocity;                   /* Current velocity vector          */
} Package;

/*---------------------------------------------------------------------------
 * Functions
 *---------------------------------------------------------------------------*/

/**
 * Initialise a package with type-appropriate defaults.
 *
 * @param pkg   Pointer to the package to initialise.
 * @param type  Desired package type.
 */
void InitPackage(Package *pkg, PackageType type);

/**
 * Advance the package simulation by one time step.
 *
 * @param pkg         Pointer to the package to update.
 * @param dt          Frame delta time in seconds.
 * @param wind        Wind velocity affecting the package.
 * @param player_pos  Current player position (used when secured).
 */
void UpdatePackage(Package *pkg, float dt, Vector3 wind, Vector3 player_pos);

/**
 * Apply damage to a package, reducing its condition.
 *
 * @param pkg     Pointer to the target package.
 * @param amount  Raw damage (scaled by fragility internally).
 */
void DamagePackage(Package *pkg, float amount);

/**
 * Secure the package to the player so it follows their movement.
 *
 * @param pkg  Pointer to the package.
 */
void SecurePackage(Package *pkg);

/**
 * Release the package so it becomes a free physics object.
 *
 * @param pkg  Pointer to the package.
 */
void ReleasePackage(Package *pkg);

/**
 * Return the current condition of the package (0 - 100).
 *
 * @param pkg  Pointer to the package.
 */
float GetPackageCondition(const Package *pkg);

/**
 * Check whether the package is considered lost (condition zero or
 * fallen out of the playable area).
 *
 * @param pkg  Pointer to the package.
 * @return     True if the package is unrecoverable.
 */
bool IsPackageLost(const Package *pkg);
