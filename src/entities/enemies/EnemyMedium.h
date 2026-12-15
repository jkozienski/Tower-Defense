#pragma once
#include "entities/enemies/Enemy.h"

class EnemyMedium : public Enemy {
public:
    EnemyMedium(const sf::Vector2f& startPos, int initialHealth, int healthLimit,
        int baseDamage, float initialSpeed, int initialCoins, int initialScore, Map* levelMap, TextureManager* texturesIn, Player* owner);

    void update(const float& dt) override;
    void render(sf::RenderTarget* target) override;

};
