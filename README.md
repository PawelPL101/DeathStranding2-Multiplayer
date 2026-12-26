# Death Stranding 2: Multiplayer

# ⚠️ EARLY ALPHA. EXPECT A LOT OF BUGS.

![Two players in one world](media/two-players.webp)

*Proof that this really works: two PCs, one world, recorded in the real game.*

**[Join the Discord](https://discord.gg/Yw6zgAzrBh)** for news, bug reports and to find people to play with.

A fan-made co-op mod for **Death Stranding 2: On the Beach** on PC. It is unfinished, a lot of it is broken, and it can crash.

This is the source code only. **There is no download to play yet.**

*As of December 25, 2026*

## Works, tested in the real game with two PCs

- Joining over LAN
- Seeing each other and walking around together
- Same time of day and weather
- Some shared buildings
- Traveling together on the DHV Magellan
- The Multiplayer menu
- Saving with Disconnect

## Broken right now

- You can't hear the other player
- You can't see the other player from far away
- Enemies are not in the same places for both players, and fights don't match
- Many hits of the second player on enemies don't count
- Parked vehicles of the other player don't show up
- Cargo of the other player doesn't show up
- Safe houses and some other buildings of the other player don't show up
- Some roads have a different level for each player
- A part of the mod's pause menu code can fail and then stays off until the game is restarted
- And more. This list is not complete.

## Not done

- Playing over the internet with Steam
- 3 and 4 players
- Story missions, BTs and boss fights together

## What it is made for

- Windows
- The Steam version of the game, version 1.10.89.0
- In a multiplayer game, only **Disconnect** in the pause menu saves

## Building it yourself

You need Visual Studio 2022 with the C++ tools, Python 3, and your own copy of the game.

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

## Who made this

I'm PawelPL101, and I made this mod together with Claude, an AI.

- **Me:** the idea, how everything should work and look, every decision, testing it in the real game on two PCs, and the song in the intro.
- **Claude:** wrote the code and its tests, and dug through how the game works inside.

Without Claude this mod would not exist. Without me it wouldn't either.

## Good to know

- No game files are in this repository.
- The music in the intro is my own song, *Evenfall*. It is not covered by the license of the code. All rights reserved.
- This is a fan project. It has nothing to do with Kojima Productions, Sony Interactive Entertainment or Valve.
- I work on this when I feel like it. There are no dates and no promises.

## License

The code is under the GNU General Public License v3.0, see [LICENSE](LICENSE). You may use it, change it and share it. If you share your version, you have to share its source code too, under the same license.
