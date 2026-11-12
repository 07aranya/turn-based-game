#include "Psychic.h"

// Base stats per game design doc: HP 80, Mana 60, Attack 22, Defense 5, Speed 10
Psychic::Psychic(std::string name, int level)
    : Character(std::move(name), ClassType::PYSCHIC, level,
                80, 60, 22, 5, 10) {
    skillTree.addNode(0, "Psychic Bolt", 0);
    skillTree.addNode(1, "Mind Shatter", 1, {0});
    skillTree.addNode(2, "Mana Surge", 1, {0});
    skillTree.addNode(3, "Psychic Storm", 2, {1, 2});
    int starterPoints = 0;
    skillTree.unlock(0, starterPoints);
}

void Psychic::useSkill(int skillId, Character& target) {
    switch (skillId) {
        case 0: psychicBolt(target); break;
        case 1: mindShatter(target); break;
        case 2: manaSurge(); break;
        case 3: psychicStorm(target); break;
        default: break; // invalid skillId - caller should validate against unlocked skills first
    }
}

void Psychic::psychicBolt(Character& target) {
    const int manaCost = 10;
    if (mana < manaCost) return;
    mana -= manaCost;

    // Psychic damage partially bypasses physical defense (half defense applied)
    int damage = getAttackPower() - (target.getDefense() / 2);
    if (damage < 1) damage = 1;
    target.takeDamage(damage);
}

void Psychic::mindShatter(Character& target) {
    const int manaCost = 14;
    if (mana < manaCost) return;
    mana -= manaCost;

    int damage = getAttackPower() - (target.getDefense() / 2);
    if (damage < 1) damage = 1;

    // Bonus damage if the target is currently stunned (mind is already "cracked")
    if (target.isStunned()) {
        damage *= 2;
    }
    target.takeDamage(damage);
}

void Psychic::manaSurge() {
    // Utility branch: restore a large chunk of own mana, no target needed.
    regenMana(20);
}

void Psychic::psychicStorm(Character& target) {
    const int manaCost = 25;
    if (mana < manaCost) return;
    mana -= manaCost;

    int damage = (getAttackPower() * 2) - (target.getDefense() / 2);
    if (damage < 1) damage = 1;
    target.takeDamage(damage);
}
