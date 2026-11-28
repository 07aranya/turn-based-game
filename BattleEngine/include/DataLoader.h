#ifndef DATA_LOADER_H
#define DATA_LOADER_H

#include <string>
#include <vector>
#include "CustomHashMap.h"

struct SkillDataRow {
    std::string className;
    int skillId = 0;
    std::string skillName;
    int pointCost = 0;
    int manaCost = 0;
    std::vector<int> prerequisites;
};

struct LootDataRow {
    int id = 0;
    std::string name;
    int weight = 0;
    int attackBonus = 0;
    int defenseBonus = 0;
    int elementSetId = 0; // 1 = Iron, 2 = Flame, 3 = Astral, 4 = Earth
};

struct EnemyDataRow {
    int fightNumber = 1;
    std::string name;
    std::string className;
    int hp = 100;
    int attack = 15;
    int defense = 10;
    int speed = 10;
};

// External Data Loader
// Demonstrates:
// - File parsing and tokenization of external config CSVs in data/
// - Separation of data configurations from compiled C++ logic
// - Storage into CustomHashMap for O(1) indexed access
class DataLoader {
public:
    static std::vector<SkillDataRow> loadSkills(const std::string& filepath = "data/skills.csv");
    static std::vector<LootDataRow> loadLootCatalog(const std::string& filepath = "data/loot.csv");
    static std::vector<EnemyDataRow> loadEnemyRoster(const std::string& filepath = "data/enemies.csv");

    // Populates a CustomHashMap of loot items by ID
    static CustomHashMap<int, LootDataRow> buildLootMap(const std::vector<LootDataRow>& items);
};

#endif // DATA_LOADER_H
