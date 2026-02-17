/**
 * audio_manager.c - Audio system for Storm Courier (procedural sounds)
 */

#include "engine/audio_manager.h"
#include "raylib.h"
#include <string.h>
#include <math.h>
#include <stdlib.h>

static Sound GenNoiseSound(float duration, float volume)
{
    int sample_rate  = 22050;
    int sample_count = (int)(sample_rate * duration);

    Wave wave;
    wave.frameCount = (unsigned int)sample_count;
    wave.sampleRate = (unsigned int)sample_rate;
    wave.sampleSize = 16;
    wave.channels   = 1;

    short *data = (short *)RL_MALLOC(sample_count * sizeof(short));
    for (int i = 0; i < sample_count; i++) {
        float t   = (float)i / (float)sample_count;
        float env = (t < 0.1f) ? (t / 0.1f) : (1.0f - t);
        float s   = ((float)(rand() % 32767) / 32767.0f * 2.0f - 1.0f);
        data[i]   = (short)(s * env * volume * 32767.0f);
    }
    wave.data = data;

    Sound snd = LoadSoundFromWave(wave);
    UnloadWave(wave);
    return snd;
}

static Sound GenSineSound(float duration, float freq, float volume)
{
    int sample_rate  = 22050;
    int sample_count = (int)(sample_rate * duration);

    Wave wave;
    wave.frameCount = (unsigned int)sample_count;
    wave.sampleRate = (unsigned int)sample_rate;
    wave.sampleSize = 16;
    wave.channels   = 1;

    short *data = (short *)RL_MALLOC(sample_count * sizeof(short));
    for (int i = 0; i < sample_count; i++) {
        float t   = (float)i / (float)sample_rate;
        float env = 1.0f - (float)i / (float)sample_count;
        float s   = sinf(2.0f * 3.14159265f * freq * t) * env * volume;
        data[i]   = (short)(s * 32767.0f);
    }
    wave.data = data;

    Sound snd = LoadSoundFromWave(wave);
    UnloadWave(wave);
    return snd;
}

AudioManager AudioInit(void)
{
    AudioManager audio;
    memset(&audio, 0, sizeof(audio));

    InitAudioDevice();

    audio.master_volume  = 0.8f;
    audio.sfx_volume     = 0.7f;
    audio.music_volume   = 0.5f;

    for (int i = 0; i < AUDIO_THUNDER_COUNT; i++)
        audio.thunder_sounds[i] = GenNoiseSound(0.8f, 0.9f);
    for (int i = 0; i < AUDIO_METAL_CREAK_COUNT; i++)
        audio.metal_creak[i] = GenNoiseSound(0.3f, 0.5f);
    for (int i = 0; i < AUDIO_DEBRIS_IMPACT_COUNT; i++)
        audio.debris_impact[i] = GenNoiseSound(0.2f, 0.7f);
    for (int i = 0; i < AUDIO_FOOTSTEP_CONCRETE_COUNT; i++)
        audio.footstep_concrete[i] = GenNoiseSound(0.1f, 0.4f);
    for (int i = 0; i < AUDIO_FOOTSTEP_METAL_COUNT; i++)
        audio.footstep_metal[i] = GenNoiseSound(0.1f, 0.5f);

    audio.anchor_shoot   = GenNoiseSound(0.15f, 0.8f);
    audio.anchor_hit     = GenNoiseSound(0.1f,  0.6f);
    audio.package_damage = GenNoiseSound(0.2f,  0.7f);
    audio.ui_select      = GenSineSound(0.05f, 800.0f,  0.4f);
    audio.ui_confirm     = GenSineSound(0.1f,  1200.0f, 0.5f);
    audio.gust_sound     = GenNoiseSound(0.5f,  0.6f);

    return audio;
}

void AudioUpdate(AudioManager *audio, float delta_time)
{
    (void)delta_time;
    SetSoundVolume(audio->gust_sound,
                   audio->wind_intensity * audio->sfx_volume * audio->master_volume);
}

void AudioPlaySfx(AudioManager *audio, Sound sfx)
{
    float pitch = 0.9f + ((float)(rand() % 200) / 1000.0f);
    SetSoundPitch(sfx, pitch);
    SetSoundVolume(sfx, audio->sfx_volume * audio->master_volume);
    PlaySound(sfx);
}

void AudioSetWindIntensity(AudioManager *audio, float intensity)
{
    if (intensity < 0.0f) intensity = 0.0f;
    if (intensity > 1.0f) intensity = 1.0f;
    audio->wind_intensity = intensity;
}

void AudioSetRainIntensity(AudioManager *audio, float intensity)
{
    if (intensity < 0.0f) intensity = 0.0f;
    if (intensity > 1.0f) intensity = 1.0f;
    audio->rain_intensity = intensity;
}

void AudioShutdown(AudioManager *audio)
{
    for (int i = 0; i < AUDIO_THUNDER_COUNT; i++)           UnloadSound(audio->thunder_sounds[i]);
    for (int i = 0; i < AUDIO_METAL_CREAK_COUNT; i++)       UnloadSound(audio->metal_creak[i]);
    for (int i = 0; i < AUDIO_DEBRIS_IMPACT_COUNT; i++)     UnloadSound(audio->debris_impact[i]);
    for (int i = 0; i < AUDIO_FOOTSTEP_CONCRETE_COUNT; i++) UnloadSound(audio->footstep_concrete[i]);
    for (int i = 0; i < AUDIO_FOOTSTEP_METAL_COUNT; i++)    UnloadSound(audio->footstep_metal[i]);

    UnloadSound(audio->anchor_shoot);
    UnloadSound(audio->anchor_hit);
    UnloadSound(audio->package_damage);
    UnloadSound(audio->ui_select);
    UnloadSound(audio->ui_confirm);
    UnloadSound(audio->gust_sound);

    CloseAudioDevice();
}
