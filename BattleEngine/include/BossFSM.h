#ifndef BOSS_FSM_H
#define BOSS_FSM_H

#include <string>

class Character;

enum class BossPhase {
    TACTICAL,    // Phase 1: Balanced skills, probing player defenses (HP > 65%)
    ENRAGED,     // Phase 2: High offensive aggression, attack buffs (35% < HP <= 65%)
    DEFENSIVE,   // Reactive Phase: Player preparing lethal attacks / boss low HP + regen
    DESPERATION  // Final Phase: Lethal capstone attacks, all-or-nothing (HP <= 35%)
};

// Finite State Machine (FSM) for Boss AI
// Replaces static if-else blocks with structured State Pattern transitions.
// Evaluates environmental state (Boss HP %, Player stance, Mana pool)
// to transition phases and choose contextual skills.
class BossFSM {
private:
    BossPhase currentPhase = BossPhase::TACTICAL;
    int turnsInCurrentPhase = 0;

public:
    BossFSM() = default;

    BossPhase getPhase() const { return currentPhase; }
    std::string getPhaseName() const;

    // Evaluates health thresholds and battle context to update phase
    void updateState(const Character& boss, const Character& player);

    // Determines optimal skill based on current FSM phase
    int decideAction(const Character& boss, const Character& player);

    void reset();
};

#endif // BOSS_FSM_H
