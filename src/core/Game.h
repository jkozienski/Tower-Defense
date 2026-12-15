#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>

#include "core/State.h"

class Game
{
    friend struct GameTests;
private:
	// States borrow the window and resources, which outlive them.
	sf::RenderWindow window;
	TextureManager textureManager;
	SoundManager soundManager;
	sf::Image icon;
	sf::Event sfEvent;

	sf::Clock dtClock;
	float dt = 0.f;

	std::unique_ptr<State> activeState;

	void initWindow();
	void applyTransition(Transition transition);
	void initTextures();
	void initSounds();

public:
	Game();

	void updateDt();
	void updateSFMLEvents();
	void update();

	void render();
	void run();

};
