#include "states/OptionsState.h"

OptionsState::OptionsState(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio)
    : State(renderWindow, texturesIn, audio) {
    const sf::Vector2f viewport(window->getSize());
    prepareBackground("HighScoresBG");
    returnButton = std::make_unique<MenuUI>(font, sf::Vector2f(410, 48), sf::Vector2f(viewport.x*0.765f, viewport.y * 0.835f), sf::Color::Red, "Return");
    volumeUpButton = std::make_unique<MenuUI>(font, sf::Vector2f(50, 50), sf::Vector2f(viewport.x * 0.34f, viewport.y * 0.3f), sf::Color::Green, "+");
    volumeDownButton = std::make_unique<MenuUI>(font, sf::Vector2f(50, 50), sf::Vector2f(viewport.x * 0.28f, viewport.y * 0.3f), sf::Color::Green, "-");
    this->initAudioText();
    this->initOptionText();
    this->volumeLevel = this->soundManager->getSound("Cancel").getVolume();

}

OptionsState::~OptionsState() = default;

void OptionsState::initAudioText()
{
    const sf::Vector2f viewport(window->getSize());
    this->audioText.setString("Audio: ");
    this->audioText.setFont(this->font);
    this->audioText.setCharacterSize(48);
    this->audioText.setFillColor(sf::Color::Black);

    this->audioText.setPosition(viewport.x * 0.1f, viewport.y * 0.3f);
}

void OptionsState::initOptionText()
{
    const sf::Vector2f viewport(window->getSize());
    this->optionText.setString("OPTIONS");
    this->optionText.setFont(this->font);
    this->optionText.setCharacterSize(60);
    this->optionText.setFillColor(sf::Color::Black);

    this->optionText.setPosition(viewport.x * 0.35f, viewport.y * 0.1f);
}


void OptionsState::updateKeybinds(const float&) {
    this->checkForQuit();
}


void OptionsState::update(const float&) {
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
