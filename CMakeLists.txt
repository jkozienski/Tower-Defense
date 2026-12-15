cmake_minimum_required(VERSION 3.24)
project(TowerDefense LANGUAGES CXX)
include(FetchContent)
set(BUILD_SHARED_LIBS OFF)
set(SFML_BUILD_NETWORK OFF)
FetchContent_Declare(sfml
    URL https://codeload.github.com/SFML/SFML/zip/refs/tags/2.6.1
    URL_HASH SHA256=d7c4c524b4224dbc31f802a270f62503a3c37540897de06290d856a74d6faf7c)
FetchContent_MakeAvailable(sfml)

add_executable(TowerDefense
    src/core/Game.cpp
    src/core/State.cpp
    src/entities/Player.cpp
    src/entities/Projectile.cpp
    src/entities/enemies/Enemy.cpp
    src/entities/enemies/EnemyEasy.cpp
    src/entities/enemies/EnemyHard.cpp
    src/entities/enemies/EnemyMedium.cpp
    src/entities/towers/Tower.cpp
    src/entities/towers/TowerHigh.cpp
    src/entities/towers/TowerLow.cpp
    src/entities/towers/TowerMid.cpp
    src/game/Map.cpp
    src/game/WaveManager.cpp
    src/main.cpp
    src/resources/SoundManager.cpp
    src/resources/TextureManager.cpp
    src/states/GameOverState.cpp
    src/states/GameState.cpp
    src/states/HighScoreState.cpp
    src/states/MainMenu.cpp
    src/states/OptionsState.cpp
    src/ui/GameplayUI.cpp
    src/ui/MenuUI.cpp
)
target_include_directories(TowerDefense PRIVATE src)
target_compile_features(TowerDefense PRIVATE cxx_std_20)
target_link_libraries(TowerDefense PRIVATE sfml-graphics sfml-audio)
if(MINGW)
    target_link_options(TowerDefense PRIVATE -static)
endif()
file(COPY assets DESTINATION "${CMAKE_BINARY_DIR}")
configure_file("${sfml_SOURCE_DIR}/extlibs/bin/x64/openal32.dll" openal32.dll COPYONLY)

# SFML 2.6.1 bundles FreeType and FLAC built against the older Windows CRT.
# Import only the two missing symbols so the game keeps using UCRT.
if(MINGW)
    set(legacy "${CMAKE_BINARY_DIR}/sfml-crt")
    file(WRITE "${legacy}.def" "LIBRARY msvcrt.dll\nEXPORTS\n_setjmp\n__iob_func\n")
    execute_process(COMMAND "${CMAKE_DLLTOOL}" -d "${legacy}.def" -l "${legacy}.a"
                    COMMAND_ERROR_IS_FATAL ANY)
    target_link_libraries(sfml-audio INTERFACE "${legacy}.a")
endif()
