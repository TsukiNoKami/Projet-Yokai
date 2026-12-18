#include "animation.h"

void updateAnimation(AnimationState& state,
    const Animation& animation, float deltaTime)
{
    if (state.finished || animation.frameDuration <= 0.0f)
        return;

    if (animation.frameCount <= 0) return;

    state.elapsedTime += deltaTime;

    while (state.elapsedTime >= animation.frameDuration)
    {
        state.elapsedTime -= animation.frameDuration;
        state.currentFrame++;

        if (state.currentFrame >= animation.frameCount)
        {
            if (animation.loop)
                state.currentFrame = 0;
            else
            {
                state.currentFrame = animation.frameCount - 1;
                state.finished = true;
                return;
            }
        }
    }
}
SDL_FRect getAnimationSource(const Animation& animation,
    const AnimationState& state)
{
    if (animation.columns <= 0) return {};

    int column = state.currentFrame % animation.columns;
    int row = state.currentFrame / animation.columns;

    return {
        static_cast<float>(column * animation.frameWidth),
        static_cast<float>(row * animation.frameHeight),
        static_cast<float>(animation.frameWidth),
        static_cast<float>(animation.frameHeight)
    };
}