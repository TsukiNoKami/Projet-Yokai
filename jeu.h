#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include "enemy.h"

constexpr int WINDOW_WIDTH = 800;
constexpr int WINDOW_HEIGHT = 600;
enum class GameState { MainMenu, Playing, Paused, UpgradeSelection, Victory, GameOver };
enum class ScrollDirection { Vertical, Horizontal };
enum class Rarity { Common, Uncommon, Rare, Epic, Legendary };
enum class UpgradeType { Damage, AttackSpeed, MovementSpeed, MaxHealth, Multishot };
struct Upgrade { UpgradeType type; Rarity rarity; float value; };
struct Projectile
{
    SDL_FRect rect;
    float velocityX;
    float velocityY;
    float damage;
    bool destroyed = false;
};
struct Player
{
    SDL_FRect rect;
    float speed;
    int health = 5;
    int maxHealth = 5;
    int experience = 0;
    int experienceRequired = 100;
    float damage = 10.0f;
    float attackSpeed = 4.0f;
    float projectileSpeed = 550.0f;
    float invulnerabilityTimer = 0.0f;
    float shootCooldown = 0.0f;
};
struct Game
{
    Player player;
    std::vector<Projectile> projectiles;
    std::vector<EnemyState> enemies;
    GameState state = GameState::Playing;
    ScrollDirection direction = ScrollDirection::Vertical;
    int score = 0;
    int level = 1;
    float distance = 0.0f;
    float levelLength = 5000.0f;
    float enemySpawnTimer = 0.0f;
    float enemySpawnInterval = 1.0f;
};
Game createGame();
void updateGame(Game& game, float deltaTime);
