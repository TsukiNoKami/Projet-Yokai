#include "assets.h"
#include <string>

namespace
{
    Animation iceShard;
    Animation iceCast;
    Animation iceImpact;
    Animation frozenChill;
    Animation enemyShots[static_cast<int>(VfxType::Count)];
    Animation effects[static_cast<int>(EffectType::Count)];
    Animation actors[static_cast<int>(ActorType::Count)];
    Animation backgrounds[2];
}
struct EffectData
{
    EffectType type;
    const char* path;
    int width;
    int height;
    int count;
    float duration;
    SDL_FPoint pivot;
};
bool loadAnimation(SDL_Renderer* renderer,
    Animation& animation, const char* path)
{
    SDL_Surface* surface = SDL_LoadPNG(path);

    if (!surface)
    {
        SDL_Log("PNG error: %s - %s", path, SDL_GetError());
        return false;
    }

    animation.texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);

    if (!animation.texture)
    {
        SDL_Log("Texture error: %s", SDL_GetError());
        return false;
    }

    SDL_SetTextureScaleMode(animation.texture, SDL_SCALEMODE_NEAREST);

    return true;
}
bool loadEffect(SDL_Renderer* renderer, Animation& animation,
    const char* path, int width, int height, int count,
    float duration, SDL_FPoint pivot)
{
    animation.frameWidth = width;
    animation.frameHeight = height;
    animation.frameCount = count;
    animation.frameDuration = duration;
    animation.pivot = pivot;
    animation.loop = false;

    if (!loadAnimation(renderer, animation, path))
        return false;

    animation.columns = static_cast<int>(
        animation.texture->w) / width;

    return animation.columns > 0;
}
bool loadPlayerEffects(SDL_Renderer* renderer)
{
    return loadEffect(renderer, iceCast,
        "assets/vfx/ice/ice-cast/sprite-sheet.png",
        64, 64, 16, 0.015f, { 32, 28 })

        && loadEffect(renderer, iceImpact,
            "assets/vfx/projectiles/ice-shard-impact/sprite-sheet.png",
            70, 66, 14, 0.07f, { 48, 31 })

        && loadEffect(renderer, frozenChill,
            "assets/vfx/status/frozen-chill/sprite-sheet.png",
            40, 48, 14, 0.07f, { 20, 42 });
}
bool loadProjectileEffect(SDL_Renderer* renderer, VfxType type,
    const char* path, int width, int height, int count,
    float duration, SDL_FPoint pivot)
{
    Animation& animation = enemyShots[static_cast<int>(type)];

    if (!loadEffect(renderer, animation, path,
        width, height, count, duration, pivot))
        return false;

    animation.loop = true;

    return true;
}
bool loadEnemyEffects(SDL_Renderer* renderer)
{
    return loadProjectileEffect(renderer, VfxType::Fire,
        "assets/vfx/projectiles/fireball-flight/sprite-sheet.png",
        72, 32, 6, 0.07f, { 58, 16 })

        && loadProjectileEffect(renderer, VfxType::Shuriken,
            "assets/vfx/projectiles/shuriken-flight/sprite-sheet.png",
            36, 24, 8, 0.06f, { 22, 12 })

        && loadProjectileEffect(renderer, VfxType::Shadow,
            "assets/vfx/projectiles/shadow-bolt-flight/sprite-sheet.png",
            68, 32, 6, 0.07f, { 50, 16 })

        && loadProjectileEffect(renderer, VfxType::Arcane,
            "assets/vfx/projectiles/arcane-bolt-flight/sprite-sheet.png",
            68, 32, 8, 0.06f, { 50, 16 })

        && loadProjectileEffect(renderer, VfxType::Holy,
            "assets/vfx/projectiles/holy-lance-flight/sprite-sheet.png",
            72, 28, 8, 0.07f, { 64, 14 });
}
void colorProjectileEffects()
{
    SDL_SetTextureColorMod(
        enemyShots[static_cast<int>(VfxType::Shuriken)].texture,
        210, 140, 255);

    SDL_SetTextureColorMod(
        enemyShots[static_cast<int>(VfxType::Shadow)].texture,
        255, 60, 60);

    SDL_SetTextureColorMod(
        enemyShots[static_cast<int>(VfxType::Arcane)].texture,
        255, 80, 255);
}
const EffectData effectData[] =
{
    { EffectType::FireCast,
        "fire/fire-cast", 64, 64, 15, 0.025f,{ 32, 38 } },

    { EffectType::ShadowCast,
        "shadow/shadow-cast", 64, 64, 13, 0.025f,{ 32, 36 } },

    { EffectType::ArcaneCast,
        "arcane/arcane-cast", 64, 64, 13, 0.025f,{ 32, 34 } },

    { EffectType::HolyCast,
        "holy/holy-cast", 64, 64, 16, 0.04f,{ 32, 28 } },

    { EffectType::FireImpact,
        "projectiles/fireball-impact", 64, 56, 13, 0.035f,{ 42, 32 } },

    { EffectType::ShurikenImpact,
        "projectiles/shuriken-impact", 46, 48, 12, 0.035f,{ 34, 18 } },

    { EffectType::ShadowImpact,
        "projectiles/shadow-bolt-impact", 66, 62, 14, 0.035f,{ 42, 31 } },

    { EffectType::ArcaneImpact,
        "projectiles/arcane-bolt-impact", 66, 64, 15, 0.035f,{ 40, 32 } },

    { EffectType::HolyImpact,
        "projectiles/holy-lance-impact", 72, 72, 17, 0.035f,{ 46, 34 } },

    { EffectType::BurningAura,
        "status/burning-aura", 48, 64, 12, 0.045f,{ 24, 54 } },

    { EffectType::MagicCircle,
        "arcane/magic-circle", 96, 64, 20, 0.08f,{ 48, 47 } },

    { EffectType::CursedRune,
        "hazards/cursed-floor-rune", 64, 48, 12, 0.075f,{ 32, 30 } },

    { EffectType::Shockwave,
        "impacts/shockwave-ring", 120, 52, 16, 0.05f,{ 60, 30 } },

    { EffectType::AegisWard,
        "holy/aegis-ward", 64, 64, 20, 0.075f,{ 32, 33 } },

    { EffectType::RadiantBurst,
        "holy/radiant-burst", 80, 80, 14, 0.065f,{ 40, 40 } },

    { EffectType::HitSpark,
        "impacts/hit-spark", 64, 64, 8, 0.04f,{ 32, 32 } }
};
bool loadAdditionalEffects(SDL_Renderer* renderer)
{
    for (const EffectData& data : effectData)
    {
        std::string path = "assets/vfx/";
        path += data.path;
        path += "/sprite-sheet.png";

        Animation& animation = effects[static_cast<int>(data.type)];

        if (!loadEffect(renderer, animation, path.c_str(),
            data.width, data.height, data.count,
            data.duration, data.pivot))
        {
            return false;
        }
    }

    return true;
}
void colorImpactEffects()
{
    SDL_SetTextureColorMod(
        effects[static_cast<int>(EffectType::ShurikenImpact)].texture,
        210, 140, 255);

    SDL_SetTextureColorMod(
        effects[static_cast<int>(EffectType::ShadowImpact)].texture,
        255, 60, 60);

    SDL_SetTextureColorMod(
        effects[static_cast<int>(EffectType::ArcaneImpact)].texture,
        255, 80, 255);
}
const Animation& getActorAnimation(ActorType type)
{
    return actors[static_cast<int>(type)];
}
void configurePlayerAnimation(ActorType type, float fps)
{
    Animation& animation = actors[static_cast<int>(type)];

    animation.frameWidth = 32;
    animation.frameHeight = 32;
    animation.frameCount = 4;
    animation.columns = 4;
    animation.frameDuration = 1.0f / fps;
    animation.loop = true;
}
bool loadActorSprites(SDL_Renderer* renderer)
{
    const char* names[] = {
        "idle.png", "walk.png", "kitsune.png",
        "oni.png", "tengu.png", "orochi.png"
    };

    for (int i = 0; i < static_cast<int>(ActorType::Count); i++)
    {
        std::string path = "assets/sprites/actors/";
        path += names[i];

        if (!loadAnimation(renderer, actors[i], path.c_str()))
            return false;
    }

    configurePlayerAnimation(ActorType::Idle, 6.0f);
    configurePlayerAnimation(ActorType::Walk, 8.0f);

    return true;
}
SDL_Texture* getBackgroundTexture(int level)
{
    return backgrounds[level == 1 ? 0 : 1].texture;
}

