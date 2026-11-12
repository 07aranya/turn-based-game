#include <iostream>
#include "TurnManager.h"
#include "Samurai.h"
#include "Psychic.h"
#include "Archer.h"
#include "Healer.h"

// Manual test - verifies TurnManager returns characters in strict descending
// speed order, matching the by-hand heap trace from the walkthrough.
int main() {
    TurnManager tm;

    // Speeds, matching the walkthrough numbers: Archer14, Samurai8, Psychic10, Healer9, Archer6
    Archer archer1("Archer_14");    // base speed 14
    Samurai samurai1("Samurai_8");  // base speed 8
    Psychic psychic1("Psychic_10"); // base speed 10
    Healer healer1("Healer_9");     // base speed 9
    Archer archer2("Archer_6");     // will manually lower speed for this test

    std::cout << "Base speeds -> Archer1:" << archer1.getSpeed()
              << " Samurai1:" << samurai1.getSpeed()
              << " Psychic1:" << psychic1.getSpeed()
              << " Healer1:" << healer1.getSpeed()
              << " Archer2:" << archer2.getSpeed() << "\n\n";

    tm.addCombatant(&archer1);
    tm.addCombatant(&samurai1);
    tm.addCombatant(&psychic1);
    tm.addCombatant(&healer1);
    tm.addCombatant(&archer2);

    std::cout << "Turn order (should be strictly descending by speed):\n";
    while (!tm.isEmpty()) {
        Character* next = tm.getNextTurn();
        std::cout << "  -> " << next->getName() << " (speed " << next->getSpeed() << ")\n";
    }

    std::cout << "\nisEmpty() after draining all: " << tm.isEmpty() << "\n";

    // Test clear() and reinsert()
    tm.addCombatant(&archer1);
    tm.addCombatant(&samurai1);
    std::cout << "\nAdded 2 combatants, isEmpty(): " << tm.isEmpty() << "\n";
    tm.clear();
    std::cout << "After clear(), isEmpty(): " << tm.isEmpty() << "\n";

    return 0;
}
