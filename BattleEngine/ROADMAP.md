# Battle Engine Roadmap

## Gameplay integration

- [x] Make TurnManager control actual turns
- [x] Add enemy AI
- [x] Add stun turn skipping
- [x] Fix temporary-stat/reset behavior
- [x] Connect SkillTree to skill usage
- [x] Implement skill unlock UI/logic
- [x] Connect Battle → Gauntlet
- [x] Build Game/GameController
- [x] Implement complete 8-fight console run
- [x] Connect SFML renderer to Game
- [x] Build skill menu
- [x] Build inventory/loot screen
- [x] Build skill-tree screen
- [x] Add victory/defeat screens
- [x] Polish animations/audio

## Current implementation notes

- Turn order is rebuilt once per round from the combatants' current speeds. Each combatant acts once per round; the faster one acts first.
- Enemy AI selects class-specific skills using current HP, mana, target HP, and stun state. If no suitable skill is available, it uses a basic attack.
- A stunned combatant loses their scheduled action. Stun duration is consumed on that skipped turn, so speed order cannot make it expire before the target acts.
- Samurai's Berserk and Iron Will bonuses are temporary and clear at battle reset; Berserk also removes its exact bonus when its duration ends. Permanent gauntlet growth, equipment, and Archer's documented permanent Eagle Eye boost are preserved.
- Defend lasts through the opposing combatant's next action, including when speed order makes the defender act second.
- Each class starts with its root skill unlocked. Battle rejects a locked player skill without consuming the turn; Gauntlet exposes `unlockPlayerSkill` to spend awarded points and `getPlayerSkillTree` for future UI.
- `SkillTreeMenu::run` provides a console menu to inspect unlock states and prerequisites, select skills by ID, spend Gauntlet skill points, and return to the caller. The console game invokes it between fights.
- Gauntlet owns the current Battle and resolves completed wins/losses. Losses restart the same fight; wins award progression and create the next Battle; winning fight 8 completes the run without creating fight 9.
- `GameController` advances enemy turns, accepts player actions, and returns whether to prompt the player, show a fight result, or finish the run. It leaves input and rendering to the caller; the console loop uses this interface.
- `src/main_console.cpp` provides class selection, combat choices, battle event output, rematches, win rewards, and skill unlocking between the eight fights.
- `BattleRenderer` can render `GameController` state, including Gauntlet fight/skill-point status and the run-complete screen. `src/main_sfml_game.cpp` drives the integrated gauntlet with basic controls.
- The SFML battle menu lists unlocked player skills; 2 opens it, number keys select a listed skill, and Escape returns to the action menu. The skill-tree overlay opens with 6, shows unlock costs/prerequisites/status, spends skill points through Gauntlet, and closes with Escape.
- The SFML inventory overlay lists collected loot, item weights/stat bonuses, carry capacity, and the knapsack-selected loadout; press 5 to open it and Escape to return to battle.
- The SFML client shows dedicated victory and defeat screens during the 1.2-second result transition before advancing or rematching; completing the eighth fight shows the run-complete screen.
- Damage triggers brief sprite flash/shake effects and synthesized hit/result tones through SFML Audio.
- Turn order, enemy AI, and temporary-stat/reset behavior passed the non-SFML smoke programs plus the reset regression check on 2026-10-01.
