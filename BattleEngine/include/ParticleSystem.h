#ifndef PARTICLE_SYSTEM_H
#define PARTICLE_SYSTEM_H

#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <functional>

// ─────────────────────────────────────────────────────────────────────────────
// Lightweight GPU-friendly particle system using sf::VertexArray
// Supports additive blending, gravity, fade, size decay, and colour lerp.
// All VFX (spell, ambient, aura) funnel through the same pool.
// ─────────────────────────────────────────────────────────────────────────────

struct Particle {
    sf::Vector2f position;
    sf::Vector2f velocity;
    sf::Color    colorStart;
    sf::Color    colorEnd;
    float        lifetime     = 0.f;   // total seconds to live
    float        elapsed      = 0.f;
    float        sizeStart    = 4.f;
    float        sizeEnd      = 1.f;
    float        rotation     = 0.f;   // radians
    float        rotSpeed     = 0.f;   // rad / sec
    float        gravity      = 0.f;   // px / s²  (positive = downward)
    float        drag         = 0.f;   // 0-1, multiplied each frame
};

// Emitter preset helpers
enum class EmitterShape { POINT, CIRCLE, LINE };

struct EmitterConfig {
    sf::Vector2f origin       = {0.f, 0.f};
    EmitterShape shape        = EmitterShape::POINT;
    float        radius       = 0.f;      // for CIRCLE
    sf::Vector2f lineEnd      = {0.f, 0.f};// for LINE

    // Particle template ranges (random between min/max)
    float speedMin            = 20.f;
    float speedMax            = 80.f;
    float angleMin            = 0.f;       // degrees
    float angleMax            = 360.f;
    float lifetimeMin         = 0.3f;
    float lifetimeMax         = 0.8f;
    float sizeStartMin        = 3.f;
    float sizeStartMax        = 6.f;
    float sizeEnd             = 0.5f;
    float gravityMin          = 0.f;
    float gravityMax          = 0.f;
    float dragMin             = 0.f;
    float dragMax             = 0.f;
    float rotSpeedMin         = 0.f;
    float rotSpeedMax         = 0.f;

    sf::Color colorStart      = sf::Color::White;
    sf::Color colorEnd        = sf::Color(255, 255, 255, 0);

    int   count               = 12;       // particles per burst
    bool  additive            = true;     // blend mode
};

class ParticleSystem {
public:
    ParticleSystem() = default;

    // ── Burst ────────────────────────────────────────────────────────────
    void emit(const EmitterConfig& cfg) {
        for (int i = 0; i < cfg.count; ++i) {
            Particle p;

            // spawn position
            switch (cfg.shape) {
                case EmitterShape::POINT:
                    p.position = cfg.origin;
                    break;
                case EmitterShape::CIRCLE: {
                    float a = randf(0.f, 6.2832f);
                    float r = randf(0.f, cfg.radius);
                    p.position = cfg.origin + sf::Vector2f(std::cos(a) * r, std::sin(a) * r);
                    break;
                }
                case EmitterShape::LINE: {
                    float t = randf(0.f, 1.f);
                    p.position = cfg.origin + t * (cfg.lineEnd - cfg.origin);
                    break;
                }
            }

            float angle = randf(cfg.angleMin, cfg.angleMax) * 3.14159f / 180.f;
            float speed = randf(cfg.speedMin, cfg.speedMax);
            p.velocity   = {std::cos(angle) * speed, std::sin(angle) * speed};
            p.colorStart = cfg.colorStart;
            p.colorEnd   = cfg.colorEnd;
            p.lifetime   = randf(cfg.lifetimeMin, cfg.lifetimeMax);
            p.sizeStart  = randf(cfg.sizeStartMin, cfg.sizeStartMax);
            p.sizeEnd    = cfg.sizeEnd;
            p.gravity    = randf(cfg.gravityMin, cfg.gravityMax);
            p.drag       = randf(cfg.dragMin, cfg.dragMax);
            p.rotSpeed   = randf(cfg.rotSpeedMin, cfg.rotSpeedMax);
            p.elapsed    = 0.f;

            particles_.push_back(p);
            additive_.push_back(cfg.additive);
        }
    }

