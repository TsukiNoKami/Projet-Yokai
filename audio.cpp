#include "audio.h"
#include "jeu.h"
#include <algorithm>
#include <SDL3/SDL.h>
#include <cmath>
#include <vector>

struct EventSound
{
    SDL_AudioStream* stream = nullptr;
    Uint8* data = nullptr;
    Uint32 size = 0;
};

namespace
{
    constexpr int SAMPLE_RATE = 44100;
    constexpr float PI = 3.14159265f;

    SDL_AudioStream* shootStream = nullptr;
    SDL_AudioStream* impactStream = nullptr;

    std::vector<float> shootSound;
    std::vector<float> impactSound;

    EventSound sounds[static_cast<int>(SoundEvent::Count)];
    SoundEvent currentMusic = SoundEvent::Count;
    float fadeStart = -1.0f;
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
void loadEventSound(SoundEvent event, const char* path)
{
    auto& sound = sounds[static_cast<int>(event)];
    SDL_AudioSpec spec{};

    if (!SDL_LoadWAV(path, &spec, &sound.data, &sound.size))
    {
        SDL_Log("Erreur chargement %s : %s", path, SDL_GetError());
        return;
    }

    sound.stream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);

    if (!sound.stream)
    {
        SDL_Log("Erreur audio : %s", SDL_GetError());
        return;
    }

    SDL_SetAudioStreamGain(sound.stream, 0.1f);

    if (!SDL_ResumeAudioStreamDevice(sound.stream))
        SDL_Log("Erreur lecture : %s", SDL_GetError());
    else
        SDL_Log("Son charge : %s", path);
}
void playEventSound(SoundEvent event)
{
    if (event == SoundEvent::Count) return;

    auto& sound = sounds[static_cast<int>(event)];

    if (!sound.stream) return;

    SDL_ClearAudioStream(sound.stream);

    SDL_PutAudioStreamData(sound.stream, sound.data,
        static_cast<int>(sound.size));

    SDL_FlushAudioStream(sound.stream);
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

    loadEventSound(SoundEvent::Damage, "assets/audio/damage.wav");
    loadEventSound(SoundEvent::LevelUp, "assets/audio/levelup.wav");
    loadEventSound(SoundEvent::Boss, "assets/audio/boss.wav");
    loadEventSound(SoundEvent::Menu, "assets/audio/menu.wav");
    loadEventSound(SoundEvent::Kingdom, "assets/audio/royaume.wav");
    loadEventSound(SoundEvent::Orochi, "assets/audio/orochi.wav");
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
float getKingdomGain(const Game& game)
{
    const auto& spawns = game.levelData.spawns;
    auto index = game.nextSpawnIndex;

    if (!game.enemies.empty() || index >= spawns.size()
        || spawns[index].type != EnemyType::Orochi)
    {
        fadeStart = -1.0f;
        return 0.08f;
    }

    if (fadeStart < 0.0f) fadeStart = game.distance;

    float gap = spawns[index].distance - fadeStart;
    if (gap <= 0.0f) return 0.0f;

    float progress = (game.distance - fadeStart) / gap;

    return 0.08f * std::clamp(1.0f - progress / 0.85f, 0.0f, 1.0f);
}
void playMusic(SoundEvent type, float gain)
{
    if (type != currentMusic)
    {
        if (currentMusic != SoundEvent::Count)
        {
            auto* old = sounds[static_cast<int>(currentMusic)].stream;

            if (old) SDL_ClearAudioStream(old);
        }

        currentMusic = type;
    }

    auto& track = sounds[static_cast<int>(type)];
    if (!track.stream) return;

    SDL_SetAudioStreamGain(track.stream, gain);

    if (SDL_GetAudioStreamQueued(track.stream) < 16000)
        SDL_PutAudioStreamData(track.stream, track.data,
            static_cast<int>(track.size));
}
void updateMusic(const Game& game)
{
    if (game.state == GameState::Playing && !game.bossSpawned)
    {
        playMusic(SoundEvent::Kingdom, getKingdomGain(game));
        return;
    }

    if (game.state == GameState::Paused ||
        game.state == GameState::UpgradeSelection)
        return;

    fadeStart = -1.0f;

    if (game.state == GameState::Playing)
        playMusic(SoundEvent::Orochi, 0.08f);
    else
        playMusic(SoundEvent::Menu, 0.08f);
}
void destroyAudio()
{
    if (shootStream) SDL_DestroyAudioStream(shootStream);
    if (impactStream) SDL_DestroyAudioStream(impactStream);

    shootStream = nullptr;
    impactStream = nullptr;

    for (EventSound& sound : sounds)
    {
        if (sound.stream)
            SDL_DestroyAudioStream(sound.stream);

        SDL_free(sound.data);
        sound = {};
    }
}