#include <catch2/catch_test_macros.hpp>

#include "Enemy.h"

TEST_CASE("Enemy rarity remains within valid range",
    "[enemy][validation]")
{
    SECTION("Below minimum rarity")
    {
        Enemy enemy(
            1, "Invalid Low",
            Stats{ 100, 20, 10 },
            "None", "None", "None",
            -5, 1, 100
        );

        REQUIRE(enemy.getRarity() == 1);
        REQUIRE(enemy.getRewardGold() >= 0);
        REQUIRE(enemy.getRewardXP() >= 0);
    }

    SECTION("Above maximum rarity")
    {
        Enemy enemy(
            2, "Invalid High",
            Stats{ 100, 20, 10 },
            "None", "None", "None",
            10, 1, 100
        );

        REQUIRE(enemy.getRarity() == 5);
    }

    SECTION("Valid rarity")
    {
        Enemy enemy(
            3, "Valid",
            Stats{ 100, 20, 10 },
            "None", "None", "None",
            3, 1, 100
        );

        REQUIRE(enemy.getRarity() == 3);
    }
}

TEST_CASE("Enemy rejects negative reward values",
    "[enemy][rewards]")
{
    Enemy enemy(
        1,
        "Invalid Rewards",
        Stats{ 100, 20, 10 },
        "None",
        "None",
        "None",
        1,
        1,
        100,
        -100,
        -250
    );

    REQUIRE(enemy.getRewardGold() == 0);
    REQUIRE(enemy.getRewardXP() == 0);
}
