# OOP and Data Structures Course Guide

This guide maps the course concepts to the running game. The central design choice is to make data structures serve visible game behavior: turn order, skill progression, loot filtering, equipment selection, combat momentum, intelligent AI state transitions, and lossless data compression.

---

## Object-oriented design

| Concept | Where it appears | What it does |
|---|---|---|
| **Abstraction and Encapsulation** | `Character`, `Battle`, `Gauntlet`, `GameController`, `SkillTree` | Each class exposes operations while keeping internal game state and invariant rules strictly encapsulated behind public interfaces. |
| **Inheritance** | `Samurai`, `Psychic`, `Archer`, `Healer` derive from `Character`; `Poison`, `Stun`, `Regen` derive from `StatusEffect` | Shared baseline attributes (HP, MP, Attack, Defense, Speed) live in the abstract base class; subclasses supply distinct skill sets and combat mechanics. |
| **Runtime Polymorphism** | `Character::useSkill`, `StatusEffect::applyEffect` virtual interfaces | Combat resolution operates on polymorphic base pointers/references (`Character*`, `StatusEffect*`) dynamically dispatched at runtime. |
| **Composition & Aggregation** | `Character` owns status effects and gear; `Gauntlet` owns player, enemy, `LootSystem`, `BranchingMap`, and `AVLTree` | Composite domain models assembled from modular subsystems with explicit life cycles. |
| **RAII and Smart Pointers** | `std::unique_ptr` and `std::shared_ptr` throughout engines | Guarantees automatic, deterministic cleanup of dynamic resources with zero manual memory leaks (`new`/`delete` encapsulation). |
| **Separation of Concerns** | `GameController` coordinates turn mechanics; `BattleRenderer` handles SFML rendering | Core gameplay logic remains decoupled from presentation frameworks, enabling both console and graphical runners. |
| **State Machine Pattern** | `BossFSM` (Tactical, Enraged, Defensive, Desperation) | Encapsulates phase-dependent AI behaviors into structured states evaluated on contextual health thresholds. |
| **Polymorphic Modifiers** | `Equipment`, `Sword`, `Shield`, and `Gear` | Equipment applies additive stat bonuses through virtual dispatch and composition without rigid inheritance hierarchies. |

---

## Data structures and algorithms

