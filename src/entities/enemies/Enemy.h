#pragma once
#include <cmath>
#include "game/Balance.h"
#include "game/CombatStats.h"
#include "game/DamageSink.h"

#include <SFML/Graphics.hpp>

#include "game/Map.h"
#include "resources/TextureManager.h"
#include "entities/Player.h"

class SpriteBatch;
class Enemy {
    friend struct GameTests;
    friend class TrapField;
    friend struct CombatStats;
    struct Bonus {
        CombatStats* source = nullptr;
        double factor = 0;
        int bounty = 0;
    };
    const WorldAtlas::Directions* rows = nullptr;
    float visualSize() const { return float(rows->front().rect.height); }
    sf::Sprite frame(int column) const;
    float lane = 0;
    sf::Vector2f lateral{};
    float hitTime = 0, attackTime = 0;
    bool walking = false;
    double effectAge = 0;
    double reactionLock = 0, conductTime = 0;
    Bonus conduct;
    struct Dot {
        // Towers and poison traps remain in stable storage until the wave ends.
        CombatStats* source = nullptr;
        double remaining = 0, next = 0;
        int damage = 0, bounty = 0;
        Bonus venom{};
        bool transferred = false;
    };
    Dot burning;
    std::array<Dot,balance::elements::poisonStacks> poisons{};
    double frozen = 0, immune = 0, chilled = 0, shocked = 0;
    int chillStacks = 0;
    bool boss = false;
    std::size_t lastTrigger = 0;
    DamageSink* feedback = nullptr;
protected:
	sf::RectangleShape shape;
	sf::Sprite sprite;
	sf::Vector2f position;
    void updateFacing();
    sf::Vector2f tileCenter() const;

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
    void alignSprite(const WorldAtlas::Directions& frames);

	int coins;
	int score;

public:
	Enemy(const sf::Vector2f& startPos, int initialHealth, int /*healthLimit*/, int baseDamage, float initialSpeed, int initialCoins, int initialScore, Map* levelMap, TextureManager* texturesIn, Player* owner);
	virtual ~Enemy();

	virtual void update(const float& dt) = 0;
	virtual void render(sf::RenderTarget* target);
    void setLane(float fraction);
    sf::Vector2f visualCenter() const { return tileCenter()+lateral; }
    sf::Sprite pose() const;
    sf::Sprite deathPose() const;

	sf::Vector2f getPosition() const;
	int getHealth() const;
	int getDamage() const;
	double getPathProgress() const;
    bool hasSpawned() const { return travelled >= 0; }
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
    void setBoss(bool value) { boss = value; }
    void freeze(double seconds);
    void applyStatus(Element element, CombatStats& source, int bounty = 0,
                     double power = 1, double duration = 1);
    double advanceStatuses(double seconds, Player& owner);
    int poisonCount() const;
    void appendEffects(sf::VertexArray& mesh) const;
    void drawStatus(SpriteBatch& target) const;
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
