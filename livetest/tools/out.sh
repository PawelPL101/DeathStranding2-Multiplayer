#!/bin/bash
cd "$(dirname "$0")"; export PYTHONIOENCODING=utf8; { date; "$@"; echo "END $? $(date)"; } > ../build/out.txt 2>&1 </dev/null; tail -1 ../build/out.txt
