#include "Samurai.h"

// Base stats per game design doc: HP 120, Mana 30, Attack 18, Defense 12, Speed 8
Samurai::Samurai(std::string name, int level)
    : Character(std::move(name), ClassType::SAMURAI, level,
                120, 30, 18, 12, 8),
      berserkActive(false), berserkTurnsLeft(0), berserkAttackBonus(0),
      ironWillActive(false) {
    skillTree.addNode(0, "Power Strike", 0);
    skillTree.addNode(1, "Iron Will", 1, {0});
    skillTree.addNode(2, "Berserk", 1, {0});
    skillTree.addNode(3, "Execute", 2, {1, 2});
    int starterPoints = 0;
    skillTree.unlock(0, starterPoints);
}

void Samurai::resetForNewBattle() {
    Character::resetForNewBattle();
    berserkActive = false;
    berserkTurnsLeft = 0;
    berserkAttackBonus = 0;
    ironWillActive = false;
}

void Samurai::useSkill(int skillId, Character& target) {
    switch (skillId) {
        case 0: powerStrike(target); break;
        case 1: ironWill(); break;
        case 2: berserk(); break;
        case 3: execute(target); break;
        default: break; // invalid skillId - caller should validate against unlocked skills first
    }
}

void Samurai::powerStrike(Character& target) {
    const int manaCost = 8;
    if (mana < manaCost) return; // not enough mana - caller (Battle) should check before allowing
    mana -= manaCost;

    int damage = (getAttackPower() * 3 / 2) - target.getDefense(); // 1.5x attack, bonus damage skill
    if (damage < 1) damage = 1;
    target.takeDamage(damage);
}

void Samurai::ironWill() {
    // Temporary defense boost lasts until resetForNewBattle().
    if (ironWillActive) return;
    addTemporaryDefenseBonus(getDefense() * 15 / 100);
    ironWillActive = true;
}

void Samurai::berserk() {
    if (berserkActive) return;
    const int hpCost = maxHp / 10; // costs 10% of max HP to activate
    if (hp <= hpCost) return; // can't activate if it would be lethal

    hp -= hpCost;
    berserkAttackBonus = getAttackPower() * 30 / 100;
    addTemporaryAttackBonus(berserkAttackBonus); // +30% attack
    berserkActive = true;
    berserkTurnsLeft = 3;
}

void Samurai::execute(Character& target) {
    const int manaCost = 15;
    if (mana < manaCost) return;
    mana -= manaCost;

    int damage = getAttackPower() * 2 - target.getDefense();
    if (damage < 1) damage = 1;

    // Bonus damage if target HP is below 25%
    if (target.getHp() < target.getMaxHp() / 4) {
        damage *= 2;
    }
    target.takeDamage(damage);
}

void Samurai::tickStatusEffects() {
    Character::tickStatusEffects(); // base class handles Poison/Stun etc.

    if (berserkActive) {
        berserkTurnsLeft--;
        if (berserkTurnsLeft <= 0) {
            addTemporaryAttackBonus(-berserkAttackBonus);
            berserkAttackBonus = 0;
            berserkActive = false;
        }
    }
}
