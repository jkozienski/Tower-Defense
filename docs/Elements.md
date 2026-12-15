# Elemental combat

Balance.h contains effect timings, damage, draft weights, caps and reaction constants.
Infusions are permanent and additive up to 100%. The three secondary modifiers are
local, require an infusion and cap at +300%. Ice has no base damage and cannot
receive Elemental Damage. The generator currently has no boss class. Call
Enemy::setBoss(true) on a boss to cut its freeze duration to 35%.

## Resolution

1. Resolve physical damage including critical hits. Only surviving enemies roll
   for infusion. Apply the status, including up to two lightning jumps to distinct
   nearest spawned enemies within 112 px of the previous target. Secondary hits
   apply shock but never roll for an infusion or reaction.
2. Consider only pairs containing the incoming element. Poison and freeze traps
   also initiate this check. A mine checks surviving frozen targets individually.
   The first matching row below wins. During the one-second per-target lockout
   a status still applies normally. Expiry alone cannot trigger a reaction.
3. Credit the triggering source for reaction damage, including delayed bonuses.
   Base poison ticks retain their own source. All damage is capped at remaining HP.
   A simultaneous burn ticks before poison, then poison follows slot order.
   Timed sources must remain alive through wave cleanup. Mines only deal instant damage.

| Priority | Reaction | Consumed | Result before modifiers |
|---|---|---|---|
| 1 | Shatter | Frozen | Extra 100% of mine damage |
| 2 | Toxic Explosion | Fire and all poison | 8 HP within 112 px including target |
| 3 | Superconduct | Ice and shock | +25% on subsequent physical hits for 4 s |
| 4 | Overload | Fire and shock | Extra 75% of hit within 112 px including target |
| 5 | Thermal Shock | Fire and ice | Extra 50% of hit |
| 6 | Toxic Chain | Shock | One fresh poison stack each on up to three other spawned enemies within 112 px in spawn order |
| 7 | Frost Venom | Ice | Existing stacks gain 25% extra tick damage and 3 s once per stack |

Ice means chilled or frozen except for Shatter. Thawing starts two seconds of
freeze immunity. Direct freezes ignore immune units. Repeated fire refreshes
the timer without resetting the next tick. At the poison cap the stack with
least time left is replaced. A non-damaging trap uses 4 HP as the reference
hit for percentage reactions. Reaction Damage scales damage only. Effect
Duration scales statuses applied by that tower, including Superconduct.

## Balance regression

From build/Release run `./GameTests.exe simulate`. The built-in strategy buys
towers at the best available coverage, takes the first offered card and picks
the first eligible tower. Each cell below averages 12 fixed map seeds, capped
at 20 waves. The last column skips all cards. The simulation does not buy traps.

| Difficulty | Green | Blue | Red | Mixed | Mixed without cards |
|---|---:|---:|---:|---:|---:|
| Easy | 19.42 | 20 | 20 | 20 | 19 |
| Medium | 15.33 | 14.92 | 14.92 | 13.42 | 9.67 |
| Hard | 10 | 10.42 | 13.08 | 8.42 | 7.33 |

Difficulty remains ordered. Red towers led on Hard. These samples compare
strategies, not the isolated contribution of individual cards. The traps test
covers each reaction, tower modifiers on all difficulties, group limits and
movement at 30, 60, 144 and 240 FPS. Set TD_GUI_CAPTURE=1 to save elements.png.
