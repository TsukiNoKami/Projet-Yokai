#pragma once
#include <SDL3/SDL.h>

enum class EnemyType
{
    Kitsune,
    Tengu,
    Oni,
    Orochi
};

struct EnemyStats
{
    float speed;
    float health;
    int scoreReward;
    int experienceReward;
    float width;
    float height;
};

struct EnemyState
{
    SDL_FRect rect;
    EnemyType type;
    float speed;
    float health;
    float maxHealth;
    int scoreReward;
    int experienceReward;
};

void createEnemy(EnemyState& enemy, EnemyType type, float x, float y);