#include "jeu.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

bool loadCurrentLevel(Game& game)
{
    std::string filename = "levels/level"
        + std::to_string(game.level) + ".txt";

    if (!loadLevel(filename, game.levelData,
        game.levelErrorMessage))
    {
        SDL_Log("%s", game.levelErrorMessage.c_str());
        return false;
    }

    game.distance = 0.0f;
    game.nextSpawnIndex = 0;
    game.levelLength = game.levelData.length;

    return true;
}
bool validateAllLevels(Game& game)
{
    for (int i = 1; i <= MAX_LEVELS; i++)
    {
        LevelData level;
        std::string filename = "levels/level" + std::to_string(i) + ".txt";

        if (!loadLevel(filename, level, game.levelErrorMessage))
            return false;
    }

    return true;
}
Game createGame()
{
    Game game{};
    game.player.rect = {380.0f, 500.0f, 40.0f, 40.0f};
    game.player.speed = 300.0f;
    game.direction = ScrollDirection::Horizontal;
    game.player.rect.x = 60.0f;
    game.player.rect.y = 280.0f;

    if (!validateAllLevels(game))
        return game;

    loadCurrentLevel(game);

    return game;
}
void keepPlayerInBounds(Player& player)
{
    player.rect.x = std::clamp(player.rect.x, 0.0f, WINDOW_WIDTH - player.rect.w);
    player.rect.y = std::clamp(player.rect.y, 0.0f, WINDOW_HEIGHT - player.rect.h);
}
void movePlayer(Player& player, float deltaTime)
{
    const bool* keys = SDL_GetKeyboardState(nullptr);
    float x = 0.0f;
    float y = 0.0f;
    if (keys[SDL_SCANCODE_W]) y -= 1.0f;
    if (keys[SDL_SCANCODE_S]) y += 1.0f;
    if (keys[SDL_SCANCODE_A]) x -= 1.0f;
    if (keys[SDL_SCANCODE_D]) x += 1.0f;
    float length = std::sqrt(x * x + y * y);
    if (length > 0.0f)
    {
        player.rect.x += x / length * player.speed * deltaTime;
        player.rect.y += y / length * player.speed * deltaTime;
    }
    keepPlayerInBounds(player);
}
float getPlayerAimAngle(const Game& game)
{
    const Player& player = game.player;

    if (game.mouseShooting)
    {
        float x = game.mouseX
            - (player.rect.x + player.rect.w / 2.0f);

        float y = game.mouseY
            - (player.rect.y + player.rect.h / 2.0f);

        if (x != 0.0f || y != 0.0f)
            return std::atan2(y, x);
    }

    if (game.direction == ScrollDirection::Vertical)
        return -1.5707963f;

    return 0.0f;
}
Projectile createProjectile(const Game& game)
{
    const Player& player = game.player;
    Projectile projectile{};

    float angle = getPlayerAimAngle(game);

    float x = player.rect.x + player.rect.w / 2.0f;
    float y = player.rect.y + player.rect.h / 2.0f;

    projectile.rect = {
        x - 4.0f + std::cos(angle) * 24.0f,
        y - 4.0f + std::sin(angle) * 24.0f,
        8.0f,
        8.0f
    };

    projectile.velocityX = std::cos(angle)
        * player.projectileSpeed;

    projectile.velocityY = std::sin(angle)
        * player.projectileSpeed;

    projectile.damage = player.damage;

    return projectile;
}
void firePlayerProjectiles(Game& game)
{
    int count = game.player.multishot;
    float angle = getPlayerAimAngle(game);

    for (int i = 0; i < count; i++)
    {
        Projectile projectile = createProjectile(game);

        float offset = (i - (count - 1) / 2.0f)
            * 12.0f;

        projectile.rect.x += -std::sin(angle) * offset;
        projectile.rect.y += std::cos(angle) * offset;

        game.projectiles.push_back(projectile);
    }
}
void updateShooting(Game& game, float deltaTime)
{
    Player& player = game.player;
    const bool* keys = SDL_GetKeyboardState(nullptr);
    player.shootCooldown -= deltaTime;
    if (!keys[SDL_SCANCODE_SPACE] && !game.mouseShooting)
    {
        player.shootCooldown = std::max(0.0f, player.shootCooldown);
        return;
    }
    while (player.shootCooldown <= 0.0f)
    {
        firePlayerProjectiles(game);
        player.shootCooldown += 1.0f / player.attackSpeed;
    }
}
bool isProjectileOutside(const Projectile& projectile)
{
    const SDL_FRect& rect = projectile.rect;
    return rect.x + rect.w < 0.0f || rect.x > WINDOW_WIDTH
        || rect.y + rect.h < 0.0f || rect.y > WINDOW_HEIGHT;
}
void updateProjectiles(Game& game, float deltaTime)
{
    for (Projectile& projectile : game.projectiles)
    {
        projectile.rect.x += projectile.velocityX * deltaTime;
        projectile.rect.y += projectile.velocityY * deltaTime;
    }
    auto& projectiles = game.projectiles;
    projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(),
        isProjectileOutside), projectiles.end());
}
void spawnEnemy(Game& game, EnemyType type, float x, float y)
{
    EnemyState enemy{};
    createEnemy(enemy, type, x, y);

    if (game.direction == ScrollDirection::Vertical)
        enemy.spawnPosition = x;
    else
        enemy.spawnPosition = y;

    enemy.health *= game.difficulty;
    enemy.maxHealth = enemy.health;

    enemy.speed *= std::min(
        1.0f + (game.difficulty - 1.0f) * 0.15f,
        1.6f);

    game.enemies.push_back(enemy);
}
EnemyType getRandomEnemyType()
{
    int chance = std::rand() % 100;

    if (chance < 60)
        return EnemyType::Kitsune;

    if (chance < 90)
        return EnemyType::Tengu;

    return EnemyType::Oni;
}
bool isOniSlotFree(const Game& game, float position)
{
    for (const EnemyState& enemy : game.enemies)
    {
        if (enemy.type == EnemyType::Oni &&
            std::abs(enemy.spawnPosition - position) < 1.0f)
        {
            return false;
        }
    }

    return true;
}
bool spawnOni(Game& game)
{
    float verticalSlots[] = { 120.0f, 370.0f, 620.0f };
    float horizontalSlots[] = { 70.0f, 270.0f, 470.0f };

    bool vertical = game.direction == ScrollDirection::Vertical;

    const float* slots = vertical
        ? verticalSlots : horizontalSlots;

    EnemyStats stats = getEnemyStats(EnemyType::Oni);

    for (int i = 0; i < 3; i++)
    {
        float position = slots[i];

        if (!isOniSlotFree(game, position))
            continue;

        if (vertical)
        {
            spawnEnemy(game, EnemyType::Oni,
                position, -stats.height);
        }
        else
        {
            spawnEnemy(game, EnemyType::Oni,
                WINDOW_WIDTH, position);
        }

        return true;
    }

    return false;
}
void spawnRandomEnemy(Game& game)
{
    EnemyType type = getRandomEnemyType();

    if (type == EnemyType::Oni)
    {
        if (spawnOni(game))
            return;

        type = EnemyType::Kitsune;
    }

    EnemyStats stats = getEnemyStats(type);

    if (game.direction == ScrollDirection::Vertical)
    {
        int maxX = WINDOW_WIDTH - static_cast<int>(stats.width);
        float x = static_cast<float>(std::rand() % (maxX + 1));

        spawnEnemy(game, type, x, -stats.height);
    }
    else
    {
        int maxY = WINDOW_HEIGHT - static_cast<int>(stats.height);
        float y = static_cast<float>(std::rand() % (maxY + 1));

        spawnEnemy(game, type, WINDOW_WIDTH, y);
    }
}
void spawnBoss(Game& game)
{
    game.enemies.clear();
    game.enemyProjectiles.clear();

    EnemyStats stats = getEnemyStats(EnemyType::Orochi);

    if (game.direction == ScrollDirection::Vertical)
    {
        float x = (WINDOW_WIDTH - stats.width) / 2.0f;

        spawnEnemy(game, EnemyType::Orochi, x, -stats.height);
    }
    else
    {
        float y = (WINDOW_HEIGHT - stats.height) / 2.0f;

        spawnEnemy(game, EnemyType::Orochi, WINDOW_WIDTH, y);
    }

    game.bossSpawned = true;
}
void spawnScheduledEnemy(Game& game, const EnemySpawn& spawn)
{
    EnemyStats stats = getEnemyStats(spawn.type);

    if (game.direction == ScrollDirection::Vertical)
    {
        float laneWidth = WINDOW_WIDTH / 8.0f;
        float x = (spawn.lane + 0.5f) * laneWidth;
        x -= stats.width / 2.0f;

        x = std::clamp(x, 0.0f, WINDOW_WIDTH - stats.width);
        spawnEnemy(game, spawn.type, x, -stats.height);
    }
    else
    {
        float laneHeight = WINDOW_HEIGHT / 8.0f;
        float y = (spawn.lane + 0.5f) * laneHeight;
        y -= stats.height / 2.0f;

        y = std::clamp(y, 0.0f, WINDOW_HEIGHT - stats.height);
        spawnEnemy(game, spawn.type, WINDOW_WIDTH, y);
    }

    if (spawn.type == EnemyType::Orochi)
        game.bossSpawned = true;
}
void updateEnemySpawn(Game& game, float deltaTime)
{
    game.distance = std::min(game.levelLength,
        game.distance + game.levelData.scrollSpeed * deltaTime);

    const auto& spawns = game.levelData.spawns;

    while (game.nextSpawnIndex < spawns.size())
    {
        const EnemySpawn& spawn = spawns[game.nextSpawnIndex];

        if (spawn.distance > game.distance)
            break;

        spawnScheduledEnemy(game, spawn);

        game.nextSpawnIndex++;
    }
}
void moveEnemyStraight(EnemyState& enemy,
    ScrollDirection direction, float deltaTime)
{
    if (direction == ScrollDirection::Vertical)
        enemy.rect.y += enemy.speed * deltaTime;
    else
        enemy.rect.x -= enemy.speed * deltaTime;
}
void moveTengu(EnemyState& enemy,
    ScrollDirection direction, float deltaTime)
{
    moveEnemyStraight(enemy, direction, deltaTime);

    float offset = std::sin(enemy.movementTime * 3.0f) * 80.0f;
    float position = enemy.spawnPosition + offset;

    if (direction == ScrollDirection::Vertical)
    {
        enemy.rect.x = std::clamp(
            position, 0.0f, WINDOW_WIDTH - enemy.rect.w);
    }
    else
    {
        enemy.rect.y = std::clamp(
            position, 0.0f, WINDOW_HEIGHT - enemy.rect.h);
    }
}
void moveOni(EnemyState& enemy, ScrollDirection direction,
    float deltaTime)
{
    if (direction == ScrollDirection::Vertical)
    {
        enemy.rect.y = std::min(
            enemy.rect.y + enemy.speed * deltaTime, 120.0f);
    }
    else
    {
        float targetX = WINDOW_WIDTH - enemy.rect.w - 120.0f;

        enemy.rect.x = std::max(
            enemy.rect.x - enemy.speed * deltaTime, targetX);
    }
}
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
void updateEnemies(Game& game, float deltaTime)
{
    for (EnemyState& enemy : game.enemies)
    {
        enemy.movementTime += deltaTime;

        switch (enemy.type)
        {
        case EnemyType::Tengu:
            moveTengu(enemy, game.direction, deltaTime);
            break;

        case EnemyType::Oni:
            moveOni(enemy, game.direction, deltaTime);
            break;

        case EnemyType::Orochi:
            moveOrochi(enemy, game.direction, deltaTime);
            break;

        default:
            moveEnemyStraight(enemy, game.direction, deltaTime);
            break;
        }
    }
}
bool isEnemyOutside(const EnemyState& enemy)
{
    const SDL_FRect& rect = enemy.rect;

    return rect.y > WINDOW_HEIGHT || rect.x + rect.w < 0.0f;
}
void removeOutsideEnemies(Game& game)
{
    auto& enemies = game.enemies;

    enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
        isEnemyOutside), enemies.end());
}
bool isEnemyInvulnerable(const Game& game, const EnemyState& enemy)
{
    return enemy.type == EnemyType::Orochi
        && !isOrochiInPosition(game, enemy);
}
void checkProjectileHit(const Game& game,
    Projectile& projectile, EnemyState& enemy)
{
    if (projectile.destroyed || enemy.health <= 0.0f) return;

    if (SDL_HasRectIntersectionFloat(&projectile.rect, &enemy.rect))
    {
        if (!isEnemyInvulnerable(game, enemy))
        {
            enemy.health -= projectile.damage;
        }

        projectile.destroyed = true;
    }
}
void checkProjectileCollisions(Game& game)
{
    for (Projectile& projectile : game.projectiles)
    {
        for (EnemyState& enemy : game.enemies)
        {
            checkProjectileHit(game, projectile, enemy);

            if (projectile.destroyed) break;
        }
    }
}
bool isProjectileDestroyed(const Projectile& projectile)
{
    return projectile.destroyed;
}
void removeDestroyedProjectiles(Game& game)
{
    auto& projectiles = game.projectiles;

    projectiles.erase(std::remove_if(projectiles.begin(),
        projectiles.end(), isProjectileDestroyed), projectiles.end());
}
bool isEnemyDead(const EnemyState& enemy)
{
    return enemy.health <= 0.0f;
}
void rewardPlayer(Game& game, const EnemyState& enemy)
{
    game.score += enemy.scoreReward;
    game.player.experience += enemy.experienceReward;

    if (enemy.type == EnemyType::Orochi)
    {
        game.bossDefeated = true;
    }
}
void removeDeadEnemies(Game& game)
{
    for (const EnemyState& enemy : game.enemies)
    {
        if (isEnemyDead(enemy))
        {
            rewardPlayer(game, enemy);
        }
    }

    auto& enemies = game.enemies;

    enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
        isEnemyDead), enemies.end());
}
void damagePlayer(Game& game)
{
    Player& player = game.player;

    if (player.invulnerabilityTimer > 0.0f) return;

    player.health--;
    player.invulnerabilityTimer = 2.0f;

    if (player.health <= 0)
    {
        game.state = GameState::GameOver;
    }
}
void checkPlayerCollisions(Game& game)
{
    for (const EnemyState& enemy : game.enemies)
    {
        if (SDL_HasRectIntersectionFloat(&game.player.rect, &enemy.rect))
        {
            damagePlayer(game);
            break;
        }
    }
}
void updateInvulnerability(Player& player, float deltaTime)
{
    player.invulnerabilityTimer = std::max(
        0.0f, player.invulnerabilityTimer - deltaTime);
}
Projectile createEnemyProjectile(const Game& game, const EnemyState& enemy)
{
    Projectile projectile{};
    projectile.rect = { enemy.rect.x + enemy.rect.w / 2.0f - 5.0f,
        enemy.rect.y + enemy.rect.h / 2.0f - 5.0f, 10.0f, 10.0f };

    float x = game.player.rect.x + game.player.rect.w / 2.0f
        - projectile.rect.x - 5.0f;
    float y = game.player.rect.y + game.player.rect.h / 2.0f
        - projectile.rect.y - 5.0f;

    float length = std::sqrt(x * x + y * y);

    if (length > 0.0f)
    {
        projectile.velocityX = x / length * 220.0f;
        projectile.velocityY = y / length * 220.0f;
    }

    projectile.damage = 1.0f;
    return projectile;
}
void fireEnemyProjectile(Game& game, float x, float y,
    float angle, float speed)
{
    Projectile projectile{};

    projectile.rect = { x - 4.0f, y - 4.0f, 8.0f, 8.0f };
    projectile.velocityX = std::cos(angle) * speed;
    projectile.velocityY = std::sin(angle) * speed;
    projectile.damage = 1.0f;
    projectile.destroyed = false;

    game.enemyProjectiles.push_back(projectile);
}
float getAngleToPlayer(const Game& game, const EnemyState& enemy)
{
    float enemyX = enemy.rect.x + enemy.rect.w / 2.0f;
    float enemyY = enemy.rect.y + enemy.rect.h / 2.0f;

    float playerX = game.player.rect.x + game.player.rect.w / 2.0f;
    float playerY = game.player.rect.y + game.player.rect.h / 2.0f;

    return std::atan2(playerY - enemyY, playerX - enemyX);
}
void fireFanPattern(Game& game, const EnemyState& enemy)
{
    float x = enemy.rect.x + enemy.rect.w / 2.0f;
    float y = enemy.rect.y + enemy.rect.h / 2.0f;

    float angle = getAngleToPlayer(game, enemy);

    int projectileCount = 3;
    float spread = 0.30f;

    for (int i = 0; i < projectileCount; i++)
    {
        float offset = (i - (projectileCount - 1) / 2.0f)
            * spread;

        fireEnemyProjectile(game, x, y,
            angle + offset, 180.0f);
    }
}
void fireAimedPattern(Game& game, const EnemyState& enemy)
{
    float x = enemy.rect.x + enemy.rect.w / 2.0f;
    float y = enemy.rect.y + enemy.rect.h / 2.0f;

    float angle = getAngleToPlayer(game, enemy);

    fireEnemyProjectile(game, x, y, angle, 300.0f);
}
void updateOniBurst(Game& game, EnemyState& enemy,
    float deltaTime)
{
    if (enemy.burstShotsRemaining == 0)
    {
        if (enemy.shootTimer < 2.0f)
            return;

        enemy.shootTimer -= 2.0f;
        enemy.burstShotsRemaining = 3;
        enemy.burstTimer = -enemy.shootTimer;
    }
    else
    {
        enemy.burstTimer -= deltaTime;
    }

    while (enemy.burstShotsRemaining > 0
        && enemy.burstTimer <= 0.0f)
    {
        fireAimedPattern(game, enemy);
        enemy.burstShotsRemaining--;
        enemy.burstTimer += 0.15f;
    }
}
void fireSinusoidalPattern(Game& game, const EnemyState& enemy)
{
    float x = enemy.rect.x + enemy.rect.w / 2.0f;
    float y = enemy.rect.y + enemy.rect.h / 2.0f;

    float angle = getAngleToPlayer(game, enemy);

    fireEnemyProjectile(game, x, y, angle, 200.0f);

    Projectile& projectile = game.enemyProjectiles.back();

    projectile.sinusoidal = true;
    projectile.waveAmplitude = 45.0f;
    projectile.waveFrequency = 5.0f;
}
void moveSinusoidalProjectile(Projectile& projectile, float deltaTime)
{
    float previousWave = std::sin(
        projectile.elapsedTime * projectile.waveFrequency);

    projectile.elapsedTime += deltaTime;

    float currentWave = std::sin(
        projectile.elapsedTime * projectile.waveFrequency);

    float offset = (currentWave - previousWave)
        * projectile.waveAmplitude;

    float speed = std::sqrt(
        projectile.velocityX * projectile.velocityX
        + projectile.velocityY * projectile.velocityY);

    if (speed <= 0.0f)
        return;

    projectile.rect.x += -projectile.velocityY / speed * offset;
    projectile.rect.y += projectile.velocityX / speed * offset;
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

        fireEnemyProjectile(game, x, y, angle, speeds[index]);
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

        fireEnemyProjectile(game, x, y, angle, 170.0f);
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

        fireEnemyProjectile(game, x, y, angle, 180.0f);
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

    enemy.attackWarning = enemy.shootTimer >= 1.6f;

    if (enemy.burstShotsRemaining == 0
        && enemy.shootTimer >= 2.0f)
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
void updateOrochiPhase(EnemyState& enemy)
{
    int phase = getOrochiPhase(enemy);

    if (phase == enemy.previousPhase) return;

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

    updateOrochiPhase(enemy);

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
void updateKitsuneShooting(Game& game, EnemyState& enemy)
{
    while (enemy.shootTimer >= 3.0f)
    {
        fireFanPattern(game, enemy);
        enemy.shootTimer -= 3.0f;
    }
}
void updateTenguShooting(Game& game, EnemyState& enemy)
{
    while (enemy.shootTimer >= 1.8f)
    {
        fireSinusoidalPattern(game, enemy);
        enemy.shootTimer -= 1.8f;
    }
}
void updateEnemyShooting(Game& game, float deltaTime)
{
    for (EnemyState& enemy : game.enemies)
    {
        enemy.shootTimer += deltaTime;

        switch (enemy.type)
        {
        case EnemyType::Kitsune:
            updateKitsuneShooting(game, enemy);
            break;
        case EnemyType::Oni:
            updateOniBurst(game, enemy, deltaTime);
            break;
        case EnemyType::Tengu:
            updateTenguShooting(game, enemy);
            break;
        case EnemyType::Orochi:
            updateOrochiShooting(game, enemy, deltaTime);
            break;
        }
    }
}
void updateEnemyProjectiles(Game& game, float deltaTime)
{
    for (Projectile& projectile : game.enemyProjectiles)
    {
        projectile.rect.x += projectile.velocityX * deltaTime;
        projectile.rect.y += projectile.velocityY * deltaTime;
        if (projectile.sinusoidal)
        {
            moveSinusoidalProjectile(projectile, deltaTime);
        }
    }

    auto& projectiles = game.enemyProjectiles;

    projectiles.erase(std::remove_if(projectiles.begin(),
        projectiles.end(), isProjectileOutside), projectiles.end());
}
void checkEnemyProjectileCollisions(Game& game)
{
    for (Projectile& projectile : game.enemyProjectiles)
    {
        if (projectile.destroyed) continue;

        if (SDL_HasRectIntersectionFloat(
            &projectile.rect, &game.player.rect))
        {
            damagePlayer(game);
            projectile.destroyed = true;
        }

        if (game.state == GameState::GameOver) break;
    }
}
void removeDestroyedEnemyProjectiles(Game& game)
{
    auto& projectiles = game.enemyProjectiles;

    projectiles.erase(std::remove_if(projectiles.begin(),
        projectiles.end(), isProjectileDestroyed), projectiles.end());
}
Rarity getRandomRarity()
{
    int chance = std::rand() % 100;

    if (chance < 50) return Rarity::Common;
    if (chance < 75) return Rarity::Uncommon;
    if (chance < 90) return Rarity::Rare;
    if (chance < 98) return Rarity::Epic;

    return Rarity::Legendary;
}
float getRarityMultiplier(Rarity rarity)
{
    switch (rarity)
    {
    case Rarity::Common: return 1.0f;
    case Rarity::Uncommon: return 1.25f;
    case Rarity::Rare: return 1.5f;
    case Rarity::Epic: return 2.0f;
    case Rarity::Legendary: return 3.0f;
    }

    return 1.0f;
}
float getUpgradeBaseValue(UpgradeType type)
{
    switch (type)
    {
    case UpgradeType::Damage: return 1.0f;
    case UpgradeType::AttackSpeed: return 0.25f;
    case UpgradeType::MovementSpeed: return 10.0f;
    case UpgradeType::MaxHealth: return 1.0f;
    case UpgradeType::Multishot: return 1.0f;
    }

    return 0.0f;
}
Upgrade createRandomUpgrade(UpgradeType type)
{
    Upgrade upgrade{};
    upgrade.type = type;
    upgrade.rarity = getRandomRarity();

    if (type == UpgradeType::Multishot
        && upgrade.rarity < Rarity::Rare)
    {
        upgrade.rarity = Rarity::Rare;
    }

    upgrade.value = getUpgradeBaseValue(type)
        * getRarityMultiplier(upgrade.rarity);

    if (type == UpgradeType::Multishot)
        upgrade.value = getRarityMultiplier(upgrade.rarity) - 0.5f;

    if (type == UpgradeType::MaxHealth || type == UpgradeType::Multishot)
        upgrade.value = std::round(upgrade.value);

    return upgrade;
}
bool isUpgradeAvailable(const Player& player, UpgradeType type)
{
    switch (type)
    {
    case UpgradeType::Damage:
        return true;

    case UpgradeType::AttackSpeed:
        return player.attackSpeed < 10.0f;

    case UpgradeType::MovementSpeed:
        return player.speed < 450.0f;

    case UpgradeType::MaxHealth:
        return player.maxHealth < 5;

    case UpgradeType::Multishot:
        return player.multishot < 5;
    }

    return false;
}
bool hasUpgradeType(const Game& game, UpgradeType type)
{
    for (const Upgrade& upgrade : game.availableUpgrades)
    {
        if (upgrade.type == type)
            return true;
    }

    return false;
}
std::vector<UpgradeType> getAvailableUpgradeTypes(const Game& game)
{
    std::vector<UpgradeType> types;

    for (int i = 0; i < 5; i++)
    {
        UpgradeType type = static_cast<UpgradeType>(i);

        if (isUpgradeAvailable(game.player, type)
            && !hasUpgradeType(game, type))
        {
            types.push_back(type);
        }
    }

    return types;
}
Upgrade createAvailableUpgrade(const Game& game)
{
    const auto types = getAvailableUpgradeTypes(game);

    if (types.empty())
        return createRandomUpgrade(UpgradeType::Damage);

    return createRandomUpgrade(types[std::rand() % types.size()]);
}
void generateUpgrades(Game& game)
{
    game.availableUpgrades.clear();
    game.selectedUpgrade = 0;
    game.menuKeyPressed = true;

    for (int i = 0; i < 3; i++)
    {
        game.availableUpgrades.push_back(createAvailableUpgrade(game));
    }
}
void checkLevelUp(Game& game)
{
    Player& player = game.player;

    if (game.state != GameState::Playing) return;

    if (player.experience >= player.experienceRequired)
    {
        player.experience -= player.experienceRequired;
        player.upgradeLevel++;

        player.experienceRequired = static_cast<int>(
            player.experienceRequired * 1.40f);

        generateUpgrades(game);

        game.state = GameState::UpgradeSelection;
    }
}
void applyUpgrade(Player& player, const Upgrade& upgrade)
{
    switch (upgrade.type)
    {
    case UpgradeType::Damage:
        player.damage += upgrade.value;
        break;

    case UpgradeType::AttackSpeed:
        player.attackSpeed = std::min(
            player.attackSpeed + upgrade.value, 10.0f);
        break;

    case UpgradeType::MovementSpeed:
        player.speed = std::min(
            player.speed + upgrade.value, 450.0f);
        break;

    case UpgradeType::MaxHealth:
    {
        int previousMaxHealth = player.maxHealth;

        player.maxHealth = std::min(
            player.maxHealth + static_cast<int>(upgrade.value), 5);

        player.health += player.maxHealth - previousMaxHealth;
        break;
    }

    case UpgradeType::Multishot:
        player.multishot = std::min(
            player.multishot + static_cast<int>(upgrade.value), 5);
        break;
    }
}
void selectUpgrade(Game& game, int index)
{
    if (index < 0) return;
    if (index >= static_cast<int>(game.availableUpgrades.size())) return;

    applyUpgrade(game.player, game.availableUpgrades[index]);

    game.availableUpgrades.clear();
    game.player.invulnerabilityTimer = 2.0f;
    game.state = GameState::Playing;
}
void updateUpgradeSelection(Game& game)
{
    const bool* keys = SDL_GetKeyboardState(nullptr);

    bool left = keys[SDL_SCANCODE_A];
    bool right = keys[SDL_SCANCODE_D];
    bool confirm = keys[SDL_SCANCODE_RETURN];

    if (!left && !right && !confirm)
    {
        game.menuKeyPressed = false;
        return;
    }

    if (game.menuKeyPressed) return;
    game.menuKeyPressed = true;

    if (left)
        game.selectedUpgrade = (game.selectedUpgrade + 2) % 3;
    else if (right)
        game.selectedUpgrade = (game.selectedUpgrade + 1) % 3;
    else if (confirm)
        selectUpgrade(game, game.selectedUpgrade);
}
void updateDifficulty(Game& game, float deltaTime)
{
    game.elapsedTime += deltaTime;

    game.difficulty = 1.0f + game.elapsedTime / 60.0f;

    game.enemySpawnInterval = std::max(
        0.30f, 1.0f / game.difficulty);
}
void resetLevel(Game& game)
{
    game.enemies.clear();
    game.projectiles.clear();
    game.enemyProjectiles.clear();

    game.distance = 0.0f;
    game.elapsedTime = 0.0f;
    game.nextSpawnIndex = 0;
    game.enemySpawnTimer = 0.0f;

    game.bossSpawned = false;
    game.bossDefeated = false;
}
void configureLevel(Game& game)
{
    game.direction = ScrollDirection::Horizontal;
}
void resetPlayerPosition(Game& game)
{
    game.player.rect.x = 60.0f;
    game.player.rect.y = 280.0f;
}
void startNextLevel(Game& game)
{
    game.level++;

    resetLevel(game);
    configureLevel(game);
    resetPlayerPosition(game);

    if (!loadCurrentLevel(game))
    {
        game.state = GameState::MainMenu;
        return;
    }

    game.player.invulnerabilityTimer = 2.0f;
    game.player.shootCooldown = 0.0f;
}
bool isLevelFinished(const Game& game)
{
    if (game.distance < game.levelLength)
        return false;

    if (game.nextSpawnIndex < game.levelData.spawns.size())
        return false;

    if (!game.enemies.empty())
        return false;

    switch (game.levelData.endCondition)
    {
    case LevelEndCondition::Clear:
        return true;

    case LevelEndCondition::Boss:
        return game.bossDefeated;

    default:
        return false;
    }
}
void checkVictory(Game& game)
{
    if (!isLevelFinished(game)) return;

    if (game.level < MAX_LEVELS)
    {
        startNextLevel(game);
        return;
    }

    game.projectiles.clear();
    game.enemyProjectiles.clear();
    game.state = GameState::Victory;
}
void selectMainMenuOption(Game& game)
{
    switch (game.selectedMenu)
    {
    case 0:
        game = createGame();

        if (game.levelErrorMessage.empty())
            game.state = GameState::Playing;
        break;

    case 1:
        game.state = GameState::Controls;
        break;

    case 2:
        game.state = GameState::Credits;
        break;

    case 3:
        game.quitRequested = true;
        break;
    }

    game.menuKeyPressed = true;
}
void updateMainMenu(Game& game)
{
    const bool* keys = SDL_GetKeyboardState(nullptr);

    bool up = keys[SDL_SCANCODE_W];
    bool down = keys[SDL_SCANCODE_S];
    bool confirm = keys[SDL_SCANCODE_RETURN];

    if (!up && !down && !confirm)
    {
        game.menuKeyPressed = false;
        return;
    }

    if (game.menuKeyPressed) return;

    game.menuKeyPressed = true;

    if (up)
        game.selectedMenu = (game.selectedMenu + 3) % 4;
    else if (down)
        game.selectedMenu = (game.selectedMenu + 1) % 4;
    else if (confirm)
        selectMainMenuOption(game);
}
void updateInformationScreen(Game& game)
{
    const bool* keys = SDL_GetKeyboardState(nullptr);

    if (keys[SDL_SCANCODE_ESCAPE])
    {
        game.state = GameState::MainMenu;
        game.menuKeyPressed = true;
    }
}
bool isEscapePressed(Game& game)
{
    const bool* keys = SDL_GetKeyboardState(nullptr);

    bool pressed = keys[SDL_SCANCODE_ESCAPE];
    bool triggered = pressed && !game.escapeKeyPressed;

    game.escapeKeyPressed = pressed;
    return triggered;
}
void togglePause(Game& game)
{
    if (!isEscapePressed(game)) return;

    switch (game.state)
    {
    case GameState::Playing:
        game.state = GameState::Paused;
        game.selectedPause = 0;
        game.menuKeyPressed = true;
        break;

    case GameState::Paused:
        game.state = GameState::Playing;
        break;

    default:
        break;
    }
}
void updatePauseMenu(Game& game)
{
    const bool* keys = SDL_GetKeyboardState(nullptr);

    bool up = keys[SDL_SCANCODE_W];
    bool down = keys[SDL_SCANCODE_S];
    bool confirm = keys[SDL_SCANCODE_RETURN];

    if (!up && !down && !confirm)
    {
        game.menuKeyPressed = false;
        return;
    }

    if (game.menuKeyPressed) return;

    game.menuKeyPressed = true;

    if (up || down)
        game.selectedPause = 1 - game.selectedPause;
    else if (confirm)
        game.state = game.selectedPause == 0
        ? GameState::Playing : GameState::MainMenu;
}
void updateDebug(Game& game, float deltaTime)
{
    const bool* keys = SDL_GetKeyboardState(nullptr);
    bool pressed = keys[SDL_SCANCODE_F3];

    if (pressed && !game.debugKeyPressed)
        game.debugMode = !game.debugMode;

    game.debugKeyPressed = pressed;
    game.frameTime = deltaTime * 1000.0f;
    game.fps = deltaTime > 0.0f ? 1.0f / deltaTime : 0.0f;
}
void updateParallax(Game& game, float deltaTime)
{
    float speed = game.levelData.scrollSpeed;

    game.farBackgroundOffset += speed * 0.2f * deltaTime;
    game.nearBackgroundOffset += speed * 0.6f * deltaTime;

    game.farBackgroundOffset = std::fmod(
        game.farBackgroundOffset, 200.0f);

    game.nearBackgroundOffset = std::fmod(
        game.nearBackgroundOffset, 160.0f);
}
void selectEndMenuOption(Game& game)
{
    switch (game.selectedEndMenu)
    {
    case 0:
        game = createGame();

        if (game.levelErrorMessage.empty())
            game.state = GameState::Playing;

        break;

    case 1:
        game.state = GameState::MainMenu;
        game.selectedMenu = 0;
        break;
    }

    game.menuKeyPressed = true;
}
void updateEndMenu(Game& game)
{
    const bool* keys = SDL_GetKeyboardState(nullptr);

    bool up = keys[SDL_SCANCODE_W];
    bool down = keys[SDL_SCANCODE_S];
    bool confirm = keys[SDL_SCANCODE_RETURN];

    if (!up && !down && !confirm)
    {
        game.menuKeyPressed = false;
        return;
    }

    if (game.menuKeyPressed)
        return;

    game.menuKeyPressed = true;

    if (up || down)
        game.selectedEndMenu = 1 - game.selectedEndMenu;

    if (confirm)
        selectEndMenuOption(game);
}
void updateGame(Game& game, float deltaTime)
{
    updateDebug(game, deltaTime);
    togglePause(game);

    switch (game.state)
    {
    case GameState::MainMenu:
        updateMainMenu(game);
        return;

    case GameState::Controls:
    case GameState::Credits:
        updateInformationScreen(game);
        return;
    case GameState::Paused:
        updatePauseMenu(game);
        return;
    case GameState::Victory:
    case GameState::GameOver:
        updateEndMenu(game);
        return;

    default:
        break;
    }
    if (game.state == GameState::UpgradeSelection)
    {
        updateUpgradeSelection(game);
        return;
    }
    if (game.state != GameState::Playing) return;
    updateParallax(game, deltaTime);
    updateDifficulty(game, deltaTime);
    updateInvulnerability(game.player, deltaTime);
    movePlayer(game.player, deltaTime);
    updateProjectiles(game, deltaTime);
    updateShooting(game, deltaTime);
    updateEnemySpawn(game, deltaTime);
    updateEnemies(game, deltaTime);
    checkProjectileCollisions(game);
    removeDestroyedProjectiles(game);
    removeDeadEnemies(game);
    removeOutsideEnemies(game);
    updateEnemyShooting(game, deltaTime);
    updateEnemyProjectiles(game, deltaTime);
    checkPlayerCollisions(game);
    if (game.state == GameState::GameOver)
        return;
    checkEnemyProjectileCollisions(game);
    removeDestroyedEnemyProjectiles(game);
    if (game.state == GameState::GameOver)
        return;
    int previousLevel = game.level;
    checkVictory(game);
    if (game.state != GameState::Playing ||
        game.level != previousLevel)
        return;
    checkLevelUp(game);
}