#include "BossFSM.h"
#include "Character.h"

std::string BossFSM::getPhaseName() const {
    switch (currentPhase) {
        case BossPhase::TACTICAL:    return "Tactical Phase";
        case BossPhase::ENRAGED:     return "Enraged Phase";
        case BossPhase::DEFENSIVE:   return "Defensive Phase";
        case BossPhase::DESPERATION: return "Desperation Phase";
    }
    return "Unknown";
}

void BossFSM::reset() {
    currentPhase = BossPhase::TACTICAL;
    turnsInCurrentPhase = 0;
}

void BossFSM::updateState(const Character& boss, const Character& player) {
    const float hpPercent = static_cast<float>(boss.getHp()) / static_cast<float>(boss.getMaxHp());
    BossPhase previousPhase = currentPhase;

    if (hpPercent <= 0.30f) {
        currentPhase = BossPhase::DESPERATION;
    } else if (hpPercent <= 0.60f) {
        // If player is defending or boss has low mana, might enter defensive stance
        if (player.getHp() > player.getMaxHp() / 2 && boss.getMana() < 10) {
            currentPhase = BossPhase::DEFENSIVE;
        } else {
            currentPhase = BossPhase::ENRAGED;
        }
    } else {
        currentPhase = BossPhase::TACTICAL;
    }

    if (currentPhase == previousPhase) {
        turnsInCurrentPhase++;
    } else {
        turnsInCurrentPhase = 0;
    }
}

int BossFSM::decideAction(const Character& boss, const Character& player) {
    const int mana = boss.getMana();
    const ClassType classType = boss.getClassType();

    switch (currentPhase) {
    case BossPhase::DESPERATION:
        // Try capstone skill (Slot 3) or heavy hitter
        if (classType == ClassType::SAMURAI && mana >= 15) return 3; // Execute
        if (classType == ClassType::PYSCHIC && mana >= 25) return 3; // Psychic Storm
        if (classType == ClassType::ARCHER && mana >= 18) return 3;  // Death Mark
        if (classType == ClassType::HEALER && mana >= 30) return 3;  // Full Restore
        break;

    case BossPhase::ENRAGED:
        // Prioritize damage buffs & heavy offensive skills
        if (classType == ClassType::SAMURAI) {
            if (mana >= 12 && !boss.getIsDefending()) return 2; // Berserk (+Attack)
            if (mana >= 8) return 0; // Power Strike
        }
        if (classType == ClassType::PYSCHIC) {
            if (player.isStunned() && mana >= 14) return 1; // Mind Shatter
            if (mana >= 10) return 0; // Psychic Bolt
        }
        if (classType == ClassType::ARCHER) {
            if (mana >= 12) return 1; // Multi-Shot
            if (mana >= 8) return 0;  // Piercing Shot
        }
        if (classType == ClassType::HEALER) {
            if (mana >= 6) return 1;  // Smite
        }
        break;

    case BossPhase::DEFENSIVE:
        // Prioritize shields, heals, or mana recovery
        if (classType == ClassType::SAMURAI && mana >= 10) return 1; // Iron Will (+Def)
        if (classType == ClassType::PYSCHIC) return 2;                // Mana Surge (Gain MP)
        if (classType == ClassType::HEALER) {
            if (mana >= 15) return 2;                                // Regen Aura
            if (mana >= 10) return 0;                                // Heal
        }
        break;

    case BossPhase::TACTICAL:
        // Balanced approach
        if (classType == ClassType::SAMURAI && mana >= 8) return 0;
        if (classType == ClassType::PYSCHIC) {
            if (mana < 10) return 2; // Mana surge
            return 0; // Psychic Bolt
        }
        if (classType == ClassType::ARCHER && mana >= 8) return 0;
        if (classType == ClassType::HEALER) {
            if (boss.getHp() < boss.getMaxHp() * 3 / 4 && mana >= 10) return 0; // Heal
            if (mana >= 6) return 1; // Smite
        }
        break;
    }

    return -1; // Basic attack fallback
}
