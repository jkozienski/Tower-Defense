#include "resources/SoundManager.h"

void SoundManager::loadSound(const std::string& name, const std::string& filename) {
    if (soundBuffers.find(name) == soundBuffers.end()) {
        sf::SoundBuffer buffer;
        if (buffer.loadFromFile(filename)) {
            soundBuffers[name] = buffer;
            sounds[name].setBuffer(soundBuffers[name]);

        }
        else {
            std::cerr << "Nie znaleziono pliku: " << filename << std::endl;
        }
    }
}

sf::Sound& SoundManager::getSound(const std::string& name) {
    return sounds.at(name);
}

std::unordered_map<std::string, sf::Sound>& SoundManager::getSounds() {
    return this->sounds;
}
