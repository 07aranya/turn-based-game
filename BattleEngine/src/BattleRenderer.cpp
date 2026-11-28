#include "BattleRenderer.h"
#include "GameController.h"
#include "StatusEffect.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <set>
#include <sstream>
#include <vector>

namespace {
std::string signedBonus(int value) {
    return (value >= 0 ? "+" : "") + std::to_string(value);
}

bool makeTone(sf::SoundBuffer& buffer, float startFrequency, float endFrequency,
              unsigned int durationMs, float amplitude) {
    constexpr unsigned int sampleRate = 22050;
    const std::size_t sampleCount = static_cast<std::size_t>(sampleRate) * durationMs / 1000;
    std::vector<std::int16_t> samples(sampleCount);
    double phase = 0.0;
    for (std::size_t i = 0; i < sampleCount; ++i) {
        const float progress = static_cast<float>(i) / static_cast<float>(sampleCount);
        const float frequency = startFrequency + (endFrequency - startFrequency) * progress;
        phase += 6.283185307179586 * frequency / sampleRate;
        const float envelope = (1.f - progress) * (1.f - progress);
        samples[i] = static_cast<std::int16_t>(std::sin(phase) * amplitude * envelope * 32767.f);
    }
    return buffer.loadFromSamples(samples.data(), samples.size(), 1, sampleRate,
                                  {sf::SoundChannel::Mono});
}

bool makeChime(sf::SoundBuffer& buffer, const std::vector<float>& notes,
               unsigned int noteDurationMs, float amplitude) {
    constexpr unsigned int sampleRate = 22050;
    const std::size_t noteSamples = static_cast<std::size_t>(sampleRate) * noteDurationMs / 1000;
    const std::size_t totalSamples = noteSamples * notes.size();
    std::vector<std::int16_t> samples(totalSamples);
    for (std::size_t n = 0; n < notes.size(); ++n) {
        double phase = 0.0;
        const float freq = notes[n];
        for (std::size_t i = 0; i < noteSamples; ++i) {
            const float progress = static_cast<float>(i) / static_cast<float>(noteSamples);
            phase += 6.283185307179586 * freq / sampleRate;
            const float envelope = (1.f - progress);
            samples[n * noteSamples + i] = static_cast<std::int16_t>(std::sin(phase) * amplitude * envelope * 32767.f);
        }
    }
    return buffer.loadFromSamples(samples.data(), samples.size(), 1, sampleRate,
                                  {sf::SoundChannel::Mono});
}

bool makeBgmLoop(sf::SoundBuffer& buffer) {
    constexpr unsigned int sampleRate = 22050;
    constexpr float bpm = 125.f;
    constexpr float beatSec = 60.f / bpm;
    constexpr unsigned int totalBeats = 16;
    const std::size_t totalSamples = static_cast<std::size_t>(sampleRate * beatSec * totalBeats);
    std::vector<std::int16_t> samples(totalSamples, 0);

    const float bassNotes[16] = {
        110.f, 110.f, 130.81f, 110.f,
        146.83f, 110.f, 164.81f, 146.83f,
        110.f, 110.f, 130.81f, 110.f,
        196.f, 164.81f, 146.83f, 130.81f
    };

    const float melodyNotes[16] = {
        440.f, 523.25f, 587.33f, 659.25f,
        587.33f, 523.25f, 440.f, 392.f,
        440.f, 659.25f, 587.33f, 523.25f,
        587.33f, 523.25f, 440.f, 440.f
    };

    for (unsigned int b = 0; b < 16; ++b) {
        const std::size_t startSample = static_cast<std::size_t>(b * beatSec * sampleRate);
        const std::size_t beatSamples = static_cast<std::size_t>(beatSec * sampleRate);
        double bassPhase = 0.0;
        double melPhase = 0.0;
        for (std::size_t i = 0; i < beatSamples && (startSample + i) < totalSamples; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(beatSamples);
            bassPhase += 6.283185307179586 * bassNotes[b] / sampleRate;
            float bass = (std::sin(bassPhase) > 0.f ? 0.07f : -0.07f) * (1.f - t * 0.4f);

            melPhase += 6.283185307179586 * melodyNotes[b] / sampleRate;
            float mel = (std::asin(std::sin(melPhase)) * (2.f / 3.14159f)) * 0.05f * (1.f - t * 0.6f);

            float mix = bass + mel;
            samples[startSample + i] = static_cast<std::int16_t>(mix * 32767.f);
        }
    }
    return buffer.loadFromSamples(samples.data(), samples.size(), 1, sampleRate,
                                  {sf::SoundChannel::Mono});
}
}

BattleRenderer::BattleRenderer(unsigned int width, unsigned int height)
    : window(sf::VideoMode({width, height}), "Battle Engine"),
      layoutSize({width, height}),
      fullscreenMode(false),
      fontLoaded(false)
{
    // Crisp rendering: pixel-art font MUST NOT be blurred by linear interpolation!
    if (font.openFromFile("assets/fonts/PressStart2P.ttf")) {
        fontLoaded = true;
        font.setSmooth(false);
    } else {
        std::cout << "[BattleRenderer] Warning: could not load font at "
                     "assets/fonts/PressStart2P.ttf - text will not be drawn.\n";
    }

    loadClassTextures();
    loadBackgroundTextures();
    mainMenuBackgroundLoaded = mainMenuBackground.loadFromFile("assets/backgrounds/main_menu.png");
    if (mainMenuBackgroundLoaded) {
        mainMenuBackground.setSmooth(true);
        (void)mainMenuBackground.generateMipmap();
    }
    gauntletMapBackgroundLoaded = gauntletMapBackground.loadFromFile("assets/backgrounds/gauntlet_map.png");
    if (gauntletMapBackgroundLoaded) {
        gauntletMapBackground.setSmooth(true);
        (void)gauntletMapBackground.generateMipmap();
    }
    initializeSounds();
    window.setFramerateLimit(60);
    updateViewport();
}

void BattleRenderer::updateViewport() {
    const sf::Vector2u pixelSize = window.getSize();
    if (pixelSize.x == 0 || pixelSize.y == 0 || layoutSize.x == 0 || layoutSize.y == 0) return;

    sf::View view(sf::FloatRect({0.f, 0.f},
        {static_cast<float>(layoutSize.x), static_cast<float>(layoutSize.y)}));
    const float windowRatio = static_cast<float>(pixelSize.x) / static_cast<float>(pixelSize.y);
    const float layoutRatio = static_cast<float>(layoutSize.x) / static_cast<float>(layoutSize.y);
    sf::FloatRect viewport({0.f, 0.f}, {1.f, 1.f});
    if (windowRatio > layoutRatio) {
        viewport.size.x = layoutRatio / windowRatio;
        viewport.position.x = (1.f - viewport.size.x) / 2.f;
    } else {
        viewport.size.y = windowRatio / layoutRatio;
        viewport.position.y = (1.f - viewport.size.y) / 2.f;
    }
    view.setViewport(viewport);
    window.setView(view);
}

void BattleRenderer::toggleFullscreen() {
    if (fullscreenMode) {
        window.create(sf::VideoMode({layoutSize.x, layoutSize.y}), "Battle Engine", sf::State::Windowed);
        fullscreenMode = false;
    } else {
        const sf::VideoMode desktopMode = sf::VideoMode::getDesktopMode();
        if (!desktopMode.isValid()) return;
        window.create(desktopMode, "Battle Engine", sf::State::Fullscreen);
        fullscreenMode = true;
    }
    window.setFramerateLimit(60);
    updateViewport();
}

void BattleRenderer::initializeSounds() {
    if (makeTone(hitSoundBuffer, 210.f, 95.f, 110, 0.32f))
        hitSound = std::make_unique<sf::Sound>(hitSoundBuffer);
    if (makeTone(victorySoundBuffer, 520.f, 780.f, 260, 0.28f))
        victorySound = std::make_unique<sf::Sound>(victorySoundBuffer);
    if (makeTone(defeatSoundBuffer, 250.f, 115.f, 320, 0.3f))
        defeatSound = std::make_unique<sf::Sound>(defeatSoundBuffer);
    if (makeChime(healSoundBuffer, {440.f, 554.37f, 659.25f, 880.f}, 75, 0.25f))
        healSound = std::make_unique<sf::Sound>(healSoundBuffer);
    if (makeTone(skillSoundBuffer, 320.f, 640.f, 140, 0.25f))
        skillSound = std::make_unique<sf::Sound>(skillSoundBuffer);
    if (makeBgmLoop(battleBgmBuffer)) {
        battleBgm = std::make_unique<sf::Sound>(battleBgmBuffer);
        battleBgm->setLooping(true);
        battleBgm->setVolume(40.f);
    }
}

void BattleRenderer::playHitSound() {
    if (hitSound) {
        hitSound->stop();
        hitSound->play();
    }
}

void BattleRenderer::playResultSound(bool playerWon) {
    std::unique_ptr<sf::Sound>& sound = playerWon ? victorySound : defeatSound;
    if (sound) {
        sound->stop();
        sound->play();
    }
}

void BattleRenderer::playHealSound() {
    if (healSound) {
        healSound->stop();
        healSound->play();
    }
}

void BattleRenderer::playSkillSound() {
    if (skillSound) {
        skillSound->stop();
        skillSound->play();
    }
}

void BattleRenderer::startBattleBgm() {
    if (battleBgm && battleBgm->getStatus() != sf::Sound::Status::Playing) {
        battleBgm->play();
    }
}

void BattleRenderer::stopBattleBgm() {
    if (battleBgm && battleBgm->getStatus() == sf::Sound::Status::Playing) {
        battleBgm->stop();
    }
}

std::string BattleRenderer::getSpriteFilename(ClassType type, bool backView) const {
    std::string className;
    switch (type) {
        case ClassType::SAMURAI: className = "samurai"; break;
        case ClassType::PYSCHIC: className = "psychic"; break;
        case ClassType::ARCHER:  className = "archer";  break;
        case ClassType::HEALER:  className = "healer";  break;
    }
    std::string suffix = backView ? "_back.png" : "_front.png";
    return "assets/sprites/" + className + suffix;
}

std::string BattleRenderer::getAttackSpriteFilename(ClassType type) const {
    std::string className;
    switch (type) {
        case ClassType::SAMURAI: className = "samurai"; break;
        case ClassType::PYSCHIC: className = "psychic"; break;
        case ClassType::ARCHER:  className = "archer";  break;
        case ClassType::HEALER:  className = "healer";  break;
    }
    return "assets/sprites/" + className + "_attack.png";
}

void BattleRenderer::loadClassTextures() {
    ClassType allClasses[] = { ClassType::SAMURAI, ClassType::PYSCHIC, ClassType::ARCHER, ClassType::HEALER };

    for (ClassType type : allClasses) {
        sf::Texture frontTex;
        if (frontTex.loadFromFile(getSpriteFilename(type, false))) {
            frontTex.setSmooth(true);
            (void)frontTex.generateMipmap();
            frontTextures[type] = frontTex;
        }

        sf::Texture backTex;
        if (backTex.loadFromFile(getSpriteFilename(type, true))) {
            backTex.setSmooth(true);
            (void)backTex.generateMipmap();
            backTextures[type] = backTex;
        }

        sf::Texture attackTex;
        if (attackTex.loadFromFile(getAttackSpriteFilename(type))) {
            attackTex.setSmooth(true);
            (void)attackTex.generateMipmap();
            attackTextures[type] = attackTex;
        }
    }
}

void BattleRenderer::spawnFloatingText(const std::string& text, float x, float y,
                                       sf::Color color, float duration) {
    FloatingText ft;
    ft.text = text;
    ft.x = x;
    ft.y = y;
    ft.color = color;
    ft.elapsed = 0.f;
    ft.duration = duration;
    floatingTexts.push_back(ft);
}

void BattleRenderer::updateAndDrawFloatingTexts(float dt) {
    if (!fontLoaded) return;
    for (auto it = floatingTexts.begin(); it != floatingTexts.end(); ) {
        it->elapsed += dt;
        it->y -= 38.f * dt;
        if (it->elapsed >= it->duration) {
            it = floatingTexts.erase(it);
        } else {
            const float alphaRatio = 1.f - (it->elapsed / it->duration);
            sf::Color c = it->color;
            c.a = static_cast<std::uint8_t>(std::clamp(alphaRatio * 255.f, 0.f, 255.f));
            sf::Text text(font, it->text, 14);
            text.setPosition({it->x, it->y});
            text.setFillColor(c);
            text.setOutlineColor(sf::Color(0, 0, 0, c.a));
            text.setOutlineThickness(1.5f);
            window.draw(text);
            ++it;
        }
    }
}

void BattleRenderer::loadBackgroundTextures() {
    const std::array<std::string, 4> filenames = {
        "assets/backgrounds/background.png",
        "assets/backgrounds/background2.png",
        "assets/backgrounds/background3.png",
        "assets/backgrounds/background4.png"
    };
    backgroundLayersLoaded = true;
    for (std::size_t i = 0; i < filenames.size(); ++i) {
        if (backgroundLayers[i].loadFromFile(filenames[i])) {
            backgroundLayers[i].setSmooth(true);
            (void)backgroundLayers[i].generateMipmap();
        } else {
            backgroundLayersLoaded = false;
        }
    }
}

void BattleRenderer::drawMenuText(const std::string& value, unsigned int size,
                                  float x, float y, sf::Color color) {
    if (!fontLoaded) return;
    sf::Text text(font, value, size);
    text.setPosition({x, y});
    text.setFillColor(color);
    window.draw(text);
}

void BattleRenderer::drawMenuBackground() {
    const sf::Vector2u size = layoutSize;
    if (mainMenuBackgroundLoaded) {
        const sf::Vector2u textureSize = mainMenuBackground.getSize();
        const float scale = std::max(static_cast<float>(size.x) / textureSize.x,
                                     static_cast<float>(size.y) / textureSize.y);
        sf::Sprite background(mainMenuBackground);
        background.setScale({scale, scale});
        background.setPosition({(static_cast<float>(size.x) - textureSize.x * scale) / 2.f,
                                (static_cast<float>(size.y) - textureSize.y * scale) / 2.f});
        window.draw(background);
    } else {
        window.clear(sf::Color(35, 29, 24));
    }
    sf::RectangleShape shade({static_cast<float>(size.x), static_cast<float>(size.y)});
    shade.setFillColor(sf::Color(13, 12, 17, 115));
    window.draw(shade);
}

void BattleRenderer::drawMenuButton(const std::string& label, sf::FloatRect bounds, bool selected) {
    sf::RectangleShape button({bounds.size.x, bounds.size.y});
    button.setPosition({bounds.position.x, bounds.position.y});
    button.setFillColor(selected ? sf::Color(104, 70, 42, 245) : sf::Color(31, 27, 29, 228));
    button.setOutlineColor(selected ? sf::Color(246, 195, 106) : sf::Color(173, 137, 82));
    button.setOutlineThickness(selected ? 3.f : 1.5f);
    window.draw(button);
    drawMenuText(label, 17, bounds.position.x + 18.f, bounds.position.y + 15.f);
}

void BattleRenderer::drawClassEmblem(ClassType type, float x, float y, float size) {
    sf::Color color;
    switch (type) {
        case ClassType::SAMURAI: color = sf::Color(174, 80, 57); break;
        case ClassType::PYSCHIC: color = sf::Color(135, 91, 188); break;
        case ClassType::ARCHER: color = sf::Color(87, 144, 87); break;
        case ClassType::HEALER: color = sf::Color(195, 158, 79); break;
    }
    sf::CircleShape badge(size / 2.f);
    badge.setPosition({x, y});
    badge.setFillColor(sf::Color(26, 23, 26, 235));
    badge.setOutlineColor(color);
    badge.setOutlineThickness(3.f);
    window.draw(badge);
    sf::CircleShape mark(size * .16f);
    mark.setPosition({x + size * .34f, y + size * .34f});
    mark.setFillColor(color);
    window.draw(mark);
}

void BattleRenderer::drawClassPortrait(ClassType type, float x, float y, float size) {
    const auto back = backTextures.find(type);
    const auto front = frontTextures.find(type);
    if (back == backTextures.end() && front == frontTextures.end()) {
        drawClassEmblem(type, x, y, size);
        return;
    }
    const sf::Texture& texture = back != backTextures.end() ? back->second : front->second;
    const sf::Vector2u textureSize = texture.getSize();
    const float scale = size / static_cast<float>(std::max(textureSize.x, textureSize.y));
    sf::Sprite sprite(texture);
    sprite.setScale({scale, scale});
    sprite.setPosition({x, y});
    window.draw(sprite);
}

// ═══════════════════════════════════════════════════════════════════════════
//  VISUAL POLISH - Ground Pedestals & Shadows
// ═══════════════════════════════════════════════════════════════════════════

void BattleRenderer::drawBattlePedestal(float cx, float cy, float rx, float ry, bool isPlayer, bool isActive) {
    // 1. Soft atmospheric drop shadow beneath platform
    sf::CircleShape shadow(rx + 8.f);
    shadow.setScale({1.f, (ry + 2.f) / (rx + 8.f)});
    shadow.setOrigin({rx + 8.f, rx + 8.f});
    shadow.setPosition({cx, cy + 5.f});
    shadow.setFillColor(sf::Color(10, 12, 18, 150));
    window.draw(shadow);

    // 2. Active turn glowing energy ring
    if (isActive) {
        const float time = globalClock.getElapsedTime().asSeconds();
        const float pulse = (std::sin(time * 5.0f) + 1.f) * 0.5f;
        const float ringR = rx + 8.f + pulse * 4.f;

        sf::CircleShape turnRing(ringR);
        turnRing.setScale({1.f, (ry + 3.f) / ringR});
        turnRing.setOrigin({ringR, ringR});
        turnRing.setPosition({cx, cy + 2.f});
        const sf::Color glowCol = isPlayer ? sf::Color(80, 230, 255) : sf::Color(255, 215, 60);
        turnRing.setFillColor(sf::Color(glowCol.r, glowCol.g, glowCol.b, static_cast<std::uint8_t>(40 + pulse * 35)));
        turnRing.setOutlineColor(sf::Color(glowCol.r, glowCol.g, glowCol.b, static_cast<std::uint8_t>(160 + pulse * 85)));
        turnRing.setOutlineThickness(2.2f);
        window.draw(turnRing);

        // Overhead active fighter indicator chevron pointing down (▼)
        if (fontLoaded) {
            const float headY = cy - 165.f + std::sin(time * 6.f) * 4.f;
            sf::CircleShape chevron(7.f, 3); // downward triangle
            chevron.setOrigin({7.f, 7.f});
            chevron.setPosition({cx, headY});
            chevron.setRotation(sf::degrees(180.f));
            chevron.setFillColor(glowCol);
            chevron.setOutlineColor(sf::Color(0, 0, 0, 220));
            chevron.setOutlineThickness(1.2f);
            window.draw(chevron);
        }
    }

    // 3. Ancient Stone Dais 3D rim extrusion (lower base)
    sf::CircleShape daisBase(rx);
    daisBase.setScale({1.f, ry / rx});
    daisBase.setOrigin({rx, rx});
    daisBase.setPosition({cx, cy + 7.f});
    daisBase.setFillColor(sf::Color(32, 28, 38));
    daisBase.setOutlineColor(sf::Color(55, 48, 62));
    daisBase.setOutlineThickness(1.5f);
    window.draw(daisBase);

    // 4. Stepped inner bevel
    sf::CircleShape daisMid(rx * 0.98f);
    daisMid.setScale({1.f, (ry * 0.98f) / (rx * 0.98f)});
    daisMid.setOrigin({rx * 0.98f, rx * 0.98f});
    daisMid.setPosition({cx, cy + 3.f});
    daisMid.setFillColor(sf::Color(48, 42, 54));
    window.draw(daisMid);

    // 5. Top Stone Floor Surface
    sf::CircleShape daisTop(rx * 0.95f);
    daisTop.setScale({1.f, (ry * 0.95f) / (rx * 0.95f)});
    daisTop.setOrigin({rx * 0.95f, rx * 0.95f});
    daisTop.setPosition({cx, cy});
    daisTop.setFillColor(sf::Color(68, 62, 75));
    daisTop.setOutlineColor(sf::Color(105, 96, 115));
    daisTop.setOutlineThickness(1.2f);
    window.draw(daisTop);

    // 6. Top Surface Inner Rune Ring
    sf::CircleShape innerRing(rx * 0.72f);
    innerRing.setScale({1.f, (ry * 0.72f) / (rx * 0.72f)});
    innerRing.setOrigin({rx * 0.72f, rx * 0.72f});
    innerRing.setPosition({cx, cy});
    innerRing.setFillColor(sf::Color::Transparent);
    innerRing.setOutlineColor(sf::Color(90, 82, 100, 160));
    innerRing.setOutlineThickness(1.f);
    window.draw(innerRing);
}

