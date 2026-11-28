#include "Battle.h"
#include "EnemyAI.h"
#include <algorithm>

Battle::Battle(Character* player, Character* enemy, int startingPotions) {
    this->player = player;
    this->enemy = enemy;
    potionsRemaining = startingPotions;
    result = BattleResult::ONGOING;
    activeTurnIndex = 0;
    queuedPlayerAction = false;
    selectedPlayerAction = PlayerAction::ATTACK;
    selectedSkillId = -1;
}

void Battle::buildTurnOrder() {
    turnManager.clear();
    turnManager.addCombatant(player);
    turnManager.addCombatant(enemy);

    turnOrder.clear();
    while (!turnManager.isEmpty()) {
        turnOrder.push_back(turnManager.getNextTurn());
    }
    activeTurnIndex = 0;
}

bool Battle::isPlayerTurn() const {
    return !isBattleOver() && !turnOrder.empty() &&
           turnOrder[activeTurnIndex] == player;
}

bool Battle::isNextScheduledActorPlayer() const {
    return !turnOrder.empty() && activeTurnIndex < turnOrder.size() &&
           turnOrder[activeTurnIndex] == player;
}

bool Battle::queuePlayerAction(PlayerAction action, int skillId) {
    if (isBattleOver() || queuedPlayerAction) return false;
    if (!player->isStunned() && action == PlayerAction::SKILL &&
        !player->isSkillUnlocked(skillId)) {
        eventQueue.enqueue({"Skill " + std::to_string(skillId) + " is locked"});
        return false;
    }

    selectedPlayerAction = action;
    selectedSkillId = skillId;
    queuedPlayerAction = true;
    if (!turnOrder.empty() && activeTurnIndex < turnOrder.size()) {
        eventQueue.enqueue({"Turn order by speed: " +
            turnOrder[activeTurnIndex]->getName() + " acts first"});
    }
    return true;
}

bool Battle::processQueuedRoundAction() {
    if (isBattleOver() || !queuedPlayerAction || turnOrder.empty() ||
        activeTurnIndex >= turnOrder.size()) return false;

    const bool playerActs = turnOrder[activeTurnIndex] == player;
    if (playerActs) performPlayerAction(selectedPlayerAction, selectedSkillId);
    else performEnemyAction();
    finishActiveTurn();
    return playerActs;
}

void Battle::finishActiveTurn() {
    if (isBattleOver() || turnOrder.empty()) return;

    // A defend stance lasts until the opposing combatant finishes its next turn.
    if (turnOrder[activeTurnIndex] == player) enemy->clearDefending();
    else player->clearDefending();

    ++activeTurnIndex;
    if (activeTurnIndex == turnOrder.size()) {
        queuedPlayerAction = false;
        tickEndOfTurnEffects();
        buildTurnOrder(); // Re-read speed in case a temporary effect changed it.
    }
}

void Battle::startBattle()
{
    queuedPlayerAction = false;
    playerDamageHistory.clear();
    player->resetForNewBattle();
    enemy->resetForNewBattle();
    buildTurnOrder();

    actionHistory.clear();
    eventQueue.clear();
    unlockedSkillsAtStart.clear();
    for (const SkillNode* node : player->getSkillTree().getAllNodes())
        if (node->unlocked) unlockedSkillsAtStart.push_back(node->skillId);
    eventQueue.enqueue({"Battle started: " + player->getName() +
                        " vs " + enemy->getName()});
}

std::vector<std::string> Battle::getSkillsUnlockedThisFight() const {
    std::vector<std::string> unlocked;
    for (const SkillNode* node : player->getSkillTree().getAllNodes()) {
        if (node->unlocked && std::find(unlockedSkillsAtStart.begin(), unlockedSkillsAtStart.end(),
                                        node->skillId) == unlockedSkillsAtStart.end())
            unlocked.push_back(node->skillName);
    }
    return unlocked;
}

BattleResult Battle::checkResult() const
{
    if (!enemy->isAlive())
    {
        return BattleResult::PLAYER_WIN;
    }
    if (!player->isAlive())
    {
        return BattleResult::PLAYER_LOSS;
    }
    return BattleResult::ONGOING;
}

bool Battle::isBattleOver() const
{
    return checkResult() != BattleResult::ONGOING;
}

void Battle::processEnemyTurn()
{
    if (isBattleOver() || turnOrder.empty() || turnOrder[activeTurnIndex] != enemy) return;

    performEnemyAction();
    finishActiveTurn();
}

