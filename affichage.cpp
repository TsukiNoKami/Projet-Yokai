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
        int blink = static_cast<int>(
            player.invulnerabilityTimer * 10.0f);

        if (blink % 2 == 0) return;
    }

    const Animation& animation =
        getActorAnimation(player.animationType);

    SDL_FRect source = getAnimationSource(
        animation, player.animation);

    SDL_RenderTexture(renderer, animation.texture,
        &source, &player.rect);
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
void drawHeart(SDL_Renderer* renderer, float x, float y, bool filled)
{
    const char* pixels[] = {
        "0110110",
        "1111111",
        "1111111",
        "0111110",
        "0011100",
        "0001000"
    };

    if (filled)
        SDL_SetRenderDrawColor(renderer, 255, 55, 110, 255);
    else
        SDL_SetRenderDrawColor(renderer, 65, 40, 65, 255);

    for (int row = 0; row < 6; row++)
    {
        for (int col = 0; col < 7; col++)
        {
            if (pixels[row][col] != '1') continue;

            SDL_FRect pixel{ x + col * 3.0f,
                y + row * 3.0f, 3.0f, 3.0f };

            SDL_RenderFillRect(renderer, &pixel);
        }
    }
}
void renderHealth(SDL_Renderer* renderer, const Player& player)
{
    SDL_SetRenderDrawColor(renderer, 255, 215, 100, 255);
    SDL_RenderDebugText(renderer, 20, 15, "VITALITE");

    for (int i = 0; i < player.maxHealth; i++)
    {
        float x = 20.0f + static_cast<float>(i) * 26.0f;
        drawHeart(renderer, x, 30.0f, i < player.health);
    }
}
void renderScore(SDL_Renderer* renderer, const Game& game)
{
    char text[32];
    std::snprintf(text, sizeof(text), "%06d", game.score);

    SDL_SetRenderDrawColor(renderer, 200, 200, 220, 255);
    SDL_RenderDebugText(renderer, 700, 12, "SCORE");

    SDL_SetRenderDrawColor(renderer, 255, 215, 100, 255);
    SDL_SetRenderScale(renderer, 2.0f, 2.0f);
    SDL_RenderDebugText(renderer, 342, 14, text);
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
}
void renderLevel(SDL_Renderer* renderer, const Game& game)
{
    const char* title = game.level == 1
        ? "SANCTUAIRE DES ESPRITS"
        : "ROYAUME DES TENEBRES";

    float x = 400.0f - static_cast<float>(SDL_strlen(title)) * 4.0f;

    SDL_SetRenderDrawColor(renderer, 255, 215, 100, 255);
    SDL_RenderDebugText(renderer, x, 15, title);

    renderProgressBar(renderer, { 280, 35, 240, 6 },
        game.distance / game.levelLength, { 255, 215, 100, 255 });
}
void renderExperience(SDL_Renderer* renderer, const Player& player)
{
    char text[32];

    std::snprintf(text, sizeof(text),
        "RANG SPIRITUEL %02d", player.upgradeLevel);

    SDL_SetRenderDrawColor(renderer, 255, 215, 100, 255);
    SDL_RenderDebugText(renderer, 332, 552, text);

    float progress = static_cast<float>(player.experience)
        / static_cast<float>(player.experienceRequired);

    renderProgressBar(renderer, { 200, 570, 400, 10 },
        progress, { 151, 71, 255, 255 });

    SDL_FRect border{ 200, 570, 400, 10 };

    SDL_SetRenderDrawColor(renderer, 255, 215, 100, 255);
    SDL_RenderRect(renderer, &border);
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
void drawActor(SDL_Renderer* renderer, ActorType type,
    SDL_FRect source, SDL_FRect destination, double angle = 0.0)
{
    SDL_Texture* texture = getActorAnimation(type).texture;

    SDL_RenderTextureRotated(renderer, texture, &source,
        &destination, angle, nullptr, SDL_FLIP_NONE);
}
SDL_FRect getKitsuneFrame(const EnemyState& enemy, bool vertical)
{
    constexpr int cycle[] = { 0, 1, 2, 1 };

    int index = static_cast<int>(enemy.movementTime * 9.0f) % 4;
    float y = vertical ? 0.0f : 64.0f;

    return { cycle[index] * 64.0f, y, 64, 64 };
}
SDL_FRect getOniFrame(const EnemyState& enemy, bool vertical)
{
    bool entering = vertical ? enemy.rect.y < 120.0f
        : enemy.rect.x > WINDOW_WIDTH - enemy.rect.w - 120.0f;

    int row = entering ? 1 : 0;
    int frame = static_cast<int>(enemy.movementTime * 8.0f) % 4;

    if (enemy.burstShotsRemaining > 0)
    {
        row = 2;
        frame = static_cast<int>(enemy.shootTimer * 16.0f) % 5;
    }

    return { frame * 64.0f, row * 64.0f, 64, 64 };
}
void renderOrochiSprite(SDL_Renderer* renderer,
    SDL_FRect rect, float wave)
{
    rect.y -= wave * 2.0f;
    rect.h += wave * 2.0f;

    drawActor(renderer, ActorType::Orochi,
        { 38, 116, 686, 531 }, rect);
}
void renderEnemies(SDL_Renderer* renderer, const Game& game)
{
    bool vertical = game.direction == ScrollDirection::Vertical;
    for (const EnemyState& enemy : game.enemies)
    {
        SDL_FRect rect = enemy.rect;
        float wave = std::sin(enemy.movementTime * 4.0f);

        switch (enemy.type)
        {
        case EnemyType::Kitsune:
            drawActor(renderer, ActorType::Kitsune,
                getKitsuneFrame(enemy, vertical), rect);
            break;
        case EnemyType::Oni:
            drawActor(renderer, ActorType::Oni,
                getOniFrame(enemy, vertical), rect);
            break;
        case EnemyType::Tengu:
            rect.y += wave * 2.0f;
            drawActor(renderer, ActorType::Tengu,
                { 120, 56, 898, 1026 }, rect);
            break;
        case EnemyType::Orochi:
            renderOrochiSprite(renderer, rect, wave);
            break;
        }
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
void drawBossBar(SDL_Renderer* renderer, const EnemyState& enemy)
{
    float ratio = static_cast<float>(enemy.health)
        / static_cast<float>(enemy.maxHealth);

    SDL_Color color = getOrochiPhaseColor(enemy);

    SDL_FRect background{ 180, 75, 440, 14 };
    SDL_FRect healthBar{ 180, 75, 440 * ratio, 14 };

    SDL_SetRenderDrawColor(renderer, 25, 10, 30, 255);
    SDL_RenderFillRect(renderer, &background);

    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);
    SDL_RenderFillRect(renderer, &healthBar);

    SDL_SetRenderDrawColor(renderer, 255, 215, 100, 255);
    SDL_RenderRect(renderer, &background);

    SDL_RenderLine(renderer, 290, 75, 290, 89);
    SDL_RenderLine(renderer, 400, 75, 400, 89);
}
void drawBossTitle(SDL_Renderer* renderer, const EnemyState& enemy)
{
    SDL_SetRenderDrawColor(renderer, 255, 215, 100, 255);

    SDL_RenderDebugText(renderer, 336, 60, "YAMATA NO OROCHI");

    SDL_RenderDebugTextFormat(renderer, 635, 78,
        "PHASE %d/3", getOrochiPhase(enemy));
}
void drawBossHealthBar(SDL_Renderer* renderer, const Game& game)
{
    for (const EnemyState& enemy : game.enemies)
    {
        if (enemy.type != EnemyType::Orochi) continue;

        drawBossBar(renderer, enemy);
        drawBossTitle(renderer, enemy);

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
void drawMenuBackground(SDL_Renderer* renderer)
{
    SDL_Texture* texture = getBackgroundTexture(2);
    SDL_FRect screen{ 0, 0, 800, 600 };

    if (texture)
        SDL_RenderTexture(renderer, texture, nullptr, &screen);

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 5, 5, 15, 155);
    SDL_RenderFillRect(renderer, &screen);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
void drawMenuButton(SDL_Renderer* renderer,
    const char* text, float y, bool selected)
{
    SDL_FRect button{ 280, y, 240, 40 };

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 10, 10, 25, 210);
    SDL_RenderFillRect(renderer, &button);

    if (selected)
        SDL_SetRenderDrawColor(renderer, 255, 215, 100, 255);
    else
        SDL_SetRenderDrawColor(renderer, 110, 110, 140, 255);

    SDL_RenderRect(renderer, &button);

    float x = 400.0f - SDL_strlen(text) * 4.0f;

    SDL_RenderDebugText(renderer, x, y + 16.0f, text);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
void drawMainMenu(SDL_Renderer* renderer, const Game& game)
{
    drawMenuBackground(renderer);

    SDL_SetRenderDrawColor(renderer, 255, 215, 100, 255);
    SDL_SetRenderScale(renderer, 2.0f, 2.0f);
    SDL_RenderDebugText(renderer, 132, 65, "ROYAUME DES YOKAI");
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);

    SDL_SetRenderDrawColor(renderer, 220, 220, 240, 255);
    SDL_RenderDebugText(renderer, 316, 175, "LA LEGENDE DES ESPRITS");

    const char* options[] = {
        "JOUER", "COMMANDES", "CREDITS", "QUITTER"
    };

    for (int i = 0; i < 4; i++)
    {
        float y = 235.0f + static_cast<float>(i) * 52.0f;
        drawMenuButton(renderer, options[i], y, game.selectedMenu == i);
    }

    SDL_SetRenderDrawColor(renderer, 200, 200, 220, 255);
    SDL_RenderDebugText(renderer, 284, 540, "Z/S : NAVIGATION - ENTREE : OK");

    drawLevelError(renderer, game);
}
void drawPauseMenu(SDL_Renderer* renderer, const Game& game)
{
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 180);
    SDL_RenderFillRect(renderer, nullptr);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    SDL_SetRenderDrawColor(renderer, 255, 215, 100, 255);
    SDL_SetRenderScale(renderer, 2.0f, 2.0f);
    SDL_RenderDebugText(renderer, 180, 90, "PAUSE");
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);

    drawMenuButton(renderer, "REPRENDRE", 260, game.selectedPause == 0);
    drawMenuButton(renderer, "MENU PRINCIPAL", 312, game.selectedPause == 1);

    SDL_SetRenderDrawColor(renderer, 200, 200, 220, 255);
    SDL_RenderDebugText(renderer, 288, 430, "ECHAP : REPRENDRE LA PARTIE");
}
void drawControls(SDL_Renderer* renderer)
{
    drawMenuBackground(renderer);

    SDL_SetRenderDrawColor(renderer, 255, 215, 100, 255);
    SDL_RenderDebugText(renderer, 364, 80, "COMMANDES");

    const char* controls[] = {
        "Z Q S D       : Deplacement",
        "SOURIS        : Viser",
        "CLIC GAUCHE   : Tir directionnel",
        "ESPACE        : Tir classique",
        "ECHAP         : Pause / Reprendre",
        "Z / S         : Navigation menu",
        "Q / D         : Choix amelioration",
        "ENTREE        : Validation",
        "F3            : Mode debug"
    };

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

    float y = 150.0f;

    for (const char* command : controls)
    {
        SDL_RenderDebugText(renderer, 250, y, command);
        y += 35.0f;
    }

    drawMenuButton(renderer, "ECHAP : RETOUR", 510, true);
}
void drawCredits(SDL_Renderer* renderer)
{
    drawMenuBackground(renderer);

    SDL_SetRenderDrawColor(renderer, 255, 215, 100, 255);
    SDL_SetRenderScale(renderer, 2.0f, 2.0f);
    SDL_RenderDebugText(renderer, 172, 45, "CREDITS");
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);

    const char* credits[] = {
        "Conception et programmation : Andy",
        "Projet Gaming Campus - C++ / SDL3",
        "Pretresse : Tidy Forge",
        "Kitsune : Rudy Azuma",
        "Oni : Kelano Studio",
        "Tengu, Orochi et decors : Otomusu",
        "Effets sonores : Otomusu",
        "Effets visuels : PVFX Foundry - Nerijs",
        "Musiques : boucles synthetisees",
        "Sources detaillees dans le README"
    };

    SDL_SetRenderDrawColor(renderer, 230, 230, 240, 255);
    float y = 145.0f;

    for (const char* credit : credits)
    {
        float x = 400.0f - static_cast<float>(SDL_strlen(credit)) * 4.0f;
        SDL_RenderDebugText(renderer, x, y, credit);
        y += 33.0f;
    }

    drawMenuButton(renderer, "ECHAP : RETOUR", 510, true);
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
    SDL_Texture* texture = getBackgroundTexture(game.level);

    float progress = game.farBackgroundOffset;
    bool vertical = game.direction == ScrollDirection::Vertical;

    float height = vertical ? WINDOW_HEIGHT + 180.0f : WINDOW_HEIGHT;
    float width = height * texture->w / texture->h;

    float x = (WINDOW_WIDTH - width)
        * (vertical ? 0.5f : progress);

    float y = (WINDOW_HEIGHT - height) * (1.0f - progress);

    SDL_FRect destination{ x, y, width, height };

    SDL_RenderTexture(renderer, texture, nullptr, &destination);
}
void drawSakuraPetals(SDL_Renderer* renderer, const Game& game)
{
    float time = game.elapsedTime;

    for (int i = 0; i < 40; i++)
    {
        float index = static_cast<float>(i);
        float speed = 35.0f + (i % 5) * 6.0f;

        float x = index * 137.0f + time * 12.0f;
        float y = index * 83.0f + time * speed;

        x += std::sin(time * 1.5f + index) * 10.0f;

        x = std::fmod(x + 800.0f, 800.0f);
        y = std::fmod(y, 600.0f);

        float size = 2.0f + (i % 3) * 0.7f;

        SDL_SetRenderDrawColor(renderer, 255, 155, 195, 190);

        SDL_FRect petal{ x, y, size, size * 0.6f };
        SDL_RenderFillRect(renderer, &petal);
    }
}
void drawNearBackground(SDL_Renderer* renderer, const Game& game)
{
    if (game.level != 1) return;

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    drawSakuraPetals(renderer, game);

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
void drawParallax(SDL_Renderer* renderer, const Game& game)
{
    drawFarBackground(renderer, game);
    drawNearBackground(renderer, game);
}
void drawEndTitle(SDL_Renderer* renderer, const Game& game)
{
    bool victory = game.state == GameState::Victory;
    const char* title = victory ? "VICTOIRE" : "DEFAITE";

    SDL_Color color = victory
        ? SDL_Color{ 255, 215, 100, 255 }
    : SDL_Color{ 255, 70, 90, 255 };

    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);
    SDL_SetRenderScale(renderer, 3.0f, 3.0f);

    float x = 400.0f / 3.0f - SDL_strlen(title) * 4.0f;
    SDL_RenderDebugText(renderer, x, 45, title);
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);

    const char* subtitle = victory
        ? "LE ROYAUME DES ESPRITS EST LIBERE"
        : "LES TENEBRES ONT TRIOMPHE";

    SDL_RenderDebugText(renderer,
        400.0f - SDL_strlen(subtitle) * 4.0f, 190, subtitle);
}
void drawEndOptions(SDL_Renderer* renderer, const Game& game)
{
    drawMenuButton(renderer, "REJOUER", 330, game.selectedEndMenu == 0);
    drawMenuButton(renderer, "MENU PRINCIPAL", 382, game.selectedEndMenu == 1);
}
void drawEndMenu(SDL_Renderer* renderer, const Game& game)
{
    drawMenuBackground(renderer);
    drawEndTitle(renderer, game);

    SDL_SetRenderDrawColor(renderer, 220, 220, 240, 255);
    SDL_RenderDebugText(renderer, 356, 235, "SCORE FINAL");

    SDL_SetRenderDrawColor(renderer, 255, 215, 100, 255);
    SDL_SetRenderScale(renderer, 2.0f, 2.0f);
    SDL_RenderDebugTextFormat(renderer, 176, 132, "%06d", game.score);
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);

    drawEndOptions(renderer, game);

    SDL_SetRenderDrawColor(renderer, 200, 200, 220, 255);
    SDL_RenderDebugText(renderer, 284, 540,
        "Z/S : NAVIGATION - ENTREE : OK");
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

    if (game.state == GameState::Credits)
    {
        drawCredits(renderer);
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