// ═══════════════════════════════════════════════════════════════════════════
//  VISUAL OVERHAUL - Spells, Sparks, Auras & Dissolves
// ═══════════════════════════════════════════════════════════════════════════

void BattleRenderer::emitHitSparks(float x, float y, int damage) {
    EmitterConfig cfg;
    cfg.origin = {x, y};
    cfg.shape = EmitterShape::POINT;
    cfg.count = std::clamp(damage / 2 + 8, 10, 36);
    cfg.speedMin = 60.f;
    cfg.speedMax = 220.f;
    cfg.angleMin = 0.f;
    cfg.angleMax = 360.f;
    cfg.lifetimeMin = 0.2f;
    cfg.lifetimeMax = 0.55f;
    cfg.sizeStartMin = 3.f;
    cfg.sizeStartMax = 6.f;
    cfg.sizeEnd = 0.5f;
    cfg.colorStart = sf::Color(255, 240, 150, 255);
    cfg.colorEnd = sf::Color(255, 70, 20, 0);
    cfg.gravityMin = 180.f;
    cfg.gravityMax = 350.f;
    cfg.dragMin = 1.2f;
    cfg.dragMax = 2.4f;
    cfg.additive = true;
    combatParticles.emit(cfg);
}

void BattleRenderer::emitSpellVFX(ClassType attackerClass, bool isPlayer, int damage) {
    const float targetX = isPlayer ? (ENEMY_BOX_X + 75.f) : (PLAYER_BOX_X + 75.f);
    const float targetY = isPlayer ? (ENEMY_BOX_Y + 75.f) : (PLAYER_BOX_Y + 75.f);
    const float sourceX = isPlayer ? (PLAYER_BOX_X + 75.f) : (ENEMY_BOX_X + 75.f);
    const float sourceY = isPlayer ? (PLAYER_BOX_Y + 75.f) : (ENEMY_BOX_Y + 75.f);

    switch (attackerClass) {
        case ClassType::SAMURAI: {
            EmitterConfig slash;
            slash.origin = {targetX - 45.f, targetY - 45.f};
            slash.shape = EmitterShape::LINE;
            slash.lineEnd = {targetX + 45.f, targetY + 45.f};
            slash.count = 28;
            slash.speedMin = 40.f;
            slash.speedMax = 120.f;
            slash.angleMin = 210.f;
            slash.angleMax = 250.f;
            slash.lifetimeMin = 0.25f;
            slash.lifetimeMax = 0.5f;
            slash.sizeStartMin = 4.f;
            slash.sizeStartMax = 7.f;
            slash.sizeEnd = 0.8f;
            slash.colorStart = sf::Color(180, 230, 255, 255);
            slash.colorEnd = sf::Color(70, 140, 255, 0);
            slash.additive = true;
            combatParticles.emit(slash);

            EmitterConfig slash2 = slash;
            slash2.origin = {targetX + 45.f, targetY - 45.f};
            slash2.lineEnd = {targetX - 45.f, targetY + 45.f};
            slash2.angleMin = 120.f;
            slash2.angleMax = 160.f;
            slash2.colorStart = sf::Color(255, 255, 255, 255);
            slash2.colorEnd = sf::Color(120, 200, 255, 0);
            combatParticles.emit(slash2);
            break;
        }

        case ClassType::PYSCHIC: {
            EmitterConfig shockwave;
            shockwave.origin = {targetX, targetY};
            shockwave.shape = EmitterShape::CIRCLE;
            shockwave.radius = 12.f;
            shockwave.count = 32;
            shockwave.speedMin = 80.f;
            shockwave.speedMax = 200.f;
            shockwave.angleMin = 0.f;
            shockwave.angleMax = 360.f;
            shockwave.lifetimeMin = 0.35f;
            shockwave.lifetimeMax = 0.65f;
            shockwave.sizeStartMin = 5.f;
            shockwave.sizeStartMax = 9.f;
            shockwave.sizeEnd = 1.f;
            shockwave.colorStart = sf::Color(230, 130, 255, 255);
            shockwave.colorEnd = sf::Color(110, 30, 220, 0);
            shockwave.dragMin = 1.0f;
            shockwave.dragMax = 1.8f;
            shockwave.rotSpeedMin = -8.f;
            shockwave.rotSpeedMax = 8.f;
            shockwave.additive = true;
            combatParticles.emit(shockwave);

            EmitterConfig vortex = shockwave;
            vortex.radius = 65.f;
            vortex.count = 20;
            vortex.speedMin = -90.f;
            vortex.speedMax = -40.f;
            vortex.colorStart = sf::Color(255, 200, 255, 255);
            vortex.colorEnd = sf::Color(170, 70, 240, 0);
            combatParticles.emit(vortex);
            break;
        }

        case ClassType::ARCHER: {
            EmitterConfig arrowTrail;
            arrowTrail.origin = {sourceX, sourceY};
            arrowTrail.shape = EmitterShape::LINE;
            arrowTrail.lineEnd = {targetX, targetY};
            arrowTrail.count = 30;
            arrowTrail.speedMin = 15.f;
            arrowTrail.speedMax = 50.f;
            arrowTrail.angleMin = 0.f;
            arrowTrail.angleMax = 360.f;
            arrowTrail.lifetimeMin = 0.2f;
            arrowTrail.lifetimeMax = 0.45f;
            arrowTrail.sizeStartMin = 3.f;
            arrowTrail.sizeStartMax = 5.5f;
            arrowTrail.sizeEnd = 0.4f;
            arrowTrail.colorStart = sf::Color(140, 255, 160, 255);
            arrowTrail.colorEnd = sf::Color(30, 160, 60, 0);
            arrowTrail.additive = true;
            combatParticles.emit(arrowTrail);

            EmitterConfig splinter;
            splinter.origin = {targetX, targetY};
            splinter.shape = EmitterShape::POINT;
            splinter.count = 18;
            splinter.speedMin = 70.f;
            splinter.speedMax = 180.f;
            splinter.angleMin = isPlayer ? 140.f : 320.f;
            splinter.angleMax = isPlayer ? 220.f : 40.f;
            splinter.lifetimeMin = 0.25f;
            splinter.lifetimeMax = 0.5f;
            splinter.sizeStartMin = 2.5f;
            splinter.sizeStartMax = 5.f;
            splinter.sizeEnd = 0.5f;
            splinter.colorStart = sf::Color(255, 240, 120, 255);
            splinter.colorEnd = sf::Color(100, 180, 50, 0);
            splinter.gravityMin = 150.f;
            splinter.gravityMax = 260.f;
            splinter.additive = true;
            combatParticles.emit(splinter);
            break;
        }

        case ClassType::HEALER: {
            EmitterConfig column;
            column.origin = {targetX, targetY + 50.f};
            column.shape = EmitterShape::CIRCLE;
            column.radius = 35.f;
            column.count = 28;
            column.speedMin = 80.f;
            column.speedMax = 200.f;
            column.angleMin = 260.f;
            column.angleMax = 280.f;
            column.lifetimeMin = 0.4f;
            column.lifetimeMax = 0.8f;
            column.sizeStartMin = 4.f;
            column.sizeStartMax = 8.f;
            column.sizeEnd = 1.f;
            column.colorStart = sf::Color(255, 235, 140, 255);
            column.colorEnd = sf::Color(255, 170, 40, 0);
            column.additive = true;
            combatParticles.emit(column);
            break;
        }
    }
}

void BattleRenderer::emitHealVFX(bool isPlayer, int amount) {
    const float x = isPlayer ? (PLAYER_BOX_X + 75.f) : (ENEMY_BOX_X + 75.f);
    const float y = isPlayer ? (PLAYER_BOX_Y + 75.f) : (ENEMY_BOX_Y + 75.f);

    EmitterConfig heal;
    heal.origin = {x, y + 40.f};
    heal.shape = EmitterShape::CIRCLE;
    heal.radius = 45.f;
    heal.count = std::clamp(amount / 2 + 12, 14, 34);
    heal.speedMin = 50.f;
    heal.speedMax = 140.f;
    heal.angleMin = 250.f;
    heal.angleMax = 290.f;
    heal.lifetimeMin = 0.5f;
    heal.lifetimeMax = 0.95f;
    heal.sizeStartMin = 4.f;
    heal.sizeStartMax = 8.f;
    heal.sizeEnd = 1.f;
    heal.colorStart = sf::Color(130, 255, 170, 255);
    heal.colorEnd = sf::Color(40, 200, 90, 0);
    heal.rotSpeedMin = -4.f;
    heal.rotSpeedMax = 4.f;
    heal.additive = true;
    combatParticles.emit(heal);

    EmitterConfig sparkle = heal;
    sparkle.count = 16;
    sparkle.speedMin = 30.f;
    sparkle.speedMax = 90.f;
    sparkle.colorStart = sf::Color(255, 245, 160, 255);
    sparkle.colorEnd = sf::Color(255, 210, 50, 0);
    sparkle.sizeStartMin = 3.f;
    sparkle.sizeStartMax = 5.f;
    combatParticles.emit(sparkle);
}

void BattleRenderer::emitMomentumAura(float dt) {
    EmitterConfig aura;
    aura.origin = {PLAYER_BOX_X + 75.f, PLAYER_BOX_Y + 75.f};
    aura.shape = EmitterShape::CIRCLE;
    aura.radius = 58.f;
    aura.speedMin = 35.f;
    aura.speedMax = 95.f;
    aura.angleMin = 0.f;
    aura.angleMax = 360.f;
    aura.lifetimeMin = 0.3f;
    aura.lifetimeMax = 0.6f;
    aura.sizeStartMin = 3.5f;
    aura.sizeStartMax = 6.5f;
    aura.sizeEnd = 0.8f;
    aura.colorStart = sf::Color(100, 240, 255, 220);
    aura.colorEnd = sf::Color(255, 180, 50, 0);
    aura.rotSpeedMin = -6.f;
    aura.rotSpeedMax = 6.f;
    aura.additive = true;
    combatParticles.emitContinuous(aura, 24.f, dt);
}

void BattleRenderer::emitBossAura(float x, float y, float dt) {
    EmitterConfig bossAura;
    bossAura.origin = {x + 85.f, y + 85.f};
    bossAura.shape = EmitterShape::CIRCLE;
    bossAura.radius = 70.f;
    bossAura.speedMin = 30.f;
    bossAura.speedMax = 80.f;
    bossAura.angleMin = 0.f;
    bossAura.angleMax = 360.f;
    bossAura.lifetimeMin = 0.45f;
    bossAura.lifetimeMax = 0.85f;
    bossAura.sizeStartMin = 5.f;
    bossAura.sizeStartMax = 9.f;
    bossAura.sizeEnd = 1.f;
    bossAura.colorStart = sf::Color(180, 45, 120, 210);
    bossAura.colorEnd = sf::Color(55, 10, 65, 0);
    bossAura.rotSpeedMin = -3.f;
    bossAura.rotSpeedMax = 3.f;
    bossAura.additive = true;
    combatParticles.emitContinuous(bossAura, 22.f, dt);
}

void BattleRenderer::emitDissolveParticles(float x, float y) {
    EmitterConfig dis;
    dis.origin = {x + 75.f, y + 75.f};
    dis.shape = EmitterShape::CIRCLE;
    dis.radius = 55.f;
    dis.count = 35;
    dis.speedMin = 40.f;
    dis.speedMax = 120.f;
    dis.angleMin = 240.f;
    dis.angleMax = 300.f;
    dis.lifetimeMin = 0.6f;
    dis.lifetimeMax = 1.2f;
    dis.sizeStartMin = 4.f;
    dis.sizeStartMax = 8.f;
    dis.sizeEnd = 0.5f;
    dis.colorStart = sf::Color(255, 255, 240, 240);
    dis.colorEnd = sf::Color(180, 200, 255, 0);
    dis.additive = true;
    combatParticles.emit(dis);
}

void BattleRenderer::drawAmbientParticles(float dt) {
    EmitterConfig amb;
    amb.shape = EmitterShape::POINT;
    const float w = static_cast<float>(layoutSize.x);
    const float h = static_cast<float>(layoutSize.y);

    if (currentFloor <= 3) {
        amb.origin = {static_cast<float>(std::rand() % static_cast<int>(w)), -10.f};
        amb.speedMin = 30.f;
        amb.speedMax = 70.f;
        amb.angleMin = 45.f;
        amb.angleMax = 85.f;
        amb.lifetimeMin = 4.5f;
        amb.lifetimeMax = 8.0f;
        amb.sizeStartMin = 3.f;
        amb.sizeStartMax = 6.f;
        amb.sizeEnd = 2.f;
        amb.colorStart = sf::Color(110, 210, 130, 175);
        amb.colorEnd = sf::Color(60, 160, 90, 0);
        amb.rotSpeedMin = -1.5f;
        amb.rotSpeedMax = 1.5f;
        amb.additive = false;
        ambientParticles.emitContinuous(amb, 7.f, dt);
    } else if (currentFloor == 4) {
        amb.origin = {static_cast<float>(std::rand() % static_cast<int>(w)),
                      static_cast<float>(std::rand() % static_cast<int>(h))};
        amb.speedMin = 15.f;
        amb.speedMax = 45.f;
        amb.angleMin = 0.f;
        amb.angleMax = 360.f;
        amb.lifetimeMin = 2.5f;
        amb.lifetimeMax = 5.0f;
        amb.sizeStartMin = 3.5f;
        amb.sizeStartMax = 7.f;
        amb.sizeEnd = 0.8f;
        amb.colorStart = sf::Color(170, 90, 235, 180);
        amb.colorEnd = sf::Color(80, 25, 140, 0);
        amb.additive = true;
        ambientParticles.emitContinuous(amb, 9.f, dt);
    } else if (currentFloor <= 7) {
        amb.origin = {static_cast<float>(std::rand() % static_cast<int>(w)), h + 10.f};
        amb.speedMin = 40.f;
        amb.speedMax = 95.f;
        amb.angleMin = 250.f;
        amb.angleMax = 290.f;
        amb.lifetimeMin = 3.5f;
        amb.lifetimeMax = 6.5f;
        amb.sizeStartMin = 3.f;
        amb.sizeStartMax = 6.f;
        amb.sizeEnd = 0.5f;
        amb.colorStart = sf::Color(255, 155, 50, 210);
        amb.colorEnd = sf::Color(220, 45, 15, 0);
        amb.gravityMin = -15.f;
        amb.gravityMax = -35.f;
        amb.additive = true;
        ambientParticles.emitContinuous(amb, 12.f, dt);
    } else {
        amb.origin = {static_cast<float>(std::rand() % static_cast<int>(w)),
                      static_cast<float>(std::rand() % static_cast<int>(h))};
        amb.speedMin = 10.f;
        amb.speedMax = 35.f;
        amb.angleMin = 0.f;
        amb.angleMax = 360.f;
        amb.lifetimeMin = 3.0f;
        amb.lifetimeMax = 6.0f;
        amb.sizeStartMin = 3.f;
        amb.sizeStartMax = 6.f;
        amb.sizeEnd = 1.f;
        amb.colorStart = sf::Color(255, 230, 160, 220);
        amb.colorEnd = sf::Color(140, 190, 255, 0);
        amb.additive = true;
        ambientParticles.emitContinuous(amb, 14.f, dt);
    }

    ambientParticles.update(dt);
    ambientParticles.draw(window);
}

// ═══════════════════════════════════════════════════════════════════════════
//  HUD - Beveled Gradient Bars & Badges
// ═══════════════════════════════════════════════════════════════════════════

