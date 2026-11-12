#ifndef ENEMY_AI_H
#define ENEMY_AI_H

class Character;

// Class-aware enemy decision policy. Returns a skill ID when the enemy should
// use a skill, or -1 when it should use a basic attack.
class EnemyAI {
public:
    static int chooseSkill(const Character& enemy, const Character& player);
};

#endif // ENEMY_AI_H
