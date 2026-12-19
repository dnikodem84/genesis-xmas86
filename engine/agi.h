/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 * Derived from NAGI, Copyright (c) 2001-2017 Nick Sonneveld, Gareth McMullin,
 * Ritchie Swann. See LICENSE.
 */
#ifndef AGI_H
#define AGI_H
#include "hw.h"

enum {
    V_ROOM,
    V_OLDROOM,
    V_BORDER,
    V_SCORE,
    V_OBJECT,
    V_OBJBORDER,
    V_DIR,
    V_MAXSCORE,
    V_FREEMEM,
    V_BADWORD,
    V_DELAY,
    V_SECONDS,
    V_MINUTES,
    V_HOURS,
    V_DAYS,
    V_JOY,
    V_EGOVIEW,
    V_ERROR,
    V_ERROR2,
    V_KEY,
    V_COMPUTER,
    V_WINDOWTIMER,
    V_SOUNDTYPE,
    V_VOLUME,
    V_INPUTLEN,
    V_ITEM,
    V_MONITOR
};

enum {
    F_EGOWATER,
    F_EGOHIDDEN,
    F_COMMAND,
    F_EGOSIGNAL,
    F_ACCEPTED,
    F_NEWROOM,
    F_RESTART,
    F_SCRIPTBLOCK,
    F_8,
    F_SOUND,
    F_DEBUG,
    F_NOISE,
    F_RESTORE,
    F_SELECT,
    F_MENU,
    F_LEAVEWINDOW,
    F_AUTORESTART
};

enum {
    O_DRAWN = 1,
    O_BLOCKIGNORE = 2,
    O_PRIFIXED = 4,
    O_HORIZONIGNORE = 8,
    O_UPDATE = 0x10,
    O_CYCLE = 0x20,
    O_ANIMATE = 0x40,
    O_BLOCK = 0x80,
    O_WATER = 0x100,
    O_OBJIGNORE = 0x200,
    O_REPOS = 0x400,
    O_LAND = 0x800,
    O_SKIPUPDATE = 0x1000,
    O_LOOPFIXED = 0x2000,
    O_MOTIONLESS = 0x4000
};

enum {
    MT_NORMAL,
    MT_WANDER,
    MT_FOLLOW,
    MT_MOVE
};

enum {
    CY_NORMAL,
    CY_END,
    CY_REVEND,
    CY_REVERSE
};

typedef struct {
    const u8 *view_data, *loop_data, *cel;
    s16 x, y, w, h, x_prev, y_prev;
    u16 flags;
    u8 num, view, loop, loops, frame, frames, step_time, step_count, step_size, cycle_time,
        cycle_count, dir, motion, cycle, pri, loop_flag;
    s16 move_x, move_y;
    u8 move_step, move_flag, follow_step, follow_flag, follow_count;
    s16 wander_count;
} Object;

#define OBJECTS 32
#define STRINGS 24
#define KEYS    50

typedef struct {
    u8 var[256], flag[32];
    u16 horizon, block_x1, block_y1, block_x2, block_y2, ego_control, block, input_on, input_row,
        cursor, status_row, status_on, row_min;
    u8 text_fg, text_bg;

    struct {
        u16 key, num;
    } keys[KEYS];

    char string[STRINGS][40];
} State;

extern State st;
extern Object objs[OBJECTS];
extern u16 objects;
#define VAR st.var

static inline bool flag_test(u8 f) {
    return st.flag[f >> 3] >> (f & 7) & 1;
}

static inline void flag_set(u8 f) {
    st.flag[f >> 3] |= 1 << (f & 7);
}

static inline void flag_clear(u8 f) {
    st.flag[f >> 3] &= ~(1 << (f & 7));
}

#define LE(p) ((u16)((p)[0] | (p)[1] << 8))

extern const u32 game_data[];

