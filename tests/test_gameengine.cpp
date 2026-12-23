#include <catch2/catch_test_macros.hpp>

#include "GameEngine.h"
#include "DatabaseManager.h"
#include "Archetype.h"
#include "GameEngineTestAccess.h"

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

// ---------------------------------------------------------
// Initial encounter failure
// ---------------------------------------------------------

TEST_CASE("GameEngine recovers from initial encounter failure",
    "[gameengine][recovery]")
{
    GameEngineFixture fixture;
    auto& engine = fixture.engine;

    REQUIRE(engine.getState() == GameState::Exploring);

    int goldBefore = engine.getPlayer().getGold();
    int xpBefore = engine.getPlayer().getXP();

    GameEngineTestAccess::setForceEncounterFailure(
        engine,
        true
    );

    REQUIRE_FALSE(engine.startBattleStreak(5));

    REQUIRE(engine.getState() == GameState::Exploring);
    REQUIRE(engine.getCurrentEnemy() == nullptr);

    REQUIRE(engine.getPlayer().getGold() == goldBefore);
    REQUIRE(engine.getPlayer().getXP() == xpBefore);
}

// ---------------------------------------------------------
// Mid-streak failure
// ---------------------------------------------------------

TEST_CASE("GameEngine preserves rewards after mid-streak encounter failure",
    "[gameengine][recovery]")
{
    GameEngineFixture fixture;
    auto& engine = fixture.engine;

    REQUIRE(engine.startBattleStreak(5));

    int goldBefore = engine.getPlayer().getGold();
    int xpBefore = engine.getPlayer().getXP();

    // TODO:
    // 1. Simulate victory over the current enemy.
    // 2. Force the next encounter to fail.
    // 3. Call engine.updateCombat().
    // 4. Verify earned rewards were awarded.
    // 5. Verify the engine returned to Exploring/Camp.
}

// ---------------------------------------------------------
// Mid-streak recovery
// ---------------------------------------------------------

TEST_CASE("GameEngine awards exact rewards after encounter failure",
    "[gameengine][recovery]")
{
    GameEngineFixture fixture;
    auto& engine = fixture.engine;

    Enemy testEnemy(
        1,
        "Test Enemy",
        Stats{ 1, 0, 0 },
        "None",
        "None",
        "None",
        1,
        1,
        100
    );

    GameEngineTestAccess::setTestEnemy(
        engine,
        testEnemy
    );


    REQUIRE(engine.startBattleStreak(5));

    const Enemy* enemy = engine.getCurrentEnemy();
    REQUIRE(enemy != nullptr);

    // Capture the actual rewards configured for this enemy.
    const int expectedGold = enemy->rewardGold;
    const int expectedXP = enemy->rewardXP;

    const int goldBefore = engine.getPlayer().getGold();
    const int xpBefore = engine.getPlayer().getXP();

    // Force the next encounter to fail.
    GameEngineTestAccess::setForceEncounterFailure(
        engine,
        true
    );

    // Defeat the current enemy.
    engine.attack();

    // Process victory and encounter failure.
    engine.updateCombat();

    REQUIRE(engine.getState() == GameState::Exploring);
    REQUIRE(engine.getCurrentEnemy() == nullptr);

    // Only the earned rewards should be awarded.
    REQUIRE(engine.getPlayer().getGold() ==
        goldBefore + expectedGold);

    REQUIRE(engine.getPlayer().getXP() ==
        xpBefore + expectedXP);

    const int goldAfter = engine.getPlayer().getGold();
    const int xpAfter = engine.getPlayer().getXP();

    engine.updateCombat();

    REQUIRE(engine.getPlayer().getGold() == goldAfter);
    REQUIRE(engine.getPlayer().getXP() == xpAfter);
}

TEST_CASE("Starting a new game clears combat events",
    "[gameengine][logging]")
{
    GameEngineFixture fixture;
    auto& engine = fixture.engine;

    REQUIRE(engine.startBattleStreak(1));

    engine.attack();

    REQUIRE_FALSE(engine.getCombatEvents().empty());

    engine.startNewGame();

    REQUIRE(engine.getCombatEvents().empty());
    REQUIRE(engine.getState() == GameState::CharacterSelection);
}

TEST_CASE("Starting a new streak clears previous combat events",
    "[gameengine][logging]")
{
    GameEngineFixture fixture;
    auto& engine = fixture.engine;

    REQUIRE(engine.startBattleStreak(1));

    engine.attack();

    REQUIRE_FALSE(engine.getCombatEvents().empty());

    // Return to Exploring so another streak can begin.
    // This uses the existing camp transition.
    engine.enterCamp();

    REQUIRE(engine.getState() == GameState::Exploring);

    REQUIRE(engine.startBattleStreak(1));

    REQUIRE(engine.getCombatEvents().empty());
}