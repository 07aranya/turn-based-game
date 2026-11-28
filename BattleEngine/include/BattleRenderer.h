#ifndef BATTLE_RENDERER_H
#define BATTLE_RENDERER_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <SFML/System/Clock.hpp>
#include <array>
#include <memory>
#include <map>
#include <string>
#include <vector>
#include "Battle.h"
#include "SkillTree.h"
#include "AVLTree.h"
#include "BranchingMap.h"
#include "ParticleSystem.h"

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
    int value = 0; // one-based skill-menu slot for SKILL_SLOT or item index for USE_POTION
};

struct FloatingText {
    std::string text;
    float x = 0.f;
    float y = 0.f;
    sf::Color color;
    float elapsed = 0.f;
    float duration = 0.9f;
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
    sf::SoundBuffer healSoundBuffer;
    sf::SoundBuffer skillSoundBuffer;
    sf::SoundBuffer battleBgmBuffer;
    std::unique_ptr<sf::Sound> hitSound;
    std::unique_ptr<sf::Sound> victorySound;
    std::unique_ptr<sf::Sound> defeatSound;
    std::unique_ptr<sf::Sound> healSound;
    std::unique_ptr<sf::Sound> skillSound;
    std::unique_ptr<sf::Sound> battleBgm;

    sf::Clock playerHitClock;
    sf::Clock enemyHitClock;
    sf::Clock messageClock;
    sf::Clock playerAttackClock;
    sf::Clock enemyAttackClock;
    sf::Clock deltaClock;
    sf::Clock globalClock;  // for idle bobbing & continuous effects

    std::string displayedMessage;
    Character* observedPlayer = nullptr;
    Character* observedEnemy = nullptr;
    int lastObservedPlayerHp = -1;
    int lastObservedEnemyHp = -1;
    int lastResultSound = 0;
    bool playerHitAnimating = false;
    bool enemyHitAnimating = false;
    bool playerAttacking = false;
    bool enemyAttacking = false;
    std::string skillSearchQuery;

    // Smooth HP / Mana interpolation
    float playerDisplayHp = -1.f;
    float enemyDisplayHp = -1.f;
    float playerDisplayMana = -1.f;
    float enemyDisplayMana = -1.f;

    // Floating combat numbers
    std::vector<FloatingText> floatingTexts;

    // ═══════════════════════════════════════════════════════════════════
    //  VISUAL OVERHAUL - Particle & VFX systems
    // ═══════════════════════════════════════════════════════════════════
    ParticleSystem combatParticles;    // spell VFX, hit sparks, auras
    ParticleSystem ambientParticles;   // environment atmosphere
    int currentFloor = 1;             // drives arena theme & ambient particles

    // Screen shake (trauma-based)
    float screenTrauma = 0.f;          // 0-1, decays over time

    // Boss detection cached per battle
    bool currentEnemyIsBoss = false;
    bool currentEnemyIsMiniBoss = false;

    // Momentum Surge detection
    bool lastMomentumState = false;

    // Player death dissolve
    bool playerDissolving = false;
    bool enemyDissolving = false;
    float playerDissolveTimer = 0.f;
    float enemyDissolveTimer = 0.f;
    static constexpr float DISSOLVE_DURATION = 1.2f;

    // Vignette
    float vignetteAlpha = 0.f;

    // Sprite textures, keyed by class type.
    std::map<ClassType, sf::Texture> frontTextures;  // enemy view
    std::map<ClassType, sf::Texture> backTextures;   // player view
    std::map<ClassType, sf::Texture> attackTextures; // attack sprite view
    std::array<sf::Texture, 4> backgroundLayers;
    bool backgroundLayersLoaded = false;
    sf::Texture mainMenuBackground;
    bool mainMenuBackgroundLoaded = false;
    sf::Texture gauntletMapBackground;
    bool gauntletMapBackgroundLoaded = false;
    bool showDagTacticalMap = false;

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
    void drawBranchingMapGraph(const GameController& game);
    void drawClassEmblem(ClassType type, float x, float y, float size);
    void drawClassPortrait(ClassType type, float x, float y, float size);
    void initializeSounds();
    void playHitSound();
    void playResultSound(bool playerWon);
    void playHealSound();
    void playSkillSound();
    std::string getSpriteFilename(ClassType type, bool backView) const;
    std::string getAttackSpriteFilename(ClassType type) const;

    void spawnFloatingText(const std::string& text, float x, float y,
                           sf::Color color, float duration = 0.9f);
    void updateAndDrawFloatingTexts(float dt);

    void drawBackground();
    void drawBattlePedestal(float cx, float cy, float rx, float ry, bool isPlayer, bool isActive);
    void drawCharacterPanel(Character* character, float x, float y, bool isPlayer,
                            bool hitFlash = false, float shakeOffset = 0.f,
                            bool isAttacking = false, float attackProgress = 0.f,
                            float idleBob = 0.f, bool dissolving = false,
                            float dissolveProgress = 0.f, bool isActive = false);
    void drawHealthBar(float x, float y, float currentHp, float displayHp, int maxHp);
    void drawManaBar(float x, float y, float currentMana, float displayMana, int maxMana);
    void drawBossHealthBar(Character* boss, float displayHp, const std::string& phaseName);
    void drawStatusBadges(Character* character, float x, float y, bool isPlayer);
    void drawLowHpVignette();
    void drawAmbientParticles(float dt);
    void emitSpellVFX(ClassType attackerClass, bool isPlayer, int damage);
    void emitHealVFX(bool isPlayer, int amount);
    void emitHitSparks(float x, float y, int damage);
    void emitMomentumAura(float dt);
    void emitBossAura(float x, float y, float dt);
    void emitDissolveParticles(float x, float y);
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

    void setCurrentFloor(int floor) { currentFloor = std::clamp(floor, 1, 8); }
    void startBattleBgm();
    void stopBattleBgm();
};

#endif // BATTLE_RENDERER_H
