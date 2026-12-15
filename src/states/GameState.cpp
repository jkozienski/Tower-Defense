#include "states/GameState.h"

GameState::GameState(sf::RenderWindow* window, TextureManager* textureManager, SoundManager* soundManager) : State(window, textureManager, soundManager) {
    prepareBackground("GameStateBG");

	this->returnButton = std::make_unique<MenuUI>(font, sf::Vector2f(1, 1), sf::Vector2f(5.f, -2.f),
		sf::Color::Red, "X");

	this->player = std::make_unique<Player>(10, 0, 500);

	this->map = std::make_unique<Map>("assets/maps/map.txt",48.f,48.f,this->textureManager);

	this->waveManager = std::make_unique<WaveManager>(map.get(), player.get(), textureManager);

	this->gameplayUI = std::make_unique<GameplayUI>(this->window, this->textureManager,this->soundManager,waveManager.get(), player.get(), map.get());

	gameClock.restart();

	this->soundManager->getMusic("MainTheme").stop();

	this->soundManager->getMusic("GameplayTheme").play();
	this->soundManager->getMusic("GameplayTheme").setLoop(1);

}

bool GameState::checkForDefeat(int elapsedSeconds) {
	// Sample once per whole second. A slow frame needs only one current HP check.
	if (elapsedSeconds <= lastHealthCheckSecond) return false;
	lastHealthCheckSecond = elapsedSeconds;
	return player->getHealth() <= 0;
}


void GameState::updateKeybinds(const float& dt)
{
	this->checkForQuit();

}

void GameState::update(const float& dt)
{
	this->updateMousePos();
	this->updateKeybinds(dt);

	returnButton->update(this->mousePos);
	if (returnButton->isPressed()) {
		this->soundManager->getSound("ButtonClick").play();

		next = {Screen::Menu};
	}


	this->waveManager->update(dt);
	for (auto& enemy : this->waveManager->getEnemies()) {
		enemy->handleMouseInteraction(this->mousePos);

	}

	gameplayUI->pollInput();
	// Existing towers act before placement so a purchase cannot toggle its range.
	for (const auto& tower : towers) {
		tower->update(dt);
		if (gameplayUI->turretSelected()) {
			tower->handleMouseInteraction(gameplayUI->cursorPosition());
		}
	}
	gameplayUI->update(towers);

	const auto elapsedSeconds = static_cast<int>(gameClock.getElapsedTime().asMicroseconds() / 1'000'000);
	if (checkForDefeat(elapsedSeconds)) {
		this->soundManager->getMusic("GameplayTheme").stop();
		this->soundManager->getMusic("GameoverTheme").play();
		this->soundManager->getMusic("GameoverTheme").setLoop(1);

		next = {Screen::GameOver, player->getScore(), elapsedSeconds / 60, elapsedSeconds % 60};
	} else if (next.screen == Screen::Menu) {
		soundManager->getMusic("GameplayTheme").stop();
		soundManager->getMusic("MainTheme").play();
		soundManager->getMusic("MainTheme").setLoop(true);
	}

}

void GameState::render(sf::RenderTarget* target)
{
	if (!target) {
		target = this->window;
	}


	target->draw(background);
	returnButton->render(target);
	this->map->render(this->window);

	this->waveManager->render(this->window);

	gameplayUI->render(target);
	for (const auto& tower : towers) {
		tower->render(target);
	}
	gameplayUI->renderOverlay(target);
}
