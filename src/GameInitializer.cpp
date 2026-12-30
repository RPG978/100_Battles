#include "GameInitializer.h"

#include "GameEngine.h"
#include "DatabaseManager.h"

#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>

bool GameInitializer::initialize(
    GameEngine*& engine,
    DatabaseManager*& db)
{
    engine = nullptr;
    db = nullptr;

    const std::filesystem::path dbPath = "data/game.db";

    if (!std::filesystem::is_regular_file(dbPath))
    {
        std::cerr
            << "[ERROR] Required game database not found: "
            << dbPath << '\n';

        return false;
    }

    try
    {
        auto database =
            std::make_unique<DatabaseManager>(dbPath.string());

        if (!database->isOpen())
            return false;

        auto gameEngine =
            std::make_unique<GameEngine>(database.get());

        gameEngine->loadWorld();

        // Transfer ownership only after successful initialization.
        db = database.release();
        engine = gameEngine.release();

        return true;
    }
    catch (const std::exception& ex)
    {
        std::cerr
            << "[ERROR] Game initialization failed: "
            << ex.what() << '\n';

        return false;
    }
}
