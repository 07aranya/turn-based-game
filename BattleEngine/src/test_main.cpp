#include <iostream>
#include "Samurai.h"
#include "Psychic.h"
#include "Archer.h"
#include "Healer.h"

// Temporary manual test - NOT the real game loop, just verifying each class's
// Character-derived logic works in isolation before Battle/Gauntlet wire them together.
int main() {
    std::cout << "===== Samurai =====\n";
    {
        Samurai hero("Aranya's Samurai");
        Samurai dummy("Training Dummy");

        std::cout << dummy.getName() << " HP before: " << dummy.getHp() << "\n";
        hero.basicAttack(dummy);
        std::cout << dummy.getName() << " HP after basic attack: " << dummy.getHp() << "\n";

        hero.useSkill(0, dummy); // Power Strike
        std::cout << dummy.getName() << " HP after Power Strike: " << dummy.getHp()
                  << " | Hero mana left: " << hero.getMana() << "\n\n";
    }

    std::cout << "===== Psychic =====\n";
    {
        Psychic hero("Aranya's Psychic");
        Psychic dummy("Training Dummy");

        std::cout << dummy.getName() << " HP before: " << dummy.getHp() << "\n";
        hero.useSkill(0, dummy); // Psychic Bolt
        std::cout << dummy.getName() << " HP after Psychic Bolt: " << dummy.getHp()
                  << " | Hero mana left: " << hero.getMana() << "\n";

        hero.useSkill(2, dummy); // Mana Surge (self, target ignored)
        std::cout << "Hero mana after Mana Surge: " << hero.getMana() << "\n\n";
    }

    std::cout << "===== Archer =====\n";
    {
        Archer hero("Aranya's Archer");
        Archer dummy("Training Dummy");

        std::cout << dummy.getName() << " HP before: " << dummy.getHp() << "\n";
        hero.useSkill(0, dummy); // Piercing Shot
        std::cout << dummy.getName() << " HP after Piercing Shot: " << dummy.getHp() << "\n";

        hero.useSkill(1, dummy); // Multi-Shot
        std::cout << dummy.getName() << " HP after Multi-Shot: " << dummy.getHp()
                  << " | Hero mana left: " << hero.getMana() << "\n\n";
    }

    std::cout << "===== Healer =====\n";
    {
        Healer hero("Aranya's Healer");
        Healer dummy("Training Dummy");

        hero.takeDamage(40);
        std::cout << "Hero HP before Heal: " << hero.getHp() << "\n";
        hero.useSkill(0, dummy); // Heal (self)
        std::cout << "Hero HP after Heal: " << hero.getHp() << " | mana left: " << hero.getMana() << "\n";

        hero.useSkill(2, dummy); // Regen (self, applies status effect)
        hero.tickStatusEffects();
        std::cout << "Hero HP after 1 Regen tick: " << hero.getHp() << "\n\n";
    }

    std::cout << "All smoke tests ran without crashing.\n";
    return 0;
}
