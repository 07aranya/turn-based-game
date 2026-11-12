#ifndef LOOT_SYSTEM_H
#define LOOT_SYSTEM_H

#include <cstddef>
#include <iosfwd>
#include <string>
#include <unordered_set>
#include <vector>
#include "BloomFilter.h"

class Character;

struct LootItem {
    int id = 0;
    std::string name;
    int weight = 0;        // carry cost
    int attackBonus = 0;
    int defenseBonus = 0;

    LootItem() = default;
    LootItem(int itemId, std::string itemName, int itemWeight, int attack, int defense);
    LootItem(const LootItem& other);

    int value() const { return attackBonus * 3 + defenseBonus * 2; } // knapsack "profit"
};

// Stream formatting keeps item descriptions consistent in logs and summaries.
std::ostream& operator<<(std::ostream& output, const LootItem& item);

// Ties together two DSA pieces:
//  - Bloom filter : remembers which loot the player has already found, so drops stay fresh
//  - 0/1 Knapsack : picks the best gear combo that fits the player's carry capacity
class LootSystem {
private:
    std::vector<LootItem> catalog;    // every item that can drop
    std::vector<LootItem> inventory;  // everything the player owns
    BloomFilter seenLoot;             // ids already dropped this run
    std::unordered_set<int> exactSeenLoot; // confirms Bloom-filter positives
    std::size_t repeatDropsFiltered = 0;
    std::size_t bloomPositiveChecks = 0;
    std::size_t bloomFalsePositives = 0;

public:
    LootSystem();

    // Roll up to `count` new items; Bloom positives are confirmed by exactSeenLoot.
    std::vector<LootItem> rollDrops(int count);

    // Knapsack over the inventory; returns the items that make the best loadout.
    std::vector<LootItem> computeBestLoadout(int capacity) const;

    // Strip old gear from the character and equip the knapsack-optimal loadout.
    void equipBestLoadout(Character& player, int capacity);
    void restoreInventory(std::vector<LootItem> items);

    const std::vector<LootItem>& getInventory() const { return inventory; }
    std::size_t getCollectionCount() const { return exactSeenLoot.size(); }
    std::size_t getCatalogSize() const { return catalog.size(); }
    std::size_t getRepeatDropsFiltered() const { return repeatDropsFiltered; }
    std::size_t getBloomPositiveChecks() const { return bloomPositiveChecks; }
    std::size_t getBloomFalsePositives() const { return bloomFalsePositives; }
};

#endif // LOOT_SYSTEM_H
