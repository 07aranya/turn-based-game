#ifndef EQUIPMENT_H
#define EQUIPMENT_H

#include <string>

// Decorator-pattern base: equipment modifies a Character's effective stats
// without changing the Character class itself.
class Equipment {
protected:
    std::string itemName;

public:
    Equipment(std::string name) : itemName(name) {}
    virtual ~Equipment() = default;

    virtual int modifyAttack(int base) const { return base; }
    virtual int modifyDefense(int base) const { return base; }

    const std::string& getName() const { return itemName; }
};

class Sword : public Equipment {
private:
    int attackBonus;
public:
    Sword(int bonus);
    int modifyAttack(int base) const override;
};

class Shield : public Equipment {
private:
    int defenseBonus;
public:
    Shield(int bonus);
    int modifyDefense(int base) const override;
};

// Generic gear piece with both an attack and defense bonus (used by LootSystem)
class Gear : public Equipment {
private:
    int attackBonus, defenseBonus;
public:
    Gear(std::string name, int atk, int def);
    int modifyAttack(int base) const override;
    int modifyDefense(int base) const override;
};

#endif // EQUIPMENT_H
