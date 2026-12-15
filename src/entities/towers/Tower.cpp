#include "entities/towers/Tower.h"

Tower::Tower( float projectileSpeed, TextureManager* textureManager, SoundManager* soundManager, WaveManager* waveManager,Player* player, int towerDamage, int towerRange, int towerCost)
    :  projectileSpeed(projectileSpeed), textureManager(textureManager), soundManager(soundManager), player(player), waveManager(waveManager), damage(towerDamage), range(towerRange), cost(towerCost) {
    this->showRange = false;
    this->projectileActive = false;
    this->activeProjectile = nullptr;
    this->projectileHit = false;

}

Tower::~Tower()
{
    for (auto& projectile : projectiles) {
        delete projectile;
    }
}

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
    if (!projectileActive && fireClock.getElapsedTime() >= fireInterval) {
        sf::Vector2f direction = target.getPosition() - this->getPosition();
        float length = sqrt(direction.x * direction.x + direction.y * direction.y);
        direction /= length;

        this->activeProjectile = new Projectile(this->player, this->textureManager, sf::Vector2f(this->getPosition().x + 16.f, this->getPosition().y), direction, projectileSpeed);
        this->projectiles.push_back(activeProjectile);
        this->projectileActive = true;
        this->projectileHit = false;
        this->fireClock.restart();
    }
}

void Tower::updateProjectiles(const float& dt) {
    for (auto& projectile : projectiles) {
        projectile->update(dt);
    }
    for (auto it = projectiles.begin(); it != projectiles.end(); ) {
        Projectile* projectile = *it;
        bool remove = !projectile->isActive() || projectile->getPosition().x < 0 || projectile->getPosition().y < 0 ||
            projectile->getPosition().x > 1920 || projectile->getPosition().y > 1080;
        if (remove) {
            delete projectile;
            it = projectiles.erase(it);
            if (projectile == activeProjectile) {
                projectileActive = false;
            }
        }
        else {
            ++it;
        }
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
    for (auto projectile : projectiles) {
        for (const auto& enemy : waveManager->getEnemies()) {
            if (projectile->getGlobalBounds().intersects(enemy->getGlobalBounds()) && !projectileHit) {
                projectile->changeActive(false);
                enemy->decreaseHealth(this->damage);

                projectileHit = true;
                if (enemy->getHealth() <= 0) {
                    enemy->setAlive(false);
                    this->soundManager->getSound("TankExplosion").play();

                    this->player->increaseScore(enemy->getScore());

                    this->player->increaseCoins(enemy->getCoins());
                }
                break; // A projectile can hit only one enemy.
            }
        }
    }
}

void Tower::update(const float& dt)
{

    if (const auto* target = detectEnemies()) {
        fire(*target);
    }
    this->checkCollisions();
    this->updateProjectiles(dt);

}

void Tower::render(sf::RenderTarget* target)
{
    target->draw(this->sprite);
    if (this->showRange) {
        target->draw(this->rangeCoverage);
    }

    for (auto projectile : projectiles) {
        projectile->render(target);
    }

}
