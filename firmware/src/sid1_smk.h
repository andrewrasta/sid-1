/* SPDX-License-Identifier: GPL-3.0-only
 * Ported to the M-Vave SMK-37 by andrii.tsyhanok (ra5ta). */
/* SID-1 on the M-Vave SMK-37 (BOARD_SMK37; SMK37.md). The FM-1's panel keeps its jobs (the middle 27 keys, the 14
 * buttons by printed name, the knobs: platform.c); this file adds what the SMK has more. Included by sid1.c; main
 * loop only.
 *
 *   keys        all 37, C3..C6 at OCTAVE 0 (keybed 5..31 are the FM-1's F3..G5, so the FM-1's keys stay where they
 *               are; C3-E3 and G#5-C6 go on beyond them).
 *   pads        16 RGB velocity pads play the 16 white keys F3..G5 in keyboard order (bottom row 1-8 = F3..F4, top
 *               row 1-8 = G4..G5). On the WAVETABLE / WAVE LOOP pages, top-row pads 1-8 also select and light the 8
 *               wavetable steps in reading order (left to right).
 *   faders      four banks, FADER BANK cycles A -> B -> C -> D (LED lit on B/C/D):
 *                 A: ENVELOPE (ATTACK, DECAY, SUSTAIN, RELEASE)
 *                 B: FILTER   (CUTOFF, RES, SPEED, END)
 *                 C: PULSE    (START, SPEED, MIN, MAX)
 *                 D: VIBRATO  (DELAY, SPEED, DEPTH, FINE)
 *               A fader acts once it moves (also after a bank change), so nothing jumps; the header shows the value.
 *   wheels      pitch = bend on the edited part (+-bend_range semitones); mod = vibrato depth modulation
 *   K2, < >     step through the pages (SOUND .. GLOBAL)
 *   KNOB BANK   held: the panel check (flash part, calibration, ADC, faders, wheels, buttons, keys, pads)
 */
#include "smk_wheel.h"

static const uint8_t SMK_RGB_IDLE[3] = {30, 22, 78};
static const uint8_t SMK_RGB_ROOT[3] = {72, 60, 150};
static const uint8_t SMK_RGB_ON[3]   = {124, 112, 218};
static const uint8_t SMK_RGB_ACT[3]  = {154, 210, 132};
static const uint8_t SMK_RGB_SEL[3]  = {190, 230, 255};
static const uint8_t SMK_WHITE_KEY[16] = {0, 2, 4, 5, 7, 9, 11, 12, 14, 16, 17, 19, 21, 23, 24, 26};

/* 4 fader banks x 4 faders: each entry is (page, knob 0..3) */
static const uint8_t SMK_FADER_MAP[4][4][2] = {
    {{PG_ENV, 0},    {PG_ENV, 1},    {PG_ENV, 2},    {PG_ENV, 3}},     /* A: ATTACK, DECAY, SUSTAIN, RELEASE */
    {{PG_FILTER, 0}, {PG_FILTER, 3}, {PG_FILTER, 1}, {PG_FILTER, 2}},  /* B: CUTOFF, RES, SPEED, END */
    {{PG_PULSE, 3},  {PG_PULSE, 0},  {PG_PULSE, 1},  {PG_PULSE, 2}},   /* C: START, SPEED, MIN, MAX */
    {{PG_VIB, 0},    {PG_VIB, 1},    {PG_VIB, 2},    {PG_EDIT, 1}},    /* D: DELAY, SPEED, DEPTH, FINE */
};
static const char *const SMK_BANK_MSG[4] = {
    "FADERS A: ENVELOPE", "FADERS B: FILTER", "FADERS C: PULSE", "FADERS D: VIBRATO"
};

static uint32_t smk_bank;                       /* FADER BANK: 0..3 */
static uint8_t smk_fad_last[4] = {0xFF, 0xFF, 0xFF, 0xFF};
static uint8_t smk_ext_note[FM1_NKEY];          /* the note an outer key started (+1; 0 = none) */
static int32_t smk_bend;                        /* last pitch wheel bend (-8192..8192) */
static char smk_msg_buf[24];

