#ifndef PSYCHIC_H
#define PSYCHIC_H

#include "Character.h"

// Psychic: glass cannon, low HP/defense, high attack/mana, magic-flavored skill tree
// Skill tree: Psychic Bolt (root) -> Mind Shatter / Mana Surge -> Psychic Storm (capstone)
class Psychic : public Character {
public:
    Psychic(std::string name, int level = 1);

    void useSkill(int skillId, Character& target) override;

    // Individual skills - called internally by useSkill() based on skillId
    void psychicBolt(Character& target);   // root - basic magic damage
    void mindShatter(Character& target);   // offensive branch - bonus dmg if target is stunned
    void manaSurge();                      // utility branch - restores own mana
    void psychicStorm(Character& target);  // capstone - big burst, needs both branches
};

#endif // PSYCHIC_H
