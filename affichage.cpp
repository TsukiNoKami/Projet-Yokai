#include "affichage.h"
#include "boss.h"
#include "assets.h"
#include <algorithm>
#include <cstdio>
#include <cmath>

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
        SDL_FRect heart = { 20.0f + i * 25.0f, 40.0f, 20.0f, 15.0f };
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
    renderProgressBar(renderer, { 280, 40, 240, 8 },
        game.distance / game.levelLength, { 0, 229, 255, 255 });
}
void renderExperience(SDL_Renderer* renderer, const Player& player)
{
    float progress = static_cast<float>(player.experience) / player.experienceRequired;
    renderProgressBar(renderer, { 280, 575, 240, 8 }, progress, { 151, 71, 255, 255 });
}
void renderHUD(SDL_Renderer* renderer, const Game& game)
{
    renderHealth(renderer, game.player);
    renderScore(renderer, game);
    renderLevel(renderer, game);
    renderExperience(renderer, game.player);
}
void renderAnimatedProjectile(SDL_Renderer* renderer,
    const Projectile& projectile, float scale)
{
    const Animation& animation =
        getProjectileAnimation(projectile.vfxType);

    SDL_FRect source = getAnimationSource(
        animation, projectile.animation);

    SDL_FPoint pivot = {
        animation.pivot.x * scale,
        animation.pivot.y * scale
    };

    SDL_FRect destination = {
        projectile.rect.x + projectile.rect.w / 2.0f - pivot.x,
        projectile.rect.y + projectile.rect.h / 2.0f - pivot.y,
        animation.frameWidth * scale,
        animation.frameHeight * scale
    };

    double angle = std::atan2(projectile.velocityY,
        projectile.velocityX) * 57.295779513;

    SDL_RenderTextureRotated(renderer, animation.texture,
        &source, &destination, angle, &pivot, SDL_FLIP_NONE);
}
void renderProjectiles(SDL_Renderer* renderer, const Game& game)
{
    for (const Projectile& projectile : game.projectiles)
    {
        renderAnimatedProjectile(renderer, projectile, 0.65f);
    }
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
float getProjectileScale(VfxType type)
{
    switch (type)
    {
    case VfxType::Fire: return 0.55f;
    case VfxType::Shuriken: return 0.90f;
    case VfxType::Shadow: return 0.50f;
    case VfxType::Arcane: return 0.45f;
    case VfxType::Holy: return 0.50f;
    default: return 0.65f;
    }
}
void renderEnemyProjectiles(SDL_Renderer* renderer, const Game& game)
{
    for (const Projectile& projectile : game.enemyProjectiles)
    {
        renderAnimatedProjectile(renderer, projectile,
            getProjectileScale(projectile.vfxType));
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
    case UpgradeType::AttackSpeed: return "CADENCE DE TIR";
    case UpgradeType::MovementSpeed: return "VITESSE";
    case UpgradeType::MaxHealth: return "VIE MAXIMALE";
    case UpgradeType::Multishot: return "TIR MULTIPLE";
    }

    return "INCONNU";
}
const char* getRarityName(Rarity rarity)
{
    switch (rarity)
    {
    case Rarity::Common: return "COMMUN";
    case Rarity::Uncommon: return "PEU COMMUN";
    case Rarity::Rare: return "RARE";
    case Rarity::Epic: return "EPIQUE";
    case Rarity::Legendary: return "LEGENDAIRE";
    }

    return "INCONNU";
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
    SDL_RenderDebugText(renderer, 328, 120, "NIVEAU SUPERIEUR !");
    SDL_RenderDebugText(renderer, 308, 150, "CHOISIS TON AMELIORATION");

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
SDL_Color getOrochiPhaseColor(const EnemyState& enemy)
{
    switch (getOrochiPhase(enemy))
    {
    case 1: return { 255, 220, 60, 255 };
    case 2: return { 255, 140, 30, 255 };
    case 3: return { 255, 40, 40, 255 };
    default: return { 255, 255, 255, 255 };
    }
}
void drawOrochiShield(SDL_Renderer* renderer, const EnemyState& enemy)
{
    SDL_SetRenderDrawColor(renderer, 80, 200, 255, 255);

    SDL_FRect shield = {
        enemy.rect.x - 8.0f,
        enemy.rect.y - 8.0f,
        enemy.rect.w + 16.0f,
        enemy.rect.h + 16.0f
    };

    SDL_RenderRect(renderer, &shield);

    SDL_RenderDebugText(renderer, enemy.rect.x,
        enemy.rect.y - 24.0f, "INVULNERABLE");
}
void drawChaosGap(SDL_Renderer* renderer, const EnemyState& enemy)
{
    constexpr float PI = 3.14159265f;
    constexpr float LENGTH = 1000.0f;

    float x = enemy.rect.x + enemy.rect.w / 2.0f;
    float y = enemy.rect.y + enemy.rect.h / 2.0f;

    float angle = enemy.specialAttackAngle + PI / 18.0f;

    SDL_SetRenderDrawColor(renderer, 80, 255, 160, 255);

    for (int i = -1; i <= 1; i += 2)
    {
        float edge = angle + i * PI / 9.0f;

        SDL_RenderLine(renderer, x, y,
            x + std::cos(edge) * LENGTH,
            y + std::sin(edge) * LENGTH);
    }
}
void drawChaosWarning(SDL_Renderer* renderer, const EnemyState& enemy)
{
    if (!enemy.specialAttackActive) return;

    drawChaosGap(renderer, enemy);

    if (!enemy.attackWarning) return;

    SDL_SetRenderDrawColor(renderer, 255, 80, 80, 255);

    SDL_RenderDebugText(renderer, 340.0f, 105.0f,
        "SOLEIL DU CHAOS");

    SDL_SetRenderDrawColor(renderer, 80, 255, 160, 255);

    SDL_RenderDebugText(renderer, 320.0f, 125.0f,
        "REPEREZ LE PASSAGE LIBRE");
}
void drawOrochiWarning(SDL_Renderer* renderer, const EnemyState& enemy)
{
    if (!enemy.attackWarning)
        return;

    SDL_Color color = getOrochiPhaseColor(enemy);

    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);

    for (int i = 1; i <= 3; i++)
    {
        float offset = i * 4.0f;

        SDL_FRect aura = {
            enemy.rect.x - offset,
            enemy.rect.y - offset,
            enemy.rect.w + offset * 2.0f,
            enemy.rect.h + offset * 2.0f
        };

        SDL_RenderRect(renderer, &aura);
    }
}
void drawBossHealthBar(SDL_Renderer* renderer, const Game& game)
{
    for (const EnemyState& enemy : game.enemies)
    {
        if (enemy.type != EnemyType::Orochi)
            continue;

        float ratio = static_cast<float>(enemy.health) / enemy.maxHealth;
        SDL_Color color = getOrochiPhaseColor(enemy);

        SDL_FRect background = { 200.0f, 65.0f, 400.0f, 18.0f };
        SDL_FRect healthBar = { 200.0f, 65.0f, 400.0f * ratio, 18.0f };

        SDL_SetRenderDrawColor(renderer, 50, 20, 20, 255);
        SDL_RenderFillRect(renderer, &background);

        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);
        SDL_RenderFillRect(renderer, &healthBar);

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderRect(renderer, &background);
        SDL_RenderDebugText(renderer, 376.0f, 50.0f, "OROCHI");

        SDL_RenderDebugTextFormat(renderer, 610.0f, 70.0f,
            "PHASE %d", getOrochiPhase(enemy));

        if (!isOrochiInPosition(game, enemy))
            drawOrochiShield(renderer, enemy);

        drawOrochiWarning(renderer, enemy);
        drawChaosWarning(renderer, enemy);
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
void drawLevelError(SDL_Renderer* renderer, const Game& game)
{
    if (game.levelErrorMessage.empty()) return;

    SDL_SetRenderDrawColor(renderer, 255, 80, 80, 255);
    SDL_RenderDebugText(renderer, 40, 430,
        game.levelErrorMessage.c_str());

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDebugText(renderer, 40, 450,
        "Corrigez le fichier TXT puis selectionnez JOUER.");
}
void drawMainMenu(SDL_Renderer* renderer, const Game& game)
{
    const char* options[] = {
        "JOUER", "COMMANDES", "CREDITS", "QUITTER"
    };

    SDL_SetRenderDrawColor(renderer, 255, 215, 100, 255);
    SDL_RenderDebugText(renderer, 332, 150, "ROYAUME DES YOKAI");

    for (int i = 0; i < 4; i++)
    {
        bool selected = game.selectedMenu == i;
        float y = 250.0f + i * 40.0f;

        if (selected)
            SDL_SetRenderDrawColor(renderer, 0, 220, 255, 255);
        else
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

        SDL_RenderDebugText(renderer, 360, y, options[i]);

        if (selected)
            SDL_RenderDebugText(renderer, 340, y, ">");
    }

    SDL_SetRenderDrawColor(renderer, 150, 150, 150, 255);
    SDL_RenderDebugText(renderer, 292, 500, "Z/S : NAVIGATION - ENTREE : OK");

    drawLevelError(renderer, game);
}
void drawPauseMenu(SDL_Renderer* renderer, const Game& game)
{
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 180);
    SDL_RenderFillRect(renderer, nullptr);

    SDL_SetRenderDrawColor(renderer, 255, 215, 100, 255);
    SDL_RenderDebugText(renderer, 380, 200, "PAUSE");

    const char* options[] = { "REPRENDRE", "MENU PRINCIPAL" };

    for (int i = 0; i < 2; i++)
    {
        bool selected = game.selectedPause == i;

        SDL_SetRenderDrawColor(renderer,
            selected ? 0 : 255, 255, 255, 255);

        SDL_RenderDebugText(renderer, 344, 280.0f + i * 40.0f, options[i]);

        if (selected)
            SDL_RenderDebugText(renderer, 324, 280.0f + i * 40.0f, ">");
    }

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void drawControls(SDL_Renderer* renderer)
{
    SDL_SetRenderDrawColor(renderer, 255, 215, 100, 255);
    SDL_RenderDebugText(renderer, 364, 100, "COMMANDES");

    const char* controls[] = {
        "Z Q S D       : Deplacement",
        "SOURIS        : Viser",
        "CLIC GAUCHE   : Tir directionnel",
        "ESPACE        : Tir classique",
        "ECHAP         : Pause / Reprendre",
        "Z / S         : Navigation menu",
        "Q / D         : Choix amelioration",
        "ENTREE        : Validation"
    };

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

    for (int i = 0; i < 8; i++)
        SDL_RenderDebugText(renderer, 250, 180.0f + i * 35.0f, controls[i]);

    SDL_SetRenderDrawColor(renderer, 150, 150, 150, 255);
    SDL_RenderDebugText(renderer, 304, 520, "ECHAP : RETOUR AU MENU");
}
const char* getEnemyName(EnemyType type)
{
    switch (type)
    {
    case EnemyType::Kitsune: return "KITSUNE";
    case EnemyType::Tengu: return "TENGU";
    case EnemyType::Oni: return "ONI";
    case EnemyType::Orochi: return "OROCHI";
    default: return "INCONNU";
    }
}
void drawNextSpawn(SDL_Renderer* renderer, const Game& game)
{
    if (game.nextSpawnIndex >= game.levelData.spawns.size())
    {
        SDL_RenderDebugText(renderer, 20, 270, "APPARITION : TERMINE");
        return;
    }

    const EnemySpawn& spawn = game.levelData.spawns[game.nextSpawnIndex];

    SDL_RenderDebugTextFormat(renderer, 20, 270,
        "APPARITION : %s", getEnemyName(spawn.type));

    SDL_RenderDebugTextFormat(renderer, 20, 290,
        "DISTANCE : %.1f", spawn.distance);

    SDL_RenderDebugTextFormat(renderer, 20, 310,
        "COULOIR : %d", spawn.lane);
}
void drawDebug(SDL_Renderer* renderer, const Game& game)
{
    SDL_FRect background = { 10, 100, 280, 260 };

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 200);
    SDL_RenderFillRect(renderer, &background);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    SDL_SetRenderDrawColor(renderer, 100, 255, 100, 255);

    SDL_RenderDebugText(renderer, 20, 110, "DEBUG - F3");
    SDL_RenderDebugTextFormat(renderer, 20, 130, "FPS : %.1f", game.fps);
    SDL_RenderDebugTextFormat(renderer, 20, 150,
        "IMAGE : %.2f ms", game.frameTime);
    SDL_RenderDebugTextFormat(renderer, 20, 170,
        "DISTANCE : %.1f", game.distance);
    SDL_RenderDebugTextFormat(renderer, 20, 190,
        "ENNEMIS : %zu", game.enemies.size());
    SDL_RenderDebugTextFormat(renderer, 20, 210,
        "TIRS JOUEUR : %zu", game.projectiles.size());
    SDL_RenderDebugTextFormat(renderer, 20, 230,
        "TIRS ENNEMIS : %zu", game.enemyProjectiles.size());
    SDL_RenderDebugTextFormat(renderer, 20, 250,
        "MISE A JOUR : %.3f ms", game.updateTime);
    SDL_RenderDebugTextFormat(renderer, 20.0f, 330.0f,
        "RENDU : %.2f ms", game.renderTime);

    drawNextSpawn(renderer, game);
}
void drawFarBackground(SDL_Renderer* renderer, const Game& game)
{
    SDL_SetRenderDrawColor(renderer, 25, 30, 55, 255);

    for (int i = 0; i < 6; i++)
    {
        float x = i * 200.0f - game.farBackgroundOffset;

        SDL_FRect mountain = { x, 120.0f, 140.0f, 480.0f };

        SDL_RenderFillRect(renderer, &mountain);
    }
}
void drawNearBackground(SDL_Renderer* renderer, const Game& game)
{
    SDL_SetRenderDrawColor(renderer, 40, 45, 70, 255);

    for (int i = 0; i < 7; i++)
    {
        float x = i * 160.0f - game.nearBackgroundOffset;

        SDL_FRect pillar = { x, 350.0f, 45.0f, 250.0f };

        SDL_RenderFillRect(renderer, &pillar);
    }
}
void drawParallax(SDL_Renderer* renderer, const Game& game)
{
    drawFarBackground(renderer, game);
    drawNearBackground(renderer, game);
}
void drawEndTitle(SDL_Renderer* renderer, const Game& game)
{
    bool victory = game.state == GameState::Victory;

    if (victory)
        SDL_SetRenderDrawColor(renderer, 80, 255, 150, 255);
    else
        SDL_SetRenderDrawColor(renderer, 255, 70, 70, 255);

    SDL_RenderDebugText(renderer, 368, 150,
        victory ? "VICTOIRE" : "DEFAITE");

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

    SDL_RenderDebugTextFormat(renderer, 344, 200,
        "Score final : %d", game.score);
}
void drawEndOptions(SDL_Renderer* renderer, const Game& game)
{
    const char* options[] = {
        "Rejouer",
        "Menu principal"
    };

    for (int i = 0; i < 2; i++)
    {
        bool selected = game.selectedEndMenu == i;

        if (selected)
            SDL_SetRenderDrawColor(renderer, 0, 255, 255, 255);
        else
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

        SDL_RenderDebugText(renderer, 340,
            300.0f + i * 40.0f, options[i]);
    }
}
void drawEndMenu(SDL_Renderer* renderer, const Game& game)
{
    drawEndTitle(renderer, game);
    drawEndOptions(renderer, game);

    SDL_SetRenderDrawColor(renderer, 150, 150, 150, 255);

    SDL_RenderDebugText(renderer, 288, 500,
        "Z/S : Naviguer | Entree : Valider");
}
void renderFrame(SDL_Renderer* renderer, const Game& game)
{
    SDL_SetRenderDrawColor(renderer, 9, 11, 25, 255);
    SDL_RenderClear(renderer);

    if (game.state == GameState::MainMenu)
    {
        drawMainMenu(renderer, game);
        SDL_RenderPresent(renderer);
        return;
    }

    if (game.state == GameState::Controls)
    {
        drawControls(renderer);
        SDL_RenderPresent(renderer);
        return;
    }

    if (game.state == GameState::Victory ||
        game.state == GameState::GameOver)
    {
        drawEndMenu(renderer, game);
        SDL_RenderPresent(renderer);
        return;
    }

    drawParallax(renderer, game);
    renderEnemies(renderer, game);
    renderProjectiles(renderer, game);
    renderEnemyProjectiles(renderer, game);
    renderPlayer(renderer, game.player);
    renderEffects(renderer, game.effects);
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
    if (game.state == GameState::Paused)
        drawPauseMenu(renderer, game);
    if (game.debugMode)
        drawDebug(renderer, game);
    SDL_RenderPresent(renderer);
}
