#pragma once

#include "Item.h"
#include "Stats.h"

#include <memory>
#include <string>

// Constructs equipment objects from database item definitions.
//
// Returns ownership through std::unique_ptr<Item>.
// Unsupported item types cause an exception.
class ItemFactory
{
public:
    static std::unique_ptr<Item> createItem(
        const std::string& type,
        int id,
        const std::string& name,
        const Stats& stats,
        const std::string& element,
        int rarity,
        int min_level,
        int max_level);
};