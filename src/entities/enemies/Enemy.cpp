#include "entities/enemies/Enemy.h"

Enemy::Enemy(const sf::Vector2f& startPos, int initialHealth, int /*healthLimit*/, int baseDamage, float initialSpeed, int initialCoins, int initialScore ,Map* levelMap, TextureManager* texturesIn, Player* owner)
    : position(startPos), textureManager(texturesIn), map(levelMap), player(owner),
      health(initialHealth), maxHealth(initialHealth), damage(baseDamage), speed(initialSpeed), coins(initialCoins), score(initialScore)
{

    this->isAlive = true;
    this->isFinished = false;

}

Enemy::~Enemy()
{
}

sf::Vector2f Enemy::getPosition() const { return sf::Vector2f(position.x, position.y ); }
int Enemy::getHealth() const { return health; }
int Enemy::getDamage() const { return damage; }
float Enemy::getSpeed() const { return speed; }

int Enemy::getCoins() const
{
    return this->coins;
}

int Enemy::getScore() const
{
    return this->score;
}

const bool& Enemy::getAlive() const
{
    return this->isAlive;
}

const bool& Enemy::getFinished() const
{
    return this->isFinished;
}

const sf::RectangleShape& Enemy::getShape() const
{
    return this->shape;
}

void Enemy::setPosition(sf::Vector2f& newPosition)
{
    this->shape.setPosition(this->position.x = newPosition.x, this->position.y = newPosition.y);
    this->sprite.setPosition(this->position.x = newPosition.x, this->position.y = newPosition.y);

}

void Enemy::setHealth(int newHealth){this->health = newHealth;}

void Enemy::decreaseHealth(int amount)
{
   this->health -= amount;
    if (health < 0) {
        health = 0;
    }
}
void Enemy::setDamage(int newDamage){this->damage = newDamage;}
void Enemy::setSpeed(float newSpeed){this->speed = newSpeed;}

void Enemy::setAlive(bool newAlive)
{
    this->isAlive = newAlive;

}

void Enemy::toggleHealthVisibility()
{
    this->showHP = !showHP;
}

void Enemy::handleMouseInteraction(const sf::Vector2f& mousePos)
{
    if (sf::Mouse::isButtonPressed(sf::Mouse::Left)) {

        if (this->sprite.getGlobalBounds().contains(mousePos)) {
            this->toggleHealthVisibility();
        }
    }
}

sf::FloatRect Enemy::getGlobalBounds() const
{
    return this->sprite.getGlobalBounds();
}

void Enemy::moveToNextTile(const Map* levelMap, const float& dt) {
    float currPosX = std::round(this->getPosition().x);
    float currPosY = std::round(this->getPosition().y);

    sf::Vector2f currentPosition = sf::Vector2f(currPosX, currPosY);

    this->movementSpeed = speed*dt*1000.f;

    sf::Vector2f nextPositionRight = currentPosition + sf::Vector2f(levelMap->getWidthTile(), 0.f);

    if (nextPositionRight.x <= 0 || levelMap->getTile(nextPositionRight.x / levelMap->getWidthTile(), nextPositionRight.y / levelMap->getHeightTile()) == 'X') {
        this->shape.setPosition(this->position.x += this->movementSpeed, this->position.y);
        this->sprite.setPosition(this->position.x += this->movementSpeed, this->position.y);

    }
    else {

        if (1) {
            if (nextPositionRight.x >= 0 && nextPositionRight.x < levelMap->getWidthMap() &&
                nextPositionRight.y >= 0 && nextPositionRight.y < levelMap->getHeightMap() &&
                levelMap->getTile(nextPositionRight.x / levelMap->getWidthTile(), nextPositionRight.y / levelMap->getHeightTile()) == 'T') {

                this->shape.setPosition(this->position.x += this->movementSpeed, this->position.y);
                this->sprite.setPosition(this->position.x += this->movementSpeed, this->position.y);

                movedRight = true;
                movedUp = false;
                movedDown = false;

                return;
            }
        }

        sf::Vector2f nextPositionDown = currentPosition + sf::Vector2f(0.f, levelMap->getHeightTile());
        if (!movedUp) {
            if (nextPositionDown.x >= 0 && nextPositionDown.x < levelMap->getWidthMap() &&
                nextPositionDown.y >= 0 && nextPositionDown.y < levelMap->getHeightMap() &&
                levelMap->getTile(nextPositionDown.x / levelMap->getWidthTile(), nextPositionDown.y / levelMap->getHeightTile()) == 'T') {

                this->shape.setPosition(this->position.x, this->position.y += this->movementSpeed);
                this->sprite.setPosition(this->position.x, this->position.y += this->movementSpeed);

                movedRight = false;
                movedUp = false;
                movedDown = true;
                return;
            }
        }

        sf::Vector2f nextPositionUp = currentPosition - sf::Vector2f(0.f, levelMap->getHeightTile());
        if (!movedDown) {
            if (nextPositionUp.x >= 0 && nextPositionUp.x < levelMap->getWidthMap() &&
                nextPositionUp.y >= 0 && nextPositionUp.y < levelMap->getHeightMap() &&
                levelMap->getTile(nextPositionUp.x / levelMap->getWidthTile(), nextPositionUp.y / levelMap->getHeightTile()) == 'T') {

                this->shape.setPosition(this->position.x, this->position.y -= this->movementSpeed);
                this->sprite.setPosition(this->position.x, this->position.y -= this->movementSpeed);

                movedUp = true;
                movedRight = false;
                movedDown = false;
                return;
            }
        }

        if (levelMap->getTile(nextPositionRight.x / levelMap->getWidthTile(), nextPositionRight.y / levelMap->getHeightTile()) == 'E') {
            this->setPosition(nextPositionRight);
                this->isFinished = true;

                this->player->decreaseHealth(1);
                this->setAlive(false);
        }
    }

    return;

}
