#pragma once
#include "core/State.h"
#include "ui/MenuUI.h"
#include "entities/enemies/Enemy.h"
#include "ui/GameplayUI.h"
#include "entities/Projectile.h"
#include "entities/Player.h"
#include "game/Map.h"
#include "entities/towers/Tower.h"

class GameState : public State
{
private:
	std::unique_ptr<MenuUI> returnButton;
	std::unique_ptr<Map> map;
	std::unique_ptr<Player> player;
	std::unique_ptr<WaveManager> waveManager;
	std::vector<std::unique_ptr<Tower>> towers;
	std::unique_ptr<GameplayUI> gameplayUI;

	sf::Clock gameClock;
	int lastHealthCheckSecond = 0;

	[[nodiscard]] bool checkForDefeat(int elapsedSeconds);
	void drawGameStateBG();

public:
	GameState(sf::RenderWindow* window, TextureManager* textureManager, SoundManager* soundManager);

	void updateKeybinds(const float& dt) override;
	void update(const float& dt) override;
	void render(sf::RenderTarget* target = nullptr) override;
};