    // ── Continuous emitter (call each frame with dt) ─────────────────────
    // Accumulates fractional particles so rate stays frame-independent.
    void emitContinuous(const EmitterConfig& cfg, float rate, float dt) {
        continuousAccum_ += rate * dt;
        int toSpawn = static_cast<int>(continuousAccum_);
        if (toSpawn > 0) {
            continuousAccum_ -= toSpawn;
            EmitterConfig burst = cfg;
            burst.count = toSpawn;
            emit(burst);
        }
    }

    // ── Update ───────────────────────────────────────────────────────────
    void update(float dt) {
        for (std::size_t i = 0; i < particles_.size(); ) {
            Particle& p = particles_[i];
            p.elapsed += dt;
            if (p.elapsed >= p.lifetime) {
                particles_.erase(particles_.begin() + static_cast<long>(i));
                additive_.erase(additive_.begin() + static_cast<long>(i));
                continue;
            }
            p.velocity.y += p.gravity * dt;
            if (p.drag > 0.f) {
                float factor = std::max(0.f, 1.f - p.drag * dt);
                p.velocity *= factor;
            }
            p.position += p.velocity * dt;
            p.rotation += p.rotSpeed * dt;
            ++i;
        }
    }

    // ── Render ───────────────────────────────────────────────────────────
    void draw(sf::RenderWindow& window) const {
        if (particles_.empty()) return;

        // Split into additive and normal batches
        sf::VertexArray addVerts(sf::PrimitiveType::Triangles);
        sf::VertexArray normVerts(sf::PrimitiveType::Triangles);

        for (std::size_t i = 0; i < particles_.size(); ++i) {
            const Particle& p = particles_[i];
            float t = p.elapsed / p.lifetime;
            float size = p.sizeStart + (p.sizeEnd - p.sizeStart) * t;
            sf::Color color = lerpColor(p.colorStart, p.colorEnd, t);

            // Render as a rotated quad (2 triangles)
            float hs = size * 0.5f;
            float c = std::cos(p.rotation);
            float s = std::sin(p.rotation);

            auto rot = [&](float lx, float ly) -> sf::Vector2f {
                return p.position + sf::Vector2f(c * lx - s * ly, s * lx + c * ly);
            };

            sf::Vertex v0, v1, v2, v3;
            v0.position = rot(-hs, -hs); v0.color = color;
            v1.position = rot( hs, -hs); v1.color = color;
            v2.position = rot( hs,  hs); v2.color = color;
            v3.position = rot(-hs,  hs); v3.color = color;

            sf::VertexArray& target = additive_[i] ? addVerts : normVerts;
            target.append(v0); target.append(v1); target.append(v2);
            target.append(v0); target.append(v2); target.append(v3);
        }

        if (normVerts.getVertexCount() > 0) {
            window.draw(normVerts);
        }
        if (addVerts.getVertexCount() > 0) {
            sf::RenderStates states;
            states.blendMode = sf::BlendAdd;
            window.draw(addVerts, states);
        }
    }

    void clear() {
        particles_.clear();
        additive_.clear();
        continuousAccum_ = 0.f;
    }

    bool empty() const { return particles_.empty(); }
    std::size_t count() const { return particles_.size(); }

private:
    std::vector<Particle> particles_;
    std::vector<bool>     additive_;
    float continuousAccum_ = 0.f;

    static float randf(float lo, float hi) {
        if (lo >= hi) return lo;
        return lo + static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX) * (hi - lo);
    }

    static sf::Color lerpColor(sf::Color a, sf::Color b, float t) {
        t = std::clamp(t, 0.f, 1.f);
        return sf::Color(
            static_cast<std::uint8_t>(a.r + (b.r - a.r) * t),
            static_cast<std::uint8_t>(a.g + (b.g - a.g) * t),
            static_cast<std::uint8_t>(a.b + (b.b - a.b) * t),
            static_cast<std::uint8_t>(a.a + (b.a - a.a) * t)
        );
    }
};

#endif // PARTICLE_SYSTEM_H
