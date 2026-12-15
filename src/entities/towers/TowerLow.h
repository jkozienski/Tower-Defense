#pragma once
#include "entities/towers/Tower.h"
class TowerLow : public Tower {
public:
    TowerLow( float shotSpeed, TextureManager* texturesIn, SoundManager* audio, WaveManager* waves, Player* owner, int towerDamage, int towerRange, int towerCost);
    ~TowerLow();

    void displayInfo() const override;
    void updateMousePos(sf::RenderWindow* window) override;

};
