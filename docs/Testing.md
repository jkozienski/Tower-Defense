# Regression checklist

Build and run from the project root in PowerShell. Repeat with Debug in both commands.

```powershell
.\build.cmd Release
ctest --test-dir build/Release --output-on-failure
```

The player unit test runs without opening a window. The four game integration tests
require a desktop with OpenGL and audio. They open windows briefly. Leave input
idle during the run. The scores test uses a new directory inside the build tree.
The runtime_assets check verifies the deployed files.

## Manual session

Record the commit, configuration, Windows version, GPU, session length and failures.
Run TowerDefense.exe from a separate copy of the executable, assets and openal32.dll
so that submitting scores does not affect the player's leaderboard.

- [ ] Launch the game. Check the icon, background, font, music and responsive menu.
- [ ] Open each menu entry and return. Verify hover and click feedback.
- [ ] Adjust volume in Options. Listen for changes to music and effects after returning.
- [ ] Start a game. Expect 10 HP, 500 coins, zero score and no placed towers.
- [ ] Buy each tower. Verify costs of 50, 125 and 225 coins. Reject unaffordable purchases.
- [ ] Try a path tile and an occupied tile. Cancel with right click and verify one refund.
- [ ] Place towers on free tiles and click them to check the range overlay.
- [ ] Start a wave. Check the route and prevent a second wave while enemies remain.
- [ ] Watch shots, hits, explosions and enemy removal. Check score and coin rewards.
- [ ] Let enemies escape. Verify one HP lost per escape and correct heart icons.
- [ ] Start subsequent waves. Victory is inapplicable because waves are endless.
- [ ] Reach zero HP. Check Game Over, elapsed time, score and music at the next HP check.
- [ ] Submit a valid name. Reopen the leaderboard after restart and check descending order and the eight-row limit.
- [ ] Return to the menu during an active wave. Check that gameplay music stops.
- [ ] Repeat new game and return ten times. Check for stale towers, enemies, time or score.
- [ ] Close during a wave with Alt+F4. Verify the process exits and sound stops.
- [ ] Play for at least 30 minutes with many towers and enemies. Record any stalls,
      audio overlap, incorrect counters or persistent memory growth.