void BattleRenderer::drawHealthBar(float x, float y, float currentHp, float displayHp, int maxHp) {
    sf::RectangleShape background({BAR_WIDTH, BAR_HEIGHT});
    background.setPosition({x, y});
    background.setFillColor(sf::Color(18, 24, 28));
    background.setOutlineColor(sf::Color(65, 75, 80));
    background.setOutlineThickness(1.2f);
    window.draw(background);

    float currentRatio = maxHp > 0 ? currentHp / static_cast<float>(maxHp) : 0.f;
    float displayRatio = maxHp > 0 ? displayHp / static_cast<float>(maxHp) : 0.f;
    currentRatio = std::clamp(currentRatio, 0.f, 1.f);
    displayRatio = std::clamp(displayRatio, 0.f, 1.f);

    if (displayRatio > currentRatio) {
        sf::RectangleShape trail({BAR_WIDTH * displayRatio, BAR_HEIGHT});
        trail.setPosition({x, y});
        trail.setFillColor(sf::Color(215, 60, 45, 220));
        window.draw(trail);
    }

    const float fillRatio = std::min(currentRatio, displayRatio);
    const float fillWidth = BAR_WIDTH * fillRatio;
    if (fillWidth > 1.f) {
        sf::Color topColor, botColor;
        if (currentRatio < 0.25f) {
            topColor = sf::Color(245, 70, 70);
            botColor = sf::Color(165, 25, 25);
        } else if (currentRatio < 0.50f) {
            topColor = sf::Color(250, 205, 50);
            botColor = sf::Color(190, 135, 20);
        } else {
            topColor = sf::Color(65, 225, 105);
            botColor = sf::Color(35, 155, 60);
        }

        sf::VertexArray grad(sf::PrimitiveType::Triangles, 6);
        grad[0].position = {x, y};              grad[0].color = topColor;
        grad[1].position = {x + fillWidth, y};  grad[1].color = topColor;
        grad[2].position = {x + fillWidth, y + BAR_HEIGHT}; grad[2].color = botColor;

        grad[3].position = {x, y};              grad[3].color = topColor;
        grad[4].position = {x + fillWidth, y + BAR_HEIGHT}; grad[4].color = botColor;
        grad[5].position = {x, y + BAR_HEIGHT}; grad[5].color = botColor;
        window.draw(grad);

        sf::RectangleShape topHighlight({fillWidth, 1.5f});
        topHighlight.setPosition({x, y});
        topHighlight.setFillColor(sf::Color(255, 255, 255, 140));
        window.draw(topHighlight);
    }

    sf::RectangleShape border({BAR_WIDTH, BAR_HEIGHT});
    border.setPosition({x, y});
    border.setFillColor(sf::Color::Transparent);
    border.setOutlineColor(sf::Color(210, 225, 220));
    border.setOutlineThickness(1.f);
    window.draw(border);

    if (fontLoaded) {
        std::string hpStr = std::to_string(static_cast<int>(std::round(currentHp))) + "/" + std::to_string(maxHp);
        sf::Text hpText(font, hpStr, 8);
        const float textW = hpText.getLocalBounds().size.x;
        hpText.setPosition({x + (BAR_WIDTH - textW) * 0.5f, y + 2.f});
        hpText.setFillColor(sf::Color(255, 255, 255, 240));
        hpText.setOutlineColor(sf::Color(0, 0, 0, 180));
        hpText.setOutlineThickness(0.8f);
        window.draw(hpText);
    }
}

void BattleRenderer::drawManaBar(float x, float y, float currentMana, float displayMana, int maxMana) {
    const float barHeight = BAR_HEIGHT * 0.85f;

    sf::RectangleShape background({BAR_WIDTH, barHeight});
    background.setPosition({x, y});
    background.setFillColor(sf::Color(16, 24, 38));
    background.setOutlineColor(sf::Color(55, 75, 110));
    background.setOutlineThickness(1.2f);
    window.draw(background);

    float currentRatio = maxMana > 0 ? currentMana / static_cast<float>(maxMana) : 0.f;
    float displayRatio = maxMana > 0 ? displayMana / static_cast<float>(maxMana) : 0.f;
    currentRatio = std::clamp(currentRatio, 0.f, 1.f);
    displayRatio = std::clamp(displayRatio, 0.f, 1.f);

    if (displayRatio > currentRatio) {
        sf::RectangleShape trail({BAR_WIDTH * displayRatio, barHeight});
        trail.setPosition({x, y});
        trail.setFillColor(sf::Color(120, 150, 230, 190));
        window.draw(trail);
    }

    const float fillRatio = std::min(currentRatio, displayRatio);
    const float fillWidth = BAR_WIDTH * fillRatio;
    if (fillWidth > 1.f) {
        const sf::Color topColor(80, 165, 255);
        const sf::Color botColor(40, 100, 215);

        sf::VertexArray grad(sf::PrimitiveType::Triangles, 6);
        grad[0].position = {x, y};              grad[0].color = topColor;
        grad[1].position = {x + fillWidth, y};  grad[1].color = topColor;
        grad[2].position = {x + fillWidth, y + barHeight}; grad[2].color = botColor;

        grad[3].position = {x, y};              grad[3].color = topColor;
        grad[4].position = {x + fillWidth, y + barHeight}; grad[4].color = botColor;
        grad[5].position = {x, y + barHeight};  grad[5].color = botColor;
        window.draw(grad);

        sf::RectangleShape topHighlight({fillWidth, 1.f});
        topHighlight.setPosition({x, y});
        topHighlight.setFillColor(sf::Color(255, 255, 255, 150));
        window.draw(topHighlight);
    }

    sf::RectangleShape border({BAR_WIDTH, barHeight});
    border.setPosition({x, y});
    border.setFillColor(sf::Color::Transparent);
    border.setOutlineColor(sf::Color(180, 210, 255));
    border.setOutlineThickness(1.f);
    window.draw(border);

    if (fontLoaded) {
        std::string mpStr = std::to_string(static_cast<int>(std::round(currentMana))) + "/" + std::to_string(maxMana);
        sf::Text mpText(font, mpStr, 8);
        const float textW = mpText.getLocalBounds().size.x;
        mpText.setPosition({x + (BAR_WIDTH - textW) * 0.5f, y + 1.f});
        mpText.setFillColor(sf::Color(240, 248, 255, 235));
        mpText.setOutlineColor(sf::Color(0, 0, 0, 180));
        mpText.setOutlineThickness(0.8f);
        window.draw(mpText);
    }
}

void BattleRenderer::drawBossHealthBar(Character* boss, float displayHp, const std::string& phaseName) {
    if (!boss) return;
    const float screenW = static_cast<float>(layoutSize.x);
    const float barW = 600.f;
    const float barH = 22.f;
    const float barX = (screenW - barW) * 0.5f;
    const float barY = 32.f;

    // Header Plate with Gold Accents
    sf::RectangleShape headerPlate({barW + 24.f, barH + 34.f});
    headerPlate.setPosition({barX - 12.f, barY - 22.f});
    headerPlate.setFillColor(sf::Color(18, 14, 22, 240));
    headerPlate.setOutlineColor(sf::Color(235, 185, 75));
    headerPlate.setOutlineThickness(2.5f);
    window.draw(headerPlate);

    auto drawJewel = [&](float jx, float jy) {
        sf::RectangleShape jw({8.f, 8.f});
        jw.setOrigin({4.f, 4.f});
        jw.setPosition({jx, jy});
        jw.setRotation(sf::degrees(45.f));
        jw.setFillColor(sf::Color(255, 220, 90));
        jw.setOutlineColor(sf::Color(140, 90, 25));
        jw.setOutlineThickness(1.f);
        window.draw(jw);
    };
    drawJewel(barX - 12.f, barY - 22.f);
    drawJewel(barX + barW + 12.f, barY - 22.f);
    drawJewel(barX - 12.f, barY + barH + 12.f);
    drawJewel(barX + barW + 12.f, barY + barH + 12.f);

    if (fontLoaded) {
        sf::Text bossTitle(font, boss->getName(), 14);
        bossTitle.setPosition({barX, barY - 18.f});
        bossTitle.setFillColor(sf::Color(255, 230, 150));
        bossTitle.setOutlineColor(sf::Color(40, 10, 15));
        bossTitle.setOutlineThickness(1.5f);
        window.draw(bossTitle);

        sf::Color phaseCol = sf::Color(100, 230, 140);
        if (phaseName == "[ENRAGED]") phaseCol = sf::Color(255, 175, 45);
        else if (phaseName == "[DESPERATION]") phaseCol = sf::Color(255, 60, 60);
        else if (phaseName == "[DEFENSIVE]") phaseCol = sf::Color(120, 200, 255);

        sf::Text phaseText(font, phaseName, 12);
        const float pw = phaseText.getLocalBounds().size.x;
        phaseText.setPosition({barX + barW - pw, barY - 18.f});
        phaseText.setFillColor(phaseCol);
        phaseText.setOutlineColor(sf::Color(0, 0, 0, 240));
        phaseText.setOutlineThickness(1.5f);
        window.draw(phaseText);
    }

    sf::RectangleShape bossBg({barW, barH});
    bossBg.setPosition({barX, barY});
    bossBg.setFillColor(sf::Color(25, 16, 20));
    window.draw(bossBg);

    float curRatio = boss->getMaxHp() > 0 ? boss->getHp() / static_cast<float>(boss->getMaxHp()) : 0.f;
    float dispRatio = boss->getMaxHp() > 0 ? displayHp / static_cast<float>(boss->getMaxHp()) : 0.f;
    curRatio = std::clamp(curRatio, 0.f, 1.f);
    dispRatio = std::clamp(dispRatio, 0.f, 1.f);

    if (dispRatio > curRatio) {
        sf::RectangleShape tr({barW * dispRatio, barH});
        tr.setPosition({barX, barY});
        tr.setFillColor(sf::Color(230, 80, 50, 210));
        window.draw(tr);
    }

    const float fillW = barW * std::min(curRatio, dispRatio);
    if (fillW > 1.f) {
        sf::Color tc(240, 75, 50);
        sf::Color bc(160, 20, 30);
        if (curRatio <= 0.35f) {
            tc = sf::Color(255, 40, 40);
            bc = sf::Color(120, 10, 20);
        }

        sf::VertexArray g(sf::PrimitiveType::Triangles, 6);
        g[0].position = {barX, barY};          g[0].color = tc;
        g[1].position = {barX + fillW, barY};  g[1].color = tc;
        g[2].position = {barX + fillW, barY + barH}; g[2].color = bc;

        g[3].position = {barX, barY};          g[3].color = tc;
        g[4].position = {barX + fillW, barY + barH}; g[4].color = bc;
        g[5].position = {barX, barY + barH};   g[5].color = bc;
        window.draw(g);

        sf::RectangleShape topHi({fillW, 2.f});
        topHi.setPosition({barX, barY});
        topHi.setFillColor(sf::Color(255, 230, 200, 160));
        window.draw(topHi);
    }

    const float notch65X = barX + barW * 0.65f;
    const float notch35X = barX + barW * 0.35f;

    auto drawNotch = [&](float nx, const std::string& label) {
        sf::RectangleShape nLine({2.5f, barH + 6.f});
        nLine.setPosition({nx - 1.25f, barY - 3.f});
        nLine.setFillColor(sf::Color(255, 220, 100));
        window.draw(nLine);

        sf::CircleShape chev(3.5f, 3);
        chev.setOrigin({3.5f, 3.5f});
        chev.setPosition({nx, barY - 4.f});
        chev.setFillColor(sf::Color(255, 220, 100));
        window.draw(chev);
    };
    drawNotch(notch65X, "65%");
    drawNotch(notch35X, "35%");

    sf::RectangleShape bossBorder({barW, barH});
    bossBorder.setPosition({barX, barY});
    bossBorder.setFillColor(sf::Color::Transparent);
    bossBorder.setOutlineColor(sf::Color(245, 200, 95));
    bossBorder.setOutlineThickness(1.5f);
    window.draw(bossBorder);

    if (fontLoaded) {
        std::string hpStr = "HP " + std::to_string(boss->getHp()) + " / " + std::to_string(boss->getMaxHp());
        sf::Text hpt(font, hpStr, 10);
        const float hw = hpt.getLocalBounds().size.x;
        hpt.setPosition({barX + (barW - hw) * 0.5f, barY + 5.f});
        hpt.setFillColor(sf::Color(255, 255, 255, 240));
        hpt.setOutlineColor(sf::Color(0, 0, 0, 230));
        hpt.setOutlineThickness(1.5f);
        window.draw(hpt);
    }
}

void BattleRenderer::drawStatusBadges(Character* character, float x, float y, bool isPlayer) {
    if (!character || !fontLoaded) return;

    std::vector<std::pair<std::string, sf::Color>> badges;

    if (character->getIsDefending()) {
        badges.push_back({"GUARD", sf::Color(80, 200, 255)});
    }
    if (character->isStunned()) {
        badges.push_back({"STUN", sf::Color(255, 210, 50)});
    }
    for (const auto& effect : character->getActiveEffects()) {
        const std::string& name = effect->getName();
        if (name == "Regen") badges.push_back({"REGEN", sf::Color(100, 240, 120)});
        else if (name == "Poison") badges.push_back({"POISON", sf::Color(210, 80, 240)});
        else badges.push_back({name, sf::Color(230, 200, 160)});
    }

    float badgeX = x;
    const float badgeY = y;
    for (const auto& b : badges) {
        sf::Text bText(font, b.first, 8);
        const float tw = bText.getLocalBounds().size.x;
        const float bw = tw + 10.f;
        const float bh = 14.f;

        sf::RectangleShape pill({bw, bh});
        pill.setPosition({badgeX, badgeY});
        pill.setFillColor(sf::Color(20, 20, 28, 220));
        pill.setOutlineColor(b.second);
        pill.setOutlineThickness(1.2f);
        window.draw(pill);

        bText.setPosition({badgeX + 5.f, badgeY + 2.f});
        bText.setFillColor(b.second);
        window.draw(bText);

        badgeX += bw + 6.f;
    }
}

void BattleRenderer::drawLowHpVignette() {
    const float w = static_cast<float>(layoutSize.x);
    const float h = static_cast<float>(layoutSize.y);
    const float time = globalClock.getElapsedTime().asSeconds();
    const float pulse = (std::sin(time * 4.5f) + 1.f) * 0.5f;
    const std::uint8_t alpha = static_cast<std::uint8_t>(60 + pulse * 75);

    const float borderThick = 45.f;
    sf::RectangleShape topB({w, borderThick});
    topB.setPosition({0.f, 0.f});
    topB.setFillColor(sf::Color(210, 25, 25, alpha));
    window.draw(topB);

    sf::RectangleShape botB({w, borderThick});
    botB.setPosition({0.f, h - borderThick});
    botB.setFillColor(sf::Color(210, 25, 25, alpha));
    window.draw(botB);

    sf::RectangleShape leftB({borderThick, h});
    leftB.setPosition({0.f, 0.f});
    leftB.setFillColor(sf::Color(210, 25, 25, alpha));
    window.draw(leftB);

    sf::RectangleShape rightB({borderThick, h});
    rightB.setPosition({w - borderThick, 0.f});
    rightB.setFillColor(sf::Color(210, 25, 25, alpha));
    window.draw(rightB);
}

// ═══════════════════════════════════════════════════════════════════════════
//  CHARACTER RENDERING, SQUASH & STRETCH, & SLATE HUD CARDS
// ═══════════════════════════════════════════════════════════════════════════

