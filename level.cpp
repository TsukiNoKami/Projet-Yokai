#include "level.h"
#include <fstream>
#include <sstream>
#include <cmath>
#include <unordered_map>

enum class LevelCommand
{
    Title,
    Speed,
    Length,
    Spawn,
    Unknown
};
LevelCommand getLevelCommand(const std::string& command)
{
    static const std::unordered_map<std::string, LevelCommand> commands = {
        { "TITLE", LevelCommand::Title },
        { "SPEED", LevelCommand::Speed },
        { "LENGTH", LevelCommand::Length },
        { "SPAWN", LevelCommand::Spawn }
    };

    auto it = commands.find(command);

    if (it == commands.end()) return LevelCommand::Unknown;

    return it->second;
}
bool parseEnemyType(const std::string& name, EnemyType& type)
{
    static const std::unordered_map<std::string, EnemyType> types = {
        { "Kitsune", EnemyType::Kitsune },
        { "Tengu", EnemyType::Tengu },
        { "Oni", EnemyType::Oni },
        { "Orochi", EnemyType::Orochi }
    };

    auto it = types.find(name);

    if (it == types.end()) return false;

    type = it->second;
    return true;
}
bool levelError(const std::string& filename, int line,
    const std::string& message, std::string& error)
{
    error = filename + " - Ligne "
        + std::to_string(line) + " : " + message;

    return false;
}
bool parseSpawn(std::istringstream& stream, LevelData& level,
    std::string& message)
{
    EnemySpawn spawn{};
    std::string name;
    std::string extra;

    if (!(stream >> name >> spawn.distance >> spawn.lane)
        || (stream >> extra))
    {
        message = "Apparition invalide.";
        return false;
    }

    if (!parseEnemyType(name, spawn.type))
    {
        message = "Ennemi inconnu : " + name;
        return false;
    }

    if (!std::isfinite(spawn.distance) || spawn.distance < 0)
    {
        message = "Distance invalide.";
        return false;
    }

    if (spawn.lane < 0 || spawn.lane >= LANE_COUNT)
    {
        message = "Couloir invalide (0 a 7).";
        return false;
    }

    if (!level.spawns.empty()
        && spawn.distance < level.spawns.back().distance)
    {
        message = "Distances non croissantes.";
        return false;
    }

    level.spawns.push_back(spawn);
    return true;
}
bool parsePositiveNumber(std::istringstream& stream, float& value)
{
    std::string extra;

    if (!(stream >> value) || (stream >> extra))
        return false;

    return std::isfinite(value) && value > 0.0f;
}
bool parseLevelLine(const std::string& line, LevelData& level,
    std::string& message)
{
    std::istringstream stream(line);
    std::string command;

    if (!(stream >> command) || command[0] == '#')
        return true;

    switch (getLevelCommand(command))
    {
    case LevelCommand::Title:
        if (!level.title.empty()) break;
        std::getline(stream >> std::ws, level.title);
        if (!level.title.empty()) return true;
        break;

    case LevelCommand::Speed:
        if (level.scrollSpeed != 0.0f) break;
        if (parsePositiveNumber(stream, level.scrollSpeed)) return true;
        break;

    case LevelCommand::Length:
        if (level.length != 0.0f) break;
        if (parsePositiveNumber(stream, level.length)) return true;
        break;

    case LevelCommand::Spawn:
        return parseSpawn(stream, level, message);

    default:
        break;
    }

    message = "Instruction invalide ou dupliquee : " + command;
    return false;
}
bool validateLevel(const LevelData& level, std::string& message)
{
    if (level.title.empty())
        message = "Titre manquant.";
    else if (level.scrollSpeed <= 0.0f)
        message = "Vitesse manquante.";
    else if (level.length <= 0.0f)
        message = "Longueur manquante.";
    else if (level.spawns.empty())
        message = "Aucun ennemi programme.";
    else if (level.spawns.back().distance > level.length)
        message = "Apparition apres la fin du niveau.";
    else
        return true;

    return false;
}
bool loadLevel(const std::string& filename,
    LevelData& level, std::string& error)
{
    std::ifstream file(filename);
    error.clear();

    if (!file.is_open())
        return levelError(filename, 0, "Fichier introuvable.", error);

    LevelData loadedLevel{};
    std::string line;
    std::string message;
    int lineNumber = 0;

    while (std::getline(file, line))
    {
        lineNumber++;

        if (!parseLevelLine(line, loadedLevel, message))
            return levelError(filename, lineNumber, message, error);
    }

    if (file.bad())
        return levelError(filename, lineNumber, "Erreur de lecture.", error);

    if (!validateLevel(loadedLevel, message))
        return levelError(filename, lineNumber, message, error);

    level = loadedLevel;
    return true;
}