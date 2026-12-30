#include <catch2/catch_test_macros.hpp>
#include "CombatEngine.h"
#include "Player.h"
#include "Enemy.h"
#include "Random.h"

// Tests player attack flow
TEST_CASE("Attack reduces enemy HP") {
    Player p("Hero", Stats{ 100, 20, 10 });
    Enemy e(1, "Slime", Stats{ 50, 15, 5 }, "None", "None", "None", 1, 1, 1);
    CombatEngine engine;

    engine.start(p, e);
    engine.playerAttack(p, e);

    REQUIRE(e.getCurrentHealth() < e.getMaxHealth());
}

// Tests damage mechanic
TEST_CASE("Defend streak reduces damage correctly") {
    Player p("Hero", Stats{ 100, 20, 10 });
    Enemy e(1, "Spiked Lizard", Stats{ 50, 15, 5 },
        "None", "None", "None", 1, 1, 1);

    CombatEngine engine;
    engine.start(p, e);

    const Stats& enemyStats = e.getStats();
    int defenderDefense = p.getTotalDefense();

    int dmgBaseline = engine.testDefendDamage(enemyStats,
        defenderDefense,
        false,   // not defending
        0,       // no streak
        false,   // enemy not agro
        false);  // player not agro

    int dmgDefend1 = engine.testDefendDamage(enemyStats,
        defenderDefense,
        true,    // defending
        1,       // first defend
        false,
        false);

    int dmgDefend2 = engine.testDefendDamage(enemyStats,
        defenderDefense,
        true,    // defending
        2,       // second defend
        false,
        false);

    REQUIRE(dmgDefend1 < dmgBaseline);
    REQUIRE(dmgDefend2 == 0);
}

// Tests combat flow and defend flag behavior
TEST_CASE("Attack vs Defend paths") {
    Player p("Hero", Stats{ 100, 20, 10 });
    Enemy e(1, "Slime", Stats{ 50, 15, 5 }, "None", "None", "None", 1, 1, 1);
    CombatEngine engine;
    engine.start(p, e);

    int enemyHPBefore = e.getCurrentHealth();
    engine.playerAttack(p, e);
    REQUIRE(e.getCurrentHealth() < enemyHPBefore);

    int heroHPBefore = p.getCurrentHealth();
    engine.playerDefend(p, e);
    engine.playerAttack(p, e); // enemy turn triggers
    REQUIRE(p.getCurrentHealth() <= heroHPBefore);
}

// Tests combat loop stability
TEST_CASE("Repeated attacks reduce enemy HP") {
    Player p("Hero", Stats{ 100, 20, 10 });
    Enemy e(1, "Slime", Stats{ 200, 15, 5 }, "None", "None", "None", 1, 1, 1);
    CombatEngine engine;
    engine.start(p, e);

    int startingHP = e.getCurrentHealth();
    for (int i = 0; i < 100; ++i) {
        engine.playerAttack(p, e);
        if (engine.isCombatOver()) break;
    }

    REQUIRE(e.getCurrentHealth() <= startingHP);
}

// Tests deterministic math
TEST_CASE("Agro streak doubles damage") {
    Player p("Hero", Stats{ 100, 20, 10 });
    Enemy e(1, "Wolf", Stats{ 50, 15, 5 },
        "None", "None", "None", 1, 1, 1);

    CombatEngine engine;
    engine.start(p, e);

    const Stats& playerStats = p.getTotalStats();
    int defenderDefense = e.getStats().defense;

    setForcedRoll(20);   // deterministic roll

    int dmgBaseline = engine.testAttackDamage(
        playerStats,
        defenderDefense,
        false,
        0,
        false,
        false
    );

    engine.getMutablePlayerState().attacksInRow = 3;
    engine.getMutablePlayerState().isAgro = true;

    int dmgAgro = engine.testAttackDamage(
        playerStats,
        defenderDefense,
        false,
        0,
        true,
        false
    );

    clearForcedRoll();

    REQUIRE(dmgAgro == dmgBaseline * 2);
}