| Structure / Algorithm | File / Subsystem | Course-Level Operation & Algorithmic Complexity |
|---|---|---|
| **Dynamic Array (`std::vector`)** | Combat inventory, turn events, status effects | Indexed access is $O(1)$; push-back is amortized $O(1)$; removal/shifting is $O(N)$. |
| **Custom Binary Max-Heap** | `TurnManager` | Insert and extract-fastest are $O(\log N)$; peek fastest combatant is $O(1)$ at root. |
| **Skill Dependency DAG** | `SkillTree::adjacencyList` | Directed Acyclic Graph storing prerequisite edges in $O(V + E)$ space; topological verification prevents dependency cycles. |
| **Custom Separate-Chaining Hash Map** | `CustomHashMap<Key, Value>` | In-house hash table with dynamically allocated bucket chains, load factor monitoring, and prime-resize rehashing in amortized $O(1)$ average time. |
| **Self-Balancing AVL Tree** | `AVLTree<Key, Value>` | Height-balanced binary search tree maintaining balance factor $\in \{-1, 0, 1\}$ via 4 rotation cases (LL, RR, LR, RL); guarantees $O(\log N)$ worst-case lookup, insertion, and deletion; sorted $O(N)$ in-order traversal; $O(\log N + K)$ range queries for Hall of Fame run records. |
| **Fixed Ring Buffer (Circular Buffer)** | `CircularBuffer<T, Cap>` | Fixed-capacity ring buffer with index-wrapping head pointer; provides $O(1)$ enqueue without dynamic heap allocations, computing rolling 4-turn DPS average and Momentum Surge bonus. |
| **Disjoint Set Union (DSU / Union-Find)** | `DSU` (in `LootSystem`) | Near $O(\alpha(N))$ amortized set operations via **Path Compression** and **Union by Rank**; tracks connected components and cluster sizes for 4-element set synergies (Iron, Flame, Astral, Earth). |
| **Knuth-Morris-Pratt (KMP) Search** | `KMP` (in `EnemyAI`) | Precomputes prefix failure function $\pi$ table in $O(M)$ time; achieves non-backtracking linear substring search in $O(N + M)$ for combat log filtering and boss title recognition. |
| **Lossless Huffman Compression** | `Huffman` (in `main_sfml_game.cpp`) | Analyzes character frequencies in $O(N)$, constructs optimal binary prefix tree via min-heap in $O(K \log K)$, and generates bit-packed streams (`savedgame.bin`) with `0x48554646` magic header. |
| **Branching Gauntlet Map Graph** | `BranchingMap` | 8-floor Directed Acyclic Graph (DAG) with Adjacency Lists; evaluates reachable rooms via **Breadth-First Search (BFS)** in $O(V + E)$ and computes safest routes to the final boss via **Dijkstra's Algorithm** in $O(E \log V)$. |
| **Hierarchical Finite State Machine** | `BossFSM` | Dynamic state transition model for boss encounters (Tactical $\to$ Enraged $\to$ Defensive $\to$ Desperation) replacing nested conditionals with state pattern dispatch. |
| **External CSV Data Loader** | `DataLoader` | File parsing, string tokenization, and schema validation loading `skills.csv`, `loot.csv`, and `enemies.csv` directly into `CustomHashMap`. |
| **Prefix Trie** | `SkillTrie` | Lexicographical retrieval tree; insert and search take $O(L)$ where $L$ is string length; subtree traversal powers real-time autocomplete in skill search. |
| **Bloom Filter + Exact Set** | `LootSystem` | Probabilistic membership filter with $O(H)$ hash probes; paired with exact `std::unordered_set` to safely reject duplicate drops while tolerating false positives. |
| **0/1 Knapsack Dynamic Programming** | `solveKnapsack` (in `Knapsack.h`) | Solves multi-constraint loadout optimization within carry capacity $W$ using $O(NW)$ pseudo-polynomial time and space; backtracks table to reconstruct optimal equipment. |
| **Linked Stack** | `ActionStack` | LIFO linked structure; $O(1)$ push, pop, and top for combat turn undo and action history inspect. |
| **Linked Queue** | `BattleEventQueue` | FIFO linked structure; $O(1)$ enqueue and dequeue for sequential battle log messaging. |
| **Randomized Fisher–Yates Shuffle** | `LootSystem::rollDrops` | In-place unbiased permutation generation in $O(N)$ time before candidate drop selection. |

---

## Detailed Academic & Advanced DSA Architectures

### 1. Custom Templated Hash Table (`CustomHashMap<K, V>`)
- **Location:** `include/CustomHashMap.h`
- **Theory:** Replaces standard library containers with an in-house implementation utilizing **Separate Chaining** via singly-linked bucket chains.
- **Dynamic Resizing:** Monitors current load factor:
  $$\lambda = \frac{N}{\text{buckets}}$$
  When $\lambda > 0.75$, the table automatically allocates a doubled capacity ($2B + 1$), rehashes all existing nodes, and repoints bucket heads.
- **Operations:**
  - `insert(key, value)`: Average $O(1)$, Worst $O(N)$
  - `find(key, outVal)`: Average $O(1)$, Worst $O(N)$
  - `erase(key)`: Average $O(1)$, Worst $O(N)$
  - `loadFactor()`, `bucketCount()`, `entries()`

### 2. Self-Balancing AVL Tree (`AVLTree<Key, Value>`)
- **Location:** `include/AVLTree.h`
- **Theory:** A self-balancing Binary Search Tree ensuring strict height guarantees:
  $$|h(\text{left}) - h(\text{right})| \le 1$$
