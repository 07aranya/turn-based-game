#include "KMP.h"
#include <algorithm>
#include <cctype>

namespace {
std::string toLowerString(const std::string& str) {
    std::string lower = str;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return lower;
}
}

std::vector<int> KMP::computePrefixFunction(const std::string& pattern) {
    int m = static_cast<int>(pattern.size());
    std::vector<int> pi(m, 0);

    for (int i = 1; i < m; ++i) {
        int j = pi[i - 1];
        while (j > 0 && pattern[i] != pattern[j]) {
            j = pi[j - 1];
        }
        if (pattern[i] == pattern[j]) {
            j++;
        }
        pi[i] = j;
    }
    return pi;
}

std::vector<std::size_t> KMP::search(const std::string& text, const std::string& pattern,
                                     bool caseSensitive) {
    std::vector<std::size_t> matches;
    if (pattern.empty() || text.empty() || pattern.size() > text.size()) {
        return matches;
    }

    std::string t = caseSensitive ? text : toLowerString(text);
    std::string p = caseSensitive ? pattern : toLowerString(pattern);

    std::vector<int> pi = computePrefixFunction(p);
    int n = static_cast<int>(t.size());
    int m = static_cast<int>(p.size());
    int q = 0; // Number of characters matched

    for (int i = 0; i < n; ++i) {
        while (q > 0 && p[q] != t[i]) {
            q = pi[q - 1];
        }
        if (p[q] == t[i]) {
            q++;
        }
        if (q == m) {
            matches.push_back(static_cast<std::size_t>(i - m + 1));
            q = pi[q - 1];
        }
    }

    return matches;
}

bool KMP::contains(const std::string& text, const std::string& pattern, bool caseSensitive) {
    if (pattern.empty()) return true;
    if (text.empty() || pattern.size() > text.size()) return false;

    std::string t = caseSensitive ? text : toLowerString(text);
    std::string p = caseSensitive ? pattern : toLowerString(pattern);

    std::vector<int> pi = computePrefixFunction(p);
    int n = static_cast<int>(t.size());
    int m = static_cast<int>(p.size());
    int q = 0;

    for (int i = 0; i < n; ++i) {
        while (q > 0 && p[q] != t[i]) {
            q = pi[q - 1];
        }
        if (p[q] == t[i]) {
            q++;
        }
        if (q == m) {
            return true;
        }
    }
    return false;
}
