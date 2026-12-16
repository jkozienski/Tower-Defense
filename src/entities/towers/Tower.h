#pragma once
#include "SFML/Window.hpp"
#include "SFML/Graphics.hpp"

#include "entities/Projectile.h"
#include "resources/TextureManager.h"
#include "resources/SoundManager.h"
#include "game/WaveManager.h"
#include "game/CombatStats.h"

#include <iostream>
#include <string>
#include <cmath>
#include <optional>

class Tower
{
    friend struct GameTests;
    [[nodiscard]] const Enemy* detectEnemies() const;
    void turnTowards(const Enemy& target, float dt);
    sf::Vector2f muzzle() const;
    void fire(const Enemy& target);
    CombatStats combat;
    std::size_t model = 0;
    float phase = 0.f;
    float kick = 0.f;
    sf::Vector2f launchCorrection;
    sf::Sprite base, weapon;
    sf::Sprite posedWeapon() const;
    int completedAtBuild;
    struct Applied { upgrades::Card card; int amount; };
    std::vector<Applied> applied;

protected:
    void setModel(std::size_t index);
    sf::CircleShape shape;
    sf::CircleShape rangeCoverage;
    sf::Vector2f position;

    sf::Vector2i TEMPmousePos;
    sf::Vector2f mousePos;
    Player* player;
    WaveManager* waveManager;
    TextureManager* textureManager;
    SoundManager* soundManager;
    upgrades::Modifiers bonuses;
    int damage;
    int range;
    int cost;
    bool showRange = false;

    std::optional<Projectile> projectile;
    float projectileSpeed;

public:

    Tower( float shotSpeed, TextureManager* texturesIn, SoundManager* audio, WaveManager* waves,Player* owner, int towerDamage, int towerRange, int towerCost);
    virtual ~Tower() = default;

    // Legacy facing transform retained for combat and launch coordinates.
    sf::Sprite sprite;
    struct Art { const char *name, *icon, *base, *top; };
    static constexpr Art art[] = {
        {"Archer","archer","archer_base","crossbow"},
        {"Mage","mage","mage_base","crystal"},
        {"Cannon","cannon","cannon_base","cannon_top"}
    };
    const Art& appearance() const { return art[model]; }
    static sf::Sprite foundation(const SpriteAtlas& atlas, std::size_t index);
    static sf::Sprite mount(const SpriteAtlas& atlas, std::size_t index);
    void drawRange(sf::RenderTarget& target, bool selected) const;
    void drawEffects(SpriteBatch& target) const;
    virtual void displayInfo() const = 0;
    virtual void updateMousePos(sf::RenderWindow* window) = 0;
    void setPosition(float x, float y);
    sf::FloatRect footprint() const;
    sf::Vector2f& getPosition();
    void handleMouseInteraction(const sf::Vector2f& cursor);

    void checkCollisions();
    void updateProjectile(const float& dt);
    float cooldown = 0;
    sf::Time fireInterval;

    const CombatStats& stats() const { return combat; }
    int builtForWave() const { return completedAtBuild + 1; }
    int wavesSurvived() const { return waveManager->completedWaves() - completedAtBuild; }
    const auto& upgradesTaken() const { return applied; }
    const auto& local() const { return bonuses; }
    bool apply(upgrades::Card card);
    int criticalPercent() const {
        return 100*upgrades::criticalMultiplier + bonuses.permanent.bonus(meta::Power::CriticalDamage);
    }
    int hitHundredths() const { return damage * (100 + bonuses[upgrades::Damage]); }
    float radius() const { return static_cast<float>(range)*bonuses.factor(upgrades::Range); }
    float interval() const { return fireInterval.asSeconds()/bonuses.factor(upgrades::Speed); }
    int getTowerCost();
    void update(const float& dt);
    void render(SpriteBatch& target) const;

};
