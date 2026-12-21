#include <catch2/catch_test_macros.hpp>

#include "GameEngine.h"
#include "DatabaseManager.h"
#include "Archetype.h"

#include <filesystem>

// ---------------------------------------------------------
// Test fixture
// ---------------------------------------------------------

class GameEngineFixture {
public:
    DatabaseManager db;
    GameEngine engine;

    GameEngineFixture()
        : db("data/game.db"),
        engine(&db)
    {
        engine.loadWorld();
        engine.startNewGame();
        engine.chooseArchetype(Archetype::Warrior);
    }
};

// ---------------------------------------------------------
// Invalid streak count tests
// ---------------------------------------------------------

TEST_CASE("GameEngine rejects invalid streak counts",
    "[gameengine][validation]")
{
    GameEngineFixture fixture;
    auto& engine = fixture.engine;

    REQUIRE(engine.getState() == GameState::Exploring);

    SECTION("Zero battles")
    {
        REQUIRE_FALSE(engine.startBattleStreak(0));
    }

    SECTION("Negative battle count")
    {
        REQUIRE_FALSE(engine.startBattleStreak(-50));
    }

    SECTION("More than 100 battles")
    {
        REQUIRE_FALSE(engine.startBattleStreak(101));
    }

    SECTION("Extremely large battle count")
    {
        REQUIRE_FALSE(engine.startBattleStreak(1000));
    }

    REQUIRE(engine.getState() == GameState::Exploring);
}

// ---------------------------------------------------------
// Valid streak count tests
// ---------------------------------------------------------

TEST_CASE("GameEngine accepts valid streak counts",
    "[gameengine][validation]")
{
    GameEngineFixture fixture;
    auto& engine = fixture.engine;

    REQUIRE(engine.getState() == GameState::Exploring);

    SECTION("Minimum valid streak")
    {
        REQUIRE(engine.startBattleStreak(1));
        REQUIRE(engine.getState() == GameState::Combat);
    }

    SECTION("Maximum valid streak")
    {
        REQUIRE(engine.startBattleStreak(100));
        REQUIRE(engine.getState() == GameState::Combat);
    }
}

// ---------------------------------------------------------
// Invalid game state tests
// ---------------------------------------------------------

TEST_CASE("GameEngine rejects streaks during combat",
    "[gameengine][state]")
{
    GameEngineFixture fixture;
    auto& engine = fixture.engine;

    REQUIRE(engine.startBattleStreak(1));
    REQUIRE(engine.getState() == GameState::Combat);

    REQUIRE_FALSE(engine.startBattleStreak(5));

    REQUIRE(engine.getState() == GameState::Combat);
}

// ---------------------------------------------------------
// Missing player tests
// ---------------------------------------------------------

TEST_CASE("GameEngine rejects streaks without a player",
    "[gameengine][state]")
{
    DatabaseManager db("data/game.db");
    GameEngine engine(&db);

    REQUIRE(engine.getState() == GameState::MainMenu);

    REQUIRE_FALSE(engine.startBattleStreak(1));
    REQUIRE_FALSE(engine.startBattleStreak(100));

    REQUIRE(engine.getState() == GameState::MainMenu);
}