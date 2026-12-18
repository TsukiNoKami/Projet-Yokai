#pragma once
#include <SDL3/SDL.h>

struct Animation
{
    SDL_Texture* texture = nullptr;

    int frameWidth = 0;
    int frameHeight = 0;
    int frameCount = 0;
    int columns = 0;

    float frameDuration = 0.0f;
    bool loop = false;

    SDL_FPoint pivot{};
};

struct AnimationState
{
    int currentFrame = 0;
    float elapsedTime = 0.0f;
    bool finished = false;
};

void updateAnimation(AnimationState& state,
    const Animation& animation, float deltaTime);

SDL_FRect getAnimationSource(const Animation& animation,
    const AnimationState& state);