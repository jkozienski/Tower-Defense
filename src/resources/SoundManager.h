#pragma once
#include <unordered_map>
#include <string>
#include <iostream>
#include <SFML/Audio.hpp>

class SoundManager
{
private:
    // Sounds must be destroyed before the buffers they reference.
    std::unordered_map<std::string, sf::SoundBuffer> soundBuffers;
    std::unordered_map<std::string, sf::Sound> sounds;
    std::unordered_map<std::string, sf::Music> music;
public:
    void loadMusic(const std::string& name, const std::string& filename);
    sf::Music& getMusic(const std::string& name) { return music.at(name); }
    void setVolume(float volume);

    void loadSound(const std::string& name, const std::string& filename);
    sf::Sound& getSound(const std::string& name);

};