static void smk_say(const char *s)
{
    msg = s;
    msg_until = fm1_ms + 1200u;
    dirty |= 1u;
}

/* ---- the outer keys (C3-E3, G#5-C6): the keys' path */
static void smk_outer(uint32_t base)
{
    int32_t e;
    while ((e = smk_extkey_take()) >= 0) {
        uint32_t kk = ((uint32_t)e >> 8) % FM1_NKEY, vel = (uint32_t)e & 0x7Fu, n;
        if (vel) {
            int32_t nt = (int32_t)base + (int32_t)kk - (int32_t)SMK_KEY_F3;
            if (smk_ext_note[kk] || nt < 0 || nt > 127) continue;
            n = (uint32_t)nt;
            smk_ext_note[kk] = (uint8_t)(n + 1u);
            part_note_on(ed_part, n);
        } else if (smk_ext_note[kk]) {
            n = smk_ext_note[kk] - 1u;
            smk_ext_note[kk] = 0;
            part_note_off(ed_part, n);
        }
    }
}

/* ---- the pads: white-key notes (via fm1_in.notes when smk_pad_events == 0); on wavetable pages top row selects step */
static void smk_pads(void)
{
    int32_t e;
    while ((e = smk_pad_take()) >= 0) {
        uint32_t p = ((uint32_t)e >> 8) & 15u, vel = (uint32_t)e & 0xFFu;
        if (vel && p < WT_MAX && (page == PG_WT || page == PG_WT2)) {
            wt_sel = p;
            dirty = BANDS_ALL;
        }
    }
}

/* ---- FADER BANK, < > (main loop, with the other buttons) */
static void smk_buttons(uint32_t b)
{
    if (b & (1u << BTN_FADER_BANK)) {
        uint32_t i;
        smk_bank = (smk_bank + 1u) & 3u;
        for (i = 0; i < 4u; i++) smk_fad_last[i] = 0xFF;   /* a new bank: each fader waits until it moves */
        smk_say(SMK_BANK_MSG[smk_bank]);
    }
    if (b & ((1u << BTN_LEFT) | (1u << BTN_RIGHT))) {
        page = (page + (b & (1u << BTN_RIGHT) ? 1u : NPAGE - 1u)) % NPAGE;
        dirty = BANDS_ALL;
    }
}

/* ---- the faders: four banks, a fader acts once it moves */
static void smk_faders(void)
{
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        uint32_t v = fm1_in.fader[i];
        uint32_t pg = SMK_FADER_MAP[smk_bank][i][0], k = SMK_FADER_MAP[smk_bank][i][1];
        const knob_t *kn = &KNOB[pg][k];
        int32_t cur_v, nv;
        char *p;
        if (smk_fad_last[i] == 0xFF || fm1_in.frames < 200u) {   /* (the first readings settle) */
            smk_fad_last[i] = (uint8_t)v;
            continue;
        }
        if (v == smk_fad_last[i]) continue;
        smk_fad_last[i] = (uint8_t)v;
        cur_v = knob_get(pg, k);
        nv = kn->lo + ((kn->hi - kn->lo) * (int32_t)v + 63) / 127;
        if (nv < kn->lo) nv = kn->lo;
        if (nv > kn->hi) nv = kn->hi;
        if (nv == cur_v) continue;
        knob_set(pg, k, nv);
        if (knob_edits_patch(pg, k)) edited = 1;
        p = put_str(smk_msg_buf, kn->name);
        *p++ = ' ';
        knob_text(pg, k, nv, p);
        smk_say(smk_msg_buf);
        dirty = BANDS_ALL;
    }
}

