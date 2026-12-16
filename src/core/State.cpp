#include "core/State.h"

State::State(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio)
    : textureManager(texturesIn), soundManager(audio), window(renderWindow), font(texturesIn->getFont()) {}

State::~State() = default;

void State::checkForQuit()
{
	if (inputEnabled && sf::Keyboard::isKeyPressed(sf::Keyboard::Escape)) {
		next = {Screen::Menu};
	}

}

void State::updateMousePos()
{
    if (!inputEnabled) {
        mousePos = {-1000.f, -1000.f};
        return;
    }
    this->TEMPmousePos = sf::Mouse::getPosition(*this->window);
	mousePos = window->mapPixelToCoords(TEMPmousePos);

}