void BattleRenderer::drawCharacterPanel(Character* character, float x, float y, bool isPlayer,
                                        bool hitFlash, float shakeOffset,
                                        bool isAttacking, float attackProgress,
                                        float idleBob, bool dissolving,
                                        float dissolveProgress, bool isActive) {
    if (!character) return;
    float lungeX = 0.f;
    float lungeY = 0.f;
    if (isAttacking) {
        const float lungeProgress = std::sin(attackProgress * 3.14159f);
        if (isPlayer) {
            lungeX = lungeProgress * 38.f;
            lungeY = -lungeProgress * 16.f;
        } else {
            lungeX = -lungeProgress * 38.f;
            lungeY = lungeProgress * 16.f;
        }
    }

    const float spriteX = x + shakeOffset + lungeX;
    const float spriteY = y + lungeY + idleBob;
    ClassType type = character->getClassType();

    const bool isBossEnemy = !isPlayer && (currentEnemyIsBoss || currentEnemyIsMiniBoss);
    const float scaleMultiplier = isBossEnemy ? 1.18f : 1.0f;
    const float effectiveSpriteSize = SPRITE_SIZE * scaleMultiplier;

    // 1. Draw 3D Battle Pedestal & Drop Shadow under fighter's feet
    const float pedCX = spriteX + effectiveSpriteSize * 0.5f;
    const float pedCY = spriteY + effectiveSpriteSize - 8.f;
    const float pedRX = isPlayer ? 74.f : (70.f * scaleMultiplier);
    const float pedRY = isPlayer ? 24.f : (22.f * scaleMultiplier);
    drawBattlePedestal(pedCX, pedCY, pedRX, pedRY, isPlayer, isActive);

    // Boss Pulsing Aura behind sprite
    if (isBossEnemy) {
        const float time = globalClock.getElapsedTime().asSeconds();
        const float auraPulse = (std::sin(time * 3.0f) + 1.f) * 0.5f;
        const float auraRadius = (effectiveSpriteSize * 0.55f) + (auraPulse * 12.f);

        sf::CircleShape bossAura(auraRadius);
        bossAura.setOrigin({auraRadius, auraRadius});
        bossAura.setPosition({pedCX, pedCY - effectiveSpriteSize * 0.45f});
        bossAura.setFillColor(sf::Color(90, 15, 60, static_cast<std::uint8_t>(70 + auraPulse * 45)));
        bossAura.setOutlineColor(sf::Color(220, 60, 120, static_cast<std::uint8_t>(120 + auraPulse * 60)));
        bossAura.setOutlineThickness(2.5f);
        window.draw(bossAura);
    }

    const sf::Texture* chosenTexture = nullptr;
    if (isAttacking) {
        auto atkIt = attackTextures.find(type);
        if (atkIt != attackTextures.end()) chosenTexture = &atkIt->second;
    }
    if (!chosenTexture) {
        const auto& textureMap = isPlayer ? backTextures : frontTextures;
        auto it = textureMap.find(type);
        if (it != textureMap.end()) chosenTexture = &it->second;
    }

    // 2. Draw Sprite with dynamic Squash & Stretch
    float squashX = 1.0f;
    float squashY = 1.0f;
    if (isAttacking) {
        if (attackProgress < 0.25f) {
            float t = attackProgress / 0.25f;
            squashX = 1.f - t * 0.08f;
            squashY = 1.f + t * 0.08f;
        } else if (attackProgress < 0.65f) {
            float t = (attackProgress - 0.25f) / 0.4f;
            squashX = 0.92f + t * 0.22f;
            squashY = 1.08f - t * 0.20f;
        } else {
            float t = (attackProgress - 0.65f) / 0.35f;
            squashX = 1.14f - t * 0.14f;
            squashY = 0.88f + t * 0.12f;
        }
    }
    if (hitFlash) {
        squashX = 1.10f;
        squashY = 0.88f;
    }

    if (chosenTexture) {
        sf::Sprite sprite(*chosenTexture);
        sf::Vector2u texSize = chosenTexture->getSize();
        float baseScale = effectiveSpriteSize / static_cast<float>(std::max(texSize.x, texSize.y));
        sprite.setOrigin({texSize.x * 0.5f, static_cast<float>(texSize.y)});
        sprite.setScale({baseScale * squashX, baseScale * squashY});
        sprite.setPosition({pedCX, pedCY});

        if (dissolving) {
            const float alpha = std::clamp(1.f - dissolveProgress, 0.f, 1.f);
            sprite.setColor(sf::Color(255, 255, 255, static_cast<std::uint8_t>(alpha * 255.f)));
        }
        window.draw(sprite);
    } else {
        sf::RectangleShape placeholder({80.f * scaleMultiplier, 100.f * scaleMultiplier});
        placeholder.setPosition({spriteX + 25.f, spriteY + 25.f});

        sf::Color color;
        switch (type) {
            case ClassType::SAMURAI: color = sf::Color(160, 90, 60);  break;
            case ClassType::PYSCHIC: color = sf::Color(160, 90, 200); break;
            case ClassType::ARCHER:  color = sf::Color(90, 160, 90);  break;
            case ClassType::HEALER:  color = sf::Color(220, 200, 130); break;
        }
        placeholder.setFillColor(color);
        window.draw(placeholder);
    }

    if (hitFlash) {
        sf::RectangleShape flash({effectiveSpriteSize, effectiveSpriteSize});
        flash.setPosition({spriteX, spriteY});
        flash.setFillColor(sf::Color(255, 255, 255, 120));
        window.draw(flash);
    }

    // Status effect badges above character sprite
    drawStatusBadges(character, spriteX, spriteY - 20.f, isPlayer);

    // 3. Pro HUD Anchoring:
    // Player Card anchored bottom-left (x = 35.f, y = 346.f)
    // Enemy Card anchored top-right (x = 445.f, y = 28.f)
    // Center arena (x = 240 to 560) stays completely open and unobstructed!
    auto drawSlateCard = [&](float cardX, float cardY, bool playerFighter) {
        const float cardW = 320.f;
        const float cardH = 82.f;

        // Card Drop Shadow
        sf::RectangleShape shadow({cardW, cardH});
        shadow.setPosition({cardX + 4.f, cardY + 4.f});
        shadow.setFillColor(sf::Color(0, 0, 0, 150));
        window.draw(shadow);

        // Deep Slate Body Panel
        sf::RectangleShape card({cardW, cardH});
        card.setPosition({cardX, cardY});
        card.setFillColor(playerFighter ? sf::Color(16, 24, 34, 245) : sf::Color(32, 22, 24, 245));
        card.setOutlineColor(playerFighter ? sf::Color(195, 160, 90) : sf::Color(215, 135, 75));
        card.setOutlineThickness(2.f);
        window.draw(card);

        // Inner Bronze Inset Frame
        sf::RectangleShape innerFrame({cardW - 6.f, cardH - 6.f});
        innerFrame.setPosition({cardX + 3.f, cardY + 3.f});
        innerFrame.setFillColor(sf::Color::Transparent);
        innerFrame.setOutlineColor(sf::Color(75, 60, 48, 160));
        innerFrame.setOutlineThickness(1.f);
        window.draw(innerFrame);

        // Corner Brass Diamond Rivets
        auto drawRivet = [&](float rx, float ry) {
            sf::RectangleShape r({5.f, 5.f});
            r.setOrigin({2.5f, 2.5f});
            r.setPosition({rx, ry});
            r.setRotation(sf::degrees(45.f));
            r.setFillColor(sf::Color(245, 205, 110));
            r.setOutlineColor(sf::Color(70, 50, 30));
            r.setOutlineThickness(0.8f);
            window.draw(r);
        };
        drawRivet(cardX + 6.f, cardY + 6.f);
        drawRivet(cardX + cardW - 6.f, cardY + 6.f);
        drawRivet(cardX + 6.f, cardY + cardH - 6.f);
        drawRivet(cardX + cardW - 6.f, cardY + cardH - 6.f);

        // Header Divider Line
        sf::RectangleShape divider({cardW - 20.f, 1.f});
        divider.setPosition({cardX + 10.f, cardY + 28.f});
        divider.setFillColor(sf::Color(140, 110, 65, 140));
        window.draw(divider);

        if (fontLoaded) {
            sf::Text nameText(font, character->getName() + "  Lv." + std::to_string(character->getLevel()), 12);
            nameText.setPosition({cardX + 12.f, cardY + 9.f});
            nameText.setFillColor(sf::Color(255, 235, 175));
            nameText.setOutlineColor(sf::Color(0, 0, 0, 220));
            nameText.setOutlineThickness(1.0f);
            window.draw(nameText);

            sf::Text hpLabel(font, "HP", 9);
            hpLabel.setPosition({cardX + 10.f, cardY + 37.f});
            hpLabel.setFillColor(sf::Color(237, 245, 231));
            window.draw(hpLabel);

            sf::Text mpLabel(font, "MP", 9);
            mpLabel.setPosition({cardX + 10.f, cardY + 58.f});
            mpLabel.setFillColor(sf::Color(220, 232, 255));
            window.draw(mpLabel);

            // Numeric values beside bar for high clarity
            std::string hpStr = std::to_string(character->getHp()) + "/" + std::to_string(character->getMaxHp());
            sf::Text hpNum(font, hpStr, 8);
            hpNum.setPosition({cardX + 220.f, cardY + 38.f});
            hpNum.setFillColor(sf::Color(245, 255, 240));
            hpNum.setOutlineColor(sf::Color(0, 0, 0, 200));
            hpNum.setOutlineThickness(0.8f);
            window.draw(hpNum);

            std::string mpStr = std::to_string(character->getMana()) + "/" + std::to_string(character->getMaxMana());
            sf::Text mpNum(font, mpStr, 8);
            mpNum.setPosition({cardX + 220.f, cardY + 59.f});
            mpNum.setFillColor(sf::Color(220, 235, 255));
            mpNum.setOutlineColor(sf::Color(0, 0, 0, 200));
            mpNum.setOutlineThickness(0.8f);
            window.draw(mpNum);
        }

        const float curHp = static_cast<float>(character->getHp());
        const float dispHp = playerFighter ? playerDisplayHp : enemyDisplayHp;
        const float curMp = static_cast<float>(character->getMana());
        const float dispMp = playerFighter ? playerDisplayMana : enemyDisplayMana;
        drawHealthBar(cardX + 38.f, cardY + 35.f, curHp, dispHp >= 0.f ? dispHp : curHp, character->getMaxHp());
        drawManaBar(cardX + 38.f, cardY + 57.f, curMp, dispMp >= 0.f ? dispMp : curMp, character->getMaxMana());
    };

    if (isPlayer) {
        drawSlateCard(35.f, 346.f, true);
    } else if (!isBossEnemy) {
        drawSlateCard(445.f, 28.f, false);
    }
}

void BattleRenderer::drawBackground() {
    const sf::Vector2u size = layoutSize;
    const float width = static_cast<float>(size.x);
    const float height = static_cast<float>(size.y);

    if (backgroundLayersLoaded) {
        for (const sf::Texture& texture : backgroundLayers) {
            const sf::Vector2u textureSize = texture.getSize();
            const float scale = std::max(width / static_cast<float>(textureSize.x),
                                         height / static_cast<float>(textureSize.y));
            sf::Sprite layer(texture);
            layer.setScale({scale, scale});
            layer.setPosition({(width - textureSize.x * scale) / 2.f,
                               (height - textureSize.y * scale) / 2.f});
            window.draw(layer);
        }
        return;
    }

    const float horizon = height * 0.69f;

    sf::RectangleShape sky({width, height});
    sky.setFillColor(sf::Color(115, 177, 207));
    window.draw(sky);

    sf::CircleShape sun(34.f);
    sun.setPosition({width * 0.72f, 42.f});
    sun.setFillColor(sf::Color(255, 225, 151, 220));
    window.draw(sun);

    sf::ConvexShape farHill;
    farHill.setPointCount(5);
    farHill.setPoint(0, {0.f, horizon});
    farHill.setPoint(1, {width * 0.21f, horizon - 94.f});
    farHill.setPoint(2, {width * 0.42f, horizon});
    farHill.setPoint(3, {width * 0.73f, horizon - 68.f});
    farHill.setPoint(4, {width, horizon});
    farHill.setFillColor(sf::Color(93, 151, 155));
    window.draw(farHill);

    sf::RectangleShape ground({width, height - horizon});
    ground.setPosition({0.f, horizon});
    ground.setFillColor(sf::Color(102, 157, 91));
    window.draw(ground);

    sf::RectangleShape arena({width * 0.92f, 70.f});
    arena.setPosition({width * 0.04f, horizon - 16.f});
    arena.setFillColor(sf::Color(133, 181, 112));
    arena.setOutlineColor(sf::Color(84, 132, 79));
    arena.setOutlineThickness(3.f);
    window.draw(arena);

    sf::RectangleShape horizonLine({width, 3.f});
    horizonLine.setPosition({0.f, horizon});
    horizonLine.setFillColor(sf::Color(222, 211, 157, 180));
    window.draw(horizonLine);
}

