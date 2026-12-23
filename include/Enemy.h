#pragma once

// ============================================================
// Game Components
// ============================================================

#include "Stats.h"
#include "Weapon.h"
#include "Armor.h"
#include "Accessory.h"
#include "EnemyPersonality.h"

// ============================================================
// Standard Library
// ============================================================

#include <string>


// ============================================================
// Enemy
// ============================================================

// Represents an enemy's identity, combat statistics,
// encounter eligibility, rewards, and AI personality.
//
// Responsibilities:
// - Store enemy identity and elemental attributes
// - Maintain base and current combat statistics
// - Define encounter level restrictions and rarity
// - Provide gold and XP rewards
// - Store the personality used by EnemyAI
//
// CombatEngine manages temporary combat mechanics,
// including Agro, Tranquil, defending, and combat outcomes.
class Enemy
{
public:

    // --------------------------------------------------------
    // Construction
    // --------------------------------------------------------

    // Generates rewards based on enemy rarity.
    Enemy(
        int id,
        const std::string& name,
        Stats stats,
        const std::string& attack_element,
        const std::string& defense_element,
        const std::string& counter_element,
        int rarity,
        int min_level,
        int max_level
    );

    // Uses explicitly supplied gold and XP rewards.
    Enemy(
        int id,
        const std::string& name,
        Stats stats,
        const std::string& attack_element,
        const std::string& defense_element,
        const std::string& counter_element,
        int rarity,
        int min_level,
        int max_level,
        int rewardGold,
        int rewardXP
    );


    // --------------------------------------------------------
    // Rewards
    // --------------------------------------------------------

    // Rewards are consumed by GameEngine when an enemy
    // is defeated during a battle streak.
    int rewardGold;
    int rewardXP;

    int getRewardGold() const {
        return rewardGold;
    }

    int getRewardXP() const {
        return rewardXP;
    }


    // --------------------------------------------------------
    // Combat Statistics
    // --------------------------------------------------------

    // Base statistics include the variance applied
    // during enemy construction.
    Stats stats;

    // Runtime health is updated by CombatEngine.
    int current_health;
    int max_health;

    int getCurrentHealth() const {
        return current_health;
    }

    int getMaxHealth() const {
        return max_health;
    }

    const Stats& getStats() const {
        return stats;
    }

    // Currently equivalent to getStats().
    const Stats& getTotalStats() const {
        return stats;
    }


    // --------------------------------------------------------
    // Identity
    // --------------------------------------------------------

    int getId() const {
        return id;
    }

    const std::string& getName() const {
        return name;
    }


    // --------------------------------------------------------
    // Elemental Attributes
    // --------------------------------------------------------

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
    // Encounter Eligibility
    // --------------------------------------------------------

    // Rarity is constrained to the range [1, 5].
    int getRarity() const {
        return rarity;
    }

    // Enemies are eligible only within this level range.
    int getMinLevel() const {
        return min_level;
    }

    int getMaxLevel() const {
        return max_level;
    }


    // --------------------------------------------------------
    // Enemy Personality
    // --------------------------------------------------------

    EnemyPersonality getPersonality() const {
        return personality;
    }

    void setPersonality(EnemyPersonality p) {
        personality = p;
    }


    // --------------------------------------------------------
    // Debugging
    // --------------------------------------------------------

    void printStats() const;


private:

    // --------------------------------------------------------
    // Identity
    // --------------------------------------------------------

    int id;
    std::string name;


    // --------------------------------------------------------
    // Elemental Attributes
    // --------------------------------------------------------

    std::string attack_element;
    std::string defense_element;
    std::string counter_element;


    // --------------------------------------------------------
    // Encounter Metadata
    // --------------------------------------------------------

    int rarity;
    int min_level;
    int max_level;


    // --------------------------------------------------------
    // AI Personality
    // --------------------------------------------------------

    EnemyPersonality personality = EnemyPersonality::Enraged;
};
