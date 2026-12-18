#pragma once
#include "jeu.h"

int getOrochiPhase(const EnemyState& enemy);
bool isOrochiInPosition(const Game& game, const EnemyState& enemy);
void updateOrochiShooting(Game& game, EnemyState& enemy, float deltaTime);
void moveOrochi(EnemyState& enemy,
    ScrollDirection direction, float deltaTime);