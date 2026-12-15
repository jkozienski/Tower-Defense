#include "entities/Projectile.h"
#include <algorithm>

Projectile::Projectile(const sf::Texture& texture, sf::Vector2f startPosition, sf::Vector2f heading, float initialSpeed, sf::Vector2f muzzle)
    : sprite(texture), speed(initialSpeed), position(startPosition), direction(heading) {
    sprite.setOrigin(sf::Vector2f(texture.getSize())/2.f);
    launchOffset = muzzle - (position + sprite.getOrigin());
    sprite.setPosition(muzzle);
}

sf::FloatRect Projectile::getGlobalBounds() const
{
    const auto bounds = sprite.getLocalBounds();
    return {position.x,position.y,bounds.width,bounds.height};
}

sf::Vector2f Projectile::getPosition() const {
    return position;
}

void Projectile::update(const float& dt) {
    position += direction * speed * dt;
    // Keep the original path and hit timing independent of barrel rotation.
    // Blend the visual launch offset out over the first two hub-to-tip lengths.
    constexpr float blendDistance = 64.f;
    launchDistance = std::min(blendDistance,launchDistance + speed*dt);
    sprite.setPosition(position + sprite.getOrigin() + launchOffset*(1.f-launchDistance/blendDistance));
}

void Projectile::render(sf::RenderTarget* target) {
    target->draw(sprite);
}
