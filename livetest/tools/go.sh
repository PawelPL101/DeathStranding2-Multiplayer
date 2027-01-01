#!/bin/bash
# starts the two hidden games and waits until both are connected (or 150 s)
cd "$(dirname "$0")/.."
if tasklist | grep -qi "ds2.exe"; then echo "a game runs already"; exit 1; fi
(./build/st2-testenv.exe run two > build/two.txt 2>&1 &)
(powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/guard.ps1 -Tool "$(cygpath -w "$PWD/build/st2-testenv.exe")" > /dev/null 2>&1 &)
for i in $(seq 1 75); do sleep 2
  a=$(timeout 10 python tools/ask.py -g host status 2>/dev/null | grep -c '"state": *"up"'); b=$(timeout 10 python tools/ask.py -g g1 status 2>/dev/null | grep -c '"phase": *"world"')
  [ "$a$b" = 11 ] && { echo "both in after $((i*2)) s"; exit 0; }
done
echo "not connected"; tail -5 build/two.txt | cut -c1-300; exit 1
