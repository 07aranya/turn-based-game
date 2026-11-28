#include "EnemyAI.h"
#include "Character.h"
#include "BossFSM.h"
#include "KMP.h"

int EnemyAI::chooseSkill(const Character& enemy, const Character& player) {
    // If the enemy is a Mini-Boss or Final Boss, use the hierarchical Finite State Machine (FSM).
    // KMP pattern matching verifies whether "BOSS" appears in the combatant's title.
    if (KMP::contains(enemy.getName(), "BOSS")) {
        static BossFSM bossFsm;
        bossFsm.updateState(enemy, player);
        int bossChoice = bossFsm.decideAction(enemy, player);
        if (bossChoice >= 0) return bossChoice;
    }

    const int mana = enemy.getMana();
    const int missingHp = enemy.getMaxHp() - enemy.getHp();
    const bool playerBelowQuarter = player.getHp() < player.getMaxHp() / 4;

    switch (enemy.getClassType()) {
    case ClassType::SAMURAI:
        if (playerBelowQuarter && mana >= 15) return 3; // Execute
        if (mana >= 8) return 0;                        // Power Strike
        return -1;

    case ClassType::PYSCHIC:
        if (mana >= 25) return 3; // Psychic Storm
        if (player.isStunned() && mana >= 14) return 1; // Mind Shatter
        if (mana >= 10) return 0; // Psychic Bolt
        return 2;                 // Mana Surge (no mana cost)

    case ClassType::ARCHER:
        if (playerBelowQuarter && mana >= 18) return 3; // Death Mark
        if (mana >= 8) return 0;                        // Piercing Shot
        return -1;

    case ClassType::HEALER:
        if (missingHp >= 50 && mana >= 30) return 3; // Full Restore
        if (missingHp >= 25 && mana >= 10) return 0; // Heal
        if (mana >= 6) return 1;                     // Smite
        return -1;
    }

    return -1;
}
