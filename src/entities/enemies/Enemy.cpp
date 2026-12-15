#include <algorithm>
#include "entities/enemies/Enemy.h"

Enemy::Enemy(const sf::Vector2f& startPos, int initialHealth, int /*healthLimit*/, int baseDamage, float initialSpeed, int initialCoins, int initialScore ,Map* levelMap, TextureManager* texturesIn, Player* owner)
    : position(startPos), textureManager(texturesIn), map(levelMap), player(owner),
      health(initialHealth), maxHealth(initialHealth), damage(baseDamage), speed(initialSpeed), coins(initialCoins), score(initialScore)
{

    travelled = startPos.x - map->waypoints().front().x + map->getWidthTile()/2;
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

void Enemy::drawHealthOnHover(sf::RenderTarget& target, sf::Vector2f cursor) const {
    const auto bounds = getGlobalBounds();
    if (!isAlive || maxHealth <= 0 || !bounds.contains(cursor)) return;
    const float hp = std::clamp(static_cast<float>(health) / static_cast<float>(maxHealth), 0.f, 1.f);
    sf::RectangleShape bar({bounds.width, 8.f});
    bar.setPosition(bounds.left, bounds.top - 11.f);
    bar.setFillColor({30, 24, 32});
    target.draw(bar);
    bar.move(1.f, 1.f);
    bar.setSize({(bounds.width - 2.f) * hp, 6.f});
    bar.setFillColor(hp > 0.5f ? sf::Color(71, 225, 101) :
                     hp > 0.25f ? sf::Color(255, 195, 53) : sf::Color(245, 69, 65));
    target.draw(bar);
}

sf::FloatRect Enemy::getGlobalBounds() const
{
    return this->sprite.getGlobalBounds();
}

void Enemy::alignSprite() {
    // Tower targeting uses the top-left corner of the occupied tile.
    const auto bounds = sprite.getLocalBounds();
    sprite.setOrigin((bounds.width-map->getWidthTile())/2, (bounds.height-map->getHeightTile())/2);
    shape.setOrigin((shape.getSize().x-map->getWidthTile())/2, (shape.getSize().y-map->getHeightTile())/2);
    sprite.setPosition(position);
}

double Enemy::getPathProgress() const {
    return std::max(0.0, travelled) / map->cumulativeDistances().back();
}

double Enemy::getRemainingDistance() const {
    return map->cumulativeDistances().back() - travelled;
}

void Enemy::moveToNextTile(const Map* levelMap, const float& dt) {
    if (!isAlive || isFinished || dt <= 0 || speed <= 0) return;
    const auto& points = levelMap->waypoints();
    const auto& distances = levelMap->cumulativeDistances();
    // Negative distance represents the queue before X. Consume all crossed turns.
    travelled = std::min(distances.back(), travelled + static_cast<double>(speed)*dt);
    while (nextPoint < points.size() && travelled >= distances[nextPoint]) ++nextPoint;
    auto center = points.front();
    if (travelled < 0) center.x += static_cast<float>(travelled);
    else if (nextPoint == points.size()) {
        center = points.back();
        isFinished = true;
        isAlive = false;
        player->decreaseHealth(1);
    } else {
        const auto prev = nextPoint-1;
        const float fraction = static_cast<float>((travelled-distances[prev]) /
                                                  (distances[nextPoint]-distances[prev]));
        center = points[prev] + (points[nextPoint]-points[prev])*fraction;
    }
    auto corner = center - sf::Vector2f(levelMap->getWidthTile()/2,levelMap->getHeightTile()/2);
    setPosition(corner);
}
