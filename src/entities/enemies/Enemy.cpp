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

void Enemy::setPosition(sf::Vector2f newPosition) {
    // Targeting still uses the tile corner. Only the artwork pivots at its center.
    position = newPosition;
    shape.setPosition(position);
    sprite.setPosition(position + sf::Vector2f(map->getWidthTile()/2, map->getHeightTile()/2));
}

void Enemy::setHealth(int newHealth) { health = newHealth*100; }
int Enemy::takeHit(int hundredths, DamageKind kind) {
    if (shocked > 0) hundredths += static_cast<int>(std::lround(double(hundredths)*balance::elements::shockBonus));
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

void Enemy::appendEffects(sf::VertexArray& mesh) const {
    if (!isAlive) return;
    const auto c = position + sf::Vector2f(24,24);
    const int frame = static_cast<int>(effectAge*9);
    auto box = [&](float x,float y,float w,float h,sf::Color color) {
        art::rect(mesh,c+sf::Vector2f(x,y),w,h,color);
    };
    auto aura = [&](Element e) {
        auto color = art::tint(e);
        color.a = 52;
        box(-23,-23,46,46,color);
        color.a = 210;
        for (int i=0;i<16;++i) {
            const float a = float(i)*0.392699f;
            box(27*std::cos(a)-2,27*std::sin(a)-2,4,4,color);
        }
    };
    if (chilled || frozen) {
        aura(Element::Ice);
        if (frozen) box(-20,-20,40,40,{120,222,255,140});
        for (int i=0;i<(frozen ? 3 : chillStacks);++i) {
            box(-18+14.f*float(i),-24,8,12,{155,235,255});
            box(-16+14.f*float(i),-28,4,12,{225,252,255});
        }
    }
    if (burning.remaining) {
        aura(Element::Fire);
        for (int i=0;i<4;++i) {
            const float x = -21+11.f*float(i), h = 8+3.f*float((i+frame)%4);
            box(x,22-h,9,h,art::tint(Element::Fire));
            box(x+3,17-h,4,h,{255,191,47});
            box(x+2,2-float((frame*3+13*i)%28),3,4,{255,218,97});
        }
    }
    const int stacks = poisonCount();
    if (stacks) {
        aura(Element::Poison);
        for (int i=0;i<5;++i) {
            const float a = float(i)*1.257f+float(frame)*0.17f;
            box(26*std::cos(a)-3,26*std::sin(a)-3,6,6,art::tint(Element::Poison));
        }
        for (int i=0;i<stacks;++i) box(-14+6.f*float(i),20,4,4,{193,255,106});
    }
    if (shocked) {
        for (float side : {-1.f,1.f}) for (int i=0;i<12;++i) {
            const float x = side*(15+3.f*float((i+frame)%4));
            box(x-3,-24+float(i)*4.f,7,5,art::tint(Element::Lightning));
            box(x-1,-24+float(i)*4.f,3,4,{249,226,255});
        }
    }
    if (conductTime) {
        box(-13,-31,26,4,{108,225,255});
        box(-8,-35,16,4,{211,145,255});
    }
}
