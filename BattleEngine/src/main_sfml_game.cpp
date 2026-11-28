#include "BattleRenderer.h"
#include "GameController.h"
#include "Archer.h"
#include "Healer.h"
#include "Psychic.h"
#include "Samurai.h"
#include "Huffman.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <memory>
#include <sstream>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;
constexpr const char* SAVE_FILE = "savedgame.txt";

struct SaveData {
    int classId = 0;
    int fightNumber = 1;
    int skillPoints = 0;
    std::vector<int> unlockedSkillIds;
    std::vector<LootItem> inventory;
};

bool parseSaveStream(std::istream& file, SaveData& save) {
    SaveData loaded;
    int version = 0;
    int skillCount = 0;
    int itemCount = 0;
    if (!(file >> version >> loaded.classId >> loaded.fightNumber >> loaded.skillPoints >> skillCount) ||
        version != 2 || loaded.classId < 0 || loaded.classId > 3 ||
        loaded.fightNumber < 1 || loaded.fightNumber > 8 || loaded.skillPoints < 0 ||
        skillCount < 1 || skillCount > 4) return false;

    std::unordered_set<int> uniqueSkills;
    for (int i = 0; i < skillCount; ++i) {
        int skillId = -1;
        if (!(file >> skillId) || skillId < 0 || skillId > 3 || !uniqueSkills.insert(skillId).second)
            return false;
        loaded.unlockedSkillIds.push_back(skillId);
    }
    if (!(file >> itemCount) || itemCount < 0 || itemCount > 12) return false;
    std::unordered_set<int> uniqueItems;
    for (int i = 0; i < itemCount; ++i) {
        LootItem item{};
        if (!(file >> item.id >> item.weight >> item.attackBonus >> item.defenseBonus >>
                    std::quoted(item.name)) || item.id < 1 || item.id > 12 || item.weight <= 0 ||
            item.name.empty() || !uniqueItems.insert(item.id).second) return false;
        loaded.inventory.push_back(std::move(item));
    }

    std::string unexpectedData;
    if (file >> unexpectedData) return false;
    save = std::move(loaded);
    return true;
}

bool readSave(SaveData& save, const std::string& path) {
    // 1. Try loading compressed binary save using Huffman coding
    std::string decompressed;
    if (Huffman::loadFromFile("savedgame.bin", decompressed)) {
        std::istringstream iss(decompressed);
        if (parseSaveStream(iss, save)) {
            return true;
        }
    }

    // 2. Fallback to uncompressed text file
    std::ifstream file(path);
    if (!file) return false;
    return parseSaveStream(file, save);
}

bool readSave(SaveData& save) { return readSave(save, SAVE_FILE); }

bool writeSave(const GameController& game, const std::string& path) {
    const Gauntlet& gauntlet = game.getGauntlet();
    if (gauntlet.isRunComplete()) {
        std::remove(path.c_str());
        std::remove("savedgame.bin");
        return true;
    }
    const Character* player = gauntlet.getPlayer();
    if (!player) return false;

    std::ostringstream oss;
    std::vector<int> unlocked;
    for (const SkillNode* node : player->getSkillTree().getAllNodes())
        if (node->unlocked) unlocked.push_back(node->skillId);
    const std::vector<LootItem>& inventory = gauntlet.getLoot().getInventory();
    oss << 2 << ' ' << static_cast<int>(player->getClassType()) << ' '
        << gauntlet.getCurrentFightNumber() << ' ' << gauntlet.getSkillPointsAvailable() << ' '
        << unlocked.size();
    for (int skillId : unlocked) oss << ' ' << skillId;
    oss << ' ' << inventory.size() << '\n';
    for (const LootItem& item : inventory)
        oss << item.id << ' ' << item.weight << ' ' << item.attackBonus << ' '
            << item.defenseBonus << ' ' << std::quoted(item.name) << '\n';

    const std::string saveText = oss.str();

    // 1. Write uncompressed text save
    std::ofstream file(path, std::ios::trunc);
    if (!file) return false;
    file << saveText;
    bool txtOk = file.good();

    // 2. Write compressed binary save using Huffman Coding
    Huffman::saveToFile("savedgame.bin", saveText);

    return txtOk;
}

