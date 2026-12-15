#pragma once
#include "core/State.h"
#include "ui/MenuUI.h"
#include "entities/enemies/Enemy.h"
#include "ui/GameplayUI.h"
#include "entities/Projectile.h"
#include "entities/Player.h"
#include "game/Map.h"
#include "entities/towers/Tower.h"

#include <atomic>
#include <future>
#include <thread>
#include <mutex>
#include <chrono>

class GameState : public State
{
private:
	std::unique_ptr<MenuUI> returnButton;
	std::unique_ptr<Map> map;
	std::unique_ptr<Player> player;
	std::unique_ptr<WaveManager> waveManager;
	std::vector<std::unique_ptr<Tower>> towers;
	std::unique_ptr<GameplayUI> gameplayUI;

	std::thread workThread;
	std::mutex workMtx;
	std::atomic<bool> running;
	bool gameOver = false;

	sf::Clock gameClock;
	sf::Time gameDuration;
	std::future<void> asyncTimer;

public:
	GameState(sf::RenderWindow* window, TextureManager* textureManager, SoundManager* soundManager);
	virtual ~GameState();

	void checkPlayerHP();
	void drawGameStateBG();

	void startTimer();
	void stopTimer();
	void timerFunction();

	sf::Time getElapsedTime() const;

	std::pair<int, int> getGameDuration() const;

	void updateKeybinds(const float& dt);
	void update(const float& dt);
	void render(sf::RenderTarget* target = nullptr);

};
