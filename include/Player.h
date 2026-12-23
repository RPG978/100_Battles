#pragma once

// ============================================================
// Game Components
// ============================================================

#include "Weapon.h"
#include "Armor.h"
#include "Accessory.h"
#include "Stats.h"

// ============================================================
// Standard Library
// ============================================================

#include <algorithm>
#include <string>


// ============================================================
// Player
// ============================================================

// Represents the player's persistent character state.
//
// Responsibilities:
// - Character identity and base statistics
// - Equipment references and elemental attributes
// - Equipment-modified statistics
// - Health and progression
// - Currency and experience
// - Battle completion tracking
//
// CombatEngine manages temporary combat states such as
// defending, Agro, and Tranquil.
class Player
{
public:

    // --------------------------------------------------------
    // Construction
    // --------------------------------------------------------

    Player();

    Player(
        const std::string& name,
        const Stats& stats
    );

    Player(
        int id,
        const std::string& name,
        Stats stats,
        const std::string& attack_element,
        const std::string& defense_element,
        const std::string& counter_element
    );


    // --------------------------------------------------------
    // Character Identity
    // --------------------------------------------------------

    int getId() const { return id; }

    const std::string& getName() const {
        return name;
    }

    // Base statistics, excluding equipment modifiers.
    const Stats& getStats() const {
        return stats;
    }


    // --------------------------------------------------------
    // Equipment Management
    // --------------------------------------------------------

    // Equipment pointers are non-owning references to objects
    // maintained by GameEngine's item collection.
    void equipWeapon(Weapon* w);
    void equipArmor(Armor* a);
    void equipAccessory(Accessory* acc);

    Weapon* getWeapon() const { return equippedWeapon; }
    Armor* getArmor() const { return equippedArmor; }
    Accessory* getAccessory() const { return equippedAccessory; }


    // --------------------------------------------------------
    // Elemental Attributes
    // --------------------------------------------------------

    // Elemental attributes are determined by equipped items.
    // Unequipping resets the corresponding element to "None".
    const std::string& getAttackElement() const {
        return attack_element;
    }

    const std::string& getDefenseElement() const {
        return defense_element;
    }

    const std::string& getCounterElement() const {
        return counter_element;
    }


    // --------------------------------------------------------
    // Derived Statistics
    // --------------------------------------------------------

    // Combines base statistics with equipment bonuses.
    Stats getTotalStats() const;

    int getTotalAttack() const {
        return getTotalStats().attack;
    }

    int getTotalDefense() const {
        return getTotalStats().defense;
    }


    // --------------------------------------------------------
    // Health Management
    // --------------------------------------------------------

    int getCurrentHealth() const { return current_health; }
    int getMaxHealth() const { return max_health; }

    // Enforces 0 <= current health <= maximum health.
    void setCurrentHealth(int h)
    {
        current_health = std::clamp(h, 0, max_health);
    }

    // Updates maximum health after equipment changes while
    // preserving the player's current health percentage.
    void recalculateHealth();


    // --------------------------------------------------------
    // Currency Management
    // --------------------------------------------------------

    int getGold() const { return gold; }

    // Gold balances cannot be negative.
    void setGold(int amount)
    {
        gold = std::max(0, amount);
    }

    // Only positive amounts may increase the balance.
    void addGold(int amount)
    {
        if (amount <= 0)
            return;

        gold += amount;
    }

    // Rejects invalid amounts and prevents negative balances.
    void spendGold(int amount)
    {
        if (amount <= 0)
            return;

        gold = std::max(0, gold - amount);
    }


    // --------------------------------------------------------
    // Experience and Leveling
    // --------------------------------------------------------

    int getXP() const { return xp; }
    int getLevel() const { return level; }

    void addXP(int amount);
    void deductXP(int amount);

    void levelUp();

    // Allocates available points to HP, Attack, or Defense.
    void allocateStatPoint(const std::string& stat);

    int getUnspentPoints() const {
        return unspent_points;
    }

    static constexpr int MAX_LEVEL = 999;


    // --------------------------------------------------------
    // Battle Progression
    // --------------------------------------------------------

    void incrementBattlesCompleted();

    int getBattlesCompleted() const;


private:

    // --------------------------------------------------------
    // Identity and Base Statistics
    // --------------------------------------------------------

    int id;
    std::string name;
    Stats stats;


    // --------------------------------------------------------
    // Elemental Attributes
    // --------------------------------------------------------

    std::string attack_element;
    std::string defense_element;
    std::string counter_element;


    // --------------------------------------------------------
    // Health
    // --------------------------------------------------------

    int current_health;
    int max_health;


    // --------------------------------------------------------
    // Equipment References
    // --------------------------------------------------------

    // Non-owning pointers. GameEngine retains ownership.
    Weapon* equippedWeapon;
    Armor* equippedArmor;
    Accessory* equippedAccessory;


    // --------------------------------------------------------
    // Currency and Progression
    // --------------------------------------------------------

    int gold;
    int xp;
    int level;

    int unspent_points = 0;
    int battlesCompleted = 0;
};