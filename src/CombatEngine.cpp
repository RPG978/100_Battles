#include "CombatEngine.h"
#include "Random.h"
#include <algorithm>
#include <iostream>
#include <vector>
#include <sstream>

void CombatEngine::start(Player& p, Enemy& e)
{
    combatResult = CombatResult::InProgress;

    playerDead = false;
    enemyDead = false;
    combatOver = false;

    successfulCounters = 0;

    playerDefending = false;
    enemyDefending = false;

    playerState = CombatState{};
    enemyState = CombatState{};

    // Force recalculation if max hp is 0
    if (p.getMaxHealth() <= 0)
        p.recalculateHealth();

    // Ensure enemy HP is initialized
    e.max_health = e.stats.health;
    e.current_health = e.stats.health;

    playerState.health = p.getCurrentHealth();
    playerState.maxHealth = p.getMaxHealth();

    enemyState.health = e.getCurrentHealth();
    enemyState.maxHealth = e.getMaxHealth();
}

void CombatEngine::reset()
{
    combatOver = false;

    playerDefending = false;
    enemyDefending = false;

    playerState = CombatState{};
    enemyState = CombatState{};
}

int CombatEngine::calculateDamage(const Stats& attackerStats,
    int defenderDefense,
    bool defenderDefending,
    int defendsInRow,
    bool attackerAgro,
    bool defenderAgroFlag) {

    // Full block takes priority over minimum damage.
    if (defenderDefending && defendsInRow >= 2) {
        return 0;
    }

    float defenseMultiplier = defenderAgroFlag ? 0.5f : 1.0f;

    float effectiveDefense =
        defenderDefense * defenseMultiplier;

    float dmgMultiplier =
        static_cast<float>(attackerStats.attack) /
        (attackerStats.attack + effectiveDefense);

    if (defenderDefending && defendsInRow == 1) {
        dmgMultiplier *= 0.5f;
    }

    int dmgTotal = roll(attackerStats.attack * 0.9, attackerStats.attack * 1.1) * dmgMultiplier;

    dmgTotal = std::max(1, dmgTotal);

    if (attackerAgro) {
        dmgTotal *= 2;
    }

    return dmgTotal;
}

