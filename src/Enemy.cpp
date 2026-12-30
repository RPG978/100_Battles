#include "Enemy.h"
#include "Random.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace
{
    int calculateReward(
        int rarity,
        int minReward,
        int maxReward)
    {
        if (rarity < 1)
        {
            throw std::invalid_argument(
                "Enemy rarity must be positive."
            );
        }

        const int baseReward = roll(minReward, maxReward);

        // Prevent multiplication from exceeding INT_MAX.
        if (rarity > std::numeric_limits<int>::max() / baseReward)
        {
            throw std::overflow_error(
                "Enemy reward calculation overflow."
            );
        }

        return rarity * baseReward;
    }
}

// ============================================================
// Construction
// ============================================================

// Creates an enemy with rarity-based rewards.
//
// The supplied statistics represent a base template.
// Random variance is applied once during construction,
// producing the enemy's runtime statistics.
Enemy::Enemy(
    int id,
    const std::string& name,
    Stats stats,
    const std::string& attack_element,
    const std::string& defense_element,
    const std::string& counter_element,
    int rarity,
    int min_level,
    int max_level)
    : rewardGold(calculateReward(rarity, 5, 15)),
    rewardXP(calculateReward(rarity, 10, 25)),
    stats(stats),
    id(id),
    name(name),
    attack_element(
        attack_element.empty() ? "None" : attack_element),
    defense_element(
        defense_element.empty() ? "None" : defense_element),
    counter_element(
        counter_element.empty() ? "None" : counter_element),
    rarity(rarity),
    min_level(min_level),
    max_level(max_level)
{
    // --------------------------------------------------------
    // Runtime Stat Variance
    // --------------------------------------------------------

    // Introduce variation between enemies generated
    // from the same database template.
    this->stats.health += roll(-20, 20);
    this->stats.attack += roll(-2, 2);
    this->stats.defense += roll(-2, 2);

    // --------------------------------------------------------
    // Stat Validation
    // --------------------------------------------------------

    if (rarity < 1)
    {
        throw std::invalid_argument(
            "Enemy rarity must be positive."
        );
    }

    // Enemies require at least one maximum HP.
    // Attack and defense cannot be negative.
    if (this->stats.health < 1)
        this->stats.health = 1;

    if (this->stats.attack < 0)
        this->stats.attack = 0;

    if (this->stats.defense < 0)
        this->stats.defense = 0;

    // --------------------------------------------------------
    // Health Initialization
    // --------------------------------------------------------

    max_health = this->stats.health;
    current_health = this->stats.health;
}


// ============================================================
// Construction with Explicit Rewards
// ============================================================

// Creates an enemy with explicitly supplied rewards.
//
// Gold and XP rewards are validated independently
// of the enemy's rarity.
//
// Runtime stat variance is applied in the same manner
// as the rarity-based constructor.
Enemy::Enemy(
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
    int rewardXP)
    : rewardGold(std::max(0, rewardGold)),
    rewardXP(std::max(0, rewardXP)),
    stats(stats),
    id(id),
    name(name),
    attack_element(
        attack_element.empty() ? "None" : attack_element),
    defense_element(
        defense_element.empty() ? "None" : defense_element),
    counter_element(
        counter_element.empty() ? "None" : counter_element),
    rarity(rarity),
    min_level(min_level),
    max_level(max_level)
{
    // --------------------------------------------------------
    // Runtime Stat Variance
    // --------------------------------------------------------

    this->stats.health += roll(-20, 20);
    this->stats.attack += roll(-2, 2);
    this->stats.defense += roll(-2, 2);

    // --------------------------------------------------------
    // Stat Validation
    // --------------------------------------------------------

    if (rarity < 1)
    {
        throw std::invalid_argument(
            "Enemy rarity must be positive."
        );
    }

    if (this->stats.health < 1)
        this->stats.health = 1;

    if (this->stats.attack < 0)
        this->stats.attack = 0;

    if (this->stats.defense < 0)
        this->stats.defense = 0;

    // --------------------------------------------------------
    // Health Initialization
    // --------------------------------------------------------

    max_health = this->stats.health;
    current_health = this->stats.health;
}