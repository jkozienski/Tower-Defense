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
set_target_properties(TowerDefense PROPERTIES CXX_EXTENSIONS OFF)
target_compile_options(TowerDefense PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
target_link_options(TowerDefense PRIVATE -static)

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
add_dependencies(TowerDefense runtime_assets)

if(BUILD_TESTING)
    add_test(NAME runtime_assets COMMAND "${CMAKE_COMMAND}"
        "-Dsource=${PROJECT_SOURCE_DIR}" "-Dopenal=${openal_dll}"
        "-Dgame=$<TARGET_FILE:TowerDefense>" -P "${PROJECT_SOURCE_DIR}/cmake/CheckRuntime.cmake")
endif()
