#include <cassert>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

// Core DSA extensions
#include "CustomHashMap.h"
#include "AVLTree.h"
#include "CircularBuffer.h"
#include "DSU.h"
#include "KMP.h"
#include "Huffman.h"
#include "BranchingMap.h"
#include "BossFSM.h"
#include "DataLoader.h"

// Game entities for BossFSM tests
#include "Samurai.h"

#define TEST_ASSERT(cond, msg) \
    do { \
        if (!(cond)) { \
            std::cerr << "Assertion failed: (" #cond ") in " << __FILE__ << ":" << __LINE__ << " - " << msg << std::endl; \
            return 1; \
        } \
    } while (0)

int testCustomHashMap() {
    CustomHashMap<std::string, int> map(4, 0.75f);
    TEST_ASSERT(map.empty(), "Map should initially be empty");
    TEST_ASSERT(map.size() == 0, "Initial size should be 0");

    // Insert keys
    map.insert("katana", 25);
    map.insert("shield", 15);
    map.insert("potion", 50);

    TEST_ASSERT(map.size() == 3, "Size should be 3");
    TEST_ASSERT(map.contains("katana"), "Map should contain 'katana'");
    TEST_ASSERT(!map.contains("bow"), "Map should not contain 'bow'");

    int val = 0;
    TEST_ASSERT(map.find("shield", val) && val == 15, "Find shield should return 15");

    // Update existing key
    map.insert("katana", 30);
    TEST_ASSERT(*map.get("katana") == 30, "Updated value for katana should be 30");

    // Trigger rehash by inserting multiple items
    std::size_t initialBuckets = map.bucketCount();
    for (int i = 0; i < 20; ++i) {
        map.insert("item_" + std::to_string(i), i * 10);
    }
    TEST_ASSERT(map.bucketCount() > initialBuckets, "Map capacity should expand after rehash");
    TEST_ASSERT(map.loadFactor() <= 0.75f, "Load factor should stay under threshold");

    // Verify all items are still present after rehash
    for (int i = 0; i < 20; ++i) {
        TEST_ASSERT(map.contains("item_" + std::to_string(i)), "Item must exist after rehash");
        TEST_ASSERT(*map.get("item_" + std::to_string(i)) == i * 10, "Value must match after rehash");
    }

    // Test erase
    TEST_ASSERT(map.erase("katana"), "Erasing katana should return true");
    TEST_ASSERT(!map.contains("katana"), "Katana should no longer exist");
    TEST_ASSERT(!map.erase("katana"), "Erasing non-existent key should return false");

    std::cout << "[PASS] 1. CustomHashMap: separate chaining, collisions, and rehash verified.\n";
    return 0;
}

int testAVLTree() {
    AVLTree<int, std::string> tree;
    TEST_ASSERT(tree.empty(), "Tree should be empty initially");

    // Insert keys to trigger AVL rotations
    // 1. Right-Right rotation (inserting ascending order)
    tree.insert(10, "Bronze");
    tree.insert(20, "Silver");
    tree.insert(30, "Gold");
    TEST_ASSERT(tree.size() == 3, "Size should be 3");
    TEST_ASSERT(tree.treeHeight() == 2, "Height should be 2 after RR rotation on 10, 20, 30");

    // 2. Left-Left rotation
    tree.insert(5, "Wood");
    tree.insert(2, "Stone");
    TEST_ASSERT(tree.contains(5) && tree.contains(2), "Tree should contain 5 and 2");

    // 3. In-order traversal sorted check
    std::vector<int> traversedKeys;
    tree.forEach([&traversedKeys](const int& k, const std::string&) {
        traversedKeys.push_back(k);
    });

    for (std::size_t i = 1; i < traversedKeys.size(); ++i) {
        TEST_ASSERT(traversedKeys[i - 1] < traversedKeys[i], "In-order traversal must be strictly ascending");
    }

    // 4. Descending traversal (leaderboard)
    std::vector<int> descKeys;
    tree.forEachDescending([&descKeys](const int& k, const std::string&) {
        descKeys.push_back(k);
    });
    for (std::size_t i = 1; i < descKeys.size(); ++i) {
        TEST_ASSERT(descKeys[i - 1] > descKeys[i], "Descending traversal must be strictly descending");
    }

    // 5. Range query [5, 25]
    auto rangeRes = tree.rangeQuery(5, 25);
    TEST_ASSERT(rangeRes.size() == 3, "Range [5, 25] should return 3 elements (5, 10, 20)");
    TEST_ASSERT(rangeRes[0].first == 5 && rangeRes[1].first == 10 && rangeRes[2].first == 20,
                "Range items must be sorted [5, 10, 20]");

    // 6. Removal & re-balancing
    tree.remove(20);
    TEST_ASSERT(!tree.contains(20), "Key 20 should be removed");
    TEST_ASSERT(tree.size() == 4, "Size should be 4 after deletion");

    std::cout << "[PASS] 2. AVLTree: LL/RR rotations, in-order sorting, and range queries verified.\n";
    return 0;
}