/* ---- the wheels: pitch bend and vibrato modulation */
static void smk_wheels(void)
{
    enum { DEAD = 12, MOD_LO = 485, MOD_HI = 615 };
    static smk_pw_t pw;
    static int32_t mlo, mhi, last_b = 0x7FFFFFFF, last_m = -1;
    int32_t m = fm1_in.wheel[1], mw, b;
    if (fm1_in.frames < 300u)                   /* (the readings settle) */
        return;
    if (!mhi) {
        mlo = m < MOD_LO ? m : MOD_LO;
        mhi = m > MOD_HI ? m : MOD_HI;
    }
    if (m < mlo) mlo = m;
    if (m > mhi) mhi = m;
    mw = mhi - m <= DEAD ? 0 : (mhi - m - DEAD) * 127 / (mhi - mlo - DEAD > 1 ? mhi - mlo - DEAD : 1);   /* up = lower raw */
    mw = mw < 0 ? 0 : mw > 127 ? 127 : mw;
    b = smk_pw_bend(&pw, fm1_in.wheel[0], fm1_ms);
    if (b != last_b) {
        last_b = b;
        smk_bend = b;
        part_bend(ed_part, b);
    }
    if (mw != last_m) {
        uint32_t k;
        last_m = mw;
        smk_modw = (uint8_t)mw;
        for (k = 0; k < 6u; k++)
            if (vc[k].active && vc[k].part == ed_part && !vc[k].hr) voice_update(k);
    }
}

/* ---- the pads' and the extra buttons' lights */
static void smk_pad_rgb(uint32_t p, const uint8_t *c) { padled_set(p, c[0], c[1], c[2]); }
static void smk_leds(uint32_t base)
{
    uint32_t w, k;
    for (w = 0; w < 16u; w++) {
        uint32_t fk = SMK_WHITE_KEY[w], pad = SMK_PAD_OF_WHITE(w), note = base + fk;
        uint32_t on = (fm1_in.notes >> fk) & 1u, root = fk == 0u || fk == 7u || fk == 12u || fk == 19u || fk == 24u;
        for (k = 0; k < 6u && !on; k++)
            if (vc[k].on && vc[k].part == ed_part && vc[k].note == note) on = 1u;
        smk_pad_rgb(pad, on ? SMK_RGB_ACT : root ? SMK_RGB_ROOT : SMK_RGB_IDLE);
    }
    if (page == PG_WT || page == PG_WT2) {      /* top row (pads 0..7, reading order): the 8 wavetable steps */
        uint32_t s;
        for (s = 0; s < WT_MAX; s++) {
            uint32_t play = 0;
            for (k = 0; k < 6u; k++)
                if (vc[k].on && vc[k].part == ed_part && vc[k].pos == s) play = 1u;
            smk_pad_rgb(s, play ? SMK_RGB_ACT : s == wt_sel ? SMK_RGB_SEL : s < cur.wt_len ? SMK_RGB_ON : SMK_RGB_IDLE);
        }
    }
    fm1_led_key(BTN_FADER_BANK, smk_bank != 0u);
    fm1_led_key(BTN_KNOB_BANK, fm1_in.buttons >> BTN_KNOB_BANK & 1u);
    fm1_led_key(BTN_LEFT, 1);
    fm1_led_key(BTN_RIGHT, 1);
    padled_flush();                             /* (only when a colour changed; between LCD transfers) */
}

/* ---- the main loop's SMK part, after the middle keys */
static void smk_poll(uint32_t base)
{
    int32_t w = fm1_enc_take(ENC_SELECT);
    if (w) {
        int32_t d = w % (int32_t)NPAGE;
        if (d < 0) d += (int32_t)NPAGE;
        page = (page + (uint32_t)d) % NPAGE;
        dirty = BANDS_ALL;
    }
    smk_outer(base);
    smk_pads();
    smk_faders();
    smk_wheels();
}

