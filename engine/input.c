/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 */
#include "agi.h"
bool picker_keys, picker_wanted;
static bool letters, by_game;
static u8 kr, kc, old_dir;
static u16 queue[64];
static u8 q_in, q_out;
static const char *const KEYS3[3] = {"abcdefghijklm", "nopqrstuvwxyz", "0123456789' <"};

static void queue_key(u16 k) {
    queue[q_in] = k;
    q_in = (q_in + 1) & 63;
}

void key_put(u16 k) {
    queue_key(k);
}

static void show_letters(void) {
    u8 fg = st.text_fg, bg = st.text_bg, r = row, c = col;
    bool tm = text_mode;
    text_mode = true;
    for (u8 y = 0; y < 3; y++) {
        for (u8 x = 0; x < 13; x++) {
            bool on = y == kr && x == kc;
            char ch = KEYS3[y][x];
            st.text_fg = on ? 0 : 15;
            st.text_bg = on ? 14 : 1;
            row = 24 + y;
            col = x * 3;
            put_char(' ');
            put_char(ch == ' ' ? '_' : ch);
            put_char(' ');
        }
    }
    text_mode = tm;
    st.text_fg = fg;
    st.text_bg = bg;
    row = r;
    col = c;
}

enum {
    HINT_WORDS = 4,
    HINT_NONE,
    HINT_KEYBOARD,
    HINT_POINTER,
    HINT_ICONS,
    HINT_TEXT_MODE = 253,
    HINT_LETTERS,
    HINT_UNKNOWN
};

static u8 demo_page;
static u8 fkey[3], fkeys;
static u8 hinted = HINT_UNKNOWN;

static void hint(void) {
    u8 want = letters                                               ? HINT_LETTERS
              : text_mode                                           ? HINT_TEXT_MODE
              : pointing && !kb_used && st.input_on && point_here() ? HINT_POINTER
              : !kb_used && !fkeys && st.input_on && point_here()   ? HINT_ICONS
              : kb_used     ? (st.input_on ? HINT_KEYBOARD : HINT_NONE)
              : fkeys       ? fkeys
              : st.input_on ? HINT_WORDS
                            : HINT_NONE;
#ifdef HINT_ROOM
    if (VAR[0] != HINT_ROOM && want < HINT_TEXT_MODE) {
        want = HINT_NONE;
    }
#endif
    bar(want == HINT_POINTER || want == HINT_ICONS);
    if (want == hinted) {
        return;
    }
#ifdef HINT_ROOM
    if (VAR[0] == HINT_ROOM && want != HINT_LETTERS) {
        hinted = want;
        put_line(25, " A letters   START done");
        return;
    }
#endif
#if defined DEMO_PAD && !defined HINT_ROOM
    if (want != HINT_LETTERS) {
        hinted = want;
        put_line(25, fkeys ? DEMO_HINT : "");
        return;
    }
#endif
    if (want == HINT_LETTERS) {
        ;
    } else if (want == HINT_TEXT_MODE || want == HINT_NONE) {
        put_line(25, "");
    } else if (want == HINT_POINTER) {
        put_line(25, " A do it   B walk   C next icon");
    } else if (want == HINT_ICONS) {
        put_line(25, " A point   C items   START menu");
    } else if (want == HINT_KEYBOARD) {
        put_line(25, " Type what to do   Esc menu   Tab items");
    } else if (want == HINT_WORDS) {
        put_line(25, " A words  B enter  C items  START menu");
    } else {
        char t[42] = "  ", *p = t + 2;
        for (u8 i = 0; i < fkeys; i++) {
            *p++ = "ABC"[i];
            *p++ = ' ';
            *p++ = 'F';
            if (fkey[i] == 0x44) {
                *p++ = '1';
                *p++ = '0';
            } else {
                *p++ = '1' + fkey[i] - 0x3B;
            }
            *p++ = ' ';
            *p++ = ' ';
            *p++ = ' ';
        }
        for (const char *s = point_here() ? "START more" : "START words"; *s;) {
            *p++ = *s++;
        }
        *p = 0;
        put_line(25, t);
    }
    hinted = want;
}

void picker_key(u8 c) {
    for (u16 i = 0; i < KEYS && st.keys[i].key; i++) {
        u16 k = st.keys[i].key;
        u8 f = k >> 8, at = 0;
        if (st.keys[i].num != c || k & 255 || f < 0x3C || f > 0x44) {
            continue;
        }
        while (at < fkeys && fkey[at] < f) {
            at++;
        }
        if (fkeys == 3 || (at < fkeys && fkey[at] == f)) {
            return;
        }
        for (u8 j = fkeys; j > at; j--) {
            fkey[j] = fkey[j - 1];
        }
        fkey[at] = f;
        fkeys++;
        hinted = HINT_UNKNOWN;
        return;
    }
}

