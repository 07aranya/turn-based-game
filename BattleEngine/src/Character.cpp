#include "Character.h"
#include "StatusEffect.h"
#include "Equipment.h"
#include <algorithm>

Character::Character(std::string name, ClassType type, int level,
                     int hp, int mana, int attack, int defense, int speed)
    : name(std::move(name)), classType(type), level(level),
      maxHp(hp), hp(hp), maxMana(mana), mana(mana),
      attackPower(attack), defense(defense),
      temporaryAttackBonus(0), temporaryDefenseBonus(0), speed(speed),
      isDefending(false) {}

Character::~Character() = default;

void Character::basicAttack(Character &target)
{
    int damage = getAttackPower() - target.getDefense();
    if (damage < 1)
        damage = 1; // always deal at least 1 damage
    target.takeDamage(damage);
}

void Character::defend()
{
    isDefending = true;
}

void Character::clearDefending()
{
    isDefending = false;
}

void Character::takeDamage(int amount)
{
    if (isDefending)
    {
        amount = amount / 2; // -50% incoming damage
    }
    hp -= amount;
    if (hp < 0)
        hp = 0;
}

void Character::heal(int amount)
{
    hp += amount;
    if (hp > maxHp)
        hp = maxHp;
}

void Character::regenMana(int amount)
{
    mana += amount;
    if (mana > maxMana)
        mana = maxMana;
}

void Character::applyStatusEffect(std::unique_ptr<StatusEffect> effect)
{
    activeEffects.push_back(std::move(effect));
}

void Character::tickStatusEffects()
{
    for (auto &effect : activeEffects)
    {
        // Stun duration is consumed only when the affected character loses a turn.
        if (effect->getName() == "Stun")
            continue;
        effect->applyEffect(*this);
        effect->tickDuration();
    }
    // remove expired effects
    activeEffects.erase(
        std::remove_if(activeEffects.begin(), activeEffects.end(),
                       [](const std::unique_ptr<StatusEffect> &e)
                       { return e->isExpired(); }),
        activeEffects.end());
}

bool Character::isStunned() const
{
    for (const auto &effect : activeEffects)
    {
        if (effect->getName() == "Stun" && !effect->isExpired())
            return true;
    }
    return false;
}

void Character::consumeStunTurn()
{
    for (auto &effect : activeEffects)
    {
        if (effect->getName() == "Stun" && !effect->isExpired())
        {
            effect->tickDuration();
            break;
        }
    }
    activeEffects.erase(
        std::remove_if(activeEffects.begin(), activeEffects.end(),
                       [](const std::unique_ptr<StatusEffect> &effect)
                       { return effect->isExpired(); }),
        activeEffects.end());
}

void Character::clearStatusEffects()
{
    activeEffects.clear();
}

bool Character::isAlive() const
{
    return hp > 0;
}

void Character::resetForNewBattle()
{
    hp = maxHp;
    mana = maxMana;
    isDefending = false;
    temporaryAttackBonus = 0;
    temporaryDefenseBonus = 0;
    activeEffects.clear();
}

void Character::scaleStats(int newMaxHp, int newAttack, int newDefense)
{
    maxHp = newMaxHp;
    hp = newMaxHp;
    attackPower = newAttack;
    defense = newDefense;
}

void Character::applyWinGrowth(int attackGain, int defenseGain, int hpGain)
{
    attackPower += attackGain;
    defense += defenseGain;
    maxHp += hpGain;
    hp += hpGain;
}

void Character::equipItem(std::unique_ptr<Equipment> item)
{
    attackPower = item->modifyAttack(attackPower);
    defense = item->modifyDefense(defense);
    equippedItems.push_back(std::move(item));
}

void Character::clearEquipment()
{
    for (auto &item : equippedItems)
    {
        attackPower -= item->modifyAttack(0); // bonus = modify(0)
        defense -= item->modifyDefense(0);
    }
    equippedItems.clear();
}
