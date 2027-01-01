#!/bin/bash
# both stay at the title: hosting and joining through the menus
cd "$(dirname "$0")/.."
if tasklist | grep -qi "ds2.exe"; then echo "a game runs already"; exit 1; fi
(./build/st2-testenv.exe run titles > build/title.txt 2>&1 &)
for i in $(seq 1 60); do sleep 2
  n=0; for g in host g1; do timeout 10 python tools/ask.py -g $g status 2>/dev/null | grep -q '"phase": *"title"' && n=$((n+1)); done
  [ $n = 2 ] && { sleep 8; echo "both at the title after $((i*2)) s"; exit 0; }
done
echo "not there"; tail -5 build/title.txt | cut -c1-300; exit 1