void hint_again(void) {
    hinted = HINT_UNKNOWN;
    point_again();
}

void picker_close(void) {
    if (letters) {
        letters = false;
        see_through(24, 0, 26, 39);
        hinted = HINT_UNKNOWN;
    }
}

void picker_room(void) {
    demo_page = 0;
    picker_close();
    if (fkeys) {
        fkeys = 0;
        hinted = HINT_UNKNOWN;
    }
    by_game = false;
    point_room();
}

bool typing_shown(void) {
    return !icons_on || kb_used || letters || !point_here();
}

static void open_letters(void) {
    if (!letters) {
        bar(false);
        letters = true;
        show_letters();
    }
}

void picker_turn(void) {
    if (picker_wanted && !letters && !kb_used && point_key()) {
        picker_wanted = false;
        hint();
        return;
    }
    if (picker_wanted && !letters && !kb_used) {
        by_game = true;
        kr = kc = 0;
        open_letters();
    } else if (!picker_wanted && by_game) {
        by_game = false;
        picker_close();
    }
    picker_wanted = false;
    hint();
}

void picker_numbers(void) {
    kr = 2;
    kc = 1;
}

static const char *name_of(u16 id) {
    const u16 *t = (const u16 *)game_part(D_NAMES);
    u16 a = 0, b = *t++;
    while (a < b) {
        u16 m = (a + b) >> 1;
        if (t[m * 2] == id) {
            return (const char *)game_part(D_NAMES) + t[m * 2 + 1];
        }
        if (t[m * 2] < id) {
            a = m + 1;
        } else {
            b = m;
        }
    }
    return "?";
}

#define OPTIONS 160
static u16 option[OPTIONS];

enum {
    DONE = 0xFFFE,
    TYPE = 0xFFFF
};

static u16 options(const u16 *said_so_far, u16 n) {
    u32 at = ((const u32 *)game_part(D_PHRASES))[VAR[V_ROOM]];
    u16 k = 0;
    bool ends = false, any = false;
    if (at) {
        const u16 *p = (const u16 *)(game_part(D_PHRASES) + at);
        u16 count = *p++;
        for (; count; count--) {
            u16 m = *p++, i = 0;
            const u16 *w = p;
            p += m;
            while (i < n && i < m && w[i] == said_so_far[i]) {
                i++;
            }
            if (i < n) {
                continue;
            }
            if (m == n || w[n] == 9999) {
                ends = true;
                continue;
            }
            if (w[n] == 1) {
                any = true;
                continue;
            }
            for (i = 0; i < k && option[i] != w[n]; i++)
                ;
            if (i == k && k < OPTIONS - 2) {
                option[k++] = w[n];
            }
        }
    }
    if (ends && n) {
        for (u16 i = k; i; i--) {
            option[i] = option[i - 1];
        }
        option[0] = DONE;
        k++;
    }
    if (any || !n) {
        option[k++] = TYPE;
    }
    return k;
}

void say(const char *s) {
    input_cancel();
    for (; *s && *s != '~'; s++) {
        queue_key(*s);
    }
    if (*s) {
        open_letters();
    } else {
        queue_key(13);
    }
}