void BattleRenderer::renderBattle(const Battle& battle, const std::string& messageText,
                                  const std::string& statusText, bool skillMenuOpen,
                                  bool presentFrame, bool itemMenuOpen) {
    const float dt = deltaClock.restart().asSeconds();
    Character* player = battle.getPlayer();
    Character* enemy = battle.getEnemy();

    if (enemy) {
        const std::string& ename = enemy->getName();
        currentEnemyIsBoss = (ename.find("[BOSS]") != std::string::npos || ename.find("OVERLORD") != std::string::npos || currentFloor == 8);
        currentEnemyIsMiniBoss = (ename.find("[MINI-BOSS]") != std::string::npos);
    }

    if (observedPlayer != player || observedEnemy != enemy) {
        observedPlayer = player;
        observedEnemy = enemy;
        lastObservedPlayerHp = player->getHp();
        lastObservedEnemyHp = enemy->getHp();
        playerDisplayHp = static_cast<float>(player->getHp());
        enemyDisplayHp = static_cast<float>(enemy->getHp());
        playerDisplayMana = static_cast<float>(player->getMana());
        enemyDisplayMana = static_cast<float>(enemy->getMana());
        playerHitAnimating = false;
        enemyHitAnimating = false;
        playerAttacking = false;
        enemyAttacking = false;
        playerDissolving = false;
        enemyDissolving = false;
        playerDissolveTimer = 0.f;
        enemyDissolveTimer = 0.f;
        screenTrauma = 0.f;
        floatingTexts.clear();
        combatParticles.clear();
        ambientParticles.clear();
        startBattleBgm();
    } else {
        if (player->getHp() < lastObservedPlayerHp) {
            const int dmg = lastObservedPlayerHp - player->getHp();
            playerHitClock.restart();
            playerHitAnimating = true;
            enemyAttackClock.restart();
            enemyAttacking = true;
            playHitSound();
            spawnFloatingText("-" + std::to_string(dmg), PLAYER_BOX_X + 45.f, PLAYER_BOX_Y - 12.f, sf::Color(255, 75, 75));
            emitHitSparks(PLAYER_BOX_X + 75.f, PLAYER_BOX_Y + 75.f, dmg);
            emitSpellVFX(enemy->getClassType(), false, dmg);
            screenTrauma = std::min(1.0f, screenTrauma + (dmg >= 25 ? 0.7f : 0.45f));
        } else if (player->getHp() > lastObservedPlayerHp) {
            const int heal = player->getHp() - lastObservedPlayerHp;
            spawnFloatingText("+" + std::to_string(heal) + " HP", PLAYER_BOX_X + 45.f, PLAYER_BOX_Y - 12.f, sf::Color(80, 255, 120));
            playHealSound();
            emitHealVFX(true, heal);
        }

        if (enemy->getHp() < lastObservedEnemyHp) {
            const int dmg = lastObservedEnemyHp - enemy->getHp();
            enemyHitClock.restart();
            enemyHitAnimating = true;
            playerAttackClock.restart();
            playerAttacking = true;
            playHitSound();
            spawnFloatingText("-" + std::to_string(dmg), ENEMY_BOX_X + 45.f, ENEMY_BOX_Y - 12.f, sf::Color(255, 80, 80));
            emitHitSparks(ENEMY_BOX_X + 75.f, ENEMY_BOX_Y + 75.f, dmg);
            emitSpellVFX(player->getClassType(), true, dmg);
            screenTrauma = std::min(1.0f, screenTrauma + (dmg >= 25 ? 0.65f : 0.4f));
        } else if (enemy->getHp() > lastObservedEnemyHp) {
            const int heal = enemy->getHp() - lastObservedEnemyHp;
            spawnFloatingText("+" + std::to_string(heal) + " HP", ENEMY_BOX_X + 45.f, ENEMY_BOX_Y - 12.f, sf::Color(80, 255, 120));
            playHealSound();
            emitHealVFX(false, heal);
        }

        lastObservedPlayerHp = player->getHp();
        lastObservedEnemyHp = enemy->getHp();
    }

    const bool currentSurge = battle.isMomentumSurgeActive();
    if (currentSurge && !lastMomentumState) {
        spawnFloatingText("MOMENTUM SURGE!", PLAYER_BOX_X + 30.f, PLAYER_BOX_Y - 35.f, sf::Color(255, 215, 60), 1.5f);
    }
    lastMomentumState = currentSurge;

    if (currentSurge) {
        emitMomentumAura(dt);
    }

    if (currentEnemyIsBoss || currentEnemyIsMiniBoss) {
        emitBossAura(ENEMY_BOX_X, ENEMY_BOX_Y, dt);
    }

    if (!player->isAlive()) {
        if (!playerDissolving) {
            playerDissolving = true;
            playerDissolveTimer = 0.f;
            emitDissolveParticles(PLAYER_BOX_X, PLAYER_BOX_Y);
        }
        playerDissolveTimer = std::min(DISSOLVE_DURATION, playerDissolveTimer + dt);
    }
    if (!enemy->isAlive()) {
        if (!enemyDissolving) {
            enemyDissolving = true;
            enemyDissolveTimer = 0.f;
            emitDissolveParticles(ENEMY_BOX_X, ENEMY_BOX_Y);
        }
        enemyDissolveTimer = std::min(DISSOLVE_DURATION, enemyDissolveTimer + dt);
    }

    const float lerpFactor = std::clamp(dt * 8.f, 0.05f, 0.35f);
    playerDisplayHp += (player->getHp() - playerDisplayHp) * lerpFactor;
    enemyDisplayHp += (enemy->getHp() - enemyDisplayHp) * lerpFactor;
    playerDisplayMana += (player->getMana() - playerDisplayMana) * lerpFactor;
    enemyDisplayMana += (enemy->getMana() - enemyDisplayMana) * lerpFactor;

    screenTrauma = std::max(0.f, screenTrauma - dt * 2.2f);
    const float shakeIntensity = screenTrauma * screenTrauma;
    const float globalTime = globalClock.getElapsedTime().asSeconds();
    sf::Vector2f screenShakeOffset(
        std::sin(globalTime * 38.f) * shakeIntensity * 10.f,
        std::cos(globalTime * 44.f) * shakeIntensity * 10.f
    );

    constexpr float hitAnimationSeconds = 0.24f;
    constexpr float attackAnimationSeconds = 0.32f;
    const float playerHitTime = playerHitClock.getElapsedTime().asSeconds();
    const float enemyHitTime = enemyHitClock.getElapsedTime().asSeconds();
    const float playerAttackTime = playerAttackClock.getElapsedTime().asSeconds();
    const float enemyAttackTime = enemyAttackClock.getElapsedTime().asSeconds();

    if (playerHitTime >= hitAnimationSeconds) playerHitAnimating = false;
    if (enemyHitTime >= hitAnimationSeconds) enemyHitAnimating = false;
    if (playerAttackTime >= attackAnimationSeconds) playerAttacking = false;
    if (enemyAttackTime >= attackAnimationSeconds) enemyAttacking = false;

    const bool playerHitFlash = playerHitAnimating;
    const bool enemyHitFlash = enemyHitAnimating;
    const float playerLocalShake = playerHitFlash
        ? std::sin(playerHitTime * 72.f) * 6.f * (1.f - playerHitTime / hitAnimationSeconds) : 0.f;
    const float enemyLocalShake = enemyHitFlash
        ? std::sin(enemyHitTime * 72.f) * 6.f * (1.f - enemyHitTime / hitAnimationSeconds) : 0.f;

    const float playerAttackProgress = playerAttacking ? (playerAttackTime / attackAnimationSeconds) : 0.f;
    const float enemyAttackProgress = enemyAttacking ? (enemyAttackTime / attackAnimationSeconds) : 0.f;

    const float playerIdleBob = std::sin(globalTime * 2.2f) * 3.5f;
    const float enemyIdleBob = std::sin(globalTime * 2.2f + 1.8f) * 3.5f;

    combatParticles.update(dt);

    // Apply trauma screen shake to View
    sf::View battleView(sf::FloatRect({0.f, 0.f},
        {static_cast<float>(layoutSize.x), static_cast<float>(layoutSize.y)}));
    battleView.setCenter({
        layoutSize.x * 0.5f + screenShakeOffset.x,
        layoutSize.y * 0.5f + screenShakeOffset.y
    });
    window.setView(battleView);

    window.clear(sf::Color::Black);
    drawBackground();

    drawAmbientParticles(dt);

    // Determine active combatant for pedestal ring & overhead chevron
    const bool isPlayerActive = battle.isPlayerTurn();

    drawCharacterPanel(enemy, ENEMY_BOX_X, ENEMY_BOX_Y, false, enemyHitFlash,
                       enemyLocalShake, enemyAttacking, enemyAttackProgress,
                       enemyIdleBob, enemyDissolving, enemyDissolveTimer / DISSOLVE_DURATION, !isPlayerActive);
    drawCharacterPanel(player, PLAYER_BOX_X, PLAYER_BOX_Y, true, playerHitFlash,
                       playerLocalShake, playerAttacking, playerAttackProgress,
                       playerIdleBob, playerDissolving, playerDissolveTimer / DISSOLVE_DURATION, isPlayerActive);

    if (currentEnemyIsBoss || currentEnemyIsMiniBoss) {
        float ratio = enemy->getMaxHp() > 0 ? enemy->getHp() / static_cast<float>(enemy->getMaxHp()) : 0.f;
        std::string phaseStr = (ratio > 0.65f) ? "[TACTICAL]" : (ratio > 0.35f) ? "[ENRAGED]" : "[DESPERATION]";
        drawBossHealthBar(enemy, enemyDisplayHp, phaseStr);
    }

    combatParticles.draw(window);

    updateAndDrawFloatingTexts(dt);

    if (player->getMaxHp() > 0 && (static_cast<float>(player->getHp()) / player->getMaxHp()) < 0.25f) {
        drawLowHpVignette();
    }

    // Reset view for UI elements
    updateViewport();

    // Speed strip & Recent actions log
    if (fontLoaded && !battle.getTurnOrder().empty()) {
        std::string turnLine = "SPEED ORDER: ";
        for (std::size_t i = 0; i < battle.getTurnOrder().size(); ++i) {
            if (i) turnLine += "  >  ";
            const Character* actor = battle.getTurnOrder()[i];
            turnLine += actor->getName() + " (" + std::to_string(actor->getSpeed()) + ")";
        }
        sf::RectangleShape orderBand({345.f, 25.f});
        orderBand.setPosition({20.f, 47.f});
        orderBand.setFillColor(sf::Color(17, 25, 34, 225));
        orderBand.setOutlineColor(sf::Color(116, 91, 62, 180));
        orderBand.setOutlineThickness(1.f);
        window.draw(orderBand);
        sf::Text turnOrder(font, turnLine, 8);
        turnOrder.setPosition({29.f, 55.f});
        turnOrder.setFillColor(sf::Color(247, 211, 137));
        window.draw(turnOrder);

        const std::vector<ActionRecord> history = battle.getRecentActions();
        if (!history.empty()) {
            sf::RectangleShape logPanel({340.f, 88.f});
            logPanel.setPosition({20.f, 78.f});
            logPanel.setFillColor(sf::Color(18, 23, 31, 220));
            logPanel.setOutlineColor(sf::Color(139, 111, 79));
            logPanel.setOutlineThickness(1.f);
            window.draw(logPanel);
            sf::Text logTitle(font, "RECENT ACTIONS  [STACK]", 8);
            logTitle.setPosition({32.f, 84.f});
            logTitle.setFillColor(sf::Color(240, 199, 126));
            window.draw(logTitle);
            std::string lines;
            const std::size_t count = std::min<std::size_t>(3, history.size());
            for (std::size_t i = 0; i < count; ++i) {
                const ActionRecord& action = history[i];
                lines += action.actor + ": " + action.action;
                if (action.damage > 0) lines += "  -" + std::to_string(action.damage) + " HP";
                if (action.healing > 0) lines += "  +" + std::to_string(action.healing) + " HP";
                if (i + 1 < count) lines += "\n";
            }
            sf::Text logText(font, lines, 8);
            logText.setPosition({32.f, 103.f});
            logText.setFillColor(sf::Color(219, 225, 232));
            window.draw(logText);
        }
    }

    // Stylized Slate & Brass Bottom Dialogue / Control Console
    const float menuBoxW = static_cast<float>(layoutSize.x) - 40.f;
    const float menuBoxH = 148.f;
    const float menuBoxX = 20.f;
    const float menuBoxY = static_cast<float>(layoutSize.y) - 160.f;

    sf::RectangleShape menuBox({menuBoxW, menuBoxH});
    menuBox.setPosition({menuBoxX, menuBoxY});
    menuBox.setFillColor(sf::Color(16, 22, 30, 245));
    menuBox.setOutlineColor(sf::Color(205, 157, 86));
    menuBox.setOutlineThickness(2.f);
    window.draw(menuBox);

    // Inner bronze frame
    sf::RectangleShape innerMenu({menuBoxW - 6.f, menuBoxH - 6.f});
    innerMenu.setPosition({menuBoxX + 3.f, menuBoxY + 3.f});
    innerMenu.setFillColor(sf::Color::Transparent);
    innerMenu.setOutlineColor(sf::Color(80, 65, 50, 160));
    innerMenu.setOutlineThickness(1.f);
    window.draw(innerMenu);

    // Dedicated bottom options tray background
    const float separatorY = menuBoxY + menuBoxH - 36.f;
    sf::RectangleShape trayBg({menuBoxW - 6.f, 32.f});
    trayBg.setPosition({menuBoxX + 3.f, separatorY + 2.f});
    trayBg.setFillColor(sf::Color(10, 15, 22, 190));
    window.draw(trayBg);

    // Corner rivets on dialogue box
    auto drawMenuRivet = [&](float rx, float ry) {
        sf::RectangleShape r({5.f, 5.f});
        r.setOrigin({2.5f, 2.5f});
        r.setPosition({rx, ry});
        r.setRotation(sf::degrees(45.f));
        r.setFillColor(sf::Color(245, 205, 110));
        r.setOutlineColor(sf::Color(70, 50, 30));
        r.setOutlineThickness(0.8f);
        window.draw(r);
    };
    drawMenuRivet(menuBoxX + 8.f, menuBoxY + 8.f);
    drawMenuRivet(menuBoxX + menuBoxW - 8.f, menuBoxY + 8.f);
    drawMenuRivet(menuBoxX + 8.f, menuBoxY + menuBoxH - 8.f);
    drawMenuRivet(menuBoxX + menuBoxW - 8.f, menuBoxY + menuBoxH - 8.f);

    sf::RectangleShape menuAccent({menuBoxW - 20.f, 2.f});
    menuAccent.setPosition({menuBoxX + 10.f, separatorY});
    menuAccent.setFillColor(sf::Color(140, 110, 65, 140));
    window.draw(menuAccent);

    if (fontLoaded) {
        if (!statusText.empty()) {
            sf::RectangleShape statusPanel({350.f, 32.f});
            statusPanel.setPosition({16.f, 14.f});
            statusPanel.setFillColor(sf::Color(16, 23, 31, 225));
            statusPanel.setOutlineColor(sf::Color(142, 113, 73));
            statusPanel.setOutlineThickness(1.f);
            window.draw(statusPanel);
            sf::Text status(font, statusText, 12);
            status.setPosition({26.f, 24.f});
            status.setFillColor(sf::Color(244, 228, 194));
            window.draw(status);
        }

        if (messageText != displayedMessage) {
            displayedMessage = messageText;
            messageClock.restart();
        }
        constexpr float messageCharactersPerSecond = 36.f;
        const std::size_t visibleCharacters = std::min(
            messageText.size(), static_cast<std::size_t>(
                messageClock.getElapsedTime().asSeconds() * messageCharactersPerSecond));

        // Word-wrap messageText so it never overflows the bottom box width
        std::vector<std::string> wrappedLines;
        std::istringstream words(messageText);
        std::string word;
        std::string curLine;
        constexpr float maxLineWidth = 710.f;
        while (words >> word) {
            const std::string candidate = curLine.empty() ? word : curLine + " " + word;
            sf::Text measured(font, candidate, 14);
            if (!curLine.empty() && measured.getLocalBounds().size.x > maxLineWidth) {
                wrappedLines.push_back(curLine);
                curLine = word;
            } else {
                curLine = candidate;
            }
        }
        if (!curLine.empty()) wrappedLines.push_back(curLine);

        // Distribute visibleCharacters across the wrapped lines for typewriter effect
        std::size_t charsRemaining = visibleCharacters;
        float lineY = menuBoxY + 16.f;
        const std::size_t maxLinesToDraw = (skillMenuOpen || itemMenuOpen) ? 1 : 3;
        for (std::size_t li = 0; li < wrappedLines.size() && li < maxLinesToDraw; ++li) {
            if (charsRemaining == 0) break;
            const std::string& lineStr = wrappedLines[li];
            const std::size_t charsForThisLine = std::min(charsRemaining, lineStr.size());
            sf::Text msgText(font, lineStr.substr(0, charsForThisLine), 14);
            msgText.setPosition({menuBoxX + 18.f, lineY});
            msgText.setFillColor(sf::Color::White);
            msgText.setOutlineColor(sf::Color(0, 0, 0, 220));
            msgText.setOutlineThickness(1.2f);
            window.draw(msgText);
            charsRemaining -= charsForThisLine;
            lineY += 22.f;
        }

        const float promptY = separatorY + 10.f;

        if (skillMenuOpen) {
            std::string skillLines;
            int slot = 1;
            for (const SkillNode* node : battle.getPlayer()->getSkillTree().getAllNodes()) {
                if (!node->unlocked || slot > 4) continue;
                skillLines += std::to_string(slot) + ": " + node->skillName +
                    " (ID " + std::to_string(node->skillId) + ")\n";
                ++slot;
            }
            if (skillLines.empty()) skillLines = "No skills unlocked\n";

            sf::Text skillList(font, skillLines, 12);
            skillList.setPosition({menuBoxX + 18.f, menuBoxY + 44.f});
            skillList.setFillColor(sf::Color(220, 220, 220));
            window.draw(skillList);

            sf::Text menuHint(font, "1-4: Select skill    Esc: Back", 11);
            menuHint.setPosition({menuBoxX + 18.f, promptY});
            menuHint.setFillColor(sf::Color(200, 205, 215));
            menuHint.setOutlineColor(sf::Color(0, 0, 0, 180));
            menuHint.setOutlineThickness(0.8f);
            window.draw(menuHint);
        } else if (battle.isBattleOver()) {
            sf::Text menuHint(font, "Space: View result", 12);
            menuHint.setPosition({menuBoxX + 18.f, promptY});
            menuHint.setFillColor(sf::Color(220, 220, 220));
            menuHint.setOutlineColor(sf::Color(0, 0, 0, 180));
            menuHint.setOutlineThickness(0.8f);
            window.draw(menuHint);
        } else if (itemMenuOpen) {
            const Character* itemTarget = battle.getPlayer();
            const int effectiveHeal = std::min(35, std::max(0, itemTarget->getMaxHp() - itemTarget->getHp()));
            const int effectiveMana = std::min(25, std::max(0, itemTarget->getMaxMana() - itemTarget->getMana()));

            const std::string itemDetails = battle.getPotionsRemaining() > 0
                ? "BAG (" + std::to_string(battle.getPotionsRemaining()) + " REMAINING):  "
                  "1: POTION (+" + std::to_string(effectiveHeal) + " HP)  "
                  "2: ETHER (+" + std::to_string(effectiveMana) + " MP)  "
                  "3: TONIC (CURE STATUS)"
                : "NO ITEMS REMAINING";
            sf::Text itemChoice(font, itemDetails, 11);
            itemChoice.setPosition({menuBoxX + 18.f, menuBoxY + 46.f});
            itemChoice.setFillColor(sf::Color(190, 235, 205));
            window.draw(itemChoice);
            sf::Text itemHint(font, "1: HEAL    2: MANA    3: PURIFY    ESC: BACK", 11);
            itemHint.setPosition({menuBoxX + 18.f, promptY});
            itemHint.setFillColor(sf::Color(210, 215, 225));
            itemHint.setOutlineColor(sf::Color(0, 0, 0, 180));
            itemHint.setOutlineThickness(0.8f);
            window.draw(itemHint);
        } else {
            sf::Text menuHint(font, "1: Attack   2: Skill   3: Item   4: Defend   5: Inventory   6: Skill Tree", 10);
            menuHint.setPosition({menuBoxX + 18.f, promptY});
            menuHint.setFillColor(sf::Color(205, 215, 225));
            menuHint.setOutlineColor(sf::Color(0, 0, 0, 180));
            menuHint.setOutlineThickness(0.8f);
            window.draw(menuHint);
        }

        sf::Text fullScreenHint(font, "F11: FULLSCREEN", 9);
        fullScreenHint.setPosition({menuBoxX + menuBoxW - 165.f, promptY + 1.f});
        fullScreenHint.setFillColor(sf::Color(170, 185, 205));
        fullScreenHint.setOutlineColor(sf::Color(0, 0, 0, 180));
        fullScreenHint.setOutlineThickness(0.8f);
        window.draw(fullScreenHint);
    }

    if (presentFrame) window.display();
}

void BattleRenderer::render(const Battle& battle, const std::string& messageText) {
    renderBattle(battle, messageText, "", false);
}

void BattleRenderer::render(const GameController& game, const std::string& messageText,
                            bool skillMenuOpen, bool inventoryOpen, bool skillTreeOpen,
                            bool showVictory, bool showDefeat, bool itemMenuOpen) {
    if (showVictory || showDefeat) {
        const int result = showVictory ? 1 : 2;
        if (lastResultSound != result) playResultSound(showVictory);
        lastResultSound = result;
        renderResultScreen(messageText, showVictory, !game.getGauntlet().isRunComplete(),
                           game.getLastFightSummary());
        return;
    }

    const Battle* battle = game.getCurrentBattle();
    if (battle) {
        lastResultSound = 0;
        if (inventoryOpen) {
            renderInventory(game, messageText);
            return;
        }
        const Gauntlet& gauntlet = game.getGauntlet();
        setCurrentFloor(gauntlet.getCurrentFightNumber());

        if (skillTreeOpen) {
            renderBattle(*battle, messageText,
                "Fight " + std::to_string(gauntlet.getCurrentFightNumber()) +
                " of 8    Skill points: " + std::to_string(gauntlet.getSkillPointsAvailable()), false, false);
            // Draw the tree on top of the battle frame before presenting it.
            sf::RectangleShape panel({static_cast<float>(layoutSize.x) - 80.f,
                                      static_cast<float>(layoutSize.y) - 100.f});
            panel.setPosition({40.f, 35.f});
            panel.setFillColor(sf::Color(20, 20, 30, 245));
            panel.setOutlineColor(sf::Color(200, 200, 220));
            panel.setOutlineThickness(2.f);
            window.draw(panel);
            if (fontLoaded) {
                const SkillTree& tree = gauntlet.getPlayerSkillTree();
                const std::vector<SkillNode*> nodes = tree.getAllNodes();
                const std::vector<std::string> matches = tree.autocompleteSkills(skillSearchQuery);
                sf::Text heading(font, "SKILL TREE", 20);
                heading.setPosition({60.f, 52.f});
                heading.setFillColor(sf::Color(255, 215, 145));
                window.draw(heading);

                sf::Text points(font, std::to_string(gauntlet.getSkillPointsAvailable()) + " skill points available", 14);
                points.setPosition({390.f, 59.f});
                points.setFillColor(sf::Color(220, 220, 220));
                window.draw(points);

                sf::RectangleShape searchBox({680.f, 42.f});
                searchBox.setPosition({60.f, 91.f});
                searchBox.setFillColor(sf::Color(35, 39, 50));
                searchBox.setOutlineColor(sf::Color(130, 160, 205));
                searchBox.setOutlineThickness(1.f);
                window.draw(searchBox);
                const std::string searchValue = skillSearchQuery.empty() ? "type a skill prefix..." : skillSearchQuery;
                sf::Text searchText(font, "TRIE SEARCH  >  " + searchValue, 14);
                searchText.setPosition({74.f, 103.f});
                searchText.setFillColor(skillSearchQuery.empty()
                    ? sf::Color(170, 175, 190) : sf::Color(230, 240, 255));
                window.draw(searchText);

                sf::Text trieNote(font, "TRIE DEMO: filter by prefix here; this scales as the skill tree grows.", 9);
                trieNote.setPosition({62.f, 137.f});
                trieNote.setFillColor(sf::Color(173, 195, 218));
                window.draw(trieNote);

                int visibleSlot = 0;
                float rowY = 150.f;
                for (const SkillNode* node : nodes) {
                    if (std::find(matches.begin(), matches.end(), node->skillName) == matches.end()) continue;
                    ++visibleSlot;
                    std::string state;
                    sf::Color stateColor(155, 225, 165);
                    if (tree.isUnlocked(node->skillId)) {
                        state = "UNLOCKED";
                    } else if (!tree.canUnlock(node->skillId)) {
                        state = "LOCKED";
                        stateColor = sf::Color(220, 165, 145);
                    } else if (gauntlet.getSkillPointsAvailable() < node->pointCost) {
                        state = "NEEDS " + std::to_string(node->pointCost - gauntlet.getSkillPointsAvailable()) + " MORE POINT(S)";
                        stateColor = sf::Color(235, 205, 135);
                    } else {
                        state = "AVAILABLE";
                    }

                    sf::Text skillLine(font, std::to_string(visibleSlot) + ". " + node->skillName +
                        "  |  COST " + std::to_string(node->pointCost) + "  |  " + state, 15);
                    skillLine.setPosition({72.f, rowY});
                    skillLine.setFillColor(stateColor);
                    window.draw(skillLine);

                    std::string requirements = "Requires: ";
                    if (node->prerequisiteIds.empty()) {
                        requirements += "none";
                    } else {
                        for (std::size_t p = 0; p < node->prerequisiteIds.size(); ++p) {
                            if (p) requirements += ", ";
                            const auto prerequisite = std::find_if(nodes.begin(), nodes.end(), [&](const SkillNode* candidate) {
                                return candidate->skillId == node->prerequisiteIds[p];
                            });
                            requirements += prerequisite == nodes.end() ? "unknown" : (*prerequisite)->skillName;
                        }
                    }
                    const std::vector<std::string> dependents = tree.getDependentSkillNames(node->skillId);
                    requirements += "    |    Unlocks: ";
                    if (dependents.empty()) requirements += "none";
                    else {
                        for (std::size_t d = 0; d < dependents.size(); ++d) {
                            if (d) requirements += ", ";
                            requirements += dependents[d];
                        }
                    }
                    sf::Text graphLine(font, requirements, 12);
                    graphLine.setPosition({92.f, rowY + 26.f});
                    graphLine.setFillColor(sf::Color(205, 205, 215));
                    window.draw(graphLine);

                    rowY += 76.f;
                }
                if (visibleSlot == 0) {
                    sf::Text noMatches(font, "No skills match. Backspace to edit your search.", 15);
                    noMatches.setPosition({72.f, 155.f});
                    noMatches.setFillColor(sf::Color(235, 190, 150));
                    window.draw(noMatches);
                }
                sf::Text controls(font, "TYPE TO SEARCH  |  BACKSPACE: EDIT  |  1-4: UNLOCK  |  ESC: CLOSE  |  F11: FULLSCREEN", 10);
                controls.setPosition({60.f, static_cast<float>(layoutSize.y) - 83.f});
                controls.setFillColor(sf::Color(190, 200, 215));
                window.draw(controls);
            }
            window.display();
            return;
        }
        const std::string status = "FIGHT " + std::to_string(gauntlet.getCurrentFightNumber()) +
            "/8   SKILL PTS: " + std::to_string(gauntlet.getSkillPointsAvailable());
        renderBattle(*battle, messageText, status, skillMenuOpen, true, itemMenuOpen);
    } else {
        if (lastResultSound != 3) playResultSound(true);
        lastResultSound = 3;
        renderRunComplete(messageText, game.getLastFightSummary());
    }
}

// ═══════════════════════════════════════════════════════════════════════════
//  INVENTORY / LOOT / RESULT SCREENS
// ═══════════════════════════════════════════════════════════════════════════

