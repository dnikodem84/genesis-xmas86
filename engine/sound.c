/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 * Derived from NAGI, Copyright (c) 2001-2017 Nick Sonneveld, Gareth McMullin,
 * Ritchie Swann. See LICENSE.
 */
#include "agi.h"
/* NAGI: sound/sound_gen.c */
static const s8 FADE[] = {-2, -3, -2, -1, 0,  0,  1,  1,  1,  1,  2,  2,  2,  2,  2,  2, 2,
                          2,  3,  3,  3,  3,  3,  3,  3,  4,  4,  4,  4,  5,  5,  5,  5, 6,
                          6,  6,  6,  6,  7,  7,  7,  7,  8,  8,  8,  8,  9,  9,  9,  9, 10,
                          10, 10, 10, 11, 11, 11, 11, 11, 11, 12, 12, 12, 12, 12, 12, 13};

static struct {
    const u8 *p;
    u16 left;
    u8 quiet, fade, on;
} ch[4];

static volatile bool playing;
static u8 done_flag;

static void silence(void) {
    psg(0x9F);
    psg(0xBF);
    psg(0xDF);
    psg(0xFF);
}

/* NAGI: sound/sound_gen.c, sndgen_stop() */
void sound_stop(void) {
    if (playing) {
        playing = false;
        silence();
        flag_set(done_flag);
    }
}

/* NAGI: sound/sound_gen.c, sndgen_play() */
void sound_play(u8 n, u8 f) {
    const u8 *s = resource(D_SOUND, n);
    sound_stop();
    flag_clear(f);
    done_flag = f;
    if (!s || !flag_test(F_SOUND)) {
        flag_set(f);
        return;
    }
    for (u16 i = 0; i < 4; i++) {
        ch[i].p = s + LE(s + i * 2);
        ch[i].left = 0;
        ch[i].on = 1;
    }
    playing = true;
}

/* NAGI: sound/sound_gen.c, sndgen_callback(), volume_calc() */
void sound_tick(void) {
    if (!playing) {
        return;
    }
    if (!flag_test(F_SOUND)) {
        sound_stop();
        return;
    }
    bool any = false;
    for (u16 i = 0; i < 4; i++) {
        if (ch[i].on) {
            while (!ch[i].left) {
                const u8 *p = ch[i].p;
                u16 n = LE(p);
                if (n == 0xFFFF) {
                    ch[i].on = 0;
                    psg(0x9F | i << 5);
                    break;
                }
                ch[i].left = n;
                ch[i].p = p + 5;
                ch[i].quiet = p[4] & 15;
                ch[i].fade = i == 3 ? 255 : 0;
                if (n) {
                    if (i < 3) {
                        psg(0x80 | i << 5 | (p[3] & 15));
                        psg(p[2] & 63);
                    } else {
                        psg(0xE0 | (p[3] & 7));
                    }
                }
            }
            if (!ch[i].on) {
                continue;
            }
            any = true;
            ch[i].left--;
            s16 v = ch[i].quiet;
            if (v != 15) {
                if (ch[i].fade < sizeof FADE) {
                    v += FADE[ch[i].fade++];
                    if (ch[i].fade == sizeof FADE) {
                        ch[i].quiet = v > 15 ? 15 : v < 0 ? 0 : v;
                    }
                } else if (i != 3) {
                    v = ch[i].quiet;
                }
                if (v < 0) {
                    v = 0;
                }
                if (v < 8) {
                    v += 2;
                }
                if (v > 15) {
                    v = 15;
                }
            }
            psg(0x90 | i << 5 | v);
        }
    }
    if (!any) {
        playing = false;
        silence();
        flag_set(done_flag);
    }
}
