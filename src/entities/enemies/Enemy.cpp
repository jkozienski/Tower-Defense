#include "resources/SpriteBatch.h"
#include <algorithm>
#include "ui/ElementArt.h"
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

sf::Vector2f Enemy::tileCenter() const {
    return position + sf::Vector2f(map->getWidthTile()/2, map->getHeightTile()/2);
}

void Enemy::setPosition(sf::Vector2f newPosition) {
    // Targeting still uses the tile corner. Only the artwork pivots at its center.
    position = newPosition;
    shape.setPosition(position);
    sprite.setPosition(tileCenter());
}

void Enemy::setHealth(int newHealth) { health = newHealth*100; }
int Enemy::takeHit(int hundredths, DamageKind kind) {
    if (shocked > 0) hundredths += static_cast<int>(std::lround(double(hundredths)*balance::elements::shockBonus));
    const int before = health;
    health = std::max(0,health-hundredths);
    if (before > health) hitTime = .14f;
    if (feedback && before > health) {
        const auto box = getGlobalBounds();
        feedback->report({box.left + box.width/2+lateral.x, box.top+lateral.y-10}, before-health, kind);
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
    auto bounds = getGlobalBounds();
    bounds.left += lateral.x;
    bounds.top += lateral.y-10;
    if (!isAlive || maxHealth <= 0 || !bounds.contains(cursor)) return;
    const float hp = std::clamp(static_cast<float>(health) / static_cast<float>(maxHealth*100), 0.f, 1.f);
    sf::RectangleShape bar({bounds.width, 6.f});
    bar.setPosition(std::round(bounds.left), std::max(0.f,std::round(bounds.top+30.f-.8f*visualSize())));
    bar.setFillColor({30, 24, 32});
    target.draw(bar);
    bar.move(1.f, 1.f);
    bar.setSize({(bounds.width - 2.f) * hp, 4.f});
    bar.setFillColor(hp > 0.5f ? sf::Color(71, 225, 101) :
                     hp > 0.25f ? sf::Color(255, 195, 53) : sf::Color(245, 69, 65));
    target.draw(bar);
}

sf::FloatRect Enemy::getGlobalBounds() const {
    constexpr float hitSize = 48.f;
    const auto center = tileCenter();
    return {center.x - hitSize/2, center.y - hitSize/2, hitSize, hitSize};
}

void Enemy::alignSprite(const WorldAtlas::Directions& frames) {
    rows = &frames;
    shape.setOrigin((shape.getSize().x-map->getWidthTile())/2, (shape.getSize().y-map->getHeightTile())/2);
    setPosition(position);
    updateFacing();
}

sf::Sprite Enemy::pose() const {
    int column = 0;
    if (hitTime > 0) column = hitTime > .07f ? 16 : 17;
    else if (frozen > 0) column = 0;
    else if (attackTime > 0) column = 10 + std::clamp(int((.36f-attackTime)*6.f/.36f),0,5);
    else if (walking) column = 4 + int(std::fmod(std::max(0.,travelled)/7.,6.));
    else column = int(std::fmod(effectAge*5.,4.));
    return frame(column);
}

sf::Sprite Enemy::frame(int column) const {
    // The steering transform is never applied to the humanoid artwork.
    const auto facing = static_cast<unsigned>((sprite.getRotation()+45.f)/90.f)%4;
    const auto& row = (*rows)[facing];
    auto rect = row.rect;
    rect.left += column*rect.width;
    sf::Sprite body(textureManager->getWorldAtlas().undead.texture(),rect);
    body.setOrigin(sf::Vector2f(row.anchor));
    const auto center = visualCenter();
    body.setPosition(std::round(center.x),std::round(center.y)+5.f);
    return body;
}

sf::Sprite Enemy::deathPose() const {
    return frame(18);
}

void Enemy::render(sf::RenderTarget* target) {
    if (isAlive && !isFinished) target->draw(pose());
}

void Enemy::setLane(float fraction) {
    // Reserve room for the contact patch, not the transparent animation frame.
    const float limit = std::max(0.f,std::min(map->getWidthTile(),map->getHeightTile())/3
                                      - visualSize()*.1875f);
    lane = std::clamp(fraction,-1.f,1.f)*limit;
    updateFacing();
}

void Enemy::updateFacing() {
    const auto& points = map->waypoints();
    const auto& distances = map->cumulativeDistances();
    // Keep the continuous route heading for steering. Only drawing quantizes it.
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
    // Keep targeting and timing on the grid. Sample the same cross-section as the mesh.
    lateral = travelled<0 ? sf::Vector2f(0,lane) : map->roadPosition(travelled,lane)-tileCenter();

}

double Enemy::getPathProgress() const {
    return std::max(0.0, travelled) / map->cumulativeDistances().back();
}

double Enemy::getRemainingDistance() const {
    return map->cumulativeDistances().back() - travelled;
}

void Enemy::moveToNextTile(const Map* levelMap, const float& dt) {
    walking = isAlive && !isFinished && dt > 0 && speed > 0;
    if (!walking) return;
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

int Enemy::poisonCount() const {
    return static_cast<int>(std::count_if(poisons.begin(),poisons.end(),
        [](const Dot& dot) { return dot.remaining > 0; }));
}

void Enemy::freeze(double seconds) {
    using namespace balance::elements;
    if (frozen > 0 || immune > 0) return;
    chilled = chillStacks = 0;
    frozen = seconds * (boss ? bossControl : 1);
    immune = frozen + thawImmunity;
}

void Enemy::applyStatus(Element element, CombatStats& source, int bounty, double power, double duration) {
    using namespace balance::elements;
    if (!isAlive || isFinished) return;
    auto refresh = [&](Dot& dot, double seconds, int hp) {
        const double next = dot.remaining > 0 ? dot.next : period;
        dot = {&source,seconds*duration,next,static_cast<int>(std::lround(hp*100*power)),bounty};
    };
    switch (element) {
    case Element::Fire:
        refresh(burning,burnSeconds,fireDamage);
        break;
    case Element::Poison:
        refresh(*std::min_element(poisons.begin(),poisons.end(),
            [](const Dot& a,const Dot& b) { return a.remaining < b.remaining; }),
            poisonSeconds,poisonDamage);
        break;
    case Element::Ice:
        if (frozen > 0) break;
        chilled = chillSeconds*duration;
        chillStacks = std::min(chillStacks+1,freezeStacks);
        if (chillStacks == freezeStacks) freeze(freezeSeconds*duration);
        break;
    case Element::Lightning:
        shocked = shockSeconds*duration;
        break;
    case Element::None: break;
    }
}

// Return movement-equivalent seconds. Resolve simultaneous ticks fire first,
// then poison in slot order, before expiring shock at the same timestamp.
double Enemy::advanceStatuses(double seconds, Player& owner) {
    using namespace balance::elements;
    constexpr double epsilon = 1e-7;
    const double moving = seconds - std::min(seconds,frozen)
        - std::max(0.0,std::min(seconds,chilled)-frozen)*chillSlow;
    auto decay = [](double& timer,double dt) {
        timer -= dt;
        if (timer < epsilon) timer = 0;
    };
    effectAge += seconds;
    hitTime = std::max(0.f,hitTime-float(seconds));
    attackTime = std::max(0.f,attackTime-float(seconds));
    decay(reactionLock,seconds);
    decay(conductTime,seconds);
    decay(frozen,seconds);
    decay(immune,seconds);
    decay(chilled,seconds);
    if (!chilled) chillStacks = 0;
    while (seconds > 0 && isAlive) {
        double step = shocked > 0 ? std::min(seconds,shocked) : seconds;
        auto limit = [&](const Dot& dot) {
            if (dot.remaining > 0) step = std::min({step,dot.remaining,dot.next});
        };
        limit(burning);
        for (const auto& dot : poisons) limit(dot);
        auto tick = [&](Dot& dot, DamageKind kind) {
            if (!isAlive || !dot.remaining) return;
            decay(dot.remaining,step);
            decay(dot.next,step);
            if (!dot.next) {
                dot.source->hit(*this,dot.damage,dot.transferred ? DamageKind::Reaction : kind,owner,dot.bounty);
                if (isAlive && dot.venom.source)
                    dot.venom.source->hit(*this,static_cast<int>(std::lround(dot.damage*dot.venom.factor)),
                                          DamageKind::Reaction,owner,dot.venom.bounty);
                dot.next = period;
            }
            if (!dot.remaining) dot = {};
        };
        tick(burning,DamageKind::Burning);
        for (auto& dot : poisons) tick(dot,DamageKind::Poison);
        decay(shocked,step);
        seconds -= step;
    }
    return moving;
}

void Enemy::drawStatus(SpriteBatch& target) const {
    if (!isAlive || !(burning.remaining || chilled || frozen)) return;
    const auto& atlas = textureManager->getWorldAtlas().traps;
    const float factor = std::min(1.f,visualSize()/48.f);
    // Use the same rounded anchor as frame() so status art follows the body.
    const auto center = visualCenter();
    const sf::Vector2f foot{std::round(center.x),std::round(center.y)+1};
    if (burning.remaining) {
        auto fire = atlas.sprite("flame");
        fire.setPosition(foot);
        fire.setScale(.14f,.12f+.02f*std::sin(float(effectAge)*19.f));
        fire.scale(factor,factor);
        target.draw(fire);
    }
    if (frozen || chilled) {
        auto ice = atlas.sprite("freeze");
        ice.setPosition(foot);
        ice.setScale(frozen ? .18f : .11f,frozen ? .2f : .08f);
        ice.setColor({255,255,255,210});
        ice.scale(factor,factor);
        target.draw(ice);
    }
}

void Enemy::appendEffects(sf::VertexArray& mesh) const {
    if (!isAlive) return;
    const float factor = std::min(1.f,visualSize()/48.f);
    const auto c = visualCenter() + sf::Vector2f(0,5-15*factor);
    const int frame = static_cast<int>(effectAge*9);
    auto box = [&](float x,float y,float w,float h,sf::Color color) {
        art::rect(mesh,c+sf::Vector2f(x,y)*factor,w,h,color);
    };
    if (chilled || frozen) {
        for (int i=0;i<(frozen ? 3 : chillStacks);++i)
            box(-8+6.f*float(i),-24,4,4,{175,245,255});
    }
    const int stacks = poisonCount();
    if (stacks) {
        // Orbiting venom and one pip per active stack.
        for (int i=0;i<5;++i) {
            const float a = float(i)*1.257f+float(frame)*0.17f;
            const float x = 22*std::cos(a), y = 22*std::sin(a);
            box(x-3,y-3,6,6,{40,55,22});
            box(x-2,y-2,4,4,art::tint(Element::Poison));
            box(x-1,y-2,2,2,{235,255,162});
        }
        box(-15,19,float(stacks)*6*factor+1,6,{40,55,22});
        for (int i=0;i<stacks;++i) box(-14+6.f*float(i),20,4,4,{193,255,106});
    }
    if (shocked) {
        for (float side : {-1.f,1.f}) for (int i=0;i<12;++i) {
            const float x = side*(15+3.f*float((i+frame)%4));
            box(x-2,-24+float(i)*4.f,5,5,art::tint(Element::Lightning));
            box(x,-24+float(i)*4.f,1,4,{249,226,255});
        }
    }
    if (conductTime) {
        box(-13,-31,26,4,{108,225,255});
        box(-8,-35,16,4,{211,145,255});
    }
}
