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
    int burstShotsRemaining = 0;
    float burstTimer = 0.0f;
    float spawnPosition = 0.0f;
    float movementTime = 0.0f;
    float shootTimer = 0.0f;
    float spiralAngle = 0.0f;
    float spiralTimer = 0.0f;
    float circularAngle = 0.0f;
    bool attackWarning = false;
    bool specialAttackUsed = false;
    bool specialAttackActive = false;
    float specialAttackTimer = 0.0f;
    int specialWavesRemaining = 0;
    float specialAttackAngle = 0.0f;
    int previousPhase = 0;
};

void createEnemy(EnemyState& enemy, EnemyType type, float x, float y);
EnemyStats getEnemyStats(EnemyType type);