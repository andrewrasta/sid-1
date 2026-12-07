#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Run all host unit tests (FM-1 + SMK-37) on the build machine — no hardware required.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/tests
CC="${HOST_CC:-cc}"
CFLAGS="-O2 -Wall -Wno-int-to-pointer-cast -Wno-unused-function -Wno-maybe-uninitialized -Ifirmware/src -Ifirmware/hal"
PY="${PYTHON:-python3}"

fail=0
run_step() {
    name="$1"
    shift
    echo "=== $name ==="
    if ! "$@"; then
        fail=$((fail + 1))
    fi
}

"$CC" $CFLAGS tests/smk_flash_test.c -DBOARD_SMK37=1 -o build/tests/smk_flash_test
run_step smk_flash_test build/tests/smk_flash_test

"$CC" $CFLAGS tests/smk_wheel_test.c -o build/tests/smk_wheel_test
run_step smk_wheel_test build/tests/smk_wheel_test

"$CC" $CFLAGS tests/smk_key_test.c -o build/tests/smk_key_test
run_step smk_key_test build/tests/smk_key_test

if [ -f build/sid1.fwsc ]; then
    "$CC" $CFLAGS tests/ota_test.c -o build/tests/ota_test
    run_step ota_test build/tests/ota_test build/sid1.fwsc

    "$CC" $CFLAGS tests/ldr_test.c -o build/tests/ldr_test
    run_step ldr_test_fm1 build/tests/ldr_test build/sid1.fwsc build/sid1.fwsc
fi

if [ -f build/sid-1-smk37.fwsc ]; then
    "$CC" $CFLAGS -DBOARD_SMK37=1 tests/ldr_test.c -o build/tests/ldr_test_smk
    run_step ldr_test_smk37 build/tests/ldr_test_smk build/sid-1-smk37.fwsc build/sid-1-smk37.fwsc
    run_step smk_pkg_pro "$PY" tests/smk_pkg_test.py build/sid-1-smk37.fwsc "SMK-37 Pro_960"
fi
if [ -f build/sid-1-smk37-elite.fwsc ]; then
    run_step smk_pkg_elite "$PY" tests/smk_pkg_test.py build/sid-1-smk37-elite.fwsc "SMK-37 Elite_960"
fi
if [ -f build/sid-1-smk37-mke.fwsc ]; then
    run_step smk_pkg_mke "$PY" tests/smk_pkg_test.py build/sid-1-smk37-mke.fwsc "MKE-P37_960"
fi

run_step install_test "$PY" tests/install_test.py
run_step smk_ui_test "$PY" tests/smk_ui_test.py
run_step store_test sh tests/run_store_test.sh
run_step library_test "$PY" tests/library_test.py
run_step parts_test "$PY" tests/parts_test.py
run_step digi_test "$PY" tests/digi_test.py

if [ "$fail" -ne 0 ]; then
    echo "FAILED ($fail suite(s))"
    exit 1
fi
echo "ALL TESTS PASSED (0 FAIL)"