// Ensure enemy can agro
TEST_CASE("Enemy Agro streak doubles damage") {
    Player p("Hero", Stats{ 100, 20, 10 });
    Enemy e(1, "Orc", Stats{ 50, 15, 5 }, "None", "None", "None", 1, 1, 1);
    CombatEngine engine;
    engine.start(p, e);

    const Stats& enemyStats = e.getStats();
    int defenderDefense = p.getTotalDefense();

    setForcedRoll(15); // deterministic roll

    // Baseline damage (no Agro)
    int dmgBaseline = engine.testDefendDamage(
        enemyStats,
        defenderDefense,
        false,   // player not defending
        0,       // no defend streak
        false,   // enemy not agro
        false    // player agro flag irrelevant
    );

    // Simulate Agro streak
    engine.getMutableEnemyState().attacksInRow = 3;
    engine.getMutableEnemyState().isAgro = true;

    int dmgAgro = engine.testDefendDamage(
        enemyStats,
        defenderDefense,
        false,
        0,
        true,    // enemy agro active
        false
    );

    clearForcedRoll();

    REQUIRE(dmgAgro == dmgBaseline * 2);
}

// Tests meaningful flow behavior
TEST_CASE("Tranquil streak skips next turn") {
    Player p("Hero", Stats{ 100, 20, 10 });
    Enemy e(1, "Wolf", Stats{ 50, 15, 5 },
        "None", "None", "None", 1, 1, 1);

    CombatEngine engine;
    engine.start(p, e);

    // Simulate 3 consecutive defends -> Tranquil triggers
    engine.getMutablePlayerState().defendsInRow = 3;
    engine.getMutablePlayerState().isNextAttackTranquil = true;

    // Player tries to attack — should be skipped
    int hpBefore = e.getCurrentHealth();
    engine.playerAttack(p, e);  // tranquil should block this action
    int hpAfter = e.getCurrentHealth();

    REQUIRE(hpAfter == hpBefore);  // no damage dealt
}

// Ensure enemy becomes tranquil
TEST_CASE("Enemy Tranquil streak skips next turn") {
    Player p("Hero", Stats{ 100, 20, 10 });
    Enemy e(1, "Orc", Stats{ 50, 15, 5 }, "None", "None", "None", 1, 1, 1);
    CombatEngine engine;
    engine.start(p, e);

    // Simulate tranquil streak
    engine.getMutableEnemyState().defendsInRow = 3;
    engine.getMutableEnemyState().isNextAttackTranquil = true;

    int hpBefore = p.getCurrentHealth();
    engine.testEnemyAttack(p, e);  // tranquil should block this action
    int hpAfter = p.getCurrentHealth();

    REQUIRE(hpAfter == hpBefore);  // no damage dealt
}

// Tests combat calculation mechanic on enemy
TEST_CASE("Enemy defend reduces incoming damage") {
    Player p("Hero", Stats{ 100, 20, 10 });
    Enemy e(1, "Goblin", Stats{ 50, 15, 5 }, "None", "None", "None", 1, 1, 1);
    CombatEngine engine;
    engine.start(p, e);

    const Stats& playerStats = p.getTotalStats();
    int defenderDefense = e.getStats().defense;

    setForcedRoll(20); // deterministic roll

    int dmgBaseline = engine.testAttackDamage(
        playerStats,
        defenderDefense,
        false,   // enemy not defending
        0,
        false,
        false
    );

    int dmgDefend = engine.testAttackDamage(
        playerStats,
        defenderDefense,
        true,    // enemy defending
        1,       // first defend streak
        false,
        false
    );

    clearForcedRoll();

    REQUIRE(dmgDefend < dmgBaseline);
}

