/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 */
#include "agi.h"
#define PORT (*(volatile u8 *)0xA10005)
#define CTRL (*(volatile u8 *)0xA1000B)

enum {
    NONE,
    XBAND,
    SATURN
};

bool kb_there, kb_used;
static u8 kind, missed, wait_probe, shift, ctrl, alt, caps, after_e0, after_f0, last;
static u16 kb_queue[32];
static u8 kb_in, kb_out;

enum {
    SHIFT = 0x80,
    CTL,
    ALT,
    CAPS,
    F1 = 0x90,
    NUM = 0xA0
};

static const u8 KEY[0x84] = {
    [0x1C] = 'a',     [0x32] = 'b',     [0x21] = 'c',      [0x23] = 'd',      [0x24] = 'e',
    [0x2B] = 'f',     [0x34] = 'g',     [0x33] = 'h',      [0x43] = 'i',      [0x3B] = 'j',
    [0x42] = 'k',     [0x4B] = 'l',     [0x3A] = 'm',      [0x31] = 'n',      [0x44] = 'o',
    [0x4D] = 'p',     [0x15] = 'q',     [0x2D] = 'r',      [0x1B] = 's',      [0x2C] = 't',
    [0x3C] = 'u',     [0x2A] = 'v',     [0x1D] = 'w',      [0x22] = 'x',      [0x35] = 'y',
    [0x1A] = 'z',     [0x45] = '0',     [0x16] = '1',      [0x1E] = '2',      [0x26] = '3',
    [0x25] = '4',     [0x2E] = '5',     [0x36] = '6',      [0x3D] = '7',      [0x3E] = '8',
    [0x46] = '9',     [0x0E] = '`',     [0x4E] = '-',      [0x55] = '=',      [0x5D] = '\\',
    [0x54] = '[',     [0x5B] = ']',     [0x4C] = ';',      [0x52] = '\'',     [0x41] = ',',
    [0x49] = '.',     [0x4A] = '/',     [0x29] = ' ',      [0x5A] = 13,       [0x66] = 8,
    [0x0D] = 9,       [0x76] = 27,      [0x12] = SHIFT,    [0x59] = SHIFT,    [0x14] = CTL,
    [0x11] = ALT,     [0x58] = CAPS,    [0x05] = F1,       [0x06] = F1 + 1,   [0x04] = F1 + 2,
    [0x0C] = F1 + 3,  [0x03] = F1 + 4,  [0x0B] = F1 + 5,   [0x83] = F1 + 6,   [0x0A] = F1 + 7,
    [0x01] = F1 + 8,  [0x09] = F1 + 9,  [0x6C] = NUM,      [0x75] = NUM + 1,  [0x7D] = NUM + 2,
    [0x7B] = '-',     [0x6B] = NUM + 4, [0x73] = NUM + 5,  [0x74] = NUM + 6,  [0x79] = '+',
    [0x69] = NUM + 8, [0x72] = NUM + 9, [0x7A] = NUM + 10, [0x70] = NUM + 11, [0x71] = NUM + 12,
    [0x7C] = '*'};
static const char PLAIN[] = "0123456789`-=\\[];',./", SHIFTED[] = ")!@#$%^&*(~_+|{}:\"<>?";
static const u8 ALT_OF[26] = {30, 48, 46, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50,
                              49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45, 21, 44};

static void put(u16 k) {
    u8 n = (kb_in + 1) & 31;
    if (n != kb_out) {
        kb_queue[kb_in] = k;
        kb_in = n;
    }
}

static void key(u8 code, bool more, bool up) {
    u8 k = code < sizeof KEY ? KEY[code] : 0, id = code | (more ? 0x80 : 0);
    bool arrow = false;
    if (more) {
        if (k >= NUM) {
            arrow = true;
        } else if (code == 0x12 || code == 0x59) {
            return;
        } else if (k != CTL && k != ALT && k != 13 && k != '/') {
            return;
        }
    }
    bool again = !up && last == id;
    if (!up) {
        last = id;
    } else if (last == id) {
        last = 0;
    }
    switch (k) {
    case 0:
        return;
    case SHIFT:
        if (up) {
            shift &= ~(code == 0x12 ? 1 : 2);
        } else {
            shift |= code == 0x12 ? 1 : 2;
        }
        return;
    case CTL:
        if (up) {
            ctrl &= ~(more ? 2 : 1);
        } else {
            ctrl |= more ? 2 : 1;
        }
        return;
    case ALT:
        if (up) {
            alt &= ~(more ? 2 : 1);
        } else {
            alt |= more ? 2 : 1;
        }
        return;
    case CAPS:
        if (!up && !again) {
            caps ^= 1;
        }
        return;
    }
    if (up) {
        return;
    }
    if (k >= NUM) {
        if (!again) {
            put((0x47 + k - NUM) << 8 | (arrow ? 0 : KB_NUMBER));
        }
        return;
    }
    if (k >= F1) {
        if (!again) {
            put((0x3B + k - F1) << 8);
        }
        return;
    }
    if (again && (k == 13 || k == 27 || k == 9)) {
        return;
    }
    if (k >= 'a' && k <= 'z') {
        if (alt) {
            if (!again) {
                put(ALT_OF[k - 'a'] << 8);
            }
            return;
        }
        if (ctrl) {
            if (!again) {
                put(k & 31);
            }
            return;
        }
        if (!shift != !caps) {
            k -= 32;
        }
    } else if (shift && code < 0x60) {
        for (u8 i = 0; PLAIN[i]; i++) {
            if (PLAIN[i] == k) {
                k = SHIFTED[i];
                break;
            }
        }
    }
    put(k);
}

