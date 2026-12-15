#include "states/MainMenu.h"

MainMenu::MainMenu(sf::RenderWindow* window, TextureManager* textureManager, SoundManager* soundManager) : State(window, textureManager, soundManager)
{
	{
		this->button["Start_Game"] = std::make_unique<MenuUI>(sf::Vector2f(410, 48), sf::Vector2f(this->window->getSize().x * 0.6527f,this->window->getSize().y * 0.555f),
			 sf::Color::Black, "Start Game");

		this->button["Options"] = std::make_unique<MenuUI>(sf::Vector2f(410, 48), sf::Vector2f(this->window->getSize().x * 0.6527f, this->window->getSize().y * 0.638888f),
			 sf::Color::Black, "Options");

		this->button["High_Scores"] = std::make_unique<MenuUI>(sf::Vector2f(410, 48), sf::Vector2f(this->window->getSize().x * 0.6527f, this->window->getSize().y * 0.721f),
			 sf::Color::Black, "High Scores");

		this->button["Quit"] = std::make_unique<MenuUI>(sf::Vector2f(410, 48), sf::Vector2f(this->window->getSize().x * 0.6527f, this->window->getSize().y * 0.804f),
			 sf::Color::Black, "Quit");
	}

}

MainMenu::~MainMenu() = default;

void MainMenu::drawMenuBG()
{
	sf::Sprite background(this->textureManager->getTexture("MainMenuBG"));

	sf::Vector2u textureSize = this->textureManager->getTexture("MainMenuBG").getSize();

	sf::Vector2u windowSize = this->window->getSize();

	float scaleX = static_cast<float>(windowSize.x) / textureSize.x;
	float scaleY = static_cast<float>(windowSize.y) / textureSize.y;

	float scale = std::min(scaleX, scaleY);

	background.setScale(scale, scale);

	background.setPosition((windowSize.x - textureSize.x * scale) / 2, (windowSize.y - textureSize.y * scale) / 2);

	this->window->draw(background);
}

void MainMenu::updateKeybinds(const float& dt)
{
	this->checkForQuit();

}

void MainMenu::updateButtons()
{

	if (this->button["Start_Game"]->isPressed()) {
		this->soundManager->getSound("ButtonClick").play();

		this->soundManager->getSound("MainTheme").stop();
		next = {Screen::Gameplay};
	}
	else if (this->button["Options"]->isPressed()) {
		this->soundManager->getSound("ButtonClick").play();

		next = {Screen::Options};
	}
	else if (this->button["High_Scores"]->isPressed()) {
		this->soundManager->getSound("ButtonClick").play();

		next = {Screen::HighScores};
	}

	else if (this->button["Quit"]->isPressed()) {
		this->soundManager->getSound("ButtonClick").play();

		next = {Screen::Exit};
	}
}

void MainMenu::update(const float& dt)
{
	this->updateMousePos();
	for (const auto& it : this->button) {
		it.second->update(this->mousePos);
	}

	this->updateKeybinds(dt);
	this->updateButtons();

}

void MainMenu::render(sf::RenderTarget* target)
{
	if (!target) {
		target = this->window;
	}
	this->window->clear(sf::Color::Black);

	this->drawMenuBG();

	for (const auto& it : this->button) {
		it.second->render(target);
	}
}
