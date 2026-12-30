#include "CombatEngine.h"
#include "Random.h"

#include <algorithm>
#include <iostream>
#include <sstream>
#include <vector>


// ============================================================
// Combat Lifecycle
// ============================================================

void CombatEngine::start(Player& p, Enemy& e)
{
    // Initialize a fresh encounter while preserving the
    // combat event history across battles in the same streak.
    reset();

    if (p.getMaxHealth() <= 0)
        p.recalculateHealth();

    // Restore enemy health for the new encounter.
    e.max_health = e.stats.health;
    e.current_health = e.stats.health;

    // Initialize combat snapshots for the UI.
    playerState.health = p.getCurrentHealth();
    playerState.maxHealth = p.getMaxHealth();

    enemyState.health = e.getCurrentHealth();
    enemyState.maxHealth = e.getMaxHealth();
}


void CombatEngine::reset()
{
    // Clear encounter-specific state.
    // Combat events and death penalties are preserved.
    combatResult = CombatResult::InProgress;

    combatOver = false;
    playerDead = false;
    enemyDead = false;

    playerDefending = false;
    enemyDefending = false;

    successfulCounters = 0;

    playerState = CombatState{};
    enemyState = CombatState{};
}


// ============================================================
// Player Actions
// ============================================================

void CombatEngine::playerAttack(Player& p, Enemy& e)
{
    if (combatOver)
        return;

    // Tranquil consumes the attempted action before momentum advances.
    if (consumeTranquil(playerState))
    {
        addCombatEvent(
            p.getName() + " is tranquil and cannot act!");

        enemyTurn(p, e);
        return;
    }

    updateCombatState(playerState, true, false);

    addCombatEvent("You attack!");

    int dmgTotal = calculateDamage(
        p.getTotalStats(),
        e.getStats().defense,
        enemyDefending,
        enemyState.defendsInRow,
        playerState.isAgro,
        enemyState.isNextAttackAgro
    );

    // Enemy defense applies to one incoming attack.
    enemyDefending = false;

    if (playerState.isAgro)
    {
        std::cout
            << p.getName()
            << " unleashes an Agro strike! (x2 damage)\n";

        playerState.isAgro = false;
        playerState.isNextAttackAgro = false;
    }

    std::stringstream ss;

    ss << p.getName()
        << " attacks "
        << e.getName()
        << " for "
        << dmgTotal
        << " damage.";

    addCombatEvent(ss.str());

    e.current_health -= dmgTotal;

    if (e.current_health < 0)
        e.current_health = 0;

    std::cout
        << e.getName()
        << "'s HP: "
        << e.current_health
        << "\n";

    enemyState.health = e.current_health;
    playerState.health = p.getCurrentHealth();

    if (e.current_health <= 0)
    {
        handleEnemyDefeat(e);
        return;
    }

    enemyState.isNextAttackAgro = false;

    enemyTurn(p, e);
}


void CombatEngine::playerDefend(Player& p, Enemy& e)
{
    if (combatOver)
        return;

    // A skipped action does not activate defense.
    if (consumeTranquil(playerState))
    {
        addCombatEvent(
            p.getName() + " is tranquil and cannot act!");

        enemyTurn(p, e);
        return;
    }

    addCombatEvent("You defend!");

    // Defensive protection lasts for one incoming attack.
    playerDefending = true;

    updateCombatState(playerState, false, true);

    // Defending interrupts Agro momentum.
    playerState.isNextAttackAgro = false;

    enemyTurn(p, e);
}


void CombatEngine::tryRun(Player& p, Enemy& e)
{
    if (combatOver)
        return;

    if (roll(1, 100) <= 40)
    {
        addCombatEvent(
            p.getName() + " successfully escaped!");

        combatResult = CombatResult::Escape;
        combatOver = true;
    }
    else
    {
        addCombatEvent(
            p.getName() + " failed to escape!");

        enemyTurn(p, e);
    }

    // Synchronize health snapshots after the attempted escape.
    playerState.health = p.getCurrentHealth();
    enemyState.health = e.current_health;
}


