#include "states/MainMenu.h"

MainMenu::MainMenu(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio) : State(renderWindow, texturesIn, audio)
{
    prepareBackground("MainMenuBG");
    const auto add = [&](const char* key, const char* label, float top) {
        button[key] = std::make_unique<MenuUI>(font, sf::FloatRect(795,top-12,450,58),label);
    };
    add("Start_Game","Start Game",400);
    add("Power_Ups","Power Ups",460);
    add("Options","Options",520);
    add("High_Scores","High Scores",580);
    add("Quit","Quit",640);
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
	else if (button["Power_Ups"]->isPressed()) {
        soundManager->getSound("ButtonClick").play();
        next = {Screen::PowerUps};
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
