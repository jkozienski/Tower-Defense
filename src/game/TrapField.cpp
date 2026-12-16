#include "game/TrapField.h"
#include <limits>
#include <numbers>

sf::FloatRect TrapField::cell(std::size_t i) const {
    const sf::Vector2f size(map.getWidthTile(),map.getHeightTile());
    return {map.waypoints()[i]-size/2.f,size};
}

std::size_t TrapField::indexAt(sf::Vector2f pos) const {
    for (std::size_t i=1; i+1<slots.size(); ++i)
        if (cell(i).contains(pos)) return i;
    return 0;
}

bool TrapField::available(std::size_t i, TrapKind kind, const Units& units) const {
    if (!i || i >= slots.size()-1 || slots[i] || kind == TrapKind::Count) return false;
    if (kind != TrapKind::Barricade) return true;
    const auto area = cell(i);
    return std::none_of(units.begin(),units.end(),[&](const auto& unit) {
        return unit->getAlive() && area.intersects(unit->getGlobalBounds());
    });
}

bool TrapField::place(std::size_t i, TrapKind kind, const Units& units) {
    if (!available(i,kind,units)) return false;
    const auto& spec = balance::trap(kind);
    slots[i] = Trap{kind,kind==TrapKind::Barricade ? barrierHP() : spec.hp,spec.waves};
    ++active;
    return true;
}

void TrapField::finishWave() {
    // Includes traps built during the wave, even if they never triggered.
    for (std::size_t i=0; i<slots.size(); ++i) {
        auto& slot = slots[i];
        if (slot && slot->wavesLeft > 0 && --slot->wavesLeft == 0) remove(i);
    }
}

void TrapField::remove(std::size_t i) {
    slots[i].reset();
    --active;
}

void TrapField::trigger(std::size_t i, Enemy& unit, const Units& units, Player& player) {
    auto& t = *slots[i];
    if (unit.lastTrigger == i || t.cooldown > 0) return;
    const auto& spec = balance::trap(t.kind);
    const int damage = spec.damage*(100+levels.bonus(meta::Power::Traps));
    const int bounty = levels.bonus(meta::Power::Kill);
    unit.lastTrigger = i;
    ++t.triggers;
    t.cooldown = spec.cooldown;
    if (t.kind != TrapKind::Freeze || unit.immune <= 0) t.flash = .24f;
    switch (t.kind) {
    case TrapKind::Spike:
        t.combat.hit(unit,damage,DamageKind::Standard,player,bounty);
        break;
    case TrapKind::Poison:
        unit.applyStatus(Element::Poison,t.combat,bounty,strength());
        react(unit,Element::Poison,units,t.combat,player,balance::reactions::trapImpactHp*100,bounty);
        break;
    case TrapKind::Freeze:
        if (unit.immune > 0) { --t.triggers; t.cooldown = 0; break; }
        unit.freeze(spec.duration*strength());
        react(unit,Element::Ice,units,t.combat,player,balance::reactions::trapImpactHp*100,bounty);
        break;
    case TrapKind::Mine:
        for (const auto& victim : units) {
            if (victim->travelled < 0 || !victim->getAlive()) continue;
            const auto delta = victim->getPosition() + sf::Vector2f(map.getWidthTile(),map.getHeightTile())/2.f
                               - map.waypoints()[i];
            if (delta.x*delta.x+delta.y*delta.y <= spec.radius*spec.radius) {
                if (!t.combat.hit(*victim,damage,DamageKind::Explosion,player,bounty))
                    react(*victim,Element::None,units,t.combat,player,damage,bounty);
            }
        }
        remove(i);
        break;
    default: break;
    }
}

void TrapField::update(float dt, const Units& units, Player& player, DamageSink* feedback) {
    if (!active || dt <= 0) {
        for (const auto& unit : units) {
            if (dt <= 0 || !unit->getAlive()) continue;
            const auto step = unit->advanceStatuses(dt,player);
            if (unit->getAlive()) unit->update(static_cast<float>(step));
        }
        return;
    }
    for (auto& slot : slots)
        if (slot) {
            slot->cooldown = std::max(0.f,slot->cooldown-dt);
            slot->flash = std::max(0.f,slot->flash-dt);
        }
    const auto& distances = map.cumulativeDistances();
    const auto& points = map.waypoints();
    double ahead = std::numeric_limits<double>::infinity();
    // Spawn order is also lane order. Limit movement along the original polyline.
    for (const auto& ptr : units) {
        auto& unit = *ptr;
        if (!unit.getAlive()) continue;
        const auto next = unit.nextPoint;
        const auto tile = unit.travelled < 0 ? 0 : next-1 +
            static_cast<std::size_t>(unit.travelled >= (distances[next-1]+distances[next])/2);
        float step = dt;
        if (slots[tile]) {
            if (slots[tile]->kind == TrapKind::Slow) step *= 1-slow();
            const bool mine = slots[tile]->kind == TrapKind::Mine;
            trigger(tile,unit,units,player);
            if (mine && !slots[tile] && feedback) feedback->detonate(points[tile],balance::trap(TrapKind::Mine).radius);
            if (!unit.getAlive()) continue;
        }
        const bool frozen = unit.frozen > 0;
        step *= static_cast<float>(unit.advanceStatuses(dt,player)/dt);
        if (!unit.getAlive()) continue;
        double stop = ahead-balance::queueSpacing;
        // When the leader has rounded a corner, keep the same physical gap
        // across the bend instead of compressing the two sprites diagonally.
        const double beyond = ahead-distances[next];
        if (beyond >= 0 && beyond < balance::queueSpacing && next+1 < points.size()) {
            const auto in = points[next]-points[next-1], out = points[next+1]-points[next];
            if (in.x*out.x + in.y*out.y == 0)
                stop = distances[next]-std::sqrt(balance::queueSpacing*balance::queueSpacing-beyond*beyond);
        }
        const bool wall = slots[next] && slots[next]->kind == TrapKind::Barricade;
        if (wall) stop = std::min(stop,distances[next-1]);
        // Do not overshoot a stop at the very next turn.
        if (next+1 < slots.size() && slots[next+1] && slots[next+1]->kind == TrapKind::Barricade)
            stop = std::min(stop,distances[next]);
        if (unit.speed > 0 && std::isfinite(stop)) {
            const float allowed = static_cast<float>(std::max(0.0,stop-unit.travelled)/unit.speed);
            step = std::min(step,std::nextafter(allowed,std::numeric_limits<float>::infinity()));
        }
        unit.update(step);
        if (!unit.getAlive()) continue;
        ahead = unit.travelled;
        if (!wall || unit.travelled < distances[next-1]-0.001) continue;
        const auto direction = points[next]-points[next-1];
        unit.sprite.setRotation(std::atan2(direction.y,direction.x)*180.f/std::numbers::pi_v<float>);
        auto& barrier = *slots[next];
        if (frozen || barrier.cooldown > 0) continue;
        barrier.cooldown = balance::barricadeHitPeriod;
        const int loss = std::min(barrier.hp,std::max(1,unit.getDamage()));
        barrier.hp -= loss;
        ++barrier.triggers;
        barrier.flash = .12f;
        unit.attackTime = .36f;
        if (feedback) feedback->report(points[next]-sf::Vector2f(0,map.getHeightTile()/2),loss*100,DamageKind::Structure);
        if (!barrier.hp) remove(next);
    }
}

