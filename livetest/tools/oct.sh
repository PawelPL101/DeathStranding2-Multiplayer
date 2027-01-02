#!/bin/bash
cd "$(dirname "$0")"; bash title.sh || exit 1
O="${TEMP:-/tmp}/oct.png"
timeout 50 python menu.py g1 "$O" down down down a wait:3 down down a wait:1 down a >/dev/null
for i in $(seq 20); do timeout 10 python ask.py -g g1 status 2>/dev/null | grep -qE '"phase": *"room"' && break; sleep 2; done
sleep 6
timeout 100 python -X utf8 octout.py
for i in $(seq 40); do timeout 10 python ask.py -g g1 status 2>/dev/null | grep -qE '"phase": *"world"' && { echo "g1 is outside"; exit 0; }; sleep 2; done
echo "g1 is not outside"; exit 1
