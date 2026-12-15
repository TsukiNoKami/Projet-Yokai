#include "affichage.h"
#include <algorithm>
#include <cstdio>

void renderPlayer(SDL_Renderer* renderer, const Player& player)
{
    if (player.invulnerabilityTimer > 0.0f)
    {
        int blink = static_cast<int>(player.invulnerabilityTimer * 10.0f);

        if (blink % 2 == 0) return;
    }

    SDL_SetRenderDrawColor(renderer, 0, 229, 255, 255);
    SDL_RenderFillRect(renderer, &player.rect);
}
void renderProgressBar(SDL_Renderer* renderer, SDL_FRect rect,
    float progress, SDL_Color color)
{
    SDL_SetRenderDrawColor(renderer, 48, 38, 62, 255);
    SDL_RenderFillRect(renderer, &rect);
    rect.w *= std::clamp(progress, 0.0f, 1.0f);
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(renderer, &rect);
}
void renderHealth(SDL_Renderer* renderer, const Player& player)
{
    SDL_SetRenderDrawColor(renderer, 255, 38, 126, 255);
    for (int i = 0; i < player.health; i++)
    {
        SDL_FRect heart = {20.0f + i * 25.0f, 40.0f, 20.0f, 15.0f};
        SDL_RenderFillRect(renderer, &heart);
    }
}
void renderScore(SDL_Renderer* renderer, const Game& game)
{
    char text[64];
    std::snprintf(text, sizeof(text), "SCORE : %06d", game.score);
    SDL_SetRenderDrawColor(renderer, 255, 209, 102, 255);
    SDL_RenderDebugText(renderer, 650, 20, text);
}
void renderLevel(SDL_Renderer* renderer, const Game& game)
{
    char text[64];
    std::snprintf(text, sizeof(text), "NIVEAU %d", game.level);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDebugText(renderer, 365, 20, text);
    renderProgressBar(renderer, {280, 40, 240, 8},
        game.distance / game.levelLength, {0, 229, 255, 255});
}
void renderExperience(SDL_Renderer* renderer, const Player& player)
{
    float progress = static_cast<float>(player.experience) / player.experienceRequired;
    renderProgressBar(renderer, {280, 575, 240, 8}, progress, {151, 71, 255, 255});
}
void renderHUD(SDL_Renderer* renderer, const Game& game)
{
    renderHealth(renderer, game.player);
    renderScore(renderer, game);
    renderLevel(renderer, game);
    renderExperience(renderer, game.player);
}
void renderProjectiles(SDL_Renderer* renderer, const Game& game)
{
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (const Projectile& projectile : game.projectiles)
    {
        SDL_FRect glow = projectile.rect;
        glow.x -= 4.0f;
        glow.y -= 4.0f;
        glow.w += 8.0f;
        glow.h += 8.0f;
        SDL_SetRenderDrawColor(renderer, 0, 229, 255, 50);
        SDL_RenderFillRect(renderer, &glow);
        SDL_SetRenderDrawColor(renderer, 0, 229, 255, 255);
        SDL_RenderFillRect(renderer, &projectile.rect);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
void renderEnemies(SDL_Renderer* renderer, const Game& game)
{
    SDL_SetRenderDrawColor(renderer, 80, 200, 255, 255);

    for (const EnemyState& enemy : game.enemies)
    {
        SDL_RenderFillRect(renderer, &enemy.rect);
    }
}
void renderFrame(SDL_Renderer* renderer, const Game& game)
{
    SDL_SetRenderDrawColor(renderer, 9, 11, 25, 255);
    SDL_RenderClear(renderer);
    renderEnemies(renderer, game);
    renderProjectiles(renderer, game);
    renderPlayer(renderer, game.player);
    renderHUD(renderer, game);
    SDL_RenderPresent(renderer);
}
