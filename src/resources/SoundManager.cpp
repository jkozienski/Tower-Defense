#include "resources/SoundManager.h"
#include <stdexcept>

void SoundManager::loadSound(const std::string& name, const std::string& filename) {
    auto [it, inserted] = soundBuffers.try_emplace(name);
    if (!inserted) return;
    if (!it->second.loadFromFile(filename)) {
        soundBuffers.erase(it);
        throw std::runtime_error("Cannot load sound: " + filename);
    }
    sounds.try_emplace(name, it->second);
}

void SoundManager::loadMusic(const std::string& name, const std::string& filename) {
    auto [it, inserted] = music.try_emplace(name);
    if (!inserted) return;
    if (!it->second.openFromFile(filename)) {
        music.erase(it);
        throw std::runtime_error("Cannot open music: " + filename);
    }
    if (name == "MainTheme") it->second.setVolume(1.f);
}

sf::Sound& SoundManager::getSound(const std::string& name) {
    return sounds.at(name);
}

void SoundManager::setVolume(float volume) {
    for (auto& [name, sound] : sounds) sound.setVolume(volume);
    for (auto& [name, track] : music)
        track.setVolume(name == "MainTheme" ? volume * 0.01f : volume);
}
