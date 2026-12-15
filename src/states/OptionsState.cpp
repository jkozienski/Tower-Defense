#include "states/OptionsState.h"

OptionsState::OptionsState(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio)
    : State(renderWindow, texturesIn, audio) {
    prepareBackground("HighScoresBG");
    returnButton = std::make_unique<MenuUI>(font, sf::FloatRect(965,596,300,64), "Return");
    volumeUpButton = std::make_unique<MenuUI>(font, sf::FloatRect(435,216,60,58), "+");
    volumeDownButton = std::make_unique<MenuUI>(font, sf::FloatRect(358,216,60,58), "-");
    this->initAudioText();
    this->initOptionText();
    this->volumeLevel = this->soundManager->getSound("Cancel").getVolume();

}

OptionsState::~OptionsState() = default;

void OptionsState::initAudioText()
{
    const sf::Vector2f viewport(window->getView().getSize());
    this->audioText.setString("Audio: ");
    this->audioText.setFont(this->font);
    this->audioText.setCharacterSize(48);
    this->audioText.setFillColor(sf::Color::Black);

    this->audioText.setPosition(viewport.x * 0.1f, viewport.y * 0.3f);
}

void OptionsState::initOptionText()
{
    const sf::Vector2f viewport(window->getView().getSize());
    this->optionText.setString("OPTIONS");
    this->optionText.setFont(this->font);
    this->optionText.setCharacterSize(60);
    this->optionText.setFillColor(sf::Color::Black);

    this->optionText.setPosition((viewport.x-optionText.getLocalBounds().width)/2, viewport.y * 0.08f);
}


void OptionsState::updateKeybinds(const float&) {
    this->checkForQuit();
}


void OptionsState::update(const float&) {
    this->updateMousePos();
    updateKeybinds(0.f);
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
