#include "StatusEffect.h"
#include "Character.h"

StatusEffect::StatusEffect(std::string name, int duration)
    : effectName(std::move(name)), turnsRemaining(duration) {}

bool StatusEffect::isExpired() const {
    return turnsRemaining <= 0;
}

void StatusEffect::tickDuration() {
    turnsRemaining--;
}

Poison::Poison(int damage, int duration)
    : StatusEffect("Poison", duration), damagePerTurn(damage) {}

void Poison::applyEffect(Character& target) {
    target.takeDamage(damagePerTurn);
}

Stun::Stun(int duration)
    : StatusEffect("Stun", duration) {}

void Stun::applyEffect(Character& /*target*/) {
    // Stun is handled by Battle: it skips the target's turn and consumes one turn
    // of duration at that point, so round-end ticks cannot expire it prematurely.
}

Regen::Regen(int heal, int duration)
    : StatusEffect("Regen", duration), healPerTurn(heal) {}

void Regen::applyEffect(Character& target) {
    target.heal(healPerTurn);
}
