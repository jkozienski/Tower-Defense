#pragma once
#include <SFML/Graphics.hpp>
class SpriteBatch;
class Projectile {
private:
    sf::Sprite sprite;
    float speed;
    sf::Vector2f position;
    sf::Vector2f direction;
    sf::Vector2f launchOffset;
    float launchDistance = 0;

public:
    Projectile(const sf::Texture& texture, sf::Vector2f startPosition, sf::Vector2f heading, float initialSpeed, sf::Vector2f muzzle);
    void setArt(sf::Sprite art, float scale);
    sf::FloatRect getGlobalBounds() const;
    sf::Vector2f getPosition() const;
    sf::Vector2f visualCenter() const { return sprite.getPosition(); }
    void update(const float& dt);
    static constexpr float blendDistance = 64.f;
    sf::Vector2f drawCenter(sf::Vector2f correction) const {
        return visualCenter() + correction*(1.f-launchDistance/blendDistance);
    }
    void render(SpriteBatch& target, sf::Vector2f correction = {}) const;

};
