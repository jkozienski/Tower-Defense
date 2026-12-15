#pragma once
#include <cmath>
#include "game/DamageSink.h"

#include <SFML/Graphics.hpp>

#include "game/Map.h"
#include "resources/TextureManager.h"
#include "entities/Player.h"

class Enemy {
    friend struct GameTests;
    friend class TrapField;
    float frozen = 0, poisonTimer = 0;
    int poisonTicks = 0;
    std::size_t poisonSource = 0, lastTrigger = 0;
    DamageSink* feedback = nullptr;
protected:
	sf::RectangleShape shape;
	sf::Sprite sprite;
	sf::Texture texture;
	sf::Vector2f position;
    void updateFacing();

	TextureManager* textureManager;
	Map* map;
	Player* player;

	int health; // hundredths of an HP, so small bonuses are never rounded away
    bool carrier = false;
	int maxHealth;
	int damage;
	float speed;

	bool isAlive = true;
	bool isFinished = false;

    std::size_t nextPoint = 1;
    double travelled = 0;
    void alignSprite();

	int coins;
	int score;

public:
	Enemy(const sf::Vector2f& startPos, int initialHealth, int /*healthLimit*/, int baseDamage, float initialSpeed, int initialCoins, int initialScore, Map* levelMap, TextureManager* texturesIn, Player* owner);
	virtual ~Enemy();

	virtual void update(const float& dt) = 0;
	virtual void render(sf::RenderTarget* target) = 0;

	sf::Vector2f getPosition() const;
	int getHealth() const;
	int getDamage() const;
	double getPathProgress() const;
    double getRemainingDistance() const;
    float getSpeed() const;
	int getCoins() const;
	int getScore() const;
	const bool& getAlive() const;
	const bool& getFinished() const;
	const sf::RectangleShape& getShape() const;
	void setPosition(sf::Vector2f newPosition);
	void setHealth(int newHealth);
	int takeHit(int hundredths, DamageKind kind = DamageKind::Standard);
    void setDamageSink(DamageSink* sink) { feedback = sink; }
    bool carriesUpgrade() const { return carrier; }
    void setCarrier(bool value) { carrier = value; }

	void setDamage(int newDamage);
	void setSpeed(float newSpeed);
	void setAlive(bool newAlive);
    void drawHealthOnHover(sf::RenderTarget& target, sf::Vector2f cursor) const;
	sf::FloatRect getGlobalBounds() const;
	void moveToNextTile(const Map* levelMap,const float& dt);

};
