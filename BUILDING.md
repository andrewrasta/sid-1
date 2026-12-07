# Building SID-1

## Prerequisites

1. **JieLi AC79 (`pi32v2`) toolchain** (`clang`, `ld`, `objcopy`, `objdump`) installed at `JIELI_TOOLCHAIN` (default: `$HOME/.jieli/toolchain`).
2. **JieLi `fw-AC79_AIoT_SDK`** (for `uboot.boot`, `cfg_tool.bin`, and `cfg/eq_cfg_hw.bin`) at `AC79_SDK` (default: `$HOME/fw-AC79_AIoT_SDK`).
3. **Python 3** with `Pillow` (`pip install Pillow`).
4. **Host C / C++ compiler (`cc` / `gcc` / `g++`)** for host simulation and unit tests.

```sh
export TZ=UTC
export JIELI_TOOLCHAIN="$HOME/.jieli/toolchain"
export AC79_SDK="$HOME/fw-AC79_AIoT_SDK"
```

---

## Building for M-Vave FM-1 (Default)

```sh
./build.sh
```

Produces:
- `build/sid1.bin` — application binary
- `build/loader/ota.bin` — RAM update loader
- `build/sid1.fwsc` — installable FM-1 firmware package (`FM-1_960`)

---

## Building for M-Vave SMK-37 (Pro / Elite / MKE-P37 / Starrykey 37 Play)

```sh
# Build all three SMK-37 model packages at once:
./build.sh smk37 all

# Or build one model (pro, elite, or mke):
./build.sh smk37 pro
./build.sh smk37 elite
./build.sh smk37 mke
```

You can also pass environment variables directly to `tools/build.py`:

```sh
BOARD=smk37 MODEL=all python3 tools/build.py
```

Produces:
- `build/sid1.bin` (`build/app.bin`) — SMK-37 application binary (`BOARD_SMK37=1`)
- `build/loader/ota.bin` — SMK-37 RAM update loader (`BOARD_SMK37=1`)
- `build/sid-1-smk37.fwsc` — M-Vave SMK-37 Pro (`SMK-37 Pro_960`)
- `build/sid-1-smk37-elite.fwsc` — M-Vave SMK-37 Elite / Donner Starrykey 37 Play (`SMK-37 Elite_960`)
- `build/sid-1-smk37-mke.fwsc` — M-Vave MKE-P37 (`MKE-P37_960`)

---

## Running Host Tests

All unit and integration tests run on the host computer without hardware:

```sh
sh tests/run_tests.sh
```

Or via the top-level wrappers:

```sh
./test-smk37.sh
./test-host.sh
```

To run the interactive host simulator and render screens/audio:

```sh
# FM-1 simulator:
sh tests/run_host.sh

# SMK-37 simulator:
BOARD=smk37 sh tests/run_host.sh
```
