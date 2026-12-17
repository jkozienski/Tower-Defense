#include "entities/towers/Tower.h"
#include "resources/SpriteBatch.h"
#include <numbers>
#include "ui/ElementArt.h"

Tower::Tower( float shotSpeed, TextureManager* texturesIn, SoundManager* audio, WaveManager* waves,Player* owner, int towerDamage, int towerRange, int towerCost)
    : completedAtBuild(waves->completedWaves()), player(owner), waveManager(waves), textureManager(texturesIn), soundManager(audio),
      damage(towerDamage), range(towerRange), cost(towerCost), projectileSpeed(shotSpeed) {
    bonuses.permanent = owner->globals().permanent;
}

sf::Sprite Tower::foundation(const SpriteAtlas& atlas, std::size_t index) {
    auto result = atlas.sprite(art[index].base);
    result.setScale(.16f,.16f);
    result.setOrigin(result.getOrigin() - sf::Vector2f(0,100));
    return result;
}

sf::Sprite Tower::mount(const SpriteAtlas& atlas, std::size_t index) {
    auto result = atlas.sprite(art[index].top);
    result.setScale(.14f,.14f);
    // Both mechanical mounts point right in the atlas. The crystal stays upright.
    if (index != 1) result.setRotation(-90.f);
    return result;
}

void Tower::setModel(std::size_t index) {
    model = index;
    const auto& atlas = textureManager->getWorldAtlas().towers;
    base = foundation(atlas,index);
    weapon = mount(atlas,index);
}

sf::Sprite Tower::posedWeapon() const {
    auto top = weapon;
    if (model == 1) {
        const float pulse = std::sin(phase);
        const float size = 1.f + .055f*pulse + .18f*kick;
        top.scale(size,size);
        top.move(0.f,std::round(pulse-2.f*kick));
    } else {
        top.rotate(sprite.getRotation());
        const float recoil = model == 2 ? 5.f : 2.f;
        top.move(sf::Transform().rotate(top.getRotation()).transformPoint(-recoil*kick,0.f));
    }
    const auto shade = static_cast<sf::Uint8>(255.f - 90.f*kick);
    top.setColor(model == 1 ? sf::Color(shade,255,255) : sf::Color(255,255,shade));
    return top;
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
    const auto bounds = sprite.getLocalBounds();
    sprite.setOrigin(bounds.width/2, bounds.height*2/3);
    sprite.setPosition(center);
    base.setPosition(center);
    weapon.setPosition(center.x,center.y-10.f);
    rangeCoverage.setPointCount(64);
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

    static constexpr const char* shots[] = {"arrow","bolt","ball"};
    const auto& atlas = textureManager->getWorldAtlas().towers;
    projectile.emplace(atlas.texture(),
                       sf::Vector2f(position.x + 16.f, position.y), direction, projectileSpeed, muzzle());
    projectile->setArt(atlas.sprite(shots[model]), model == 2 ? .15f : .115f);
    const auto top = posedWeapon();
    const float tip = model == 2 ? 136.f : 114.f;
    launchCorrection = top.getTransform().transformPoint(top.getOrigin() +
        (model == 1 ? sf::Vector2f(0,-50) : sf::Vector2f(tip,0))) - muzzle();
    kick = 1.f;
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

    phase = std::fmod(phase + 3.f*dt, 2.f*std::numbers::pi_v<float>);
    kick = std::max(0.f,kick-dt/(model == 2 ? .22f : .14f));
    cooldown -= dt;
    if (const auto* target = detectEnemies()) {
        turnTowards(*target,dt);
        if (!projectile && cooldown <= 0.000001f) fire(*target);
    }
    this->checkCollisions();
    this->updateProjectile(dt);

}

void Tower::drawRange(sf::RenderTarget& target, bool selected) const {
    if (!selected && !showRange) return;
    target.draw(rangeCoverage);
    sf::RectangleShape tile({48,48});
    tile.setPosition(position);
    tile.setFillColor(sf::Color::Transparent);
    tile.setOutlineThickness(-2.f);
    tile.setOutlineColor({255,218,98,220});
    target.draw(tile);
}

void Tower::render(SpriteBatch& target) const {
    target.draw(base);
    auto top = posedWeapon();
    const auto hub = top.getPosition();
    top.setPosition(std::round(hub.x),std::round(hub.y));
    target.draw(top);
    if (model == 2 && kick > .68f) {
        auto flash = textureManager->getWorldAtlas().towers.sprite("flash");
        flash.setOrigin(84,82);
        const auto tip = top.getTransform().transformPoint(top.getOrigin()+sf::Vector2f(136,0));
        flash.setPosition(std::round(tip.x),std::round(tip.y));
        flash.setRotation(top.getRotation());
        flash.setScale(.16f,.16f);
        flash.setColor({255,255,255,static_cast<sf::Uint8>(240.f*(kick-.68f)/.32f)});
        target.draw(flash);
    }
}

void Tower::drawEffects(SpriteBatch& target) const {
    if (projectile) projectile->render(target,launchCorrection);
    if (bonuses.element() != Element::None) {
        sf::VertexArray mesh(sf::Quads);
        const auto center = position+sf::Vector2f(39,39);
        art::rect(mesh,center-sf::Vector2f(7,7),14,14,{34,23,36});
        art::badge(mesh,center,bonuses.element(),2);
        if (projectile) {
            const auto point = projectile->drawCenter(launchCorrection);
            art::badge(mesh,point+sf::Vector2f(0,-10),bonuses.element(),1.5f);
        }
        target.draw(mesh);
    }

}
