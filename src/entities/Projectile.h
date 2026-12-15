#pragma once
#include <SFML/Graphics.hpp>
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
    sf::FloatRect getGlobalBounds() const;
    sf::Vector2f getPosition() const;
    sf::Vector2f visualCenter() const { return sprite.getPosition(); }
    void update(const float& dt);
    void render(sf::RenderTarget* target);

};
