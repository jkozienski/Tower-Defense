#pragma once
#include "SFML/Window.hpp"
#include "SFML/Graphics.hpp"

#include "entities/Projectile.h"
#include "resources/TextureManager.h"
#include "resources/SoundManager.h"
#include "game/WaveManager.h"

#include <iostream>
#include <string>
#include <cmath>
#include <optional>

class Tower
{
    friend struct GameTests;
    [[nodiscard]] const Enemy* detectEnemies() const;
    void fire(const Enemy& target);

protected:
    sf::CircleShape shape;
    sf::CircleShape rangeCoverage;
    sf::Vector2f position;

    sf::Vector2i TEMPmousePos;
    sf::Vector2f mousePos;
    Player* player;
    WaveManager* waveManager;
    TextureManager* textureManager;
    SoundManager* soundManager;
    int damage;
    int range;
    int cost;
    bool showRange = false;

    std::optional<Projectile> projectile;
    float projectileSpeed;

public:

    Tower( float shotSpeed, TextureManager* texturesIn, SoundManager* audio, WaveManager* waves,Player* owner, int towerDamage, int towerRange, int towerCost);
    virtual ~Tower() = default;

    sf::Sprite sprite;
    virtual void displayInfo() const = 0;
    virtual void updateMousePos(sf::RenderWindow* window) = 0;
    void setPosition(float x, float y);
    sf::Vector2f& getPosition();
    void toggleRangeVisibility();
    void handleMouseInteraction(const sf::Vector2f& cursor);

    void checkCollisions();
    void updateProjectile(const float& dt);
    sf::Clock fireClock;
    sf::Time fireInterval;

    int getTowerCost();
    void update(const float& dt);
    void render(sf::RenderTarget* target);

};
