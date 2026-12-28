#include "GameEngine.h"
#include "Random.h"
#include "MessageFormatter.h"

#include <algorithm>
#include <iostream>
#include <vector>


// ============================================================
// Construction and Initialization
// ============================================================

GameEngine::GameEngine(DatabaseManager* db)
    : db(db)
{
    // Initialize archetype templates.
    warriorData = {
        Stats{ roll(200, 260), roll(20, 40), roll(20, 30) },
        1,
        1,
        1
    };

    rogueData = {
        Stats{ roll(140, 200), roll(30, 50), roll(30, 40) },
        2,
        2,
        2
    };

    mageData = {
        Stats{ roll(170, 230), roll(40, 60), roll(10, 20) },
        3,
        3,
        3
    };
}


void GameEngine::loadWorld()
{
    // World data is loaded once to preserve the lifetime of
    // item objects referenced by equipment pools and players.
    if (worldLoaded)
    {
        std::cerr << "[WARNING] World already loaded.\n";
        return;
    }

    enemies = db->loadEnemies();
    items = std::move(db->loadItems());

    weaponPool.clear();
    armorPool.clear();
    accessoryPool.clear();

    // Categorize polymorphic items using non-owning pointers.
    // Ownership remains with the items map.
    for (auto& [id, ptr] : items)
    {
        if (auto w = dynamic_cast<Weapon*>(ptr.get()))
            weaponPool.push_back(w);
        else if (auto a = dynamic_cast<Armor*>(ptr.get()))
            armorPool.push_back(a);
        else if (auto ac = dynamic_cast<Accessory*>(ptr.get()))
            accessoryPool.push_back(ac);
    }

    worldLoaded = true;
}


void GameEngine::startNewGame()
{
    // Reset active combat and player state.
    currentEnemy = nullptr;

    combatEngine.reset();
    combatEngine.clearCombatEvents();

    player1 = std::nullopt;

    // Generate the character options displayed by the UI.
    warriorRoll = RolledArchetype{
        Archetype::Warrior,
        Stats{ roll(250, 300), roll(35, 45), roll(20, 30) }
    };

    rogueRoll = RolledArchetype{
        Archetype::Rogue,
        Stats{ roll(200, 250), roll(20, 30), roll(40, 50) }
    };

    mageRoll = RolledArchetype{
        Archetype::Mage,
        Stats{ roll(150, 200), roll(55, 65), roll(10, 20) }
    };

    state = GameState::CharacterSelection;
}


// ============================================================
// Game State Management
// ============================================================

void GameEngine::update()
{
    // Reserved for future per-frame gameplay updates.
}


void GameEngine::enterCamp()
{
    state = GameState::Exploring;
    uiState = UIState::Camp;

    // Refresh store inventory based on the player's level.
    if (player1)
    {
        currentRotation = generateStoreRotation(player1->getLevel());
    }
    else
    {
        std::cout << "[DEBUG] No player1 found!\n";
    }
}


// ============================================================
// Character Selection
// ============================================================

void GameEngine::setSelectedRoll(Archetype type)
{
    // Clear any previous selection before resolving the new one.
    selectedRoll.reset();

    switch (type)
    {
    case Archetype::Warrior:
        selectedRoll = warriorRoll;
        break;

    case Archetype::Rogue:
        selectedRoll = rogueRoll;
        break;

    case Archetype::Mage:
        selectedRoll = mageRoll;
        break;

    default:
        break;
    }
}


RolledArchetype& GameEngine::getSelectedRoll()
{
    return *selectedRoll;
}


void GameEngine::chooseArchetype(Archetype type)
{
    setSelectedRoll(type);

    if (!selectedRoll)
    {
        std::cerr << "[ERROR] Invalid archetype selection.\n";
        return;
    }

    // Construct the player from the exact statistics shown
    // during character selection.
    player1.emplace("Player", selectedRoll->rolledStats);
    player1->setGold(50);

    state = GameState::Exploring;
}


// ============================================================
// Combat Lifecycle
// ============================================================

bool GameEngine::startBattleStreak(int count)
{
    // Validate the requested streak independently of the UI.
    if (state != GameState::Exploring || !player1)
        return false;

    if (count < 1 || count > 100)
        return false;

    combatEngine.clearCombatEvents();

    selectedStreakCount = count;
    streakRemaining = count;

    pendingGold = 0;
    pendingXP = 0;
    pendingCounters = 0;

    // Combat initialization must succeed before the UI advances.
    if (!startCombat())
    {
        streakRemaining = 0;
        selectedStreakCount = 0;

        enterCamp();
        return false;
    }

    return true;
}


