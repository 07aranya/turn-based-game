#ifndef SAMURAI_H
#define SAMURAI_H

#include "Character.h"

// Samurai: tanky, high HP/defense, physical skill tree
// Skill tree: Power Strike (root) -> Iron Will / Berserk -> Execute (capstone)
class Samurai : public Character {
private:
    bool berserkActive;
    int berserkTurnsLeft;
    int berserkAttackBonus;
    bool ironWillActive;

public:
    Samurai(std::string name, int level = 1);
    void resetForNewBattle() override;

    void useSkill(int skillId, Character& target) override;

    // Individual skills - called internally by useSkill() based on skillId
    void powerStrike(Character& target);
    void ironWill();          // passive-style: reduces damage taken for rest of fight
    void berserk();           // self-buff: +attack for a few turns, costs HP
    void execute(Character& target); // capstone - bonus dmg if target HP < 25%

    void tickStatusEffects(); // overridden to also count down berserk duration
};

#endif // SAMURAI_H
