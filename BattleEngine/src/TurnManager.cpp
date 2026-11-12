#include "TurnManager.h"
#include "Character.h"
#include <algorithm>

void TurnManager::heapifyUp(int index) {
    while (index > 0) {
        int parentIndex = (index - 1) / 2;

        if (combatants[index]->getSpeed() > combatants[parentIndex]->getSpeed()) {
            std::swap(combatants[index], combatants[parentIndex]);
            index = parentIndex;
        } else {
            break;
        }
    }
}

void TurnManager::heapifyDown(int index) {
    int size = combatants.size();

    while (true) {
        int leftChild = 2 * index + 1;
        int rightChild = 2 * index + 2;
        int fastest = index;

        if (leftChild < size && combatants[leftChild]->getSpeed() > combatants[fastest]->getSpeed()) {
            fastest = leftChild;
        }

        if (rightChild < size && combatants[rightChild]->getSpeed() > combatants[fastest]->getSpeed()) {
            fastest = rightChild;
        }

        if (fastest == index) {
            break;
        }

        std::swap(combatants[index], combatants[fastest]);
        index = fastest;
    }
}

void TurnManager::addCombatant(Character* c) {
    combatants.push_back(c);
    heapifyUp(combatants.size() - 1);
}

Character* TurnManager::getNextTurn() {
    if (combatants.empty()) {
        return nullptr;
    }

    Character* fastest = combatants[0];

    combatants[0] = combatants.back();
    combatants.pop_back();

    if (!combatants.empty()) {
        heapifyDown(0);
    }

    return fastest;
}

void TurnManager::reinsert(Character* c) {
    combatants.push_back(c);
    heapifyUp(combatants.size() - 1);
}

bool TurnManager::isEmpty() const {
    return combatants.empty();
}

void TurnManager::clear() {
    combatants.clear();
}