/* ---- KNOB BANK held: the panel check (bring-up screen) */
static void smk_hex(char *s, uint32_t v, uint32_t n)
{
    uint32_t k;
    for (k = 0; k < n; k++) s[k] = "0123456789ABCDEF"[(v >> (4u * (n - 1u - k))) & 15u];
    s[n] = 0;
}
static int smk_check(void)
{
    static uint32_t on, t;
    static char ln[12][32];
    uint32_t i, k;
    char *p;
    if (!(fm1_in.buttons >> BTN_KNOB_BANK & 1u)) {
        if (on) { on = 0; dirty = BANDS_ALL; }
        return 0;
    }
    if (on && fm1_ms - t < 100u) return 1;
    on = 1;
    t = fm1_ms;
    for (i = 0; i < 12u; i++) ln[i][0] = 0;
    put_str(ln[0], "PANEL CHECK");
    p = put_str(ln[1], "FLASH "); smk_hex(p, smk_jedec, 6); put_str(ln[1] + 12, smk_trim_ok ? " TRIM OK" : " TRIM DEFAULT");
    p = put_int(put_str(ln[2], "ADC "), (int32_t)(fm1_in.adc_ok % 100000u), 0);
    put_int(put_str(p, " MISS "), (int32_t)(fm1_in.adc_miss % 10000u), 0);
    p = put_str(ln[3], "FADER");
    for (k = 0; k < 4u; k++) p = put_int(put_str(p, " "), fm1_in.fader[k], 0);
    put_int(put_str(p, " BAT "), fm1_in.batt, 0);
    p = put_int(put_str(ln[4], "WHEEL "), fm1_in.wheel[0], 0); p = put_int(put_str(p, " "), fm1_in.wheel[1], 0);
    p = put_int(put_str(p, " B"), smk_bend, 0); put_int(put_str(p, " M"), smk_modw, 0);
    p = put_str(ln[5], "BTN "); smk_hex(p, fm1_in.buttons, 5); p += 5;
    for (k = 0; k < FM1_NKEY && !(fm1_in.keys >> k & 1u); k++) ;
    if (k < FM1_NKEY) { p = put_int(put_str(p, " KEY "), (int32_t)k, 0); put_int(put_str(p, " V"), fm1_in.key_vel[k], 0); }
    if (smk_store_cleared) put_str(ln[6], "STORE: OTHER DATA CLEARED");
    put_str(ln[7], "PADS: READING - BASELINE");
    for (i = 0; i < 4u; i++) {                  /* pads 1-4, 5-8 (top row), 9-12, 13-16 */
        p = put_str(put_int(put_str(put_int(ln[8 + i], (int32_t)(4u * i + 1u), 0), "-"), (int32_t)(4u * i + 4u), 0), ":");
        for (k = 4u * i; k < 4u * i + 4u; k++)
            p = put_int(put_str(p, " "), (int32_t)fm1_in.pad_raw[k] - (int32_t)fm1_in.pad_base[k], 0);
    }
    for (k = 0; k < 2u; k++) {
        cv_begin(240, 120, C_BG);
        for (i = 0; i < 6u; i++)
            cv_text(6, (int32_t)i * 19 + 4, &FONT_S, ln[6u * k + i], k == 0u && i == 0u ? C_YELLOW : C_WHITE);
        cv_blit(0, 120u * k);
    }
    return 1;
}

#ifdef SID1_HOST
/* the host test's "dump" (tests/host.c): the pads, active voices and the state */
static void host_dump(void)
{
    uint32_t p, k;
    printf("%6u ms  PADS", fm1_ms);
    for (p = 0; p < 16u; p++) printf(" %06X", padled_rgb[p]);
    printf("\n%6u ms  VOICES", fm1_ms);
    for (k = 0; k < 6u; k++)
        if (vc[k].on) printf(" %u:%u", vc[k].part + 1u, vc[k].note);
    printf("\n%6u ms  STATE bank=%u page=%u slot=%u part=%u wave=%02X cut=%d res=%d pw=%d ad=%02X sr=%02X fine=%d wt_sel=%u bend=%d mod=%u master=%d\n",
           fm1_ms, smk_bank, page, cur_slot, ed_part + 1u, cur.wave, cur.cut, cur.res,
           (cur.pw_hi & 15) << 8 | cur.pw_lo, cur.ad, cur.sr, cur.fine, wt_sel, pt[ed_part].bend, smk_modw, smk_master);
}
#endif
