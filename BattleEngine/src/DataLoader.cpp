#include "DataLoader.h"
#include <fstream>
#include <sstream>
#include <iostream>

namespace {
std::vector<std::string> split(const std::string& s, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(s);
    while (std::getline(tokenStream, token, delimiter)) {
        tokens.push_back(token);
    }
    return tokens;
}
}

std::vector<SkillDataRow> DataLoader::loadSkills(const std::string& filepath) {
    std::vector<SkillDataRow> skills;
    std::ifstream file(filepath);
    if (!file) {
        std::cout << "[DataLoader] Warning: Could not open " << filepath << ", using default tables.\n";
        return skills;
    }

    std::string line;
    std::getline(file, line); // Skip header row
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        auto tokens = split(line, ',');
        if (tokens.size() >= 5) {
            SkillDataRow row;
            row.className = tokens[0];
            row.skillId = std::stoi(tokens[1]);
            row.skillName = tokens[2];
            row.pointCost = std::stoi(tokens[3]);
            row.manaCost = std::stoi(tokens[4]);
            if (tokens.size() >= 6 && !tokens[5].empty()) {
                auto prereqTokens = split(tokens[5], ';');
                for (const auto& p : prereqTokens) {
                    if (!p.empty()) row.prerequisites.push_back(std::stoi(p));
                }
            }
            skills.push_back(row);
        }
    }
    return skills;
}

std::vector<LootDataRow> DataLoader::loadLootCatalog(const std::string& filepath) {
    std::vector<LootDataRow> items;
    std::ifstream file(filepath);
    if (!file) {
        std::cout << "[DataLoader] Warning: Could not open " << filepath << ", using default tables.\n";
        return items;
    }

    std::string line;
    std::getline(file, line); // Skip header row
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        auto tokens = split(line, ',');
        if (tokens.size() >= 5) {
            LootDataRow row;
            row.id = std::stoi(tokens[0]);
            row.name = tokens[1];
            row.weight = std::stoi(tokens[2]);
            row.attackBonus = std::stoi(tokens[3]);
            row.defenseBonus = std::stoi(tokens[4]);
            if (tokens.size() >= 6) {
                row.elementSetId = std::stoi(tokens[5]);
            }
            items.push_back(row);
        }
    }
    return items;
}

std::vector<EnemyDataRow> DataLoader::loadEnemyRoster(const std::string& filepath) {
    std::vector<EnemyDataRow> enemies;
    std::ifstream file(filepath);
    if (!file) {
        std::cout << "[DataLoader] Warning: Could not open " << filepath << ", using default tables.\n";
        return enemies;
    }

    std::string line;
    std::getline(file, line); // Skip header
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        auto tokens = split(line, ',');
        if (tokens.size() >= 7) {
            EnemyDataRow row;
            row.fightNumber = std::stoi(tokens[0]);
            row.name = tokens[1];
            row.className = tokens[2];
            row.hp = std::stoi(tokens[3]);
            row.attack = std::stoi(tokens[4]);
            row.defense = std::stoi(tokens[5]);
            row.speed = std::stoi(tokens[6]);
            enemies.push_back(row);
        }
    }
    return enemies;
}

CustomHashMap<int, LootDataRow> DataLoader::buildLootMap(const std::vector<LootDataRow>& items) {
    CustomHashMap<int, LootDataRow> map;
    for (const auto& item : items) {
        map.insert(item.id, item);
    }
    return map;
}