bool GameEngine::startCombat()
{
    if (!player1)
        return false;

    // Controlled failure path used by automated recovery tests.
    if (forceEncounterFailure)
    {
        currentEnemy = nullptr;
        return false;
    }

    std::vector<Enemy*> eligibleEnemies;

    int playerLevel = player1->getLevel();

    // Build a weighted encounter pool using enemy rarity.
    // Lower rarity values produce more entries in the pool.
    for (auto& [id, enemy] : enemies)
    {
        if (enemy.getMinLevel() <= playerLevel &&
            playerLevel <= enemy.getMaxLevel())
        {
            int weight = std::max(0, 6 - enemy.getRarity());

            for (int i = 0; i < weight; i++)
            {
                eligibleEnemies.push_back(&enemy);
            }
        }
    }

    if (eligibleEnemies.empty())
    {
        currentEnemy = nullptr;

        std::cerr
            << "[ERROR] No eligible enemies for level "
            << playerLevel << '\n';

        return false;
    }

    currentEnemy = eligibleEnemies[
        roll(0, static_cast<int>(eligibleEnemies.size()) - 1)
    ];

    // CombatEngine handles combat mechanics and state snapshots.
    combatEngine.start(*player1, *currentEnemy);

    state = GameState::Combat;

    return true;
}


void GameEngine::updateCombat()
{
    // Only process combat results while actively in combat.
    if (state != GameState::Combat)
        return;

    if (!combatEngine.isCombatOver())
        return;

    // Prevent invalid dereferencing if encounter data is missing.
    if (!currentEnemy)
    {
        std::cerr
            << "[ERROR] Combat completed without an active enemy.\n";

        combatEngine.reset();
        enterCamp();
        return;
    }

    switch (combatEngine.getCombatResult())
    {
    case CombatResult::Victory:

        player1->incrementBattlesCompleted();

        collectRewards(*currentEnemy);

        pendingCounters +=
            combatEngine.getSuccessfulCounters();

        std::cout
            << "[DEBUG] Pending Counters: "
            << pendingCounters << "\n";

        if (--streakRemaining > 0)
        {
            // Attempt to begin the next encounter in the streak.
            if (!startCombat())
            {
                std::cerr
                    << "[ERROR] Unable to initialize next encounter.\n";

                // Preserve rewards earned before the interruption.
                // Do not award the unfinished streak multiplier.
                awardPendingRewards(1);

                streakRemaining = 0;
                selectedStreakCount = 0;

                currentEnemy = nullptr;
                combatEngine.reset();

                enterCamp();
            }
        }
        else
        {
            // Completed streak receives its normal multiplier.
            awardPendingRewards(selectedStreakCount);

            if (selectedStreakCount >= 100)
            {
                state = GameState::VictorySummary;
                uiState = UIState::VictorySummary;
                return;
            }

            enterCamp();
        }

        break;

    case CombatResult::Escape:

        // Escaping forfeits rewards accumulated during the streak.
        pendingGold = 0;
        pendingXP = 0;
        pendingCounters = 0;

        state = GameState::Exploring;
        enterCamp();

        break;

    case CombatResult::Death:

        streakRemaining = 0;

        pendingGold = 0;
        pendingXP = 0;
        pendingCounters = 0;

        setLastDeathPenalty(
            combatEngine.getLastLostGold(),
            combatEngine.getLastLostXP()
        );

        state = GameState::DeathSummary;
        uiState = UIState::DeathSummary;

        break;

    case CombatResult::InProgress:
    default:
        break;
    }

    std::cout
        << "[DEBUG] Combat Result = "
        << static_cast<int>(combatEngine.getCombatResult())
        << "\n";
}


// ============================================================
// Combat Actions
// ============================================================

void GameEngine::attack()
{
    if (currentEnemy)
        combatEngine.playerAttack(*player1, *currentEnemy);
}


void GameEngine::defend()
{
    if (currentEnemy)
        combatEngine.playerDefend(*player1, *currentEnemy);
}


void GameEngine::useItem(const std::string& item)
{
    if (currentEnemy)
        combatEngine.useItem(*player1, item);
}


void GameEngine::tryRun()
{
    if (currentEnemy)
        combatEngine.tryRun(*player1, *currentEnemy);
}


// ============================================================
// Combat Events
// ============================================================

const std::vector<std::string>& GameEngine::getCombatEvents() const
{
    return combatEngine.getCombatEvents();
}


void GameEngine::clearCombatEvents()
{
    combatEngine.clearCombatEvents();
}


// ============================================================
// Rewards and Progression
// ============================================================

