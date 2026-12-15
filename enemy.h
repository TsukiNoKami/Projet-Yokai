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
    float spawnPosition = 0.0f;
    float movementTime = 0.0f;
};

void createEnemy(EnemyState& enemy, EnemyType type, float x, float y);
EnemyStats getEnemyStats(EnemyType type);