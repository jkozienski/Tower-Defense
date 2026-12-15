#include <algorithm>
#include "entities/enemies/Enemy.h"

Enemy::Enemy(const sf::Vector2f& startPos, int initialHealth, int /*healthLimit*/, int baseDamage, float initialSpeed, int initialCoins, int initialScore ,Map* levelMap, TextureManager* texturesIn, Player* owner)
    : position(startPos), textureManager(texturesIn), map(levelMap), player(owner),
      health(initialHealth*100), maxHealth(initialHealth), damage(baseDamage), speed(initialSpeed), coins(initialCoins), score(initialScore)
{

    travelled = startPos.x - map->waypoints().front().x + map->getWidthTile()/2;
    this->isFinished = false;

}

Enemy::~Enemy()
{
}

sf::Vector2f Enemy::getPosition() const { return sf::Vector2f(position.x, position.y ); }
int Enemy::getHealth() const { return (health+99)/100; }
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

void Enemy::setPosition(sf::Vector2f newPosition) {
    // Targeting still uses the tile corner. Only the artwork pivots at its center.
    position = newPosition;
    shape.setPosition(position);
    sprite.setPosition(position + sf::Vector2f(map->getWidthTile()/2, map->getHeightTile()/2));
}

void Enemy::setHealth(int newHealth) { health = newHealth*100; }
int Enemy::takeHit(int hundredths, DamageKind kind) {
    const int before = health;
    health = std::max(0,health-hundredths);
    if (feedback && before > health) {
        const auto box = getGlobalBounds();
        feedback->report({box.left + box.width/2, box.top}, before-health, kind);
    }
    return before-health;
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
    const float hp = std::clamp(static_cast<float>(health) / static_cast<float>(maxHealth*100), 0.f, 1.f);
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

sf::FloatRect Enemy::getGlobalBounds() const {
    // Using the rotated bounding box would enlarge the hit area during turns.
    const auto topLeft = sprite.getPosition() - sprite.getOrigin();
    const auto bounds = sprite.getLocalBounds();
    return {topLeft.x, topLeft.y, bounds.width, bounds.height};
}

void Enemy::alignSprite() {
    const auto bounds = sprite.getLocalBounds();
    sprite.setOrigin(bounds.width/2, bounds.height/2);
    shape.setOrigin((shape.getSize().x-map->getWidthTile())/2, (shape.getSize().y-map->getHeightTile())/2);
    setPosition(position);
    updateFacing();
}

void Enemy::updateFacing() {
    const auto& points = map->waypoints();
    const auto& distances = map->cumulativeDistances();
    // The sprites face right. Screen Y increases downwards in SFML.
    auto heading = [&](std::size_t end) {
        const auto d = points[end] - points[end-1];
        if (d.x != 0) return d.x > 0 ? 0.f : 180.f;
        return d.y > 0 ? 90.f : 270.f;
    };
    const auto end = std::min(nextPoint, points.size()-1);
    const auto start = end-1;
    const auto pivot = travelled-distances[start] < distances[end]-travelled ? start : end;
    float angle = heading(end);
    if (pivot > 0 && pivot+1 < points.size()) {
        // Blend over a quarter of a tile on either side of the nearest corner.
        // Using dt-integrated distance keeps the pose independent of frame boundaries.
        const double halfTurn = 0.25 * std::min(distances[pivot]-distances[pivot-1],
                                               distances[pivot+1]-distances[pivot]);
        const double offset = travelled-distances[pivot];
        if (std::abs(offset) < halfTurn) {
            const float t = static_cast<float>(0.5 + offset/(2*halfTurn));
            const float from = heading(pivot);
            const float delta = std::remainder(heading(pivot+1)-from,360.f);
            angle = from + delta*t*t*(3.f-2.f*t);
        }
    }
    if (angle != sprite.getRotation()) sprite.setRotation(angle);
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
    updateFacing();
}
