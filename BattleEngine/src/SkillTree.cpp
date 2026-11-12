#include "SkillTree.h"

SkillNode::SkillNode(int id, std::string name, int cost, std::vector<int> prereqs)
    : skillId(id), skillName(std::move(name)), pointCost(cost),
      unlocked(false), prerequisiteIds(std::move(prereqs)) {}

void SkillTree::addNode(int id, const std::string& name, int cost, std::vector<int> prereqs) {
    nodes.push_back(std::make_unique<SkillNode>(id, name, cost, prereqs));

    SkillNode* node = nodes.back().get();
    skillLookup[id] = node;
    skillNameTrie.insert(name);

    // Build the dependency graph.
    // Each prerequisite has an edge to this skill.
    adjacencyList[id]; // Ensure the node exists even if it has no outgoing edges.
    for (int prereqId : prereqs) {
        adjacencyList[prereqId].push_back(id);
    }
}

bool SkillTree::isUnlocked(int skillId) const {
    auto it = skillLookup.find(skillId);
    if (it == skillLookup.end()) return false;
    return it->second->unlocked;
}

bool SkillTree::canUnlock(int skillId) const {
    auto it = skillLookup.find(skillId);
    if (it == skillLookup.end()) return false;

    SkillNode* target = it->second;
    if (target->unlocked) return false;

    // Every prerequisite must already be unlocked.
    for (int prereqId : target->prerequisiteIds) {
        if (!isUnlocked(prereqId)) {
            return false;
        }
    }

    return true;
}

bool SkillTree::unlock(int skillId, int& availablePoints) {
    if (!canUnlock(skillId)) return false;

    SkillNode* node = skillLookup.at(skillId);

    if (availablePoints < node->pointCost) {
        return false;
    }

    availablePoints -= node->pointCost;
    node->unlocked = true;
    return true;
}

std::vector<SkillNode*> SkillTree::getUnlockableNodes() const {
    std::vector<SkillNode*> result;

    for (const auto& node : nodes) {
        if (canUnlock(node->skillId)) {
            result.push_back(node.get());
        }
    }

    return result;
}

std::vector<SkillNode*> SkillTree::getAllNodes() const {
    std::vector<SkillNode*> result;

    for (const auto& node : nodes) {
        result.push_back(node.get());
    }

    return result;
}


bool SkillTree::skillNameExists(const std::string& name) const {
    return skillNameTrie.search(name);
}

std::vector<std::string> SkillTree::autocompleteSkills(const std::string& prefix) const {
    return skillNameTrie.autocomplete(prefix);
}

std::vector<std::string> SkillTree::getDependentSkillNames(int skillId) const {
    std::vector<std::string> result;
    const auto dependents = adjacencyList.find(skillId);
    if (dependents == adjacencyList.end()) return result;

    result.reserve(dependents->second.size());
    for (int dependentId : dependents->second) {
        const auto node = skillLookup.find(dependentId);
        if (node != skillLookup.end()) result.push_back(node->second->skillName);
    }
    return result;
}
