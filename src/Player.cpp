#include "Player.h"
#include <cstdint>
#include <algorithm>
#include <limits>

// ============================================================
// Construction
// ============================================================

Player::Player()
    : id(0),
    name(""),
    stats{},
    attack_element("None"),
    defense_element("None"),
    counter_element("None"),
    current_health(0),
    max_health(0),
    equippedWeapon(nullptr),
    equippedArmor(nullptr),
    equippedAccessory(nullptr),
    gold(0),
    xp(0),
    level(1)
{
}


Player::Player(const std::string& name, const Stats& stats)
    : id(0),
    name(name),
    stats(stats),
    attack_element("None"),
    defense_element("None"),
    counter_element("None"),
    current_health(stats.health),
    max_health(stats.health),
    equippedWeapon(nullptr),
    equippedArmor(nullptr),
    equippedAccessory(nullptr),
    gold(0),
    xp(0),
    level(1)
{
}


Player::Player(
    int id,
    const std::string& name,
    Stats stats,
    const std::string& attack_element,
    const std::string& defense_element,
    const std::string& counter_element)
    : id(id),
    name(name),
    stats(stats),
    attack_element(
        attack_element.empty() ? "None" : attack_element),
    defense_element(
        defense_element.empty() ? "None" : defense_element),
    counter_element(
        counter_element.empty() ? "None" : counter_element),
    current_health(stats.health),
    max_health(stats.health),
    equippedWeapon(nullptr),
    equippedArmor(nullptr),
    equippedAccessory(nullptr),
    gold(0),
    xp(0),
    level(1)
{
}


// ============================================================
// Equipment Management
// ============================================================

void Player::equipWeapon(Weapon* w)
{
    // Equipment pointers are non-owning references.
    // GameEngine retains ownership of the item objects.
    equippedWeapon = w;

    // Equipment determines the associated elemental attribute.
    attack_element = w ? w->element : "None";
}


void Player::equipArmor(Armor* a)
{
    equippedArmor = a;
    defense_element = a ? a->element : "None";
}


void Player::equipAccessory(Accessory* acc)
{
    equippedAccessory = acc;
    counter_element = acc ? acc->element : "None";
}


// ============================================================
// Derived Statistics
// ============================================================

Stats Player::getTotalStats() const
{
    // Begin with the character's base statistics.
    Stats total = stats;

    // Apply bonuses from currently equipped items.
    // Base statistics remain unchanged.
    if (equippedWeapon)
    {
        total.attack += equippedWeapon->stats.attack;
        total.defense += equippedWeapon->stats.defense;
        total.health += equippedWeapon->stats.health;
    }

    if (equippedArmor)
    {
        total.attack += equippedArmor->stats.attack;
        total.defense += equippedArmor->stats.defense;
        total.health += equippedArmor->stats.health;
    }

    if (equippedAccessory)
    {
        total.attack += equippedAccessory->stats.attack;
        total.defense += equippedAccessory->stats.defense;
        total.health += equippedAccessory->stats.health;
    }

    return total;
}


// ============================================================
// Health Management
// ============================================================

void Player::recalculateHealth()
{
    const int oldMax = max_health;

    // Recalculate maximum HP using equipment-modified statistics.
    max_health = std::max(0, getTotalStats().health);

    if (oldMax > 0)
    {
        // Preserve the player's current health percentage.
        float ratio =
            static_cast<float>(current_health) / oldMax;

        current_health =
            static_cast<int>(ratio * max_health);
    }
    else
    {
        current_health = max_health;
    }

    // Enforce valid health boundaries.
    current_health =
        std::clamp(current_health, 0, max_health);
}


// ============================================================
// Experience and Leveling
// ============================================================

void Player::addXP(int amount)
{
    if (amount <= 0 || level >= MAX_LEVEL)
        return;

    // Use a wider type to avoid overflow during accumulation.
    std::int64_t totalXP =
        static_cast<std::int64_t>(xp) + amount;

    while (level < MAX_LEVEL)
    {
        const std::int64_t requiredXP =
            static_cast<std::int64_t>(level) * 100;

        if (totalXP < requiredXP)
            break;

        totalXP -= requiredXP;
        levelUp();
    }

    // Discard excess XP at the level cap.
    if (level >= MAX_LEVEL)
    {
        xp = 0;
    }
    else
    {
        xp = static_cast<int>(totalXP);
    }
}


void Player::deductXP(int amount)
{
    if (amount <= 0)
        return;

    // XP cannot become negative.
    xp = std::max(0, xp - amount);
}


void Player::levelUp()
{
    if (level >= MAX_LEVEL)
        return;

    level++;
    unspent_points += 3;

    // Leveling restores the player to full health.
    current_health = max_health;
}


// ============================================================
// Stat Allocation
// ============================================================

void Player::allocateStatPoint(const std::string& stat)
{
    if (unspent_points <= 0)
        return;

    if (stat == "HP")
    {
        stats.health += 10;
        max_health += 10;
        current_health += 10;
    }
    else if (stat == "Attack")
    {
        stats.attack += 1;
    }
    else if (stat == "Defense")
    {
        stats.defense += 1;
    }
    else
    {
        // Invalid stat names do not consume points.
        return;
    }

    unspent_points--;
}


// ============================================================
// Battle Progression
// ============================================================

void Player::incrementBattlesCompleted()
{
    battlesCompleted++;
}


int Player::getBattlesCompleted() const
{
    return battlesCompleted;
}