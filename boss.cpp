#include "boss.h"
#include <algorithm>
#include <cmath>

void fireEnemyProjectile(Game& game, float x, float y,
    float angle, float speed, VfxType type);

float getAngleToPlayer(const Game& game, const EnemyState& enemy);

void fireAimedPattern(Game& game, const EnemyState& enemy);

void updateOniBurst(Game& game, EnemyState& enemy, float deltaTime);

void moveOrochi(EnemyState& enemy,
    ScrollDirection direction, float deltaTime)
{
    if (direction == ScrollDirection::Vertical)
    {
        enemy.rect.y = std::min(
            enemy.rect.y + enemy.speed * deltaTime, 60.0f);
    }
    else
    {
        float targetX = WINDOW_WIDTH - enemy.rect.w - 60.0f;

        enemy.rect.x = std::max(
            enemy.rect.x - enemy.speed * deltaTime, targetX);
    }
}
void fireCircularPattern(Game& game, EnemyState& enemy)
{
    constexpr float PI = 3.14159265f;

    const int counts[] = { 24, 36, 48 };
    const float speeds[] = { 210.0f, 240.0f, 270.0f };

    int index = getOrochiPhase(enemy) - 1;
    int count = counts[index];

    float x = enemy.rect.x + enemy.rect.w / 2.0f;
    float y = enemy.rect.y + enemy.rect.h / 2.0f;

    for (int i = 0; i < count; i++)
    {
        float angle = enemy.circularAngle + 2.0f * PI * i / count;

        fireEnemyProjectile(game, x, y,
            angle, speeds[index], VfxType::Arcane);
    }

    enemy.circularAngle += PI / count;
    enemy.circularAngle = std::fmod(enemy.circularAngle, 2.0f * PI);
}
void fireSpiralPattern(Game& game, EnemyState& enemy)
{
    float x = enemy.rect.x + enemy.rect.w / 2.0f;
    float y = enemy.rect.y + enemy.rect.h / 2.0f;

    constexpr float PI = 3.14159265f;

    for (int i = 0; i < 3; i++)
    {
        float angle = enemy.spiralAngle
            + i * (2.0f * PI / 3.0f);

        fireEnemyProjectile(game, x, y,
            angle, 170.0f, VfxType::Shadow);
    }

    enemy.spiralAngle += 0.25f;

    if (enemy.spiralAngle >= 2.0f * PI)
    {
        enemy.spiralAngle -= 2.0f * PI;
    }
}
void fireChaosPattern(Game& game, EnemyState& enemy)
{
    constexpr float PI = 3.14159265f;
    constexpr int PROJECTILE_COUNT = 24;
    constexpr int GAP_SIZE = 4;

    float x = enemy.rect.x + enemy.rect.w / 2.0f;
    float y = enemy.rect.y + enemy.rect.h / 2.0f;

    for (int i = GAP_SIZE; i < PROJECTILE_COUNT; i++)
    {
        float angle = enemy.specialAttackAngle
            + i * (2.0f * PI / PROJECTILE_COUNT);

        fireEnemyProjectile(game, x, y,
            angle, 180.0f, VfxType::Holy);
    }

    enemy.specialAttackAngle += PI / 24.0f;
}
void startChaosAttack(Game& game, EnemyState& enemy)
{
    constexpr float PI = 3.14159265f;
    game.enemyProjectiles.clear();

    enemy.specialAttackUsed = true;
    enemy.specialAttackActive = true;
    enemy.specialAttackTimer = 1.0f;
    enemy.specialWavesRemaining = 5;
    enemy.specialAttackAngle = getAngleToPlayer(game, enemy)
        - PI / 8.0f;

    enemy.attackWarning = true;
    enemy.shootTimer = 0.0f;
    enemy.spiralTimer = 0.0f;

    spawnEnemyCast(game, enemy, EffectType::HolyCast,
        getAngleToPlayer(game, enemy));
}
void updateChaosAttack(Game& game, EnemyState& enemy,
    float deltaTime)
{
    enemy.specialAttackTimer -= deltaTime;

    while (enemy.specialAttackTimer <= 0.0f
        && enemy.specialWavesRemaining > 0)
    {
        enemy.attackWarning = false;

        fireChaosPattern(game, enemy);

        enemy.specialWavesRemaining--;
        enemy.specialAttackTimer += 0.25f;
    }

    if (enemy.specialWavesRemaining == 0)
    {
        enemy.specialAttackActive = false;
        enemy.shootTimer = 0.0f;
        enemy.spiralTimer = 0.0f;
    }
}
int getOrochiPhase(const EnemyState& enemy)
{
    float ratio = static_cast<float>(enemy.health) / enemy.maxHealth;

    if (ratio > 0.50f)
        return 1;

    if (ratio > 0.25f)
        return 2;

    return 3;
}
bool shouldStartChaosAttack(const EnemyState& enemy)
{
    return !enemy.specialAttackUsed
        && getOrochiPhase(enemy) >= 2;
}
void updateOrochiPhaseOne(Game& game, EnemyState& enemy)
{
    enemy.spiralTimer = 0.0f;

    while (enemy.shootTimer >= 0.9f)
    {
        fireCircularPattern(game, enemy);
        fireAimedPattern(game, enemy);

        enemy.shootTimer -= 0.9f;
    }

    enemy.attackWarning = enemy.shootTimer >= 0.5f;
}
void updateOrochiPhaseTwo(Game& game, EnemyState& enemy)
{
    while (enemy.spiralTimer >= 0.09f)
    {
        fireSpiralPattern(game, enemy);
        enemy.spiralTimer -= 0.09f;
    }

    while (enemy.shootTimer >= 1.3f)
    {
        fireCircularPattern(game, enemy);
        fireAimedPattern(game, enemy);

        enemy.shootTimer -= 1.3f;
    }

    enemy.attackWarning = enemy.shootTimer >= 0.9f;
}
void updateOrochiPhaseThree(Game& game, EnemyState& enemy,
    float deltaTime)
{
    while (enemy.spiralTimer >= 0.065f)
    {
        fireSpiralPattern(game, enemy);
        enemy.spiralTimer -= 0.065f;
    }

    enemy.attackWarning = enemy.shootTimer >= 2.8f;

    if (enemy.burstShotsRemaining == 0
        && enemy.shootTimer >= 3.2f)
    {
        fireCircularPattern(game, enemy);
    }

    updateOniBurst(game, enemy, deltaTime);
}
bool isOrochiInPosition(const Game& game,
    const EnemyState& enemy)
{
    if (game.direction == ScrollDirection::Vertical)
    {
        return enemy.rect.y >= 60.0f;
    }

    float targetX = WINDOW_WIDTH - enemy.rect.w - 60.0f;

    return enemy.rect.x <= targetX;
}
bool handleChaosAttack(Game& game, EnemyState& enemy,
    float deltaTime)
{
    if (shouldStartChaosAttack(enemy))
    {
        startChaosAttack(game, enemy);
        return true;
    }

    if (!enemy.specialAttackActive)
        return false;

    updateChaosAttack(game, enemy, deltaTime);

    return true;
}
void updateOrochiPhase(Game& game, EnemyState& enemy)
{
    int phase = getOrochiPhase(enemy);

    if (phase == enemy.previousPhase) return;

    if (enemy.previousPhase != 0)
    {
        spawnEffect(game.effects, getEffectAnimation(EffectType::Shockwave),
            enemy.rect.x + enemy.rect.w / 2.0f,
            enemy.rect.y + enemy.rect.h / 2.0f, 1.8f);
    }

    enemy.previousPhase = phase;
    enemy.shootTimer = 0.0f;
    enemy.spiralTimer = 0.0f;
    enemy.burstTimer = 0.0f;
    enemy.burstShotsRemaining = 0;
    enemy.attackWarning = false;
}
void updateOrochiShooting(Game& game, EnemyState& enemy, float deltaTime)
{
    if (!isOrochiInPosition(game, enemy))
    {
        enemy.shootTimer = 0.0f;
        enemy.spiralTimer = 0.0f;
        return;
    }

    updateOrochiPhase(game, enemy);

    if (handleChaosAttack(game, enemy, deltaTime)) return;

    enemy.spiralTimer += deltaTime;

    switch (getOrochiPhase(enemy))
    {
    case 1:
        updateOrochiPhaseOne(game, enemy);
        break;
    case 2:
        updateOrochiPhaseTwo(game, enemy);
        break;
    case 3:
        updateOrochiPhaseThree(game, enemy, deltaTime);
        break;
    }
}