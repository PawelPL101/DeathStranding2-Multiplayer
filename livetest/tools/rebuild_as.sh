#!/bin/bash
# stop the test games, compile the hidden build, start them again
cd "/e/Death Stranding 2 Co-op Mod/livetest"; ./build/st2-testenv.exe stop > /dev/null 2>&1; sleep 4
tasklist | grep -qi ds2.exe && { echo "a game still runs"; exit 1; }
cd ../mod; r=$(powershell.exe -NoProfile -Command "& '.\hidden\build.bat'" 2>&1 | grep -aE "error|warning C|HIDDEN" | cut -c1-260 | sort -u | head -12); echo "$r"; echo "$r" | grep -q "BUILD OK" || exit 1
cd ../livetest/tools; bash ${1:-go}.sh "${@:2}"