// Tests stat effects mechanic
TEST_CASE("Defense multiplier reduces damage with higher defense") {
    Player p("Hero", Stats{ 100, 20, 10 });
    Enemy eLowDef(1, "Rat", Stats{ 50, 15, 2 }, "None", "None", "None", 1, 1, 1);
    Enemy eHighDef(2, "Knight", Stats{ 50, 15, 20 }, "None", "None", "None", 1, 1, 1);
    CombatEngine engine;
    engine.start(p, eLowDef);

    const Stats& playerStats = p.getTotalStats();

    setForcedRoll(20);

    int dmgLowDef = engine.testAttackDamage(
        playerStats,
        eLowDef.getStats().defense,
        false,
        0,
        false,
        false
    );

    int dmgHighDef = engine.testAttackDamage(
        playerStats,
        eHighDef.getStats().defense,
        false,
        0,
        false,
        false
    );

    clearForcedRoll();

    REQUIRE(dmgHighDef < dmgLowDef);
}

// Tests combat algorithm stability
TEST_CASE("Damage stays within expected range") {
    Player p("Hero", Stats{100, 20, 10});
    Enemy e(1, "Slime", Stats{50, 15, 5}, "None","None","None",1,1,1);
    CombatEngine engine;
    engine.start(p, e);

    const Stats& playerStats = p.getTotalStats();
    int defenderDefense = e.getStats().defense;

    // Force multiple rolls to check range
    for (int forced = 18; forced <= 22; ++forced) {
        setForcedRoll(forced);

        int dmg = engine.testAttackDamage(
            playerStats,
            defenderDefense,
            false,
            0,
            false,
            false
        );

        // Expected range: attack * 0.9 to attack * 1.1, after defense multiplier
        float multiplier =
            static_cast<float>(playerStats.attack) /
            (playerStats.attack + defenderDefense);

        int minExpected =
            static_cast<int>(
                playerStats.attack * 0.9f * multiplier
                );

        int maxExpected =
            static_cast<int>(
                playerStats.attack * 1.1f * multiplier
                );

        REQUIRE(dmg >= minExpected);
        REQUIRE(dmg <= maxExpected);
    }

    clearForcedRoll();
}

TEST_CASE("Enemy defense expires after one incoming attack",
    "[combat][defense]")
{
    Player p("Hero", Stats{ 100, 20, 10 });

    Enemy e(
        1, "Training Dummy",
        Stats{ 500, 0, 10 },
        "None", "None", "None",
        1, 1, 100
    );

    CombatEngine engine;
    engine.start(p, e);

    engine.setSuppressEnemyTurnForTest(true);

    REQUIRE_FALSE(engine.isEnemyDefendingForTest());
    // Establish the enemy's defensive stance.
    engine.testEnemyDefend(p, e);

    REQUIRE(engine.isEnemyDefendingForTest());

    // Player attacks the defending enemy.
    engine.playerAttack(p, e);

    // Defensive stance should now be consumed.
    REQUIRE_FALSE(engine.isEnemyDefendingForTest());
}

TEST_CASE("Player defense expires after one incoming attack",
    "[combat][defense]")
{
    Player p("Hero", Stats{ 500, 20, 10 });

    Enemy e(
        1, "Training Dummy",
        Stats{ 500, 20, 10 },
        "None", "None", "None",
        1, 1, 100
    );

    CombatEngine engine;
    engine.start(p, e);

    // Establish player defense through the normal action.
    engine.playerDefend(p, e);

    // Player defense may already have been consumed if the
    // AI chose to attack during playerDefend().
    //
    // We should therefore verify the final state after
    // a controlled incoming attack.

    engine.testEnemyAttack(p, e);

    REQUIRE_FALSE(engine.isPlayerDefendingForTest());
}