void GameEngine::collectRewards(const Enemy& enemy)
{
    // Accumulate rewards until the streak is resolved.
    pendingGold += enemy.rewardGold;
    pendingXP += enemy.rewardXP;

    std::cout
        << "[DEBUG] Pending Rewards: "
        << pendingGold << " gold, "
        << pendingXP << " xp\n";
}


void GameEngine::awardPendingRewards(int multiplier)
{
    if (!player1)
        return;

    // Commit earned rewards using the appropriate multiplier.
    player1->addGold(pendingGold * multiplier);
    player1->addXP(pendingXP * multiplier);

    // Counter rewards are awarded separately.
    player1->addGold(pendingCounters);
    player1->addXP(pendingCounters * 2);

    // Clear pending values to prevent duplicate payment.
    pendingGold = 0;
    pendingXP = 0;
    pendingCounters = 0;
}


// ============================================================
// Store and Economy
// ============================================================

StoreRotation GameEngine::generateStoreRotation(int playerLevel)
{
    StoreRotation rotation;

    // Select only equipment available at the player's level.
    auto filterByLevel = [&](auto& pool)
        {
            std::vector<Item*> eligible;

            for (auto* item : pool)
            {
                if (item->min_level <= playerLevel &&
                    playerLevel <= item->max_level)
                {
                    eligible.push_back(item);
                }
            }

            return eligible;
        };

    auto weaponEligible = filterByLevel(weaponPool);
    auto armorEligible = filterByLevel(armorPool);
    auto accEligible = filterByLevel(accessoryPool);

    if (weaponEligible.empty())
    {
        std::cout
            << "[ERROR] No eligible weapons for level "
            << playerLevel << "\n";

        return rotation;
    }

    if (armorEligible.empty())
    {
        std::cout
            << "[ERROR] No eligible armor for level "
            << playerLevel << "\n";

        return rotation;
    }

    if (accEligible.empty())
    {
        std::cout
            << "[ERROR] No eligible accessories for level "
            << playerLevel << "\n";

        return rotation;
    }

    rotation.weapon = dynamic_cast<Weapon*>(
        weaponEligible[
            roll(0, static_cast<int>(weaponEligible.size()) - 1)
        ]
        );

    rotation.armor = dynamic_cast<Armor*>(
        armorEligible[
            roll(0, static_cast<int>(armorEligible.size()) - 1)
        ]
        );

    rotation.accessory = dynamic_cast<Accessory*>(
        accEligible[
            roll(0, static_cast<int>(accEligible.size()) - 1)
        ]
        );

    // Generate store prices using rarity and a small random variation.
    auto priceFor = [&](Item* item)
        {
            int basePrice = 20;
            int rarity = std::clamp(item->rarity, 1, 20);

            int price = basePrice * (rarity + 1);
            price += roll(-price / 10, price / 10);

            return price;
        };

    rotation.weaponPrice = priceFor(rotation.weapon);
    rotation.armorPrice = priceFor(rotation.armor);
    rotation.accessoryPrice = priceFor(rotation.accessory);

    return rotation;
}


bool GameEngine::purchase(Item* item)
{
    if (!player1 || !item)
        return false;

    if (uiState != UIState::Camp)
        return false;

    // Determine the authoritative price from the current store.
    int price = -1;

    if (item == currentRotation.weapon)
        price = currentRotation.weaponPrice;
    else if (item == currentRotation.armor)
        price = currentRotation.armorPrice;
    else if (item == currentRotation.accessory)
        price = currentRotation.accessoryPrice;

    if (price < 0)
        return false;

    if (player1->getGold() < price)
        return false;

    // Validate the item type before charging the player.
    if (auto* weapon = dynamic_cast<Weapon*>(item))
    {
        player1->spendGold(price);
        player1->equipWeapon(weapon);
    }
    else if (auto* armor = dynamic_cast<Armor*>(item))
    {
        player1->spendGold(price);
        player1->equipArmor(armor);
    }
    else if (auto* accessory = dynamic_cast<Accessory*>(item))
    {
        player1->spendGold(price);
        player1->equipAccessory(accessory);
    }
    else
    {
        return false;
    }

    player1->recalculateHealth();

    return true;
}


// ============================================================
// Future / Experimental Features
// ============================================================

void GameEngine::insertCustomItem(
    int attack,
    int defense,
    int rarity,
    bool fire,
    bool ice)
{
    // Placeholder for future database-backed custom item creation.
    std::string sql =
        "INSERT INTO items (attack, defense, rarity, fire, ice) "
        "VALUES (?, ?, ?, ?, ?);";

    // Use sqlite3_bind_* to insert values.
}