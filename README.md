# Death Stranding 2: Multiplayer

# ⚠️ EARLY ALPHA. EXPECT A LOT OF BUGS.

![Two players in one world](media/two-players.webp)

*Proof that this really works: two PCs, one world, recorded in the real game.*

**[Join the Discord](https://discord.gg/Yw6zgAzrBh)** for news, bug reports and to find people to play with.

A fan-made co-op mod for **Death Stranding 2: On the Beach** on PC. It is unfinished, a lot of it is broken, and it can crash.

This is the source code only. **There is no download to play yet.**

*As of December 29, 2026, build 69*

Build 69 is the newest code. **It is not fully tested:** it was tried in two and three hidden games on one PC, but nobody has played it with two PCs yet, and some of its automatic tests are out of date and fail. So this page keeps apart what was seen in the real game and what is only written.

## Works, seen in the real game with two PCs

**Playing together**

- The Multiplayer menu in the game, and joining over LAN
- Long sessions without a crash or a lost connection (the longest was 84 minutes)
- "NAME has connected" on the screen
- Disconnect, which also saves the game
- Same time of day and weather

**The other player**

- A second Sam in your world, who moves live
- Hearing them: steps, gear and more
- Their own outfit, boots and gear, which change when theirs change
- Footprints, splashes and effects on their body
- Their feet follow the ground
- You bump into each other instead of walking through (mostly)
- Their icon and name on the map

**The world**

- Many of the other player's buildings, ladders and ropes, with their name on them
- Likes, both ways
- Traveling together on the DHV Magellan, when both say yes
- "Land DHV Magellan" as a real button in the game's own list

## Written, waiting for its first test in the real game

These are fixes for bugs from the last sessions. Until somebody has played them, count them as broken.

- **Enemies (MULEs and other people):** each enemy belongs to one player's game, and the other game follows it: where they stand, how they move, whom they fight, their shots and spears, and what their Odradek does. Knocked out or tied up by one player means the same for both. A kill is a kill only for the one who did it; for the other player that enemy is knocked out. It works in two hidden games on one PC. Bosses are not shared yet
- **MULE trucks:** both players see the same truck with the same crew in it, and either player can steal it. It works in two hidden games on one PC. The second player can sit in a stolen one, and its mounted gun aims and fires the same for both
- **BTs:** the floating ones are in the same place for both players, and hits and kills count for both. It works in two hidden games on one PC, where the hits came from a test command and not from a weapon. Being caught, the tar and the voidout are still each player's own, and the third and fourth player don't share BTs yet
- **Cargo:** what one player puts down or throws, the other sees and can take. It works in two hidden games on one PC
- **Scan:** the other player gets a blue outline when you scan them with the Odradek. It works in the hidden games, tried in one direction only
- **DHV Magellan's garage and private room:** the gate, the vehicle lift, the round door and the lights move for both. It works in the hidden games
- **Multiplayer menu:** pressing an open game, or Host Game, asks which save to use and loads it, so there is no Continue to press. It works in two hidden games on one PC. Joining without any save has not been tried
- **Facility lift:** when one player takes the lift to the private room, the other sees the floor open, the ring light up and the lift go down and come back. Whoever stands on it rides along, and whoever walks into the open shaft falls in and is brought back up. It works in two hidden games on one PC
- **Private room:** a player who joins with a save from a private room sees day or night outside the window as the host has it. It works in the hidden games
- **Porter Grade:** star, grade and numbers on the sign of the other player's buildings. It works in the hidden games; the map and Steam have not been looked at
- **Ropes:** only one player can use a rope at a time, and both see it in the same place. It works in two hidden games on one PC, in both directions; Steam has not been looked at
- **Ladders:** placing, climbing and folding up look the same for both; the ladder no longer stays in the other player's hands and no longer vanishes for a moment on its way to the ground. It works in the hidden games
- **Building with a PCC:** the other player sees the building being printed, at the same time and as long as the builder. It works in the hidden games
- **Passenger seat:** getting into the other player's truck, written anew. It works in two hidden games on one PC; jumping off while it drives (he rolls over the ground and the truck goes on) and getting off just as the truck starts worked there too
- **The host leaves, kicks you, or the connection is lost:** your progress is saved, a message says why, and you return to the title screen. After a lost connection it waits 30 seconds first. In the last test nothing was saved when the connection ended
- **Joining:** a warning over the whole screen, and your controls are locked until you are in
- **Short scenes, like the garage:** the other player and the truck stay visible
- **Fight sounds without a fight:** the other player's groans and heavy breathing were loud up to 60 m away and sounded like a fight. Now they are soft and end at 20 m; words, shouts and other sounds are as before. Measured in two hidden games on one PC
- **Seeing each other from far away**
- **Coffin Board:** the other player sees it as a real one: smooth, solid, and parked in the same place. It works in two hidden games on one PC. It does not show up if your save is already full of boards from online porters. Both players need the same build
- **No floating body** while the other player is in the Seam
- "Land DHV Magellan" shows up only close to the ship
- **3 and 4 players:** up to three friends can join one host over LAN. Everybody sees everybody, and only the host's world counts. It works in four hidden games on one PC: joining, leaving and coming back, the host leaving, two in one vehicle, and a fight with MULEs. All players need the same build
- "Dismantled" messages no longer fill the screen
- The intro can be skipped with Space, and the menu behind it keeps quiet
- Likes from the other player open the game's own pop-up
- **Likes on a building:** both players see the same number on its window, and a like from either of them counts for both, on each other's buildings and on those of other porters. It works in the hidden games. The game's own number is not changed, so the likes of the other player are gone from the window after a restart
- **Porter Grade of other porters:** the star and the numbers on their buildings are the same for both, when the host's game knows that porter

## Known bugs

**The other player**

- They can disappear while they are not even far away, for example on a mountain
- Their voice lines can't be heard from far away
- The sound of the exoskeleton is wrong

**Vehicles**

- Driving the other player's vehicle works in two hidden games on one PC, in the last test between two PCs it did not
- Parked vehicles can disappear, look badly damaged, or not show up at all
- There is no animation for getting into the passenger seat

**Buildings and cargo**

- The name card on a building is not the same for both players: the builder's Porter Grade, stars and connection level didn't show when it was last played (see Porter Grade above)
- Safe houses and some other buildings of the other player don't show up
- Some roads have a different level for each player
- Cargo of the other player didn't show up when it was last played (see Cargo above)

**DHV Magellan and rooms**

- A private room can show night when it is day
- The player who joins is not moved to the closest facility if their story hasn't unlocked fast travel yet

**Menus**

- A part of the mod's pause menu code can fail and then stays off until the game is restarted

And more. This list is not complete.

## Not done

- Playing over the internet with Steam
- 3 and 4 players over Steam
- Story missions, catchers and boss fights together

## What it is made for

- Windows
- The Steam version of the game, version 1.10.89.0
- All players need the same build of the mod
- While you play together, the game does not save by itself. Use **Disconnect** in the pause menu: it saves, then it leaves. If the game crashes, everything since the last save is lost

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
| `livetest`, `mod/hidden` | testing in the real game with two hidden copies on one PC, see [livetest/README.md](livetest/README.md) |

## Who made this

I'm PawelPL101, and I made this mod together with Claude, an AI.

- **Me:** the idea, how everything should work and look, every decision, testing it in the real game on two PCs, and the song in the intro.
- **Claude:** wrote the code and its tests, and dug through how the game works inside.
- **[SzymQ489](https://github.com/SzymQ489)**, with their own Claude: the landing button, the names and Porter Grade on buildings, and the like pop-up.

**From others:**

- The test environment in `livetest` and `mod/hidden`. Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2. Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0, changed.
- Whom an enemy goes for when two players fight him (`mod/src/echo_puppets.h`). Includes code from Stranded Together 2 by TrollTaylor, as above, changed.
- The blue outline of the other player after a scan (`mod/src/echo_scanned.h`). Includes code from Wilder Together by VectorMan896, https://github.com/VectorMan896/wilder-together. Copyright (C) 2026 VectorMan896 and contributors, GPL-3.0, changed.
- When a knocked out enemy wakes on the other PC was learned from the notes of Stranded Together 2.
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
