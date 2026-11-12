# OOP and Data Structures Course Guide

This guide maps the course concepts to the running game. The central design choice is to make data structures serve visible game behavior: turn order, skill progression, loot filtering, and equipment selection.

## Object-oriented design

| Concept | Where it appears | What it does |
|---|---|---|
| Abstraction and encapsulation | `Character`, `Battle`, `Gauntlet`, `GameController`, `SkillTree` | Each class exposes operations while keeping game state and rules behind its interface. |
| Inheritance | `Samurai`, `Psychic`, `Archer`, and `Healer` derive from `Character`; `Poison`, `Stun`, and `Regen` derive from `StatusEffect` | Shared state and behavior live in a base class; subclasses provide class-specific behavior. |
| Runtime polymorphism | `Character::useSkill` and `StatusEffect::applyEffect` are virtual interfaces | Battle logic can operate on a base-class reference while the selected character or effect supplies the behavior. |
| Composition | `Character` owns status effects and equipment; `Gauntlet` owns the player, enemy, and current battle | Larger game objects are assembled from the objects they manage. |
| RAII and ownership | `std::unique_ptr` in character, skill tree, gauntlet, and renderer state | Owned objects are destroyed automatically with their owner; ownership is transferred explicitly. |
| Separation of concerns | `GameController` coordinates progression; `BattleRenderer` handles presentation and input | Game rules do not depend on a particular screen or input device. |
| Equipment modifiers | `Equipment`, `Sword`, `Shield`, and `Gear` | Equipment applies stat changes through virtual operations and composition. This is a polymorphic modifier design; it is not the textbook wrapping Decorator pattern. |

## Data structures and algorithms

| Structure / algorithm | Where it appears | Course-level operation and complexity |
|---|---|---|
| Dynamic array (`std::vector`) | Inventory, status effects, skill nodes, messages, turn order | Indexed access is O(1); append is amortized O(1); scanning/removal is O(n). |
| Custom max-heap | `TurnManager` | Insert and extract-fastest are O(log n); the next combatant is at the root in O(1). |
| Skill dependency DAG | `SkillTree::adjacencyList` | Stores prerequisite-to-dependent edges in O(V + E) space. Listing direct dependents takes O(out-degree). A node may require multiple prerequisite nodes. |
| Hash table (`std::unordered_map`) | `SkillTree::skillLookup` | Average O(1) skill-ID lookup; worst case O(n). |
| Trie | `SkillTrie` and the SFML skill-tree search box | Insert and exact/prefix navigation take O(L), where L is the name or prefix length. Autocomplete also visits the matching subtree and emits its results. |
| Bloom filter plus exact set | `LootSystem` | The Bloom check uses O(h) hash probes and a fixed bit array; the exact `unordered_set` confirms positives in expected O(1). This preserves correct drops despite Bloom false positives. |
| 0/1 knapsack dynamic programming | `solveKnapsack` | For n items and capacity W, the current table uses O(nW) time and O(nW) space; backtracking returns the selected loadout. |
| Linked stack | `ActionStack` | Push, pop, and top are O(1); actions are inspected newest-first (LIFO). |
| Linked queue | `BattleEventQueue` | Enqueue and dequeue are O(1); messages are consumed in arrival order (FIFO). |
| Ordered map (`std::map`) | `BattleRenderer` sprite texture maps | Lookup and insertion are O(log n), keyed by character class. |
| Randomized candidate shuffle | `LootSystem::rollDrops` | Fisher–Yates shuffle is O(n); it randomizes candidate order before repeat filtering. |

## Where to demonstrate the concepts

1. Start a fight and explain how the max-heap chooses who acts first.
2. Open **Skill Tree**, type a prefix such as `psy`, and show Trie autocomplete filtering the skills. The rows show prerequisite and dependent edges from the DAG.
3. Open **Gear** after wins. Collection progress, Bloom-positive checks, exact repeats filtered, and false positives passed through make the Bloom filter + exact-set workflow visible; the optimized loadout demonstrates knapsack.
4. During a fight, point out the speed strip and recent-action panel. They visualize the max-heap's ordering and the action stack's newest-first history; the result screen summarizes damage, healing, items, and skills unlocked.
5. On a new run, the first-battle guide explains the controls and course structures. Checkpoint messages confirm successful saves or report a write failure.
6. Explain that skill and status-effect subclasses are selected through virtual dispatch, while `GameController` leaves rendering to the frontend.

## Presentation note

The Bloom filter is probabilistic and can report a false positive. In this project, a positive is checked against an exact ID set before a drop is rejected, so the filter cannot remove a valid item. The filter is deliberately paired with the exact set to demonstrate the tradeoff without changing game correctness.
