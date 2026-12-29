#!/bin/bash
# stop, build our part, start again
cd "$(dirname "$0")/../../mod"
../livetest/build/st2-testenv.exe stop >/dev/null 2>&1 || (cd ../livetest && ./build/st2-testenv.exe stop >/dev/null 2>&1)
powershell.exe -NoProfile -Command "& '.\\hidden\\build.bat'" > ../.scratch-keep/hidden-build.txt 2>&1
grep -aE "error|warning C|HIDDEN BUILD" ../.scratch-keep/hidden-build.txt | cut -c1-230 | sort -u | head
grep -aq "HIDDEN BUILD OK" ../.scratch-keep/hidden-build.txt || exit 1
for i in $(seq 60); do tasklist | grep -qi "ds2.exe" || break; sleep 1; done; sleep 2
bash ../livetest/tools/go.sh
