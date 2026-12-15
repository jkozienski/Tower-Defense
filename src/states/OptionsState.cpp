#include "states/OptionsState.h"

OptionsState::OptionsState(sf::RenderWindow* window, TextureManager* textureManager, SoundManager* soundManager)
    : State(window, textureManager, soundManager) {
    prepareBackground("HighScoresBG");
    returnButton = std::make_unique<MenuUI>(font, sf::Vector2f(410, 48), sf::Vector2f(this->window->getSize().x*0.765f, this->window->getSize().y * 0.835f), sf::Color::Red, "Return");
    volumeUpButton = std::make_unique<MenuUI>(font, sf::Vector2f(50, 50), sf::Vector2f(this->window->getSize().x * 0.34f, this->window->getSize().y * 0.3f), sf::Color::Green, "+");
    volumeDownButton = std::make_unique<MenuUI>(font, sf::Vector2f(50, 50), sf::Vector2f(this->window->getSize().x * 0.28f, this->window->getSize().y * 0.3f), sf::Color::Green, "-");
    this->initAudioText();
    this->initOptionText();
    this->volumeLevel = this->soundManager->getSound("Cancel").getVolume();

}

OptionsState::~OptionsState() = default;

void OptionsState::initAudioText()
{
    this->audioText.setString("Audio: ");
    this->audioText.setFont(this->font);
    this->audioText.setCharacterSize(48);
    this->audioText.setFillColor(sf::Color::Black);

    this->audioText.setPosition(this->window->getSize().x * 0.1f, this->window->getSize().y * 0.3f);
}

void OptionsState::initOptionText()
{
    this->optionText.setString("OPTIONS");
    this->optionText.setFont(this->font);
    this->optionText.setCharacterSize(60);
    this->optionText.setFillColor(sf::Color::Black);

    this->optionText.setPosition(this->window->getSize().x * 0.35f, this->window->getSize().y * 0.1f);
}


void OptionsState::updateKeybinds(const float& dt) {
    this->checkForQuit();
}


void OptionsState::update(const float& dt) {
    this->updateMousePos();
    returnButton->update(this->mousePos);
    volumeUpButton->update(this->mousePos);
    volumeDownButton->update(this->mousePos);

    if (returnButton->isPressed()) {

        this->soundManager->getSound("ButtonClick").play();

        next = {Screen::Menu};
    }

    if (volumeUpButton->isPressed()) {
        volumeLevel = volumeLevel + 0.02f;
        if (volumeLevel >= 100.f) {
            volumeLevel = 100.f;
            this->soundManager->getSound("Cancel").play();
        }

        soundManager->setVolume(volumeLevel);
    }

    if (volumeDownButton->isPressed()) {
        volumeLevel = volumeLevel - 0.02f;
        if (volumeLevel <= 0.f) {
            this->soundManager->getSound("Cancel").setVolume(80.f);
            this->soundManager->getSound("Cancel").play();
            volumeLevel = 0.f;
        }
        soundManager->setVolume(volumeLevel);
    }
}

void OptionsState::render(sf::RenderTarget* target) {
    if (!target) {
        target = this->window;
    }

    target->draw(background);
    this->returnButton->render(target);
    this->volumeUpButton->render(target);
    this->volumeDownButton->render(target);
    target->draw(this->audioText);
    target->draw(this->optionText);

}
