# Battle Engine — OOP + DSA Course Project

Turn-based 1v1 survival gauntlet battle system. C++17 + SFML 3.x.

## Structure
- `include/` — class headers
- `src/` — implementations, smoke programs, `main_console.cpp`, `main_sfml_game.cpp`, and the isolated `main_sfml_test.cpp` prototype
- `assets/sprites/` — put character sprite PNGs here (see naming convention below)
- `assets/backgrounds/` — menu and gauntlet-map images plus layered RTB_v1.0 battle art and license
- `assets/fonts/` — put a pixel font here (see below)
- `savedgame.txt` — automatic SFML run save in the executable's working directory
- `data/` — save files, enemy/skill config data (not yet used)
- `build/` — compiled output (not committed)
- `ROADMAP.md` — tracked gameplay integration checklist
- `src/main_console.cpp` — complete console gauntlet entry point
- `src/main_sfml_game.cpp` — SFML gauntlet entry point using GameController


`GameController` coordinates player turns, enemy turns, and Gauntlet progression independently of input/rendering. Both the console game and the GameController-backed SFML game use it; `main_sfml_test.cpp` remains a separate single-fight prototype. Both integrated games ask the player to choose an action first, then resolve player/enemy actions in speed order. The SFML game reveals battle messages gradually and pauses between actions.


## Known naming note
`ClassType::PYSCHIC` in Character.h has a typo (should be PSYCHIC) - left as-is
deliberately since renaming would require updating every reference to it.
BattleRenderer's sprite filenames use the correct spelling "psychic" regardless.

## Subsystem status
- [x] Character base class + Samurai, Psychic, Archer, Healer subclasses
- [x] StatusEffect (Poison, Stun, Regen)
- [x] Polymorphic equipment modifiers
- [x] Gauntlet (8-fight run, enemy scaling, rematch-on-loss, player auto-growth)
- [x] TurnManager (custom binary heap, speed-based turn order)
- [x] Battle (full turn resolution: attack/skill/item/defend, win/loss detection)
- [x] SkillTree/SkillNode (DAG with multi-prerequisite capstones)
- [x] Skill unlock validation and console skill-tree menu
- [x] BattleRenderer (SFML 3.x) — Pokemon-style layout, HP/mana bars, sprite
      support with automatic colored-rectangle fallback if sprites are missing
- [x] 0/1 Knapsack build optimizer
- [x] GameController-backed SFML gauntlet entry point with skill, inventory, and skill-tree overlays
- [x] SFML main menu, four-class selector, class-stat Help table, feature and concepts pages
- [x] Saved-game loading and automatic checkpoints after run start, wins, class changes, and skill unlocks
- [x] Dynamic attack animations with dedicated class attack sprites and lunges
- [x] Floating combat numbers (damage taken, healing received) and smooth damage-trail HP/mana bars
- [x] Procedural 8-bit battle BGM, potion heal chime, and skill sound synthesis
- [x] Expanded consumables bag (Health Potion, Mana Elixir, Purifying Tonic)
- [x] Gauntlet Boss Tiers: Midpoint Mini-Boss (Fight 4) and Final Boss Champion (Fight 8) with unlocked high-tier skills



## Sprite assets
The class front/back PNGs and additional directional/attack sprites are included
in `assets/sprites/`. The menu and class-stat Help page use the front/back files:
- samurai_front.png   samurai_back.png
- psychic_front.png   psychic_back.png
- archer_front.png    archer_back.png
- healer_front.png    healer_back.png

"_front" = enemy-facing view (shown top-right). "_back" = player-facing view
shown from behind (shown bottom-left), matching classic Pokemon battle screens.
Missing front/back files fall back to a distinct colored rectangle in battle and
an illustrated emblem in the menu.

The supplied sunset gate image is used as `assets/backgrounds/main_menu.png`.
The eight-fight route image is used as `assets/backgrounds/gauntlet_map.png`.

## Font needed (optional - text just won't draw without it, no crash)
Place a font file at `assets/fonts/PressStart2P.ttf` - e.g. download the free
"Press Start 2P" font from Google Fonts for the pixel-art aesthetic.

## Build (Windows, MSYS2 MINGW64 terminal)
```
g++ -std=c++17 src/Character.cpp src/StatusEffect.cpp src/Equipment.cpp src/SkillTree.cpp src/SkillTrie.cpp src/Samurai.cpp src/Psychic.cpp src/Archer.cpp src/Healer.cpp src/TurnManager.cpp src/EnemyAI.cpp src/Battle.cpp src/BattleRenderer.cpp src/main_sfml_test.cpp -Iinclude -lsfml-graphics -lsfml-window -lsfml-system -o battle_test.exe
```
Run with `./battle_test.exe`. Controls: 1=Attack, 2=Skill, 3=Item, 4=Defend. Press F11 to toggle fullscreen; the game keeps its 4:3 layout and adds letterboxing when the display has a different aspect ratio.

The console skill-tree menu is available as `SkillTreeMenu::run(gauntlet, std::cin, std::cout)` and is used between fights by the console game. Add `src/SkillTreeMenu.cpp` to any build that calls it; the current single-fight SFML prototype does not invoke it because it has no Gauntlet progression yet.

## Console game

Build the complete eight-fight console run from the MSYS2 MINGW64 terminal:

