#pragma once

class GameEngine;
class DatabaseManager;

// Creates and initializes the database and game engine.
//
// On success:
// - Returns true.
// - Transfers ownership of both objects to the caller.
// - The caller must destroy GameEngine before DatabaseManager.
//
// On failure:
// - Returns false.
// - Both output pointers are nullptr.
// - Any partially constructed objects are cleaned up.
class GameInitializer
{
public:
    static bool initialize(
        GameEngine*& engine,
        DatabaseManager*& db);
};