#include "game/WaveManager.h"
#include "entities/enemies/EnemyEasy.h"
#include "entities/enemies/EnemyMedium.h"
#include "entities/enemies/EnemyHard.h"

#include "resources/SpriteBatch.h"
#include "entities/towers/Tower.h"
#include <random>
#include <cmath>

WaveManager::WaveManager(Map* levelMap, Player* owner, TextureManager* texturesIn, Difficulty difficulty, meta::Profile& account, DamageSink* sink, unsigned seed)
    : formationSeed(seed), feedback(sink), textureManager(texturesIn), map(levelMap), player(owner), level(difficulty), run(account,difficulty), traps(*levelMap,owner->globals().permanent) {
    carrierHalo.setFillColor({255,211,38,100});
    carrierHalo.setOutlineThickness(3);
    carrierHalo.setOutlineColor({255,207,0});
}

void WaveManager::generateWave() {
    const auto wave = balance::wave(level,currentWaveNumber);
    auto spawn = map->waypoints().front() - sf::Vector2f(map->getWidthTile()/2,map->getHeightTile()/2);
    // Independent stream: visual choices must never consume combat RNG.
    std::minstd_rand formation(formationSeed ^ (unsigned(currentWaveNumber)*2654435761u));
    float side = formation()%2 ? 1.f : -1.f;
    auto group = [&]<class Unit>(std::size_t i) {
        const auto& stats = balance::enemies[i];
        for (int j = 0; j < wave.count[i]; ++j) {
            enemies.push_back(std::make_unique<Unit>(spawn,wave.hp[i],wave.hp[i],1,wave.speed,
                stats.coins,stats.score,map,textureManager,player));
            enemies.back()->setDamageSink(feedback);
            enemies.back()->setLane(side*(.35f+float(formation()%66)*.01f));
            if (formation()%5) side = -side;
            spawn.x -= map->getWidthTile()*stats.spacing;
        }
    };
    group.template operator()<EnemyMedium>(0);
    group.template operator()<EnemyEasy>(1);
    group.template operator()<EnemyHard>(2);
    const auto guaranteed = std::uniform_int_distribution<std::size_t>(0,enemies.size()-1)(rng);
    std::bernoulli_distribution extra(upgrades::extraCarrierChance);
    for (std::size_t i = 0; i < enemies.size(); ++i)
        enemies[i]->setCarrier(i == guaranteed || extra(rng));
}

// Secondary hits shock but never start a new chain. Spawn order breaks distance ties.
void WaveManager::applyLightning(Enemy& target, CombatStats& source, int bounty,
                                 double power, double duration) {
    using namespace balance::elements;
    if (!target.getAlive() || target.getFinished()) return;
    target.applyStatus(Element::Lightning,source,bounty,power,duration);
    std::array<Enemy*,chainJumps+1> visited{&target};
    for (int jump = 0; jump < chainJumps; ++jump) {
        Enemy* next = nullptr;
        float best = chainRadius*chainRadius;
        for (const auto& candidate : enemies) {
            if (!candidate->getAlive() || candidate->getFinished() || !candidate->hasSpawned()
                || std::find(visited.begin(),visited.end(),candidate.get()) != visited.end()) continue;
            const auto delta = candidate->getPosition()-visited[jump]->getPosition();
            const auto distance = delta.x*delta.x + delta.y*delta.y;
            if (distance < best || (!next && distance == best)) {
                best = distance;
                next = candidate.get();
            }
        }
        if (!next) break;
        visited[jump+1] = next;
        source.hit(*next,static_cast<int>(std::lround(chainDamage*100*power)),DamageKind::Lightning,*player,bounty);
        next->applyStatus(Element::Lightning,source,bounty,power,duration);
    }
}

bool WaveManager::critical(int chance) {
    return chance > 0 && std::uniform_int_distribution<int>(1,100)(rng) <= chance;
}

void WaveManager::resolveChoice() {
    if (choices() && --pending == 0) intermission = breakDuration;
}

void WaveManager::startNewWave() {
    if (getWaveExists() || pending || player->getHealth() <= 0) return;

    intermission = 0;
    ++currentWaveNumber;
    generateWave();
}

int WaveManager::secondsUntilWave() const {
    return static_cast<int>(std::ceil(intermission));
}

void WaveManager::update(const float& dt) {
    for (auto& body : remains) body.age += dt;
    std::erase_if(remains, [](const Remains& body) { return body.age >= .48f; });
    traps.update(dt,enemies,*player,feedback);
    if (enemies.empty()) {
        if (intermission > 0 && player->getHealth() > 0) {
            intermission -= dt;
            if (intermission <= 0) startNewWave();
        }
        return;
    }

    for (const auto& enemy : enemies) {
        if (!enemy->getAlive() && !enemy->getFinished() && enemy->getHealth() == 0) {
            if (enemy->carriesUpgrade()) ++pending;
            if (enemy->hasSpawned()) remains.push_back({enemy->deathPose()});
        }
    }

    // Preserve spawn order: towers select the first enemy within range.
    std::erase_if(enemies, [](const auto& enemy) {
        return !enemy->getAlive() || enemy->getFinished();
    });
    if (enemies.empty() && player->getHealth() > 0) {
        run.complete(currentWaveNumber);
        traps.finishWave();
        if (currentWaveNumber % meta::regenPeriod == 0)
            player->increaseHealth(player->globals().permanent.bonus(meta::Power::Regen));
        player->reward(balance::profile(level).waveReward,player->globals()[upgrades::Income]);
        if (!pending) intermission = breakDuration;
    }
}

void WaveManager::render(sf::RenderTarget* target, const std::vector<std::unique_ptr<Tower>>& towers) {
    layers.clear();
    effects.clear();
    SpriteBatch batch(*target,sprites);
    // Include the lifted ground anchor, death frames, status art and carrier halo.
    const auto& view = target->getView();
    const auto half = view.getSize()*.5f + sf::Vector2f(52,52);
    const sf::FloatRect visible(view.getCenter()-half,half*2.f);
    const bool rotated = view.getRotation()!=0.f;
    for (const auto& body : remains) {
        auto frame = body.first;
        auto rect = frame.getTextureRect();
        rect.left += std::min(5,int(body.age/.08f))*rect.width;
        frame.setTextureRect(rect);
        batch.draw(frame);
    }
    for (const auto& enemy : enemies) {
        if (!enemy->getAlive() || enemy->getFinished()) continue;
        const auto center = enemy->visualCenter();
        if (!rotated && !visible.contains(center)) continue;
        layers.push_back({center.y+5,layers.size(),enemy.get(),nullptr});
    }
    for (const auto& tower : towers)
        layers.push_back({tower->getPosition().y+48,layers.size(),nullptr,tower.get()});
    std::sort(layers.begin(),layers.end(),[](const Layer& a,const Layer& b) {
        return a.y==b.y ? a.order<b.order : a.y<b.y;
    });
    for (const auto& layer : layers) {
        if (layer.tower) {
            layer.tower->render(batch);
            continue;
        }
        const auto* enemy = layer.enemy;
        const auto center = enemy->visualCenter();
        if (enemy->carriesUpgrade()) {
            carrierHalo.setPosition(std::round(center.x)-28,std::round(center.y)-28);
            batch.draw(carrierHalo);
        }
        batch.draw(enemy->pose());
        enemy->drawStatus(batch);
        enemy->appendEffects(effects);
    }
    if (effects.getVertexCount()) batch.draw(effects);
}
