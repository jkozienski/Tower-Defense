#include "entities/enemies/EnemyEasy.h"

EnemyEasy::EnemyEasy(const sf::Vector2f& startPos, int initialHealth, int healthLimit, int baseDamage, float initialSpeed, int initialCoins, int initialScore, Map* levelMap, TextureManager* texturesIn, Player* owner)
    : Enemy(startPos, initialHealth, healthLimit, baseDamage, initialSpeed, initialCoins, initialScore, levelMap,texturesIn,owner)
{
    this->shape.setSize(sf::Vector2f(47.f, 47.f));
    this->shape.setPosition(startPos);
    this->shape.setFillColor(sf::Color::Green);
    this->sprite.setTexture(this->textureManager->getTexture("TankEasy"));
    alignSprite();
}

void EnemyEasy::update(const float& dt) {
    this->moveToNextTile(this->map, dt);
}

void EnemyEasy::render(sf::RenderTarget* target) {

    target->draw(this->sprite);
}
