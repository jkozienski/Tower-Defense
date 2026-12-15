#include "states/GameState.h"

GameState::GameState(sf::RenderWindow* window, TextureManager* textureManager, SoundManager* soundManager) : State(window, textureManager, soundManager) {

	this->returnButton = std::make_unique<MenuUI>(sf::Vector2f(1, 1), sf::Vector2f(5.f, -2.f),
		sf::Color::Red, "X");

	this->player = std::make_unique<Player>(10, 0, 500);

	this->map = std::make_unique<Map>("assets/maps/map.txt",48.f,48.f,this->textureManager);

	this->waveManager = std::make_unique<WaveManager>(map.get(), player.get(), textureManager);

	this->gameplayUI = std::make_unique<GameplayUI>(this->window, this->textureManager,this->soundManager,waveManager.get(), player.get(), map.get());

	gameClock.restart();

	this->soundManager->getSound("MainTheme").stop();

	this->soundManager->getSound("GameplayTheme").play();
	this->soundManager->getSound("GameplayTheme").setLoop(1);

}

bool GameState::checkForDefeat(int elapsedSeconds) {
	// Sample once per whole second. A slow frame needs only one current HP check.
	if (elapsedSeconds <= lastHealthCheckSecond) return false;
	lastHealthCheckSecond = elapsedSeconds;
	return player->getHealth() <= 0;
}

void GameState::drawGameStateBG()
{

	sf::Sprite background(this->textureManager->getTexture("GameStateBG"));

	sf::Vector2u textureSize = this->textureManager->getTexture("GameStateBG").getSize();

	sf::Vector2u windowSize = this->window->getSize();

	float scaleX = static_cast<float>(windowSize.x) / textureSize.x;
	float scaleY = static_cast<float>(windowSize.y) / textureSize.y;

	float scale = std::min(scaleX, scaleY);

	background.setScale(scale, scale);

	background.setPosition((windowSize.x - textureSize.x * scale) / 2, (windowSize.y - textureSize.y * scale) / 2);

	this->window->draw(background);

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

	this->map->update(dt);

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
		this->soundManager->getSound("GameplayTheme").stop();
		this->soundManager->getSound("GameoverTheme").play();
		this->soundManager->getSound("GameoverTheme").setLoop(1);

		next = {Screen::GameOver, player->getScore(), elapsedSeconds / 60, elapsedSeconds % 60};
	} else if (next.screen == Screen::Menu) {
		soundManager->getSound("GameplayTheme").stop();
		soundManager->getSound("MainTheme").play();
		soundManager->getSound("MainTheme").setLoop(true);
	}

}

void GameState::render(sf::RenderTarget* target)
{
	if (!target) {
		target = this->window;
	}

	this->window->clear(sf::Color::Black);

	this->drawGameStateBG();
	returnButton->render(target);
	this->map->render(this->window);

	this->waveManager->render(this->window);

	gameplayUI->render(target);
	for (const auto& tower : towers) {
		tower->render(target);
	}
	gameplayUI->renderOverlay(target);
}
