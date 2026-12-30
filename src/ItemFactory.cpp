#include "ItemFactory.h"

#include "Weapon.h"
#include "Armor.h"
#include "Accessory.h"

#include <memory>
#include <stdexcept>

// ============================================================
// Item Construction
// ============================================================

// Creates the appropriate equipment subtype based on the
// database type field.
//
// Unknown types are rejected rather than silently ignored.
std::unique_ptr<Item> ItemFactory::createItem(
    const std::string& type,
    int id,
    const std::string& name,
    const Stats& stats,
    const std::string& element,
    int rarity,
    int min_level,
    int max_level)
{
    if (type == "weapon")
    {
        return std::make_unique<Weapon>(
            id, name, stats, element,
            rarity, min_level, max_level
        );
    }

    if (type == "armor")
    {
        return std::make_unique<Armor>(
            id, name, stats, element,
            rarity, min_level, max_level
        );
    }

    if (type == "accessory")
    {
        return std::make_unique<Accessory>(
            id, name, stats, element,
            rarity, min_level, max_level
        );
    }

    throw std::runtime_error(
        "Unknown item type: " + type
    );
}