#include <catch2/catch_test_macros.hpp>
#include "Player.h"

TEST_CASE("Invalid stat allocation does not consume points",
    "[player][progression]")
{
    Player player("Hero", Stats{ 100, 20, 10 });

    player.levelUp();

    const int pointsBefore = player.getUnspentPoints();
    const Stats statsBefore = player.getStats();

    player.allocateStatPoint("Magic");

    REQUIRE(player.getUnspentPoints() == pointsBefore);

    REQUIRE(player.getStats().health == statsBefore.health);
    REQUIRE(player.getStats().attack == statsBefore.attack);
    REQUIRE(player.getStats().defense == statsBefore.defense);
}

TEST_CASE("Player health is clamped to valid range",
    "[player][health]")
{
    Player player("Hero", Stats{ 100, 20, 10 });

    player.setCurrentHealth(150);
    REQUIRE(player.getCurrentHealth() == 100);

    player.setCurrentHealth(-50);
    REQUIRE(player.getCurrentHealth() == 0);
}

TEST_CASE("Health recalculation preserves current percentage",
    "[player][health]")
{
    Player player("Hero", Stats{ 100, 20, 10 });

    player.setCurrentHealth(50);

    player.recalculateHealth();

    REQUIRE(player.getCurrentHealth() == 50);
    REQUIRE(player.getMaxHealth() == 100);
}

TEST_CASE("Negative XP operations are rejected",
    "[player][progression]")
{
    Player player("Hero", Stats{ 100, 20, 10 });

    player.addXP(-100);
    REQUIRE(player.getXP() == 0);

    player.addXP(50);
    REQUIRE(player.getXP() == 50);

    player.deductXP(-100);
    REQUIRE(player.getXP() == 50);
}

TEST_CASE("Large XP rewards support multiple level-ups",
    "[player][progression]")
{
    Player player("Hero", Stats{ 100, 20, 10 });

    player.addXP(350);

    REQUIRE(player.getLevel() == 3);
    REQUIRE(player.getXP() == 50);
    REQUIRE(player.getUnspentPoints() == 6);
}

TEST_CASE("Unequipping clears elemental attributes",
    "[player][equipment]")
{
    Player player("Hero", Stats{ 100, 20, 10 });

    player.equipWeapon(nullptr);
    player.equipArmor(nullptr);
    player.equipAccessory(nullptr);

    REQUIRE(player.getWeapon() == nullptr);
    REQUIRE(player.getArmor() == nullptr);
    REQUIRE(player.getAccessory() == nullptr);

    REQUIRE(player.getAttackElement() == "None");
    REQUIRE(player.getDefenseElement() == "None");
    REQUIRE(player.getCounterElement() == "None");
}

TEST_CASE("Player cannot exceed maximum level",
    "[player][progression]")
{
    Player player("Hero", Stats{ 100, 20, 10 });

    // Award enough XP to reach the maximum supported level.
    player.addXP(50'000'000);

    REQUIRE(player.getLevel() == Player::MAX_LEVEL);
    REQUIRE(player.getXP() == 0);

    // Additional XP must be discarded.
    player.addXP(100'000);

    REQUIRE(player.getLevel() == Player::MAX_LEVEL);
    REQUIRE(player.getXP() == 0);
}

TEST_CASE("Direct level-up respects maximum level",
    "[player][progression]")
{
    Player player("Hero", Stats{ 100, 20, 10 });

    for (int i = 0; i < 1500; ++i)
    {
        player.levelUp();
    }

    REQUIRE(player.getLevel() == Player::MAX_LEVEL);
}