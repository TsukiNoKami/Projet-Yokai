#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include "enemy.h"
#include "level.h"
#include "animation.h"
#include "vfx.h"
#include "assets.h"

constexpr int WINDOW_WIDTH = 800;
constexpr int WINDOW_HEIGHT = 600;

enum class GameState { MainMenu, Controls, Credits, Playing, Paused, UpgradeSelection, Victory, GameOver };
enum class ScrollDirection { Vertical, Horizontal };
enum class Rarity { Common, Uncommon, Rare, Epic, Legendary };
enum class UpgradeType { Damage, AttackSpeed, MovementSpeed, MaxHealth, Multishot };

struct Upgrade
{
    UpgradeType type;
    Rarity rarity;
    float value;
};

constexpr int MAX_LEVELS = 2;

struct Projectile
{
    SDL_FRect rect;
    float velocityX;
    float velocityY;
    float damage;
    bool destroyed = false;
    bool sinusoidal = false;
    float elapsedTime = 0.0f;
    float waveAmplitude = 0.0f;
    float waveFrequency = 0.0f;
    AnimationState animation{};
    VfxType vfxType = VfxType::Ice;
};

struct Player
{
    SDL_FRect rect;
    float speed;
    int health = 3;
    int maxHealth = 3;
    int experience = 0;
    int experienceRequired = 100;
    int upgradeLevel = 1;
    int multishot = 1;
    float damage = 10.0f;
    float attackSpeed = 4.0f;
    float projectileSpeed = 550.0f;
    float invulnerabilityTimer = 0.0f;
    float shootCooldown = 0.0f;
    AnimationState animation{};
    ActorType animationType = ActorType::Idle;
};

struct Game
{
    Player player;
    std::vector<Projectile> projectiles;
    std::vector<Projectile> enemyProjectiles;
    std::vector<Upgrade> availableUpgrades;
    int selectedUpgrade = 0;
    bool menuKeyPressed = false;
    std::vector<EnemyState> enemies;
    GameState state = GameState::MainMenu;
    ScrollDirection direction = ScrollDirection::Vertical;
    int score = 0;
    int level = 1;
    float distance = 0.0f;
    float levelLength = 5000.0f;
    float enemySpawnTimer = 0.0f;
    float enemySpawnInterval = 1.0f;
    float elapsedTime = 0.0f;
    float difficulty = 1.0f;
    bool bossSpawned = false;
    bool bossDefeated = false;
    float bossSpawnTime = 60.0f;
    float mouseX = 0.0f;
    float mouseY = 0.0f;
    bool mouseShooting = false;
    LevelData levelData;
    std::size_t nextSpawnIndex = 0;
    std::string levelErrorMessage;
    int selectedMenu = 0;
    bool quitRequested = false;
    int selectedPause = 0;
    bool escapeKeyPressed = false;
    bool debugMode = false;
    bool debugKeyPressed = false;
    float frameTime = 0.0f;
    float fps = 0.0f;
    float updateTime = 0.0f;
    float renderTime = 0.0f;
    float farBackgroundOffset = 0.0f;
    float nearBackgroundOffset = 0.0f;
    int selectedEndMenu = 0;
    std::vector<VisualEffect> effects;
};

Game createGame();
void updateGame(Game& game, float deltaTime);
int getOrochiPhase(const EnemyState& enemy);
bool isOrochiInPosition(const Game& game, const EnemyState& enemy);
void spawnEnemyCast(Game& game, const EnemyState& enemy,
    EffectType type, float angle);