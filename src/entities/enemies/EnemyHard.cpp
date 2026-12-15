#include "entities/enemies/EnemyHard.h"

EnemyHard::EnemyHard(const sf::Vector2f& startPos, int initialHealth, int healthLimit, int baseDamage, float initialSpeed, int initialCoins, int initialScore, Map* levelMap, TextureManager* texturesIn, Player* owner)
    : Enemy(startPos, initialHealth, healthLimit, baseDamage, initialSpeed, initialCoins, initialScore,levelMap, texturesIn,owner)
{
    this->shape.setSize(sf::Vector2f(47.f, 47.f));
    this->shape.setPosition(startPos);
    this->shape.setFillColor(sf::Color::Red);
    this->sprite.setTexture(this->textureManager->getTexture("TankHard"));
    alignSprite();

}

void EnemyHard::update(const float& dt) {
        this->moveToNextTile(this->map, dt);

}

void EnemyHard::render(sf::RenderTarget* target) {

    target->draw(this->sprite);
}
