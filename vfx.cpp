#include "vfx.h"
#include <algorithm>

void spawnEffect(std::vector<VisualEffect>& effects,
    const Animation& animation, float x, float y,
    float scale, double angle)
{
    VisualEffect effect{};

    effect.animation = &animation;
    effect.position = { x, y };
    effect.scale = scale;
    effect.angle = angle;

    effects.push_back(effect);
}
bool isEffectFinished(const VisualEffect& effect)
{
    return effect.state.finished;
}

void updateEffects(std::vector<VisualEffect>& effects, float deltaTime)
{
    for (VisualEffect& effect : effects)
    {
        updateAnimation(effect.state, *effect.animation, deltaTime);
    }

    effects.erase(std::remove_if(effects.begin(),
        effects.end(), isEffectFinished), effects.end());
}
void renderEffect(SDL_Renderer* renderer, const VisualEffect& effect)
{
    const Animation& animation = *effect.animation;

    SDL_FRect source = getAnimationSource(animation, effect.state);

    SDL_FPoint pivot = {
        animation.pivot.x * effect.scale,
        animation.pivot.y * effect.scale
    };

    SDL_FRect destination = {
        effect.position.x - pivot.x,
        effect.position.y - pivot.y,
        animation.frameWidth * effect.scale,
        animation.frameHeight * effect.scale
    };

    SDL_RenderTextureRotated(renderer, animation.texture,
        &source, &destination, effect.angle, &pivot, SDL_FLIP_NONE);
}

void renderEffects(SDL_Renderer* renderer,
    const std::vector<VisualEffect>& effects)
{
    for (const VisualEffect& effect : effects)
    {
        renderEffect(renderer, effect);
    }
}