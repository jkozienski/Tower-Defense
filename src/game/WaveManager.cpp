#include "game/WaveManager.h"
#include "entities/enemies/EnemyEasy.h"
#include "entities/enemies/EnemyMedium.h"
#include "entities/enemies/EnemyHard.h"

#include <random>

WaveManager::WaveManager(Map* levelMap, Player* owner, TextureManager* texturesIn)
    : textureManager(texturesIn), map(levelMap), player(owner) {}

void WaveManager::generateWave(int minEasy, int maxEasy, int minMedium, int maxMedium, int minHard, int maxHard) {
    std::random_device rd;
    std::mt19937 gen(rd());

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

    sf::Vector2f offset = sf::Vector2f(100.f, 0.f);
    sf::Vector2f currEnemyMidPos;
    for (int i = 0; i < numMedium; ++i) {
        currEnemyMidPos = sf::Vector2f(map->getHeightTile() * 1.25f * -static_cast<float>(i), map->getWidthTile() * 2) - offset;
        enemies.push_back(std::make_unique<EnemyMedium>(
            currEnemyMidPos, hpMid, 100, 10, 0.08f, 9, 75, this->map, this->textureManager, this->player));
    }

    sf::Vector2f currEnemyEasyPos;
    for (int i = 1; i <= numEasy; ++i) {
        currEnemyEasyPos = currEnemyMidPos + sf::Vector2f(map->getHeightTile() * 1.5f * -static_cast<float>(i), 0.f);
        enemies.push_back(std::make_unique<EnemyEasy>(
            currEnemyEasyPos, hpEasy, 10, 10, 0.08f, 5, 50, this->map, this->textureManager, this->player));
    }

    sf::Vector2f currEnemyHardPos;
    for (int i = 1; i <= numHard; ++i) {
        currEnemyHardPos = currEnemyEasyPos + sf::Vector2f(map->getHeightTile() * 1.5f * -static_cast<float>(i), 0.f);

        enemies.push_back(std::make_unique<EnemyHard>(
            currEnemyHardPos, hpHard, 100, 10, 0.08f, 16, 100, this->map, this->textureManager, this->player));
    }
}

void WaveManager::startNewWave() {
    if (getWaveExists()) return;

    ++currentWaveNumber;
    generateWave(2, 3, 1, 2, 0, 2);
}

void WaveManager::update(const float& dt) {
    for (const auto& enemy : enemies) {
        enemy->update(dt);
    }

    // Preserve spawn order: towers select the first enemy within range.
    std::erase_if(enemies, [](const auto& enemy) {
        return !enemy->getAlive() || enemy->getFinished();
    });
}

void WaveManager::render(sf::RenderTarget* target) {
    for (const auto& enemy : enemies) {
        enemy->render(target);
    }
}
