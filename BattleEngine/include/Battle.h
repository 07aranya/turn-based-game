#ifndef BATTLE_H
#define BATTLE_H

#include <memory>
#include <vector>
#include "TurnManager.h"
#include "Character.h"
#include "ActionStack.h"
#include "BattleEventQueue.h"
#include "CircularBuffer.h"

class Character;

enum class BattleResult
{
    ONGOING,
    PLAYER_WIN,
    PLAYER_LOSS
};

enum class PlayerAction
{
    ATTACK,
    SKILL,
    ITEM,
    DEFEND
};

class Battle
{
private:
    Character *player;
    Character *enemy;
    TurnManager turnManager;
    BattleResult result;
    int potionsRemaining;
    std::vector<Character*> turnOrder;
    std::size_t activeTurnIndex;
    bool queuedPlayerAction;
    PlayerAction selectedPlayerAction;
    int selectedSkillId;
    std::vector<int> unlockedSkillsAtStart;

    // DSA additions:
    // Stack stores recent actions (LIFO).
    ActionStack actionHistory;

    // Queue stores generated battle events (FIFO).
    BattleEventQueue eventQueue;

    // Circular Buffer stores player damage across the last 4 turns (Ring Buffer).
    CircularBuffer<int, 4> playerDamageHistory;

public:
    Battle(Character *player, Character *enemy, int startingPotions = 3);

    void startBattle();
    bool isPlayerTurn() const;
    bool isPlayerActionSelectionPending() const { return !queuedPlayerAction; }
    bool isNextScheduledActorPlayer() const;
    bool queuePlayerAction(PlayerAction action, int skillId = -1);
    bool processQueuedRoundAction();
    void processPlayerTurn(PlayerAction action, int skillId = -1);
    void processEnemyTurn();
    void tickEndOfTurnEffects();

    BattleResult checkResult() const;
    bool isBattleOver() const;

    Character *getPlayer() const { return player; }
    Character *getEnemy() const { return enemy; }
    int getPotionsRemaining() const { return potionsRemaining; }

    // Stack access
    const ActionRecord* getLastAction() const { return actionHistory.top(); }
    int getActionHistorySize() const { return actionHistory.size(); }

    // Queue access
    bool hasPendingEvents() const { return !eventQueue.empty(); }
    BattleEvent getNextEvent() { return eventQueue.dequeue(); }
    int getPendingEventCount() const { return eventQueue.size(); }
    const std::vector<Character*>& getTurnOrder() const { return turnOrder; }
    std::size_t getActiveTurnIndex() const { return activeTurnIndex; }
    std::vector<ActionRecord> getRecentActions() const { return actionHistory.newestFirst(); }
    std::vector<std::string> getSkillsUnlockedThisFight() const;

    // Circular Buffer (Combat Momentum / Rolling DPS)
    float getRollingAverageDps() const { return playerDamageHistory.average(); }
    bool isMomentumSurgeActive() const {
        return playerDamageHistory.size() >= 2 && playerDamageHistory.average() >= 18.f;
    }
    const CircularBuffer<int, 4>& getDamageHistory() const { return playerDamageHistory; }

private:
    void buildTurnOrder();
    void finishActiveTurn();
    bool performPlayerAction(PlayerAction action, int skillId);
    void performEnemyAction();
};

#endif // BATTLE_H
