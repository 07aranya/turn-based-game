#ifndef KNAPSACK_H
#define KNAPSACK_H

#include <vector>

struct KnapsackItem {
    int weight; // how much carry capacity it uses
    int value;  // how much it's worth to the player
};

// Classic 0/1 knapsack via bottom-up dynamic programming - O(n * capacity).
// Returns the INDICES (into `items`) of the chosen subset that maximizes total
// value without total weight exceeding `capacity`. Each item used at most once.
std::vector<int> solveKnapsack(const std::vector<KnapsackItem>& items, int capacity);

#endif // KNAPSACK_H