void CombatEngine::useItem(
    Player& p,
    const std::string& item)
{
    std::stringstream ss;

    ss << p.getName()
        << " tries to use "
        << item
        << "...";

    addCombatEvent(ss.str());

    // Item consumption is not implemented in this version.
    addCombatEvent(
        "But items aren't implemented yet.");
}


// ============================================================
// Enemy Turn Coordination
// ============================================================

void CombatEngine::enemyTurn(Player& p, Enemy& e)
{
    // Allows tests to isolate player actions from AI decisions.
    if (suppressEnemyTurn)
        return;

    EnemyAction action =
        ai.chooseAction(p, e, playerState, enemyState);

    if (action == EnemyAction::Attack)
        enemyAttack(p, e);
    else
        enemyDefend(p, e);
}


// ============================================================
// Enemy Actions
// ============================================================

void CombatEngine::enemyAttack(Player& p, Enemy& e)
{
    if (combatOver)
        return;

    // Tranquil consumes the enemy's action before momentum advances.
    if (consumeTranquil(enemyState))
    {
        addCombatEvent(
            e.getName() + " is tranquil and cannot act!");

        return;
    }

    updateCombatState(enemyState, true, false);

    addCombatEvent(e.getName() + " attacks!");

    // Preserve the player's defensive state for this attack.
    const bool wasDefending = playerDefending;

    int dmgTotal = calculateDamage(
        e.getStats(),
        p.getTotalDefense(),
        wasDefending,
        playerState.defendsInRow,
        enemyState.isAgro,
        playerState.isNextAttackAgro
    );

    // Consume defense after one incoming attack.
    playerDefending = false;

    if (enemyState.isAgro)
    {
        std::cout
            << e.getName()
            << " unleashes an Agro strike! (x2 damage)\n";

        enemyState.isAgro = false;
        enemyState.isNextAttackAgro = false;
    }

    std::stringstream ss;

    ss << e.getName()
        << " attacks "
        << p.getName()
        << " for "
        << dmgTotal
        << " damage.";

    addCombatEvent(ss.str());

    p.setCurrentHealth(p.getCurrentHealth() - dmgTotal);

    playerState.health = p.getCurrentHealth();

    // Death takes priority over counterattacking.
    if (p.getCurrentHealth() <= 0)
    {
        addCombatEvent(
            p.getName() + " has been defeated!");

        combatResult = CombatResult::Death;

        playerDead = true;
        combatOver = true;

        handlePlayerDeath(p);
        return;
    }

    // Counterattacks occur only when the defending player survives.
    if (wasDefending)
    {
        successfulCounters++;

        int counterDamage = calculateCounterDamage(p);

        e.current_health -= counterDamage;

        if (e.current_health < 0)
            e.current_health = 0;

        enemyState.health = e.current_health;

        if (e.current_health <= 0)
        {
            handleEnemyDefeat(e);
            return;
        }

        std::stringstream counterMessage;

        counterMessage
            << "Counterattack! "
            << p.getName()
            << " deals "
            << counterDamage
            << " damage.";

        addCombatEvent(counterMessage.str());
    }

    std::cout
        << p.getName()
        << "'s HP: "
        << p.getCurrentHealth()
        << "\n";

    playerState.health = p.getCurrentHealth();
    enemyState.health = e.current_health;

    playerState.isNextAttackAgro = false;
}


void CombatEngine::enemyDefend(Player& p, Enemy& e)
{
    if (combatOver)
        return;

    // A skipped defensive action does not activate defense.
    if (consumeTranquil(enemyState))
    {
        addCombatEvent(
            e.getName() + " is tranquil and cannot act!");

        return;
    }

    addCombatEvent(e.getName() + " defends!");

    updateCombatState(enemyState, false, true);

    // Defending interrupts Agro momentum.
    enemyState.isNextAttackAgro = false;

    // Protect against the next incoming player attack.
    enemyDefending = true;
}


// ============================================================
// Damage Calculations
// ============================================================

