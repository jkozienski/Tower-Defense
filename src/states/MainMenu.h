#pragma once
#include "core/State.h"
#include "ui/MenuUI.h"

class MainMenu : public State
{
public:
	MainMenu(sf::RenderWindow* window, TextureManager* textureManager, SoundManager* soundManager);
	~MainMenu();

	void drawMenuBG();

	void updateButtons();
	void updateKeybinds(const float& dt);
	void update(const float& dt);
	void render(sf::RenderTarget* target = nullptr);

};
