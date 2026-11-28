#ifndef GAUNTLET_H
#define GAUNTLET_H

#include <memory>
#include <string>
#include <vector>
#include "Battle.h"
#include "LootSystem.h"
#include "AVLTree.h"
#include "BranchingMap.h"

class Character;
class SkillTree;

// Manages the 8-fight run structure: enemy generation/scaling per fight,
// rematch-on-loss, skill point awards, boss fight on fight 8.
// Also manages:
//  - BranchingMap : DAG with BFS reachability and Dijkstra safest pathing
//  - AVLTree : Self-balancing binary tree storing Hall of Fame high scores
class Gauntlet {
private:
    static const int TOTAL_FIGHTS = 8;

    // Per-win automatic player growth
    static const int WIN_ATTACK_GAIN = 2;
    static const int WIN_DEFENSE_GAIN = 1;
    static const int WIN_HP_GAIN = 8;

    static const int ENEMY_ATTACK_GAIN = 3;
    static const int ENEMY_DEFENSE_GAIN = 2;
    static const int ENEMY_HP_GAIN = 10;

    std::unique_ptr<Character> player;
    std::unique_ptr<Character> currentEnemy;
    std::unique_ptr<Battle> currentBattle;
    int currentFightNumber; // 1-8
    int skillPointsAvailable;

    LootSystem loot;                    // Bloom-filtered drops + knapsack loadout + DSU synergies
    std::vector<LootItem> lastDrops;    // what the most recent win dropped (for the UI)

    BranchingMap branchingMap;          // Graph map of floors with Dijkstra/BFS
    AVLTree<int, std::string> runHistoryTree; // AVL Tree storing scores

    int getEnemyLevelForFight(int fightNumber) const;   // level scales +1 every 2 rounds
    int getSkillPointsForFight(int fightNumber) const;   // 1 early, 2 later
    std::unique_ptr<Character> generateEnemy(int fightNumber); // random class, boss on fight 8
    void createCurrentBattle();

public:
    Gauntlet(std::unique_ptr<Character> playerCharacter);

    void startNextFight();       // start (or restart) the current fight
    void onFightWon();           // award growth/points/loot and prepare the next fight
    void onFightLost();          // restart the same battle without advancing the fight number
    bool isRunComplete() const;  // true once fight 8 (boss) is won
    bool resolveCurrentBattle(); // progress/rematch based on the completed battle result

    int getCurrentFightNumber() const { return currentFightNumber; }
    int getCarryCapacity() const { return 6 + 2 * currentFightNumber; }
    int getSkillPointsAvailable() const { return skillPointsAvailable; }
    bool restoreRunState(int fightNumber, int availablePoints,
                         const std::vector<int>& unlockedSkillIds,
                         std::vector<LootItem> savedInventory);
    bool unlockPlayerSkill(int skillId);
    bool changePlayerClass(ClassType newClass);
    const SkillTree& getPlayerSkillTree() const;
    Character* getPlayer() const { return player.get(); }
    Battle* getCurrentBattle() const { return currentBattle.get(); }
    Character* getCurrentEnemy() const { return currentEnemy.get(); }
    const std::vector<LootItem>& getLastDrops() const { return lastDrops; }
    const LootSystem& getLoot() const { return loot; }

    // Branching Map (DAG / Dijkstra)
    const BranchingMap& getBranchingMap() const { return branchingMap; }
    BranchingMap& getBranchingMap() { return branchingMap; }

    // AVL Tree (Leaderboard / High Scores)
    const AVLTree<int, std::string>& getRunHistory() const { return runHistoryTree; }
    void recordRunScore(int score, const std::string& summary) {
        runHistoryTree.insert(score, summary);
    }
};

#endif // GAUNTLET_H
