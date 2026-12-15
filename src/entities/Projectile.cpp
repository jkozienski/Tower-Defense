#include "entities/Projectile.h"

Projectile::Projectile(const sf::Texture& texture, sf::Vector2f startPosition, sf::Vector2f heading, float initialSpeed)
    : sprite(texture), speed(initialSpeed), position(startPosition), direction(heading) {
    sprite.setPosition(position);
}

sf::FloatRect Projectile::getGlobalBounds() const
{
    return this->sprite.getGlobalBounds();
}

sf::Vector2f Projectile::getPosition() const {
    return position;
}

void Projectile::update(const float& dt) {
    position += direction * speed * dt;
    sprite.setPosition(position);
}

void Projectile::render(sf::RenderTarget* target) {
    target->draw(sprite);
}
