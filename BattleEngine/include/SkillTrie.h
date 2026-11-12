#ifndef SKILL_TRIE_H
#define SKILL_TRIE_H

#include <array>
#include <memory>
#include <string>
#include <vector>

// Trie for fast skill-name lookup and prefix-based autocomplete.
// Search and insertion are O(L), where L is the skill-name length.
class SkillTrie {
private:
    struct TrieNode {
        std::array<std::unique_ptr<TrieNode>, 26> children{};
        bool isEndOfWord = false;
        std::string skillName;
    };

    std::unique_ptr<TrieNode> root;

    static std::string normalize(const std::string& text);
    static void collectWords(const TrieNode* node, std::vector<std::string>& result);

public:
    SkillTrie();

    // Adds a skill name to the Trie. Duplicate names are ignored.
    void insert(const std::string& skillName);

    // Checks whether the exact skill name exists.
    bool search(const std::string& skillName) const;

    // Returns all skill names beginning with the given prefix.
    std::vector<std::string> autocomplete(const std::string& prefix) const;

    bool empty() const;
};

#endif // SKILL_TRIE_H
