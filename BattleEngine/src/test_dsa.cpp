#include <iostream>
#include "ActionStack.h"
#include "BattleEventQueue.h"
#include "SkillTrie.h"

int main() {
    ActionStack history;

    history.push({"Player", "Attack", "Enemy"});
    history.push({"Enemy", "Attack", "Player"});
    history.push({"Player", "Potion", "Player"});

    std::cout << "Most recent action: "
              << history.top()->actor << " -> "
              << history.top()->action << "\n";

    BattleEventQueue events;
    events.enqueue({"Player attacked Enemy"});
    events.enqueue({"Enemy attacked Player"});
    events.enqueue({"Player used Potion"});

    std::cout << "Events in FIFO order:\n";
    while (!events.empty()) {
        std::cout << "- " << events.dequeue().message << "\n";
    }

    SkillTrie skillNames;
    skillNames.insert("Fireball");
    skillNames.insert("Firestorm");
    skillNames.insert("Frost Bolt");

    std::cout << "\nTrie exact search (Fireball): "
              << (skillNames.search("Fireball") ? "Found" : "Not found") << "\n";

    std::cout << "Trie autocomplete for 'Fire':\n";
    for (const auto& skill : skillNames.autocomplete("Fire")) {
        std::cout << "- " << skill << "\n";
    }

    return 0;
}