bool writeSave(const GameController& game) { return writeSave(game, SAVE_FILE); }

std::unique_ptr<Character> makeCharacter(int classId) {
    switch (classId) {
        case 0: return std::make_unique<Samurai>("Aranya");
        case 1: return std::make_unique<Psychic>("Aranya");
        case 2: return std::make_unique<Archer>("Aranya");
        case 3: return std::make_unique<Healer>("Aranya");
        default: return nullptr;
    }
}

int classIdForChoice(FrontendChoice choice) {
    return static_cast<int>(choice) - static_cast<int>(FrontendChoice::NEW_SAMURAI);
}

std::string latestMessage(GameController& game, const std::string& fallback) {
    std::vector<std::string> messages = game.takeMessages();
    return messages.empty() ? fallback : messages.back();
}

std::string winMessage(const Gauntlet& gauntlet) {
    const int completedFight = gauntlet.getCurrentFightNumber() - 1;
    std::string message = "Fight " + std::to_string(completedFight) + " won! " +
        std::to_string(gauntlet.getSkillPointsAvailable()) + " skill point(s).";
    if (!gauntlet.getLastDrops().empty()) {
        message += " Loot: ";
        for (const LootItem& item : gauntlet.getLastDrops()) {
            std::ostringstream itemDescription;
            itemDescription << item;
            message += itemDescription.str() + "; ";
        }
        message.erase(message.size() - 2);
    }
    return message;
}

std::string className(ClassType type) {
    switch (type) {
        case ClassType::SAMURAI: return "Samurai";
        case ClassType::PYSCHIC: return "Psychic";
        case ClassType::ARCHER: return "Archer";
        case ClassType::HEALER: return "Healer";
    }
    return "Unknown";
}

bool chooseClassFromResult(GameController& game, BattleInput input, std::string& message) {
    ClassType selected;
    switch (input.type) {
        case BattleInputType::ATTACK: selected = ClassType::SAMURAI; break;
        case BattleInputType::OPEN_SKILL_MENU: selected = ClassType::PYSCHIC; break;
        case BattleInputType::ITEM: selected = ClassType::ARCHER; break;
        case BattleInputType::DEFEND: selected = ClassType::HEALER; break;
        default: return false;
    }

    const bool changed = game.getGauntlet().changePlayerClass(selected);
    const std::string selectedName = className(selected);
    message = winMessage(game.getGauntlet()) + (changed
        ? " New class: " + selectedName + "."
        : " Current class: " + selectedName + ".");
    return true;
}

std::vector<int> unlockedSkillIds(const Character& player) {
    std::vector<int> ids;
    for (const SkillNode* node : player.getSkillTree().getAllNodes()) {
        if (node->unlocked) ids.push_back(node->skillId);
    }
    return ids;
}

void updateMessage(GameController& game, GameProgress progress, std::string& message,
                   Clock::time_point& transitionEndsAt) {
    if (progress == GameProgress::FIGHT_WON) {
        message = winMessage(game.getGauntlet());
        transitionEndsAt = Clock::time_point{};
    } else if (progress == GameProgress::FIGHT_RESTARTED) {
        message = "Defeated. Rematching this fight...";
        transitionEndsAt = Clock::time_point{};
    } else if (progress == GameProgress::RUN_COMPLETE) {
        message = "You cleared all eight fights! Close the window to exit.";
    } else if (progress == GameProgress::BATTLE_WIN_PENDING ||
               progress == GameProgress::BATTLE_LOSS_PENDING) {
        message = latestMessage(game, "Battle finished. Press Space to view the result.");
        transitionEndsAt = Clock::time_point{};
    } else if (progress == GameProgress::PLAYER_ACTION_RESOLVED) {
        message = latestMessage(game, "Your action is complete.");
        transitionEndsAt = Clock::now() + std::chrono::milliseconds(2800);
    } else if (progress == GameProgress::ENEMY_TURN_PENDING) {
        message = latestMessage(game, "The next action is coming up...");
        transitionEndsAt = Clock::now() + std::chrono::milliseconds(2400);
    } else if (progress == GameProgress::ENEMY_ACTION_RESOLVED) {
        message = latestMessage(game, "Enemy action complete.");
        transitionEndsAt = Clock::now() + std::chrono::milliseconds(2800);
    } else {
        message = latestMessage(game, "Your turn.");
        transitionEndsAt = Clock::time_point{};
    }
}
}

