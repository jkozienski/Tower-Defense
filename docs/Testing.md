# Regression checklist

Build and run from the project root in PowerShell. Repeat with Debug in both commands.

```powershell
.\build.cmd Release
ctest --test-dir build/Release --output-on-failure
```

The player unit test runs without opening a window. The seven game integration tests
require a desktop with OpenGL and audio. They open windows briefly. Leave input
idle during the run. The scores test uses a new directory inside the build tree.
The runtime_assets check verifies the deployed files.

## Map preview and route tests

The difficulty button cycles through Normal, Hard and Easy while keeping the seed.
Reroll Map increments the seed. Start locks the map and enables building.
The first wave waits for a separate click on the wave button.
F3 toggles the route arrows, difficulty and seed or fallback filename.
To replay a map, use the same build and difficulty with the original seed.

```powershell
$env:TD_SEED = '43'
.\build\Release\TowerDefense.exe
Remove-Item Env:TD_SEED
```

Edit MapGenerationConfig in src/game/MapGenerator.h and its preset function in
src/game/MapGenerator.cpp. Length counts steps from X to E. Sites count distinct
buildable cells sharing an edge with T. The gap uses Manhattan distance.
The default search tries 128 layouts with at most 128 tile steps per layout.
The game viewport expects 28 by 15 cells of 48 pixels each.

| Difficulty | Steps | Turns | Sites |
|---|---|---|---|
| Easy | 49-60 | 10-14 | 60-100 |
| Normal | 41-48 | 6-12 | 48-82 |
| Hard | 33-40 | 4-8 | 36-65 |

Run `ctest --test-dir build/Release -V -R routes` to print generation statistics
for 400 seeds per level in table order. Forced fallback tests log two warnings,
including one intentionally missing file. The fallback uses assets/maps/map.txt
independently of difficulty limits.

## Upgrade checks

In each wave one random enemy has a golden halo. Each remaining enemy has
a 5% chance to carry another choice. Escapes give no choice. Kill a carrier
and finish the wave to select a card. Click a highlighted tower for Local
effects. Global effects apply immediately. The 30-second break starts after
the last assignment. Hover over a tower for its stats or press G for global
bonuses. Selecting an upgrade refunds any unplaced purchase when the draft opens.

Balance settings are in `src/game/Upgrades.h`. Percent bonuses add against
base stats. Critical hits deal double damage. Each surviving wave pays 20
base coins before the draft, so a new income bonus applies to future waves.
Fractional coin rewards carry over. Tower prices round to the nearest whole
coin. Healing and capacity respect the HP cap. Near any cap the actual gain
is limited to the remaining room. If fewer than three effects are still
usable, only those are shown. An exhausted pool resumes play automatically.

Run `ctest --test-dir build/Release -V -R upgrades` to check the draft,
stacking, HP, payout and rarity distribution. Set TD_GUI_CAPTURE=1 to save
sample renders in the build directory.

## Manual session

Record the commit, configuration, Windows version, GPU, session length and failures.
Run TowerDefense.exe from a separate copy of the executable, assets and openal32.dll
so that submitting scores does not affect the player's leaderboard.

- [ ] Launch the game. Check the icon, background, font, music and responsive menu.
- [ ] Open each menu entry and return. Verify hover and click feedback.
- [ ] Adjust volume in Options. Listen for changes to music and effects after returning.
- [ ] Start a game. Expect 5 HP, 500 coins, zero score and no placed towers.
- [ ] Buy each tower. Verify costs of 50, 125 and 225 coins. Reject unaffordable purchases.
- [ ] Try a path tile and an occupied tile. Cancel with right click and verify one refund.
- [ ] Place towers on free tiles and hover over them to check the range overlay.
- [ ] Start a wave. Check the route and prevent a second wave while enemies remain.
- [ ] Watch shots, hits, explosions and enemy removal. Check score and coin rewards.
- [ ] Let enemies escape. Verify one HP lost per escape and correct heart icons.
- [ ] Hover over enemies to check HP. Verify the 30-second countdown, automatic start and manual early start. Victory is inapplicable because waves are endless.
- [ ] Reach zero HP. Check Game Over, elapsed time, score and music at the next HP check.
- [ ] Submit a valid name. Reopen the leaderboard after restart and check descending order and the eight-row limit.
- [ ] Return to the menu during an active wave. Check that gameplay music stops.
- [ ] Repeat new game and return ten times. Check for stale towers, enemies, time or score.
- [ ] Close during a wave with Alt+F4. Verify the process exits and sound stops.
- [ ] Play for at least 30 minutes with many towers and enemies. Record any stalls,
      audio overlap, incorrect counters or persistent memory growth.