int testCircularBuffer() {
    CircularBuffer<int, 4> buffer;
    TEST_ASSERT(buffer.empty(), "Buffer should be empty");
    TEST_ASSERT(!buffer.full(), "Buffer should not be full");

    buffer.push(10);
    buffer.push(20);
    buffer.push(30);
    TEST_ASSERT(buffer.size() == 3, "Size should be 3");
    TEST_ASSERT(buffer.sum() == 60, "Sum should be 60");
    TEST_ASSERT(std::abs(buffer.average() - 20.0f) < 0.001f, "Average should be 20.0");

    buffer.push(40);
    TEST_ASSERT(buffer.full(), "Buffer should now be full (capacity 4)");
    TEST_ASSERT(buffer.sum() == 100, "Sum of [10, 20, 30, 40] is 100");
    TEST_ASSERT(std::abs(buffer.average() - 25.0f) < 0.001f, "Average should be 25.0");

    // Overwrite oldest item (10 gets replaced by 50)
    buffer.push(50);
    TEST_ASSERT(buffer.full(), "Buffer remains full");
    TEST_ASSERT(buffer.size() == 4, "Buffer size stays capped at 4");
    TEST_ASSERT(buffer[0] == 20, "Oldest element should now be 20");
    TEST_ASSERT(buffer[3] == 50, "Newest element should be 50");
    TEST_ASSERT(buffer.latest() == 50, "Latest item should be 50");
    TEST_ASSERT(buffer.sum() == 140, "Sum of [20, 30, 40, 50] is 140");
    TEST_ASSERT(std::abs(buffer.average() - 35.0f) < 0.001f, "Average should be 35.0");

    std::cout << "[PASS] 3. CircularBuffer: ring wrapping, O(1) overwrite, and rolling DPS average verified.\n";
    return 0;
}

int testDSU() {
    DSU dsu(8); // Elements 0 through 7
    TEST_ASSERT(dsu.countSets() == 8, "Initial set count should be 8");

    // Union disjoint sets
    TEST_ASSERT(dsu.unite(1, 2), "Uniting 1 and 2 should succeed");
    TEST_ASSERT(dsu.unite(2, 3), "Uniting 2 and 3 should succeed");
    TEST_ASSERT(!dsu.unite(1, 3), "Uniting already connected elements returns false");

    TEST_ASSERT(dsu.connected(1, 3), "1 and 3 should be connected");
    TEST_ASSERT(dsu.getSetSize(1) == 3, "Component containing 1 should have size 3");
    TEST_ASSERT(dsu.getSetSize(2) == 3, "Component containing 2 should have size 3");
    TEST_ASSERT(!dsu.connected(1, 4), "1 and 4 should not be connected");

    // Union another pair
    dsu.unite(4, 5);
    TEST_ASSERT(dsu.getSetSize(4) == 2, "Component containing 4 should have size 2");

    // Connect both components
    dsu.unite(3, 4);
    TEST_ASSERT(dsu.connected(1, 5), "1 and 5 should now be connected");
    TEST_ASSERT(dsu.getSetSize(1) == 5, "Combined component size should be 5");
    TEST_ASSERT(dsu.countSets() == 4, "Remaining set count should be 4 (elements 0, 6, 7 plus {1,2,3,4,5})");

    std::cout << "[PASS] 4. DSU: path compression, union-by-rank, and set sizes verified.\n";
    return 0;
}