TEST_CASE("Tranquil skipped attack preserves defense",
    "[combat][defense][tranquil]")
{
    Player p("Hero", Stats{ 100, 20, 10 });

    Enemy e(
        1, "Training Dummy",
        Stats{ 500, 0, 10 },
        "None", "None", "None",
        1, 1, 100
    );

    CombatEngine engine;
    engine.start(p, e);

    engine.testEnemyDefend(p, e);

    REQUIRE(engine.isEnemyDefendingForTest());

    // Force the player's next action to be skipped.
    engine.getMutablePlayerState().isNextAttackTranquil = true;

    engine.playerAttack(p, e);

    // No attack reached damage calculation, so the enemy's
    // defensive stance should remain available.
    REQUIRE(engine.isEnemyDefendingForTest());
}

TEST_CASE("Tranquil skips player attack and resets momentum",
    "[combat][tranquil]")
{
    Player p("Hero", Stats{ 500, 20, 10 });
    Enemy e(1, "Dummy", Stats{ 500, 0, 10 },
        "None", "None", "None", 1, 1, 100);

    CombatEngine engine;
    engine.start(p, e);

    auto& state = engine.getMutablePlayerState();

    state.isTranquil = true;
    state.isNextAttackTranquil = true;
    state.attacksInRow = 2;
    state.defendsInRow = 3;

    int enemyHPBefore = e.getCurrentHealth();

    engine.playerAttack(p, e);

    REQUIRE(e.getCurrentHealth() == enemyHPBefore);
    REQUIRE_FALSE(state.isTranquil);
    REQUIRE_FALSE(state.isNextAttackTranquil);
    REQUIRE(state.attacksInRow == 0);
    REQUIRE(state.defendsInRow == 0);
}

TEST_CASE("Tranquil skips player defend and resets momentum",
    "[combat][tranquil]")
{
    Player p("Hero", Stats{ 500, 20, 10 });
    Enemy e(1, "Dummy", Stats{ 500, 0, 10 },
        "None", "None", "None", 1, 1, 100);

    CombatEngine engine;
    engine.start(p, e);

    auto& state = engine.getMutablePlayerState();

    state.isTranquil = true;
    state.isNextAttackTranquil = true;
    state.attacksInRow = 2;
    state.defendsInRow = 3;

    engine.playerDefend(p, e);

    REQUIRE_FALSE(state.isTranquil);
    REQUIRE_FALSE(state.isNextAttackTranquil);
    REQUIRE(state.attacksInRow == 0);
    REQUIRE(state.defendsInRow == 0);
    REQUIRE_FALSE(engine.isPlayerDefendingForTest());
}

TEST_CASE("Tranquil skips enemy attack and resets momentum",
    "[combat][tranquil]")
{
    Player p("Hero", Stats{ 500, 20, 10 });
    Enemy e(1, "Dummy", Stats{ 500, 20, 10 },
        "None", "None", "None", 1, 1, 100);

    CombatEngine engine;
    engine.start(p, e);

    auto& state = engine.getMutableEnemyState();

    state.isTranquil = true;
    state.isNextAttackTranquil = true;
    state.attacksInRow = 2;
    state.defendsInRow = 3;

    int playerHPBefore = p.getCurrentHealth();

    engine.testEnemyAttack(p, e);

    REQUIRE(p.getCurrentHealth() == playerHPBefore);
    REQUIRE_FALSE(state.isTranquil);
    REQUIRE_FALSE(state.isNextAttackTranquil);
    REQUIRE(state.attacksInRow == 0);
    REQUIRE(state.defendsInRow == 0);
}

TEST_CASE("Tranquil skips enemy defend and resets momentum",
    "[combat][tranquil]")
{
    Player p("Hero", Stats{ 500, 20, 10 });
    Enemy e(1, "Dummy", Stats{ 500, 20, 10 },
        "None", "None", "None", 1, 1, 100);

    CombatEngine engine;
    engine.start(p, e);

    auto& state = engine.getMutableEnemyState();

    state.isTranquil = true;
    state.isNextAttackTranquil = true;
    state.attacksInRow = 2;
    state.defendsInRow = 3;

    engine.testEnemyDefend(p, e);

    REQUIRE_FALSE(state.isTranquil);
    REQUIRE_FALSE(state.isNextAttackTranquil);
    REQUIRE(state.attacksInRow == 0);
    REQUIRE(state.defendsInRow == 0);
    REQUIRE_FALSE(engine.isEnemyDefendingForTest());
}

