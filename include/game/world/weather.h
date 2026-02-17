/**
 * weather.h - Visual weather state for Storm Courier
 *
 * Tracks the visual presentation of the storm: rain, fog, lightning,
 * sky darkness, and ambient lighting.  Driven each frame by the
 * current storm intensity from the storm system.
 */
#pragma once

#include "raylib.h"

/*---------------------------------------------------------------------------
 * Weather State
 *---------------------------------------------------------------------------*/

typedef struct WeatherState {
    float   rain_intensity;         /* 0 = dry,  1 = torrential             */
    float   fog_density;            /* 0 = clear, 1 = opaque               */
    Color   fog_color;
    float   sky_darkness;           /* 0 = bright, 1 = pitch black         */
    float   lightning_flash;        /* Intensity that decays towards 0      */
    float   cloud_speed;            /* Skybox / cloud layer scroll speed    */
    Color   ambient_light;          /* Scene-wide ambient colour            */
    float   wind_particle_density;  /* Density of airborne particle FX     */
} WeatherState;

/*---------------------------------------------------------------------------
 * Functions
 *---------------------------------------------------------------------------*/

/**
 * Initialise the weather system to calm defaults.
 */
void InitWeather(void);

/**
 * Advance the weather simulation by one time step.
 *
 * @param weather          Weather state to update.
 * @param storm_intensity  Normalised storm intensity (0 - 1) from the
 *                         storm system.
 * @param dt               Frame delta time in seconds.
 */
void UpdateWeather(WeatherState *weather, float storm_intensity, float dt);

/**
 * Return the current fog density.
 */
float GetFogDensity(const WeatherState *weather);

/**
 * Return the current rain intensity.
 */
float GetRainIntensity(const WeatherState *weather);

/**
 * Return the current ambient light colour.
 */
Color GetAmbientLight(const WeatherState *weather);

/**
 * Trigger a lightning flash that will decay over subsequent frames.
 *
 * @param weather  Weather state to flash.
 */
void TriggerLightningFlash(WeatherState *weather);
