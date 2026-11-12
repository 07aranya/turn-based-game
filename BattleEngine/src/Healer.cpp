#include "Healer.h"
#include "StatusEffect.h"
#include <memory>

// Base stats per game design doc: HP 100, Mana 50, Attack 10, Defense 7, Speed 9
Healer::Healer(std::string name, int level)
    : Character(std::move(name), ClassType::HEALER, level,
                100, 50, 10, 7, 9) {
    skillTree.addNode(0, "Heal", 0);
    skillTree.addNode(1, "Smite", 1, {0});
    skillTree.addNode(2, "Regen", 1, {0});
    skillTree.addNode(3, "Full Restore", 2, {1, 2});
    int starterPoints = 0;
    skillTree.unlock(0, starterPoints);
}

void Healer::useSkill(int skillId, Character& target) {
    switch (skillId) {
        case 0: heal(); break;               // self-targeted - target param unused
        case 1: smite(target); break;
        case 2: regen(); break;              // self-targeted - target param unused
        case 3: fullRestore(); break;        // self-targeted - target param unused
        default: break; // invalid skillId - caller should validate against unlocked skills first
    }
}

void Healer::heal() {
    const int manaCost = 10;
    if (mana < manaCost) return;
    mana -= manaCost;

    Character::heal(25); // restore own HP directly
}

void Healer::smite(Character& target) {
    const int manaCost = 6;
    if (mana < manaCost) return;
    mana -= manaCost;

    // Modest attack - Healer's damage output is intentionally weak
    int damage = (getAttackPower() + 5) - target.getDefense();
    if (damage < 1) damage = 1;
    target.takeDamage(damage);
}

void Healer::regen() {
    const int manaCost = 15;
    if (mana < manaCost) return;
    mana -= manaCost;

    // Applies a heal-over-time effect to self (3 turns, +10 HP per turn)
    applyStatusEffect(std::make_unique<Regen>(10, 3));
}

void Healer::fullRestore() {
    const int manaCost = 30;
    if (mana < manaCost) return;
    mana -= manaCost;

    Character::heal(50);
    clearStatusEffects(); // cleanses negative effects (also clears own Regen, if active - see note in Character.cpp)
}
