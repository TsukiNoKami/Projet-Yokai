#include "jeu.h"
#include "upgrade.h"
#include "boss.h"
#include "menu.h"
#include "audio.h"
#include "assets.h"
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

    game.player.rect = { 380.0f, 500.0f, 40.0f, 40.0f };
    game.player.speed = 300.0f;
    game.direction = ScrollDirection::Vertical;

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
void updatePlayerAnimation(Player& player, bool moving, float deltaTime)
{
    ActorType type = moving ? ActorType::Walk : ActorType::Idle;

    if (player.animationType != type)
    {
        player.animationType = type;
        player.animation = {};
    }

    updateAnimation(player.animation,
        getActorAnimation(type), deltaTime);
}
void movePlayer(Player& player, float deltaTime)
{
    SDL_FRect previousRect = player.rect;
    keepPlayerInBounds(player);
    bool moving = player.rect.x != previousRect.x
        || player.rect.y != previousRect.y;
    updatePlayerAnimation(player, moving, deltaTime);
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
void spawnPlayerCast(Game& game, float angle)
{
    const SDL_FRect& rect = game.player.rect;

    float offsetX = std::cos(angle) * 20.0f;
    float offsetY = std::sin(angle) * 20.0f;

    float x = rect.x + rect.w / 2.0f + offsetX;
    float y = rect.y + rect.h / 2.0f + offsetY;

    spawnEffect(game.effects, getIceCastAnimation(),
        x, y, 0.7f, angle * 57.295779513);

    VisualEffect& effect = game.effects.back();

    effect.followPlayer = true;
    effect.offset = { offsetX, offsetY };
}
void firePlayerProjectiles(Game& game)
{
    int count = game.player.multishot;
    float angle = getPlayerAimAngle(game);
    spawnPlayerCast(game, angle);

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
        playShootSound();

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
    const Animation& animation = getIceShardAnimation();

    for (Projectile& projectile : game.projectiles)
    {
        projectile.rect.x += projectile.velocityX * deltaTime;
        projectile.rect.y += projectile.velocityY * deltaTime;

        updateAnimation(projectile.animation, animation, deltaTime);
    }

    auto& projectiles = game.projectiles;

    projectiles.erase(std::remove_if(projectiles.begin(),
        projectiles.end(), isProjectileOutside), projectiles.end());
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
    {
        game.bossSpawned = true;
        playEventSound(SoundEvent::Boss);
    }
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
void checkProjectileHit(Game& game,
    Projectile& projectile, EnemyState& enemy)
{
    if (projectile.destroyed || enemy.health <= 0.0f) return;

    if (!SDL_HasRectIntersectionFloat(
        &projectile.rect, &enemy.rect)) return;

    if (!isEnemyInvulnerable(game, enemy))
    {
        enemy.health -= projectile.damage;
        playImpactSound();

        float x = projectile.rect.x + projectile.rect.w / 2.0f;
        float y = projectile.rect.y + projectile.rect.h / 2.0f;

        double angle = std::atan2(projectile.velocityY,
            projectile.velocityX) * 57.295779513;

        spawnEffect(game.effects, getIceImpactAnimation(),
            x, y, 0.65f, angle);
    }

    projectile.destroyed = true;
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
EffectType getEnemyDeathEffect(EnemyType type)
{
    switch (type)
    {
    case EnemyType::Kitsune: return EffectType::FireImpact;
    case EnemyType::Tengu: return EffectType::ShurikenImpact;
    case EnemyType::Oni: return EffectType::ShadowImpact;
    case EnemyType::Orochi: return EffectType::RadiantBurst;
    }

    return EffectType::HitSpark;
}
void spawnEnemyDeathEffect(Game& game, const EnemyState& enemy)
{
    float x = enemy.rect.x + enemy.rect.w / 2.0f;
    float y = enemy.rect.y + enemy.rect.h / 2.0f;

    EffectType type = getEnemyDeathEffect(enemy.type);
    const Animation& animation = getEffectAnimation(type);

    float scale = enemy.rect.h / animation.frameHeight * 1.4f;

    spawnEffect(game.effects, animation, x, y, scale);

    if (enemy.type == EnemyType::Orochi)
    {
        spawnEffect(game.effects,
            getEffectAnimation(EffectType::Shockwave),
            x, y, 2.5f);
    }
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
            spawnEnemyDeathEffect(game, enemy);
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
    playEventSound(SoundEvent::Damage);
    spawnEffect(game.effects, getEffectAnimation(EffectType::HitSpark),
        player.rect.x + player.rect.w / 2.0f,
        player.rect.y + player.rect.h / 2.0f, 0.8f);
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
    float angle, float speed, VfxType type)
{
    Projectile projectile{};

    projectile.rect = { x - 4.0f, y - 4.0f, 8.0f, 8.0f };
    projectile.velocityX = std::cos(angle) * speed;
    projectile.velocityY = std::sin(angle) * speed;
    projectile.damage = 1.0f;
    projectile.vfxType = type;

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
void spawnEnemyCast(Game& game, const EnemyState& enemy,
    EffectType type, float angle)
{
    float x = enemy.rect.x + enemy.rect.w / 2.0f;
    float y = enemy.rect.y + enemy.rect.h / 2.0f;

    spawnEffect(game.effects, getEffectAnimation(type),
        x, y, 0.8f, angle * 57.295779513);
}
void fireFanPattern(Game& game, const EnemyState& enemy)
{
    float x = enemy.rect.x + enemy.rect.w / 2.0f;
    float y = enemy.rect.y + enemy.rect.h / 2.0f;

    float angle = getAngleToPlayer(game, enemy);
    spawnEnemyCast(game, enemy, EffectType::FireCast, angle);

    int projectileCount = 3;
    float spread = 0.30f;

    for (int i = 0; i < projectileCount; i++)
    {
        float offset = (i - (projectileCount - 1) / 2.0f)
            * spread;

        fireEnemyProjectile(game, x, y,
            angle + offset, 180.0f, VfxType::Fire);
    }
}
void fireAimedPattern(Game& game, const EnemyState& enemy)
{
    float x = enemy.rect.x + enemy.rect.w / 2.0f;
    float y = enemy.rect.y + enemy.rect.h / 2.0f;
    float angle = getAngleToPlayer(game, enemy);

    bool isBoss = enemy.type == EnemyType::Orochi;

    VfxType type = isBoss
        ? VfxType::Arcane : VfxType::Shadow;

    EffectType cast = isBoss
        ? EffectType::ArcaneCast : EffectType::ShadowCast;

    spawnEnemyCast(game, enemy, cast, angle);

    fireEnemyProjectile(game, x, y, angle, 300.0f, type);
}
void updateOniBurst(Game& game, EnemyState& enemy,
    float deltaTime)
{
    float interval = enemy.type == EnemyType::Orochi ? 3.2f : 2.0f;

    if (enemy.burstShotsRemaining == 0)
    {
        if (enemy.shootTimer < interval)
            return;

        enemy.shootTimer -= interval;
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

    fireEnemyProjectile(game, x, y,
        angle, 200.0f, VfxType::Shuriken);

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

        updateAnimation(projectile.animation,
            getProjectileAnimation(projectile.vfxType), deltaTime);

        if (projectile.sinusoidal)
        {
            moveSinusoidalProjectile(projectile, deltaTime);
        }
    }

    auto& projectiles = game.enemyProjectiles;

    projectiles.erase(std::remove_if(projectiles.begin(),
        projectiles.end(), isProjectileOutside), projectiles.end());
}
EffectType getProjectileImpact(VfxType type)
{
    switch (type)
    {
    case VfxType::Fire: return EffectType::FireImpact;
    case VfxType::Shuriken: return EffectType::ShurikenImpact;
    case VfxType::Shadow: return EffectType::ShadowImpact;
    case VfxType::Arcane: return EffectType::ArcaneImpact;
    case VfxType::Holy: return EffectType::HolyImpact;
    default: return EffectType::HitSpark;
    }
}
void spawnEnemyProjectileImpact(Game& game,
    const Projectile& projectile)
{
    float x = projectile.rect.x + projectile.rect.w / 2.0f;
    float y = projectile.rect.y + projectile.rect.h / 2.0f;

    double angle = std::atan2(projectile.velocityY,
        projectile.velocityX) * 57.295779513;

    EffectType type = getProjectileImpact(projectile.vfxType);

    spawnEffect(game.effects, getEffectAnimation(type),
        x, y, 0.65f, angle);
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
            spawnEnemyProjectileImpact(game, projectile);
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
    game.effects.clear();

    game.distance = 0.0f;
    game.elapsedTime = 0.0f;
    game.nextSpawnIndex = 0;
    game.enemySpawnTimer = 0.0f;
    game.farBackgroundOffset = 0.0f;
    game.nearBackgroundOffset = 0.0f;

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
bool handleLevelEnd(Game& game)
{
    if (!isLevelFinished(game)) return false;

    if (game.bossDefeated)
    {
        game.projectiles.clear();
        game.enemyProjectiles.clear();

        const auto* burst = &getEffectAnimation(EffectType::RadiantBurst);
        const auto* wave = &getEffectAnimation(EffectType::Shockwave);

        for (const VisualEffect& effect : game.effects)
        {
            if (effect.animation == burst || effect.animation == wave)
                return true;
        }
    }

    checkVictory(game);
    return true;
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
    float length = std::max(1.0f, game.levelLength);

    game.farBackgroundOffset = std::clamp(
        game.distance / length, 0.0f, 1.0f);

    float speed = game.levelData.scrollSpeed * 0.6f;

    float period = static_cast<float>(
        game.direction == ScrollDirection::Vertical
        ? WINDOW_HEIGHT : WINDOW_WIDTH);

    game.nearBackgroundOffset = std::fmod(
        game.nearBackgroundOffset + speed * deltaTime, period);
}
void updateAttachedEffects(Game& game)
{
    const SDL_FRect& rect = game.player.rect;

    float x = rect.x + rect.w / 2.0f;
    float y = rect.y + rect.h / 2.0f;

    for (VisualEffect& effect : game.effects)
    {
        if (!effect.followPlayer) continue;

        effect.position.x = x + effect.offset.x;
        effect.position.y = y + effect.offset.y;
    }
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
    updateEffects(game.effects, deltaTime);
    if (game.bossDefeated && handleLevelEnd(game)) return;
    updateParallax(game, deltaTime);
    updateDifficulty(game, deltaTime);
    updateInvulnerability(game.player, deltaTime);
    movePlayer(game.player, deltaTime);
    updateAttachedEffects(game);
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
    if (handleLevelEnd(game)) return;
    checkLevelUp(game);
}