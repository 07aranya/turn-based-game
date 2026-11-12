#ifndef SKILL_TREE_H
#define SKILL_TREE_H

#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include "SkillTrie.h"

// A single unlockable skill node. Supports multiple prerequisites (DAG, not pure tree) -
// e.g. a capstone node requiring two prior nodes both unlocked.
class SkillNode {
public:
    int skillId;
    std::string skillName;
    int pointCost;
    bool unlocked;
    std::vector<int> prerequisiteIds; // must ALL be unlocked before this node can be unlocked

    SkillNode(int id, std::string name, int cost, std::vector<int> prereqs = {});
};

// Per-class skill tree/DAG. Handles unlock validation (prerequisites + point cost).
class SkillTree {
private:
    std::vector<std::unique_ptr<SkillNode>> nodes;

    // Hash table: skill ID -> skill node for O(1) average lookup.
    std::unordered_map<int, SkillNode*> skillLookup;

    // Adjacency-list representation of the skill dependency DAG.
    // prerequisite -> skills that depend on it.
    std::unordered_map<int, std::vector<int>> adjacencyList;

    // Trie: skill-name index used for fast exact search and prefix autocomplete.
    SkillTrie skillNameTrie;

public:
    void addNode(int id, const std::string& name, int cost, std::vector<int> prereqs = {});

    bool canUnlock(int skillId) const;      // checks prereqs are met + node not already unlocked
    bool unlock(int skillId, int& availablePoints); // deducts points if successful
    bool isUnlocked(int skillId) const;

    std::vector<SkillNode*> getUnlockableNodes() const; // for UI - what CAN be unlocked right now
    std::vector<SkillNode*> getAllNodes() const;

    bool skillNameExists(const std::string& name) const;
    std::vector<std::string> autocompleteSkills(const std::string& prefix) const;
    std::vector<std::string> getDependentSkillNames(int skillId) const;
};

#endif // SKILL_TREE_H
