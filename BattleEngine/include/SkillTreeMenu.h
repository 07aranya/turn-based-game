#ifndef SKILL_TREE_MENU_H
#define SKILL_TREE_MENU_H

#include <iosfwd>

class Gauntlet;

// Console interface for inspecting the player's skill DAG and spending points.
class SkillTreeMenu {
public:
    static void run(Gauntlet& gauntlet, std::istream& input, std::ostream& output);
};

#endif // SKILL_TREE_MENU_H
