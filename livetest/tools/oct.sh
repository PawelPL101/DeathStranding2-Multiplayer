#!/bin/bash
# the joiner comes with the older save (second of the list), out of its private room to the surface: the host's newer buildings are copies there
cd "$(dirname "$0")"; bash title.sh || exit 1
O="${TEMP:-/tmp}/oct.png"
timeout 50 python menu.py g1 "$O" down down down a wait:3 down down a wait:1 down a >/dev/null
for i in $(seq 20); do timeout 10 python ask.py -g g1 status 2>/dev/null | grep -qE '"phase": *"room"' && break; sleep 2; done
sleep 6
timeout 40 python look.py g1 "$O" "rx=-.6 ms=500" "rx=-.6 ms=500" "rx=-.6 ms=500" "rx=-.6 ms=500" "rx=-.6 ms=500" "buttons=a"
for i in $(seq 40); do timeout 10 python ask.py -g g1 status 2>/dev/null | grep -qE '"phase": *"world"' && { echo "g1 is outside"; exit 0; }; sleep 2; done
echo "g1 is not outside"; exit 1
