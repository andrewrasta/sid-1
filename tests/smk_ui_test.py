#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Ported to the M-Vave SMK-37 by andrii.tsyhanok (ra5ta).
"""SMK-37 host UI & control test for SID-1 (BOARD_SMK37=1):
  - middle 27 keys (F3..G5)
  - outer keys C3..E3 (0..4) and G#5..C6 (32..36)
  - 16 velocity pads (bottom row 8..15 = white keys 0..7, top row 0..7 = white keys 8..15) + RGB pad LEDs
  - top-row pads 0..7 select wavetable steps on WAVETABLE / WAVE LOOP pages
  - 4 fader banks (A=Envelope, B=Filter, C=Pulse, D=Vibrato) with soft takeover
  - pitch wheel (bend) and mod wheel (vibrato depth)
  - 8 endless encoders (K1=MASTER, K2=SELECT, K3=ALGORITHM, K4=PRESETS, K5..K8=page params)
  - < / > page navigation, PATCH (HOME), and KNOB BANK hold (PANEL CHECK screen)
"""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "build/host"

BTN_KNOB_BANK = 0
BTN_FADER_BANK = 1
BTN_LEFT = 2
BTN_RIGHT = 3
BTN_HOME = 12


def parse_dumps(stdout):
    dumps = []
    lines = stdout.splitlines()
    i = 0
    while i < len(lines):
        m_pad = re.match(r"\s*(\d+)\s+ms\s+PADS\s+((?:[0-9A-F]{6}\s*){16})", lines[i])
        if m_pad and i + 2 < len(lines):
            t = int(m_pad.group(1))
            pads = [int(x, 16) for x in m_pad.group(2).split()]
            m_v = re.match(r"\s*\d+\s+ms\s+VOICES(.*)", lines[i + 1])
            voices = []
            if m_v and m_v.group(1).strip():
                for tok in m_v.group(1).strip().split():
                    p, n = tok.split(":")
                    voices.append((int(p), int(n)))
            m_st = re.match(r"\s*\d+\s+ms\s+STATE\s+(.*)", lines[i + 2])
            state = {}
            if m_st:
                for kv in m_st.group(1).split():
                    k, val = kv.split("=")
                    if k in ("wave", "ad", "sr"):
                        state[k] = int(val, 16)
                    else:
                        state[k] = int(val)
            dumps.append({"t": t, "pads": pads, "voices": voices, "state": state})
            i += 3
        else:
            i += 1
    return dumps


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    exe = OUT / "sid1_smk_test"
    subprocess.run(
        [
            "cc", "-O2", "-Wall", "-Wno-unused-function",
            "-DSID1_HOST", "-DBOARD_SMK37=1", '-DAPP_VER="test"',
            "-Ifirmware/src", "-Ifirmware/gen",
            "-o", str(exe),
            "firmware/src/sid1.c", "firmware/src/sid.c",
        ],
        cwd=ROOT,
        check=True,
    )

    script = [
        # Set initial fader positions during startup settle (< 200 ms)
        "10 fader 0 100",
        "10 fader 1 100",
        "10 fader 2 100",
        "10 fader 3 100",
        "10 wheel 0 535",
        "10 wheel 1 620",

        # 0 (350 ms): after 300 frames settle, check initial state
        "350 dump",

        # 1 & 2 (400 ms, 440 ms): middle key F3 (bit 0 = note 53) and C4 (bit 7 = note 60)
        "380 vel 44",
        "385 keys 0x01",
        "400 dump",
        "410 keys 0",
        "420 vel 116",
        "425 keys 0x80",
        "440 dump",
        "450 keys 0",

        # 3 & 4 (500 ms, 560 ms): lower outer keys C3..E3 (0..4 -> MIDI 48..52) and upper outer keys G#5..C6 (32..36 -> MIDI 80..84)
        "470 xkey 0 92",
        "480 xkey 4 105",
        "500 dump",
        "510 xkey 0 0",
        "515 xkey 4 0",
        "530 xkey 32 78",
        "540 xkey 36 123",
        "560 dump",
        "570 xkey 32 0",
        "575 xkey 36 0",

        # 5 & 6 (620 ms, 670 ms): pads — pad 8 (bottom-left) is white key 0 (F3 = 53), pad 0 (top-left) is white key 8 (G4 = 67)
        "600 pad 8 108",
        "620 dump",
        "630 pad 8 0",
        "650 pad 0 88",
        "670 dump",
        "680 pad 0 0",

        # 7 (750 ms): fader bank A (Envelope: A, D, S, R) — move fader 0 to 64 (A=8) and fader 2 to 32 (S=4)
        "720 fader 0 64",
        "730 fader 2 32",
        "750 dump",

        # 8 & 9 (820 ms, 860 ms): switch to fader bank B (Filter) — verify soft takeover, then move fader 0 (cut) and 1 (res)
        f"780 btn {BTN_FADER_BANK}",
        "820 dump",
        "835 fader 0 100",
        "845 fader 1 64",
        "860 dump",

        # 10 (950 ms): switch to fader bank C (Pulse) and move fader 0 (START)
        f"890 btn {BTN_FADER_BANK}",
        "930 fader 0 64",
        "950 dump",

        # 11 (1040 ms): switch to fader bank D (Vibrato) and move fader 3 (FINE)
        f"980 btn {BTN_FADER_BANK}",
        "1020 fader 3 127",
        "1040 dump",

        # 12 (1100 ms): switch back to fader bank A (wraps 3 -> 0)
        f"1070 btn {BTN_FADER_BANK}",
        "1100 dump",

        # 13..15 (1160..1290 ms): pitch wheel up (900 -> bend > 0), down (200 -> bend < 0), center (535 -> bend == 0), mod wheel (485 -> mod == 127)
        "1130 wheel 0 900",
        "1160 dump",
        "1190 wheel 0 200",
        "1220 dump",
        "1250 wheel 0 535",
        "1260 wheel 1 485",
        "1290 dump",

        # 16 (1370 ms): encoders K1 (master), K3 (algorithm/waveform), K5 (page knob 1 = CUTOFF on SOUND page)
        "1320 enc 0 2",
        "1330 enc 2 1",
        "1340 enc 4 5",
        "1370 dump",

        # 17..20 (1440..1640 ms): > button (BTN_RIGHT), K2 (SELECT) to WAVETABLE page, top-row pad 3 selects wavetable step 3, < button, PATCH (HOME)
        f"1400 btn {BTN_RIGHT}",
        "1440 dump",
        "1460 enc 1 5",
        "1480 pad 3 100",
        "1500 dump",
        "1510 pad 3 0",
        f"1530 btn {BTN_LEFT}",
        "1560 dump",
        f"1580 btn {BTN_HOME}",
        "1640 dump",

        # 21 (2300 ms): hold KNOB BANK >= 300 ms to open PANEL CHECK screen, take a screenshot, then release
        "1700 shot",
        f"1750 hold {BTN_KNOB_BANK} 450",
        "2120 shot",
        "2300 dump",
        "2350 end",
    ]

    script_path = OUT / "smk_ui_script.txt"
    script_path.write_text("\n".join(script) + "\n")
    res = subprocess.run(
        [str(exe), str(OUT / "smk_ui"), str(script_path)],
        cwd=ROOT,
        check=True,
        capture_output=True,
        text=True,
    )
    dumps = parse_dumps(res.stdout)
    failed = 0

    def check(desc, ok):
        nonlocal failed
        print(("Passed  " if ok else "FAILED  ") + desc)
        if not ok:
            failed += 1

    check("all 22 state dumps captured", len(dumps) == 22)
    if len(dumps) < 22:
        sys.exit(1)

    # 1 & 2: middle keys
    check("middle key F3 plays note 53 on part 1 and lights pad 8",
          dumps[1]["voices"] == [(1, 53)] and dumps[1]["pads"][8] == 0xD29A84)
    check("middle key C4 plays note 60 on part 1 and lights pad 12",
          dumps[2]["voices"] == [(1, 60)] and dumps[2]["pads"][12] == 0xD29A84)

    # 3 & 4: outer keys C3, E3 (notes 48, 52) and G#5, C6 (notes 80, 84)
    check("lower outer keys C3 & E3 play notes 48 & 52",
          sorted(dumps[3]["voices"]) == [(1, 48), (1, 52)])
    check("upper outer keys G#5 & C6 play notes 80 & 84",
          sorted(dumps[4]["voices"]) == [(1, 80), (1, 84)])

    # 5 & 6: pads + pad hit RGB LED feedback (154, 210, 132 -> g<<16 | r<<8 | b = 0xD29A84)
    check("bottom-left pad 8 plays F3 (note 53) and lights pad 8",
          dumps[5]["voices"] == [(1, 53)] and dumps[5]["pads"][8] == 0xD29A84)
    check("top-left pad 0 plays G4 (note 67) and lights pad 0",
          dumps[6]["voices"] == [(1, 67)] and dumps[6]["pads"][0] == 0xD29A84)

    # 7..12: 4 fader banks + soft takeover
    check("fader bank A adjusts Envelope Attack and Sustain without disturbing Decay/Release",
          dumps[7]["state"]["bank"] == 0
          and dumps[7]["state"]["ad"] == 0x88
          and dumps[7]["state"]["sr"] == 0x49)
    check("fader bank switch to B arms soft takeover without jumping Cutoff/Resonance",
          dumps[8]["state"]["bank"] == 1
          and dumps[8]["state"]["cut"] == 0
          and dumps[8]["state"]["res"] == 0)
    check("fader bank B adjusts Filter Cutoff and Resonance",
          dumps[9]["state"]["bank"] == 1
          and dumps[9]["state"]["cut"] == (255 * 100 + 63) // 127
          and dumps[9]["state"]["res"] == (15 * 64 + 63) // 127)
    check("fader bank C adjusts Pulse Start width",
          dumps[10]["state"]["bank"] == 2
          and dumps[10]["state"]["pw"] == (4095 * 64 + 63) // 127)
    check("fader bank D adjusts Vibrato/Fine tune",
          dumps[11]["state"]["bank"] == 3
          and dumps[11]["state"]["fine"] == 50)
    check("fader bank wraps D -> A", dumps[12]["state"]["bank"] == 0)

    # 13..15: pitch and mod wheels
    check("pitch wheel up bends positive", dumps[13]["state"]["bend"] > 4000)
    check("pitch wheel down bends negative", dumps[14]["state"]["bend"] < -4000)
    check("pitch wheel center returns to 0 and mod wheel reaches 127",
          dumps[15]["state"]["bend"] == 0 and dumps[15]["state"]["mod"] == 127)

    # 16: encoders K1 (master), K3 (algorithm/waveform), K5 (page knob 1 = CUTOFF on SOUND page)
    cut0 = dumps[15]["state"]["cut"]
    check("encoders K1 (master), K3 (waveform), and K5 (sound knob 1 = cutoff) adjust parameters",
          dumps[16]["state"]["master"] == 724 + 48
          and dumps[16]["state"]["wave"] == 0x80
          and dumps[16]["state"]["cut"] == cut0 + 10)

    # 17..20: < / > page buttons, K2 SELECT page step, wavetable top-row pad step select, and PATCH (HOME)
    check("> button advances SOUND -> ENVELOPE",
          dumps[17]["state"]["page"] == 1)
    check("K2 steps to WAVETABLE page and top-row pad 3 selects wavetable step 3",
          dumps[18]["state"]["page"] == 6
          and dumps[18]["state"]["wt_sel"] == 3
          and dumps[18]["pads"][3] == 0xE6BEFF)
    check("< button steps back WAVETABLE -> VIBRATO",
          dumps[19]["state"]["page"] == 5)
    check("PATCH (HOME) button returns to SOUND page",
          dumps[20]["state"]["page"] == 0)

    # 21: KNOB BANK hold opens PANEL CHECK diagnostic screen (differs from normal SOUND screen, then restores)
    ppm_sound = (OUT / "smk_ui-1700.ppm").read_bytes()
    ppm_check = (OUT / "smk_ui-2120.ppm").read_bytes()
    check("KNOB BANK hold renders PANEL CHECK diagnostic screen",
          ppm_sound != ppm_check and dumps[21]["state"]["page"] == 0)

    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