static void words(void) {
    u16 said_so_far[8], n = 0, at = 0, top = 0;

    enum {
        ROWS = 16,
        COLS = 3,
        WIDE = 12
    };

    bool send = false, type = false;
    while (!send && !type) {
        u16 k = options(said_so_far, n);
        if (n && k == 1 && option[0] == DONE) {
            send = true;
            break;
        }
        if (n == 8) {
            break;
        }
        at = top = 0;
        message_open("", 37, true);
        window_close();
        for (bool again = true;;) {
            if (again) {
                again = false;
                u8 fg = st.text_fg, bg = st.text_bg, r = row, c = col, tm = text_mode;
                text_mode = true;
                for (u16 y = 0; y <= ROWS + 1; y++) {
                    row = 2 + y;
                    col = 1;
                    st.text_fg = 0;
                    st.text_bg = y ? 15 : 14;
                    for (u16 x = 0; x < 38; x++) {
                        put_char(' ');
                    }
                }
                row = 2;
                col = 2;
                st.text_bg = 14;
                if (!n) {
                    put_text("What now?");
                }
                for (u16 i = 0; i < n; i++) {
                    put_text(name_of(said_so_far[i]));
                    put_char(' ');
                }
                if (n) {
                    put_text("...");
                }
                if (top) {
                    row = 2;
                    col = 35;
                    put_text("^");
                }
                if (top + ROWS * COLS < k) {
                    row = 2;
                    col = 37;
                    put_text("v");
                }
                for (u16 i = 0; i < ROWS * COLS && top + i < k; i++) {
                    u16 o = option[top + i];
                    const char *s = o == DONE   ? "(that's it)"
                                    : o == TYPE ? "(letters)"
                                                : name_of(o);
                    bool on = top + i == at;
                    row = 4 + i / COLS;
                    col = 2 + i % COLS * WIDE;
                    st.text_fg = on ? 15 : o >= DONE ? 4 : 0;
                    st.text_bg = on ? 1 : 15;
                    for (u16 j = 0; j < WIDE; j++) {
                        put_char(*s && j < WIDE - 1 ? *s++ : ' ');
                    }
                }
                st.text_fg = fg;
                st.text_bg = bg;
                row = r;
                col = c;
                text_mode = tm;
            }
            u16 p;
            do {
                hw_wait();
                p = press();
            } while (!p);
            again = true;
            if (p & PAD_DOWN) {
                if (at + COLS < k) {
                    at += COLS;
                } else {
                    at = k - 1;
                }
            } else if (p & PAD_UP) {
                if (at >= COLS) {
                    at -= COLS;
                }
            } else if (p & PAD_RIGHT) {
                if (at + 1 < k) {
                    at++;
                }
            } else if (p & PAD_LEFT) {
                if (at) {
                    at--;
                }
            } else if (p & PAD_A) {
                if (option[at] == DONE) {
                    send = true;
                } else if (option[at] == TYPE) {
                    type = true;
                } else {
                    said_so_far[n++] = option[at];
                }
                break;
            } else if (p & PAD_B) {
                if (!n) {
                    goto out;
                }
                n--;
                break;
            } else if (p & PAD_C) {
                type = true;
                break;
            } else if (p & PAD_START) {
                goto out;
            }
            while (at < top) {
                top -= COLS;
            }
            while (at >= top + ROWS * COLS) {
                top += COLS;
            }
        }
    }
    input_cancel();
    for (u16 i = 0; i < n; i++) {
        for (const char *s = name_of(said_so_far[i]); *s; s++) {
            queue_key(*s);
        }
        if (i + 1 < n || type) {
            queue_key(' ');
        }
    }
    if (send) {
        queue_key(13);
    }
out:
    see_through(2, 1, ROWS + 3, 38);
    if (type) {
        open_letters();
    }
}

const char *keyed(const char *pad, const char *keys) {
    return kb_used ? keys : pad;
}

void press_drop(void) {
    hw_take();
    kb_drop();
}

u16 press(void) {
    u16 k, p = hw_take();
    if (p) {
        kb_used = false;
        return p;
    }
    while ((k = kb_take())) {
        switch (k & 0xFF00 ? k >> 8 : k) {
        case 13:
            return PAD_A;
        case 8:
            return PAD_B;
        case 27:
            return PAD_START;
        case 0x48:
            return PAD_UP;
        case 0x50:
            return PAD_DOWN;
        case 0x4B:
            return PAD_LEFT;
        case 0x4D:
            return PAD_RIGHT;
        }
    }
    return 0;
}

static bool typed(Event *e) {
    static const u8 to[11] = {8, 1, 2, 0, 7, 0, 3, 0, 6, 5, 4};
    u16 k = kb_take();
    u8 n = (k >> 8) - 0x47;
    if (!k) {
        return false;
    }
    if (letters) {
        picker_close();
    }
    e->type = EV_KEY;
    e->data = k;
    if (!(k & 0xFF00) || n > 12) {
        return true;
    }
    if (picker_keys) {
        e->data = k & KB_NUMBER ? "789-456+1230."[n] : 0;
        return true;
    }

    if (n < 11 && n != 3 && n != 7) {
        e->type = EV_DIR;
        e->data = to[n] == VAR[V_DIR] ? 0 : to[n];
    }
    return true;
}

