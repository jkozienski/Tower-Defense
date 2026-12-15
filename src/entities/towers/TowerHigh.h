#pragma once
#include "entities/towers/Tower.h"
class TowerHigh : public Tower {
public:
    TowerHigh(float shotSpeed, TextureManager* texturesIn, SoundManager* audio,WaveManager* waves,Player* owner, int towerDamage, int towerRange, int towerCost);
    ~TowerHigh();

    void displayInfo() const override;
    void updateMousePos(sf::RenderWindow* window) override;

};
