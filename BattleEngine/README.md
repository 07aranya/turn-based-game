# Battle Engine — OOP + DSA Course Project

Turn-based 1v1 survival gauntlet battle system. C++17 + SFML 3.x.

## Project Structure
- `include/` — class headers, templated data structures (`CustomHashMap.h`, `AVLTree.h`, `CircularBuffer.h`, `DSU.h`, `KMP.h`, `Huffman.h`, `BranchingMap.h`, `BossFSM.h`, `DataLoader.h`)
- `src/` — implementations, automated test suites, `main_console.cpp`, and `main_sfml_game.cpp`
- `data/` — external data files (`skills.csv`, `loot.csv`, `enemies.csv`) parsed on startup
- `assets/sprites/` — character sprite PNGs (front and back views)
- `assets/backgrounds/` — menu, battle arena, and gauntlet route illustrations
- `assets/fonts/` — pixel fonts (`PressStart2P.ttf`)
- `savedgame.txt` — uncompressed ASCII game save checkpoint
- `savedgame.bin` — Huffman-compressed binary save checkpoint with `0x48554646` magic header
- `COURSE_GUIDE.md` — comprehensive course mapping of all OOP concepts and 15+ Data Structures & Algorithms
- `ROADMAP.md` — tracked gameplay integration checklist

`GameController` coordinates player turns, enemy turns, and Gauntlet progression independently of input/rendering. Both the console game and the GameController-backed SFML game use it. Both integrated games ask the player to choose an action first, then resolve player/enemy actions in speed order. The SFML game reveals battle messages gradually and pauses between actions.

## Known naming note
`ClassType::PYSCHIC` in `Character.h` has a typo (should be PSYCHIC) - left as-is deliberately since renaming would require updating every reference to it. BattleRenderer's sprite filenames use the correct spelling "psychic" regardless.

## Subsystem Status
- [x] Character base class + Samurai, Psychic, Archer, Healer subclasses
- [x] StatusEffect (Poison, Stun, Regen)
- [x] Polymorphic equipment modifiers
- [x] Gauntlet (8-fight run, enemy scaling, rematch-on-loss, player auto-growth)
- [x] TurnManager (custom binary max-heap, speed-based turn order)
- [x] Battle (full turn resolution: attack/skill/item/defend, win/loss detection)
- [x] SkillTree/SkillNode (DAG with multi-prerequisite capstones)
- [x] Skill unlock validation and console skill-tree menu
- [x] BattleRenderer (SFML 3.x) — Pokemon-style layout, HP/mana bars, animated sprites with fallback
- [x] 0/1 Knapsack build optimizer ($O(NW)$ dynamic programming)
- [x] Bloom Filter + Exact Hash Set for repeat loot drop prevention
- [x] GameController-backed SFML gauntlet entry point with skill, inventory, and skill-tree overlays
- [x] SFML main menu, four-class selector, class-stat Help table, feature and concepts pages
- [x] Saved-game loading and automatic checkpoints after run start, wins, class changes, and skill unlocks
- [x] Dynamic attack animations with dedicated class attack sprites and lunges
- [x] Floating combat numbers (damage taken, healing received) and smooth damage-trail HP/mana bars
- [x] Procedural 8-bit battle BGM, potion heal chime, and skill sound synthesis
- [x] Expanded consumables bag (Health Potion, Mana Elixir, Purifying Tonic)
- [x] Gauntlet Boss Tiers: Midpoint Mini-Boss (Fight 4) and Final Boss Champion (Fight 8) with high-tier skills
- [x] **Academic DSA: Custom Separate Chaining Hash Map** (`CustomHashMap<K, V>` with load factor monitoring and dynamic rehash)
- [x] **Academic DSA: Self-Balancing AVL Tree** (`AVLTree<Key, Value>` with 4 rotation cases, in-order sorting, and range queries)
- [x] **Academic DSA: Fixed Ring Buffer** (`CircularBuffer<T, Cap>` tracking rolling DPS average & Momentum Surge)
- [x] **Academic DSA: Disjoint Set Union** (`DSU` with Path Compression and Union-by-Rank for elemental synergy gear sets)
- [x] **Academic DSA: Knuth-Morris-Pratt Search** (`KMP` prefix function $\pi$ table for combat log filtering & boss detection)
- [x] **Academic DSA: Lossless Huffman Compression** (`Huffman` prefix trees and bit packing for `savedgame.bin`)
- [x] **Academic DSA: Branching Gauntlet Map Graph** (`BranchingMap` DAG with BFS reachability and Dijkstra safest pathing)
- [x] **Academic DSA: Hierarchical Boss FSM** (`BossFSM` phase state transitions based on dynamic combat thresholds)
- [x] **Academic DSA: External CSV Data Loader** (`DataLoader` parsing skills, loot, and enemies into hash maps)

