#include "core/State.h"

State::State(sf::RenderWindow* window, TextureManager* textureManager, SoundManager* soundManager)
    : textureManager(textureManager), soundManager(soundManager), window(window), font(textureManager->getFont()) {}

void State::prepareBackground(const std::string& name) {
    const auto& texture = textureManager->getTexture(name);
    background.setTexture(texture);
    const sf::Vector2f size(texture.getSize());
    const sf::Vector2f viewport(window->getSize());
    const float scale = std::min(viewport.x / size.x, viewport.y / size.y);
    background.setScale(scale, scale);
    background.setPosition((viewport - size * scale) / 2.f);
}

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
