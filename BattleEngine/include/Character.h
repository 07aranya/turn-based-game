#ifndef CHARACTER_H
#define CHARACTER_H

#include <string>
#include <vector>
#include <memory>
#include "SkillTree.h"

class StatusEffect;
class Equipment;

enum class ClassType {
    SAMURAI,
    PYSCHIC,
    ARCHER,
    HEALER
};

// Abstract base class for all playable/enemy characters.
// Samurai, Psychic, Archer, Healer all derive from this.
class Character {
protected:
    std::string name;
    ClassType classType;
    int level;

    int maxHp, hp;
    int maxMana, mana;
    int attackPower;
    int defense;
    int temporaryAttackBonus;
    int temporaryDefenseBonus;
    int speed;

    bool isDefending;   // true for one turn after using Defend

    std::vector<std::unique_ptr<StatusEffect>> activeEffects;
    std::vector<std::unique_ptr<Equipment>> equippedItems;
    SkillTree skillTree;

    void addTemporaryAttackBonus(int amount) { temporaryAttackBonus += amount; }
    void addTemporaryDefenseBonus(int amount) { temporaryDefenseBonus += amount; }

public:
    Character(std::string name, ClassType type, int level,
               int hp, int mana, int attack, int defense, int speed);
    virtual ~Character(); // defined in .cpp - unique_ptr members need complete types there

    // Core actions - overridden per class for unique behavior/flavor
    virtual void basicAttack(Character& target);
    virtual void useSkill(int skillId, Character& target) = 0; 
    virtual void defend();
    void clearDefending(); // resets the one-turn Defend flag - called at end of turn

    // Combat resolution
    virtual void takeDamage(int amount);
    virtual void heal(int amount);
    virtual void regenMana(int amount);

    // Status effect management
    void applyStatusEffect(std::unique_ptr<StatusEffect> effect);
    void tickStatusEffects();   // called at start/end of turn - applies + removes expired
    bool isStunned() const;
    void consumeStunTurn();     // consumes one stun duration when this character's turn is skipped
    void clearStatusEffects();  // removes all active effects - used by Healer's Full Restore

    // Equipment management (bonuses are additive, so removing them is exact)
    void equipItem(std::unique_ptr<Equipment> item);
    void clearEquipment();

    // State checks
    bool isAlive() const;
    virtual void resetForNewBattle(); // full HP/mana reset between gauntlet fights

    // Skill unlocking is a progression action, while Battle validates skills
    // through this tree before allowing them to be used.
    bool unlockSkill(int skillId, int& availablePoints) {
        return skillTree.unlock(skillId, availablePoints);
    }
    bool isSkillUnlocked(int skillId) const { return skillTree.isUnlocked(skillId); }
    SkillTree& getSkillTree() { return skillTree; }
    const SkillTree& getSkillTree() const { return skillTree; }

    // Getters (needed by TurnManager, BattleRenderer, etc.)
    const std::string& getName() const { return name; }
    ClassType getClassType() const { return classType; }
    int getLevel() const { return level; }
    int getHp() const { return hp; }
    int getMaxHp() const { return maxHp; }
    int getMana() const { return mana; }
    int getMaxMana() const { return maxMana; }
    int getSpeed() const { return speed; }
    int getAttackPower() const { return attackPower + temporaryAttackBonus; }
    int getDefense() const { return defense + temporaryDefenseBonus; }
    bool getIsDefending() const { return isDefending; }
    const std::vector<std::unique_ptr<StatusEffect>>& getActiveEffects() const { return activeEffects; }

    // Setters used mainly by enemy scaling system
    void setLevel(int lvl) { level = lvl; }
    void setHp(int newHp) { hp = (newHp < 0) ? 0 : (newHp > maxHp ? maxHp : newHp); }
    void scaleStats(int newMaxHp, int newAttack, int newDefense);

    // Player-only: incremental growth applied automatically on each gauntlet win
    void applyWinGrowth(int attackGain, int defenseGain, int hpGain);
};

#endif // CHARACTER_H
