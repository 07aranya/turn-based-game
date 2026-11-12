#include "BattleRenderer.h"
#include "Samurai.h"
#include "Psychic.h"
#include <string>

int main() {
    Samurai player("Aranya");
    Psychic enemy("Wild Psychic");

    Battle battle(&player, &enemy, 3);
    battle.startBattle();

    BattleRenderer renderer(800, 600);
    std::string message = "A wild " + enemy.getName() + " appeared!";

    while (renderer.isWindowOpen()) {
        int keyPressed = renderer.pollActionKeyPress(); // 0 = none, 1-4 = that action key

        if (!battle.isBattleOver() && battle.isPlayerTurn() && keyPressed != 0) {
            switch (keyPressed) {
                case 1:
                    battle.processPlayerTurn(PlayerAction::ATTACK);
                    message = player.getName() + " attacks!";
                    break;
                case 2:
                    battle.processPlayerTurn(PlayerAction::SKILL, 0); // skill id 0 = each class's root skill
                    message = player.getName() + " used a skill!";
                    break;
                case 3:
                    battle.processPlayerTurn(PlayerAction::ITEM);
                    message = player.getName() + " used a potion!";
                    break;
                case 4:
                    battle.processPlayerTurn(PlayerAction::DEFEND);
                    message = player.getName() + " is defending!";
                    break;
            }
            const ActionRecord* lastPlayerAction = battle.getLastAction();
            if (lastPlayerAction && lastPlayerAction->actor == player.getName() &&
                lastPlayerAction->action == "Stunned (turn skipped)") {
                message = player.getName() + " is stunned and loses the turn!";
            }
        }

        // Resolve the enemy automatically whenever the speed-based order gives
        // it the active turn. Player input is accepted only on the player's turn.
        if (!battle.isBattleOver() && !battle.isPlayerTurn()) {
            battle.processEnemyTurn();
            const ActionRecord* lastAction = battle.getLastAction();
            if (lastAction) {
                message = lastAction->action == "Stunned (turn skipped)"
                    ? enemy.getName() + " is stunned and loses the turn!"
                    : enemy.getName() + " used " + lastAction->action + "!";
            }
        }

        if (battle.isBattleOver()) {
            message = (battle.checkResult() == BattleResult::PLAYER_WIN)
                       ? "You won the battle!"
                       : "You were defeated...";
        }

        renderer.render(battle, message);
    }

    return 0;
}
