#include "GameInitializer.h"
#include <filesystem>
#include <iostream>

bool GameInitializer::initialize(
    GameEngine*& engine,
    DatabaseManager*& db)
{
    const std::filesystem::path dbPath = "data/game.db";

    if (!std::filesystem::is_regular_file(dbPath))
    {
        std::cerr
            << "[ERROR] Required game database not found: "
            << dbPath << '\n';

        return false;
    }

    db = new DatabaseManager(dbPath.string());

    if (!db->isOpen())
    {
        delete db;
        db = nullptr;
        return false;
    }

    engine = new GameEngine(db);
    engine->loadWorld();

    return true;
}