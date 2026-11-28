#ifndef KMP_H
#define KMP_H

#include <string>
#include <vector>

// Knuth-Morris-Pratt (KMP) String Matching Algorithm
// Demonstrates:
// - O(M) preprocessing of the pattern's prefix function (pi table / failure function)
// - O(N + M) search time without backtracking in the main text
// - Full-text matching across combat history, skill descriptions, and bestiary
class KMP {
public:
    // Computes the prefix function (pi array) for the pattern
    static std::vector<int> computePrefixFunction(const std::string& pattern);

    // Returns all 0-based starting indices where pattern occurs in text (case-insensitive option)
    static std::vector<std::size_t> search(const std::string& text, const std::string& pattern,
                                           bool caseSensitive = false);

    // Checks if pattern exists anywhere in text
    static bool contains(const std::string& text, const std::string& pattern,
                         bool caseSensitive = false);
};

#endif // KMP_H
