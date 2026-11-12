#ifndef TURN_MANAGER_H
#define TURN_MANAGER_H

#include <vector>

class Character;

// custom max-heap that returns combatants in descending speed order.
class TurnManager {
private:
    std::vector<Character*> combatants; // heap-ordered by speed (descending)

    void heapifyUp(int index);
    void heapifyDown(int index);

public:
    void addCombatant(Character* c);
    Character* getNextTurn();      // extract-max (highest speed)
    void reinsert(Character* c);   // re-add for next round (speed may have changed due to buffs)
    bool isEmpty() const;
    void clear();
};

#endif // TURN_MANAGER_H
