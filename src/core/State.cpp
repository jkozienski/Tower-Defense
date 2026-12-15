#include "core/State.h"

State::State(sf::RenderWindow* window, TextureManager* textureManager, SoundManager* soundManager)
    : textureManager(textureManager), soundManager(soundManager), window(window) {}

State::~State() = default;

void State::checkForQuit()
{
	if (sf::Keyboard::isKeyPressed(sf::Keyboard::Escape)) {
		next = {Screen::Menu};
	}

}

void State::updateMousePos()
{
	this->TEMPmousePos = sf::Mouse::getPosition(*this->window);
	this->mousePos.x = TEMPmousePos.x;
	this->mousePos.y = TEMPmousePos.y;

}
