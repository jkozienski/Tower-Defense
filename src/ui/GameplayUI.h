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
    int displayedHealth = -1;
    std::vector<sf::Sprite> healthSprites;
    sf::VertexArray healthQuads{sf::Quads};
    std::array<sf::String,3> priceLabels;
    const sf::FloatRect waveButton{1060,622,210,48};
    const sf::FloatRect waveStatus{1060,671,210,30};
    const sf::FloatRect waveTrack{1065,700,200,14};
    sf::FloatRect tabBox(bool traps) const;
    void drawWave(sf::RenderTarget& target) const;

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
    bool trapTab = false, placingTrap = false;
    struct Item { bool trap; std::size_t id; };
    std::size_t slotCount() const { return trapTab ? trapIcons.size() : menuTowers.size(); }
    Item slotItem(std::size_t slot) const { return {trapTab,slot}; }
    std::size_t inspectedTrap = 0;
    void initTrapIcons();
    void drawShop(sf::RenderTarget& target) const;
    sf::FloatRect itemBox(std::size_t i) const;
    int itemPrice(Item item) const;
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

    std::array<int,3> prices = upgrades::prices;
    int paid = 0;
    void initTurretSprites();

public:
    // Logical pixels in Display::fitView's 1296 x 720 canvas.
    static constexpr float barHeight = 34, tabsTop = 590, shopTop = 618;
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
    bool shortOfGold() const { return selection && player->getCoins()+paid < itemPrice({placingTrap,*selection}); }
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
    void render(sf::RenderTarget& target, bool globals) const;

};
