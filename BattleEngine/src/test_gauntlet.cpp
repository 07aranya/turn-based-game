#include <iostream>
#include <memory>
#include <cstdlib>
#include <ctime>
#include "Gauntlet.h"
#include "Samurai.h"

int main() {
    srand(time(nullptr)); // seed randomness once, per the earlier note

    auto playerChar = std::make_unique<Samurai>("Aranya");
    Gauntlet run(std::move(playerChar));

    std::cout << "Run started. Fight #" << run.getCurrentFightNumber() << "\n";
    std::cout << "Enemy: " << run.getCurrentEnemy()->getName()
              << " | HP: " << run.getCurrentEnemy()->getHp()
              << " | Atk: " << run.getCurrentEnemy()->getAttackPower()
              << " | Def: " << run.getCurrentEnemy()->getDefense() << "\n\n";

    // Simulate winning every fight straight through, to check growth + progression
    while (!run.isRunComplete()) {
        int fightNum = run.getCurrentFightNumber();
        Character* enemy = run.getCurrentEnemy();

        std::cout << "-- Fight " << fightNum << " vs " << enemy->getName()
                  << " (Lv." << enemy->getLevel() << ") --\n";
        std::cout << "   Enemy stats -> HP:" << enemy->getMaxHp()
                  << " Atk:" << enemy->getAttackPower()
                  << " Def:" << enemy->getDefense() << "\n";

        run.onFightWon(); // simulate a win every time

        std::cout << "   WIN. Skill points now: " << run.getSkillPointsAvailable() << "\n\n";
    }

    std::cout << "Run complete! isRunComplete() = " << run.isRunComplete() << "\n";
    std::cout << "Final fight counter: " << run.getCurrentFightNumber() << "\n";

    return 0;
}
