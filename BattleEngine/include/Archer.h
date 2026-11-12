#ifndef ARCHER_H
#define ARCHER_H

#include "Character.h"

// Archer: fast, balanced, ranged skill tree
// Skill tree: Piercing Shot (root) -> Multi-Shot / Eagle Eye -> Death Mark (capstone)
// Note: damage is fully deterministic per game design (no RNG/crit chance) -
// "Eagle Eye" is implemented as a flat permanent attack boost, not a crit chance roll.
class Archer : public Character {
public:
    Archer(std::string name, int level = 1);

    void useSkill(int skillId, Character& target) override;

    // Individual skills - called internally by useSkill() based on skillId
    void piercingShot(Character& target); // root - ignores half of target's defense
    void multiShot(Character& target);    // offensive branch - two smaller hits
    void eagleEye();                      // utility branch - passive: permanent +attack
    void deathMark(Character& target);    // capstone - bonus dmg if target HP < 25%
};

#endif // ARCHER_H
