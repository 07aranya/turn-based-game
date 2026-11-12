#include <iostream>
#include "Battle.h"
#include "Samurai.h"
#include "Psychic.h"

int main() {
    Samurai hero("Aranya");
    Psychic foe("Wild Psychic");

    Battle battle(&hero, &foe, 3);
    battle.startBattle();

    int turnCount = 0;
    while (!battle.isBattleOver() && turnCount < 30) { // safety cap in case of infinite loop bug
        turnCount++;
        std::cout << "-- Turn " << turnCount << " --\n";

        if (battle.isPlayerTurn()) {
            battle.processPlayerTurn(PlayerAction::ATTACK);
            std::cout << "Player attacks. Enemy HP: " << battle.getEnemy()->getHp() << "\n";
        } else {
            battle.processEnemyTurn();
            std::cout << "Enemy acts. Player HP: " << battle.getPlayer()->getHp() << "\n";
        }
    }

    std::cout << "\n--- Battle Over ---\n";
    BattleResult result = battle.checkResult();
    if (result == BattleResult::PLAYER_WIN) {
        std::cout << "Player wins!\n";
    } else if (result == BattleResult::PLAYER_LOSS) {
        std::cout << "Player loses!\n";
    } else {
        std::cout << "Hit turn cap - something's wrong if this prints.\n";
    }

    std::cout << "Final Player HP: " << battle.getPlayer()->getHp() << "\n";
    std::cout << "Final Enemy HP: " << battle.getEnemy()->getHp() << "\n";

    // Quick check on defend + item mechanics too
    std::cout << "\n--- Defend + Item check ---\n";
    Battle b2(&hero, &foe, 3);
    b2.startBattle();
    while (!b2.isPlayerTurn() && !b2.isBattleOver()) b2.processEnemyTurn();
    b2.processPlayerTurn(PlayerAction::DEFEND);
    int hpBefore = b2.getPlayer()->getHp();
    b2.processEnemyTurn(); // opposing turn consumes the defend stance
    std::cout << "Player HP before defended hit: " << hpBefore
              << " -> after: " << b2.getPlayer()->getHp() << "\n";

    b2.processPlayerTurn(PlayerAction::ATTACK);
    int hpBeforeUndefended = b2.getPlayer()->getHp();
    b2.processEnemyTurn(); // should do FULL damage now (defend expired)
    std::cout << "Player HP before unguarded hit: " << hpBeforeUndefended
              << " -> after: " << b2.getPlayer()->getHp() << "\n";

    std::cout << "Potions before: " << b2.getPotionsRemaining();
    b2.processPlayerTurn(PlayerAction::ITEM);
    std::cout << " | after using one: " << b2.getPotionsRemaining()
              << " | HP: " << b2.getPlayer()->getHp() << "\n";

    return 0;
}
