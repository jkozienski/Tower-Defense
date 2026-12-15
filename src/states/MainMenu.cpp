#include "states/MainMenu.h"

MainMenu::MainMenu(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio) : State(renderWindow, texturesIn, audio)
{
    const sf::Vector2f viewport(window->getSize());
    prepareBackground("MainMenuBG");
	{
		this->button["Start_Game"] = std::make_unique<MenuUI>(font, sf::Vector2f(410, 48), sf::Vector2f(viewport.x * 0.6527f,viewport.y * 0.555f),
			 sf::Color::Black, "Start Game");

		this->button["Options"] = std::make_unique<MenuUI>(font, sf::Vector2f(410, 48), sf::Vector2f(viewport.x * 0.6527f, viewport.y * 0.638888f),
			 sf::Color::Black, "Options");

		this->button["High_Scores"] = std::make_unique<MenuUI>(font, sf::Vector2f(410, 48), sf::Vector2f(viewport.x * 0.6527f, viewport.y * 0.721f),
			 sf::Color::Black, "High Scores");

		this->button["Quit"] = std::make_unique<MenuUI>(font, sf::Vector2f(410, 48), sf::Vector2f(viewport.x * 0.6527f, viewport.y * 0.804f),
			 sf::Color::Black, "Quit");
	}

}

MainMenu::~MainMenu() = default;


void MainMenu::updateKeybinds(const float&)
{
	this->checkForQuit();

}

void MainMenu::updateButtons()
{

	if (this->button["Start_Game"]->isPressed()) {
		this->soundManager->getSound("ButtonClick").play();

		this->soundManager->getMusic("MainTheme").stop();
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

	target->draw(background);

	for (const auto& it : this->button) {
		it.second->render(target);
	}
}
