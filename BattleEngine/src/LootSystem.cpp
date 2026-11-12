#include "LootSystem.h"
#include "Knapsack.h"
#include "Character.h"
#include "Equipment.h"
#include <algorithm>
#include <cstdlib>
#include <ostream>
#include <utility>

LootItem::LootItem(int itemId, std::string itemName, int itemWeight, int attack, int defense)
    : id(itemId), name(std::move(itemName)), weight(itemWeight),
      attackBonus(attack), defenseBonus(defense) {}

LootItem::LootItem(const LootItem& other)
    : id(other.id), name(other.name), weight(other.weight),
      attackBonus(other.attackBonus), defenseBonus(other.defenseBonus) {}

std::ostream& operator<<(std::ostream& output, const LootItem& item) {
    return output << item.name << " (weight " << item.weight
                  << ", ATK " << (item.attackBonus >= 0 ? "+" : "") << item.attackBonus
                  << ", DEF " << (item.defenseBonus >= 0 ? "+" : "") << item.defenseBonus << ')';
}

LootSystem::LootSystem() : seenLoot(256, 3) {
    //            id  name              weight atk def
    catalog = {
        { 1, "Rusty Dagger",       2,  2, 0 },
        { 2, "Iron Sword",         5,  5, 0 },
        { 3, "Steel Katana",       7,  8, 0 },
        { 4, "Wooden Buckler",     3,  0, 3 },
        { 5, "Iron Shield",        6,  0, 6 },
        { 6, "Tower Shield",       9,  0, 9 },
        { 7, "Leather Vest",       3,  0, 2 },
        { 8, "Chain Mail",         7,  1, 6 },
        { 9, "Warrior's Gauntlet", 4,  3, 2 },
        {10, "Hero's Amulet",      2,  2, 2 },
        {11, "Berserker Axe",      8,  9, -1 },
        {12, "Spiked Bracers",     4,  2, 3 },
    };
}

std::vector<LootItem> LootSystem::rollDrops(int count) {
    // Shuffle candidate order so drops are random
    std::vector<int> order(catalog.size());
    for (size_t i = 0; i < order.size(); i++) order[i] = static_cast<int>(i);
    for (int i = static_cast<int>(order.size()) - 1; i > 0; i--) {
        std::swap(order[i], order[rand() % (i + 1)]);
    }

    std::vector<LootItem> drops;
    for (int idx : order) {
        if (static_cast<int>(drops.size()) >= count) break;
        const LootItem& item = catalog[idx];

        // The Bloom filter is a fast pre-check; the exact set prevents false
        // positives from incorrectly suppressing a valid drop.
        if (seenLoot.mightContain(item.id)) {
            ++bloomPositiveChecks;
            if (exactSeenLoot.count(item.id) != 0) {
                ++repeatDropsFiltered;
                continue;
            }
            ++bloomFalsePositives;
        }

        seenLoot.add(item.id);
        exactSeenLoot.insert(item.id);
        inventory.push_back(item);
        drops.push_back(item);
    }
    return drops;
}

std::vector<LootItem> LootSystem::computeBestLoadout(int capacity) const {
    std::vector<KnapsackItem> items;
    for (const LootItem& it : inventory) items.push_back({ it.weight, it.value() });

    std::vector<LootItem> best;
    for (int idx : solveKnapsack(items, capacity)) best.push_back(inventory[idx]);
    return best;
}

void LootSystem::equipBestLoadout(Character& player, int capacity) {
    player.clearEquipment(); // un-equip previous loadout (reverses its stat bonuses)
    for (const LootItem& it : computeBestLoadout(capacity)) {
        player.equipItem(std::make_unique<Gear>(it.name, it.attackBonus, it.defenseBonus));
    }
}

void LootSystem::restoreInventory(std::vector<LootItem> items) {
    inventory = std::move(items);
    repeatDropsFiltered = 0;
    bloomPositiveChecks = 0;
    bloomFalsePositives = 0;
    seenLoot.clear();
    exactSeenLoot.clear();
    for (const LootItem& item : inventory) {
        seenLoot.add(item.id);
        exactSeenLoot.insert(item.id);
    }
}
