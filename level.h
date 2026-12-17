#pragma once
#include <string>
#include <vector>
#include "enemy.h"

constexpr int LANE_COUNT = 8;

struct EnemySpawn
{
    EnemyType type;
    float distance;
    int lane;
};

struct LevelData
{
    std::string title;
    float scrollSpeed = 0.0f;
    float length = 0.0f;
    std::vector<EnemySpawn> spawns;
};

bool loadLevel(const std::string& filename,
    LevelData& level, std::string& error);