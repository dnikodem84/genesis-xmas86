/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 */
#include "hw.h"
#ifdef DEBUG_LINK
#include "monitor/devkit-cart.h"
#endif
#define CTRL      (*(volatile u32 *)0xC00004)
#define CTRLW     (*(volatile u16 *)0xC00004)
#define DATA      (*(volatile u32 *)0xC00000)
#define DATAW     (*(volatile u16 *)0xC00000)
#define REG(r, v) (CTRLW = 0x8000 | (r) << 8 | ((v) & 0xFF))
#define AT(a)     ((u32)((a) & 0x3FFF) << 16 | (u16)(a) >> 14)
#define WR(a)     (0x40000000UL | AT(a))
volatile u16 hw_blanks, hw_held, hw_hit, hw_ticks;
static u8 fifty;
#ifdef SKIP_ROOM
bool hw_dark = true;
#else
#define hw_dark false
#endif
void hw_light(void) {
#ifdef SKIP_ROOM
    hw_dark = false;
    REG(1, 0x64);
#endif
}

static volatile u8 busy;

static u16 read_pad(void) {
    volatile u8 *d = (volatile u8 *)0xA10003;
    u8 a, b, c;
#define SETTLE __asm__ volatile("nop\n\tnop\n\tnop\n\tnop")
    *(volatile u8 *)0xA10009 = 0x40;
    *d = 0x40;
    SETTLE;
    a = *d;
    *d = 0;
    SETTLE;
    b = *d;
    *d = 0x40;
    SETTLE;
    *d = 0;
    SETTLE;
    *d = 0x40;
    SETTLE;
    *d = 0;
    SETTLE;
    c = *d;
    u16 v = (~a & 0x3F) | (b & 0x0C ? 0 : (~b & 0x30) << 2);
    if (!(c & 0x0F)) {
        *d = 0x40;
        SETTLE;
        v |= (~*d & 0x0F) << 8;
    }
    *d = 0x40;
    return v;
}

#ifdef REPLAY
#include "replay.h"
static const u16 *tape = replay_tape;
static u16 left;

static u16 replayed(void) {
    u16 real = read_pad();
    if (!tape[0]) {
        return real;
    }
    if (!left) {
        left = tape[0];
    }
    u16 p = tape[1];
    if (!--left) {
        tape += 2;
    }
    return p;
}
#endif

void hw_vint(void) {
    static u8 part;
#ifdef REPLAY
    u16 p = replayed();
#else
    u16 p = read_pad();
#endif
    hw_hit |= p & ~hw_held;
    hw_held = p;
    hw_blanks++;
    point_tick();
    sound_tick();
    if (fifty && hw_blanks % 5 == 0) {
        sound_tick();
    }
    part += 20;
    if (part >= (fifty ? 50 : 60)) {
        part -= fifty ? 50 : 60;
        hw_ticks++;
        clock_tick();
    }
}

u16 hw_take(void) {
    u16 sr, v;
    __asm__ volatile("move.w %%sr,%0\n\tmove.w #0x2700,%%sr" : "=d"(sr));
    v = hw_hit;
    hw_hit = 0;
    __asm__ volatile("move.w %0,%%sr" : : "d"(sr));
    return v;
}

void psg(u8 v) {
    *(volatile u8 *)0xC00011 = v;
}

#define ROOM 160
static u32 buf[ROOM * 8];
static u16 used, jobs;

static struct {
    u16 at, tile, n;
} job[ROOM];

#ifdef DEBUG_LINK
static u8 polled_in_slot;

static void poll_link_while_waiting(void) {
    u8 slot = *(volatile u8 *)0xC00008 >> 5;
    if (slot != polled_in_slot) {
        polled_in_slot = slot;
        p0_mon_poll();
    }
}
#endif

static void between_frames(void) {
#if defined(DEBUG_LINK)
    p0_mon_poll();
#elif !defined(REPLAY)
    kb_poll();
#endif
}

void hw_wait(void) {
    u16 n = hw_blanks;
    while (hw_blanks == n) {
#ifdef DEBUG_LINK
        if (!jobs) {
            poll_link_while_waiting();
        }
#endif
    }
    if (!jobs) {
        between_frames();
        return;
    }
    u16 sr;
    __asm__ volatile("move.w %%sr,%0\n\tmove.w #0x2700,%%sr" : "=d"(sr));
    REG(1, hw_dark ? 0x34 : 0x74);
    for (u16 i = 0; i < jobs; i++) {
        u32 src = (u32)(buf + job[i].at * 8) >> 1;
        u16 w = job[i].n * 16;
        volatile u32 go = WR(job[i].tile * 32) | 0x80;
        REG(19, w);
        REG(20, w >> 8);
        REG(21, src);
        REG(22, src >> 8);
        REG(23, src >> 16 & 0x7F);
        CTRL = go;
    }
    REG(1, hw_dark ? 0x24 : 0x64);
    __asm__ volatile("move.w %0,%%sr" : : "d"(sr));
    used = jobs = 0;
    between_frames();
}

