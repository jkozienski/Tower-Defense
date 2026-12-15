#include "states/OptionsState.h"
#include <algorithm>
#include <cmath>

namespace {
template<class Values, class Value>
Value cycle(const Values& values, Value value, int direction) {
    auto it = std::find(values.begin(),values.end(),value);
    if (it == values.end()) return values.front();
    if (direction < 0) return it == values.begin() ? values.back() : *std::prev(it);
    return std::next(it) == values.end() ? values.front() : *std::next(it);
}

const std::array modes{DisplayMode::Windowed,DisplayMode::Borderless,DisplayMode::Fullscreen};
const char* names[] = {"Windowed","Borderless Windowed","Fullscreen"};
}

OptionsState::OptionsState(sf::RenderWindow* target, TextureManager* textures, SoundManager* audio, Display& settings)
    : State(target,textures,audio), display(settings), draft(settings.settings()),
      keep(font,{255,370,350,68},"Keep",40,sf::Color::Yellow),
      revert(font,{690,370,350,68},"Revert",40), message("",font,20),
      volume(audio->getSound("Cancel").getVolume()) {
    prepareBackground("HighScoresBG");
    auto caption = [&](const char* title, float x, float y, unsigned size) {
        auto& text = captions.emplace_back(title,font,size);
        text.setFillColor(sf::Color::Black);
        const auto bounds = text.getLocalBounds();
        text.setPosition(std::round(x-bounds.left-bounds.width/2),std::round(y-bounds.top-bounds.height/2));
    };
    caption("Options",648,84,54);
    caption("Display Settings",648,218,32);
    const char* labels[] = {"Audio","Display Mode","Resolution","VSync","FPS Limit"};
    for (int i = 0; i < 5; ++i) {
        const float y = i == 0 ? 151.f : 220.f+68.f*static_cast<float>(i);
        auto& label = captions.emplace_back(labels[i],font,29);
        label.setFillColor(sf::Color::Black);
        label.setPosition(120,y-18);
        controls.emplace_back(font,sf::FloatRect(492,y-26,65,52),"-",38);
        controls.emplace_back(font,sf::FloatRect(562,y-26,544,52),"",26);
        controls.emplace_back(font,sf::FloatRect(1111,y-26,65,52),"+",38);
    }
    controls.emplace_back(font,sf::FloatRect(50,594,500,68),"Restore Defaults",30);
    controls.emplace_back(font,sf::FloatRect(565,594,300,68),"Apply",38,sf::Color::Yellow);
    controls.emplace_back(font,sf::FloatRect(935,594,300,68),"Return",36);
    refresh();
}

void OptionsState::refresh() {
    controls[1].setLabel(std::to_string(static_cast<int>(std::round(volume)))+"%");
    controls[4].setLabel(names[static_cast<int>(draft.mode)]);
    const bool native = draft.mode == DisplayMode::Borderless;
    const auto res = draft.resolution;
    controls[7].setLabel(std::to_string(res.width)+" x "+std::to_string(res.height)+(native ? " Native" : ""));
    for (int i : {6,7,8}) controls[i].setEnabled(!native && display.resolutions().size()>1);
    controls[10].setLabel(draft.vsync ? "On" : "Off");
    controls[13].setLabel(draft.limit ? std::to_string(draft.limit) : "Unlimited");
}

void OptionsState::status(const std::string& value) {
    message.setString(value);
    const auto b = message.getLocalBounds();
    message.setFillColor(sf::Color::Yellow);
    message.setPosition(std::round(648-b.left-b.width/2),display.confirming() ? 297.f : 543.f);
}

void OptionsState::change(int row, int direction) {
    switch (row) {
    case 0:
        volume = std::clamp(volume+5.f*static_cast<float>(direction),0.f,100.f);
        soundManager->setVolume(volume);
        break;
    case 1:
        draft.mode = cycle(modes,draft.mode,direction);
        if (draft.mode == DisplayMode::Borderless) draft.resolution = display.defaults().resolution;
        else if (draft.mode == DisplayMode::Windowed) {
            const auto desktop = display.defaults().resolution;
            for (auto mode : display.resolutions()) {
                if (mode.width < desktop.width && mode.height+60 < desktop.height && mode.width <= 1600) {
                    draft.resolution = mode;
                    break;
                }
            }
        }
        break;
    case 2:
        if (draft.mode != DisplayMode::Borderless)
            draft.resolution = cycle(display.resolutions(),draft.resolution,direction);
        break;
    case 3: draft.vsync = !draft.vsync; break;
    case 4: draft.limit = cycle(Display::limits,draft.limit,direction); break;
    }
    status("");
    refresh();
}

void OptionsState::activate(sf::Vector2f point) {
    if (display.confirming()) {
        if (keep.contains(point)) status(display.keep() ? "Settings saved" : "Could not save");
        else if (revert.contains(point)) {
            display.revert();
            status("Previous settings restored");
        } else return;
        draft = display.settings();
        refresh();
        return;
    }
    for (std::size_t i = 0; i < controls.size(); ++i) {
        if (!controls[i].contains(point)) continue;
        soundManager->getSound("ButtonClick").play();
        if (i < 15) change(static_cast<int>(i/3),i%3 == 0 ? -1 : 1);
        else if (i == 15) {
            draft = display.defaults();
            refresh();
            status("Defaults selected - click Apply");
        } else if (i == 16) {
            const bool ok = display.apply(draft);
            draft = display.settings();
            refresh();
            status(ok ? "Settings saved" : "Could not apply settings");
        } else next = {Screen::Menu};
        return;
    }
}

void OptionsState::handleInput(sf::Event& e) {
    if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left)
        click = window->mapPixelToCoords({e.mouseButton.x,e.mouseButton.y});
    if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) escape = true;
}

void OptionsState::updateKeybinds(const float&) {
    if (!escape) return;
    escape = false;
    click.reset();
    if (display.confirming()) {
        display.revert();
        draft = display.settings();
        refresh();
        status("Previous settings restored");
    } else next = {Screen::Menu};
}

void OptionsState::update(const float& dt) {
    updateMousePos();
    if (!inputEnabled) { click.reset(); escape = false; }
    if (display.confirming() && display.secondsLeft() == 0) escape = true;
    updateKeybinds(dt);
    if (click) {
        activate(*click);
        click.reset();
    }
    if (display.confirming()) {
        status("Keep display settings?   "+std::to_string(display.secondsLeft())+" s");
        keep.update(mousePos);
        revert.update(mousePos);
    } else {
        for (auto& control : controls) control.update(mousePos);
    }
}

void OptionsState::render(sf::RenderTarget* target) {
    if (!target) target = window;
    target->draw(background);
    if (display.confirming()) {
        target->draw(captions.front());
        keep.render(target);
        revert.render(target);
    } else {
        for (auto& text : captions) target->draw(text);
        for (auto& control : controls) control.render(target);
    }
    target->draw(message);
}
