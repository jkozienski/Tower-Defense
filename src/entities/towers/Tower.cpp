#include "entities/towers/Tower.h"

Tower::Tower( float projectileSpeed, TextureManager* textureManager, SoundManager* soundManager, WaveManager* waveManager,Player* player, int towerDamage, int towerRange, int towerCost)
    : player(player), waveManager(waveManager), textureManager(textureManager), soundManager(soundManager),
      damage(towerDamage), range(towerRange), cost(towerCost), projectileSpeed(projectileSpeed) {}

void Tower::setPosition(float x, float y)
{
    this->shape.setPosition(this->position.x = x, this->position.y = y);
    this->sprite.setPosition(this->position.x = x, this->position.y = y);

    this->rangeCoverage.setPosition(x + this->sprite.getGlobalBounds().width / 2 - this->rangeCoverage.getRadius(),
        y + this->sprite.getGlobalBounds().height / 2 - this->rangeCoverage.getRadius());

}

const Enemy* Tower::detectEnemies() const {
    auto& enemies = waveManager->getEnemies();
    for (const auto& enemy : enemies) {

        float distance = sqrt(pow(enemy->getPosition().x - position.x, 2) +
            pow(enemy->getPosition().y - position.y, 2));
        if (distance <= this->range) {
            return enemy.get();
        }
    }
    return nullptr;
}

void Tower::fire(const Enemy& target) {
    if (!projectile && fireClock.getElapsedTime() >= fireInterval) {
        sf::Vector2f direction = target.getPosition() - this->getPosition();
        float length = sqrt(direction.x * direction.x + direction.y * direction.y);
        direction /= length;

        projectile.emplace(textureManager->getTexture("Projectile1"),
                           sf::Vector2f(position.x + 16.f, position.y), direction, projectileSpeed);
        fireClock.restart();
    }
}

void Tower::updateProjectile(const float& dt) {
    if (!projectile) return;
    projectile->update(dt);
    const auto pos = projectile->getPosition();
    if (pos.x < 0 || pos.y < 0 || pos.x > 1920 || pos.y > 1080) {
        projectile.reset();
    }
}

int Tower::getTowerCost()
{
    return this->cost;
}

sf::Vector2f& Tower::getPosition()
{
    return this->position;
}

void Tower::toggleRangeVisibility() {
    this->showRange = !showRange;
}

void Tower::handleMouseInteraction(const sf::Vector2f& mousePos)
{
    if (this->sprite.getGlobalBounds().contains(mousePos)) {
        this->toggleRangeVisibility();
    }
}

void Tower::checkCollisions() {
    if (!projectile) return;
    const auto bounds = projectile->getGlobalBounds();
    for (const auto& enemy : waveManager->getEnemies()) {
        if (!bounds.intersects(enemy->getGlobalBounds())) continue;

        projectile.reset();
        enemy->decreaseHealth(damage);
        if (enemy->getHealth() <= 0) {
            enemy->setAlive(false);
            soundManager->getSound("TankExplosion").play();
            player->increaseScore(enemy->getScore());
            player->increaseCoins(enemy->getCoins());
        }
        break;
    }
}

void Tower::update(const float& dt)
{

    if (const auto* target = detectEnemies()) {
        fire(*target);
    }
    this->checkCollisions();
    this->updateProjectile(dt);

}

void Tower::render(sf::RenderTarget* target)
{
    target->draw(this->sprite);
    if (this->showRange) {
        target->draw(this->rangeCoverage);
    }

    if (projectile) {
        projectile->render(target);
    }

}
