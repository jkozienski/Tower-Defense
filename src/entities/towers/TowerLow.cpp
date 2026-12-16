#include "entities/towers/TowerLow.h"

TowerLow::TowerLow( float shotSpeed, TextureManager* texturesIn,SoundManager* audio, WaveManager* waves, Player* owner, int towerDamage, int towerRange, int towerCost)
    : Tower(shotSpeed, texturesIn, audio, waves, owner, towerDamage, towerRange, towerCost) {

    this->sprite.setTexture(this->textureManager->getTexture("TurretLVL1"));
    setModel(0);

    this->rangeCoverage.setRadius(static_cast<float>(towerRange));
    sf::Color rangeColor = sf::Color::Green;
    rangeColor.a = 32;
    this->rangeCoverage.setFillColor(rangeColor);
    this->fireInterval = sf::milliseconds(balance::towers[0].delayMs);
}

TowerLow::~TowerLow() = default;

void TowerLow::displayInfo() const
{
    std::cout << "Damage: " << damage << std::endl;
    std::cout << "Range: " << range << std::endl;
    std::cout << "Cost: " << cost << std::endl;
}

void TowerLow::updateMousePos(sf::RenderWindow* window)
{
    this->TEMPmousePos = sf::Mouse::getPosition(*window);
    mousePos = window->mapPixelToCoords(TEMPmousePos);
}
