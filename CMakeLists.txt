cmake_minimum_required(VERSION 3.24)
project(TowerDefense LANGUAGES CXX)

if(NOT MINGW OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR NOT CMAKE_GENERATOR STREQUAL "Ninja")
    message(FATAL_ERROR "Use 64-bit MinGW-w64 and Ninja (build.cmd).")
endif()
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build configuration" FORCE)
endif()
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
include(CTest)
include(cmake/SFML.cmake)

add_library(TowerDefenseCore STATIC
    src/core/Display.cpp
    src/core/Game.cpp
    src/core/State.cpp
    src/entities/Player.cpp
    src/entities/Projectile.cpp
    src/entities/enemies/Enemy.cpp
    src/entities/enemies/EnemyEasy.cpp
    src/entities/enemies/EnemyHard.cpp
    src/entities/enemies/EnemyMedium.cpp
    src/entities/towers/Tower.cpp
    src/game/CombatStats.cpp
    src/game/TrapField.cpp
    src/ui/TrapUI.cpp
    src/entities/towers/TowerHigh.cpp
    src/entities/towers/TowerLow.cpp
    src/entities/towers/TowerMid.cpp
    src/ui/UpgradeUI.cpp
    src/game/UpgradeDraft.cpp
    src/game/Map.cpp
    src/game/MapGenerator.cpp
    src/game/WaveManager.cpp
    src/game/Progression.cpp
    src/resources/SoundManager.cpp
    src/resources/SpriteAtlas.cpp
    src/resources/UIAtlas.cpp
    src/ui/DesignSystem.cpp
    $<$<CONFIG:Debug>:src/ui/Playground.cpp>
    src/resources/TextureManager.cpp
    src/resources/WorldAtlas.cpp
    src/states/GameOverState.cpp
    src/states/GameState.cpp
    src/states/HighScoreState.cpp
    src/states/MainMenu.cpp
    src/states/PowerUpsState.cpp
    src/states/OptionsState.cpp
    src/ui/GameplayUI.cpp
    src/ui/FloatingDamageText.cpp
    src/ui/MenuUI.cpp
)
target_compile_definitions(TowerDefenseCore PUBLIC $<$<CONFIG:Debug>:TD_UI_PLAYGROUND>)
target_include_directories(TowerDefenseCore PUBLIC src)
target_compile_features(TowerDefenseCore PUBLIC cxx_std_20)
target_link_libraries(TowerDefenseCore PUBLIC sfml-graphics sfml-audio)
set_target_properties(TowerDefenseCore PROPERTIES CXX_EXTENSIONS OFF)
set(game_warnings -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
target_compile_options(TowerDefenseCore PRIVATE ${game_warnings})

function(game_executable name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE TowerDefenseCore)
    set_target_properties(${name} PROPERTIES CXX_EXTENSIONS OFF)
    target_compile_options(${name} PRIVATE ${game_warnings})
    target_link_options(${name} PRIVATE -static)
    add_dependencies(${name} runtime_assets)
endfunction()

# Track assets independently of linking. Never copy or replace player scores.
file(GLOB_RECURSE assets CONFIGURE_DEPENDS RELATIVE "${PROJECT_SOURCE_DIR}" "assets/*")
foreach(asset IN LISTS assets)
    set(output "${CMAKE_BINARY_DIR}/${asset}")
    add_custom_command(OUTPUT "${output}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${PROJECT_SOURCE_DIR}/${asset}" "${output}"
        DEPENDS "${PROJECT_SOURCE_DIR}/${asset}" VERBATIM)
    list(APPEND runtime_files "${output}")
endforeach()
add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/openal32.dll"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${openal_dll}" "${CMAKE_BINARY_DIR}/openal32.dll"
    DEPENDS "${openal_dll}" VERBATIM)
add_custom_target(runtime_assets DEPENDS ${runtime_files} "${CMAKE_BINARY_DIR}/openal32.dll")
game_executable(TowerDefense src/main.cpp)

if(BUILD_TESTING)
    game_executable(GameTests tests/GameTests.cpp)
    foreach(scenario IN ITEMS atlas ui_atlas terrain display upgrades gui routes player progression waves combat hitboxes traps scores lifecycle)
        add_test(NAME ${scenario} COMMAND GameTests ${scenario})
        set_tests_properties(${scenario} PROPERTIES TIMEOUT 60 RUN_SERIAL TRUE)
    endforeach()
    add_test(NAME runtime_assets COMMAND "${CMAKE_COMMAND}"
        "-Dsource=${PROJECT_SOURCE_DIR}" "-Dopenal=${openal_dll}"
        "-Dgame=$<TARGET_FILE:TowerDefense>" -P "${PROJECT_SOURCE_DIR}/cmake/CheckRuntime.cmake")
endif()
