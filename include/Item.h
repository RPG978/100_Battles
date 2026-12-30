#pragma once

#include "Stats.h"

#include <string>
#include <utility>

// Shared base class for all equipment types.
//
// Owns the common item properties used by Weapon,
// Armor, and Accessory.
//
// Derived classes should not redeclare these members.
class Item
{
public:
    // --------------------------------------------------------
    // Construction and Destruction
    // --------------------------------------------------------

    Item(
        int id,
        const std::string& name,
        const Stats& stats,
        std::string element,
        int rarity,
        int min_level,
        int max_level)
        : id(id),
        name(name),
        stats(stats),
        element(std::move(element)),
        rarity(rarity),
        min_level(min_level),
        max_level(max_level)
    {
    }

    virtual ~Item() = default;

    // --------------------------------------------------------
    // Shared Equipment Properties
    // --------------------------------------------------------

    int id;
    std::string name;
    Stats stats;
    std::string element;

    int rarity;
    int min_level;
    int max_level;
};