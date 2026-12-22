#pragma once

// ============================================================
// Game Components
// ============================================================

#include "Enemy.h"
#include "Player.h"

#include "Weapon.h"
#include "Armor.h"
#include "Accessory.h"

#include "DatabaseManager.h"
#include "CombatEngine.h"

#include "Archetype.h"
#include "ArchetypeData.h"
#include "RolledArchetype.h"

#include "ui/UIState.h"

// ============================================================
// Standard Library
// ============================================================

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Provides controlled access to private members for testing.
class GameEngineTestAccess;


// ============================================================
// Game State Definitions
// ============================================================

// Represents the major stages of the gameplay lifecycle.
enum class GameState {
    MainMenu,
    CharacterSelection,
    StarterEquipment,
    Exploring,
    Camp,
    Combat,
    DeathSummary,
    VictorySummary
};


// ============================================================
// Store Data
// ============================================================

// Represents the equipment currently offered by the store.
//
// Item pointers are non-owning references to objects maintained
// by GameEngine's item collection.
//
// Null pointers indicate unavailable equipment.
struct StoreRotation {
    Weapon* weapon = nullptr;
    int weaponPrice = 0;

    Armor* armor = nullptr;
    int armorPrice = 0;

    Accessory* accessory = nullptr;
    int accessoryPrice = 0;
};


// ============================================================
// GameEngine
// ============================================================

// Coordinates the application's gameplay lifecycle.
//
// Responsibilities include:
// - Managing major game states
// - Initializing characters and encounters
// - Delegating combat resolution to CombatEngine
// - Managing battle streaks and progression
// - Coordinating store transactions
// - Providing gameplay data to the UI
//
// GameEngine owns database-loaded items and maintains
// non-owning references to active enemies and equipment.
class GameEngine {
public:

    // --------------------------------------------------------
    // Construction and Lifecycle
    // --------------------------------------------------------

    GameEngine(DatabaseManager* db);

    void loadWorld();
    void startNewGame();
    void update();

    bool isRunning() const { return running; }
    void stop() { running = false; }


    // --------------------------------------------------------
    // Game State Management
    // --------------------------------------------------------

    GameState getState() const { return state; }

    void enterCamp();

    void setUIState(UIState newState) {
        uiState = newState;
    }


    // --------------------------------------------------------
    // Character Selection and Player Access
    // --------------------------------------------------------

    void chooseArchetype(Archetype type);
    void setSelectedRoll(Archetype type);

    RolledArchetype& getSelectedRoll();

    Player& getPlayer() { return *player1; }
    const Player& getPlayer() const { return *player1; }


    // --------------------------------------------------------
    // Combat Lifecycle
    // --------------------------------------------------------

    // Returns false when an encounter cannot be initialized.
    bool startCombat();

    // Validates streak boundaries and begins combat.
    bool startBattleStreak(int count);

    // Processes completed encounters and streak progression.
    void updateCombat();

    const Enemy* getCurrentEnemy() const {
        return currentEnemy;
    }


    // --------------------------------------------------------
    // Combat Actions
    // --------------------------------------------------------

    void attack();
    void defend();
    void useItem(const std::string& item);
    void tryRun();


    // --------------------------------------------------------
    // Combat State and Event Access
    // --------------------------------------------------------

    const CombatState& getPlayerState() const {
        return combatEngine.getPlayerState();
    }

    const CombatState& getEnemyState() const {
        return combatEngine.getEnemyState();
    }

    const std::vector<std::string>& getCombatEvents() const;
    void clearCombatEvents();


    // --------------------------------------------------------
    // Rewards and Progression
    // --------------------------------------------------------

    // Accumulates rewards until a streak is resolved.
    void collectRewards(const Enemy& enemy);

    void setLastDeathPenalty(int gold, int xp) {
        lastLostGold = gold;
        lastLostXP = xp;
    }

    int getLastLostGold() const { return lastLostGold; }
    int getLastLostXP() const { return lastLostXP; }


    // --------------------------------------------------------
    // Store and Economy
    // --------------------------------------------------------

    StoreRotation generateStoreRotation(int playerLevel);

    // Validates the selected item and its authoritative price.
    bool purchase(Item* item);

    // Current store inventory; pointers are non-owning.
    StoreRotation currentRotation;


    // --------------------------------------------------------
    // Future / Experimental Features
    // --------------------------------------------------------

    void insertCustomItem(
        int attack,
        int defense,
        int rarity,
        bool fire,
        bool ice
    );


private:

    // --------------------------------------------------------
    // Testing Access
    // --------------------------------------------------------

    // Allows the dedicated test helper to configure
    // controlled failure scenarios without exposing
    // internal state through the public interface.
    friend class GameEngineTestAccess;


    // --------------------------------------------------------
    // Core Dependencies and Subsystems
    // --------------------------------------------------------

    // Non-owning pointer. DatabaseManager must outlive GameEngine.
    DatabaseManager* db;

    CombatEngine combatEngine;


    // --------------------------------------------------------
    // Player and Character Generation
    // --------------------------------------------------------

    // The active player is created after character selection.
    std::optional<Player> player1;

    Player player2;
    Player player3;

    ArchetypeData warriorData;
    ArchetypeData rogueData;
    ArchetypeData mageData;

    // Generated character options displayed during selection.
    std::optional<RolledArchetype> warriorRoll;
    std::optional<RolledArchetype> rogueRoll;
    std::optional<RolledArchetype> mageRoll;

    std::optional<RolledArchetype> selectedRoll;


    // --------------------------------------------------------
    // World Data and Item Ownership
    // --------------------------------------------------------

    std::map<int, Enemy> enemies;

    // Owns all database-loaded polymorphic item instances.
    std::map<int, std::unique_ptr<Item>> items;

    // Non-owning references into the item collection.
    std::vector<Weapon*> weaponPool;
    std::vector<Armor*> armorPool;
    std::vector<Accessory*> accessoryPool;

    std::map<int, Weapon> weapons;
    std::map<int, Armor> armors;
    std::map<int, Accessory> accessories;

    // Points to an enemy owned by the enemies map.
    Enemy* currentEnemy = nullptr;

    // Prevents accidental reloading of owned world objects.
    bool worldLoaded = false;


    // --------------------------------------------------------
    // Application State
    // --------------------------------------------------------

    GameState state = GameState::MainMenu;
    UIState uiState = UIState::MainMenu;

    bool running = true;


    // --------------------------------------------------------
    // Battle Streak and Reward Tracking
    // --------------------------------------------------------

    int streakRemaining = 0;
    int selectedStreakCount = 0;

    // Rewards remain pending until streak completion
    // or recovery from an internal encounter failure.
    int pendingGold = 0;
    int pendingXP = 0;
    int pendingCounters = 0;

    // Rewards lost during the most recent player defeat.
    int lastLostGold = 0;
    int lastLostXP = 0;

    // Commits accumulated rewards using the supplied multiplier.
    void awardPendingRewards(int multiplier);


    // --------------------------------------------------------
    // Encounter Failure Testing
    // --------------------------------------------------------

    // Controlled through GameEngineTestAccess.
    // Used to verify recovery when encounter creation fails.
    bool forceEncounterFailure = false;
};