```
g++ -std=c++17 src/Character.cpp src/StatusEffect.cpp src/Equipment.cpp src/SkillTree.cpp src/SkillTrie.cpp src/Samurai.cpp src/Psychic.cpp src/Archer.cpp src/Healer.cpp src/TurnManager.cpp src/EnemyAI.cpp src/Battle.cpp src/Knapsack.cpp src/LootSystem.cpp src/Gauntlet.cpp src/SkillTreeMenu.cpp src/GameController.cpp src/main_console.cpp -Iinclude -o battle_console.exe
```

Run with `./battle_console.exe`. Choose a class, then use 1=Attack, 2=Skill, 3=Potion, 4=Defend, or q=Quit. After each win, the skill-tree menu lets you spend earned points before the next fight.

## SFML gauntlet game

Build the GameController-backed SFML version with SFML 3.x available:

```
g++ -std=c++17 src/Character.cpp src/StatusEffect.cpp src/Equipment.cpp src/SkillTree.cpp src/SkillTrie.cpp src/Samurai.cpp src/Psychic.cpp src/Archer.cpp src/Healer.cpp src/TurnManager.cpp src/EnemyAI.cpp src/Battle.cpp src/Knapsack.cpp src/LootSystem.cpp src/Gauntlet.cpp src/GameController.cpp src/BattleRenderer.cpp src/main_sfml_game.cpp -Iinclude -lsfml-audio -lsfml-graphics -lsfml-window -lsfml-system -o battle_gauntlet.exe
```

Run with `./battle_gauntlet.exe`. Press F11 at any time to toggle fullscreen. The 4:3 game layout is scaled to fit and centered, with letterboxing when needed. The main menu offers New Game, Load Game and Help; New Game opens the four-class selector. After starting or loading a run, the eight-fight map appears before the current fight. It appears again after each win or defeat; Space confirms the next fight or retry, and the map highlights cleared and current fights. Help covers controls, progression, class stats with sprite portraits, implemented features annotated with concepts in brackets, and an OOP/DSA concept index. Menus use W/S or arrow keys and Enter; Escape goes back.

New runs open a skippable first-battle guide; press Space to continue or Escape to skip it. During the first fight, short prompts introduce attack, skills, potion preview, and defend; Escape dismisses those prompts. During battle, controls are 1=Attack, 2=Open skill menu, 3=Open item choices, 4=Defend, 5=Gear, and 6=Skill Tree. Review the potion's healing amount and remaining count, then press 1 to confirm or Escape to cancel. The battle HUD shows speed order and the latest actions with damage and healing; the result screen summarizes damage dealt/taken, healing, items, and skills unlocked. The gear screen explains the Bloom filter's possible-repeat check and exact-set confirmation, including false positives passed through. The skill tree shows Trie prefix filtering and the DAG dependencies. In the skill menu, press 1-4 to choose a listed unlocked skill or Escape to return. Inventory closes with Escape and shows collection progress plus repeat checks. In the skill tree, type letters to filter skill names by prefix; press Backspace to edit the prefix (or close when empty), and press 1-4 to try unlocking a displayed match. After a combatant is defeated, press Space to view the result screen. After a win, press 1-4 there to change class and Space to continue; Space retries after a defeat. Player level increases by one per win. Battle hits use brief flash/shake effects, layered art, and synthesized hit, victory, and defeat sounds.

The game writes `savedgame.txt` at run start and after each win, class change, or skill unlock, and displays checkpoint success or failure. Load restores the class, fight, skill points, unlocked skills, and inventory; the current fight restarts with full HP and mana.

## Balance tuning
- Archer's Multi-Shot was retuned (75% attack power per hit, with target defense split across the volley), making it reliably stronger than Piercing Shot against low-to-medium armor while rewarding its higher 12-mana cost.

## Design doc
See project chat history / shared doc for full game design (stats, skill trees, gauntlet rules).

For the course presentation, see [COURSE_GUIDE.md](COURSE_GUIDE.md) for the OOP design, data-structure use, and complexity summary.


## DSA used in the project
- **Dynamic Array (`vector`)** — stores characters, inventory, loot catalog, status effects, and skill nodes.
- **Max-Heap** — custom binary heap in `TurnManager` selects the fastest combatant.
- **DAG / Adjacency List** — represents skill prerequisites and dependency relationships; the skill-tree screen displays each skill's prerequisites and direct dependents.
- **Hash Table (`unordered_map`)** — maps skill IDs to skill nodes for fast average O(1) lookup.
- **0/1 Knapsack + Dynamic Programming** — chooses the highest-value equipment within carry capacity.
- **Bloom Filter + exact set** — the filter quickly flags possible repeat loot; an exact hash set confirms positives so false positives never suppress a valid drop. The gear screen shows Bloom-positive checks, exact repeats filtered, and false positives passed through.
- **Stack (LIFO)** — `ActionStack` stores battle actions so the recent-action HUD can show newest actions, damage, and healing first.
- **Queue (FIFO)** — `BattleEventQueue` stores battle events in the same order they occur.
- **Map (`std::map`)** — `BattleRenderer` maps character classes to their sprite textures.
- **Trie** — indexes skill names for fast exact search and prefix autocomplete; the SFML skill-tree overlay filters displayed skills as the player types and explains how prefix lookup scales as the tree grows.
