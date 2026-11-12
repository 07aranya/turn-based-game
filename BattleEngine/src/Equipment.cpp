#include "Equipment.h"

Sword::Sword(int bonus) : Equipment("Sword"), attackBonus(bonus) {}

int Sword::modifyAttack(int base) const {
    return base + attackBonus;
}

Shield::Shield(int bonus) : Equipment("Shield"), defenseBonus(bonus) {}

int Shield::modifyDefense(int base) const {
    return base + defenseBonus;
}

Gear::Gear(std::string name, int atk, int def)
    : Equipment(std::move(name)), attackBonus(atk), defenseBonus(def) {}

int Gear::modifyAttack(int base) const { return base + attackBonus; }
int Gear::modifyDefense(int base) const { return base + defenseBonus; }