void CombatEngine::playerAttack(Player& p, Enemy& e) {
    if (combatOver) return;

    updateCombatState(playerState, true, false);

    addCombatEvent("You attack!");

    if (playerState.isNextAttackTranquil) {
        std::cout << p.getName() << " is tranquil and cannot act!\n";
        playerState.isNextAttackTranquil = false;
        enemyTurn(p, e);
        return;
    }

    int dmgTotal = calculateDamage(
        p.getTotalStats(),
        e.getStats().defense,
        enemyDefending,
        enemyState.defendsInRow,
        playerState.isAgro,
        enemyState.isNextAttackAgro
    );

    if (playerState.isAgro) {
        std::cout << p.getName() << " unleashes an Agro strike! (x2 damage)\n";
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
    if (e.current_health < 0) e.current_health = 0;

    std::cout << e.getName() << "'s HP: " << e.current_health << "\n";

    enemyState.health = e.current_health;
    playerState.health = p.getCurrentHealth();

    if (e.current_health <= 0) {
        handleEnemyDefeat(e);
        return;
    }

    enemyState.isNextAttackAgro = false;

    enemyTurn(p, e);
}

void CombatEngine::playerDefend(Player& p, Enemy& e) {
    if (combatOver) return;

    addCombatEvent("You defend!");

    // Tranquil: player loses their turn
    if (playerState.isNextAttackTranquil) {
        std::cout << p.getName() << " is tranquil and cannot act!\n";
        
        playerState.isNextAttackTranquil = false;
        playerState.isTranquil = false;
        playerState.defendsInRow = 0;

        enemyTurn(p, e);
        return;
    }

    // Mark that the player is defending this turn
    playerDefending = true;
    std::cout << p.getName() << " braces for impact!\n";

    // Update streaks (attack = false, defend = true)
    updateCombatState(playerState, false, true);

    // Reset one-turn Agro flag (defending breaks Agro momentum)
    playerState.isNextAttackAgro = false;

    // Enemy takes their turn
    enemyTurn(p, e);
}

void CombatEngine::enemyTurn(Player& p, Enemy& e) {

    EnemyAction action = ai.chooseAction(p, e, playerState, enemyState);

    if (action == EnemyAction::Attack)
        enemyAttack(p, e);
    else
        enemyDefend(p, e);
}

void CombatEngine::enemyAttack(Player& p, Enemy& e) {
    if (combatOver) return;

    updateCombatState(enemyState, true, false);

    addCombatEvent(
        e.getName() + " attacks!");

    if (enemyState.isNextAttackTranquil) {
        std::cout << e.getName() << " is tranquil and cannot act!\n";
        enemyState.isNextAttackTranquil = false;
        enemyState.isTranquil = false;
        return;
    }

    int dmgTotal = calculateDamage(
        e.getStats(),
        p.getTotalDefense(),
        playerDefending,
        playerState.defendsInRow,
        enemyState.isAgro,
        playerState.isNextAttackAgro
    );

    if (enemyState.isAgro) {
        std::cout << e.getName() << " unleashes an Agro strike! (x2 damage)\n";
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

    if (p.getCurrentHealth() < 0) p.setCurrentHealth(0);

    // Counter Attack calc
    if (playerDefending)
    {
        successfulCounters++;
        int counterDamage = calculateCounterDamage(p);

        e.current_health -= counterDamage;

        if (e.current_health < 0)
            e.current_health = 0;

        enemyState.health =
            e.current_health;

        if (e.current_health <= 0)
        {
            handleEnemyDefeat(e);
            return;
        }

        std::stringstream ss;

        ss << "Counterattack! "
            << p.getName()
            << " deals "
            << counterDamage
            << " damage.";

        addCombatEvent(ss.str());
    }

    std::cout << p.getName() << "'s HP: " << p.getCurrentHealth() << "\n";

    playerDefending = false;

    playerState.health = p.getCurrentHealth();
    enemyState.health = e.current_health;

    if (p.getCurrentHealth() <= 0) {
        std::cout << p.getName() << " has been defeated!\n";
        
        combatResult = CombatResult::Death;
        
        playerDead = true;
        combatOver = true;

        handlePlayerDeath(p);

        return;
    }

    playerState.isNextAttackAgro = false;
}

void CombatEngine::enemyDefend(Player& p, Enemy& e) {
    if (combatOver) return;

    addCombatEvent(
        e.getName() + " defends!");

    // Update streaks (enemy defended)
    updateCombatState(enemyState, false, true);

    // Defending breaks Agro momentum
    enemyState.isNextAttackAgro = false;

    // Mark enemy as defending for the next incoming attack
    enemyDefending = true;

    // If enemy was tranquil, consume it (mirrors playerDefend)
    if (enemyState.isNextAttackTranquil) {
        enemyState.isNextAttackTranquil = false;
        enemyState.isTranquil = false;
        enemyState.defendsInRow = 0;
    }

    // Enemy does NOT attack this turn — player gets next move
}

void CombatEngine::tryRun(Player& p, Enemy& e) {
    if (combatOver) return;

    if (roll(1, 100) <= 40) {
        addCombatEvent(
            p.getName() + " successfully escaped!");

        combatResult = CombatResult::Escape;
        combatOver = true;
    }
    else {
        addCombatEvent(
            p.getName() + " failed to escape!");

        enemyTurn(p, e);
    }

    // sync snapshot
    playerState.health = p.getCurrentHealth();
    enemyState.health = e.current_health;
}

void CombatEngine::useItem(Player& p,
    const std::string& item)
{
    std::stringstream ss;

    ss << p.getName()
        << " tries to use "
        << item
        << "...";

    addCombatEvent(ss.str());

    addCombatEvent(
        "But items aren't implemented yet.");
}

void CombatEngine::updateCombatState(CombatState& state, bool didAttack, bool didDefend) {

    if (didAttack) {
        state.attacksInRow++;
        state.defendsInRow = 0;

        if (state.attacksInRow == 3) {
            state.isAgro = true;
            state.isNextAttackAgro = true;
            state.attacksInRow = 0;
        }
    }
    else if (didDefend) {
        state.defendsInRow++;
        state.attacksInRow = 0;

        if (state.defendsInRow == 3) {
            state.isTranquil = true;
            state.isNextAttackTranquil = true;

            std::cout << "You enter a Tranquil state! Your next turn will be skipped.\n";
        }
    }
    else {
        state.attacksInRow = 0;
        state.defendsInRow = 0;
    }
}

void CombatEngine::awardRewards(
    Player& player,
    const Enemy& enemy)
{
    int bonusGold =
        successfulCounters;

    int bonusXP =
        successfulCounters * 2;

    player.addGold(
        enemy.rewardGold + bonusGold);

    player.addXP(
        enemy.rewardXP + bonusXP);

    if (enemy.rewardLoot)
    {
        player.equipWeapon(
            enemy.rewardLoot);
    }
}

void CombatEngine::handlePlayerDeath(Player& player)
{
    int lostGold = player.getGold() / 2;

    player.spendGold(lostGold);

    if (player.getGold() < 25)
    {
        player.setGold(25);
    }

    int lostXP = player.getXP() / 4;
    player.deductXP(lostXP);

    player.setCurrentHealth(player.getMaxHealth() / 2);

    // Store penalty values locally
    lastLostGold = lostGold;
    lastLostXP = lostXP;
}

CombatResult CombatEngine::getCombatResult() const
{
    return combatResult;
}

void CombatEngine::addCombatEvent(const std::string& message)
{
    combatEvents.push_back(message);

    std::cout << message << '\n';
}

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

int CombatEngine::calculateCounterDamage(
    const Player& p)
{
    constexpr float COUNTER_MULTIPLIER = 0.25f;

    return std::max(
        1,
        static_cast<int>(
            p.getTotalAttack() *
            COUNTER_MULTIPLIER));
}

int CombatEngine::getSuccessfulCounters() const
{
    return successfulCounters;
}
