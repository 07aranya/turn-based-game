#ifndef GAME_CONTROLLER_H
#define GAME_CONTROLLER_H

#include <memory>
#include <string>
#include <vector>
#include "Battle.h"
#include "Gauntlet.h"

struct FightSummary {
    int damageDealt = 0;
    int damageTaken = 0;
    int healingReceived = 0;
    int itemsUsed = 0;
    std::vector<std::string> skillsUnlocked;
    std::vector<ActionRecord> actions;
};

enum class GameProgress {
    PLAYER_TURN,
    PLAYER_ACTION_RESOLVED,
    ENEMY_TURN_PENDING,
    ENEMY_ACTION_RESOLVED,
    BATTLE_WIN_PENDING,
    BATTLE_LOSS_PENDING,
    FIGHT_WON,
    FIGHT_RESTARTED,
    RUN_COMPLETE
};

// Coordinates player input, automatic enemy turns, battle outcomes, and
// Gauntlet progression. Rendering and input-device details stay outside.
class GameController {
private:
    Gauntlet gauntlet;
    std::vector<std::string> pendingMessages;
    FightSummary lastFightSummary;

    void collectBattleEvents(Battle& battle);
    GameProgress resolveBattleOutcome(Battle& battle);
    GameProgress reportPendingBattleOutcome(Battle& battle);

public:
    explicit GameController(std::unique_ptr<Character> playerCharacter);

    // Resolves the queued speed-ordered actions after the player chooses, then
    // returns for the next choice or a completed-battle transition.
    GameProgress advance();

    // Staged progression for renderers that need to show each action before the
    // next combatant acts. Both staged and console paths ask for a choice first.
    GameProgress beginTurnStep();
    GameProgress processEnemyTurnStep();
    GameProgress submitPlayerActionStep(PlayerAction action, int skillId = -1);
    GameProgress resolvePendingBattleOutcome();

    // Submits a player action and advances the game to its next decision point.
    GameProgress submitPlayerAction(PlayerAction action, int skillId = -1);
    std::vector<std::string> takeMessages();
    const FightSummary& getLastFightSummary() const { return lastFightSummary; }

    Gauntlet& getGauntlet() { return gauntlet; }
    const Gauntlet& getGauntlet() const { return gauntlet; }
    Battle* getCurrentBattle() const { return gauntlet.getCurrentBattle(); }
};

#endif // GAME_CONTROLLER_H
