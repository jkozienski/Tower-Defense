#pragma once

#include <iostream>
#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <memory>

#include "ui/MenuUI.h"
#include "resources/TextureManager.h"
#include "resources/SoundManager.h"

#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>
#include <SFML/Audio.hpp>

enum class Screen { Stay, Menu, Gameplay, PowerUps, Options, HighScores, GameOver, Exit };

struct Transition {
    Screen screen = Screen::Stay;
    int score = 0;
    int minutes = 0;
    int seconds = 0;
    std::uint64_t crystals = 0;
    int wave = 0;
};

class State
{
    friend struct GameTests;

protected:
	TextureManager* textureManager;
	SoundManager* soundManager;
	sf::RenderWindow* window;
	const sf::Font& font;
	sf::Sprite background;
	void prepareBackground(const std::string& name);
    bool inputEnabled = true;
    Transition next;
	sf::Vector2i TEMPmousePos;
	sf::Vector2f mousePos;

	std::map<std::string, std::unique_ptr<MenuUI>> button;

public:
	State(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio);
	virtual ~State();

	[[nodiscard]] Transition transition() const { return next; }

	void setInputEnabled(bool enabled) { inputEnabled = enabled; }
    virtual void checkForQuit();
	virtual void handleInput(sf::Event&) {}
	virtual void updateMousePos();
	virtual void updateKeybinds(const float& dt) = 0;
	virtual void update(const float& dt) = 0;
	virtual void render(sf::RenderTarget* target = nullptr) = 0;
};