void Battle::performEnemyAction() {
    if (enemy->isStunned()) {
        actionHistory.push({enemy->getName(), "Stunned (turn skipped)", enemy->getName()});
        eventQueue.enqueue({enemy->getName() + " is stunned and skips the turn"});
        enemy->consumeStunTurn();
        return;
    }

    const int skillId = EnemyAI::chooseSkill(*enemy, *player);
    const int hpBefore = player->getHp();
    if (skillId >= 0) {
        enemy->useSkill(skillId, *player);
        const std::string action = "Skill " + std::to_string(skillId);
        actionHistory.push({enemy->getName(), action, player->getName(), hpBefore - player->getHp(), 0});
        eventQueue.enqueue({enemy->getName() + " used " + action + " on " + player->getName()});
    } else {
        enemy->basicAttack(*player);
        actionHistory.push({enemy->getName(), "Basic Attack", player->getName(), hpBefore - player->getHp(), 0});
        eventQueue.enqueue({enemy->getName() + " used Basic Attack on " + player->getName()});
    }
}

void Battle::processPlayerTurn(PlayerAction action, int skillId)
{
    if (!isPlayerTurn()) return;

    if (performPlayerAction(action, skillId)) finishActiveTurn();
}

bool Battle::performPlayerAction(PlayerAction action, int skillId) {
    if (player->isStunned()) {
        actionHistory.push({player->getName(), "Stunned (turn skipped)", player->getName()});
        eventQueue.enqueue({player->getName() + " is stunned and skips the turn"});
        player->consumeStunTurn();
        return true;
    }

    if (action == PlayerAction::SKILL && !player->isSkillUnlocked(skillId)) {
        eventQueue.enqueue({"Skill " + std::to_string(skillId) + " is locked"});
        return false; // A locked skill does not consume the player's turn.
    }

    switch (action)
    {
    case PlayerAction::ATTACK:
        {
        const int hpBefore = enemy->getHp();
        player->basicAttack(*enemy);
        const int dealt = hpBefore - enemy->getHp();
        if (dealt > 0) playerDamageHistory.push(dealt);
        actionHistory.push({player->getName(), "Basic Attack", enemy->getName(), dealt, 0});
        eventQueue.enqueue({player->getName() + " used Basic Attack on " + enemy->getName()});
        if (isMomentumSurgeActive()) {
            player->regenMana(2);
            eventQueue.enqueue({"[MOMENTUM SURGE] Rolling DPS (" +
                                std::to_string(static_cast<int>(playerDamageHistory.average())) +
                                ") granted +2 Mana!"});
        }
        break;
        }

    case PlayerAction::DEFEND:
        player->defend();
        actionHistory.push({player->getName(), "Defend", player->getName()});
        eventQueue.enqueue({player->getName() + " is defending"});
        break;

    case PlayerAction::SKILL:
        {
        const int hpBefore = enemy->getHp();
        const int playerHpBefore = player->getHp();
        player->useSkill(skillId, *enemy);
        const int dealt = hpBefore - enemy->getHp();
        if (dealt > 0) playerDamageHistory.push(dealt);
        actionHistory.push({player->getName(), "Skill " + std::to_string(skillId),
                            enemy->getName(), dealt,
                            player->getHp() - playerHpBefore});
        eventQueue.enqueue({player->getName() + " used skill " +
                            std::to_string(skillId) + " on " + enemy->getName()});
        if (isMomentumSurgeActive()) {
            player->regenMana(2);
            eventQueue.enqueue({"[MOMENTUM SURGE] Rolling DPS (" +
                                std::to_string(static_cast<int>(playerDamageHistory.average())) +
                                ") granted +2 Mana!"});
        }
        break;
        }

    case PlayerAction::ITEM:
        if (potionsRemaining > 0)
        {
            potionsRemaining--;
            if (skillId == 1) // Mana Elixir
            {
                const int manaBefore = player->getMana();
                player->regenMana(25);
                actionHistory.push({player->getName(), "Mana Elixir", player->getName(), 0, 0});
                eventQueue.enqueue({player->getName() + " used Mana Elixir (+" +
                                    std::to_string(player->getMana() - manaBefore) + " MP)"});
            }
            else if (skillId == 2) // Purifying Tonic
            {
                const int hpBefore = player->getHp();
                player->heal(15);
                player->clearStatusEffects();
                actionHistory.push({player->getName(), "Purifying Tonic", player->getName(), 0,
                                    player->getHp() - hpBefore});
                eventQueue.enqueue({player->getName() + " used Purifying Tonic (Cured status, +15 HP)"});
            }
            else // Health Potion (default / 0 / -1)
            {
                const int hpBefore = player->getHp();
                player->heal(35);
                actionHistory.push({player->getName(), "Health Potion", player->getName(), 0,
                                    player->getHp() - hpBefore});
                eventQueue.enqueue({player->getName() + " used Health Potion (+35 HP)"});
            }
        }
        else
        {
            eventQueue.enqueue({"No items remaining"});
        }
        break;
    }

    return true;
}

void Battle::tickEndOfTurnEffects() {
    player->tickStatusEffects();
    enemy->tickStatusEffects();
}
