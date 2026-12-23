#pragma once

// ============================================================
// Game Components
// ============================================================

#include "Player.h"
#include "Enemy.h"
#include "CombatState.h"
#include "EnemyAI.h"

// ============================================================
// Standard Library
// ============================================================

#include <string>
#include <vector>


// ============================================================
// Combat Result
// ============================================================

// Represents the outcome of the current encounter.
// GameEngine uses this result to determine progression.
enum class CombatResult
{
    InProgress,
    Victory,
    Escape,
    Death
};


// ============================================================
// CombatEngine
// ============================================================

// Resolves individual combat encounters.
//
// Responsibilities:
// - Processing player and enemy actions
// - Calculating damage and counterattacks
// - Tracking Agro and Tranquil momentum
// - Maintaining encounter-specific combat state
// - Reporting combat outcomes to GameEngine
//
// GameEngine manages streak progression and reward distribution.
class CombatEngine
{
public:

    // --------------------------------------------------------
    // Combat Lifecycle
    // --------------------------------------------------------

    // Initializes a new encounter using the supplied combatants.
    void start(Player& p, Enemy& e);

    // Clears transient encounter state.
    // Does not clear the combat event log.
    void reset();


    // --------------------------------------------------------
    // Player Actions
    // --------------------------------------------------------

    void playerAttack(Player& p, Enemy& e);
    void playerDefend(Player& p, Enemy& e);

    void useItem(Player& p, const std::string& item);
    void tryRun(Player& p, Enemy& e);


    // --------------------------------------------------------
    // Combat Status and Results
    // --------------------------------------------------------

    CombatResult getCombatResult() const;

    bool isCombatOver() const { return combatOver; }

    bool playerDied() const { return playerDead; }
    bool enemyDied() const { return enemyDead; }

    // Applies player-death penalties.
    void handlePlayerDeath(Player& player);

    int getLastLostGold() const { return lastLostGold; }
    int getLastLostXP() const { return lastLostXP; }

    int getSuccessfulCounters() const;


    // --------------------------------------------------------
    // Combat State Snapshots
    // --------------------------------------------------------

    const CombatState& getPlayerState() const {
        return playerState;
    }

    const CombatState& getEnemyState() const {
        return enemyState;
    }


    // --------------------------------------------------------
    // Combat Event Logging
    // --------------------------------------------------------

    const std::vector<std::string>& getCombatEvents() const {
        return combatEvents;
    }

    void clearCombatEvents() {
        combatEvents.clear();
    }

    void addCombatEvent(const std::string& message);


    // --------------------------------------------------------
    // Combat Testing Helpers
    // --------------------------------------------------------

    // Executes an enemy attack without invoking EnemyAI.
    int testEnemyAttack(Player& p, Enemy& e)
    {
        int before = p.getCurrentHealth();
        enemyAttack(p, e);
        return before - p.getCurrentHealth();
    }

    // Executes an AI-controlled enemy turn.
    int testEnemyTurn(Player& p, Enemy& e)
    {
        int before = p.getCurrentHealth();
        enemyTurn(p, e);
        return before - p.getCurrentHealth();
    }

    // Configures player defense before executing an enemy attack.
    int testCalculateEnemyDamage(
        Player& p,
        Enemy& e,
        bool defending,
        int defendsInRow)
    {
        this->playerDefending = defending;
        playerState.defendsInRow = defendsInRow;

        int before = p.getCurrentHealth();

        enemyAttack(p, e);

        return before - p.getCurrentHealth();
    }

    // Executes an enemy defensive action without invoking EnemyAI.
    int testEnemyDefend(Player& p, Enemy& e)
    {
        enemyDefend(p, e);
        return enemyState.defendsInRow;
    }


#ifdef UNIT_TEST

    // --------------------------------------------------------
    // Unit-Test-Only State Access
    // --------------------------------------------------------

    CombatState& getMutablePlayerState() {
        return playerState;
    }

    CombatState& getMutableEnemyState() {
        return enemyState;
    }

    bool isPlayerDefendingForTest() const {
        return playerDefending;
    }

