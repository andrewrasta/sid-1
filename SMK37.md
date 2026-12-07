# SID-1 on the M-Vave SMK-37

This branch adds a build target (`BOARD=smk37`) for the M-Vave 37-key synth keyboards built on the JieLi AC7911B:

| Keyboard | Package | Identity |
| --- | --- | --- |
| **M-Vave SMK-37 Pro** | `sid-1-smk37.fwsc` | `SMK-37 Pro_960` |
| **M-Vave SMK-37 Elite** / **Donner Starrykey 37 Play** | `sid-1-smk37-elite.fwsc` | `SMK-37 Elite_960` |
| **M-Vave MKE-P37** | `sid-1-smk37-mke.fwsc` | `MKE-P37_960` |

All four keyboards share the same board, pinout, and 1 MiB NOR flash layout. The default build (`./build.sh`) remains the M-Vave FM-1 and is byte-for-byte unchanged.

---

## Controls

### Keys & Velocity

- **All 37 keys** (`C3`..`C6` at `OCT +0`) play the edited part with per-key velocity from the two-contact keybed and the unit's factory velocity calibration in `USRTRIM` (`0xC1000`, with defaults if absent).
- Keys `5..31` (`F3`..`G5`) are the FM-1's 27 keys; keys `0..4` (`C3`..`E3`) and `32..36` (`G#5`..`C6`) extend the keyboard down and up on the edited part.

### 16 Velocity Pads & RGB Feedback

- The 16 RGB velocity pads play the **16 white keys** `F3`..`G5` (`F3 G3 A3 B3 C4 D4 E4 F4 G4 A4 B4 C5 D5 E5 F5 G5`) in keyboard order (bottom row left-to-right `F3`..`F4`, then top row left-to-right `G4`..`G5`).
- On the **`WAVETABLE`** and **`WAVE LOOP`** pages, the top row of 8 pads (`1..8`, left-to-right in reading order) also selects wavetable step `1..8`.
- **RGB pad LEDs** use the C64 palette:
  - Dim C64 blue at rest, brighter root/fifth landmarks (`F`, `C`)
  - Bright C64 green while a note or wavetable step is sounding
  - On `WAVETABLE` / `WAVE LOOP`: active steps lit in light blue, selected step highlighted, playing step in green

### 4 Faders (`F1`..`F4`) & `FADER BANK`

`FADER BANK` cycles through four parameter banks (`A`..`D`, with its button LED lit on banks `B`..`D`) and soft takeover (after power-on or a bank switch, a fader acts only once moved):

| Bank | Header message | Faders `F1`..`F4` |
| --- | --- | --- |
| **A** | `FADERS A: ENVELOPE` | `ATTACK` (`0..15`), `DECAY` (`0..15`), `SUSTAIN` (`0..15`), `RELEASE` (`0..15`) |
| **B** | `FADERS B: FILTER` | `CUTOFF` (`0..255`), `RES` (`0..15`), `SPEED` (`-127..+127`), `END` (`0..255`) |
| **C** | `FADERS C: PULSE` | `START` (`0..4095`), `SPEED` (`-127..+127`), `MIN` (`0..255`), `MAX` (`0..255`) |
| **D** | `FADERS D: VIBRATO` | `DELAY` (`0..255`), `SPEED` (`0..255`), `DEPTH` (`0..255`), `FINE` (`-50..+50`) |

Moving a fader updates the patch immediately and shows the parameter name and formatted value in the screen header.

### Pitch & Mod Wheels

