#pragma once
#include "entities/towers/Tower.h"
class TowerLow : public Tower {
public:
    TowerLow( float projectileSpeed, TextureManager* textureManager, SoundManager* soundManager, WaveManager* waveManager, Player* player, int towerDamage, int towerRange, int towerCost);
    ~TowerLow();

    void displayInfo() const override;
    void updateMousePos(sf::RenderWindow* window) override;

};