    bool isEnemyDefendingForTest() const {
        return enemyDefending;
    }

    void setSuppressEnemyTurnForTest(bool value) {
        suppressEnemyTurn = value;
    }

    void setPlayerDefendingForTest(bool value) {
        playerDefending = value;
    }


    // --------------------------------------------------------
    // Unit-Test-Only Damage Calculations
    // --------------------------------------------------------

    int testDefendDamage(
        const Stats& attackerStats,
        int defenderDefense,
        bool defenderDefending,
        int defendsInRow,
        bool attackerAgro,
        bool defenderAgroFlag)
    {
        return calculateDamage(
            attackerStats,
            defenderDefense,
            defenderDefending,
            defendsInRow,
            attackerAgro,
            defenderAgroFlag
        );
    }

    int testAttackDamage(
        const Stats& attackerStats,
        int defenderDefense,
        bool defenderDefending,
        int defendsInRow,
        bool attackerAgro,
        bool defenderAgroFlag)
    {
        return calculateDamage(
            attackerStats,
            defenderDefense,
            defenderDefending,
            defendsInRow,
            attackerAgro,
            defenderAgroFlag
        );
    }

    int testEnemyAttack(
        const Stats& attackerStats,
        int defenderDefense,
        bool defenderDefending,
        int defendsInRow,
        bool attackerAgro,
        bool defenderAgroFlag)
    {
        return calculateDamage(
            attackerStats,
            defenderDefense,
            defenderDefending,
            defendsInRow,
            attackerAgro,
            defenderAgroFlag
        );
    }

#endif


private:

    // --------------------------------------------------------
    // Combat Outcome
    // --------------------------------------------------------

    CombatResult combatResult = CombatResult::InProgress;


    // --------------------------------------------------------
    // Enemy Turn Coordination
    // --------------------------------------------------------

    // Uses EnemyAI to select and execute the enemy's action.
    void enemyTurn(Player& p, Enemy& e);

    void enemyAttack(Player& p, Enemy& e);
    void enemyDefend(Player& p, Enemy& e);


    // --------------------------------------------------------
    // Momentum Tracking
    // --------------------------------------------------------

    // Updates consecutive attack and defense counters.
    void updateCombatState(
        CombatState& state,
        bool didAttack,
        bool didDefend
    );


    // --------------------------------------------------------
    // Encounter Flags
    // --------------------------------------------------------

    // Defensive stances apply to one incoming attack.
    bool playerDefending = false;
    bool enemyDefending = false;

    bool combatOver = false;
    bool playerDead = false;
    bool enemyDead = false;


    // --------------------------------------------------------
    // Damage Calculation
    // --------------------------------------------------------

    int calculateDamage(
        const Stats& attackerStats,
        int defenderDefense,
        bool defenderDefending,
        int defendsInRow,
        bool attackerAgro,
        bool defenderAgroFlag
    );


    // --------------------------------------------------------
    // Death Penalty Tracking
    // --------------------------------------------------------

    int lastLostGold = 0;
    int lastLostXP = 0;


    // --------------------------------------------------------
    // Combat State
    // --------------------------------------------------------

    CombatState playerState;
    CombatState enemyState;


    // --------------------------------------------------------
    // Enemy AI
    // --------------------------------------------------------

    EnemyAI ai;


    // --------------------------------------------------------
    // Combat Event History
    // --------------------------------------------------------

    std::vector<std::string> combatEvents;


    // --------------------------------------------------------
    // Combat Outcome and Counterattacks
    // --------------------------------------------------------

    void handleEnemyDefeat(Enemy& e);

    int calculateCounterDamage(const Player& p);

    int successfulCounters = 0;


    // --------------------------------------------------------
    // Tranquil State Management
    // --------------------------------------------------------

    // Consumes Tranquil and resets both momentum counters.
    // Returns true when the attempted action must be skipped.
    bool consumeTranquil(CombatState& state);


    // --------------------------------------------------------
    // Testing Controls
    // --------------------------------------------------------

    // Suppresses automatic AI turns during controlled tests.
    bool suppressEnemyTurn = false;
};