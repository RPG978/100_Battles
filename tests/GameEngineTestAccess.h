#pragma once

#include "GameEngine.h"

class GameEngineTestAccess
{
public:
    static void setForceEncounterFailure(
        GameEngine& engine,
        bool value)
    {
        engine.forceEncounterFailure = value;
    }

    static void setTestEnemy(
        GameEngine& engine,
        const Enemy& enemy)
    {
        if (engine.state == GameState::Combat)
            return;

        engine.currentEnemy = nullptr;
        engine.enemies.clear();
        engine.enemies.emplace(1, enemy);
    }
};