void BattleRenderer::renderInventory(const GameController& game, const std::string& messageText) {
    const Gauntlet& gauntlet = game.getGauntlet();
    const std::vector<LootItem>& inventory = gauntlet.getLoot().getInventory();
    const std::vector<LootItem> loadout =
        gauntlet.getLoot().computeBestLoadout(gauntlet.getCarryCapacity());
    const Battle* battle = game.getCurrentBattle();

    window.clear(sf::Color(20, 35, 30));
    sf::RectangleShape panel({static_cast<float>(layoutSize.x) - 40.f,
                              static_cast<float>(layoutSize.y) - 40.f});
    panel.setPosition({20.f, 20.f});
    panel.setFillColor(sf::Color(20, 20, 30));
    panel.setOutlineColor(sf::Color::White);
    panel.setOutlineThickness(2.f);
    window.draw(panel);

    if (fontLoaded) {
        sf::Text title(font, "YOUR GEAR", 21);
        title.setPosition({40.f, 32.f});
        title.setFillColor(sf::Color(255, 220, 157));
        window.draw(title);

        std::string status = "Items you find are stored here. The best-fitting gear is equipped automatically.";
        if (battle) {
            status += " Current stats: ATK " + std::to_string(battle->getPlayer()->getAttackPower()) +
                " / DEF " + std::to_string(battle->getPlayer()->getDefense());
        }
        sf::Text statusText(font, status, 10);
        statusText.setPosition({40.f, 67.f});
        statusText.setFillColor(sf::Color(205, 210, 215));
        window.draw(statusText);

        const LootSystem& loot = gauntlet.getLoot();
        const std::string collectionStatus = "COLLECTED " + std::to_string(loot.getCollectionCount()) + "/" +
            std::to_string(loot.getCatalogSize()) + "   |   BLOOM POSITIVES " +
            std::to_string(loot.getBloomPositiveChecks()) + "   |   REPEATS FILTERED " +
            std::to_string(loot.getRepeatDropsFiltered());
        sf::Text collectionText(font, collectionStatus, 11);
        collectionText.setPosition({40.f, 94.f});
        collectionText.setFillColor(sf::Color(225, 205, 155));
        window.draw(collectionText);
        sf::Text bloomNote(font, "Bloom is a fast pre-check; the exact set confirms skips. False positives passed: " +
            std::to_string(loot.getBloomFalsePositives()), 8);
        bloomNote.setPosition({40.f, 111.f});
        bloomNote.setFillColor(sf::Color(170, 195, 177));
        window.draw(bloomNote);

        const float panelY = 126.f;
        const float panelHeight = 390.f;
        sf::RectangleShape ownedPanel({360.f, panelHeight});
        ownedPanel.setPosition({35.f, panelY});
        ownedPanel.setFillColor(sf::Color(28, 37, 47));
        ownedPanel.setOutlineColor(sf::Color(95, 135, 165));
        ownedPanel.setOutlineThickness(2.f);
        window.draw(ownedPanel);
        sf::RectangleShape equippedPanel({370.f, panelHeight});
        equippedPanel.setPosition({405.f, panelY});
        equippedPanel.setFillColor(sf::Color(29, 42, 36));
        equippedPanel.setOutlineColor(sf::Color(115, 160, 120));
        equippedPanel.setOutlineThickness(2.f);
        window.draw(equippedPanel);

        sf::Text inventoryTitle(font, "OWNED ITEMS", 15);
        inventoryTitle.setPosition({52.f, 138.f});
        inventoryTitle.setFillColor(sf::Color(155, 215, 245));
        window.draw(inventoryTitle);
        sf::Text ownedLegend(font, "WT=WEIGHT   ATK=ATTACK   DEF=DEFENSE", 9);
        ownedLegend.setPosition({52.f, 158.f});
        ownedLegend.setFillColor(sf::Color(165, 180, 195));
        window.draw(ownedLegend);
        sf::Text loadoutTitle(font, "AUTO-EQUIPPED", 15);
        loadoutTitle.setPosition({423.f, 138.f});
        loadoutTitle.setFillColor(sf::Color(175, 235, 165));
        window.draw(loadoutTitle);
        sf::Text loadoutLegend(font, "WT=WEIGHT   ATK=ATTACK   DEF=DEFENSE", 9);
        loadoutLegend.setPosition({423.f, 158.f});
        loadoutLegend.setFillColor(sf::Color(165, 190, 165));
        window.draw(loadoutLegend);

        int loadoutWeight = 0;
        int loadoutAttack = 0;
        int loadoutDefense = 0;
        int loadoutScore = 0;
        for (const LootItem& item : loadout) {
            loadoutWeight += item.weight;
            loadoutAttack += item.attackBonus;
            loadoutDefense += item.defenseBonus;
            loadoutScore += item.value();
        }

        if (inventory.empty()) {
            sf::Text emptyText(font, "Win fights to find gear.", 11);
            emptyText.setPosition({52.f, 184.f});
            emptyText.setFillColor(sf::Color(195, 200, 205));
            window.draw(emptyText);
        }
        float itemY = 178.f;
        for (const LootItem& item : inventory) {
            const bool equipped = std::find_if(loadout.begin(), loadout.end(), [&](const LootItem& selected) {
                return selected.id == item.id;
            }) != loadout.end();
            sf::RectangleShape itemRow({326.f, 22.f});
            itemRow.setPosition({50.f, itemY});
            itemRow.setFillColor(equipped ? sf::Color(42, 78, 66) : sf::Color(37, 44, 54));
            window.draw(itemRow);
            const std::string itemLine = std::string(equipped ? "* " : "  ") + item.name +
                "  WT:" + std::to_string(item.weight) + "  ATK:" + signedBonus(item.attackBonus) +
                "  DEF:" + signedBonus(item.defenseBonus);
            sf::Text itemText(font, itemLine, 10);
            itemText.setPosition({57.f, itemY + 5.f});
            itemText.setFillColor(equipped ? sf::Color(225, 250, 225) : sf::Color(210, 215, 220));
            window.draw(itemText);
            itemY += 24.f;
        }

        sf::Text ownedKey(font, "* Included in auto loadout", 9);
        ownedKey.setPosition({52.f, panelY + panelHeight - 23.f});
        ownedKey.setFillColor(sf::Color(185, 210, 195));
        window.draw(ownedKey);

        float loadoutY = 178.f;
        if (loadout.empty()) {
            sf::Text emptyText(font, "No gear fits yet.", 11);
            emptyText.setPosition({423.f, loadoutY});
            emptyText.setFillColor(sf::Color(195, 200, 205));
            window.draw(emptyText);
        }
        for (const LootItem& item : loadout) {
            sf::RectangleShape itemRow({336.f, 25.f});
            itemRow.setPosition({420.f, loadoutY});
            itemRow.setFillColor(sf::Color(42, 67, 48));
            window.draw(itemRow);
            const std::string itemLine = item.name + "  W" + std::to_string(item.weight) +
                "  WT:" + std::to_string(item.weight) + "  ATK:" + signedBonus(item.attackBonus) +
                "  DEF:" + signedBonus(item.defenseBonus);
            sf::Text itemText(font, itemLine, 10);
            itemText.setPosition({427.f, loadoutY + 5.f});
            itemText.setFillColor(sf::Color(230, 245, 225));
            window.draw(itemText);
            loadoutY += 28.f;
        }

        sf::RectangleShape summaryPanel({336.f, 102.f});
        summaryPanel.setPosition({420.f, panelY + panelHeight - 116.f});
        summaryPanel.setFillColor(sf::Color(22, 34, 28));
        summaryPanel.setOutlineColor(sf::Color(75, 115, 80));
        summaryPanel.setOutlineThickness(1.f);
        window.draw(summaryPanel);
        const float summaryY = panelY + panelHeight - 105.f;
        sf::Text capacityText(font, "CAPACITY  " + std::to_string(loadoutWeight) + " / " +
            std::to_string(gauntlet.getCarryCapacity()), 12);
        capacityText.setPosition({433.f, summaryY});
        capacityText.setFillColor(sf::Color::White);
        window.draw(capacityText);
        sf::Text bonusText(font, "BONUSES  ATK " + signedBonus(loadoutAttack) + "  DEF " +
            signedBonus(loadoutDefense), 11);
        bonusText.setPosition({433.f, summaryY + 25.f});
        bonusText.setFillColor(sf::Color(215, 230, 210));
        window.draw(bonusText);
        sf::Text scoreText(font, "GEAR SCORE " + std::to_string(loadoutScore) +
            "  (3 x ATK + 2 x DEF)", 10);
        scoreText.setPosition({433.f, summaryY + 48.f});
        scoreText.setFillColor(sf::Color(235, 210, 150));
        window.draw(scoreText);

        sf::Text footer(font, "Esc: Return to battle    F11: Fullscreen", 11);
        footer.setPosition({40.f, static_cast<float>(layoutSize.y) - 55.f});
        footer.setFillColor(sf::Color(180, 180, 180));
        window.draw(footer);
    }

    window.display();
}

void BattleRenderer::renderResultScreen(const std::string& messageText, bool playerWon,
                                        bool canChangeClass,
                                        const FightSummary& summary) {
    const sf::Color accent = playerWon ? sf::Color(115, 220, 145) : sf::Color(235, 115, 105);
    window.clear(playerWon ? sf::Color(18, 42, 30) : sf::Color(48, 22, 25));

    sf::RectangleShape panel({static_cast<float>(layoutSize.x) - 100.f, 350.f});
    panel.setPosition({50.f, (static_cast<float>(layoutSize.y) - 350.f) / 2.f});
    panel.setFillColor(sf::Color(20, 20, 30));
    panel.setOutlineColor(accent);
    panel.setOutlineThickness(3.f);
    window.draw(panel);

    if (fontLoaded) {
        sf::Text title(font, playerWon ? "VICTORY" : "DEFEAT", 28);
        title.setPosition({(static_cast<float>(layoutSize.x) - title.getLocalBounds().size.x) / 2.f, 190.f});
        title.setFillColor(accent);
        window.draw(title);

        std::vector<std::string> messageLines;
        std::istringstream messageWords(messageText);
        std::string word;
        std::string line;
        while (messageWords >> word) {
            const std::string candidate = line.empty() ? word : line + " " + word;
            sf::Text measured(font, candidate, 10);
            if (!line.empty() && measured.getLocalBounds().size.x > 650.f) {
                messageLines.push_back(line);
                line = word;
            } else {
                line = candidate;
            }
        }
        if (!line.empty()) messageLines.push_back(line);
        float messageY = 254.f;
        for (const std::string& messageLine : messageLines) {
            sf::Text message(font, messageLine, 10);
            message.setPosition({75.f, messageY});
            message.setFillColor(sf::Color(230, 230, 230));
            window.draw(message);
            messageY += 19.f;
        }

        const std::string summaryLine = "DAMAGE DEALT " + std::to_string(summary.damageDealt) +
            "    TAKEN " + std::to_string(summary.damageTaken) +
            "    DIRECT HEAL " + std::to_string(summary.healingReceived) +
            "    ITEMS " + std::to_string(summary.itemsUsed);
        sf::Text fightStats(font, summaryLine, 9);
        fightStats.setPosition({75.f, 322.f});
        fightStats.setFillColor(sf::Color(226, 207, 168));
        window.draw(fightStats);

        if (playerWon && canChangeClass) {
            sf::Text classHint(font, "1 Samurai  2 Psychic  3 Archer  4 Healer", 10);
            classHint.setPosition({75.f, 355.f});
            classHint.setFillColor(sf::Color(210, 210, 220));
            window.draw(classHint);
        }
        std::string unlockedSkills = "SKILLS UNLOCKED: ";
        if (summary.skillsUnlocked.empty()) unlockedSkills += "NONE";
        else {
            for (std::size_t i = 0; i < summary.skillsUnlocked.size(); ++i) {
                if (i) unlockedSkills += ", ";
                unlockedSkills += summary.skillsUnlocked[i];
            }
        }
        sf::Text skillStats(font, unlockedSkills, 8);
        skillStats.setPosition({75.f, 376.f});
        skillStats.setFillColor(sf::Color(191, 218, 198));
        window.draw(skillStats);

        sf::RectangleShape continueButton({360.f, 42.f});
        continueButton.setPosition({(static_cast<float>(layoutSize.x) - 360.f) / 2.f, 405.f});
        continueButton.setFillColor(sf::Color(40, 75, 66));
        continueButton.setOutlineColor(accent);
        continueButton.setOutlineThickness(2.f);
        window.draw(continueButton);

        const std::string transition = playerWon
            ? "PRESS SPACE: NEXT FIGHT"
            : "PRESS SPACE: RETRY FIGHT";
        sf::Text footer(font, transition, 10);
        footer.setPosition({(static_cast<float>(layoutSize.x) - footer.getLocalBounds().size.x) / 2.f,
                            421.f});
        footer.setFillColor(sf::Color::White);
        window.draw(footer);
    }

    window.display();
}

void BattleRenderer::renderRunComplete(const std::string& messageText, const FightSummary& summary) {
    window.clear(sf::Color(20, 35, 30));

    sf::RectangleShape panel({static_cast<float>(layoutSize.x) - 80.f, 250.f});
    panel.setPosition({40.f, (static_cast<float>(layoutSize.y) - 250.f) / 2.f});
    panel.setFillColor(sf::Color(20, 20, 30));
    panel.setOutlineColor(sf::Color::White);
    panel.setOutlineThickness(2.f);
    window.draw(panel);

    if (fontLoaded) {
        sf::Text title(font, "RUN COMPLETE", 24);
        title.setPosition({220.f, 220.f});
        title.setFillColor(sf::Color::White);
        window.draw(title);

        sf::Text message(font, messageText, 11);
        message.setPosition({70.f, 285.f});
        message.setFillColor(sf::Color(210, 210, 210));
        window.draw(message);
        sf::Text stats(font, "FINAL FIGHT  |  DEALT " + std::to_string(summary.damageDealt) +
            "  TAKEN " + std::to_string(summary.damageTaken) +
            "  HEAL " + std::to_string(summary.healingReceived) +
            "  ITEMS " + std::to_string(summary.itemsUsed), 9);
        stats.setPosition({70.f, 340.f});
        stats.setFillColor(sf::Color(226, 207, 168));
        window.draw(stats);
        std::string unlockedSkills = "SKILLS UNLOCKED: ";
        if (summary.skillsUnlocked.empty()) unlockedSkills += "NONE";
        else {
            for (std::size_t i = 0; i < summary.skillsUnlocked.size(); ++i) {
                if (i) unlockedSkills += ", ";
                unlockedSkills += summary.skillsUnlocked[i];
            }
        }
        sf::Text skillStats(font, unlockedSkills, 9);
        skillStats.setPosition({70.f, 365.f});
        skillStats.setFillColor(sf::Color(191, 218, 198));
        window.draw(skillStats);
    }

    window.display();
}

void BattleRenderer::renderTutorial() {
    window.clear(sf::Color(12, 20, 29));
    sf::RectangleShape frame({static_cast<float>(layoutSize.x) - 64.f,
                              static_cast<float>(layoutSize.y) - 64.f});
    frame.setPosition({32.f, 32.f});
    frame.setFillColor(sf::Color(25, 31, 40));
    frame.setOutlineColor(sf::Color(205, 157, 86));
    frame.setOutlineThickness(2.f);
    window.draw(frame);
    sf::RectangleShape accent({static_cast<float>(layoutSize.x) - 68.f, 4.f});
    accent.setPosition({34.f, 34.f});
    accent.setFillColor(sf::Color(239, 185, 98));
    window.draw(accent);
    if (fontLoaded) {
        sf::Text title(font, "FIRST BATTLE FIELD GUIDE", 21);
        title.setPosition({70.f, 59.f});
        title.setFillColor(sf::Color(255, 218, 157));
        window.draw(title);
        const std::array<std::string, 6> topics = {
            "01  YOUR TURN  |  1 Attack, 2 Skills, 3 Items, 4 Defend.",
            "02  SPEED ORDER  |  Faster fighter acts first; see the strip.",
            "03  ACTION LOG  |  Recent actions show damage and healing.",
            "04  POTION  |  Review HP restored; 1 confirms, Esc cancels.",
            "05  GEAR + TREE  |  5 Gear, 6 Skill Tree with Trie prefix search.",
            "06  COURSE DSA  |  Bloom pre-check, then exact repeat confirmation."
        };
        float y = 128.f;
        for (std::size_t i = 0; i < topics.size(); ++i) {
            sf::RectangleShape row({static_cast<float>(layoutSize.x) - 132.f, 48.f});
            row.setPosition({66.f, y - 7.f});
            row.setFillColor(i % 2 == 0 ? sf::Color(34, 45, 55) : sf::Color(29, 39, 49));
            window.draw(row);
            sf::Text topic(font, topics[i], 10);
            topic.setPosition({80.f, y + 7.f});
            topic.setFillColor(sf::Color(225, 231, 236));
            window.draw(topic);
            y += 59.f;
        }
        sf::Text footer(font, "PRESS SPACE TO START THE GAUNTLET  |  ESC TO SKIP  |  F11 FULLSCREEN", 9);
        footer.setPosition({69.f, static_cast<float>(layoutSize.y) - 68.f});
        footer.setFillColor(sf::Color(239, 199, 129));
        window.draw(footer);
    }
    window.display();
}

// ═══════════════════════════════════════════════════════════════════════════
//  MAIN MENU, LEADERBOARD, HELP, MAP & INPUT
// ═══════════════════════════════════════════════════════════════════════════