int CombatEngine::calculateDamage(
    const Stats& attackerStats,
    int defenderDefense,
    bool defenderDefending,
    int defendsInRow,
    bool attackerAgro,
    bool defenderAgroFlag)
{
    // Two consecutive defensive actions provide a full block.
    if (defenderDefending && defendsInRow >= 2)
        return 0;

    // Preserve minimum attack damage and prevent 0/0.
    if (attackerStats.attack <= 0)
        return attackerAgro ? 2 : 1;

    float defenseMultiplier =
        defenderAgroFlag ? 0.5f : 1.0f;

    float effectiveDefense =
        defenderDefense * defenseMultiplier;

    // Ratio-based defense reduces incoming damage.
    float dmgMultiplier =
        static_cast<float>(attackerStats.attack) /
        (attackerStats.attack + effectiveDefense);

    if (defenderDefending && defendsInRow == 1)
        dmgMultiplier *= 0.5f;

    int dmgTotal =
        roll(
            attackerStats.attack * 0.9,
            attackerStats.attack * 1.1
        ) * dmgMultiplier;

    // Ordinary attacks deal at least one damage.
    dmgTotal = std::max(1, dmgTotal);

    if (attackerAgro)
        dmgTotal *= 2;

    return dmgTotal;
}


int CombatEngine::calculateCounterDamage(const Player& p)
{
    constexpr float COUNTER_MULTIPLIER = 0.25f;

    return std::max(
        1,
        static_cast<int>(
            p.getTotalAttack() * COUNTER_MULTIPLIER
            )
    );
}


// ============================================================
// Momentum and Tranquil State Management
// ============================================================

void CombatEngine::updateCombatState(
    CombatState& state,
    bool didAttack,
    bool didDefend)
{
    if (didAttack)
    {
        state.attacksInRow++;
        state.defendsInRow = 0;

        if (state.attacksInRow == 3)
        {
            state.isAgro = true;
            state.isNextAttackAgro = true;
            state.attacksInRow = 0;
        }
    }
    else if (didDefend)
    {
        state.defendsInRow++;
        state.attacksInRow = 0;

        if (state.defendsInRow == 3)
        {
            state.isTranquil = true;
            state.isNextAttackTranquil = true;

            std::cout
                << "You enter a Tranquil state! "
                << "Your next turn will be skipped.\n";
        }
    }
    else
    {
        state.attacksInRow = 0;
        state.defendsInRow = 0;
    }
}


bool CombatEngine::consumeTranquil(CombatState& state)
{
    if (!state.isNextAttackTranquil)
        return false;

    state.isNextAttackTranquil = false;
    state.isTranquil = false;

    // Skipped actions break both momentum streaks.
    state.attacksInRow = 0;
    state.defendsInRow = 0;

    return true;
}


// ============================================================
// Combat Outcomes and Death Penalties
// ============================================================

void CombatEngine::handleEnemyDefeat(Enemy& e)
{
    addCombatEvent(
        e.getName() + " has been defeated!");

    std::cout
        << e.getName()
        << " has been defeated!\n";

    combatResult = CombatResult::Victory;

    enemyDead = true;
    combatOver = true;
}


void CombatEngine::handlePlayerDeath(Player& player)
{
    int lostGold = player.getGold() / 2;

    player.spendGold(lostGold);

    if (player.getGold() < 25)
        player.setGold(25);

    int lostXP = player.getXP() / 4;

    player.deductXP(lostXP);

    // Restore health for post-death recovery.
    player.setCurrentHealth(player.getMaxHealth() / 2);

    lastLostGold = lostGold;
    lastLostXP = lostXP;
}


// ============================================================
// Combat Event Logging
// ============================================================

void CombatEngine::addCombatEvent(const std::string& message)
{
    combatEvents.push_back(message);

    std::cout << message << '\n';
}


// ============================================================
// Combat Status Accessors
// ============================================================

CombatResult CombatEngine::getCombatResult() const
{
    return combatResult;
}


int CombatEngine::getSuccessfulCounters() const
{
    return successfulCounters;
}