#ifndef BATTLE_RENDERER_H
#define BATTLE_RENDERER_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <SFML/System/Clock.hpp>
#include <array>
#include <memory>
#include <map>
#include <string>
#include "Battle.h"
#include "SkillTree.h"

class GameController;
struct FightSummary;

enum class BattleInputType {
    NONE,
    ATTACK,
    OPEN_SKILL_MENU,
    OPEN_INVENTORY,
    USE_POTION,
    OPEN_SKILL_TREE,
    SKILL_SLOT,
    UNLOCK_SKILL,
    CANCEL_SKILL_MENU,
    CLOSE_OVERLAY,
    ITEM,
    DEFEND,
    CONTINUE
};

enum class FrontendChoice {
    EXIT = -1,
    NEW_SAMURAI,
    NEW_PSYCHIC,
    NEW_ARCHER,
    NEW_HEALER,
    LOAD_GAME
};

struct BattleInput {
    BattleInputType type = BattleInputType::NONE;
    int value = 0; // one-based skill-menu slot for SKILL_SLOT
};

// Pure rendering layer - reads Battle's state and draws it.
// Contains ZERO game logic - only drawing. Battle/Character/TurnManager
// know nothing about this class, per the architecture split established
// at the start of the project.
class BattleRenderer {
private:
    sf::RenderWindow window;
    sf::Vector2u layoutSize;
    bool fullscreenMode = false;
    sf::Font font;
    bool fontLoaded;
    sf::SoundBuffer hitSoundBuffer;
    sf::SoundBuffer victorySoundBuffer;
    sf::SoundBuffer defeatSoundBuffer;
    std::unique_ptr<sf::Sound> hitSound;
    std::unique_ptr<sf::Sound> victorySound;
    std::unique_ptr<sf::Sound> defeatSound;
    sf::Clock playerHitClock;
    sf::Clock enemyHitClock;
    sf::Clock messageClock;
    std::string displayedMessage;
    Character* observedPlayer = nullptr;
    Character* observedEnemy = nullptr;
    int lastObservedPlayerHp = -1;
    int lastObservedEnemyHp = -1;
    int lastResultSound = 0;
    bool playerHitAnimating = false;
    bool enemyHitAnimating = false;
    std::string skillSearchQuery;

    // Sprite textures, keyed by class type. Separate maps for the enemy-facing
    // ("front") sprite and the player-facing ("back") sprite, since Pokemon-style
    // battle screens show the player from behind and the enemy from the front.
    // If a texture fails to load, the corresponding entry is simply absent from
    // the map, and drawCharacterPanel() falls back to a colored rectangle -
    // this means dropping in sprite files later requires ZERO code changes.
    std::map<ClassType, sf::Texture> frontTextures; // enemy view
    std::map<ClassType, sf::Texture> backTextures;  // player view
    std::array<sf::Texture, 4> backgroundLayers;
    bool backgroundLayersLoaded = false;
    sf::Texture mainMenuBackground;
    bool mainMenuBackgroundLoaded = false;
    sf::Texture gauntletMapBackground;
    bool gauntletMapBackgroundLoaded = false;

    // Layout constants (Pokemon Fire Red/Leaf Green-style positions)
    static constexpr float ENEMY_BOX_X = 585.f;
    static constexpr float ENEMY_BOX_Y = 135.f;
    static constexpr float PLAYER_BOX_X = 62.f;
    static constexpr float PLAYER_BOX_Y = 185.f;
    static constexpr float BAR_WIDTH = 175.f;
    static constexpr float BAR_HEIGHT = 15.f;
    static constexpr float SPRITE_SIZE = 150.f; // sprites are scaled to fit this box size

    void loadClassTextures();
    void loadBackgroundTextures();
    void toggleFullscreen();
    void updateViewport();
    void drawMenuBackground();
    void drawMenuText(const std::string& text, unsigned int size, float x, float y,
                      sf::Color color = sf::Color(245, 225, 183));
    void drawMenuButton(const std::string& label, sf::FloatRect bounds, bool selected);
    void drawClassEmblem(ClassType type, float x, float y, float size);
    void drawClassPortrait(ClassType type, float x, float y, float size);
    void initializeSounds();
    void playHitSound();
    void playResultSound(bool playerWon);
    std::string getSpriteFilename(ClassType type, bool backView) const;

    void drawBackground();
    void drawCharacterPanel(Character* character, float x, float y, bool isPlayer,
                            bool hitFlash = false, float shakeOffset = 0.f);
    void drawHealthBar(float x, float y, int currentHp, int maxHp);
    void drawManaBar(float x, float y, int currentMana, int maxMana);
    void renderBattle(const Battle& battle, const std::string& messageText,
                      const std::string& statusText, bool skillMenuOpen = false,
                      bool presentFrame = true, bool itemMenuOpen = false);
    void renderInventory(const GameController& game, const std::string& messageText);
    void renderResultScreen(const std::string& messageText, bool playerWon, bool canChangeClass,
                            const FightSummary& summary);
    void renderRunComplete(const std::string& messageText, const FightSummary& summary);

public:
    BattleRenderer(unsigned int width = 800, unsigned int height = 600);

    bool isWindowOpen() const;
    FrontendChoice showMainMenu(bool hasSavedGame);
    void renderGauntletMap(const GameController& game, const std::string& prompt);
    void renderTutorial();
    int pollActionKeyPress(); // 1-4 for action keys pressed this frame, 0 for none
    BattleInput pollGameInput(bool skillMenuOpen, bool inventoryOpen = false,
                              bool skillTreeOpen = false, const SkillTree* skillTree = nullptr,
                              bool itemMenuOpen = false);
    void render(const Battle& battle, const std::string& messageText);
    void render(const GameController& game, const std::string& messageText,
                bool skillMenuOpen = false, bool inventoryOpen = false,
                bool skillTreeOpen = false, bool showVictory = false,
                bool showDefeat = false, bool itemMenuOpen = false);
};

#endif // BATTLE_RENDERER_H
