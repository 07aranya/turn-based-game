#ifndef HEALER_H
#define HEALER_H

#include "Character.h"

// Healer: hybrid sustain class - weak attack, strong self-sustain
// Skill tree: Heal (root) -> Smite / Regen -> Full Restore (capstone)
class Healer : public Character {
public:
    Healer(std::string name, int level = 1);

    void useSkill(int skillId, Character& target) override;

    // Individual skills - called internally by useSkill() based on skillId
    void heal();                  // root - restore own HP directly
    void smite(Character& target); // offensive branch - modest bonus-damage attack
    void regen();                  // utility branch - applies heal-over-time status effect to self
    void fullRestore();            // capstone - big self heal + clears status effects, needs both branches
};

#endif // HEALER_H
