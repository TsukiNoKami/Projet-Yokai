#include "jeu.h"
#include <algorithm>
#include <cmath>

Game createGame()
{
    Game game{};
    game.player.rect = {380.0f, 500.0f, 40.0f, 40.0f};
    game.player.speed = 300.0f;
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
Projectile createProjectile(const Game& game)
{
    const Player& player = game.player;
    Projectile projectile{};
    projectile.damage = player.damage;
    if (game.direction == ScrollDirection::Vertical)
    {
        projectile.rect = {player.rect.x + player.rect.w / 2.0f - 3.0f,
            player.rect.y - 16.0f, 6.0f, 16.0f};
        projectile.velocityY = -player.projectileSpeed;
    }
    else
    {
        projectile.rect = {player.rect.x + player.rect.w,
            player.rect.y + player.rect.h / 2.0f - 3.0f, 16.0f, 6.0f};
        projectile.velocityX = player.projectileSpeed;
    }
    return projectile;
}
void updateShooting(Game& game, float deltaTime)
{
    Player& player = game.player;
    const bool* keys = SDL_GetKeyboardState(nullptr);
    player.shootCooldown -= deltaTime;
    if (!keys[SDL_SCANCODE_SPACE])
    {
        player.shootCooldown = std::max(0.0f, player.shootCooldown);
        return;
    }
    while (player.shootCooldown <= 0.0f)
    {
        game.projectiles.push_back(createProjectile(game));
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
void updateGame(Game& game, float deltaTime)
{
    if (game.state != GameState::Playing) return;
    movePlayer(game.player, deltaTime);
    updateProjectiles(game, deltaTime);
    updateShooting(game, deltaTime);
}
