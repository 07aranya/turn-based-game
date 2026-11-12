#ifndef STATUS_EFFECT_H
#define STATUS_EFFECT_H

#include <string>

class Character;

// Abstract base for all status effects (Poison, Stun, etc.)
// Stored as a linked list on Character (per DSA plan) - ticks each turn, removed when expired.
class StatusEffect {
protected:
    std::string effectName;
    int turnsRemaining;

public:
    StatusEffect(std::string name, int duration);
    virtual ~StatusEffect() = default;

    virtual void applyEffect(Character& target) = 0; // e.g. deal poison damage, skip turn if stunned
    virtual bool isExpired() const;
    void tickDuration(); // decrement turnsRemaining

    const std::string& getName() const { return effectName; }
};

class Poison : public StatusEffect {
private:
    int damagePerTurn;
public:
    Poison(int damage, int duration);
    void applyEffect(Character& target) override;
};

class Stun : public StatusEffect {
public:
    Stun(int duration);
    void applyEffect(Character& target) override; // sets a "skip turn" flag on target
};

class Regen : public StatusEffect {
private:
    int healPerTurn;
public:
    Regen(int heal, int duration);
    void applyEffect(Character& target) override; // heals target each turn instead of damaging
};

#endif // STATUS_EFFECT_H
