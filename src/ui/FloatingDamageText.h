#pragma once
#include "game/DamageSink.h"
#include <SFML/Graphics.hpp>
#include <random>
#include <vector>

class FloatingDamageText final : public DamageSink {
    friend struct GameTests;
    static constexpr float lifetime = 0.85f;
    static constexpr std::size_t limit = 128;
    struct Slot {
        sf::Text text;
        float age = lifetime;
        float startY = 0;
    };
    const sf::Font& font;
    std::vector<Slot> pool;
    std::size_t cursor = 0;
    std::mt19937 random{std::random_device{}()};
    bool visible = true;
    void emit(sf::Vector2f pos, std::string value, DamageKind kind, bool banner);
public:
    explicit FloatingDamageText(const sf::Font& face) : font(face) {}
    void setEnabled(bool value);
    bool enabled() const { return visible; }
    void report(sf::Vector2f topCenter, int lostHundredths, DamageKind kind) override;
    void reaction(sf::Vector2f pos, Reaction kind) override;
    void update(float dt);
    void render(sf::RenderTarget& target) const;
};