u32 *hw_queue(u16 tile, u16 n) {
    if (used + n > ROOM) {
        hw_wait();
    }
    u32 *p = buf + used * 8;
    if (jobs && job[jobs - 1].tile + job[jobs - 1].n == tile) {
        job[jobs - 1].n += n;
    } else {
        job[jobs].at = used;
        job[jobs].tile = tile;
        job[jobs++].n = n;
    }
    used += n;
    return p;
}

void hw_cell(u16 plane, u16 row, u16 col, u16 v) {
    busy = 1;
    CTRL = WR(plane + row * 128 + col * 2);
    DATAW = v;
    busy = 0;
}

void hw_tile(u16 t, const u32 *l) {
    busy = 1;
    CTRL = WR(t * 32);
    for (u16 i = 0; i < 8; i++) {
        DATA = *l++;
    }
    busy = 0;
}

void hw_shake(s16 y) {
    busy = 1;
    CTRL = 0x40000010;
    DATA = (u32)(u16)y << 16 | (u16)y;
    busy = 0;
}

void hw_sprite(s16 x, s16 y, u16 attr, u8 size) {
    static u16 was_x, was_y, was_a;
    u16 ax = x + 128, ay = attr ? y + 128 : 0;
    if (busy || (ay == was_y && (!ay || (ax == was_x && attr == was_a)))) {
        return;
    }
    was_x = ax;
    was_y = ay;
    was_a = attr;
    CTRL = WR(0xF000);
    DATA = (u32)ay << 16 | (u16)size << 8;
    DATA = (u32)attr << 16 | ax;
}

#define C(r, g, b) ((b) << 9 | (g) << 5 | (r) << 1)
static const u16 EGA[16] = {C(0, 0, 0), C(0, 0, 5), C(0, 5, 0), C(0, 5, 5), C(5, 0, 0), C(5, 0, 5),
                            C(5, 2, 0), C(5, 5, 5), C(2, 2, 2), C(2, 2, 7), C(2, 7, 2), C(2, 7, 7),
                            C(7, 2, 2), C(7, 2, 7), C(7, 7, 2), C(7, 7, 7)};

void hw_start(void) {
    static const u8 regs[19] = {0x04,
                                0x24,
                                VRAM_A >> 10,
                                0,
                                VRAM_B >> 13,
                                0xF000 >> 9,
                                0,
                                0,
                                0,
                                0,
                                0xFF,
                                0,
                                0x81,
                                0xF400 >> 10,
                                0,
                                2,
                                0x01,
                                0,
                                0};
    fifty = *(volatile u8 *)0xA10001 >> 6 & 1;
    (void)CTRLW;
    for (u16 i = 0; i < 19; i++) {
        REG(i, regs[i]);
    }
    CTRL = WR(0);
    for (u16 i = 0; i < 0x4000; i++) {
        DATA = 0;
    }
    CTRL = 0x40000010;
    for (u16 i = 0; i < 20; i++) {
        DATA = 0;
    }
    CTRL = 0xC0000000;
    for (u16 l = 0; l < 4; l++) {
        for (u16 i = 0; i < 16; i++) {
            DATAW = l == 1 && i == 8 || l == 2 && i == 7 || l == 3 && i == 3 ? 0 : EGA[i];
        }
    }
    for (u16 r = 0; r < 32; r++) {
        for (u16 c = 0; c < 64; c++) {
            hw_cell(VRAM_A, r, c, 1535);
            hw_cell(VRAM_B, r, c, r >= 2 && r < 23 && c < 40 ? (r - 2) * 40 + c : 1535);
        }
    }
    REG(1, hw_dark ? 0x24 : 0x64);
#ifdef DEBUG_LINK
    p0_mon_init();
#endif
    __asm__ volatile("move.w #0x2000,%sr");
}

extern u32 crash_regs[20];

void hw_crashed(void) {
    CTRL = 0xC0000000;
    DATAW = 0x00E;
    for (;;)
        ;
}

void *memset(void *d, int v, __SIZE_TYPE__ n) {
    u8 *p = d;
    u32 l = (u8)v * 0x01010101UL;
    while (n && ((u32)p & 3)) {
        *p++ = v;
        n--;
    }
    u32 *q = (u32 *)p;
    for (u16 k = n >> 4; k; k--) {
        *q++ = l;
        *q++ = l;
        *q++ = l;
        *q++ = l;
    }
    p = (u8 *)q;
    for (n &= 15; n; n--) {
        *p++ = v;
    }
    return d;
}

void *memcpy(void *d, const void *s, __SIZE_TYPE__ n) {
    u8 *p = d;
    const u8 *q = s;
    if (!(((u32)p | (u32)q) & 1)) {
        u32 *a = d;
        const u32 *b = s;
        for (u16 k = n >> 2; k; k--) {
            *a++ = *b++;
        }
        p = (u8 *)a;
        q = (const u8 *)b;
        n &= 3;
    }
    for (; n; n--) {
        *p++ = *q++;
    }
    return d;
}
