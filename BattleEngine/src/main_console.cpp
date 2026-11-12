#include "Archer.h"
#include "GameController.h"
#include "Healer.h"
#include "Psychic.h"
#include "Samurai.h"
#include "SkillTreeMenu.h"

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace {
void printMessages(GameController& game) {
    for (const std::string& message : game.takeMessages()) {
        std::cout << "  " << message << '\n';
    }
}

std::unique_ptr<Character> chooseCharacter() {
    std::cout << "Choose your class:\n"
              << "  1. Samurai\n"
              << "  2. Psychic\n"
              << "  3. Archer\n"
              << "  4. Healer\n"
              << "> ";

    std::string choice;
    while (std::getline(std::cin, choice)) {
        std::string name;
        std::cout << "Character name (leave blank for the default): ";
        std::getline(std::cin, name);

        if (choice == "1") return std::make_unique<Samurai>(name.empty() ? "Samurai" : name);
        if (choice == "2") return std::make_unique<Psychic>(name.empty() ? "Psychic" : name);
        if (choice == "3") return std::make_unique<Archer>(name.empty() ? "Archer" : name);
        if (choice == "4") return std::make_unique<Healer>(name.empty() ? "Healer" : name);

        std::cout << "Choose 1, 2, 3, or 4: ";
    }
    return nullptr;
}

void printFightWin(const Gauntlet& gauntlet, int fightNumber) {
    std::cout << "\n=== Fight " << fightNumber << " won ===\n";
    std::cout << "Skill points available: " << gauntlet.getSkillPointsAvailable() << '\n';
    const auto& drops = gauntlet.getLastDrops();
    if (drops.empty()) {
        std::cout << "No new loot dropped.\n";
    } else {
        std::cout << "Loot found:";
        for (const LootItem& item : drops) std::cout << " " << item.name << ";";
        std::cout << '\n';
    }
}

void printBattleStatus(const Gauntlet& gauntlet) {
    const Battle* battle = gauntlet.getCurrentBattle();
    if (!battle) return;

    const Character* player = battle->getPlayer();
    const Character* enemy = battle->getEnemy();
    std::cout << "\n=== Fight " << gauntlet.getCurrentFightNumber() << " of 8 ===\n"
              << player->getName() << "  HP " << player->getHp() << '/' << player->getMaxHp()
              << "  MP " << player->getMana() << '/' << player->getMaxMana() << '\n'
              << enemy->getName() << "  HP " << enemy->getHp() << '/' << enemy->getMaxHp()
              << "  MP " << enemy->getMana() << '/' << enemy->getMaxMana() << '\n';
}

void printUnlockedSkills(const Character& player) {
    std::cout << "Usable skills:\n";
    for (const SkillNode* node : player.getSkillTree().getAllNodes()) {
        if (node->unlocked) {
            std::cout << "  [" << node->skillId << "] " << node->skillName << '\n';
        }
    }
}
}

int main() {
    std::unique_ptr<Character> player = chooseCharacter();
    if (!player) return 0;

    GameController game(std::move(player));
    GameProgress progress = game.advance();

    while (true) {
        printMessages(game);

        if (progress == GameProgress::RUN_COMPLETE) {
            const Gauntlet& gauntlet = game.getGauntlet();
            printFightWin(gauntlet, gauntlet.getCurrentFightNumber() - 1);
            std::cout << "\nYou cleared all eight fights! Run complete.\n";
            break;
        }

        if (progress == GameProgress::FIGHT_WON) {
            Gauntlet& gauntlet = game.getGauntlet();
            printFightWin(gauntlet, gauntlet.getCurrentFightNumber() - 1);
            SkillTreeMenu::run(gauntlet, std::cin, std::cout);
            progress = game.advance();
            continue;
        }

        if (progress == GameProgress::FIGHT_RESTARTED) {
            std::cout << "\nYou were defeated. The same fight is restarting.\n";
            progress = game.advance();
            continue;
        }

        printBattleStatus(game.getGauntlet());
        std::cout << "\n1 Attack  2 Skill  3 Potion  4 Defend  q Quit\n> ";
        std::string choice;
        if (!std::getline(std::cin, choice) || choice == "q" || choice == "Q") break;

        if (choice == "1") {
            progress = game.submitPlayerAction(PlayerAction::ATTACK);
        } else if (choice == "2") {
            printUnlockedSkills(*game.getGauntlet().getPlayer());
            std::cout << "Skill ID (or q to cancel): ";
            std::string skillChoice;
            if (!std::getline(std::cin, skillChoice) || skillChoice == "q" || skillChoice == "Q") continue;
            try {
                std::size_t parsedLength = 0;
                const int skillId = std::stoi(skillChoice, &parsedLength);
                if (parsedLength != skillChoice.size()) throw std::invalid_argument("trailing input");
                progress = game.submitPlayerAction(PlayerAction::SKILL, skillId);
            } catch (const std::exception&) {
                std::cout << "Enter a numeric skill ID.\n";
            }
        } else if (choice == "3") {
            progress = game.submitPlayerAction(PlayerAction::ITEM);
        } else if (choice == "4") {
            progress = game.submitPlayerAction(PlayerAction::DEFEND);
        } else {
            std::cout << "Choose 1, 2, 3, 4, or q.\n";
        }
    }

    std::cout << "Game ended.\n";
    return 0;
}
