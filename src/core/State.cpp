#include "core/State.h"

State::State(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio)
    : textureManager(texturesIn), soundManager(audio), window(renderWindow), font(texturesIn->getFont()) {}

void State::prepareBackground(const std::string& name) {
    const auto& texture = textureManager->getTexture(name);
    background.setTexture(texture);
    const sf::Vector2f size(texture.getSize());
    const sf::Vector2f viewport(window->getView().getSize());
    const float scale = std::min(viewport.x / size.x, viewport.y / size.y);
    background.setScale(scale, scale);
    background.setPosition((viewport - size * scale) / 2.f);
}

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