bool loadBackgrounds(SDL_Renderer* renderer)
{
    if (!loadAnimation(renderer, backgrounds[0],
        "assets/backgrounds/level1.png")
        || !loadAnimation(renderer, backgrounds[1],
            "assets/backgrounds/level2.png"))
        return false;

    for (Animation& bg : backgrounds)
        SDL_SetTextureColorMod(bg.texture, 115, 110, 150);

    return true;
}
bool loadAssets(SDL_Renderer* renderer)
{
    iceShard.frameWidth = 68;
    iceShard.frameHeight = 32;
    iceShard.frameCount = 6;
    iceShard.columns = 6;
    iceShard.frameDuration = 0.07f;
    iceShard.loop = true;
    iceShard.pivot = { 50.0f, 16.0f };

    if (!loadAnimation(renderer, iceShard,
        "assets/vfx/projectiles/ice-shard-flight/sprite-sheet.png")
        || !loadPlayerEffects(renderer)
        || !loadEnemyEffects(renderer)
        || !loadAdditionalEffects(renderer)
        || !loadActorSprites(renderer)
        || !loadBackgrounds(renderer))
    {
        return false;
    }

    colorProjectileEffects();
    colorImpactEffects();

    return true;
}
const Animation& getIceShardAnimation()
{
    return iceShard;
}

const Animation& getIceCastAnimation()
{
    return iceCast;
}

const Animation& getIceImpactAnimation()
{
    return iceImpact;
}

const Animation& getFrozenChillAnimation()
{
    return frozenChill;
}
const Animation& getProjectileAnimation(VfxType type)
{
    if (type == VfxType::Ice)
        return iceShard;

    return enemyShots[static_cast<int>(type)];
}
const Animation& getEffectAnimation(EffectType type)
{
    return effects[static_cast<int>(type)];
}
void destroyAssets()
{
    SDL_DestroyTexture(iceShard.texture);
    SDL_DestroyTexture(iceCast.texture);
    SDL_DestroyTexture(iceImpact.texture);
    SDL_DestroyTexture(frozenChill.texture);

    iceShard.texture = nullptr;
    iceCast.texture = nullptr;
    iceImpact.texture = nullptr;
    frozenChill.texture = nullptr;

    for (Animation& animation : enemyShots)
    {
        SDL_DestroyTexture(animation.texture);
        animation.texture = nullptr;
    }

    for (Animation& animation : effects)
    {
        SDL_DestroyTexture(animation.texture);
        animation.texture = nullptr;
    }

    for (Animation& actor : actors)
    {
        SDL_DestroyTexture(actor.texture);
        actor.texture = nullptr;
    }

    for (Animation& bg : backgrounds)
    {
        SDL_DestroyTexture(bg.texture);
        bg.texture = nullptr;
    }
}
