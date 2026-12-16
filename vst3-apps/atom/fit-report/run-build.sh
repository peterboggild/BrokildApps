#!/bin/bash
# Build the tom report in DTU Science Writer (off-screen), like the topopt report.
#   bash run-build.sh                -> the .dtusw/.pdf/.docx in MUSIC TIDEJORD/Trommesamples/ATom fit
#   ATOM_REPORT_OUT=<base> bash run-build.sh -> elsewhere
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
DSW="$(cd "/c/Users/peter/Dropbox/ACTIVITIES/00 VSCODE/DTU Science Writer" && pwd)"
BUILD="$(cygpath -u "$LOCALAPPDATA")/dtu-science-writer-build"
USERDATA="$(cygpath -u "$TEMP")/dtusw-test-build-report"
LOG="$HERE/build-report.log"
unset ELECTRON_RUN_AS_NODE
(cd "$DSW" && node tools/build.js)
rm -rf "$USERDATA"
"$BUILD/node_modules/electron/dist/electron.exe" "$(cygpath -w "$DSW")" --test --userdata "$(cygpath -w "$USERDATA")" \
  --script "$(cygpath -w "$HERE/build-report.js")" --out "$(cygpath -w "$LOG")"
grep -E "^(console\[|TEST ERROR|PASS|FAIL|preview|problems|content|words|saved|pdf|docx)" "$LOG" || true
