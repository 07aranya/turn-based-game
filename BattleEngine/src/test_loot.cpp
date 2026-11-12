#include <iostream>
#include <memory>
#include <cstdlib>
#include <ctime>
#include "Gauntlet.h"
#include "Samurai.h"
#include "Knapsack.h"
#include "BloomFilter.h"

int main() {
    srand(time(nullptr));

    // --- Knapsack sanity check (known answer: best value 220 = items 1+2) ---
    std::vector<KnapsackItem> t = {{10,60},{20,100},{30,120}};
    auto pick = solveKnapsack(t, 50);
    int v = 0; for (int i : pick) v += t[i].value;
    std::cout << "Knapsack test value = " << v << " (expected 220)\n";

    // --- Bloom sanity check ---
    BloomFilter b; b.add(5);
    std::cout << "Bloom: has 5? " << b.mightContain(5) << " (1)  has 6? " << b.mightContain(6) << " (0 likely)\n\n";

    // --- Full run ---
    Gauntlet run(std::make_unique<Samurai>("Aranya"));
    while (!run.isRunComplete()) {
        int f = run.getCurrentFightNumber();
        run.onFightWon();
        std::cout << "Fight " << f << " won. Drops:";
        for (auto& d : run.getLastDrops()) std::cout << " [" << d.name << " w" << d.weight << "]";
        std::cout << "\n   Inventory: " << run.getLoot().getInventory().size()
                  << " items, capacity used for loadout: " << (6 + 2 * (f + 1)) << "\n";
    }
}
