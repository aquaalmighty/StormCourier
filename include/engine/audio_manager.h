/**
 * audio_manager.h - Audio system for Storm Courier
 *
 * Manages all sound effects and music streams.  Provides named slots for
 * every sound the game uses so audio resources are centrally owned and
 * easy to hot-swap.
 */
#pragma once

#include "raylib.h"

/*---------------------------------------------------------------------------
 * Audio Slot Counts
 *---------------------------------------------------------------------------*/

#define AUDIO_THUNDER_COUNT          4
#define AUDIO_METAL_CREAK_COUNT      3
#define AUDIO_DEBRIS_IMPACT_COUNT    3
#define AUDIO_FOOTSTEP_CONCRETE_COUNT 4
#define AUDIO_FOOTSTEP_METAL_COUNT   4

/*---------------------------------------------------------------------------
 * Audio Manager
 *---------------------------------------------------------------------------*/

typedef struct AudioManager {
    /* Weather loops & one-shots */
    Music   wind_loop;
    Sound   gust_sound;
    Music   rain_loop;
    Sound   thunder_sounds[AUDIO_THUNDER_COUNT];
    Sound   metal_creak[AUDIO_METAL_CREAK_COUNT];
    Sound   debris_impact[AUDIO_DEBRIS_IMPACT_COUNT];

    /* Player foley */
    Sound   footstep_concrete[AUDIO_FOOTSTEP_CONCRETE_COUNT];
    Sound   footstep_metal[AUDIO_FOOTSTEP_METAL_COUNT];

    /* Gameplay */
    Sound   anchor_shoot;
    Sound   anchor_hit;
    Sound   package_damage;

    /* UI */
    Sound   ui_select;
    Sound   ui_confirm;

    /* Ambient */
    Music   ambient_loop;

    /* Internal state */
    float   wind_intensity;             /* 0.0 = calm, 1.0 = hurricane          */
    float   rain_intensity;             /* 0.0 = dry,  1.0 = downpour           */
    float   master_volume;
    float   sfx_volume;
    float   music_volume;
} AudioManager;

/*---------------------------------------------------------------------------
 * Functions
 *---------------------------------------------------------------------------*/

/**
 * Initialise the audio device and load all sound assets.
 *
 * @return  A fully initialised AudioManager.
 */
AudioManager AudioInit(void);

/**
 * Per-frame update: stream music buffers, adjust volumes based on
 * current wind/rain intensity, etc.
 */
void AudioUpdate(AudioManager *audio, float delta_time);

/**
 * Play a one-shot sound effect.
 *
 * @param sfx  The Sound handle to play.
 */
void AudioPlaySfx(AudioManager *audio, Sound sfx);

/**
 * Set the current wind intensity (affects wind_loop volume and pitch).
 *
 * @param intensity  Value in the range [0.0, 1.0].
 */
void AudioSetWindIntensity(AudioManager *audio, float intensity);

/**
 * Set the current rain intensity (affects rain_loop volume and pitch).
 *
 * @param intensity  Value in the range [0.0, 1.0].
 */
void AudioSetRainIntensity(AudioManager *audio, float intensity);

/**
 * Unload all audio resources and close the audio device.
 */
void AudioShutdown(AudioManager *audio);