TEST_CASE("Lethal damage prevents counterattack",
    "[combat][death][counter]")
{
    Player p("Hero", Stats{ 100, 20, 10 });

    Enemy e(
        1, "Executioner",
        Stats{ 500, 200, 10 },
        "None", "None", "None",
        1, 1, 100
    );

    CombatEngine engine;
    engine.start(p, e);

    // Ensure the next enemy attack is lethal.
    p.setCurrentHealth(1);

    // Establish defense without invoking EnemyAI.
    engine.setPlayerDefendingForTest(true);

    const int enemyHPBefore = e.getCurrentHealth();

    // Execute a controlled enemy attack.
    engine.testEnemyAttack(p, e);

    REQUIRE(engine.isCombatOver());
    REQUIRE(engine.getCombatResult() == CombatResult::Death);

    // Lethal damage must prevent counterattacking.
    REQUIRE(e.getCurrentHealth() == enemyHPBefore);
    REQUIRE(engine.getSuccessfulCounters() == 0);
}

TEST_CASE("Combat reset clears transient state",
    "[combat][reset]")
{
    Player p("Hero", Stats{ 100, 20, 10 });
    Enemy e(
        1, "Dummy", Stats{ 100, 10, 5 },
        "None", "None", "None", 1, 1, 100
    );

    CombatEngine engine;
    engine.start(p, e);

    engine.setPlayerDefendingForTest(true);
    engine.getMutablePlayerState().attacksInRow = 2;
    engine.getMutableEnemyState().defendsInRow = 2;

    engine.reset();

    REQUIRE_FALSE(engine.isCombatOver());
    REQUIRE_FALSE(engine.playerDied());
    REQUIRE_FALSE(engine.enemyDied());

    REQUIRE(engine.getCombatResult() == CombatResult::InProgress);

    REQUIRE_FALSE(engine.isPlayerDefendingForTest());

    REQUIRE(engine.getPlayerState().attacksInRow == 0);
    REQUIRE(engine.getEnemyState().defendsInRow == 0);

    REQUIRE(engine.getSuccessfulCounters() == 0);
}

TEST_CASE("Combat log persists across encounters",
    "[combat][logging]")
{
    Player p("Hero", Stats{ 100, 20, 10 });
    Enemy e(
        1, "Dummy", Stats{ 100, 10, 5 },
        "None", "None", "None", 1, 1, 100
    );

    CombatEngine engine;
    engine.start(p, e);

    engine.addCombatEvent("First encounter");

    engine.start(p, e);

    REQUIRE(engine.getCombatEvents().size() == 1);
    REQUIRE(engine.getCombatEvents()[0] == "First encounter");
}

TEST_CASE("Combat log clears when requested",
    "[combat][logging]")
{
    CombatEngine engine;

    engine.addCombatEvent("Test event");

    REQUIRE_FALSE(engine.getCombatEvents().empty());

    engine.clearCombatEvents();

    REQUIRE(engine.getCombatEvents().empty());
}

TEST_CASE("Zero attack does not cause invalid damage calculations",
    "[combat][damage][validation]")
{
    CombatEngine combat;

    const Stats attacker{ 100, 0, 0 };

    const int damage = combat.testAttackDamage(
        attacker,
        0,      // defenderDefense
        false,  // defenderDefending
        0,      // defendsInRow
        false,  // attackerAgro
        false   // defenderAgroFlag
    );

    REQUIRE(damage == 1);
}