static bool lost;

static u8 step(u8 lines) {
    PORT = lines;
    for (u8 n = 250; n; n--) {
        if (!((PORT ^ lines >> 1) & 0x10)) {
            return PORT & 15;
        }
    }
    lost = true;
    return 0;
}

static void settle(void) {
    for (u8 n = 12; n; n--) {
        __asm__ volatile("nop");
    }
}

static u8 start(void) {
    lost = false;
    PORT = 0x20;
    settle();
    return PORT & 15;
}

static void end(void) {
    PORT = 0x60;
}

static bool xband(void) {
    if (start() != 3 || step(0) != 6 || step(0x20) != 9) {
        return false;
    }
    u8 n = step(0);
    if (lost || n < 2) {
        return !lost;
    }
    u8 type = step(0x20) << 4;
    type |= step(0);
    for (n = n > 7 ? 6 : n - 1; n; n--) {
        u8 b = step(0x20) << 4;
        b |= step(0);
        if (lost) {
            return false;
        }
        if (type) {
            continue;
        }
        if (b == 0xE0) {
            after_e0 = 1;
        } else if (b == 0xF0) {
            after_f0 = 1;
        } else {
            key(b, after_e0, after_f0);
            after_e0 = after_f0 = 0;
        }
    }
    return true;
}

static bool saturn(void) {
    static const u8 MORE[14] = {0x4A, 0x70, 0,    0,    0,    0x71, 0x6B,
                                0x6C, 0x69, 0x75, 0x72, 0x7D, 0x7A, 0x74};
    for (u8 most = 2; most; most--) {
        u8 n[12], lines = 0;
        if (start() != 1) {
            return false;
        }
        for (u8 i = 0; i < 12; i++, lines ^= 0x20) {
            n[i] = step(lines);
            if (lost || (i == 1 && (n[0] != 3 || n[1] != 4))) {
                return false;
            }
        }
        end();
        settle();
        caps = n[6] >> 2 & 1;
        if (!(n[7] & 9)) {
            return true;
        }
        u8 code = n[8] << 4 | n[9];
        bool up = !(n[7] & 8);
        if (code == 0x58)
            ;
        else if (code >= 0x80 && code < 0x8E && code != 0x83) {
            if (MORE[code - 0x80]) {
                key(MORE[code - 0x80], true, up);
            }
        } else {
            key(code, false, up);
        }
    }
    return true;
}

static u8 probe(void) {
    CTRL = 0;
    settle();
    if (!(PORT & 0x40)) {
        return NONE;
    }
    PORT = 0x60;
    CTRL = 0x60;
    settle();
    u8 high = PORT & 15, low = start();
    end();
    u8 id = (high & 12 ? 8 : 0) | (high & 3 ? 4 : 0) | (low & 12 ? 2 : 0) | (low & 3 ? 1 : 0);
    settle();
    if (id == 9 && xband()) {
        end();
        return XBAND;
    }
    end();
    settle();
    if (id == 5 && saturn()) {
        end();
        return SATURN;
    }
    CTRL = 0;
    return NONE;
}

void kb_poll(void) {
    if (!kind) {
        if (wait_probe) {
            wait_probe--;
            return;
        }
        wait_probe = 20;
        kind = probe();
        if (kind) {
            kb_there = kb_used = true;
            missed = 0;
        }
        return;
    }
    bool ok = kind == XBAND ? xband() : saturn();
    end();
    if (ok) {
        missed = 0;
        return;
    }
    if (++missed < 5) {
        return;
    }
    kind = NONE;
    kb_there = kb_used = false;
    shift = ctrl = alt = caps = after_e0 = after_f0 = last = 0;
    CTRL = 0;
    wait_probe = 20;
}

u16 kb_take(void) {
    if (kb_in == kb_out) {
        return 0;
    }
    u16 k = kb_queue[kb_out];
    kb_out = (kb_out + 1) & 31;
    kb_used = true;
    return k;
}

void kb_drop(void) {
    kb_out = kb_in;
}
