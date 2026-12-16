#include "entities/towers/Tower.h"
#include <numbers>
#include "ui/ElementArt.h"

Tower::Tower( float shotSpeed, TextureManager* texturesIn, SoundManager* audio, WaveManager* waves,Player* owner, int towerDamage, int towerRange, int towerCost)
    : completedAtBuild(waves->completedWaves()), player(owner), waveManager(waves), textureManager(texturesIn), soundManager(audio),
      damage(towerDamage), range(towerRange), cost(towerCost), projectileSpeed(shotSpeed) {
    bonuses.permanent = owner->globals().permanent;
}

bool Tower::apply(upgrades::Card card) {
    if (!card.local() || !bonuses.available(card.kind)) return false;
    const int old = bonuses[card.kind];
    bonuses.add(card);
    // The first infusion also activates mastery. Only record the card contribution.
    const int change = std::min(card.amount(),bonuses[card.kind]-old);
    applied.push_back({card,change});
    if (card.kind == upgrades::Range) {
        rangeCoverage.setRadius(radius());
        setPosition(position.x,position.y);
    }
    return true;
}

sf::FloatRect Tower::footprint() const {
    // Building and selection always occupy one logical cell, including during turns.
    constexpr float cell = 48.f;
    return {position.x, position.y, cell, cell};
}

void Tower::setPosition(float x, float y) {
    position = {x,y};
    shape.setPosition(position);
    const auto box = footprint();
    const auto center = position + sf::Vector2f(box.width/2,box.height/2);
    // The current artwork faces up with its hub two thirds down the image.
    const auto art = sprite.getLocalBounds();
    sprite.setOrigin(art.width/2, art.height*2/3);
    sprite.setPosition(center);
    rangeCoverage.setRadius(radius());
    rangeCoverage.setOutlineThickness(-2.f);
    rangeCoverage.setOutlineColor({32, 110, 64, 210});
    rangeCoverage.setOrigin(radius(),radius());
    rangeCoverage.setPosition(center);
}

void Tower::turnTowards(const Enemy& target, float dt) {
    const auto delta = target.getPosition() - position;
    if (dt <= 0 || delta == sf::Vector2f{}) return;
    const float desired = std::atan2(delta.x,-delta.y)*180.f/std::numbers::pi_v<float>;
    const float turn = std::remainder(desired - sprite.getRotation(),360.f);
    const float step = balance::towerTurnDegreesPerSecond * dt;
    if (std::abs(turn) <= step) sprite.setRotation(desired);
    else sprite.rotate(std::copysign(step,turn));
}

sf::Vector2f Tower::muzzle() const {
    return sprite.getTransform().transformPoint(sprite.getOrigin().x,0.f);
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
    if (length > 0) direction /= length;
    // Coincident target: use the facing only, independent of scale and pivot.
    else direction = sf::Transform().rotate(sprite.getRotation()).transformPoint(0.f,-1.f);

    projectile.emplace(textureManager->getTexture("Projectile1"),
                       sf::Vector2f(position.x + 16.f, position.y), direction, projectileSpeed, muzzle());
    ++combat.shots;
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
    showRange = footprint().contains(cursor);
}

void Tower::checkCollisions() {
    if (!projectile) return;
    const auto bounds = projectile->getGlobalBounds();
    for (const auto& enemy : waveManager->getEnemies()) {
        if (!enemy->getAlive() || !bounds.intersects(enemy->getGlobalBounds())) continue;

        projectile.reset();
        const bool crit = waveManager->critical(bonuses[upgrades::Critical]);
        const int impact = crit ? (hitHundredths()*criticalPercent()+50)/100 : hitHundredths();
        const bool killed = combat.hit(*enemy,impact,
                                       crit ? DamageKind::Critical : DamageKind::Standard,
                                       *player,bonuses[upgrades::Bounty]);
        if (!killed && waveManager->critical(bonuses.chance())) {
            const auto power = bonuses.factor(upgrades::ElementalDamage);
            const auto duration = bonuses.factor(upgrades::EffectDuration);
            const auto bounty = bonuses[upgrades::Bounty];
            if (bonuses.element() == Element::Lightning)
                waveManager->applyLightning(*enemy,combat,bounty,power,duration);
            else enemy->applyStatus(bonuses.element(),combat,bounty,power,duration);
            TrapField::react(*enemy,bonuses.element(),waveManager->getEnemies(),combat,*player,
                impact,bounty,
                bonuses.factor(upgrades::ReactionDamage),duration);
        }
        if (killed && soundManager) soundManager->getSound("TankExplosion").play();
        break;
    }
}

void Tower::update(const float& dt)
{

    cooldown -= dt;
    if (const auto* target = detectEnemies()) {
        turnTowards(*target,dt);
        if (!projectile && cooldown <= 0.000001f) fire(*target);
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
    if (bonuses.element() != Element::None) {
        sf::VertexArray mesh(sf::Quads);
        const auto center = position+sf::Vector2f(39,39);
        art::rect(mesh,center-sf::Vector2f(7,7),14,14,{34,23,36});
        art::badge(mesh,center,bonuses.element(),2);
        if (projectile) {
            const auto point = projectile->visualCenter();
            auto color = art::tint(bonuses.element());
            color.a = 100;
            art::rect(mesh,point-sf::Vector2f(10,10),20,20,color);
            art::badge(mesh,point,bonuses.element(),3);
        }
        target->draw(mesh);
    }

}
