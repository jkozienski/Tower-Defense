#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>

#include "core/State.h"
#include "core/Display.h"
#include "game/Progression.h"
#ifdef TD_UI_PLAYGROUND
#include "ui/Playground.h"
#endif

class Game
{
    friend struct GameTests;
private:
	// States borrow the window and resources, which outlive them.
	sf::RenderWindow window;
	TextureManager textureManager;
	SoundManager soundManager;
	Display display;
    sf::Event sfEvent;
    bool waitForRelease = false;
#ifdef TD_UI_PLAYGROUND
    std::optional<ui::Playground> playground;
    bool f8Held = false;
#endif
    void dispatchEvent(sf::Event& event, bool focused);

	sf::Clock dtClock;
	float dt = 0.f;

	meta::Profile progression;
	std::unique_ptr<State> activeState;


	void applyTransition(Transition transition);
	void initTextures();
	void initSounds();

public:
	explicit Game(std::filesystem::path settingsFile = "display.cfg");

	void updateDt();
	void updateSFMLEvents();
	void update();

	void render();
	void run();

};
