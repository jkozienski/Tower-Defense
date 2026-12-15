#pragma once
#include "entities/enemies/Enemy.h"
#include "entities/enemies/EnemyEasy.h"
#include "entities/enemies/EnemyMedium.h"
#include "entities/enemies/EnemyHard.h"
#include "entities/Player.h"

#include <vector>
#include <algorithm>
#include <ranges>
#include <iostream>
#include <random>

class WaveManager {
private:
    std::vector<std::vector<Enemy*>> waves;
    std::vector<Enemy*> enemiesInWave;
    TextureManager* textureManager;
    Map* map;
    Player* player;
    bool waveExists;
    int currentWaveNumber = 0;

public:
    WaveManager(Map* map, Player* player, TextureManager* textureManager);

    ~WaveManager();

    const bool& getWaveExists() const;

    void generateWave(int minEasy, int maxEasy, int minMedium, int maxMedium, int minHard, int maxHard);

    const std::vector<std::vector<Enemy*>>& getWaves() const;
    const std::vector<Enemy*>& getEnemies() const;

    const int getWaveNumber();
    void startNewWave();

    void update(const float& dt);
    void render(sf::RenderTarget* target);
};