- **Pitch wheel**: smooth pitch bend (`-8192..+8191`, using the edited part's bend range; default ±2 semitones, up to ±24 via RPN 0) with automatic rest-centre tracking.
- **Mod wheel**: adds vibrato depth (`0..127`) on the edited part.

### 8 Endless Encoders (`K1`..`K8`)

| Knob | Function |
| --- | --- |
| **K1** | Master volume |
| **K2** | `SELECT` (step through pages `SOUND` .. `GLOBAL`) |
| **K3** | `ALGORITHM` (waveform on most pages, filter mode on `SETUP`/`FILTER`, step waveform on `WAVETABLE`/`WAVE LOOP`) |
| **K4** | `PRESETS` (step through populated slots in the 128-patch library) |
| **K5..K8** | Page parameters `K5..K8` (shown on the four dials at the bottom of the screen) |

### Panel Buttons

| SMK-37 Button | SID-1 Function |
| --- | --- |
| `PATCH` | `HOME` (`SOUND` page) |
| `CHORD` | `ENV` (`ENVELOPE` page) |
| `PARA` | `EDIT` (`SETUP` page: transpose, fine tune, filter enable, sync/ring/hard restart) |
| `FX` | `FX` (`PULSE` sweep page; press again for `FILTER` sweep page) |
| `NOTE REPEAT` | `LFO` (`VIBRATO` page) |
| `ARP` | `ARP` (`WAVETABLE` steps page; press again for `WAVE LOOP` page) |
| `SCALE` | `SEL` (advance selected step `1..8` on `WAVETABLE` / `WAVE LOOP`) |
| `GLOBE` | `GLO` (`GLOBAL` page: SID model `6581`/`8580`, `2X` oversampling, edited `PART`, MIDI `MODE`) |
| `BT` | `SAVE` (save edited patch to its library slot and save parts setup to flash) |
| `OCT-` / `OCT+` | Octave down / up (`-3..+3`) |
| `<` / `>` | Previous / next page |
| `FADER BANK` | Cycle fader bank `A` → `B` → `C` → `D` |
| `KNOB BANK` | **Held:** `PANEL CHECK` diagnostic screen (flash JEDEC ID, `USRTRIM` status, ADC counters, faders, wheels, buttons, keys, pad readings) |

---

## Building

See [BUILDING.md](BUILDING.md) for toolchain and SDK setup.

```sh
# Build all three SMK-37 packages (pro, elite, mke):
./build.sh smk37 all

# Or build a single model (pro, elite, or mke):
./build.sh smk37 pro
```

Output packages in `build/`:
- `build/sid-1-smk37.fwsc` (`SMK-37 Pro_960`)
- `build/sid-1-smk37-elite.fwsc` (`SMK-37 Elite_960`)
- `build/sid-1-smk37-mke.fwsc` (`MKE-P37_960`)

---

## Installing

Connect the keyboard over USB, close any DAW or browser tab using Web MIDI, and run:

```sh
python3 tools/fm1_install.py build/sid-1-smk37.fwsc
```

(Use `sid-1-smk37-elite.fwsc` or `sid-1-smk37-mke.fwsc` if you prefer that model identity; `fm1_install.py` recognises `SMK-37 Pro`, `SMK-37 Elite`, `MKE-P37`, and `STARRYKEY-37 PLAY` as the same hardware family while refusing FM-1 packages on an SMK-37 and vice versa.)

To check the connected device without writing:

```sh
python3 tools/fm1_install.py --info
```

**USB Rescue:** Hold **OCT-** while switching the keyboard on to start straight into the USB SysEx updater without starting the audio engine.

---

## Returning to Official M-Vave Firmware

Open M-Vave's **M-UPGRADE** utility (or `python3 tools/fm1_install.py --force <stock.fwsc>`) with the official `.fwsc` package for your keyboard model (`SMK-37_Pro_016.fwsc`, `SMK-37_Elite_016.fwsc`, etc.) and run the upgrade as normal.

---

## Flash Layout & Safety

Every flash erase and write in both the application (`firmware/hal/fm1_flash.h`) and the RAM update loader (`firmware/loader/loader.c`) is checked against the SMK-37 allow-list (`firmware/hal/fm1_flash_map.h`, `firmware/src/smk_store.h`):

- **`0x000000..0x003FFF` (16 KiB bootloader head):** read-only; verified before any update and never erased.
- **`0x004000..0x09CFFF` (`PRCT` application area, 612 KiB):** written only by the update loader during firmware installation; the region table at `0x4000` preserves the stock `VM`, `PRCT`, `BTIF`, `USRTRIM`, `USRFLASH`, and `USR` entries.
- **`0x09D000..0x0BFFFF` (`VM` store & OTA staging window, 140 KiB):**
  - `0x09D000` (4 KiB): SID-1 settings (`settings_load` / `settings_save`)
  - `0x09E000..0x0A1FFF` (16 KiB): SID-1 128-patch library (12 KiB) and parts setup at `0x0A1000` (4 KiB)
  - `0x0A2000..0x0A6FFF` (20 KiB): SID-1 16-slot drum sample kit (`SIDK`)
  - `0x0AF000` (4 KiB): `SMK37DATA\0SID1\0\0` owner tag (clears stale data when switching between different custom firmwares)
  - `0x0BB000..0x0BFFFF` (20 KiB): OTA loader staging
- **`0x0C0000..0x0C1FFF` (`BTIF` & `USRTRIM` factory key/pad/wheel calibration):** **protected**, read-only.
- **`0x0C2000..0x0EAFFF` (`USRFLASH` stock key/knob/MIDI preset mapping):** **protected**, never written by SID-1.
- **`0x0F4000..0x0FFFFF` (`USR` serial number & `key_mac` BLE MAC address):** **protected**, read-only.
