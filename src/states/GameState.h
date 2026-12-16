#pragma once
#include "core/State.h"
#include "ui/MenuUI.h"
#include "ui/FloatingDamageText.h"
#include <filesystem>
#include "ui/UpgradeUI.h"
#include "entities/enemies/Enemy.h"
#include "ui/GameplayUI.h"
#include "entities/Projectile.h"
#include "entities/Player.h"
#include "game/Map.h"
#include "entities/towers/Tower.h"

class GameState : public State
{
    friend struct GameTests;
private:
    meta::Profile& progression;
    FloatingDamageText damageText{font};
    Difficulty level = Difficulty::Medium;
    std::uint32_t seed = 0;
    bool fromFile = false, debug = false, preview = true;
    sf::VertexArray arrows{sf::Triangles};
    sf::String diagnostics;
    void drawHudStatus(const ui::Canvas& c) const;
    MenuUI difficulty, reroll, startButton, back;
    sf::String mapSource, routeLength;
    void regenerate(const MapGenerationConfig& config, const std::string& fallback = "assets/maps/map.txt");
    void begin();
    void drawPreview(sf::RenderTarget& target);
    void drawBattlefield(sf::RenderTarget& target);
    void buildOverlay();

	void pauseGame();
	std::unique_ptr<Map> map;
    struct Decoration {
        sf::Vector2f cell;
        sf::Sprite sprite;
    };
    std::vector<Decoration> decorations;
    sf::VertexArray worldSprites{sf::Quads};
    sf::Sprite cave, gate;
    void positionStructures();
    void buildDecorations();
    void drawDecorations(sf::RenderTarget& target);
	std::unique_ptr<Player> player;
	std::unique_ptr<WaveManager> waveManager;
	std::vector<std::unique_ptr<Tower>> towers;
	std::unique_ptr<GameplayUI> gameplayUI;

    UpgradeUI upgradeUI;
    bool paused = false;
    sf::Clock pauseClock;
    sf::Time pausedTime;
    std::filesystem::path preferences;
    MenuUI menu, resume, numbers, quieter, volume, louder, leave, title;
    void updateLabels();
    void unpause();
    void pauseClick(sf::Vector2f pos);
    void renderPause(sf::RenderTarget& target) const;
    std::unique_ptr<UpgradeDraft> draft;
    bool showGlobals = false;
    bool waitForMouseUp = false;
    float rewardTime = 0;
    meta::Points rewardAmount = 0;
    double accumulated = 0;
    void simulateFrame(double seconds);
    sf::Clock gameClock;
	int lastHealthCheckSecond = 0;

	[[nodiscard]] bool checkForDefeat(int elapsedSeconds);

public:
	GameState(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio,
              meta::Profile& profile, std::filesystem::path settings = "damage-numbers.cfg");

	void handleInput(sf::Event& event) override;
    void updateKeybinds(const float& dt) override;
	void update(const float& dt) override;
	void render(sf::RenderTarget* target = nullptr) override;
};
