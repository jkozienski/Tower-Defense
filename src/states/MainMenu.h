#pragma once
#include "core/State.h"
#include "states/GameState.h"
#include "states/HighScoreState.h"
#include "states/OptionsState.h"
#include "ui/MenuUI.h"

class MainMenu : public State
{
public:
	MainMenu(sf::RenderWindow* window, std::stack<State*>* states, TextureManager* textureManager, SoundManager* soundManager);
	~MainMenu();

	void drawMenuBG();
	void endState();
	void updateButtons();
	void updateKeybinds(const float& dt);
	void update(const float& dt);
	void render(sf::RenderTarget* target = nullptr);

};
