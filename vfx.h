#pragma once
#include "animation.h"
#include <vector>

struct VisualEffect
{
    const Animation* animation = nullptr;
    AnimationState state{};
    SDL_FPoint position{};
    float scale = 1.0f;
    double angle = 0.0;
    bool followPlayer = false;
    SDL_FPoint offset{};
};

void spawnEffect(std::vector<VisualEffect>& effects,
    const Animation& animation, float x, float y,
    float scale = 1.0f, double angle = 0.0);

void updateEffects(std::vector<VisualEffect>& effects, float deltaTime);

void renderEffects(SDL_Renderer* renderer,
    const std::vector<VisualEffect>& effects);