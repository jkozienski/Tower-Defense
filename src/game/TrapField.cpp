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
    slots[i] = Trap{kind,spec.hp,spec.waves};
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
    unit.lastTrigger = i;
    ++t.triggers;
    t.cooldown = spec.cooldown;
    switch (t.kind) {
    case TrapKind::Spike:
        t.combat.hit(unit,spec.damage*100,DamageKind::Standard,player,0);
        break;
    case TrapKind::Poison:
        // Refresh one effect without postponing its next tick.
        if (!unit.poisonTicks) unit.poisonTimer = balance::poisonPeriod;
        unit.poisonSource = i;
        unit.poisonTicks = static_cast<int>(std::round(spec.duration/balance::poisonPeriod));
        break;
    case TrapKind::Freeze:
        unit.frozen = spec.duration;
        break;
    case TrapKind::Mine:
        for (const auto& victim : units) {
            if (victim->travelled < 0 || !victim->getAlive()) continue;
            const auto delta = victim->getPosition() + sf::Vector2f(map.getWidthTile(),map.getHeightTile())/2.f
                               - map.waypoints()[i];
            if (delta.x*delta.x+delta.y*delta.y <= spec.radius*spec.radius)
                t.combat.hit(*victim,spec.damage*100,DamageKind::Explosion,player,0);
        }
        remove(i);
        break;
    default: break;
    }
}

void TrapField::update(float dt, const Units& units, Player& player, DamageSink* feedback) {
    if (!active || dt <= 0) {
        for (const auto& unit : units) unit->update(dt);
        return;
    }
    for (auto& slot : slots)
        if (slot) slot->cooldown = std::max(0.f,slot->cooldown-dt);
    const auto& distances = map.cumulativeDistances();
    const auto& points = map.waypoints();
    double ahead = std::numeric_limits<double>::infinity();
    // Spawn order is also lane order. Limit movement along the original polyline.
    for (const auto& ptr : units) {
        auto& unit = *ptr;
        if (!unit.getAlive()) continue;
        if (unit.poisonTicks) {
            unit.poisonTimer -= dt;
            while (unit.poisonTicks && unit.poisonTimer <= 0.00001f) {
                unit.poisonTimer += balance::poisonPeriod;
                --unit.poisonTicks;
                auto& source = *slots[unit.poisonSource];
                if (source.combat.hit(unit,balance::trap(source.kind).damage*100,DamageKind::Poison,player,0)) break;
            }
            if (!unit.getAlive()) continue;
        }
        const auto next = unit.nextPoint;
        const auto tile = unit.travelled < 0 ? 0 : next-1 +
            static_cast<std::size_t>(unit.travelled >= (distances[next-1]+distances[next])/2);
        float step = dt;
        if (slots[tile]) {
            if (slots[tile]->kind == TrapKind::Slow) step *= balance::slowFactor;
            trigger(tile,unit,units,player);
            if (!unit.getAlive()) continue;
        }
        const bool frozen = unit.frozen > 0;
        unit.frozen = std::max(0.f,unit.frozen-dt);
        if (frozen) step = 0;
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
        if (feedback) feedback->report(points[next]-sf::Vector2f(0,map.getHeightTile()/2),loss*100,DamageKind::Structure);
        if (!barrier.hp) remove(next);
    }
}
