# Death Stranding 2: Multiplayer

# ⚠️ EARLY ALPHA. EXPECT A LOT OF BUGS.

![Two players in one world](media/two-players.webp)

*Proof that this really works: two PCs, one world, recorded in the real game.*

**[Join the Discord](https://discord.gg/Yw6zgAzrBh)** for news, bug reports and to find people to play with.

A fan-made co-op mod for **Death Stranding 2: On the Beach** on PC. It is unfinished, a lot of it is broken, and it can crash.

This is the source code only. **There is no download to play yet.**

*As of December 30, 2026, build 71*

Build 71 is the newest code. **Nobody has played it with two PCs yet.** It was tried in two and three hidden games on one PC, and some of its automatic tests are out of date and fail. So this page says for every part how it was tested.

## What you can do together

- **2 players, or up to 4**, over LAN. One hosts, the others join from the game's own menu. The host's world counts
- Everybody walks, drives, builds, fights and carries cargo in the same world, at the same time
- Everybody keeps their own save, story, gear and skills

## Played on two PCs

This worked in real sessions with two people, in older builds:

- The Multiplayer menu, joining over LAN, and "NAME has connected" on the screen
- Sessions without a crash or a lost connection (the longest was 84 minutes)
- Disconnect, which saves the game and then leaves
- The other player as a second Sam who moves live, with their own outfit, boots and gear, and their sounds, footprints and splashes
- You bump into each other instead of walking through (mostly)
- Their icon and name on the map
- Same time of day and weather
- Many of the other player's buildings, ladders and ropes, with their name on them, and likes both ways
- Traveling together on the DHV Magellan, when both say yes
- MULEs and other people in the same place, their gun sounds, and the other player's voice lines
- Seeing each other from far away, also at facilities one of you has not reached yet

## Works in hidden test games, not played on two PCs yet

This was seen working in two or more real copies of the game on one PC. Between two PCs it can still break.

**Enemies**

- **MULEs and other people:** the same ones, in the same place, doing the same thing for everybody. Their shots and spears hit all players. Knocked out or tied up by one player counts for all. A kill is a kill only for the one who did it; for the others that enemy is knocked out
- **MULE trucks:** the same truck with the same crew. Anybody can steal it, a second player can get in, and its mounted gun aims and fires the same for everybody
- **BTs:** the floating ones are in the same place for up to three players tried so far, and hits add up. The hits came from a test command, not from a weapon
- **Caught by a BT:** the others see the tar and the ones who drag you
- **Catchers:** one fight for everybody. Anybody can start it, hits add up, and it is over for all when it dies. If it kills one player, the others fight on, and you are back in it when you return
- **Voidouts:** the crater of one player opens for the others too, at the same moment, and the rain and the BTs around it are gone for everybody. It waits while you stand in it or have built something there, it stays out of your save, and it is gone when that player leaves

**Vehicles**

- Trucks and bikes are in the same place for everybody and drive smoothly, also when you drive one that belongs to another player
- **Passenger seat:** get in next to the driver, and get off again, even while it drives. Trucks only, bikes have no second seat
- Vehicles of online porters are there for everybody, with their name, grade and likes
- **Coffin Board:** smooth, solid and parked in the same place. If your save is already full of boards from online porters, the one farthest away makes room

**Cargo, tools and skills**

- What one player puts down, throws or offloads, the others see and can take, with the name of the owner on it. Floating carriers too
- When a player leaves, cargo of theirs in your hands is put down beside you
- Only one player can use a rope at a time, and everybody sees it in the same place, also when it is thrown back
- Many ladders and climbing anchors close together
- Placing, climbing and folding up a ladder looks the same for everybody
- Scan another player with the Odradek and they get a blue outline
- Most APAS Enhancements only change your own Sam. The ones that others can notice, like Battery Discharger, Self-Driving and Cargo Grenades, were tried and work

**Buildings**

- A building that is being printed is seen by everybody, for as long as it takes. So are its upgrades, its look and taking it down
- **Safe houses:** the others can walk on one, go in and use its private room
- **Roads and monorails:** you can use the ones the host has finished, and add materials together. Trains run at the same time for everybody, and a second rider gets a train of their own
- Likes: everybody sees the same number on a building. After a restart the likes of the others are gone from it
- Porter Grade: star, grade and numbers of the builder on the sign

**DHV Magellan, facilities and rooms**

- **Terminals:** one player at a time, the others read who is using it. They see the cargo lift and the hologram
- Stars and orders are each player's own
- "Land DHV Magellan" as a button in the game's own list, on keyboard and controller, only close to the ship
- The ship's garage and private room: gate, vehicle lift, round door and lights move for everybody
- The facility lift: the others see it go down and come back up with you, and can ride along
- The window of the private room shows the host's day or night

**Joining and leaving**

- Joining or hosting opens the game's own list of saves, with pictures, and loads the one you pick
- A host shows up in the list once their world is loaded
- **Pausing:** the game goes on while somebody is in a menu. It stands still only when everybody is in one
- Leaving, coming back, and the host leaving, with up to 4 players

## Written, but never seen working

- When the host leaves or the connection is lost, your progress should be saved, and a message should say why. In the last session on two PCs nothing was saved, and it was changed since
- A player who joins should be taken to the closest facility, even one they have not reached
- Four players in build 71: it was tried with three

## Known bugs

- The sound of the exoskeleton is wrong
- Roads that only a joining player has built don't show up for the host
- Floating carriers left by online players, and deliveries that each player's own story puts into the world, are not the same for everybody
- When two players hit a BT and a third one arrives in the middle of it, some hits can count twice for them

These were seen on two PCs in older builds. The code was changed since, but nobody has checked:

- The other player disappears while they are not even far away
- Parked vehicles disappear, look badly damaged, or don't show up

And more. This list is not complete.

## Not done

- Playing over the internet with Steam
- The boss fights of the story together
- Story missions together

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
| `livetest`, `mod/hidden` | testing in the real game with two to four hidden copies on one PC, see [livetest/README.md](livetest/README.md) |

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
