#pragma once
#include "core/State.h"
#include "ui/MenuUI.h"

class MainMenu : public State
{
public:
	MainMenu(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio);
	~MainMenu();


	void updateButtons();
	void updateKeybinds(const float& dt);
	void update(const float& dt);
	void render(sf::RenderTarget* target = nullptr);

};
