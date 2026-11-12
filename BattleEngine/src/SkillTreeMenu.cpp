#include "SkillTreeMenu.h"
#include "Gauntlet.h"
#include "SkillTree.h"

#include <iostream>
#include <stdexcept>
#include <string>

void SkillTreeMenu::run(Gauntlet& gauntlet, std::istream& input, std::ostream& output) {
    std::string choice;

    while (true) {
        const SkillTree& tree = gauntlet.getPlayerSkillTree();
        const int points = gauntlet.getSkillPointsAvailable();

        output << "\n=== Skill Tree (" << points << " point(s) available) ===\n";
        for (const SkillNode* node : tree.getAllNodes()) {
            output << "[" << node->skillId << "] " << node->skillName
                   << " (cost " << node->pointCost << ") - ";

            if (tree.isUnlocked(node->skillId)) {
                output << "UNLOCKED";
            } else if (!tree.canUnlock(node->skillId)) {
                output << "LOCKED; prerequisites: ";
                for (std::size_t i = 0; i < node->prerequisiteIds.size(); ++i) {
                    if (i != 0) output << ", ";
                    output << node->prerequisiteIds[i];
                }
            } else if (points < node->pointCost) {
                output << "AVAILABLE, need " << node->pointCost - points << " more point(s)";
            } else {
                output << "AVAILABLE";
            }
            output << '\n';
        }

        output << "Enter a skill ID to unlock, or q to leave: ";
        if (!std::getline(input, choice)) return;
        if (choice == "q" || choice == "Q") return;

        try {
            std::size_t parsedLength = 0;
            const int skillId = std::stoi(choice, &parsedLength);
            if (parsedLength != choice.size()) throw std::invalid_argument("trailing input");

            if (gauntlet.unlockPlayerSkill(skillId)) {
                output << "Unlocked skill " << skillId << ".\n";
            } else {
                output << "Could not unlock that skill. Check its prerequisites, point cost, and current status.\n";
            }
        } catch (const std::exception&) {
            output << "Enter a numeric skill ID or q.\n";
        }
    }
}