int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    BattleRenderer renderer(800, 600);

    while (renderer.isWindowOpen()) {
        SaveData save;
        const bool hasSavedGame = readSave(save);
        const FrontendChoice choice = renderer.showMainMenu(hasSavedGame);
        if (choice == FrontendChoice::EXIT || !renderer.isWindowOpen()) break;

        const int classId = choice == FrontendChoice::LOAD_GAME
            ? save.classId : classIdForChoice(choice);
        std::unique_ptr<Character> player = makeCharacter(classId);
        if (!player) continue;

        GameController game(std::move(player));
        if (choice == FrontendChoice::LOAD_GAME &&
            !game.getGauntlet().restoreRunState(save.fightNumber, save.skillPoints,
                save.unlockedSkillIds, std::move(save.inventory))) continue;
        const bool initialSaveOk = writeSave(game);

        const int startingFight = game.getGauntlet().getCurrentFightNumber();
        std::string mapPrompt = choice == FrontendChoice::LOAD_GAME
            ? "Saved run loaded. Confirm to enter fight " + std::to_string(startingFight) + "."
            : "New run ready. Confirm to enter fight 1.";
        mapPrompt += initialSaveOk ? "  Checkpoint saved." : "  Checkpoint save failed.";
        bool mapOpen = true;
        bool returnToMenu = false;
    std::string message = initialSaveOk ? "Checkpoint saved. Starting the gauntlet..."
                                        : "Save failed. Check the game folder permissions.";
    Clock::time_point transitionEndsAt{};
        GameProgress progress = GameProgress::PLAYER_TURN;
    bool skillMenuOpen = false;
    bool inventoryOpen = false;
    bool skillTreeOpen = false;
    bool itemMenuOpen = false;
    bool tutorialOpen = choice != FrontendChoice::LOAD_GAME;
    bool guidedBattle = choice != FrontendChoice::LOAD_GAME;
    int tutorialStep = 0;
    auto tutorialPrompt = [&]() {
        switch (tutorialStep) {
            case 0: return std::string("TUTORIAL 1/4: Press 1 to attack. The speed strip shows who acts first.");
            case 1: return std::string("TUTORIAL 2/4: Press 2, then choose an unlocked skill to use mana.");
            case 2: return std::string("TUTORIAL 3/4: Press 3 to preview potion healing before you spend a turn.");
            default: return std::string("TUTORIAL 4/4: Press 4 to defend against the next incoming hit.");
        }
    };

    while (renderer.isWindowOpen()) {
            if (tutorialOpen) {
                const BattleInput tutorialInput = renderer.pollGameInput(false, false, false);
                if (tutorialInput.type == BattleInputType::CONTINUE ||
                    tutorialInput.type == BattleInputType::CLOSE_OVERLAY) {
                    tutorialOpen = false;
                    continue;
                }
                renderer.renderTutorial();
                continue;
            }
            if (mapOpen) {
                const BattleInput mapInput = renderer.pollGameInput(false, false, false);
                if (mapInput.type == BattleInputType::CONTINUE) {
                    mapOpen = false;
                    if (game.getGauntlet().isRunComplete()) {
                        returnToMenu = true;
                        break;
                    }
                    progress = game.beginTurnStep();
                    updateMessage(game, progress, message, transitionEndsAt);
                    continue;
                }
                renderer.renderGauntletMap(game, mapPrompt);
                continue;
            }

        const BattleInput input = renderer.pollGameInput(skillMenuOpen, inventoryOpen, skillTreeOpen,
            &game.getGauntlet().getPlayerSkillTree(), itemMenuOpen);
        const bool showingTransition = progress == GameProgress::FIGHT_WON ||
                                       progress == GameProgress::FIGHT_RESTARTED;
        if (showingTransition || progress == GameProgress::RUN_COMPLETE) {
            renderer.stopBattleBgm();
        }

        if (progress == GameProgress::RUN_COMPLETE) {
            message = "You cleared all eight fights! Close the window to exit.";
        } else if ((progress == GameProgress::BATTLE_WIN_PENDING ||
                    progress == GameProgress::BATTLE_LOSS_PENDING) &&
                   input.type == BattleInputType::CONTINUE) {
            progress = game.resolvePendingBattleOutcome();
            const bool saveOk = writeSave(game);
            updateMessage(game, progress, message, transitionEndsAt);
            message += saveOk ? "  Checkpoint saved." : "  Checkpoint save failed.";
            if (progress == GameProgress::RUN_COMPLETE) {
                mapPrompt = "You cleared all eight fights. Celebrate your victory!";
                mapOpen = true;
            }
        } else if (!showingTransition && Clock::now() >= transitionEndsAt &&
                   (progress == GameProgress::PLAYER_ACTION_RESOLVED ||
                    progress == GameProgress::ENEMY_TURN_PENDING ||
                    progress == GameProgress::ENEMY_ACTION_RESOLVED)) {
            if (progress == GameProgress::ENEMY_ACTION_RESOLVED) {
                progress = game.beginTurnStep();
            } else if (progress == GameProgress::PLAYER_ACTION_RESOLVED ||
                       progress == GameProgress::ENEMY_TURN_PENDING) {
                progress = game.processEnemyTurnStep();
            }
            updateMessage(game, progress, message, transitionEndsAt);
        }

        if (showingTransition) {
            if (progress == GameProgress::FIGHT_WON &&
                !game.getGauntlet().isRunComplete() &&
                chooseClassFromResult(game, input, message)) {
                // The selected class and earned rewards remain visible until Space is pressed.
                const bool saveOk = writeSave(game);
                message += saveOk ? " Checkpoint saved." : " Checkpoint save failed.";
            } else if (input.type == BattleInputType::CONTINUE) {
                if (progress == GameProgress::FIGHT_WON) {
                    const int clearedFight = game.getGauntlet().getCurrentFightNumber() - 1;
                    mapPrompt = game.getGauntlet().isRunComplete()
                        ? "All eight fights cleared! Confirm to return to the main menu."
                        : "Fight " + std::to_string(clearedFight) +
                            " cleared. Confirm to continue to fight " +
                            std::to_string(game.getGauntlet().getCurrentFightNumber()) + ".";
                } else {
                    const int retryFight = game.getGauntlet().getCurrentFightNumber();
                    mapPrompt = "Fight " + std::to_string(retryFight) +
                        " lost. Confirm to retry fight " + std::to_string(retryFight) + ".";
                }
                mapOpen = true;
            }
        }

        if (progress == GameProgress::PLAYER_TURN) {
            if (inventoryOpen || skillTreeOpen || itemMenuOpen) {
                if (input.type == BattleInputType::CLOSE_OVERLAY) {
                    inventoryOpen = false;
                    skillTreeOpen = false;
                    itemMenuOpen = false;
                    message = "Choose an action.";
                } else if (itemMenuOpen && input.type == BattleInputType::USE_POTION) {
                    itemMenuOpen = false;
                    const Battle* currentBattle = game.getCurrentBattle();
                    if (currentBattle && currentBattle->getPotionsRemaining() > 0) {
                        progress = game.submitPlayerActionStep(PlayerAction::ITEM, input.value);
                        updateMessage(game, progress, message, transitionEndsAt);
                        if (guidedBattle) ++tutorialStep;
                    } else {
                        message = "No items remain. Choose another action.";
                    }
                } else if (skillTreeOpen && input.type == BattleInputType::UNLOCK_SKILL) {
                    const std::vector<SkillNode*> nodes =
                        game.getGauntlet().getPlayerSkillTree().getAllNodes();
                    const std::size_t index = static_cast<std::size_t>(input.value - 1);
                    if (index < nodes.size() &&
                        game.getGauntlet().unlockPlayerSkill(nodes[index]->skillId)) {
                        message = "Unlocked " + nodes[index]->skillName + ".";
                        message += writeSave(game) ? " Checkpoint saved." : " Checkpoint save failed.";
                    } else {
                        message = "Cannot unlock that skill yet.";
                    }
                }
            } else if (guidedBattle && input.type == BattleInputType::CLOSE_OVERLAY) {
                guidedBattle = false;
                message = "First-battle tutorial dismissed.";
            } else if (skillMenuOpen) {
                if (input.type == BattleInputType::CANCEL_SKILL_MENU) {
                    skillMenuOpen = false;
                    message = "Choose an action.";
                } else if (input.type == BattleInputType::SKILL_SLOT) {
                    const std::vector<int> skillIds = unlockedSkillIds(*game.getGauntlet().getPlayer());
                    const std::size_t slot = static_cast<std::size_t>(input.value - 1);
                    if (slot < skillIds.size()) {
                        skillMenuOpen = false;
                        progress = game.submitPlayerActionStep(PlayerAction::SKILL, skillIds[slot]);
                        updateMessage(game, progress, message, transitionEndsAt);
                        if (guidedBattle) ++tutorialStep;
                    } else {
                        message = "That skill slot is empty.";
                    }
                }
            } else {
                switch (input.type) {
                    case BattleInputType::ATTACK:
                        progress = game.submitPlayerActionStep(PlayerAction::ATTACK);
                        updateMessage(game, progress, message, transitionEndsAt);
                        if (guidedBattle) ++tutorialStep;
                        break;
                    case BattleInputType::OPEN_SKILL_MENU:
                        skillMenuOpen = true;
                        message = "Choose an unlocked skill.";
                        break;
                    case BattleInputType::OPEN_INVENTORY:
                        inventoryOpen = true;
                        message = "Current inventory and optimized loadout.";
                        break;
                    case BattleInputType::OPEN_SKILL_TREE:
                        skillTreeOpen = true;
                        message = "Spend points to unlock skills.";
                        break;
                    case BattleInputType::ITEM:
                        itemMenuOpen = true;
                        message = "Review the potion effect and confirm before spending a turn.";
                        break;
                    case BattleInputType::USE_POTION:
                        itemMenuOpen = false;
                        progress = game.submitPlayerActionStep(PlayerAction::ITEM);
                        updateMessage(game, progress, message, transitionEndsAt);
                        break;
                    case BattleInputType::DEFEND:
                        progress = game.submitPlayerActionStep(PlayerAction::DEFEND);
                        updateMessage(game, progress, message, transitionEndsAt);
                        if (guidedBattle) ++tutorialStep;
                        break;
                    default: break;
                }
            }
        }

        if (progress != GameProgress::PLAYER_TURN) {
            skillMenuOpen = false;
            inventoryOpen = false;
            skillTreeOpen = false;
            itemMenuOpen = false;
        }
        if (guidedBattle && progress == GameProgress::PLAYER_TURN &&
            input.type == BattleInputType::NONE && !skillMenuOpen && !inventoryOpen &&
            !skillTreeOpen && !itemMenuOpen) {
            if (tutorialStep >= 4) {
                message = "Tutorial complete. Gear, Trie search, and Bloom notes are available in the overlays.";
                guidedBattle = false;
            } else {
                message = tutorialPrompt();
            }
        }
        if (mapOpen) {
            renderer.renderGauntletMap(game, mapPrompt);
            continue;
        }
        renderer.render(game, message, skillMenuOpen, inventoryOpen, skillTreeOpen,
                        progress == GameProgress::FIGHT_WON,
                        progress == GameProgress::FIGHT_RESTARTED, itemMenuOpen);
    }
        if (returnToMenu && renderer.isWindowOpen()) continue;
    }

    return 0;
}
