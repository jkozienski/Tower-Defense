#pragma once
#include "entities/enemies/Enemy.h"

#include "game/TrapField.h"
#include "game/Progression.h"
#include <memory>
#include <vector>

class Tower;
class WaveManager {
    friend struct GameTests;
    std::vector<std::unique_ptr<Enemy>> enemies;
    sf::VertexArray effects{sf::Quads}, sprites{sf::Quads};
    sf::CircleShape carrierHalo{28.f,20};
    unsigned formationSeed;
    struct Layer { float y; std::size_t order; Enemy* enemy; Tower* tower; };
    std::vector<Layer> layers;
    struct Remains {
        sf::Sprite first;
        float age = 0;
    };
    std::vector<Remains> remains;
    DamageSink* feedback;
    TextureManager* textureManager;
    Map* map;
    Player* player;
    std::mt19937 rng{std::random_device{}()};
    Difficulty level;
    int pending = 0;
    int currentWaveNumber = 0;
    meta::Run run;
    static constexpr double breakDuration = balance::breakSeconds;
    double intermission = 0;

    void generateWave();

public:
    TrapField traps;
    WaveManager(Map* levelMap, Player* owner, TextureManager* texturesIn, Difficulty difficulty, meta::Profile& account, DamageSink* sink = nullptr, unsigned seed = 0);

    [[nodiscard]] bool getWaveExists() const { return !enemies.empty(); }
    [[nodiscard]] float remainingFraction() const {
        return static_cast<float>(intermission / breakDuration);
    }
    [[nodiscard]] int secondsUntilWave() const;
    [[nodiscard]] int completedWaves() const { return run.completedWaves(); }
    [[nodiscard]] meta::Points crystalsEarned() const { return run.crystals(); }
    [[nodiscard]] int getWaveNumber() const { return currentWaveNumber; }

    // Enemy references are valid only until the next wave update.
    [[nodiscard]] const std::vector<std::unique_ptr<Enemy>>& getEnemies() const { return enemies; }

    int choices() const { return enemies.empty() && player->getHealth() > 0 ? pending : 0; }
    void resolveChoice();
    void applyLightning(Enemy& target, CombatStats& source, int bounty = 0,
                        double power = 1, double duration = 1);
    bool critical(int chance);
    void startNewWave();
    void update(const float& dt);
    void render(sf::RenderTarget* target, const std::vector<std::unique_ptr<Tower>>& towers);
};
