#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Run the app (APP=sid1) on this computer (tests/host.c): build/host/APP.wav and
# the screens as PNG. Extra arguments: a script file (see tests/host.c).
#   BOARD=smk37 tests/run_host.sh [script]: the SMK-37 build (build/host/sid1-smk37*)
set -e
cd "$(dirname "$0")/.."
mkdir -p build/host
APP="${APP:-sid1}"
PY="${PYTHON:-python3}"
N="$APP"; D=
if [ "${BOARD:-fm1}" = smk37 ]; then N="${APP}-smk37"; D=-DBOARD_SMK37=1; fi
case "$APP" in sid1) EXTRA="firmware/src/sid.c" ;; *) EXTRA= ;; esac
cc -O2 -Wall -Wno-unused-function -DSID1_HOST $D -DAPP_VER="\"${APP_VER:-dev}\"" -Ifirmware/src -Ifirmware/gen -o build/host/$N firmware/src/$APP.c $EXTRA
build/host/$N build/host/$N "$@"
"$PY" - <<'PY'
from pathlib import Path
from PIL import Image
for p in sorted(Path("build/host").glob("*-*.ppm")):
    Image.open(p).resize((480, 480), Image.NEAREST).save(p.with_suffix(".png"))
    p.unlink()
    print("screen ->", p.with_suffix(".png"))
PY