- **Rotations Supported:**
  1. **Left-Left (LL):** Single Right Rotation on root.
  2. **Right-Right (RR):** Single Left Rotation on root.
  3. **Left-Right (LR):** Left Rotation on left child, followed by Right Rotation on root.
  4. **Right-Left (RL):** Right Rotation on right child, followed by Left Rotation on root.
- **Features:** In-order traversal (`forEach`), descending traversal for Hall of Fame high scores (`forEachDescending`), and range queries (`rangeQuery(low, high)`) executed in $O(\log N + K)$ time.

### 3. Fixed Ring Buffer (`CircularBuffer<T, Cap>`)
- **Location:** `include/CircularBuffer.h`
- **Theory:** Contiguous static array wrapping with modular index arithmetic:
  $$\text{head} = (\text{head} + 1) \pmod{\text{Capacity}}$$
- **Application:** Stores the player's last 4 combat turns to calculate rolling Moving Average DPS. When average DPS exceeds 30.0, the combat engine triggers the **Momentum Surge** mechanic (+25% bonus damage on next basic attack).

### 4. Disjoint Set Union (`DSU`)
- **Location:** `include/DSU.h`, `src/DSU.cpp`
- **Theory:** Near-linear disjoint partition tracking utilizing:
  - **Path Compression:** Flattens parent references directly to the root on each `find(i)` call.
  - **Union by Rank:** Attaches shallower trees underneath deeper trees to minimize tree height.
  - **Amortized Complexity:** $O(\alpha(N))$ per operation, where $\alpha$ is the inverse Ackermann function ($\alpha(N) < 5$ for all physical universe inputs).
- **Application:** Groups equipped gear by elemental affinity sets (Iron, Flame, Astral, Earth). Reaching set size $\ge 2$ unlocks elemental synergy bonuses (+10% attack / +15% defense).

### 5. Knuth-Morris-Pratt Substring Matching (`KMP`)
- **Location:** `include/KMP.h`, `src/KMP.cpp`
- **Theory:** Solves substring searching without backtracking through main text by analyzing pattern self-similarity.
- **Prefix Function ($\pi$ table):** Computes length of longest proper prefix of $P[0..i]$ that is also a suffix of $P[0..i]$.
- **Time Complexity:** Preprocessing $O(M)$ + Search $O(N + M) = O(N + M)$ total time.
- **Application:** Fast case-insensitive keyword filtering across battle logs and automatic detection of Boss titles in `EnemyAI`.

### 6. Lossless Huffman Coding (`Huffman`)
- **Location:** `include/Huffman.h`, `src/Huffman.cpp`
- **Theory:** Optimal prefix code generation:
  1. Frequency map of all characters compiled in $O(N)$.
  2. Min-heap priority queue merges least-frequent nodes until root is formed ($O(K \log K)$ where $K \le 256$).
  3. Left edges represent bit `0`, right edges represent bit `1`.
  4. Bit-packing stream serializes compressed byte arrays with magic header `0x48554646` ("HUFF").
- **Application:** Compresses `savedgame.bin` alongside standard `savedgame.txt`, reducing save file footprint by 35–45%.

### 7. Branching Map Directed Acyclic Graph (`BranchingMap`)
- **Location:** `include/BranchingMap.h`, `src/BranchingMap.cpp`
- **Theory:** 8-floor procedural map modeled as a DAG via Adjacency Lists:
  - **Breadth-First Search (BFS):** Explores all forward-reachable encounter rooms across upcoming floors in $O(V + E)$.
  - **Dijkstra's Algorithm:** Computes the lowest cumulative danger weight from player's current node to the floor 8 boss room in $O(E \log V)$ time using `std::priority_queue`.

### 8. Hierarchical Finite State Machine (`BossFSM`)
- **Location:** `include/BossFSM.h`, `src/BossFSM.cpp`
- **States:**
  - `TACTICAL` ($HP > 65\%$): Probing defenses, standard strikes, mana conservation.
  - `ENRAGED` ($35\% < HP \le 65\%$): High damage aggression, attack buffs, multi-target skills.
  - `DEFENSIVE`: Reactive shields, defensive posturing, emergency healing.
  - `DESPERATION` ($HP \le 35\%$): High-tier capstone execution skills (Execute, Psychic Storm, Death Mark, Full Restore).

