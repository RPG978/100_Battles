#include "Accessory.h"

#include <utility>

Accessory::Accessory(
    int id,
    const std::string& name,
    const Stats& stats,
    std::string element,
    int rarity,
    int min_level,
    int max_level)
    : Item(
        id,
        name,
        stats,
        std::move(element),
        rarity,
        min_level,
        max_level)
{
}