enum {
    D_LOGIC,
    D_PIC,
    D_VIEW,
    D_SOUND,
    D_OBJECT,
    D_OBJECTSIZE,
    D_WORDS,
    D_FONT,
    D_PHRASES,
    D_NAMES,
    D_SPOTS,
    D_ICONS,
    D_OVERLAY
};

const u8 *game_part(u16 part);
const u8 *resource(u16 kind, u8 n);
void fail(const char *what, u16 n);
u16 random_number(void);

extern u8 pic[160 * 168];
void pic_over(u8 n), pic_draw(u8 n), pic_show(void), pic_add(const u8 *a);
extern bool pic_visible;
void objects_reset(void), objects_room(void), directions(void), update(void), render(void);
void set_view(Object *o, u8 n), set_loop(Object *o, u8 n), set_frame(Object *o, u8 n),
    shuffle(Object *o), draw(Object *o), move_update(Object *o);
void view_show(u8 n, bool on);
u16 block_at(s16 x, s16 y);

extern bool text_mode, window_open;
extern u8 row, col;
void text_reset(void), text_color(u8 fg, u8 bg), text_screen(void), graphics(void),
    clear_cells(u8 r0, u8 c0, u8 r1, u8 c1, u8 bg), put_char(char c), put_text(const char *s),
    see_through(u8 r0, u8 c0, u8 r1, u8 c1);
char *format(char *to, const char *from, u16 width);
bool message(const char *s);
s16 text_find(char c);
void text_mark(u8 line, char c), text_tile(u8 line, u8 c, u16 v),
    text_ring(u8 line, u8 c, u8 h, u8 w, bool on), text_write(u8 line, u8 c, const char *s, u8 n);
void message_open(const char *s, u8 width, bool fixed), window_close(void), status_line(void),
    input_redraw(void), input_char(char c), input_cancel(void), input_echo(void), cursor_show(void);
#define CTRL_PLAY 250
void hint_again(void);
bool cursor_hide(void);
void put_line(u8 r, const char *s);
bool edit(char *s, u16 size, u16 shown);
extern s16 want_row, want_col, want_width;
extern bool dialogue;
void inventory(void);
void menu_reset(void), menu_add(const char *s), menu_item(const char *s, u8 ctrl),
    menu_enable(u8 ctrl, bool on), menu_enable_all(void), menu_run(void), menu_done(void);

enum {
    EV_NONE,
    EV_KEY,
    EV_DIR
};

typedef struct {
    u8 type;
    u16 data;
} Event;

Event event(void);
bool ask(void);
u16 press(void);
void press_drop(void);
const char *keyed(const char *pad, const char *keys);
u16 key_wait(void);
void picker_close(void), picker_turn(void), picker_numbers(void), picker_room(void),
    picker_key(u8 ctrl);
extern bool picker_keys, picker_wanted;
bool typing_shown(void);

#define KB_NUMBER 1
extern bool kb_there, kb_used;
u16 kb_take(void);
void kb_drop(void);

#ifndef CONTROLS
#define CONTROLS 0
#endif
extern bool icons_on, pointing, bar_on;
bool point_here(void);
void point_on(void), point_off(void), point_again(void), point_choose(bool must), point_walk(void),
    point_stop(void), bar(bool on), key_put(u16 k);
bool point_far(u8 flag);
bool point_event(u16 pressed), point_ask(char *to, u16 size, u16 into, bool menu), point_key(void);
void point_room(void);
void say(const char *s);

const char *logic_text(u16 n), *logic_text_of(u8 logic, u16 n), *item_name(u8 n);
extern const char *said[10];
extern u16 said_num[10], said_total;
extern u8 item_room[128];
extern u16 items;
extern u8 control[256];
void parse(const char *s);

void save_game(void), save_part(void *at, u16 size), state_parts(void);
bool restore_game(void);

void sound_play(u8 n, u8 f), sound_stop(void);
bool strings_equal(const char *a, const char *b);
u16 string_length(const char *s);
#endif
