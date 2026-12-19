/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 */
#ifndef HW_H
#define HW_H
#include <stdbool.h>
#include <stdint.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
#define VRAM_B     0xC000
#define VRAM_A     0xE000
#define TEXT_TILES 840

enum {
    PAD_UP = 1,
    PAD_DOWN = 2,
    PAD_LEFT = 4,
    PAD_RIGHT = 8,
    PAD_B = 16,
    PAD_C = 32,
    PAD_A = 64,
    PAD_START = 128,
    PAD_Z = 256,
    PAD_Y = 512,
    PAD_X = 1024,
    PAD_MODE = 2048
};

extern volatile u16 hw_blanks, hw_held, hw_hit;
extern volatile u16 hw_ticks;
#ifdef SKIP_ROOM
extern bool hw_dark;
#endif
void hw_start(void), hw_light(void);
u16 hw_take(void);
void hw_wait(void);
u32 *hw_queue(u16 tile, u16 n);
void hw_cell(u16 plane, u16 row, u16 col, u16 v);
void hw_tile(u16 tile, const u32 *rows);
void hw_shake(s16 y);
void hw_sprite(s16 x, s16 y, u16 attr, u8 size);
void psg(u8 v);
void hw_crashed(void);
extern void sound_tick(void), clock_tick(void);
extern void point_tick(void);
extern void kb_poll(void);
void *memset(void *d, int v, __SIZE_TYPE__ n);
void *memcpy(void *d, const void *s, __SIZE_TYPE__ n);
#endif
