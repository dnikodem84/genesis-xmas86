/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 */
#include "agi.h"
#define RAM  ((volatile u8 *)0x200001)
#define LOCK (*(volatile u8 *)0xA130F1)
#ifndef SAVE_SLOTS
#define SAVE_SLOTS 6
#define SAVE_AT    0
#endif
#define SLOTS SAVE_SLOTS
#define SLOT  5200
#define NAME  24

#define FROM_RAM __attribute__((section(".ramcode"), noinline))
#define OFF                                                                                        \
    u16 sr;                                                                                        \
    __asm__ volatile("move.w %%sr,%0\n\tmove.w #0x2700,%%sr" : "=d"(sr))
#define ON __asm__ volatile("move.w %0,%%sr" : : "d"(sr))

static FROM_RAM u8 ram_read(u16 a) {
    OFF;
    LOCK = 1;
    u8 v = RAM[(u32)a << 1];
    LOCK = 0;
    ON;
    return v;
}

static FROM_RAM void ram_write(u16 a, u8 v) {
    OFF;
    LOCK = 1;
    RAM[(u32)a << 1] = v;
    LOCK = 0;
    ON;
}

static u8 save_read(u16 a) {
    return ram_read(a + SAVE_AT);
}

static void save_write(u16 a, u8 v) {
    ram_write(a + SAVE_AT, v);
}

extern const u16 rom_ram[];

static bool has_save_ram(void) {
#ifdef NO_SAVE
    return false;
#endif
    if (*(const volatile u16 *)rom_ram != 0x5241) {
        return false;
    }
    u8 a = ram_read(32767), b = ~a, c = ram_read(8191);
    ram_write(32767, b);
    bool ok = ram_read(32767) == b && ram_read(8191) == c;
    ram_write(32767, a);
    return ok && ram_read(32767) == a;
}

static struct {
    void *at;
    u16 size;
} parts[8];

static u16 nparts, total;

static void collect(void) {
    nparts = total = 0;
    state_parts();
}

void save_part(void *at, u16 size) {
    parts[nparts].at = at;
    parts[nparts++].size = size;
    total += size;
}

static u16 sum_of(u16 a, u16 n) {
    u16 s = 0x55AA;
    for (; n; n--) {
        s = (s << 1 | s >> 15) + save_read(a++);
    }
    return s;
}

static u16 word_at(u16 a) {
    return save_read(a) << 8 | save_read(a + 1);
}

static void word_to(u16 a, u16 v) {
    save_write(a, v >> 8);
    save_write(a + 1, v);
}

static bool slot_used(u16 slot) {
    u16 a = slot * SLOT;
    return save_read(a) == 'L' && save_read(a + 1) == 'L' && word_at(a + 2) == total &&
           word_at(a + 4) == sum_of(a + 6, NAME + total);
}

static char names[SLOTS][NAME];
static bool full[SLOTS];

static s16 choose(const char *title) {
    static u16 at;
    char t[SLOTS * (NAME + 4) + 60], *p = t;
    for (u16 i = 0; i < SLOTS; i++) {
        if ((full[i] = slot_used(i))) {
            for (u16 k = 0; k < NAME; k++) {
                names[i][k] = save_read(i * SLOT + 6 + k);
            }
        } else {
            memcpy(names[i], "- empty -", 10);
        }
    }
    for (;;) {
        p = t;
        for (const char *s = title; *s;) {
            *p++ = *s++;
        }
        *p++ = 10;
        *p++ = 10;
        for (u16 i = 0; i < SLOTS; i++) {
            *p++ = i == at ? '>' : ' ';
            *p++ = ' ';
            for (const char *s = names[i]; *s;) {
                *p++ = *s++;
            }
            *p++ = 10;
        }
        *p = 0;
        message_open(t, 30, true);
        u16 b;
        do {
            hw_wait();
            b = press();
        } while (!b);
        if (b & PAD_UP) {
            at = (at + SLOTS - 1) % SLOTS;
        } else if (b & PAD_DOWN) {
            at = (at + 1) % SLOTS;
        } else if (b & (PAD_A | PAD_C)) {
            window_close();
            return at;
        } else if (b & (PAD_B | PAD_START)) {
            window_close();
            return -1;
        }
    }
}

void save_game(void) {
    collect();
    if (total + NAME + 6 > SLOT) {
        fail("the state is too big to save", total);
    }
    if (!has_save_ram()) {
        message("This cartridge has no memory for saved games.");
        return;
    }
    s16 i = choose(keyed("Where to save? A takes it.", "Save where? Enter takes it."));
    if (i < 0) {
        return;
    }
    char n[NAME];
    if (full[i]) {
        memcpy(n, names[i], NAME);
    } else {
        n[0] = 0;
    }
    u8 r0 = row, c0 = col;
    bool on = cursor_hide();
    clear_cells(st.input_row, 0, st.input_row, 39, 0);
    row = st.input_row;
    col = 0;
    put_text("Its name: ");
    bool go = edit(n, NAME, NAME);
    row = r0;
    col = c0;
    clear_cells(st.input_row, 0, st.input_row, 39, 0);
    (void)on;
    input_redraw();
    if (!go) {
        return;
    }
    if (!n[0]) {
        memcpy(n, "Larry", 6);
    }
    u16 a = i * SLOT;
    save_write(a, 0);
    word_to(a + 2, total);
    u16 k = a + 6;
    for (u16 j = 0; j < NAME; j++) {
        save_write(k++, n[j]);
    }
    for (u16 q = 0; q < nparts; q++) {
        const u8 *p = parts[q].at;
        for (u16 j = parts[q].size; j; j--) {
            save_write(k++, *p++);
        }
    }
    word_to(a + 4, sum_of(a + 6, NAME + total));
    save_write(a + 1, 'L');
    save_write(a, 'L');
    message(slot_used(i) ? "Saved." : "It could not be saved.");
}

bool restore_game(void) {
    collect();
    if (!has_save_ram()) {
        message("This cartridge has no memory for saved games.");
        return false;
    }
    s16 i = choose(keyed("Which game to restore? A takes it.", "Restore which? Enter takes it."));
    if (i < 0) {
        return false;
    }
    if (!full[i]) {
        message("There is no game in it.");
        return false;
    }
    u16 k = i * SLOT + 6 + NAME;
    for (u16 q = 0; q < nparts; q++) {
        u8 *p = parts[q].at;
        for (u16 j = parts[q].size; j; j--) {
            *p++ = save_read(k++);
        }
    }
    return true;
}