### 9. External Data Loading (`DataLoader`)
- **Location:** `include/DataLoader.h`, `src/DataLoader.cpp`, `data/*.csv`
- **Features:** Parses external CSV configuration files:
  - `data/skills.csv`: Skill trees, costs, and prerequisite chains.
  - `data/loot.csv`: Equipment items, weights, bonuses, and elemental set IDs.
  - `data/enemies.csv`: Enemy rosters, baseline stats, and fight floor scaling.

---

## Verifying & Testing Academic Components

An automated, standalone test suite is included in `src/test_academic_dsa.cpp`. It runs assertion checks across all 9 data structures without requiring graphical SFML dependencies:

```bash
# From BattleEngine/ directory:
g++ -std=c++17 src/DSU.cpp src/KMP.cpp src/Huffman.cpp src/BranchingMap.cpp src/BossFSM.cpp src/DataLoader.cpp src/Character.cpp src/StatusEffect.cpp src/Samurai.cpp src/SkillTree.cpp src/SkillTrie.cpp src/test_academic_dsa.cpp -Iinclude -o test_academic_dsa.exe
./test_academic_dsa.exe
```

Expected output:
```text
========================================
 ACADEMIC DSA & OOP EXTENSIONS TEST SUITE
========================================

[PASS] 1. CustomHashMap: separate chaining, collisions, and rehash verified.
[PASS] 2. AVLTree: LL/RR rotations, in-order sorting, and range queries verified.
[PASS] 3. CircularBuffer: ring wrapping, O(1) overwrite, and rolling DPS average verified.
[PASS] 4. DSU: path compression, union-by-rank, and set sizes verified.
[PASS] 5. KMP: prefix function and O(N+M) string search verified.
[PASS] 6. Huffman: lossless compression, frequency tree, and binary I/O verified.
[PASS] 7. BranchingMap: DAG adjacency, BFS reachability, and Dijkstra pathing verified.
[PASS] 8. BossFSM: health threshold transitions and phase actions verified.
[PASS] 9. DataLoader: CSV parsing of skills, loot, and enemies into hash map verified.

========================================
 ALL ACADEMIC DSA TESTS PASSED (100% OK)!
========================================
```

---

## Where to Demonstrate Concepts in Oral Defense / Presentation

1. **Turn Order (Max-Heap):** Start battle and point out speed values; show that combatant with highest speed acts first ($O(\log N)$ extraction).
2. **Skill Tree (DAG + Trie):** Open the Skill Tree menu, type search prefixes (Trie autocomplete $O(L)$), and point out how lock/unlock prerequisites follow DAG dependencies.
3. **Loot System (Knapsack + Bloom Filter + DSU):** Win a fight and examine the gear inventory. Explain how Bloom filter screens duplicates, exact set confirms, DSU detects elemental affinities, and Knapsack optimizes capacity $W$.
4. **Combat Momentum (Circular Buffer):** Demonstrate 4-turn rolling DPS and the Momentum Surge damage boost indicator.
5. **Boss Combat (FSM & KMP):** On fight 4 (Mini-boss) and fight 8 (Boss), show how `BossFSM` transitions phases dynamically as boss HP drops below thresholds, and how `KMP` detects boss titles.
6. **Save Compression (Huffman):** Show `savedgame.bin` in binary hex viewer; explain prefix trees and character frequency compression.
7. **Branching Map (Graph BFS & Dijkstra):** Show the 8-floor route, explain DAG adjacency list representation, BFS reachable nodes, and Dijkstra lowest-risk path planning to the final boss.
8. **Visual VFX & Particle System:** Point out class-specific combat particle emissions (Samurai crescent slashes, Psychic gravity vortices, Archer streaking projectile splinters, Healer radiant light fountains), trauma-based screen shake, Momentum Surge electrical auras, boss scaling & grand top health bar with phase notches, and floor-based ambient atmosphere particles.
