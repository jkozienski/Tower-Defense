#include "entities/towers/Tower.h"

Tower::Tower( float shotSpeed, TextureManager* texturesIn, SoundManager* audio, WaveManager* waves,Player* owner, int towerDamage, int towerRange, int towerCost)
    : player(owner), waveManager(waves), textureManager(texturesIn), soundManager(audio),
      damage(towerDamage), range(towerRange), cost(towerCost), projectileSpeed(shotSpeed) {}

bool Tower::apply(upgrades::Card card) {
    if (!card.local() || !bonuses.available(card.kind)) return false;
    bonuses.add(card);
    if (card.kind == upgrades::Range) {
        rangeCoverage.setRadius(radius());
        setPosition(position.x,position.y);
    }
    return true;
}

void Tower::setPosition(float x, float y)
{
    this->shape.setPosition(this->position.x = x, this->position.y = y);
    this->sprite.setPosition(this->position.x = x, this->position.y = y);

    rangeCoverage.setOutlineThickness(-2.f);
    rangeCoverage.setOutlineColor({32, 110, 64, 210});
    this->rangeCoverage.setPosition(x + this->sprite.getGlobalBounds().width / 2 - this->rangeCoverage.getRadius(),
        y + this->sprite.getGlobalBounds().height / 2 - this->rangeCoverage.getRadius());

}

const Enemy* Tower::detectEnemies() const {
    const double limit = static_cast<double>(radius()) * radius();
    for (const auto& enemy : waveManager->getEnemies()) {
        if (!enemy->getAlive()) continue;
        const auto delta = enemy->getPosition() - position;
        const double dx = delta.x, dy = delta.y;
        const double squared = dx * dx + dy * dy;
        // Match the old float rounding for distances just outside the radius.
        if (squared <= limit || (squared < limit + 1.0 && static_cast<float>(std::sqrt(squared)) <= radius())) {
            return enemy.get();
        }
    }
    return nullptr;
}

void Tower::fire(const Enemy& target) {
    sf::Vector2f direction = target.getPosition() - this->getPosition();
    float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    direction /= length;

    projectile.emplace(textureManager->getTexture("Projectile1"),
                       sf::Vector2f(position.x + 16.f, position.y), direction, projectileSpeed);
    cooldown = interval();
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

void Tower::handleMouseInteraction(const sf::Vector2f& cursor) {
    showRange = sprite.getGlobalBounds().contains(cursor);
}

void Tower::checkCollisions() {
    if (!projectile) return;
    const auto bounds = projectile->getGlobalBounds();
    for (const auto& enemy : waveManager->getEnemies()) {
        if (!enemy->getAlive() || !bounds.intersects(enemy->getGlobalBounds())) continue;

        projectile.reset();
        const bool crit = waveManager->critical(bonuses[upgrades::Critical]);
        enemy->takeHit(hitHundredths() * (crit ? upgrades::criticalMultiplier : 1));
        if (enemy->getHealth() <= 0) {
            enemy->setAlive(false);
            if (soundManager) soundManager->getSound("TankExplosion").play();
            player->increaseScore(enemy->getScore());
            player->reward(enemy->getCoins(),bonuses[upgrades::Bounty]);
        }
        break;
    }
}

void Tower::update(const float& dt)
{

    cooldown -= dt;
    if (!projectile && cooldown <= 0.000001f) {
        if (const auto* target = detectEnemies()) fire(*target);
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
