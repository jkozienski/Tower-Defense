#pragma once

#include <SFML/Graphics.hpp>

#include <string>

#include <array>
#include <optional>
#include <memory>
#include <vector>
#include "entities/Player.h"
#include "game/Map.h"
#include "resources/TextureManager.h"
#include "game/WaveManager.h"

#include "entities/towers/Tower.h"
#include "entities/towers/TowerLow.h"
#include "entities/towers/TowerMid.h"
#include "entities/towers/TowerHigh.h"

class GameplayUI {
    friend struct GameTests;
private:
    const sf::Font& font;
    int displayedCoins = -1;
    int displayedHealth = -1;
    int displayedWave = -1;
    int displayedSeconds = 0;
    sf::Text countdown;
    sf::VertexArray hourglass{sf::Quads};
    sf::RectangleShape timeTrack{{246.f, 12.f}};
    sf::RectangleShape timeFill{{240.f, 6.f}};
    int displayedScore = -1;
    sf::Text playerCoinsText;
    sf::Text coinAmount;
    sf::Text playerHealthText;
    sf::Text waveNumberText;
    sf::Text startGameText;
    sf::Text waveNumber;
    sf::Text playerScore;
    sf::Text scoreText;
    std::vector<sf::Text> turretCostText;

    sf::Sprite coinSprite;
    std::vector<sf::Sprite> healthSprites;
    sf::Sprite waveIconSprite;

    sf::RenderWindow* window;
    sf::Vector2i TEMPmousePos;
    sf::Vector2f mousePos;
    bool mouseLeftPressedLastFrame = false;
    // The preview confirmation may still be held over the wave button.
    bool mouseLeftPressed = true;
    bool mouseRightPressedLastFrame = false;
    bool mouseRightPressed = false;

    WaveManager* waveManager;
    Player* player;
    Map* map;
    TextureManager* textureManager;
    SoundManager* soundManager;
    std::array<sf::Sprite, 3> menuTowers;
    std::array<sf::Sprite,balance::traps.size()> trapIcons, trapActive, trapCooling;
    bool trapTab = false;
    std::size_t inspectedTrap = 0;
    void initTrapIcons();
    void drawShop(sf::RenderTarget& target) const;
    sf::FloatRect itemBox(std::size_t i) const;
    int itemPrice(std::size_t i) const;
    sf::FloatRect infoBox(std::size_t i) const;
    std::optional<std::size_t> selection;
    sf::Sprite preview, previewTop;
    sf::CircleShape previewRange;
    sf::RectangleShape highlight;
    sf::VertexArray buildSites{sf::Quads};
    std::vector<sf::FloatRect> freeCells;
    std::optional<sf::FloatRect> targetCell;
    bool previewVisible = false;
    void updatePlacement(float dt);
    void refreshSites(const std::vector<std::unique_ptr<Tower>>& towers);
    void clearSelection();
    bool canBuy() const;

    std::unique_ptr<Tower> createTower(std::size_t index) const;

    bool isHoveringIcon=false;

    void initTexts();
    std::array<int,3> prices = upgrades::prices;
    int paid = 0;
    void initTurretSprites();
    void initCoinSprite();
    void initWaveSprite();

public:
    GameplayUI(sf::RenderWindow* renderWindow,TextureManager* texturesIn, SoundManager* audio,WaveManager* waves, Player* owner, Map* levelMap);

    void updateMousePos();
    void updateMouseState();
    bool RightMouseClick();
    void updateCoinAmount();
    void updateHealth();
    void buyTower(std::vector<std::unique_ptr<Tower>>& towers, float dt);
    bool turretSelected() const;
    void checkWaveButton();

    bool placing() const { return selection.has_value(); }
    void cancelPurchase();
    bool inspectTrap(sf::Vector2f pos);
    bool showingTrap() const { return inspectedTrap != 0; }
    void closeTrap() { inspectedTrap = 0; }
    void drawTraps(sf::RenderTarget& target) const;
    void drawInfo(sf::RenderTarget& target) const;
    void renderPlacement(sf::RenderTarget& target) const;
    void pausePurchase();
    void pollInput(bool enabled);
    [[nodiscard]] sf::Vector2f cursorPosition() const { return mousePos; }
    void update(std::vector<std::unique_ptr<Tower>>& towers, float dt = 0.f);
    void renderOverlay(sf::RenderTarget* target);
    void render(sf::RenderTarget* target);

};
