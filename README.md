# BATTLE GAUNTLET — 2D Turn-Based RPG

![C++](https://img.shields.io/badge/C%2B%2B-17-blue.svg)
![SFML](https://img.shields.io/badge/SFML-3.0-green.svg)
![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Web-orange.svg)
![License](https://img.shields.io/badge/License-MIT-purple.svg)

> A tactical 2D turn-based RPG built with OOP principles, academic Data Structures & Algorithms, and high-fidelity retro aesthetics.

🎮 **[PLAY DIRECTLY IN YOUR BROWSER](https://07aranya.github.io/turn-based-game/)**

---

## 🌟 Key Features

### ⚔️ Tactical Combat & 4 Distinct Classes
* **Samurai**: High HP and physical armor mitigation (Slash, Heavy Strike, Iron Defense).
* **Psychic**: Pure psionic burst damage and barrier manipulation (Mind Blast, Telekinesis, Psionic Barrier).
* **Archer**: High speed and critical precision (Quick Shot, Aimed Shot, Rain of Arrows).
* **Healer**: Unmatched sustain and status purification (Smite, Holy Light, Divine Shield).

### 🎨 Visual & Audio Polish
* **3D Layered Battle Pedestals & Shadows**: Layered stone daises and contact drop shadows for physical stage grounding.
* **Overhead Turn Pointer & Glowing Rings**: Pulsing cyan/gold and ruby energy rings indicate active combatants.
* **Dynamic Sprite Squash & Stretch**: Anticipation squash, lunge stretch, and hit recoil.
* **Pro HUD Layout**: Bottom-left player card and top-right enemy card with unobstructed 300px central clash arena.
* **Procedural Chiptune Audio**: Real-time synthesized square/triangle wave sound effects and 8-bit battle music loop.

### 🧠 Academic Data Structures & Algorithms
1. **Self-Balancing AVL Tree**: O(log N) dynamic lookup for combat stats, damage thresholds, and scaling modifiers.
2. **Custom Separate-Chaining Hash Map**: O(1) item bag, skill tree, and inventory lookups with zero STL overhead.
3. **Circular Ring Buffer**: O(1) sliding window recording recent combat action stacks and rolling damage-per-second.
4. **Boss Finite State Machine**: Multi-phase state machine (Tactical → Enraged → Desperation) altering AI behaviors based on health thresholds.
5. **Disjoint Set Union (DSU) & Dijkstra's Algorithm**: Generates branching gauntlet map paths and validates route connectivity.
6. **Huffman Coding & Knapsack Optimization**: Lossless game save state compression and inventory weight optimization.

---

## 🚀 How to Play

### Option 1: Play Instantly in the Browser
Simply visit **[07aranya.github.io/turn-based-game](https://07aranya.github.io/turn-based-game/)** to play on desktop, laptop, or mobile with zero installation.

### Option 2: Run the Native Windows Desktop Build
1. Download **`BattleGauntlet-Windows-x64.zip`** from the web portal or repository.
2. Extract the folder anywhere on your PC.
3. Double-click `battle_gauntlet.exe` — all runtime DLLs and assets are pre-packaged and ready to run.

---

## 🕹️ Controls

| Key | Action |
|---|---|
| `1` | Basic Attack |
| `2` | Skill Selection |
| `3` | Item Bag (Potion, Ether, Tonic) |
| `4` | Defend (50% DMG reduction + MP recovery) |
| `5` | View Inventory |
| `6` | View Skill Tree |
| `Space` / `Enter` | Confirm / Advance Turn |
| `Esc` | Back / Cancel Menu |
| `F11` | Fullscreen Toggle |
| `M` | Mute / Unmute Audio |

---

## 🛠️ Building Native Desktop C++ from Source

### Prerequisites
* Windows 10/11
* MinGW-w64 GCC with C++17 support
* SFML 3 (Graphics, Window, Audio, System)

### Compilation
```cmd
set PATH=C:\msys64\mingw64\bin;%PATH%
cd BattleEngine
g++ -std=c++17 src/Archer.cpp src/Battle.cpp src/BattleRenderer.cpp src/BossFSM.cpp src/BranchingMap.cpp src/Character.cpp src/DataLoader.cpp src/DSU.cpp src/EnemyAI.cpp src/Equipment.cpp src/GameController.cpp src/Gauntlet.cpp src/Healer.cpp src/Huffman.cpp src/KMP.cpp src/Knapsack.cpp src/LootSystem.cpp src/Psychic.cpp src/Samurai.cpp src/SkillTree.cpp src/SkillTreeMenu.cpp src/SkillTrie.cpp src/StatusEffect.cpp src/TurnManager.cpp src/main_sfml_game.cpp -Iinclude -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system -o battle_gauntlet.exe
```

### Running Academic DSA Tests
```cmd
cd BattleEngine
g++ -std=c++17 src/test_academic_dsa.cpp src/Archer.cpp src/Battle.cpp src/BossFSM.cpp src/BranchingMap.cpp src/Character.cpp src/DataLoader.cpp src/DSU.cpp src/EnemyAI.cpp src/Equipment.cpp src/GameController.cpp src/Gauntlet.cpp src/Healer.cpp src/Huffman.cpp src/KMP.cpp src/Knapsack.cpp src/LootSystem.cpp src/Psychic.cpp src/Samurai.cpp src/SkillTree.cpp src/SkillTreeMenu.cpp src/SkillTrie.cpp src/StatusEffect.cpp src/TurnManager.cpp -Iinclude -o test_academic.exe
test_academic.exe
```

---

## 🌐 Enabling GitHub Pages (1-Minute Setup)
1. In your GitHub repository, click **Settings** (⚙️).
2. On the left sidebar, click **Pages**.
3. Under **Build and deployment** > **Source**, choose **Deploy from a branch**.
4. Select branch: **`main`** and folder: **`/docs`**.
5. Click **Save**. Within 60 seconds, your game is live at `https://07aranya.github.io/turn-based-game/`!
