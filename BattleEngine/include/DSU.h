#ifndef DSU_H
#define DSU_H

#include <cstddef>
#include <vector>

// Disjoint Set Union (DSU / Union-Find)
// Demonstrates:
// - Near O(1) amortized operations: O(alpha(N)) via Path Compression + Union by Rank
// - Connected components tracking
// - Set size tracking (for gear synergy bonuses & map connectivity)
class DSU {
private:
    std::vector<int> parent;
    std::vector<int> rank;
    std::vector<int> setSize;
    int numSets;

public:
    explicit DSU(int n);

    // Find with Path Compression: flattens the tree on lookup
    int find(int i);

    // Union by Rank: attaches shallower tree under deeper tree
    bool unite(int i, int j);

    // Returns whether two elements belong to the same connected component
    bool connected(int i, int j);

    // Returns the size of the set containing element i
    int getSetSize(int i);

    // Total number of disjoint sets
    int countSets() const { return numSets; }

    void reset(int n);
};

#endif // DSU_H
