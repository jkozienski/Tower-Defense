# Tower Defense Game (C++ / SFML)

This is a simple Tower Defense game developed using C++ and the SFML for graphics, window management, and event handling. The goal of the game is to prevent waves of enemies from reaching your base by strategically placing towers along their path.

## Windows build (MinGW-w64 x64)

Install MinGW-w64 x64 (GCC 13.2 tested), CMake 3.24+, Ninja, curl.exe and Windows tar.
Put their executables on PATH. The first build needs internet access to
download SFML 2.6.1. CMake verifies its SHA-256 and reuses the archive
in `build/sfml.zip` for both configurations.

```powershell
.\build.cmd          # Release by default
.\build.cmd Debug
ctest --test-dir build/Release --output-on-failure
ctest --test-dir build/Debug --output-on-failure
```

Open `build/Release/TowerDefense.exe` in Explorer or launch it from its
own directory. The old `build/TowerDefense.exe` is no longer updated.
The Debug executable and symbols are in `build/Debug/`. Both builds
use C++20 with GCC warnings enabled for game code. CTest checks the
deployed executable, OpenAL DLL and asset copies.

### VS Code

Open the repository folder with the Microsoft C/C++ extension installed.
**Ctrl+Shift+B** builds Release. **F5** builds Debug and starts GDB
(`gdb.exe` must be on PATH). Use **Tasks: Run Task** to select
**Run Release**, **Test Debug** or **Test Release**.

## Project layout

- `src/` contains the game code, grouped by responsibility.
- `assets/` contains textures, fonts, sound effects, music and the map.
- `docs/screenshots/` contains the images used below.
- `build/` contains generated files, the executable and its runtime assets.

CMake is the project definition. Open the repository folder in VS Code
and use the Release task to build with MinGW-w64. The game reads and writes
`HighsSores.txt` in its working directory. Debug and Release have separate working directories. To keep an older ranking, copy your previous `build/HighsSores.txt` to the desired configuration only if no newer save exists there. Back up your scores before
clearing that directory. The original `TowerDefense/HighsSores.txt` is
preserved separately and is never overwritten by the build.

## Features

- **Strategic Gameplay**: Place towers along predefined paths to stop incoming waves of enemies.
- **Multiple Tower Types**: Different towers with different statistics such as shooting fast or dealing more damage.
- **Enemy Waves**: Enemies of various types and strengths that increase as you progress.
- **Game Over & Win Conditions**: The game ends when enemies reach the base.
- **Simple Graphics & Sound**: Basic 2D graphics using SFML and sound effects.

## Screenshots

### Main Menu
![Main Menu Screenshot](./docs/screenshots/MainMenu.png)
This is the game's main menu, where players can start a new game, access the leaderboard, or adjust settings.

### Gameplay Info
![Gameplay Screenshot with Elements](./docs/screenshots/Gameplay.png)
This screenshot shows the in-game scene during active play, displaying the game environment, towers, and enemies.
1. **HP**: The player's current health points.
2. **Buy**: The tower purchase menu. Each tower has its price in gold coins.
3. **Coins**: The current amount of coins the player has.
4. **Wave**: The number of the current enemy wave and the button to start the next wave of enemies.
5. **Score**: The player's current score.
6. **Return Button**: A button to return to the main menu.
7. **Defense Towers**: The player can place towers on the map in allowed areas.
8. **Enemies**: Enemies moving along the designated path.

### Gameplay
![Gameplay Screenshot](./docs/screenshots/Gameplay.png)
Here, you can see the gameplay in action, with the player placing towers and defending against enemy waves.

### Leaderboard
![Leaderboard Screenshot](./docs/screenshots/Leaderboard.png)
This is the leaderboard screen where players can view their high scores and compare their performance.
