# Testing in the real game, without playing it

This starts one to four hidden, muted copies of Death Stranding 2 on one PC, with the mod in them, joined to each other. A script plays them: it presses buttons, reads places out of the game and takes screenshots. A bug can be seen, fixed and seen gone without two people at two PCs.

It is a changed version of the test environment of [Stranded Together 2](https://github.com/TrollTaylor/stranded-together-2). See [NOTICE.md](NOTICE.md).

Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2

Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Changed for Death Stranding 2: Multiplayer.

## Rules

- Only on a PC whose owner said yes, and never while they play. `go.sh` refuses when `DS2.exe` runs.
- Only with copies of saves. The hidden games get their own Documents folder and never write to the real one.
- Always end with `stop`. During a run the mod's `winhttp.dll` in the game folder is a test version; `stop` puts the old one back. After a crash of the PC: `restore`.
- Never commit `testenv-saves`, `testenv-runs` or `testenv-local`. They hold saves, logs and the Steam id. `.gitignore` leaves them out.
- "Fixed" means: seen in both games, before and after, on screenshots or in numbers.

## What you need

- Windows, Visual Studio 2022 with the C++ tools, Python 3 with `pillow`, Git Bash
- The Steam version of the game, 1.10.89.0, and Steam running and signed in
- For two games: 32 GB of memory is safe (each takes about 7 GB) and a graphics card that has room for both. Three and four games ran at 30 fps with 64 GB and 24 GB on the card

## Once

1. Build everything, from the folder `mod`: `powershell -NoProfile -Command "& '.\hidden\build.bat' all"`. The last line must be `HIDDEN BUILD OK`.
2. Make a save for the tests, from the folder `livetest`: create `testenv-saves/start` and **copy** `profile.dat` and one `autosave*.dat` or `manualsave*.dat` into it. They are in `Documents\DEATH STRANDING 2 - ON THE BEACH\<Steam id>`. Copy them, never move them. A save that stands outside, near a vehicle, is the most useful.
3. Look whether it could run: `./build/st2-testenv.exe check two`

## Each time

From Git Bash, in `livetest`:

| Command | What it does |
|---|---|
| `bash tools/go.sh` | starts both games and says `both in after N s` when they play together |
| `bash tools/again.sh` | stops them, builds the mod's own part again, starts them again: about 2 to 3 minutes |
| `bash tools/title.sh` | the host goes into the world, the joiner waits at the title: for menus |
| `bash tools/oct.sh` | the joiner comes in with the second save of the list, out of its private room to the surface. If that save is older than the host's, the host's newer buildings are copies there (`ask("g1", "builds")` lists them) |
| `./build/st2-testenv.exe stop` | ends both and puts the game folder back |
| `./build/st2-testenv.exe list` / `prune --keep 5` | the runs so far / deletes the old ones |

The games are called `host` and `g1` (the joiner). Everything about a run is in `testenv-runs/<id>/`: `host` and `g1` each have the mod's log (`ds2coop/ds2coop.log`) and `crash`, and `shots` has the pictures.

For three or four players: `./build/st2-testenv.exe run three` (or `four`). The other joiners are called `g2` and `g3`. `ask("g2", "links")` says whom a game is connected to and whom it shows. Unpause every game before you move anybody.

If you changed something in `mod/hidden` or `testenv/src`, build with `all` again.

## Talking to a game

In Python, from `livetest/tools`:

```
from t import *
shot("before")                              # a picture of both games
print(pos("host"), pos("g1"))               # where they stand
put("g1", x, y, z, yaw)                     # put him somewhere
pad("g1", buttons="x", ms=200)              # press a button; also lx ly rx ry lt rt
get_on("host", 1)                           # into the nearest truck (2 bike, 3 Coffin Board)
print(rides("g1"))                          # the vehicles around him
ask("host", "build 11024 x y z")            # print a building like number 11024 at that place
ask("host", "unbuild 11408")                # take down one of my own
ask("g1", "read 0xADDRESS 16")              # memory
ask("g1", "trace 0xADDRESS")                # who calls a function
```

`tools/watch.py` has `watch(game, address)`: the processor says which code writes to an address. The buttons are those of an Xbox controller: `a b x y lb rb l3 r3 up down left right start back`. Getting off a vehicle needs `x` held for more than a second.

`tools/menu.py g1 out.png down a wait:3 b` presses through menus and makes one sheet with a picture after each press. `tools/look.py` does the same with any stick or button.

`tools/smooth.py <1 truck, 2 bike, 3 Coffin Board> [who drives] [whose it is]` drives four times and says how far the vehicle jumps from frame to frame on both screens. If the player has none, `ask("host", "make <type> <x> <y> <z>")` puts one there; it is for the tests and never belongs in a save.

`tools/jitter.py` rides in the truck and writes down every frame (`load(game)` reads them). `tools/ride2.py leap` lets the passenger jump off at speed, `tools/leapsee.py [host]` makes one sheet of its pictures.

`home(game)` can leave the truck asleep above the ground. Nobody can get out of it there. `settle(game)` lets the driver nudge it, so that it falls onto its wheels.

Movement looks fine on single pictures even when it jitters. Compare the places of many frames.