Event event(void) {
    static const u8 way[16] = {0, 1, 5, 0, 7, 8, 6, 7, 3, 2, 4, 3, 0, 1, 5, 0};
    Event e = {EV_NONE, 0};
    u16 p = hw_take();
#ifdef SKIP_ROOM
    {
        static u16 last;
        if (hw_dark) {
            if (VAR[0] && VAR[0] != SKIP_ROOM) {
                hw_light();
            } else {
                if (hw_ticks != last) {
                    last = hw_ticks;
                    e.type = EV_KEY;
                    e.data = 13;
                }
                return e;
            }
        }
    }
#endif
    if (q_in != q_out) {
        e.type = EV_KEY;
        e.data = queue[q_out];
        q_out = (q_out + 1) & 63;
        return e;
    }
    if (p) {
        kb_used = false;
    }
    if (typed(&e)) {
        return e;
    }
    if (picker_keys && !kb_used) {
        open_letters();
    }
    if (letters) {
        if (p & (PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT)) {
            if (p & PAD_UP) {
                kr = (kr + 2) % 3;
            }
            if (p & PAD_DOWN) {
                kr = (kr + 1) % 3;
            }
            if (p & PAD_LEFT) {
                kc = (kc + 12) % 13;
            }
            if (p & PAD_RIGHT) {
                kc = (kc + 1) % 13;
            }
            show_letters();
        }
        if (p & PAD_A) {
            char c = KEYS3[kr][kc];
            e.type = EV_KEY;
            e.data = c == '<' ? 8 : c;
            if (!st.input_on && !picker_keys) {
                picker_close();
            }
        } else if (p & PAD_B) {
            e.type = EV_KEY;
            e.data = 8;
        } else if (p & (PAD_START | PAD_C)) {
            picker_close();
            if (p & PAD_START) {
                e.type = EV_KEY;
                e.data = 13;
            } else if (picker_keys) {
                e.type = EV_KEY;
                e.data = 27;
            }
        }
        return e;
    }
    if (point_event(p)) {
        if (old_dir) {
            old_dir = 0;
            e.type = EV_DIR;
        }
        return e;
    }
#if defined HINT_ROOM
    if (VAR[0] == HINT_ROOM) {
        if (p & PAD_A) {
            open_letters();
        } else if (p & (PAD_B | PAD_C | PAD_START)) {
            e.type = EV_KEY;
            e.data = p & PAD_C ? 8 : 13;
        }
        return e;
    }
#else
#define HINT_ROOM 0
#endif
#ifdef DEMO_PAD
    if (VAR[0] != HINT_ROOM || !HINT_ROOM) {
        static const struct {
            u16 bit, key;
        } D[] = {DEMO_PAD};

        for (u16 i = 0; i < sizeof D / sizeof *D; i++) {
            if (p & D[i].bit) {
                u16 k = D[i].key;
                if (k == 0x4400) {
                    demo_page = (demo_page + 1) % DEMO_PAGES;
                }
                if (k == 0x4300 && DEMO_PAGES > 1) {
                    demo_page = (demo_page + DEMO_PAGES - 1) % DEMO_PAGES;
                }
                e.type = EV_KEY;
                e.data = k >= '1' && k <= '9' ? k + demo_page * 3 : k;
                return e;
            }
        }
        return e;
    }
#endif
    if (fkeys && !text_mode) {
        if (p & PAD_START) {
            if (!point_ask(0, 0, 0xFFFF, true)) {
                words();
            }
            return e;
        }
        for (u8 i = 0; i < fkeys; i++) {
            if (p & (i == 0 ? PAD_A : i == 1 ? PAD_B : PAD_C)) {
                e.type = EV_KEY;
                e.data = fkey[i] << 8;
                return e;
            }
        }
    }
    if (p & PAD_A) {
        if (st.input_on && !text_mode && point_here()) {
            point_on();
        } else if (st.input_on && !text_mode) {
            words();
        } else {
            open_letters();
        }
        return e;
    }
    if (p & (PAD_B | PAD_C | PAD_START)) {
        e.type = EV_KEY;
        e.data = p & PAD_B ? 13 : p & PAD_C ? 9 : 27;
        return e;
    }
    u8 d = way[hw_held & 15];
    if (d != old_dir) {
        old_dir = d;
        e.type = EV_DIR;
        e.data = d;
    }
    return e;
}

volatile bool asking;
volatile u16 asked;

bool ask(void) {
    u16 p;
    asking = true;
    asked++;
    press_drop();
    do {
        hw_wait();
        p = press();
    } while (!(p & (PAD_A | PAD_B | PAD_C | PAD_START)));
    asking = false;
    return !(p & PAD_START);
}

u16 key_wait(void) {
    for (;;) {
        Event e = event();
        if (e.type == EV_KEY) {
            return e.data;
        }
        hw_wait();
    }
}