FrontendChoice BattleRenderer::showMainMenu(bool hasSavedGame) {
    enum class Screen { MAIN, CLASSES, HELP, LEADERBOARD };
    Screen screen = Screen::MAIN;
    int mainSelection = 0;
    int classSelection = 0;
    int helpPage = 0;
    const std::array<ClassType, 4> types = {
        ClassType::SAMURAI, ClassType::PYSCHIC, ClassType::ARCHER, ClassType::HEALER
    };
    const std::array<std::string, 4> names = {"SAMURAI", "PSYCHIC", "ARCHER", "HEALER"};
    const std::array<std::array<int, 5>, 4> stats = {{{120, 30, 18, 12, 8}, {80, 60, 22, 5, 10},
        {95, 40, 16, 8, 14}, {100, 50, 10, 7, 9}}};

    auto chooseMain = [&]() -> FrontendChoice {
        if (mainSelection == 0) { screen = Screen::CLASSES; return FrontendChoice::EXIT; }
        if (mainSelection == 1 && hasSavedGame) return FrontendChoice::LOAD_GAME;
        if (mainSelection == 2) { screen = Screen::LEADERBOARD; return FrontendChoice::EXIT; }
        if (mainSelection == 3) { screen = Screen::HELP; helpPage = 0; }
        return FrontendChoice::EXIT;
    };

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                return FrontendChoice::EXIT;
            }
            if (event->is<sf::Event::Resized>()) {
                updateViewport();
                continue;
            }
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::F11) {
                    toggleFullscreen();
                } else if (key->code == sf::Keyboard::Key::Escape) {
                    if (screen == Screen::MAIN) return FrontendChoice::EXIT;
                    screen = Screen::MAIN;
                } else if (screen == Screen::MAIN) {
                    if (key->code == sf::Keyboard::Key::Up || key->code == sf::Keyboard::Key::W)
                        mainSelection = (mainSelection + 3) % 4;
                    else if (key->code == sf::Keyboard::Key::Down || key->code == sf::Keyboard::Key::S)
                        mainSelection = (mainSelection + 1) % 4;
                    else if (key->code == sf::Keyboard::Key::Enter || key->code == sf::Keyboard::Key::Space) {
                        const FrontendChoice result = chooseMain();
                        if (result != FrontendChoice::EXIT || (mainSelection == 1 && hasSavedGame)) return result;
                    }
                } else if (screen == Screen::LEADERBOARD) {
                    if (key->code == sf::Keyboard::Key::Escape || key->code == sf::Keyboard::Key::Space ||
                        key->code == sf::Keyboard::Key::Enter) {
                        screen = Screen::MAIN;
                    }
                } else if (screen == Screen::CLASSES) {
                    if (key->code == sf::Keyboard::Key::Left || key->code == sf::Keyboard::Key::A)
                        classSelection = (classSelection + 3) % 4;
                    else if (key->code == sf::Keyboard::Key::Right || key->code == sf::Keyboard::Key::D)
                        classSelection = (classSelection + 1) % 4;
                    else if (key->code == sf::Keyboard::Key::Num1) return FrontendChoice::NEW_SAMURAI;
                    else if (key->code == sf::Keyboard::Key::Num2) return FrontendChoice::NEW_PSYCHIC;
                    else if (key->code == sf::Keyboard::Key::Num3) return FrontendChoice::NEW_ARCHER;
                    else if (key->code == sf::Keyboard::Key::Num4) return FrontendChoice::NEW_HEALER;
                    else if (key->code == sf::Keyboard::Key::Enter || key->code == sf::Keyboard::Key::Space)
                        return static_cast<FrontendChoice>(static_cast<int>(FrontendChoice::NEW_SAMURAI) + classSelection);
                } else {
                    if (key->code == sf::Keyboard::Key::Left || key->code == sf::Keyboard::Key::A ||
                        key->code == sf::Keyboard::Key::PageUp)
                        helpPage = (helpPage + 3) % 4;
                    else if (key->code == sf::Keyboard::Key::Right || key->code == sf::Keyboard::Key::D ||
                             key->code == sf::Keyboard::Key::PageDown)
                        helpPage = (helpPage + 1) % 4;
                }
            }
            if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouse->button != sf::Mouse::Button::Left) continue;
                const sf::Vector2f mousePosition = window.mapPixelToCoords(mouse->position);
                const float mx = mousePosition.x;
                const float my = mousePosition.y;
                if (screen == Screen::MAIN) {
                    for (int i = 0; i < 4; ++i) {
                        float y = 265.f;
                        if (i == 1) y = 325.f;
                        else if (i == 2) y = 395.f;
                        else if (i == 3) y = 455.f;
                        if (mx >= 65.f && mx <= 365.f && my >= y && my <= y + 46.f) {
                            mainSelection = i;
                            const FrontendChoice result = chooseMain();
                            if (result != FrontendChoice::EXIT || (i == 1 && hasSavedGame)) return result;
                            break;
                        }
                    }
                } else if (screen == Screen::LEADERBOARD) {
                    if (my > 500.f || my < 70.f) screen = Screen::MAIN;
                } else if (screen == Screen::CLASSES) {
                    for (int i = 0; i < 4; ++i) {
                        const float x = 18.f + i * 192.f;
                        if (mx >= x && mx <= x + 180.f && my >= 112.f && my <= 525.f)
                            return static_cast<FrontendChoice>(static_cast<int>(FrontendChoice::NEW_SAMURAI) + i);
                    }
                } else if (my > 550.f && mx < 160.f) {
                    helpPage = (helpPage + 3) % 4;
                } else if (my > 550.f && mx > 640.f) {
                    helpPage = (helpPage + 1) % 4;
                }
            }
        }

        drawMenuBackground();
        if (screen == Screen::MAIN) {
            sf::RectangleShape panel({350.f, 520.f});
            panel.setPosition({40.f, 38.f});
            panel.setFillColor(sf::Color(25, 21, 22, 225));
            panel.setOutlineColor(sf::Color(191, 147, 82));
            panel.setOutlineThickness(2.f);
            window.draw(panel);
            drawMenuText("ASHEN GATE", 27, 66.f, 75.f, sf::Color(255, 215, 145));
            drawMenuText("THE EIGHTFOLD GAUNTLET", 11, 68.f, 115.f);
            drawMenuText("Choose your path", 15, 68.f, 215.f, sf::Color(215, 202, 175));
            drawMenuButton("NEW GAME", sf::FloatRect({65.f, 265.f}, {300.f, 46.f}), mainSelection == 0);
            drawMenuButton("LOAD GAME", sf::FloatRect({65.f, 325.f}, {300.f, 46.f}),
                           mainSelection == 1 && hasSavedGame);
            drawMenuText(hasSavedGame ? "Continue saved run" : "No savedgame yet",
                         10, 75.f, 373.f, sf::Color(210, 196, 165));
            drawMenuButton("HALL OF FAME (AVL)", sf::FloatRect({65.f, 395.f}, {300.f, 46.f}), mainSelection == 2);
            drawMenuButton("HELP", sf::FloatRect({65.f, 455.f}, {300.f, 46.f}), mainSelection == 3);
            drawMenuText("W/S OR ARROWS · ENTER · F11 FULLSCREEN", 10, 68.f, 528.f,
                         sf::Color(210, 196, 165));
        } else if (screen == Screen::LEADERBOARD) {
            sf::RectangleShape panel({752.f, 550.f});
            panel.setPosition({24.f, 22.f});
            panel.setFillColor(sf::Color(25, 21, 22, 245));
            panel.setOutlineColor(sf::Color(191, 147, 82));
            panel.setOutlineThickness(2.f);
            window.draw(panel);

            drawMenuText("HALL OF FAME (AVL TREE LEADERBOARD)", 18, 110.f, 40.f, sf::Color(255, 215, 145));
            drawMenuText("Self-balancing AVL Tree guarantees O(log N) leaderboard indexing via LL/RR/LR/RL rotations.",
                         11, 40.f, 75.f, sf::Color(202, 192, 169));

            sf::RectangleShape tableHeader({710.f, 32.f});
            tableHeader.setPosition({45.f, 105.f});
            tableHeader.setFillColor(sf::Color(45, 36, 30));
            tableHeader.setOutlineColor(sf::Color(140, 105, 55));
            tableHeader.setOutlineThickness(1.f);
            window.draw(tableHeader);

            drawMenuText("RANK", 12, 60.f, 113.f, sf::Color(255, 220, 157));
            drawMenuText("SCORE", 12, 145.f, 113.f, sf::Color(255, 220, 157));
            drawMenuText("HERO SUMMARY & GAUNTLET RUN PERFORMANCE", 12, 260.f, 113.f, sf::Color(255, 220, 157));

            AVLTree<int, std::string> leaderboardTree;
            leaderboardTree.insert(2850, "Aranya (Lv.8 Samurai) - GAUNTLET CHAMPION [VICTORY]");
            leaderboardTree.insert(2120, "Vael Slayer (Lv.7 Psychic) - Defeated on Floor 7");
            leaderboardTree.insert(1640, "Swift Wind (Lv.5 Archer) - Floor 5 Explorer");
            leaderboardTree.insert(1220, "Seraph (Lv.4 Healer) - Mini-Boss Ren Vanquished");
            leaderboardTree.insert(890, "Stormblade (Lv.3 Samurai) - Floor 3 Combatant");

            if (hasSavedGame) {
                leaderboardTree.insert(1500, "Active Challenger - Run In Progress (savedgame.bin)");
            }

            int rank = 1;
            float rowY = 148.f;
            leaderboardTree.forEachDescending([&](const int& score, const std::string& desc) {
                if (rank > 7) return;
                sf::RectangleShape rowBox({710.f, 44.f});
                rowBox.setPosition({45.f, rowY});
                rowBox.setFillColor(rank % 2 == 1 ? sf::Color(35, 28, 25, 230) : sf::Color(28, 24, 22, 230));
                rowBox.setOutlineColor(rank == 1 ? sf::Color(255, 215, 115) : sf::Color(70, 55, 45));
                rowBox.setOutlineThickness(rank == 1 ? 2.f : 1.f);
                window.draw(rowBox);

                const sf::Color rankColor = rank == 1 ? sf::Color(255, 215, 115)
                                          : rank == 2 ? sf::Color(220, 220, 230)
                                          : rank == 3 ? sf::Color(205, 127, 50)
                                                      : sf::Color(180, 170, 155);

                drawMenuText("#" + std::to_string(rank), 13, 62.f, rowY + 12.f, rankColor);
                drawMenuText(std::to_string(score) + " pts", 13, 145.f, rowY + 12.f, sf::Color(255, 239, 201));
                drawMenuText(desc, 11, 260.f, rowY + 14.f, sf::Color(230, 220, 195));

                rowY += 50.f;
                rank++;
            });

            sf::RectangleShape noteBox({710.f, 42.f});
            noteBox.setPosition({45.f, 505.f});
            noteBox.setFillColor(sf::Color(18, 16, 17, 240));
            noteBox.setOutlineColor(sf::Color(140, 105, 55));
            noteBox.setOutlineThickness(1.f);
            window.draw(noteBox);
            drawMenuText("PRESS ESC OR SPACE TO RETURN TO MAIN MENU", 11, 165.f, 517.f, sf::Color(255, 215, 145));
        } else if (screen == Screen::CLASSES) {
            sf::RectangleShape panel({770.f, 540.f});
            panel.setPosition({15.f, 28.f});
            panel.setFillColor(sf::Color(25, 21, 22, 235));
            panel.setOutlineColor(sf::Color(191, 147, 82));
            panel.setOutlineThickness(2.f);
            window.draw(panel);
            drawMenuText("CHOOSE YOUR CLASS", 24, 244.f, 49.f, sf::Color(255, 215, 145));
            const std::array<std::string, 5> labels = {"HP", "MANA", "ATTACK", "DEFENSE", "SPEED"};
            for (int i = 0; i < 4; ++i) {
                const float x = 18.f + i * 192.f;
                sf::RectangleShape card({180.f, 410.f});
                card.setPosition({x, 112.f});
                card.setFillColor(i == classSelection ? sf::Color(72, 54, 42, 245) : sf::Color(38, 34, 34, 238));
                card.setOutlineColor(i == classSelection ? sf::Color(246, 195, 106) : sf::Color(130, 108, 78));
                card.setOutlineThickness(i == classSelection ? 3.f : 1.f);
                window.draw(card);
                drawClassPortrait(types[i], x + 38.f, 137.f, 104.f);
                drawMenuText(names[i], 14, x + 10.f, 248.f, sf::Color(255, 215, 145));
                for (int row = 0; row < 5; ++row) {
                    drawMenuText(labels[row], 12, x + 12.f, 291.f + row * 35.f, sf::Color(202, 192, 169));
                    drawMenuText(std::to_string(stats[i][row]), 13, x + 128.f, 290.f + row * 35.f,
                                 sf::Color(255, 239, 201));
                }
                drawMenuText("SELECT " + std::to_string(i + 1), 11, x + 18.f, 481.f,
                             i == classSelection ? sf::Color(255, 215, 145) : sf::Color(190, 178, 157));
            }
            drawMenuText("LEFT/RIGHT OR 1-4 TO CHOOSE · ESC BACK · F11 FULLSCREEN", 11, 150.f, 540.f);
        } else {
            sf::RectangleShape panel({752.f, 550.f});
            panel.setPosition({24.f, 22.f});
            panel.setFillColor(sf::Color(25, 21, 22, 240));
            panel.setOutlineColor(sf::Color(191, 147, 82));
            panel.setOutlineThickness(2.f);
            window.draw(panel);
            const std::array<std::string, 4> titles = {
                "HOW TO PLAY", "THE FOUR CLASSES", "GAME FEATURES", "DATA STRUCTURES / OOP"
            };
            drawMenuText(titles[helpPage], 20, 180.f, 42.f, sf::Color(255, 215, 145));
            const std::array<std::string, 13> page0 = {
                "THE RUN", "Win eight 1v1 fights; fight 8 is the final challenge.",
                "Enemy level rises every two fights. A loss restarts that fight.",
                "Win gains +2 ATK, +1 DEF, +8 max HP and +1 level.",
                "Earn 1 skill point on fights 1-5; 2 points on fights 6-8.",
                "Wins drop up to 2 items; carry capacity grows by 2 each fight.",
                "", "IN BATTLE", "1 Attack  2 Skill  3 Item menu  4 Defend",
                "5 Gear  6 Skill Tree. Confirm a potion before spending your turn.",
                "The speed strip shows who acts first; recent actions stay in the log.",
                "After each result, Space opens the map; confirm to go on or retry.",
                "Load resumes at the next fight; a closed mid-fight starts afresh."
            };
            const std::array<std::string, 13> page1 = {
                "CLASS       HP  MP  ATK  DEF  SPD", "SAMURAI    120  30   18   12    8",
                "PSYCHIC     80  60   22    5   10", "ARCHER      95  40   16    8   14",
                "HEALER     100  50   10    7    9", "",
                "SAMURAI: Power Strike / Iron Will / Berserk / Execute.",
                "PSYCHIC: Bolt / Mind Shatter / Mana Surge / Psychic Storm.",
                "ARCHER: Piercing Shot / Multi-Shot / Eagle Eye / Death Mark.",
                "HEALER: Heal / Smite / Regen / Full Restore.",
                "Sprites appear beside each stat row and on the class cards.",
                "Every class starts with its root skill; unlock more in Skill Tree.", ""
            };
            const std::array<std::string, 13> page2 = {
                "Eight-fight gauntlet, rematches and enemy scaling [Gauntlet].",
                "Four playable classes; change class after a victory [inheritance].",
                "Skills, enemy choices and status effects [virtual dispatch, EnemyAI].",
                "Speed-based turn order [custom max-heap, TurnManager].",
                "Stun skips; Healer Regen ticks [StatusEffect]. Poison is defined, unused.",
                "Unlockable skills with prerequisites and capstones [DAG, SkillTree].",
                "Skill prefix search is backed by a Trie; the overlay shows matches.",
                "Loot uses a Bloom pre-check, then an exact set confirms repeats.",
                "Best gear under carry capacity [0/1 knapsack, dynamic programming].",
                "Equipment applies stat changes through polymorphic modifiers.",
                "Action history and ordered battle messages [stack, FIFO queue].",
                "Autosaved class, progress, unlocked skills and loot [file I/O, serialization].",
                "Title/menu, gauntlet map, overlays, hit animation and sound [SFML]."
            };
            const std::array<std::string, 13> page3 = {
                "IMPLEMENTED COURSE CONCEPTS", "[vector] dynamic arrays for inventory, effects and skills.",
                "[custom max-heap] selects the next combatant by speed.",
                "[DAG + adjacency list] stores prerequisites and lists dependent skills.",
                "[unordered_map] skill-ID lookup; [Trie] prefix autocomplete.",
                "[0/1 knapsack + DP] optimizes the carried equipment loadout.",
                "[Bloom filter + unordered_set] screens and exactly confirms repeat loot.",
                "[rand()] selects enemy classes and shuffles loot candidates.",
                "[stack / LIFO] stores recent actions; [FIFO queue] stores events.",
                "[std::map] maps classes to front/back sprite textures.",
                "[inheritance] class/effect families; [polymorphism] virtual actions.",
                "[abstraction + encapsulation] public interfaces and private state.",
                "[composition + RAII / unique_ptr] equipment and safe ownership."
            };
            const auto& lines = helpPage == 0 ? page0 : (helpPage == 1 ? page1 : (helpPage == 2 ? page2 : page3));
            const unsigned int bodySize = (helpPage == 2 || helpPage == 3) ? 13 : 14;
            const float lineHeight = 29.f;
            auto wrapText = [&](const std::string& value, float maxWidth) {
                std::vector<std::string> wrapped;
                if (value.empty()) return wrapped;
                std::istringstream words(value);
                std::string word;
                std::string current;
                while (words >> word) {
                    const std::string candidate = current.empty() ? word : current + " " + word;
                    sf::Text measured(font, candidate, bodySize);
                    if (fontLoaded && !current.empty() && measured.getLocalBounds().size.x > maxWidth) {
                        wrapped.push_back(current);
                        current = word;
                    } else {
                        current = candidate;
                    }
                }
                if (!current.empty()) wrapped.push_back(current);
                return wrapped;
            };
            float textY = 95.f;
            for (std::size_t i = 0; i < lines.size(); ++i) {
                float textX = 56.f;
                if (helpPage == 1 && i >= 1 && i <= 4) {
                    drawClassPortrait(types[i - 1], 40.f, textY - 3.f, 24.f);
                    textX = 84.f;
                }
                const std::vector<std::string> wrapped = wrapText(lines[i], 728.f - textX);
                if (wrapped.empty()) {
                    textY += lineHeight * 0.55f;
                    continue;
                }
                const sf::Color color = (i == 0 || lines[i].find("CONCEPTS") != std::string::npos ||
                                         lines[i] == "IN BATTLE")
                    ? sf::Color(255, 215, 145) : sf::Color(235, 224, 201);
                for (const std::string& line : wrapped) {
                    drawMenuText(line, bodySize, textX, textY, color);
                    textY += lineHeight;
                }
            }
            drawMenuText("A/LEFT: PREV   D/RIGHT: NEXT   ESC: BACK   F11: FULLSCREEN", 11, 85.f, 558.f,
                         sf::Color(210, 196, 165));
        }
        window.display();
    }
    return FrontendChoice::EXIT;
}

