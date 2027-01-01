#!/bin/bash
# plain.sh vanilla|mod : one hidden game alone with the usual save. vanilla: nothing of the mod in it, only the test tool
cd "$(dirname "$0")/.."; ./build/st2-testenv.exe stop > /dev/null 2>&1; for i in $(seq 1 20); do tasklist | grep -qi "^ds2.exe" || break; sleep 1; done
tasklist | grep -qi "^ds2.exe" && { echo "a game runs already"; exit 1; }
[ "$1" = vanilla ] && B="--bin plain-bin" || B=""
(./build/st2-testenv.exe run plain $B > build/two.txt 2>&1 &)
(powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/guard.ps1 -Tool "$(cygpath -w "$PWD/build/st2-testenv.exe")" > /dev/null 2>&1 &)
for i in $(seq 1 60); do sleep 2; timeout 10 python tools/ask.py -g host status 2>/dev/null | grep -q '"phase": *"world"' && { echo "$1 in after $((i*2)) s"; exit 0; }; done
echo "not in the world"; tail -5 build/two.txt | cut -c1-300; exit 1
