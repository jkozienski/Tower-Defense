#include "states/OptionsState.h"
#include "ui/MenuFrame.h"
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
      volume(audio->getSound("Cancel").getVolume()) {
    for (int i=0;i<5;++i) {
        const float y=i==0 ? 151.f : 220.f+68.f*float(i);
        controls[3*i]={496,y-27,54,54};
        controls[3*i+1]={563,y-24,538,48};
        controls[3*i+2]={1114,y-27,54,54};
    }
    controls[10]={774,400,116,48};
    controls[15]={128,592,342,64};
    controls[16]={504,592,288,64};
    controls[17]={826,592,342,64};
}

bool OptionsState::canResize() const {
    return draft.mode!=DisplayMode::Borderless && display.resolutions().size()>1;
}

void OptionsState::setSlider(float x) {
    volume=5.f*std::round(20.f*ui::Canvas::sliderValue(controls[1],x));
    soundManager->setVolume(volume);
    message.clear();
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
    message = "";
}

void OptionsState::activate(sf::Vector2f point) {
    if (display.confirming()) {
        if (keep.contains(point)) message = display.keep() ? "Settings saved" : "Could not save";
        else if (revert.contains(point)) {
            display.revert();
            message = "Previous settings restored";
        } else return;
        draft = display.settings();
        return;
    }
    for (std::size_t i = 0; i < controls.size(); ++i) {
        if (!controls[i].contains(point) || i==9 || i==11) continue;
        if (i>=6 && i<=8 && !canResize()) continue;
        if (i==1) { setSlider(point.x); return; }
        soundManager->getSound("ButtonClick").play();
        if (i < 15) change(static_cast<int>(i/3),i%3 == 0 ? -1 : 1);
        else if (i == 15) {
            draft = display.defaults();
            message = "Defaults selected - click Apply";
        } else if (i == 16) {
            const bool ok = display.apply(draft);
            draft = display.settings();
            message = ok ? "Settings saved" : "Could not apply settings";
        } else next = {Screen::Menu};
        return;
    }
}

void OptionsState::handleInput(sf::Event& e) {
    if (e.type==sf::Event::MouseMoved && dragging)
        setSlider(window->mapPixelToCoords({e.mouseMove.x,e.mouseMove.y}).x);
    if ((e.type==sf::Event::MouseButtonPressed || e.type==sf::Event::MouseButtonReleased)
        && e.mouseButton.button==sf::Mouse::Left) {
        const auto point=window->mapPixelToCoords({e.mouseButton.x,e.mouseButton.y});
        if (e.type==sf::Event::MouseButtonPressed) {
            dragging=!display.confirming() && controls[1].contains(point);
            if (dragging) setSlider(point.x);
            else click=point;
        } else if (dragging) {
            setSlider(point.x);
            dragging=false;
        }
    }
    if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) escape = true;
}

void OptionsState::updateKeybinds(const float&) {
    if (!escape) return;
    escape = false;
    click.reset();
    if (display.confirming()) {
        display.revert();
        draft = display.settings();
        message = "Previous settings restored";
    } else next = {Screen::Menu};
}

void OptionsState::update(const float& dt) {
    updateMousePos();
    if (!inputEnabled) { click.reset(); escape = dragging = false; }
    if (display.confirming() && display.secondsLeft() == 0) escape = true;
    updateKeybinds(dt);
    if (click) {
        activate(*click);
        click.reset();
    }
}

void OptionsState::render(sf::RenderTarget* target) {
    if (!target) target=window;
    ui::Canvas c(*target,textureManager->getUIAtlas(),font);
    ui::menuFrame(*target,c,"Options","settings");
    const auto state=[&](sf::FloatRect area) { return ui::pointerState(area,mousePos); };
    const auto control=[&](int i) {
        if (display.confirming()) return ui::State::Normal;
        if (i>=6 && i<=8 && !canResize()) return ui::State::Disabled;
        return state(controls[i]);
    };
    c.header({370,200,556,58},"Display Settings");
    constexpr const char* labels[]{"Volume","Display Mode","Resolution","VSync","FPS Limit"};
    const auto res=draft.resolution;
    const std::string values[]{"",names[static_cast<int>(draft.mode)],
        std::to_string(res.width)+" x "+std::to_string(res.height)+(draft.mode==DisplayMode::Borderless ? " Native" : ""),
        draft.vsync ? "On" : "Off",draft.limit ? std::to_string(draft.limit) : "Unlimited"};
    for (int row=0;row<5;++row) {
        const int i=row*3;
        const auto box=controls[i+1];
        c.text({156,box.top,300,48},labels[row],ui::theme::heading,ui::theme::paper,true);
        if (row!=3) {
            c.iconButton(controls[i],{Sheet::General,"left"},control(i));
            c.iconButton(controls[i+2],{Sheet::General,"right"},control(i+2));
        }
        if (row==0) {
            c.text({338,box.top,124,48},std::to_string(int(std::round(volume)))+"%",ui::theme::body,ui::theme::gold);
            c.slider(box,volume/100.f,dragging ? ui::State::Pressed : control(1));
        } else if (row==3) {
            c.check({box.left,box.top,48,48},draft.vsync,control(10));
            c.text({box.left+52,box.top,64,48},values[row],ui::theme::body,ui::theme::gold);
        } else {
            const auto s=control(i+1);
            c.text(box,values[row],ui::theme::body,s==ui::State::Disabled ? ui::theme::muted :
                   s==ui::State::Normal ? ui::theme::paper : ui::theme::gold);
        }
    }
    c.button(controls[15],"Restore Defaults",ui::Tone::Wood,control(15));
    c.button(controls[16],"Apply",ui::Tone::Gold,control(16));
    c.button(controls[17],"Return",ui::Tone::Wood,control(17));
    if (display.confirming()) {
        c.modal({301,233,694,230},"Keep display settings?",
                "Reverting in "+std::to_string(display.secondsLeft())+" s");
        c.button(keep,"Keep",ui::Tone::Green,state(keep));
        c.button(revert,"Revert",ui::Tone::Red,state(revert));
    } else if (!message.empty()) {
        c.text({150,534,996,46},message,ui::theme::body,ui::theme::gold);
    } else c.divider({488,545,320,26});
}
