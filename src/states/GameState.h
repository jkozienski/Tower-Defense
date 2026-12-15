#pragma once
#include "core/State.h"
#include "ui/MenuUI.h"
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
    Difficulty level = Difficulty::Medium;
    std::uint32_t seed = 0;
    bool fromFile = false, debug = false, preview = true;
    sf::VertexArray arrows{sf::Triangles};
    sf::Text diagnostics;
    MenuUI difficulty, reroll, startButton, back;
    sf::Text previewHint;
    void regenerate(const MapGenerationConfig& config, const std::string& fallback = "assets/maps/map.txt");
    void begin();
    void drawPreview(sf::RenderTarget& target) const;
    void buildOverlay();

	std::unique_ptr<MenuUI> returnButton;
	std::unique_ptr<Map> map;
	std::unique_ptr<Player> player;
	std::unique_ptr<WaveManager> waveManager;
	std::vector<std::unique_ptr<Tower>> towers;
	std::unique_ptr<GameplayUI> gameplayUI;

    UpgradeUI upgradeUI;
    std::unique_ptr<UpgradeDraft> draft;
    bool showGlobals = false;
    bool waitForMouseUp = false;
    double accumulated = 0;
    void simulateFrame(double seconds);
    sf::Clock gameClock;
	int lastHealthCheckSecond = 0;

	[[nodiscard]] bool checkForDefeat(int elapsedSeconds);

public:
	GameState(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio);

	void handleInput(sf::Event& event) override;
    void updateKeybinds(const float& dt) override;
	void update(const float& dt) override;
	void render(sf::RenderTarget* target = nullptr) override;
};
