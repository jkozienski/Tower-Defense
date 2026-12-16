#include "entities/Projectile.h"
#include "resources/SpriteBatch.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
constexpr float hitSize = 8.f;
const sf::Vector2f centerOffset(hitSize/2, hitSize/2);
}

Projectile::Projectile(const sf::Texture& texture, sf::Vector2f startPosition, sf::Vector2f heading, float initialSpeed, sf::Vector2f muzzle)
    : sprite(texture), speed(initialSpeed), position(startPosition), direction(heading) {
    sprite.setOrigin(sf::Vector2f(texture.getSize())/2.f);
    launchOffset = muzzle - (position + centerOffset);
    sprite.setPosition(muzzle);
}

void Projectile::setArt(sf::Sprite art, float scale) {
    art.setPosition(visualCenter());
    art.setScale(scale,scale);
    art.setRotation(std::atan2(direction.y,direction.x)*180.f/std::numbers::pi_v<float>);
    sprite = art;
}

sf::FloatRect Projectile::getGlobalBounds() const
{
    return {position.x, position.y, hitSize, hitSize};
}

sf::Vector2f Projectile::getPosition() const {
    return position;
}

void Projectile::update(const float& dt) {
    position += direction * speed * dt;
    // Keep the original path and hit timing independent of barrel rotation.
    // Blend the visual launch offset out over the first two hub-to-tip lengths.

    launchDistance = std::min(blendDistance,launchDistance + speed*dt);
    sprite.setPosition(position + centerOffset + launchOffset*(1.f-launchDistance/blendDistance));
}

void Projectile::render(SpriteBatch& target, sf::Vector2f correction) const {
    auto visual = sprite;
    const auto center = drawCenter(correction);
    visual.setPosition(std::round(center.x),std::round(center.y));
    target.draw(visual);
}
