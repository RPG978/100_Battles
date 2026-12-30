#pragma once

#include "Item.h"

// Accessory equipment type.
//
// Shared item properties are initialized by Item.
// Accessory currently adds no category-specific state.
class Accessory : public Item
{
public:
    // Construction
    Accessory(
        int id,
        const std::string& name,
        const Stats& stats,
        std::string element,
        int rarity,
        int min_level,
        int max_level);

    // Accessors
    int getId() const { return id; }
    const std::string& getName() const { return name; }
    Stats getStats() const { return stats; }
    const std::string& getElement() const { return element; }

    int getRarity() const { return rarity; }
    int getMinLevel() const { return min_level; }
    int getMaxLevel() const { return max_level; }
};