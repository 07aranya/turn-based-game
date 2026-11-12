#include "Knapsack.h"
#include <algorithm>

std::vector<int> solveKnapsack(const std::vector<KnapsackItem>& items, int capacity) {
    const int n = static_cast<int>(items.size());
    if (n == 0 || capacity <= 0) return {};

    // dp[i][w] = best value using only the first i items with capacity w
    std::vector<std::vector<int>> dp(n + 1, std::vector<int>(capacity + 1, 0));

    for (int i = 1; i <= n; i++) {
        const KnapsackItem& it = items[i - 1];
        for (int w = 0; w <= capacity; w++) {
            dp[i][w] = dp[i - 1][w];                       // option 1: skip item
            if (it.weight <= w) {                          // option 2: take item
                dp[i][w] = std::max(dp[i][w], dp[i - 1][w - it.weight] + it.value);
            }
        }
    }

    // Backtrack to find WHICH items were taken
    std::vector<int> chosen;
    int w = capacity;
    for (int i = n; i >= 1; i--) {
        if (dp[i][w] != dp[i - 1][w]) {   // value changed -> item i-1 was taken
            chosen.push_back(i - 1);
            w -= items[i - 1].weight;
        }
    }
    std::reverse(chosen.begin(), chosen.end());
    return chosen;
}
