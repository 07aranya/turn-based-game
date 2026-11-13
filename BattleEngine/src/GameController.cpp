#include "GameController.h"

#include <algorithm>
#include <utility>

GameController::GameController(std::unique_ptr<Character> playerCharacter)
    : gauntlet(std::move(playerCharacter)) {}

void GameController::collectBattleEvents(Battle& battle) {
    while (battle.hasPendingEvents()) {
        pendingMessages.push_back(battle.getNextEvent().message);
    }
}

GameProgress GameController::advance() {
    while (!gauntlet.isRunComplete()) {
        Battle* battle = gauntlet.getCurrentBattle();
        if (!battle) return GameProgress::RUN_COMPLETE;
        collectBattleEvents(*battle);

        if (battle->isBattleOver()) {
            return resolveBattleOutcome(*battle);
        }

        if (battle->isPlayerActionSelectionPending()) return GameProgress::PLAYER_TURN;

        battle->processQueuedRoundAction();
        collectBattleEvents(*battle);
    }

    return GameProgress::RUN_COMPLETE;
}

GameProgress GameController::resolveBattleOutcome(Battle& battle) {
    const bool playerWon = battle.checkResult() == BattleResult::PLAYER_WIN;
    lastFightSummary = {};
    lastFightSummary.actions = battle.getRecentActions();
    lastFightSummary.skillsUnlocked = battle.getSkillsUnlockedThisFight();
    for (const ActionRecord& action : lastFightSummary.actions) {
        if (action.actor == battle.getPlayer()->getName()) {
            lastFightSummary.damageDealt += std::max(0, action.damage);
            lastFightSummary.healingReceived += action.healing;
            if (action.action == "Potion" || action.action == "Health Potion" ||
                action.action == "Mana Elixir" || action.action == "Purifying Tonic") {
                ++lastFightSummary.itemsUsed;
            }
        } else if (action.target == battle.getPlayer()->getName()) {
            lastFightSummary.damageTaken += std::max(0, action.damage);
        }
    }
    gauntlet.resolveCurrentBattle();

    if (!playerWon) {
        if (Battle* retry = gauntlet.getCurrentBattle()) collectBattleEvents(*retry);
        return GameProgress::FIGHT_RESTARTED;
    }
    if (gauntlet.isRunComplete()) return GameProgress::RUN_COMPLETE;
    if (Battle* nextBattle = gauntlet.getCurrentBattle()) collectBattleEvents(*nextBattle);
    return GameProgress::FIGHT_WON;
}

GameProgress GameController::reportPendingBattleOutcome(Battle& battle) {
    const bool playerWon = battle.checkResult() == BattleResult::PLAYER_WIN;
    pendingMessages.push_back(playerWon
        ? battle.getEnemy()->getName() + " defeated! Press Space to view the result."
        : battle.getPlayer()->getName() + " was defeated. Press Space to view the result.");
    return playerWon ? GameProgress::BATTLE_WIN_PENDING : GameProgress::BATTLE_LOSS_PENDING;
}

GameProgress GameController::resolvePendingBattleOutcome() {
    if (gauntlet.isRunComplete()) return GameProgress::RUN_COMPLETE;
    Battle* battle = gauntlet.getCurrentBattle();
    if (!battle) return GameProgress::RUN_COMPLETE;
    if (!battle->isBattleOver()) return beginTurnStep();
    const bool playerWon = battle->checkResult() == BattleResult::PLAYER_WIN;
    const GameProgress result = resolveBattleOutcome(*battle);
    return playerWon && result == GameProgress::RUN_COMPLETE
        ? GameProgress::FIGHT_WON : result;
}

GameProgress GameController::beginTurnStep() {
    if (gauntlet.isRunComplete()) return GameProgress::RUN_COMPLETE;
    Battle* battle = gauntlet.getCurrentBattle();
    if (!battle) return GameProgress::RUN_COMPLETE;
    collectBattleEvents(*battle);

    if (battle->isBattleOver()) return reportPendingBattleOutcome(*battle);
    return battle->isPlayerActionSelectionPending()
        ? GameProgress::PLAYER_TURN
        : GameProgress::ENEMY_TURN_PENDING;
}

GameProgress GameController::processEnemyTurnStep() {
    if (gauntlet.isRunComplete()) return GameProgress::RUN_COMPLETE;
    Battle* battle = gauntlet.getCurrentBattle();
    if (!battle) return GameProgress::RUN_COMPLETE;
    collectBattleEvents(*battle);

    if (battle->isBattleOver()) return reportPendingBattleOutcome(*battle);
    if (battle->isPlayerActionSelectionPending()) return GameProgress::PLAYER_TURN;
    const bool playerActed = battle->processQueuedRoundAction();
    collectBattleEvents(*battle);
    if (battle->isBattleOver()) return reportPendingBattleOutcome(*battle);
    return playerActed ? GameProgress::PLAYER_ACTION_RESOLVED
                       : GameProgress::ENEMY_ACTION_RESOLVED;
}

GameProgress GameController::submitPlayerActionStep(PlayerAction action, int skillId) {
    if (gauntlet.isRunComplete()) return GameProgress::RUN_COMPLETE;
    Battle* battle = gauntlet.getCurrentBattle();
    if (!battle) return GameProgress::RUN_COMPLETE;
    collectBattleEvents(*battle);

    if (battle->isBattleOver()) return reportPendingBattleOutcome(*battle);
    if (!battle->isPlayerActionSelectionPending()) return GameProgress::ENEMY_TURN_PENDING;
    if (!battle->queuePlayerAction(action, skillId)) {
        collectBattleEvents(*battle);
        return GameProgress::PLAYER_TURN;
    }
    collectBattleEvents(*battle);
    return GameProgress::ENEMY_TURN_PENDING;
}

GameProgress GameController::submitPlayerAction(PlayerAction action, int skillId) {
    if (gauntlet.isRunComplete()) return GameProgress::RUN_COMPLETE;

    Battle* battle = gauntlet.getCurrentBattle();
    if (!battle) return GameProgress::RUN_COMPLETE;

    if (!battle->queuePlayerAction(action, skillId)) {
        collectBattleEvents(*battle);
        return GameProgress::PLAYER_TURN;
    }
    collectBattleEvents(*battle);
    return advance();
}

std::vector<std::string> GameController::takeMessages() {
    std::vector<std::string> messages;
    messages.swap(pendingMessages);
    return messages;
}
