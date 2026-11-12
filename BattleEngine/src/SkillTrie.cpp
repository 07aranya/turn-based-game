#include "SkillTrie.h"

#include <cctype>

SkillTrie::SkillTrie() : root(std::make_unique<TrieNode>()) {}

std::string SkillTrie::normalize(const std::string& text) {
    std::string result;
    result.reserve(text.size());

    for (unsigned char ch : text) {
        if (std::isalpha(ch)) {
            result.push_back(static_cast<char>(std::tolower(ch)));
        }
    }

    return result;
}

void SkillTrie::insert(const std::string& skillName) {
    const std::string key = normalize(skillName);
    if (key.empty()) return;

    TrieNode* current = root.get();

    for (char ch : key) {
        const std::size_t index = static_cast<std::size_t>(ch - 'a');
        if (!current->children[index]) {
            current->children[index] = std::make_unique<TrieNode>();
        }
        current = current->children[index].get();
    }

    current->isEndOfWord = true;
    current->skillName = skillName;
}

bool SkillTrie::search(const std::string& skillName) const {
    const std::string key = normalize(skillName);
    if (key.empty()) return false;

    const TrieNode* current = root.get();

    for (char ch : key) {
        const std::size_t index = static_cast<std::size_t>(ch - 'a');
        if (!current->children[index]) return false;
        current = current->children[index].get();
    }

    return current->isEndOfWord;
}

void SkillTrie::collectWords(const TrieNode* node, std::vector<std::string>& result) {
    if (!node) return;

    if (node->isEndOfWord) {
        result.push_back(node->skillName);
    }

    for (const auto& child : node->children) {
        if (child) {
            collectWords(child.get(), result);
        }
    }
}

std::vector<std::string> SkillTrie::autocomplete(const std::string& prefix) const {
    const std::string key = normalize(prefix);
    std::vector<std::string> result;

    if (key.empty()) {
        collectWords(root.get(), result);
        return result;
    }

    const TrieNode* current = root.get();

    for (char ch : key) {
        const std::size_t index = static_cast<std::size_t>(ch - 'a');
        if (!current->children[index]) return result;
        current = current->children[index].get();
    }

    collectWords(current, result);
    return result;
}

bool SkillTrie::empty() const {
    for (const auto& child : root->children) {
        if (child) return false;
    }
    return true;
}
