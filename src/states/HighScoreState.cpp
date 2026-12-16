#include "ui/MenuFrame.h"
#include <fstream>
#include <algorithm>
#include <sstream>
#include "states/HighScoreState.h"

HighScoresState::HighScoresState(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio) : State(renderWindow, texturesIn, audio) {
    loadAndSortScores();
    for (std::size_t i=0;i<highScores.size() && i<8;++i) {
        const auto& [name,score,minutes,seconds]=highScores[i];
        rows.push_back({std::to_string(i+1),name,std::to_string(score),
            std::to_string(minutes)+":"+(seconds<10 ? "0" : "")+std::to_string(seconds)});
    }
}

void HighScoresState::loadAndSortScores()
{
    if (!std::filesystem::exists("HighsSores.txt")) {
        std::ofstream outFile("HighsSores.txt");
    }
    std::ifstream inFile("HighsSores.txt");
    std::string line;
    while (std::getline(inFile, line)) {
        std::istringstream iss(line);
        std::string name;
        int score;
        int minutes;
        int seconds;
        if (iss >> name >> score >> minutes >> seconds) {
            highScores.emplace_back(name, score, minutes, seconds);
        }
    }

    std::sort(highScores.begin(), highScores.end(), [](const std::tuple<std::string, int, int, int>& a, const std::tuple<std::string, int, int, int>& b) {
        return std::get<1>(b) < std::get<1>(a);
        });
}


void HighScoresState::updateKeybinds(const float&) {
    checkForQuit();
}

void HighScoresState::update(const float& dt) {
    updateMousePos();
    updateKeybinds(dt);
    if (ui::pointerState(returnButton,mousePos)==ui::State::Pressed) {
        soundManager->getSound("ButtonClick").play();
        next={Screen::Menu};
    }
}

void HighScoresState::render(sf::RenderTarget* target) {
    if (!target) target=window;
    ui::Canvas c(*target,textureManager->getUIAtlas(),font);
    ui::menuFrame(*target,c,"High Scores","trophy");
    const auto line=[&](float y,const std::array<std::string,4>& columns,sf::Color color) {
        c.text({195,y,92,42},columns[0],ui::theme::body,color);
        c.text({326,y,340,42},columns[1],ui::theme::body,color,true);
        c.text({683,y,222,42},columns[2],ui::theme::body,color);
        c.text({936,y,202,42},columns[3],ui::theme::body,color);
    };
    line(116,{"Rank","Player","Score","Time"},ui::theme::gold);
    c.icon({Sheet::Panels,"line"},{144,155,1008,18});
    if (rows.empty()) {
        c.icon({Sheet::General,"podium"},{581,228,134,126});
        c.text({200,369,896,50},"No scores yet",ui::theme::heading,ui::theme::gold);
        c.text({200,426,896,40},"Finish a game to record your first score.",ui::theme::body,ui::theme::paper);
    }
    const std::array medals{ui::theme::gold,sf::Color(204,222,243),sf::Color(243,159,96)};
    for (std::size_t i=0;i<rows.size();++i) {
        const float y=177+49.f*float(i);
        const auto color=i<medals.size() ? medals[i] : ui::theme::paper;
        const ui::Box medal{154,y+3,36,36};
        if (i==0) c.icon({Sheet::General,"crown"},medal);
        if (i==1) c.icon({Sheet::Decor,"silver"},medal);
        if (i==2) c.icon({Sheet::Decor,"gold"},medal,color);
        line(y,rows[i],color);
    }
    c.icon({Sheet::Panels,"line"},{144,568,1008,18});
    c.text({158,598,620,52},"Top 8",ui::theme::body,ui::theme::muted,true);
    c.button(returnButton,"Return",ui::Tone::Wood,ui::pointerState(returnButton,mousePos));
}
