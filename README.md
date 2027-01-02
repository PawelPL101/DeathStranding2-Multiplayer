<div align="center">

<img src="media/logo.png" width="140" alt="Logo: four points on one strand">

# Death Stranding 2: Multiplayer

**Play *Death Stranding 2: On the Beach* together. One world, up to four Sams.**

[![Discord members](https://img.shields.io/badge/dynamic/json?url=https%3A%2F%2Fdiscord.com%2Fapi%2Fv10%2Finvites%2FYw6zgAzrBh%3Fwith_counts%3Dtrue&query=%24.approximate_member_count&label=Discord&suffix=%20members&logo=discord&logoColor=white&color=5865F2)](https://discord.gg/Yw6zgAzrBh)
[![Discord online](https://img.shields.io/badge/dynamic/json?url=https%3A%2F%2Fdiscord.com%2Fapi%2Fv10%2Finvites%2FYw6zgAzrBh%3Fwith_counts%3Dtrue&query=%24.approximate_presence_count&label=online&color=3BA55D)](https://discord.gg/Yw6zgAzrBh)
[![Game version](https://img.shields.io/badge/game-1.10.89.0%20(Steam)-F2B25C)](https://store.steampowered.com/app/3280350/)
[![License](https://img.shields.io/badge/license-GPL--3.0-8FB8DE)](LICENSE)

[Discord](https://discord.gg/Yw6zgAzrBh) · [What works](#what-works) · [Known bugs](#known-bugs) · [Building it](#building-it-yourself) · [Credits](#credits)

![Two players in one world](media/two-players.webp)

*Recorded in the real game, on two PCs.*

</div>

> [!NOTE]
> **This is build 73, before two people have played it.** Build 72 was played over the internet on 31 December and had a lot of bugs. Most of them are fixed here and were tried in two hidden games on one PC, but not in a real session yet. Play with a copy of your saves.

A free, fan-made co-op mod for the PC version of **Death Stranding 2: On the Beach**. One player hosts, up to three join from the game's own menu, and everybody walks, drives, builds, fights and delivers in the same world.

## What works

| | |
|---|---|
| **Together** | 2 to 4 players. The host's world counts. Everybody keeps their own save, story, gear, skills, stars and likes |
| **Story** | The host plays the story. Before a story scene everybody is asked whether they want to watch. If yes, you are in the same scene at the same moment, and afterwards you are back on the exact spot where you stood |
| **Scenes** | Skipping is a vote, the host can always skip. Only the host's pause stops a scene, and it stops it for all |
| **Story fights** | Who comes along fights at the host's side, with one life bar for everybody |
| **Enemies** | MULEs and armed survivalists, their trucks, Ghost Mechs with their dogs, bikes and mines, BTs, catchers: the same ones, in the same place, for everybody |
| **Cargo** | See, take, carry and throw what others have put down, with the owner's name on it. Also the cargo of somebody's order: carry it for them, they hand it in. Post boxes, MULE post boxes and facility shelves are shared, one player at a time |
| **Vehicles** | Trucks, bikes, floating carriers, the Coffin Board, and a passenger seat in every truck |
| **Buildings** | Printing, upgrades, roads, monorails, safe houses, bridges, ropes, ladders, likes and Porter Grade |
| **World** | The same time, weather, sandstorms, river floods, gate quakes and their warnings |
| **DHV Magellan** | Travel together when all say yes. Nobody boards or leaves early |
| **Saving** | The game saves by itself, as it always does. The others' things never get into your save |
| **Comfort** | Keyboard and controller, photo mode, a warning when a connection is unstable |

## Playing over the internet

**Multiplayer > Online** in the title menu shows all open games. Host a game as **Public**, **Friends only** or **Private** with a code and a password, or invite friends through Steam. Every game shows in which episode of the story its host is, and games further on than your own story are hidden until you want to see them.

**LAN** works without the internet, for PCs in one home.

Nobody ever sees your address.

## How to install

1. Close the game.
2. Download the zip from the [releases](https://github.com/PawelPL101/DeathStranding2-Multiplayer/releases) and open `setup.exe`.
3. Press **INSTALL**. Your saves are copied first.
4. Start the game through Steam and open **MULTIPLAYER** in the title menu.

To remove it, open `uninstall.exe` and press **REMOVE**. The game is then as it was before.

**You need**

- Windows, and the Steam version of the game, 1.10.89.0
- Your own copy of the game for every player
- The same version of the mod on every PC

## Known bugs

**Still open**

- Getting off as a passenger while the driver is parked did not work in a real session. It works every time in our tests, so we don't know yet if it is fixed
- Enemies who were knocked out or killed before a player joined can be on their feet in that player's game
- BTs depend on the rain in each game, so now and then one is there for one player only
- Cargo on monorails is not the same for both
- Resting in a private room passes no time while you play together
- A dog or a drone that a Deng lets go can be there for one player only
- Players 3 and 4 don't get the host's sandstorms, facilities and story things yet

**Fixed in this build, and seen working in two hidden games on one PC**

- Shots and gear sounds of the other player get quieter with the distance. They were as loud as your own, however far away they were
- The same online vehicle is there once, also after one player has driven it away
- The guest's private room stayed black while the host was in none
- The windows of private rooms show the same time of day for both
- Ghost Mech camps, sandstorms and facilities follow the host's story, also for a guest who is further in the story
- Dogs and drones that a Ghost Mech lets go are there for both
- Likes on other porters' vehicles
- Things of the host's story orders are there for the guest, and don't get into the guest's save
- The camera stays still behind the pause menu, and the time goes on the same for both in the menu and on the map
- No double truck, the passenger stays seated when the driver gets off, and the driver's seat stays still
- Markers and routes show up for the other player, on the map and in the world
- Joining again after a crash or a disconnect

**Fixed in this build, and not tried in the game**

- A Steam invite that was accepted in the middle of a multiplayer game was lost

If you find another one, tell us on [Discord](https://discord.gg/Yw6zgAzrBh) and send the log that `get-log.exe` puts on your Desktop.

## Limits

- Story orders are taken and handed in by the host. All other orders are each player's own, and you can carry each other's cargo for them
- Somebody who joins in the middle of a boss fight comes along from the next story scene on
- The large jellyfish are each game's own
- Two and three players were tested the most, four the least

## Building it yourself

You need Visual Studio 2022 with the C++ tools, Python 3 with the `capstone` package (`pip install capstone`), and your own copy of the game.

```
mod\build.bat
python tools\mod_check.py
```

`mod_check.py` builds the mod and runs its tests against the `DS2.exe` of your own installation. The game does not start. Passing tests do not mean that it works in the real game.

| Folder | What is in it |
|---|---|
| `mod/src` | the mod |
| `mod/tests` | its tests |
| `installer` | setup, uninstall and log fetcher |
| `tools` | building, packing and testing |
| `livetest`, `mod/hidden` | testing in the real game with two to four hidden copies on one PC, see [livetest/README.md](livetest/README.md) |
| `livetest/suite` | the checks that run in those hidden games: `python -X utf8 run.py CHECK`, and `--prove BREAK` to see a check fail without its fix. They need saves of your own |

## Who made this

I'm PawelPL101, and I made this mod together with Claude, an AI.

- **Me:** the idea, how everything should work and look, every decision, testing it in the real game on two PCs, and the song in the intro.
- **Claude:** wrote the code and its tests, and dug through how the game works inside.
- **[SzymQ489](https://github.com/SzymQ489)**, with their own Claude: the landing button, names, Porter Grade and likes on buildings, the facility lift and the doors of short scenes, the Coffin Board, buildings being printed, 3 and 4 players, and parts of the enemies, ropes and fight sounds.

**From others:**

- The test environment in `livetest` and `mod/hidden`. Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2. Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0, changed.
- Whom an enemy goes for when two players fight him (`mod/src/echo_puppets.h`). Includes code from Stranded Together 2 by TrollTaylor, as above, changed.
- The blue outline of the other player after a scan (`mod/src/echo_scanned.h`). Includes code from Wilder Together by VectorMan896, https://github.com/VectorMan896/wilder-together. Copyright (C) 2026 VectorMan896 and contributors, GPL-3.0, changed.
- When a knocked out enemy wakes on the other PC was learned from the notes of Stranded Together 2.
- The crater code is our own. Where the game keeps its craters, and what each number in them means, was learned from the notes and code of Stranded Together 2.
- The truck code is our own, but which of the game's functions it needs was learned from the notes of Stranded Together 2.
- The save picker is our own code too. Where the game keeps its list of saves and which function loads one was learned from the same notes.
- [MinHook](https://github.com/TsudaKageyu/minhook) by Tsuda Kageyu, in `mod/hidden` only.

Without Claude this mod would not exist. Without me it wouldn't either.

## Good to know

- No game files are in this repository.
- The music in the intro is my own song, *Evenfall*. It is not covered by the license of the code. All rights reserved.
- This is a fan project. It has nothing to do with Kojima Productions, Sony Interactive Entertainment or Valve.
- I work on this when I feel like it. There are no dates and no promises.

## License

The code is under the GNU General Public License v3.0, see [LICENSE](LICENSE). You may use it, change it and share it. If you share your version, you have to share its source code too, under the same license.
