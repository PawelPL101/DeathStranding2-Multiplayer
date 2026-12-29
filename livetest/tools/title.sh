#!/bin/bash
# the host goes into the world, the joiner stays at the title: for the menus
cd "$(dirname "$0")/.."
if tasklist | grep -qi "ds2.exe"; then echo "a game runs already"; exit 1; fi
(./build/st2-testenv.exe run title > build/title.txt 2>&1 &)
for i in $(seq 1 60); do sleep 2
  a=$(timeout 10 python tools/ask.py -g host status 2>/dev/null | grep -c '"phase": *"world"'); b=$(timeout 10 python tools/ask.py -g g1 status 2>/dev/null | grep -c '"phase": *"title"')
  [ "$a$b" = 11 ] && { sleep 8; echo "host in the world, g1 at the title after $((i*2)) s"; exit 0; }
done
echo "not there"; tail -5 build/title.txt | cut -c1-300; exit 1
