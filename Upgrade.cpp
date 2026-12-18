#include "upgrade.h"
#include "audio.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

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
    case UpgradeType::Damage: return 2.0f;
    case UpgradeType::AttackSpeed: return 0.5f;
    case UpgradeType::MovementSpeed: return 10.0f;
    case UpgradeType::MaxHealth: return 1.0f;
    case UpgradeType::Multishot: return 1.0f;
    }

    return 0.0f;
}
Upgrade createRandomUpgrade(UpgradeType type, Rarity rarity)
{
    Upgrade upgrade{};
    upgrade.type = type;
    upgrade.rarity = rarity;

    upgrade.value = getUpgradeBaseValue(type)
        * getRarityMultiplier(rarity);

    if (type == UpgradeType::Multishot)
        upgrade.value = rarity == Rarity::Legendary ? 2.0f : 1.0f;

    if (type == UpgradeType::MaxHealth)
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
    auto types = getAvailableUpgradeTypes(game);
    Rarity rarity = getRandomRarity();

    if (rarity < Rarity::Rare)
    {
        types.erase(std::remove(types.begin(), types.end(),
            UpgradeType::Multishot), types.end());
    }

    if (types.empty())
        return createRandomUpgrade(UpgradeType::Damage, rarity);

    return createRandomUpgrade(
        types[std::rand() % types.size()], rarity);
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
        playEventSound(SoundEvent::LevelUp);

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
    const SDL_FRect& rect = game.player.rect;

    spawnEffect(game.effects, getEffectAnimation(EffectType::RadiantBurst),
        rect.x + rect.w / 2.0f, rect.y + rect.h / 2.0f, 1.0f);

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