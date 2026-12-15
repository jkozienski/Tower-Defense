#pragma once
#include "entities/towers/Tower.h"
class TowerMid : public Tower {
public:
    TowerMid( float shotSpeed, TextureManager* texturesIn, SoundManager* audio,WaveManager* waves, Player* owner, int towerDamage, int towerRange, int towerCost);

    ~TowerMid();

    void displayInfo() const override;
    void updateMousePos(sf::RenderWindow* window) override;
};