Reaction TrapField::react(Enemy& u, Element incoming, const Units& units, CombatStats& source,
                          Player& owner, int impact, int bounty, double power, double duration) {
    using namespace balance::reactions;
    using enum Element;
    if (!u.getAlive() || u.reactionLock > 0) return Reaction::None;
    const bool fire = u.burning.remaining > 0, ice = u.frozen > 0 || u.chilled > 0;
    const bool poison = u.poisonCount() > 0, lightning = u.shocked > 0;
    auto pair = [incoming](Element a,Element b) { return incoming == a || incoming == b; };
    Reaction result = Reaction::None;
    if (incoming == None && u.frozen > 0) result = Reaction::Shatter;
    else if (fire && poison && pair(Fire,Poison)) result = Reaction::ToxicExplosion;
    else if (ice && lightning && pair(Ice,Lightning)) result = Reaction::Superconduct;
    else if (fire && lightning && pair(Fire,Lightning)) result = Reaction::Overload;
    else if (fire && ice && pair(Fire,Ice)) result = Reaction::ThermalShock;
    else if (poison && lightning && pair(Poison,Lightning)) result = Reaction::ToxicChain;
    else if (poison && ice && pair(Poison,Ice)) result = Reaction::FrostVenom;
    if (result == Reaction::None) return result;

    ++source.reactions;
    u.reactionLock = cooldown;
    if (u.feedback) u.feedback->reaction(u.getPosition()+sf::Vector2f(24,0),result);
    auto thaw = [&] {
        if (u.frozen > 0) u.immune = balance::elements::thawImmunity;
        u.frozen = u.chilled = u.chillStacks = 0;
    };
    auto deal = [&](Enemy& victim,double damage) {
        source.hit(victim,static_cast<int>(std::lround(damage*power)),DamageKind::Reaction,owner,bounty);
    };
    auto nearby = [&](const Enemy& other) {
        const auto d = other.getPosition()-u.getPosition();
        return other.getAlive() && other.hasSpawned() && !other.getFinished()
            && d.x*d.x+d.y*d.y <= radius*radius;
    };
    switch (result) {
    case Reaction::Shatter:
        thaw();
        deal(u,impact*shatter);
        break;
    case Reaction::ThermalShock:
        thaw();
        u.burning = {};
        deal(u,impact*thermal);
        break;
    case Reaction::Superconduct:
        thaw();
        u.shocked = 0;
        u.conductTime = conductSeconds*duration;
        u.conduct = {&source,physicalBonus*power,bounty};
        break;
    case Reaction::Overload:
    case Reaction::ToxicExplosion: {
        u.burning = {};
        if (result == Reaction::Overload) u.shocked = 0;
        else u.poisons = {};
        const double damage = result == Reaction::Overload ? impact*overload : toxicHp*100;
        deal(u,damage);
        for (auto& other : units)
            if (other.get()!=&u && nearby(*other)) deal(*other,damage);
        break;
    }
    case Reaction::ToxicChain: {
        u.shocked = 0;
        int left = chainTargets;
        for (auto& other : units) {
            if (other.get()==&u || !nearby(*other)) continue;
            auto& dots = other->poisons;
            auto slot = std::min_element(dots.begin(),dots.end(),
                [](const auto& a,const auto& b) { return a.remaining < b.remaining; });
            *slot = {&source,balance::elements::poisonSeconds*duration,balance::elements::period,
                     static_cast<int>(std::lround(balance::elements::poisonDamage*100*power)),bounty,{},true};
            if (!--left) break;
        }
        break;
    }
    case Reaction::FrostVenom:
        thaw();
        for (auto& dot : u.poisons) {
            if (!dot.remaining || dot.venom.source) continue;
            dot.venom = {&source,venomBonus*power,bounty};
            dot.remaining += venomExtension;
        }
        break;
    case Reaction::None: break;
    }
    return result;
}
