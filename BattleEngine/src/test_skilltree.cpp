#include <iostream>
#include "SkillTree.h"

void printUnlockable(const SkillTree& tree) {
    std::cout << "  Currently unlockable: ";
    for (SkillNode* n : tree.getUnlockableNodes()) {
        std::cout << n->skillName << " (id " << n->skillId << ", cost " << n->pointCost << ") | ";
    }
    std::cout << "\n";
}

int main() {
    SkillTree samuraiTree;

    // Matches the design doc: Power Strike (root) -> Iron Will / Berserk -> Execute (capstone, needs BOTH)
    samuraiTree.addNode(0, "Power Strike", 1, {});      // no prerequisites
    samuraiTree.addNode(1, "Iron Will", 1, {0});         // needs Power Strike
    samuraiTree.addNode(2, "Berserk", 1, {0});           // needs Power Strike
    samuraiTree.addNode(3, "Execute", 2, {1, 2});        // needs BOTH Iron Will and Berserk

    int points = 5;

    std::cout << "-- Initial state --\n";
    printUnlockable(samuraiTree);

    std::cout << "\nTrying to unlock Execute (id 3) before anything else - should FAIL:\n";
    bool result = samuraiTree.unlock(3, points);
    std::cout << "  unlock(3) returned: " << result << " | points left: " << points << "\n";

    std::cout << "\nUnlocking Power Strike (id 0):\n";
    result = samuraiTree.unlock(0, points);
    std::cout << "  unlock(0) returned: " << result << " | points left: " << points << "\n";
    printUnlockable(samuraiTree);

    std::cout << "\nTrying Execute again - should STILL fail (only one branch done):\n";
    result = samuraiTree.unlock(3, points);
    std::cout << "  unlock(3) returned: " << result << " | points left: " << points << "\n";

    std::cout << "\nUnlocking Iron Will (id 1):\n";
    samuraiTree.unlock(1, points);
    std::cout << "  points left: " << points << "\n";

    std::cout << "\nTrying Execute again - should STILL fail (Berserk not done yet):\n";
    result = samuraiTree.unlock(3, points);
    std::cout << "  unlock(3) returned: " << result << " | points left: " << points << "\n";

    std::cout << "\nUnlocking Berserk (id 2):\n";
    samuraiTree.unlock(2, points);
    std::cout << "  points left: " << points << "\n";

    std::cout << "\nNow trying Execute again - should SUCCEED (both branches done):\n";
    result = samuraiTree.unlock(3, points);
    std::cout << "  unlock(3) returned: " << result << " | points left: " << points << "\n";

    std::cout << "\n-- Final state --\n";
    for (SkillNode* n : samuraiTree.getAllNodes()) {
        std::cout << "  " << n->skillName << " unlocked: " << n->unlocked << "\n";
    }

    return 0;
}
