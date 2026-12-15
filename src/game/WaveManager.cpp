#include "game/WaveManager.h"
#include "entities/enemies/EnemyEasy.h"
#include "entities/enemies/EnemyMedium.h"
#include "entities/enemies/EnemyHard.h"

#include <random>
#include <cmath>

WaveManager::WaveManager(Map* levelMap, Player* owner, TextureManager* texturesIn)
    : textureManager(texturesIn), map(levelMap), player(owner) {}

void WaveManager::generateWave(int minEasy, int maxEasy, int minMedium, int maxMedium, int minHard, int maxHard) {
    auto& gen = rng;

    std::uniform_int_distribution<> distEasy(minEasy + this->currentWaveNumber, maxEasy + this->currentWaveNumber);
    std::uniform_int_distribution<> distMedium(minMedium + this->currentWaveNumber, maxMedium + this->currentWaveNumber);
    std::uniform_int_distribution<> distHard(minHard + this->currentWaveNumber, maxHard + this->currentWaveNumber);

    int numEasy = distEasy(gen);
    int numMedium = distMedium(gen);
    int numHard = distHard(gen);

    int hpMid= 30;
    int hpEasy= 25;
    int hpHard = 38;
    enemies.reserve(numMedium + numEasy + numHard);

    if (this->currentWaveNumber % 3 == 0) {
        const float bonus = static_cast<float>(currentWaveNumber) * 1.2f;
        hpMid = static_cast<int>(static_cast<float>(hpMid) + bonus);
        hpEasy = static_cast<int>(static_cast<float>(hpEasy) + bonus);
        hpHard = static_cast<int>(static_cast<float>(hpHard) + bonus);

    }

    auto spawn = map->waypoints().front() - sf::Vector2f(map->getWidthTile()/2,map->getHeightTile()/2);
    for (int i = 0; i < numMedium; ++i) {
        enemies.push_back(std::make_unique<EnemyMedium>(
            spawn, hpMid, 100, 10, 160.f, 9, 75, map, textureManager, player));
        spawn.x -= map->getWidthTile()*1.25f;
    }
    for (int i = 0; i < numEasy; ++i) {
        enemies.push_back(std::make_unique<EnemyEasy>(
            spawn, hpEasy, 10, 10, 160.f, 5, 50, map, textureManager, player));
        spawn.x -= map->getWidthTile()*1.5f;
    }
    for (int i = 0; i < numHard; ++i) {
        enemies.push_back(std::make_unique<EnemyHard>(
            spawn, hpHard, 100, 10, 160.f, 16, 100, map, textureManager, player));
        spawn.x -= map->getWidthTile()*1.5f;
    }
    const auto guaranteed = std::uniform_int_distribution<std::size_t>(0,enemies.size()-1)(rng);
    std::bernoulli_distribution extra(upgrades::extraCarrierChance);
    for (std::size_t i = 0; i < enemies.size(); ++i)
        enemies[i]->setCarrier(i == guaranteed || extra(rng));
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
    generateWave(2, 3, 1, 2, 0, 2);
}

int WaveManager::secondsUntilWave() const {
    return static_cast<int>(std::ceil(intermission));
}

void WaveManager::update(const float& dt) {
    if (enemies.empty()) {
        if (intermission > 0 && player->getHealth() > 0) {
            intermission -= dt;
            if (intermission <= 0) startNewWave();
        }
        return;
    }

    for (const auto& enemy : enemies) {
        enemy->update(dt);
        if (!enemy->getAlive() && !enemy->getFinished() && enemy->getHealth() == 0
            && enemy->carriesUpgrade()) ++pending;
    }

    // Preserve spawn order: towers select the first enemy within range.
    std::erase_if(enemies, [](const auto& enemy) {
        return !enemy->getAlive() || enemy->getFinished();
    });
    if (enemies.empty() && player->getHealth() > 0) {
        player->reward(upgrades::waveReward,player->globals()[upgrades::Income]);
        if (!pending) intermission = breakDuration;
    }
}

void WaveManager::render(sf::RenderTarget* target) {
    for (const auto& enemy : enemies) {
        if (enemy->carriesUpgrade()) {
            sf::CircleShape halo(28.f,20);
            halo.setPosition(enemy->getPosition()-sf::Vector2f(4,4));
            halo.setFillColor({255,211,38,100});
            halo.setOutlineThickness(3);
            halo.setOutlineColor({255,207,0});
            target->draw(halo);
        }
        enemy->render(target);
    }
}
