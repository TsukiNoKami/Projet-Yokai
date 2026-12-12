#include "enemy.h"

EnemyStats getEnemyStats(EnemyType type)
{
    switch (type)
    {
    case EnemyType::Kitsune:
        return { 150.0f, 20.0f, 100, 20, 36, 36 };
    case EnemyType::Tengu:
        return { 110.0f, 30.0f, 200, 30, 44, 44 };
    case EnemyType::Oni:
        return { 70.0f, 60.0f, 350, 50, 60, 60 };
    case EnemyType::Orochi:
        return { 40.0f, 500.0f, 2000, 200, 160, 100 };
    }
    return {};
}

void createEnemy(EnemyState& enemy, EnemyType type, float x, float y)
{
    EnemyStats stats = getEnemyStats(type);

    enemy.rect = { x, y, stats.width, stats.height };
    enemy.type = type;
    enemy.speed = stats.speed;
    enemy.health = stats.health;
    enemy.maxHealth = stats.health;
    enemy.scoreReward = stats.scoreReward;
    enemy.experienceReward = stats.experienceReward;
}