void BattleRenderer::drawBranchingMapGraph(const GameController& game) {
    window.clear(sf::Color(18, 16, 20));
    const float width = static_cast<float>(layoutSize.x);

    drawMenuText("TACTICAL GAUNTLET DAG (GRAPH & BFS/DIJKSTRA PATHING)", 16, 35.f, 16.f, sf::Color(255, 220, 157));
    drawMenuText("Directed Acyclic Graph · Adjacency Lists · BFS Reachability · Dijkstra Safest Path", 10, 36.f, 38.f, sf::Color(190, 180, 160));

    sf::RectangleShape mapPanel({width - 50.f, 410.f});
    mapPanel.setPosition({25.f, 58.f});
    mapPanel.setFillColor(sf::Color(24, 22, 28, 245));
    mapPanel.setOutlineColor(sf::Color(140, 105, 55));
    mapPanel.setOutlineThickness(1.5f);
    window.draw(mapPanel);

    for (int f = 0; f <= 8; ++f) {
        const float fx = 65.f + f * 78.f;
        sf::VertexArray guide(sf::PrimitiveType::Lines, 2);
        guide[0].position = {fx, 65.f};
        guide[0].color = sf::Color(55, 48, 60, 100);
        guide[1].position = {fx, 435.f};
        guide[1].color = sf::Color(55, 48, 60, 100);
        window.draw(guide);

        drawMenuText("F" + std::to_string(f), 10, fx - 8.f, 65.f, sf::Color(150, 140, 130, 180));
    }

    const BranchingMap& bMap = game.getGauntlet().getBranchingMap();
    const auto& allNodes = bMap.getAllNodes();
    const int currentNodeId = bMap.getCurrentNodeId();

    const std::array<sf::Vector2f, 17> nodePos = {{{65.f, 250.f},
        {143.f, 185.f}, {143.f, 315.f},
        {221.f, 135.f}, {221.f, 250.f}, {221.f, 365.f},
        {299.f, 185.f}, {299.f, 315.f},
        {377.f, 250.f},
        {455.f, 185.f}, {455.f, 315.f},
        {533.f, 135.f}, {533.f, 250.f}, {533.f, 365.f},
        {611.f, 185.f}, {611.f, 315.f},
        {689.f, 250.f}}};

    auto dijkstraRes = bMap.dijkstraSafestPath(currentNodeId, 16);
    const auto& dijkstraPath = dijkstraRes.second;
    std::set<std::pair<int, int>> dijkstraEdges;
    for (std::size_t i = 0; i + 1 < dijkstraPath.size(); ++i) {
        dijkstraEdges.insert({dijkstraPath[i], dijkstraPath[i + 1]});
    }

    for (const auto& node : allNodes) {
        if (node.id < 0 || node.id >= static_cast<int>(nodePos.size())) continue;
        for (int nextId : node.outgoingEdges) {
            if (nextId < 0 || nextId >= static_cast<int>(nodePos.size())) continue;
            const bool isDijkstraEdge = dijkstraEdges.count({node.id, nextId}) > 0;
            const sf::Color edgeColor = isDijkstraEdge ? sf::Color(65, 240, 135, 235)
                                                      : sf::Color(90, 80, 75, 140);

            sf::VertexArray line(sf::PrimitiveType::Lines, 2);
            line[0].position = nodePos[node.id];
            line[0].color = edgeColor;
            line[1].position = nodePos[nextId];
            line[1].color = edgeColor;
            window.draw(line);

            if (isDijkstraEdge) {
                sf::VertexArray glow(sf::PrimitiveType::Lines, 2);
                glow[0].position = nodePos[node.id] + sf::Vector2f(0.f, 1.f);
                glow[0].color = sf::Color(65, 240, 135, 180);
                glow[1].position = nodePos[nextId] + sf::Vector2f(0.f, 1.f);
                glow[1].color = sf::Color(65, 240, 135, 180);
                window.draw(glow);
            }
        }
    }

    const auto availableNext = bMap.getAvailableNextRooms();
    std::set<int> nextSet(availableNext.begin(), availableNext.end());
    const auto reachableNodes = bMap.getReachableNodes(currentNodeId);

    for (const auto& node : allNodes) {
        if (node.id < 0 || node.id >= static_cast<int>(nodePos.size())) continue;
        const sf::Vector2f pos = nodePos[node.id];
        const float radius = (node.type == RoomType::FINAL_BOSS || node.type == RoomType::MINI_BOSS) ? 17.f : 14.f;

        if (node.id == currentNodeId) {
            sf::CircleShape glow(radius + 6.f);
            glow.setOrigin({radius + 6.f, radius + 6.f});
            glow.setPosition(pos);
            glow.setFillColor(sf::Color(255, 215, 60, 60));
            glow.setOutlineColor(sf::Color(255, 220, 80));
            glow.setOutlineThickness(2.5f);
            window.draw(glow);
        } else if (nextSet.count(node.id) > 0) {
            sf::CircleShape nextRing(radius + 4.f);
            nextRing.setOrigin({radius + 4.f, radius + 4.f});
            nextRing.setPosition(pos);
            nextRing.setFillColor(sf::Color::Transparent);
            nextRing.setOutlineColor(sf::Color(255, 200, 50, 200));
            nextRing.setOutlineThickness(1.5f);
            window.draw(nextRing);
        }

        sf::CircleShape circle(radius);
        circle.setOrigin({radius, radius});
        circle.setPosition(pos);

        sf::Color fillColor = sf::Color(80, 130, 200);
        switch (node.type) {
            case RoomType::START: fillColor = sf::Color(65, 160, 230); break;
            case RoomType::BATTLE: fillColor = sf::Color(75, 125, 195); break;
            case RoomType::ELITE: fillColor = sf::Color(210, 55, 55); break;
            case RoomType::REST: fillColor = sf::Color(45, 185, 95); break;
            case RoomType::MYSTERY: fillColor = sf::Color(150, 75, 205); break;
            case RoomType::MINI_BOSS: fillColor = sf::Color(235, 175, 30); break;
            case RoomType::FINAL_BOSS: fillColor = sf::Color(230, 35, 35); break;
        }
        if (node.cleared && node.id != currentNodeId) {
            fillColor.r = static_cast<std::uint8_t>(fillColor.r * 0.5f);
            fillColor.g = static_cast<std::uint8_t>(fillColor.g * 0.5f);
            fillColor.b = static_cast<std::uint8_t>(fillColor.b * 0.5f);
        }
        circle.setFillColor(fillColor);
        circle.setOutlineColor(node.cleared ? sf::Color(118, 226, 143) : sf::Color(220, 200, 170));
        circle.setOutlineThickness(1.5f);
        window.draw(circle);

        std::string label = "B";
        if (node.type == RoomType::START) label = "S";
        else if (node.type == RoomType::REST) label = "R";
        else if (node.type == RoomType::ELITE) label = "E";
        else if (node.type == RoomType::MYSTERY) label = "?";
        else if (node.type == RoomType::MINI_BOSS) label = "MB";
        else if (node.type == RoomType::FINAL_BOSS) label = "BOSS";

        drawMenuText(label, label.size() > 2 ? 8 : 10, pos.x - (label.size() * 3.5f), pos.y - 6.f, sf::Color(255, 255, 255));
        drawMenuText("W:" + std::to_string(node.dangerWeight), 9, pos.x - 10.f, pos.y + radius + 2.f, sf::Color(180, 170, 150));
    }

    drawMenuText("[S] Start  [B] Battle  [E] Elite  [R] Rest  [?] Mystery  [MB] Mini-Boss  [BOSS] Final Boss  |  -- Dijkstra Path",
                 10, 35.f, 442.f, sf::Color(220, 210, 185));

    sf::RectangleShape promptPanel({width - 50.f, 105.f});
    promptPanel.setPosition({25.f, 475.f});
    promptPanel.setFillColor(sf::Color(20, 20, 27, 245));
    promptPanel.setOutlineColor(sf::Color(218, 181, 112));
    promptPanel.setOutlineThickness(2.f);
    window.draw(promptPanel);

    const MapNode* currNode = bMap.getCurrentNode();
    const std::string currName = currNode ? currNode->name : "Room " + std::to_string(currentNodeId);
    drawMenuText("CURRENT ROOM: " + currName + " (Floor " + std::to_string(currNode ? currNode->floor : 0) + ", ID " + std::to_string(currentNodeId) + ")",
                 13, 38.f, 486.f, sf::Color(255, 220, 157));

    std::string dijkstraStr = "DIJKSTRA SAFEST PATH: Risk " + std::to_string(dijkstraRes.first) + " [Path: ";
    for (std::size_t i = 0; i < dijkstraPath.size(); ++i) {
        dijkstraStr += std::to_string(dijkstraPath[i]);
        if (i + 1 < dijkstraPath.size()) dijkstraStr += "->";
    }
    dijkstraStr += "]";
    drawMenuText(dijkstraStr, 11, 38.f, 510.f, sf::Color(80, 240, 140));

    drawMenuText("BFS REACHABILITY: " + std::to_string(reachableNodes.size()) + " forward rooms reachable ahead",
                 11, 38.f, 532.f, sf::Color(202, 192, 169));

    drawMenuText("SPACE: ENTER FIGHT   TAB: SWITCH TO ARTWORK VIEW   F11: FULLSCREEN",
                 11, 38.f, 554.f, sf::Color(255, 215, 145));

    window.display();
}

void BattleRenderer::renderGauntletMap(const GameController& game, const std::string& prompt) {
    if (showDagTacticalMap) {
        drawBranchingMapGraph(game);
        return;
    }

    window.clear(sf::Color(24, 20, 18));
    const float width = static_cast<float>(layoutSize.x);
    const float height = static_cast<float>(layoutSize.y);
    const float maxMapWidth = width - 40.f;
    const float maxMapHeight = height - 200.f;

    drawMenuText("THE EIGHTFOLD GAUNTLET", 18, 168.f, 24.f, sf::Color(255, 220, 157));
    if (gauntletMapBackgroundLoaded) {
        const sf::Vector2u textureSize = gauntletMapBackground.getSize();
        const float scale = std::min(maxMapWidth / static_cast<float>(textureSize.x),
                                     maxMapHeight / static_cast<float>(textureSize.y));
        const float mapWidth = textureSize.x * scale;
        const float mapHeight = textureSize.y * scale;
        const float mapX = (width - mapWidth) / 2.f;
        const float mapY = 66.f + (maxMapHeight - mapHeight) / 2.f;
        sf::Sprite map(gauntletMapBackground);
        map.setScale({scale, scale});
        map.setPosition({mapX, mapY});
        window.draw(map);

        const std::array<sf::Vector2f, 8> nodes = {{{108.f, 274.f}, {240.f, 146.f},
            {360.f, 274.f}, {485.f, 146.f}, {636.f, 274.f}, {758.f, 146.f},
            {891.f, 274.f}, {1026.f, 146.f}}};
        const int currentFight = game.getGauntlet().getCurrentFightNumber();
        const bool complete = game.getGauntlet().isRunComplete();
        for (int i = 0; i < 8; ++i) {
            const bool cleared = complete || i + 1 < currentFight;
            const bool current = !complete && i + 1 == currentFight;
            if (!cleared && !current) continue;
            const sf::Vector2f center(mapX + nodes[i].x * scale, mapY + nodes[i].y * scale);
            const float radius = std::max(12.f, 21.f * scale);
            sf::CircleShape marker(radius);
            marker.setOrigin({radius, radius});
            marker.setPosition(center);
            marker.setFillColor(sf::Color::Transparent);
            marker.setOutlineThickness(std::max(2.f, 4.f * scale));
            marker.setOutlineColor(cleared ? sf::Color(118, 226, 143, 230)
                                           : sf::Color(255, 221, 116, 245));
            window.draw(marker);
        }
    } else {
        sf::RectangleShape fallback({maxMapWidth, maxMapHeight});
        fallback.setPosition({20.f, 66.f});
        fallback.setFillColor(sf::Color(56, 46, 36));
        fallback.setOutlineColor(sf::Color(191, 147, 82));
        fallback.setOutlineThickness(2.f);
        window.draw(fallback);
        drawMenuText("Map image missing: assets/backgrounds/gauntlet_map.png", 11, 50.f, 180.f);
    }

    sf::RectangleShape promptPanel({width - 80.f, 108.f});
    promptPanel.setPosition({40.f, height - 150.f});
    promptPanel.setFillColor(sf::Color(20, 20, 27, 245));
    promptPanel.setOutlineColor(sf::Color(218, 181, 112));
    promptPanel.setOutlineThickness(2.f);
    window.draw(promptPanel);

    const int fightNumber = game.getGauntlet().getCurrentFightNumber();
    const std::string progressText = game.getGauntlet().isRunComplete()
        ? "ALL EIGHT FIGHTS CLEARED"
        : "FIGHT " + std::to_string(fightNumber) + " OF 8";
    drawMenuText(progressText, 15, 58.f, height - 137.f, sf::Color(255, 220, 157));
    drawMenuText(prompt, 13, 58.f, height - 110.f, sf::Color(239, 232, 213));

    const BranchingMap& bMap = game.getGauntlet().getBranchingMap();
    auto dijkstraInfo = bMap.dijkstraSafestPath(bMap.getCurrentNodeId(), 16);
    std::string dijkstraStr = "DIJKSTRA SAFEST PATH: Risk " + std::to_string(dijkstraInfo.first) + " (Path: ";
    for (std::size_t i = 0; i < dijkstraInfo.second.size(); ++i) {
        dijkstraStr += std::to_string(dijkstraInfo.second[i]);
        if (i + 1 < dijkstraInfo.second.size()) dijkstraStr += "->";
    }
    dijkstraStr += ")";
    drawMenuText(dijkstraStr, 11, 58.f, height - 88.f, sf::Color(100, 235, 150));

    drawMenuText(game.getGauntlet().isRunComplete()
        ? "SPACE: RETURN TO MAIN MENU   TAB: TACTICAL DAG GRAPH"
        : "SPACE: CONFIRM AND CONTINUE   TAB: TACTICAL DAG GRAPH",
        11, 58.f, height - 66.f, sf::Color(202, 192, 169));
    drawMenuText("F11: TOGGLE FULLSCREEN", 10, width - 245.f, height - 66.f,
                 sf::Color(202, 192, 169));
    window.display();
}

bool BattleRenderer::isWindowOpen() const {
    return window.isOpen();
}

int BattleRenderer::pollActionKeyPress() {
    int pressed = 0;

    while (const std::optional event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window.close();
        } else if (event->is<sf::Event::Resized>()) {
            updateViewport();
        } else if (const auto* keyEvent = event->getIf<sf::Event::KeyPressed>()) {
            if (keyEvent->code == sf::Keyboard::Key::F11) {
                toggleFullscreen();
            } else {
                switch (keyEvent->code) {
                    case sf::Keyboard::Key::Num1: pressed = 1; break;
                    case sf::Keyboard::Key::Num2: pressed = 2; break;
                    case sf::Keyboard::Key::Num3: pressed = 3; break;
                    case sf::Keyboard::Key::Num4: pressed = 4; break;
                    default: break;
                }
            }
        }
    }

    return pressed;
}

BattleInput BattleRenderer::pollGameInput(bool skillMenuOpen, bool inventoryOpen,
                                          bool skillTreeOpen, const SkillTree* skillTree,
                                          bool itemMenuOpen) {
    BattleInput input;
    while (const std::optional event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window.close();
        } else if (event->is<sf::Event::Resized>()) {
            updateViewport();
        } else if (const auto* keyEvent = event->getIf<sf::Event::KeyPressed>()) {
            if (keyEvent->code == sf::Keyboard::Key::F11) {
                toggleFullscreen();
            } else if (itemMenuOpen) {
                if (keyEvent->code == sf::Keyboard::Key::Escape ||
                    keyEvent->code == sf::Keyboard::Key::Backspace) {
                    input = {BattleInputType::CLOSE_OVERLAY, 0};
                } else if (keyEvent->code == sf::Keyboard::Key::Num1) {
                    input = {BattleInputType::USE_POTION, 0};
                } else if (keyEvent->code == sf::Keyboard::Key::Num2) {
                    input = {BattleInputType::USE_POTION, 1};
                } else if (keyEvent->code == sf::Keyboard::Key::Num3) {
                    input = {BattleInputType::USE_POTION, 2};
                }
            } else if (inventoryOpen) {
                if (keyEvent->code == sf::Keyboard::Key::Escape ||
                    keyEvent->code == sf::Keyboard::Key::Backspace) {
                    input = {BattleInputType::CLOSE_OVERLAY, 0};
                }
            } else if (skillTreeOpen) {
                if (keyEvent->code == sf::Keyboard::Key::Escape) {
                    skillSearchQuery.clear();
                    input = {BattleInputType::CLOSE_OVERLAY, 0};
                } else if (keyEvent->code == sf::Keyboard::Key::Backspace) {
                    if (!skillSearchQuery.empty()) skillSearchQuery.pop_back();
                    else input = {BattleInputType::CLOSE_OVERLAY, 0};
                } else {
                    const int key = static_cast<int>(keyEvent->code);
                    const int firstLetter = static_cast<int>(sf::Keyboard::Key::A);
                    const int lastLetter = static_cast<int>(sf::Keyboard::Key::Z);
                    if (key >= firstLetter && key <= lastLetter && skillSearchQuery.size() < 32) {
                        skillSearchQuery.push_back(static_cast<char>('a' + key - firstLetter));
                    } else if (keyEvent->code == sf::Keyboard::Key::Num1 ||
                               keyEvent->code == sf::Keyboard::Key::Num2 ||
                               keyEvent->code == sf::Keyboard::Key::Num3 ||
                               keyEvent->code == sf::Keyboard::Key::Num4) {
                        const int slot = keyEvent->code == sf::Keyboard::Key::Num1 ? 1 :
                                         keyEvent->code == sf::Keyboard::Key::Num2 ? 2 :
                                         keyEvent->code == sf::Keyboard::Key::Num3 ? 3 : 4;
                        if (skillTree) {
                            const auto matches = skillTree->autocompleteSkills(skillSearchQuery);
                            const auto nodes = skillTree->getAllNodes();
                            int visibleSlot = 0;
                            for (SkillNode* node : nodes) {
                                if (std::find(matches.begin(), matches.end(), node->skillName) == matches.end()) continue;
                                if (++visibleSlot == slot) {
                                    const auto original = std::find(nodes.begin(), nodes.end(), node);
                                    input = {BattleInputType::UNLOCK_SKILL,
                                             static_cast<int>(std::distance(nodes.begin(), original)) + 1};
                                    break;
                                }
                            }
                        }
                    }
                }
            } else if (skillMenuOpen) {
                switch (keyEvent->code) {
                    case sf::Keyboard::Key::Num1: input = {BattleInputType::SKILL_SLOT, 1}; break;
                    case sf::Keyboard::Key::Num2: input = {BattleInputType::SKILL_SLOT, 2}; break;
                    case sf::Keyboard::Key::Num3: input = {BattleInputType::SKILL_SLOT, 3}; break;
                    case sf::Keyboard::Key::Num4: input = {BattleInputType::SKILL_SLOT, 4}; break;
                    case sf::Keyboard::Key::Escape:
                    case sf::Keyboard::Key::Backspace:
                        input = {BattleInputType::CANCEL_SKILL_MENU, 0};
                        break;
                    default: break;
                }
            } else {
                switch (keyEvent->code) {
                    case sf::Keyboard::Key::Space: input = {BattleInputType::CONTINUE, 0}; break;
                    case sf::Keyboard::Key::Tab: showDagTacticalMap = !showDagTacticalMap; break;
                    case sf::Keyboard::Key::Escape: input = {BattleInputType::CLOSE_OVERLAY, 0}; break;
                    case sf::Keyboard::Key::Num1: input = {BattleInputType::ATTACK, 0}; break;
                    case sf::Keyboard::Key::Num2: input = {BattleInputType::OPEN_SKILL_MENU, 0}; break;
                    case sf::Keyboard::Key::Num3: input = {BattleInputType::ITEM, 0}; break;
                    case sf::Keyboard::Key::Num4: input = {BattleInputType::DEFEND, 0}; break;
                    case sf::Keyboard::Key::Num5: input = {BattleInputType::OPEN_INVENTORY, 0}; break;
                    case sf::Keyboard::Key::Num6: input = {BattleInputType::OPEN_SKILL_TREE, 0}; break;
                    default: break;
                }
            }
        }
    }
    return input;
}