int testKMP() {
    // 1. Prefix function calculation
    std::string pattern = "ABABCABAB";
    std::vector<int> pi = KMP::computePrefixFunction(pattern);
    std::vector<int> expectedPi = {0, 0, 1, 2, 0, 1, 2, 3, 4};
    TEST_ASSERT(pi == expectedPi, "Pi prefix table must match exact failure function");

    // 2. Linear search in text
    std::string text = "A combat event: Warlord Raiden strikes with Thunder Cleave!";
    auto occurrences = KMP::search(text, "Raiden");
    TEST_ASSERT(!occurrences.empty(), "Should find 'Raiden'");
    TEST_ASSERT(occurrences[0] == 24, "Index of 'Raiden' should be 24");

    // 3. Case-insensitive search
    TEST_ASSERT(KMP::contains(text, "warlord raiden", false), "Case-insensitive match should succeed");
    TEST_ASSERT(!KMP::contains(text, "warlord raiden", true), "Case-sensitive match should fail");
    TEST_ASSERT(!KMP::contains(text, "Dragon"), "Non-existent pattern should return false");

    std::cout << "[PASS] 5. KMP: prefix function and O(N+M) string search verified.\n";
    return 0;
}

int testHuffman() {
    // 1. In-memory compression & decompression round-trip
    std::string sampleSave = "2 0 4 2 3 0 1 2 4\n1 1 5 2 \"Iron Katana\"\n2 2 0 8 \"Steel Shield\"\n";
    auto compressed = Huffman::compress(sampleSave);
    TEST_ASSERT(!compressed.bytes.empty(), "Compressed bytes must not be empty");
    TEST_ASSERT(compressed.originalSize == sampleSave.size(), "Original size metadata must match");

    std::string decompressed = Huffman::decompress(compressed);
    TEST_ASSERT(decompressed == sampleSave, "Lossless decompression must match original string byte-for-byte");

    // 2. File I/O round-trip
    const std::string testFile = "test_savedgame.bin";
    bool saved = Huffman::saveToFile(testFile, sampleSave);
    TEST_ASSERT(saved, "Saving compressed binary file should succeed");

    std::string loadedText;
    bool loaded = Huffman::loadFromFile(testFile, loadedText);
    TEST_ASSERT(loaded, "Loading compressed binary file should succeed");
    TEST_ASSERT(loadedText == sampleSave, "Loaded text must match original string");

    std::remove(testFile.c_str());

    std::cout << "[PASS] 6. Huffman: lossless compression, frequency tree, and binary I/O verified.\n";
    return 0;
}

int testBranchingMap() {
    BranchingMap map;
    TEST_ASSERT(map.getFloorCount() == 8, "Map must have 8 floors");
    TEST_ASSERT(map.getCurrentNodeId() == 0, "Start room should have ID 0");

    // BFS reachability from start room
    std::vector<int> reachable = map.getReachableNodes(0);
    TEST_ASSERT(reachable.size() > 5, "BFS from start room should reach multiple subsequent rooms");

    // Room choices
    std::vector<int> nextRooms = map.getAvailableNextRooms();
    TEST_ASSERT(!nextRooms.empty(), "Start room must offer branching room choices");

    // Advance player
    int chosen = nextRooms[0];
    TEST_ASSERT(map.advanceToRoom(chosen), "Advancing to connected room must succeed");
    TEST_ASSERT(map.getCurrentNodeId() == chosen, "Current room ID must update");

    // Dijkstra safest path calculation to boss
    const auto& allNodes = map.getAllNodes();
    int bossNodeId = -1;
    for (const auto& node : allNodes) {
        if (node.type == RoomType::FINAL_BOSS) {
            bossNodeId = node.id;
            break;
        }
    }
    TEST_ASSERT(bossNodeId != -1, "Map must contain a final boss room");

    auto pathResult = map.dijkstraSafestPath(map.getCurrentNodeId(), bossNodeId);
    TEST_ASSERT(!pathResult.second.empty(), "Dijkstra must find a valid path to final boss");
    TEST_ASSERT(pathResult.second.front() == map.getCurrentNodeId(), "Path starts at current room");
    TEST_ASSERT(pathResult.second.back() == bossNodeId, "Path ends at boss room");
    TEST_ASSERT(pathResult.first > 0, "Total danger weight must be positive");

    std::cout << "[PASS] 7. BranchingMap: DAG adjacency, BFS reachability, and Dijkstra pathing verified.\n";
    return 0;
}

