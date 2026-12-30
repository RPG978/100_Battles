#include <catch2/catch_test_macros.hpp>

#include "ItemFactory.h"

#include "Weapon.h"
#include "Armor.h"
#include "Accessory.h"

TEST_CASE("Factory preserves item data through base pointers",
    "[item][factory][polymorphism]")
{
    const Stats stats{ 100, 20, 10 };

    SECTION("Weapon")
    {
        auto item = ItemFactory::createItem(
            "weapon", 1, "Test Sword",
            stats, "Fire", 3, 1, 100
        );

        REQUIRE(item != nullptr);
        REQUIRE(item->id == 1);
        REQUIRE(item->name == "Test Sword");
        REQUIRE(item->stats.attack == 20);
        REQUIRE(item->element == "Fire");
        REQUIRE(item->rarity == 3);
        REQUIRE(item->min_level == 1);
        REQUIRE(item->max_level == 100);

        REQUIRE(dynamic_cast<Weapon*>(item.get()) != nullptr);
    }

    SECTION("Armor")
    {
        auto item = ItemFactory::createItem(
            "armor", 2, "Test Armor",
            stats, "Ice", 2, 1, 100
        );

        REQUIRE(item != nullptr);
        REQUIRE(item->rarity == 2);
        REQUIRE(dynamic_cast<Armor*>(item.get()) != nullptr);
    }

    SECTION("Accessory")
    {
        auto item = ItemFactory::createItem(
            "accessory", 3, "Test Ring",
            stats, "None", 1, 1, 100
        );

        REQUIRE(item != nullptr);
        REQUIRE(item->rarity == 1);
        REQUIRE(dynamic_cast<Accessory*>(item.get()) != nullptr);
    }
}

TEST_CASE("Factory rejects unsupported item types",
    "[item][factory][validation]")
{
    REQUIRE_THROWS_AS(
        ItemFactory::createItem(
            "potion",
            1,
            "Invalid Item",
            Stats{ 0, 0, 0 },
            "None",
            1,
            1,
            100
        ),
        std::runtime_error
    );
}