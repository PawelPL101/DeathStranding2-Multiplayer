#!/bin/bash
# go.sh (or another start script) from a terminal outside the Claude app: inside it the app's own old copy of Steam's registry key is read (pid 0)
cd "/e/Death Stranding 2 Co-op Mod/livetest/tools"; s=${1:-go}; shift
bash "$s.sh" "$@" > ../build/start.txt 2>&1 </dev/null; echo "ends with $?" >> ../build/start.txt
