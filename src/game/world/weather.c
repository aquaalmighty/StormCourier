/**
 * weather.c - Weather simulation for Storm Courier
 */

#include "game/world/weather.h"
#include <string.h>
#include <math.h>

static float Lerpf(float a, float b, float t)
{
    return a + (b - a) * t;
}

void InitWeather(void)
{
    /* No-op: WeatherState is zeroed/memset by the caller */
}

void UpdateWeather(WeatherState *weather, float storm_intensity, float dt)
{
    float ls = dt * 0.5f;

    weather->rain_intensity = Lerpf(weather->rain_intensity, storm_intensity, ls * 2.0f);
    weather->fog_density    = Lerpf(weather->fog_density,    storm_intensity * 0.7f, ls);
    weather->sky_darkness   = Lerpf(weather->sky_darkness,   storm_intensity * 0.85f, ls);
    weather->cloud_speed    = 1.0f + storm_intensity * 4.0f;
    weather->wind_particle_density = storm_intensity;

    weather->fog_color = (Color){
        (unsigned char)(100 + (int)(storm_intensity * 30)),
        (unsigned char)(110 + (int)(storm_intensity * 20)),
        (unsigned char)(130 + (int)(storm_intensity * 20)),
        255
    };

    if (weather->lightning_flash > 0.0f) {
        weather->lightning_flash -= dt * 3.0f;
        if (weather->lightning_flash < 0.0f) weather->lightning_flash = 0.0f;
    }

    unsigned char ar = (unsigned char)(200 - (int)(storm_intensity * 140));
    unsigned char ag = (unsigned char)(200 - (int)(storm_intensity * 150));
    unsigned char ab = (unsigned char)(220 - (int)(storm_intensity * 100));

    if (weather->lightning_flash > 0.0f) {
        unsigned char flash = (unsigned char)(weather->lightning_flash * 200);
        ar = (ar + flash > 255) ? 255 : ar + flash;
        ag = (ag + flash > 255) ? 255 : ag + flash;
        ab = (ab + flash > 255) ? 255 : ab + flash;
    }

    weather->ambient_light = (Color){ ar, ag, ab, 255 };
}

float GetFogDensity(const WeatherState *weather)   { return weather->fog_density;    }
float GetRainIntensity(const WeatherState *weather) { return weather->rain_intensity;  }
Color GetAmbientLight(const WeatherState *weather)  { return weather->ambient_light;   }

void TriggerLightningFlash(WeatherState *weather)
{
    weather->lightning_flash = 1.0f;
}
