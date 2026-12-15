#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>

#include "states/GameState.h"
#include "states/MainMenu.h"

class Game
{
private:
	// States borrow the window and resources, which outlive them.
	sf::RenderWindow window;
	TextureManager textureManager;
	SoundManager soundManager;
	sf::Image icon;
	sf::Event sfEvent;

	sf::Clock dtClock;
	float dt;

	std::stack<State*> states;

	void initWindow();
	void initStates();
	void initTextures();
	void initSounds();

public:
	Game();
	~Game();

	void updateDt();
	void updateSFMLEvents();
	void update();

	void render();
	void run();

};
