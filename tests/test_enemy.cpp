#include <catch2/catch_test_macros.hpp>
#include <stdexcept>
#include <limits>

#include "Enemy.h"

TEST_CASE("Enemy rarity validation",
    "[enemy][validation]")
{
    SECTION("Negative rarity is rejected")
    {
        REQUIRE_THROWS_AS(
            Enemy(
                1, "Invalid Low",
                Stats{ 100, 20, 10 },
                "None", "None", "None",
                -5, 1, 100
            ),
            std::invalid_argument
        );
    }

    SECTION("Higher rarity is preserved")
    {
        Enemy enemy(
            2, "High Rarity",
            Stats{ 100, 20, 10 },
            "None", "None", "None",
            10, 1, 100
        );

        REQUIRE(enemy.getRarity() == 10);
        REQUIRE(enemy.getRewardGold() >= 0);
        REQUIRE(enemy.getRewardXP() >= 0);
    }

    SECTION("Normal rarity is preserved")
    {
        Enemy enemy(
            3, "Normal",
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

TEST_CASE("Enemy rarity 7 scales rewards correctly",
    "[enemy][rewards][rarity]")
{
    constexpr int rarity = 7;

    Enemy enemy(
        1,
        "High Rarity Enemy",
        Stats{ 100, 20, 10 },
        "None",
        "None",
        "None",
        rarity,
        1,
        100
    );

    SECTION("Rarity is preserved")
    {
        REQUIRE(enemy.getRarity() == rarity);
    }

    SECTION("Gold scales with rarity")
    {
        const int gold = enemy.getRewardGold();

        REQUIRE(gold >= rarity * 5);
        REQUIRE(gold <= rarity * 15);

        // Reward must be a multiple of rarity.
        REQUIRE(gold % rarity == 0);
    }

    SECTION("XP scales with rarity")
    {
        const int xp = enemy.getRewardXP();

        REQUIRE(xp >= rarity * 10);
        REQUIRE(xp <= rarity * 25);

        // Reward must be a multiple of rarity.
        REQUIRE(xp % rarity == 0);
    }
}

TEST_CASE("Enemy rejects reward calculation overflow",
    "[enemy][rewards][overflow]")
{
    REQUIRE_THROWS_AS(
        Enemy(
            1,
            "Overflow Enemy",
            Stats{ 100, 20, 10 },
            "None",
            "None",
            "None",
            std::numeric_limits<int>::max(),
            1,
            100
        ),
        std::overflow_error
    );
}

TEST_CASE("Enemy calculates safe rarity rewards",
    "[enemy][rewards][overflow]")
{
    constexpr int rarity = 100;

    Enemy enemy(
        1,
        "High Rarity Enemy",
        Stats{ 100, 20, 10 },
        "None",
        "None",
        "None",
        rarity,
        1,
        100
    );

    REQUIRE(enemy.getRarity() == rarity);

    REQUIRE(enemy.getRewardGold() >= 500);
    REQUIRE(enemy.getRewardGold() <= 1500);

    REQUIRE(enemy.getRewardXP() >= 1000);
    REQUIRE(enemy.getRewardXP() <= 2500);
}