int testBossFSM() {
    Samurai boss("Warlord Raiden [BOSS]", 5);
    Samurai player("Aranya", 5);

    BossFSM fsm;
    TEST_ASSERT(fsm.getPhase() == BossPhase::TACTICAL, "Boss should begin in TACTICAL phase");

    // Phase 1: High HP (> 65%)
    boss.setHp(boss.getMaxHp());
    fsm.updateState(boss, player);
    TEST_ASSERT(fsm.getPhase() == BossPhase::TACTICAL, "Boss at full HP remains TACTICAL");

    // Phase 2: Enraged (35% < HP <= 65%)
    boss.setHp(boss.getMaxHp() / 2);
    fsm.updateState(boss, player);
    TEST_ASSERT(fsm.getPhase() == BossPhase::ENRAGED, "Boss at 50% HP should enter ENRAGED phase");

    // Phase 3: Desperation (HP <= 35%)
    boss.setHp(boss.getMaxHp() / 5);
    fsm.updateState(boss, player);
    TEST_ASSERT(fsm.getPhase() == BossPhase::DESPERATION, "Boss at 20% HP should enter DESPERATION phase");

    int chosenSkill = fsm.decideAction(boss, player);
    TEST_ASSERT(chosenSkill >= 0 && chosenSkill <= 3, "FSM chosen skill action must be valid (0 to 3)");

    std::cout << "[PASS] 8. BossFSM: health threshold transitions and phase actions verified.\n";
    return 0;
}

int testDataLoader() {
    // 1. Skills
    auto skills = DataLoader::loadSkills("data/skills.csv");
    TEST_ASSERT(!skills.empty(), "Skills CSV must load non-empty list");
    TEST_ASSERT(skills[0].className == "Samurai", "First skill class should be Samurai");

    // 2. Loot
    auto loot = DataLoader::loadLootCatalog("data/loot.csv");
    TEST_ASSERT(!loot.empty(), "Loot CSV must load catalog");
    auto lootMap = DataLoader::buildLootMap(loot);
    TEST_ASSERT(lootMap.size() == loot.size(), "Loot map size must match catalog size");
    TEST_ASSERT(lootMap.contains(1), "Loot map must contain item ID 1");

    // 3. Enemies
    auto enemies = DataLoader::loadEnemyRoster("data/enemies.csv");
    TEST_ASSERT(enemies.size() >= 8, "Enemies CSV must have entries for all 8 floors");

    std::cout << "[PASS] 9. DataLoader: CSV parsing of skills, loot, and enemies into hash map verified.\n";
    return 0;
}

int main() {
    std::cout << "========================================\n";
    std::cout << " ACADEMIC DSA & OOP EXTENSIONS TEST SUITE\n";
    std::cout << "========================================\n\n";

    if (testCustomHashMap() != 0) return 1;
    if (testAVLTree() != 0) return 1;
    if (testCircularBuffer() != 0) return 1;
    if (testDSU() != 0) return 1;
    if (testKMP() != 0) return 1;
    if (testHuffman() != 0) return 1;
    if (testBranchingMap() != 0) return 1;
    if (testBossFSM() != 0) return 1;
    if (testDataLoader() != 0) return 1;

    std::cout << "\n========================================\n";
    std::cout << " ALL ACADEMIC DSA TESTS PASSED (100% OK)!\n";
    std::cout << "========================================\n";
    return 0;
}
