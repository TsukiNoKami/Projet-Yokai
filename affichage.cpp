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
SDL_Color getEnemyColor(EnemyType type)
{
    switch (type)
    {
    case EnemyType::Kitsune:
        return { 80, 157, 255, 255 };

    case EnemyType::Tengu:
        return { 255, 38, 126, 255 };

    case EnemyType::Oni:
        return { 255, 52, 77, 255 };

    case EnemyType::Orochi:
        return { 255, 209, 102, 255 };
    }

    return { 255, 255, 255, 255 };
}
void renderEnemies(SDL_Renderer* renderer, const Game& game)
{
    for (const EnemyState& enemy : game.enemies)
    {
        SDL_Color color = getEnemyColor(enemy.type);

        SDL_SetRenderDrawColor(renderer,
            color.r, color.g, color.b, color.a);

        SDL_RenderFillRect(renderer, &enemy.rect);
    }
}
void renderEnemyProjectiles(SDL_Renderer* renderer, const Game& game)
{
    SDL_SetRenderDrawColor(renderer, 255, 140, 0, 255);

    for (const Projectile& projectile : game.enemyProjectiles)
    {
        SDL_RenderFillRect(renderer, &projectile.rect);
    }
}
SDL_Color getRarityColor(Rarity rarity)
{
    switch (rarity)
    {
    case Rarity::Common: return { 180, 180, 180, 255 };
    case Rarity::Uncommon: return { 60, 220, 100, 255 };
    case Rarity::Rare: return { 60, 140, 255, 255 };
    case Rarity::Epic: return { 170, 70, 255, 255 };
    case Rarity::Legendary: return { 255, 190, 40, 255 };
    }

    return { 255, 255, 255, 255 };
}
const char* getUpgradeName(UpgradeType type)
{
    switch (type)
    {
    case UpgradeType::Damage: return "DEGATS";
    case UpgradeType::AttackSpeed: return "CADENCE";
    case UpgradeType::MovementSpeed: return "VITESSE";
    case UpgradeType::MaxHealth: return "VIE MAX";
    case UpgradeType::Multishot: return "MULTISHOT";
    }

    return "UNKNOWN";
}
const char* getRarityName(Rarity rarity)
{
    switch (rarity)
    {
    case Rarity::Common: return "COMMON";
    case Rarity::Uncommon: return "UNCOMMON";
    case Rarity::Rare: return "RARE";
    case Rarity::Epic: return "EPIC";
    case Rarity::Legendary: return "LEGENDARY";
    }

    return "UNKNOWN";
}
void drawUpgradeCard(SDL_Renderer* renderer,
    const Upgrade& upgrade, float x, bool selected)
{
    SDL_FRect card = { x, 200.0f, 200.0f, 220.0f };
    SDL_Color color = getRarityColor(upgrade.rarity);

    SDL_SetRenderDrawColor(renderer, 25, 28, 45, 255);
    SDL_RenderFillRect(renderer, &card);

    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);
    SDL_RenderRect(renderer, &card);

    if (selected)
    {
        SDL_FRect border = { x - 4, 196, 208, 228 };
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderRect(renderer, &border);
    }

    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);
    SDL_RenderDebugText(renderer, x + 20, 230, getRarityName(upgrade.rarity));
    SDL_RenderDebugText(renderer, x + 20, 280, getUpgradeName(upgrade.type));

    char value[32];

    if (upgrade.type == UpgradeType::MaxHealth
        || upgrade.type == UpgradeType::Multishot)
    {
        std::snprintf(value, sizeof(value), "+%d",
            static_cast<int>(upgrade.value));
    }
    else
    {
        std::snprintf(value, sizeof(value), "+%.2f", upgrade.value);
    }
    SDL_RenderDebugText(renderer, x + 20, 330, value);
}
void drawUpgradeSelection(SDL_Renderer* renderer, const Game& game)
{
    SDL_SetRenderDrawColor(renderer, 12, 14, 25, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDebugText(renderer, 300, 120, "LEVEL UP !");
    SDL_RenderDebugText(renderer, 260, 150, "CHOISIS TON AMELIORATION");

    for (int i = 0; i < static_cast<int>(game.availableUpgrades.size()); i++)
    {
        float x = 70.0f + i * 230.0f;

        drawUpgradeCard(renderer, game.availableUpgrades[i],
            x, i == game.selectedUpgrade);
    }

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDebugText(renderer, 250, 470, "Q / D : NAVIGATION");
    SDL_RenderDebugText(renderer, 250, 490, "ENTREE : VALIDER");
}
void drawBossHealthBar(SDL_Renderer* renderer, const Game& game)
{
    for (const EnemyState& enemy : game.enemies)
    {
        if (enemy.type != EnemyType::Orochi)
            continue;

        float ratio = enemy.health / enemy.maxHealth;

        SDL_FRect background = { 200.0f, 65.0f, 400.0f, 18.0f };
        SDL_FRect healthBar = { 200.0f, 65.0f, 400.0f * ratio, 18.0f };

        SDL_SetRenderDrawColor(renderer, 50, 20, 20, 255);
        SDL_RenderFillRect(renderer, &background);

        SDL_SetRenderDrawColor(renderer, 220, 40, 40, 255);
        SDL_RenderFillRect(renderer, &healthBar);

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderRect(renderer, &background);

        SDL_RenderDebugText(renderer, 376.0f, 50.0f, "OROCHI");

        break;
    }
}
void drawCrosshair(SDL_Renderer* renderer, const Game& game)
{
    float x = game.mouseX;
    float y = game.mouseY;

    if (x < 0 || x > WINDOW_WIDTH ||
        y < 0 || y > WINDOW_HEIGHT)
        return;

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

    SDL_RenderLine(renderer, x - 8, y, x - 3, y);
    SDL_RenderLine(renderer, x + 3, y, x + 8, y);
    SDL_RenderLine(renderer, x, y - 8, x, y - 3);
    SDL_RenderLine(renderer, x, y + 3, x, y + 8);
}
void renderFrame(SDL_Renderer* renderer, const Game& game)
{
    SDL_SetRenderDrawColor(renderer, 9, 11, 25, 255);
    SDL_RenderClear(renderer);

    renderEnemies(renderer, game);
    renderProjectiles(renderer, game);
    renderEnemyProjectiles(renderer, game);
    renderPlayer(renderer, game.player);
    renderHUD(renderer, game);

    if (game.state == GameState::UpgradeSelection)
    {
        drawUpgradeSelection(renderer, game);
    }

    drawBossHealthBar(renderer, game);
    SDL_FRect border = {
    1.0f,
    1.0f,
    WINDOW_WIDTH - 2.0f,
    WINDOW_HEIGHT - 2.0f
    };

    SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
    SDL_RenderRect(renderer, &border);
    if (game.state == GameState::Playing)
        drawCrosshair(renderer, game);
    SDL_RenderPresent(renderer);
}
