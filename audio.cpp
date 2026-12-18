#include "audio.h"
#include <SDL3/SDL.h>
#include <cmath>
#include <vector>

namespace
{
    constexpr int SAMPLE_RATE = 44100;
    constexpr float PI = 3.14159265f;

    SDL_AudioStream* shootStream = nullptr;
    SDL_AudioStream* impactStream = nullptr;

    std::vector<float> shootSound;
    std::vector<float> impactSound;
}
std::vector<float> generateSound(float frequency, float duration)
{
    int sampleCount = static_cast<int>(SAMPLE_RATE * duration);
    std::vector<float> samples(sampleCount);

    for (int i = 0; i < sampleCount; i++)
    {
        float time = static_cast<float>(i) / SAMPLE_RATE;
        float progress = time / duration;
        float volume = 0.12f * (1.0f - progress);

        float phase = frequency * time * (1.0f - progress * 0.35f);

        samples[i] = std::sin(2.0f * PI * phase) * volume;
    }

    return samples;
}
SDL_AudioStream* createAudioStream()
{
    SDL_AudioSpec spec{};
    spec.format = SDL_AUDIO_F32;
    spec.channels = 1;
    spec.freq = SAMPLE_RATE;

    SDL_AudioStream* stream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);

    if (!stream || !SDL_ResumeAudioStreamDevice(stream))
    {
        SDL_Log("Audio error: %s", SDL_GetError());
        if (stream) SDL_DestroyAudioStream(stream);
        return nullptr;
    }

    return stream;
}
void initializeAudio()
{
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
    {
        SDL_Log("Audio error: %s", SDL_GetError());
        return;
    }

    shootStream = createAudioStream();
    impactStream = createAudioStream();

    shootSound = generateSound(950.0f, 0.07f);
    impactSound = generateSound(220.0f, 0.09f);
}
void playSound(SDL_AudioStream* stream, const std::vector<float>& sound)
{
    if (!stream || sound.empty()) return;

    if (SDL_GetAudioStreamQueued(stream) > 0) return;

    int size = static_cast<int>(sound.size() * sizeof(float));

    SDL_PutAudioStreamData(stream, sound.data(), size);
    SDL_FlushAudioStream(stream);
}
void playShootSound()
{
    playSound(shootStream, shootSound);
}

void playImpactSound()
{
    playSound(impactStream, impactSound);
}

void destroyAudio()
{
    if (shootStream) SDL_DestroyAudioStream(shootStream);
    if (impactStream) SDL_DestroyAudioStream(impactStream);

    shootStream = nullptr;
    impactStream = nullptr;
}