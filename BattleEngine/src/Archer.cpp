#include "Archer.h"

// Base stats per game design doc: HP 95, Mana 40, Attack 16, Defense 8, Speed 14
Archer::Archer(std::string name, int level)
    : Character(std::move(name), ClassType::ARCHER, level,
                95, 40, 16, 8, 14) {
    skillTree.addNode(0, "Piercing Shot", 0);
    skillTree.addNode(1, "Multi-Shot", 1, {0});
    skillTree.addNode(2, "Eagle Eye", 1, {0});
    skillTree.addNode(3, "Death Mark", 2, {1, 2});
    int starterPoints = 0;
    skillTree.unlock(0, starterPoints);
}

void Archer::useSkill(int skillId, Character& target) {
    switch (skillId) {
        case 0: piercingShot(target); break;
        case 1: multiShot(target); break;
        case 2: eagleEye(); break;
        case 3: deathMark(target); break;
        default: break; // invalid skillId - caller should validate against unlocked skills first
    }
}

void Archer::piercingShot(Character& target) {
    const int manaCost = 8;
    if (mana < manaCost) return;
    mana -= manaCost;

    // Ignores half of target's defense
    int damage = getAttackPower() - (target.getDefense() / 2);
    if (damage < 1) damage = 1;
    target.takeDamage(damage);
}

void Archer::multiShot(Character& target) {
    const int manaCost = 12;
    if (mana < manaCost) return;
    mana -= manaCost;

    // Multi-Shot fires two rapid arrows.
    // Defense is split across the volley so rapid shots remain competitive against armor.
    int perHitDamage = (getAttackPower() * 75 / 100) - (target.getDefense() / 2);
    if (perHitDamage < 1) perHitDamage = 1;
    target.takeDamage(perHitDamage);
    target.takeDamage(perHitDamage);
}

void Archer::eagleEye() {
    // Utility branch: deterministic permanent attack boost (no crit-chance RNG per design).
    attackPower += attackPower * 10 / 100;
}

void Archer::deathMark(Character& target) {
    const int manaCost = 18;
    if (mana < manaCost) return;
    mana -= manaCost;

    int damage = (getAttackPower() * 2) - target.getDefense();
    if (damage < 1) damage = 1;

    // Bonus damage if target HP is below 25%
    if (target.getHp() < target.getMaxHp() / 4) {
        damage *= 2;
    }
    target.takeDamage(damage);
}
