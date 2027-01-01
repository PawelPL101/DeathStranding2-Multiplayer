#!/bin/bash
# story.sh NAME [GUESTNAME] : host with .scratch-keep/story-saves/NAME.dat, guest with the usual save (or GUESTNAME); both hidden, waits until both are in
cd "$(dirname "$0")/.."; S=../.scratch-keep/story-saves
[ -f "$S/$1.dat" ] || { echo "no save $1"; exit 1; }
./build/st2-testenv.exe stop > /dev/null 2>&1; for i in $(seq 1 20); do tasklist | grep -qi "ds2.exe" || break; sleep 1; done
tasklist | grep -qi "ds2.exe" && { echo "a game runs already"; exit 1; }
rm -rf testenv-saves/story testenv-saves/storyg; mkdir -p testenv-saves/story testenv-saves/storyg
mk() { cp testenv-saves/start/profile.dat testenv-saves/start/*.cfg "$2/" 2>/dev/null; b=$(echo "$1" | sed 's/^[0-9]*-[0-9]*-//'); cp "$S/$1.dat" "$2/$b.dat"; touch "$2/$b.dat"; }
mk "$1" testenv-saves/story; if [ -n "$2" ]; then mk "$2" testenv-saves/storyg; else cp testenv-saves/start/* testenv-saves/storyg/; fi
python - <<'P'
import json; s=json.load(open("testenv/scenarios/two.json")); s["text"]="Host with an old save of the story, guest with his own"; s["games"][0]["save"]="story"; s["games"][1]["save"]="storyg"; json.dump(s,open("testenv/scenarios/story.json","w"),indent=1)
P
(./build/st2-testenv.exe run story > build/two.txt 2>&1 &)
(powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/guard.ps1 -Tool "$(cygpath -w "$PWD/build/st2-testenv.exe")" > /dev/null 2>&1 &)
for i in $(seq 1 90); do sleep 2
  a=$(timeout 10 python tools/ask.py -g host status 2>/dev/null | grep -c '"phase": *"\(world\|cutscene\|room\)"'); b=$(timeout 10 python tools/ask.py -g g1 status 2>/dev/null | grep -c '"phase": *"world"')
  [ "$a$b" = 11 ] && { echo "both in after $((i*2)) s"; exit 0; }
done
echo "not both in the world"; python tools/ask.py -g host status | cut -c1-400; tail -5 build/two.txt | cut -c1-300; exit 1