## Build Instructions (Windows MSYS2 MinGW-w64)

Ensure MSYS2 MinGW-w64 GCC is in your path (`set PATH=C:\msys64\mingw64\bin;%PATH%`).

### 1. Compile & Run Academic DSA Test Suite
```bash
cd BattleEngine
g++ -std=c++17 src/DSU.cpp src/KMP.cpp src/Huffman.cpp src/BranchingMap.cpp src/BossFSM.cpp src/DataLoader.cpp src/Character.cpp src/StatusEffect.cpp src/Samurai.cpp src/SkillTree.cpp src/SkillTrie.cpp src/test_academic_dsa.cpp -Iinclude -o test_academic_dsa.exe
./test_academic_dsa.exe
```

### 2. Compile & Run Console Gauntlet
```bash
g++ -std=c++17 src/Archer.cpp src/Battle.cpp src/BossFSM.cpp src/BranchingMap.cpp src/Character.cpp src/DataLoader.cpp src/DSU.cpp src/EnemyAI.cpp src/Equipment.cpp src/GameController.cpp src/Gauntlet.cpp src/Healer.cpp src/Huffman.cpp src/KMP.cpp src/Knapsack.cpp src/LootSystem.cpp src/Psychic.cpp src/Samurai.cpp src/SkillTree.cpp src/SkillTreeMenu.cpp src/SkillTrie.cpp src/StatusEffect.cpp src/TurnManager.cpp src/main_console.cpp -Iinclude -o battle_console.exe
./battle_console.exe
```

### 3. Compile & Run SFML Graphical Game
```bash
g++ -std=c++17 src/Archer.cpp src/Battle.cpp src/BattleRenderer.cpp src/BossFSM.cpp src/BranchingMap.cpp src/Character.cpp src/DataLoader.cpp src/DSU.cpp src/EnemyAI.cpp src/Equipment.cpp src/GameController.cpp src/Gauntlet.cpp src/Healer.cpp src/Huffman.cpp src/KMP.cpp src/Knapsack.cpp src/LootSystem.cpp src/Psychic.cpp src/Samurai.cpp src/SkillTree.cpp src/SkillTreeMenu.cpp src/SkillTrie.cpp src/StatusEffect.cpp src/TurnManager.cpp src/main_sfml_game.cpp -Iinclude -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system -o battle_gauntlet.exe
./battle_gauntlet.exe
```

## Gameplay & Controls
- **In-Game Combat Keys:** `1` = Basic Attack, `2` = Skill Menu, `3` = Items / Potions, `4` = Defend, `5` = Gear Loadout, `6` = Skill Tree
- **Skill Menu:** Press `1`–`4` to cast an unlocked skill, or `Escape` to return
- **Skill Tree:** Type letters to search skills in real-time via Trie autocomplete; press `1`–`4` to unlock
- **Gear Menu:** View inventory, Bloom filter stats, 0/1 Knapsack optimal loadout, and DSU elemental set synergy bonuses
- **Fullscreen Toggle:** Press `F11` at any time to toggle fullscreen (maintains 4:3 aspect ratio with clean letterboxing)
