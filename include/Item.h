#pragma once

#include "Stats.h"

#include <string>
#include <utility>

// Shared data and ownership interface for equipment items.
class Item
{
public:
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

    int id;
    std::string name;
    Stats stats;
    std::string element;

    int rarity;
    int min_level;
    int max_level;
};