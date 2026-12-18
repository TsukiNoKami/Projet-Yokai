#pragma once
#include "animation.h"
#include "assets.h"
#include <cmath>

bool loadAssets(SDL_Renderer* renderer);
void destroyAssets();

const Animation& getIceShardAnimation();
const Animation& getIceCastAnimation();
const Animation& getIceImpactAnimation();
const Animation& getFrozenChillAnimation();
enum class VfxType { Ice, Fire, Shuriken, Shadow, Arcane, Holy, Count };
const Animation& getProjectileAnimation(VfxType type);
enum class EffectType {
	FireCast,
	ShadowCast,
	ArcaneCast,
	HolyCast,
	FireImpact,
	ShurikenImpact,
	ShadowImpact,
	ArcaneImpact,
	HolyImpact,
	BurningAura,
	MagicCircle,
	CursedRune,
	Shockwave,
	AegisWard,
	RadiantBurst,
	HitSpark,
	Count
};
const Animation& getEffectAnimation(EffectType type);
enum class ActorType { Idle, Walk, Kitsune, Oni, Tengu, Orochi, Count };
const Animation& getActorAnimation(ActorType type);
SDL_Texture* getBackgroundTexture(int level);