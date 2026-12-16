# Power Ups

The game loads progression.dat beside display.cfg, normally in the working
directory. Start the game from the same directory to reuse a profile.
Tests pass an empty settings path and never touch player profiles.

## Power Ups screen

Click a tab or press 1 (Offense), 2 (Defense), 3 (Economy) or 4 (Elements).
Escape cancels a pending reset or returns to the menu. While the reset
dialog is open, category shortcuts are disabled.

Off means no levels purchased. Active means a permanent passive bonus is
enabled. Elements shows Owned because the bonus requires an infusion
during the run. The purchase button shows the full price and, when funds
are insufficient, how many more CP are needed.

## Rules

A run starts when the preview is accepted. At wave w, n = floor(w / 5).
Run CP equals floor(n * (n + 1) / 2 * difficulty multiplier). Only the
difference from the previous total is credited. Medium awards 1, 3 and 5 CP
at waves 5, 10 and 15. Death on a milestone grants no award for that wave.

Each purchase costs the next level. Reset refunds currently invested costs.
Lifetime spending includes refunded purchases. Purchases and reset are locked
during runs. GameState copies levels at start. Tower modifiers add permanent
and card percentages before applying existing caps. Critical damage adds
percentage points to the 200% multiplier. Infusion mastery requires a compatible
card. Trap strength affects spike, poison and mine damage, slow magnitude and
freeze duration. Barricade HP uses the nearest integer. Regeneration applies
after surviving each tenth wave.

## Storage

The main simulation thread owns profile writes. A run start, record, milestone,
purchase or reset writes a sibling temporary file and atomically replaces the
previous file. Failed purchases and resets roll back. Failed wave saves keep
rewards in memory and retry on subsequent wave completion. Use one game instance
per profile. There is no cross-process merge or locking.

TDCP 1 stores balance, lifetime earned, lifetime spent, games started and
highest cleared wave, then Easy/Medium/Hard records and the 17 levels in
Power order, ending with END. Keep the v1 ordering stable. Add an explicit
migration for new layouts. Unknown versions are read-only. Malformed files
are backed up under .corrupt before starting fresh. Record-based unlocks can
query Profile::best or highestWave(). Special powers should use the run
snapshot and explicit draft, reward or defeat hooks.

## Reproducing balance checks

Run in build/Release after compiling.

    .\GameTests.exe simulate
    .\GameTests.exe simulate-max
    .\GameTests.exe simulate-long

The first two runs use 12 map seeds for each difficulty and strategy, capped
at 20 waves. Strategies 0 through 2 buy one tower type. Strategy 3 cycles
types, maximizes path coverage and chooses the first eligible upgrade.
Strategy 4 skips all cards. The solver buys no traps. The last run tests
a fully upgraded profile through wave 40 on three seeds, adding strategy 5
which takes the first free cell covering any path point and uses cards.

| Difficulty | Base mixed /20 | Base no cards /20 | Max mixed /40 | Max no cards /40 | Max first cell /40 |
|---|---:|---:|---:|---:|---:|
| Easy | 20 | 19 | 40 | 40 | 40 |
| Medium | 13.42 | 9.67 | 40 | 40 | 28 |
| Hard | 8.42 | 7.33 | 40 | 40 | 14.67 |

All 180 fully upgraded runs reached the 20-wave test limit. Base red towers
cleared wave 20 on 4 of 12 Hard maps. There is no final victory wave.
The supplied starting bonuses make good coverage very strong even without
cards. This sample does not establish parity or late-game difficulty.
