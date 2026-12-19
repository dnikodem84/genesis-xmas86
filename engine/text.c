/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 * Derived from NAGI, Copyright (c) 2001-2017 Nick Sonneveld, Gareth McMullin,
 * Ritchie Swann. See LICENSE.
 */
#include "agi.h"
#define STYLES 6
#define FRAME  (TEXT_TILES + STYLES * 96)
bool text_mode, window_open, dialogue;
u8 row, col;
s16 want_row = -1, want_col = -1, want_width = -1;

static struct {
    u8 fg, bg;
    u32 have[3];
} style[STYLES];

static u8 styles, newest;
static u8 win_r0, win_c0, win_r1, win_c1, left_edge;
static char line[42], line_prev[42];
static u16 typed;
static bool cursor_on;

static u16 line_of(u8 fg, u8 bg) {
    return fg && bg ? 0 : fg != 8 && bg != 8 ? 1 : 2;
}

static void pattern(u16 tile, const u8 *bits, u8 fg, u8 bg) {
    u16 l = line_of(fg, bg);
    u8 black = l == 1 ? 8 : 7;
    u32 t[8], f = (fg || !l ? fg : black) * 0x11111111UL,
              b = (bg || !l ? bg : black) * 0x11111111UL;
    for (u16 r = 0; r < 8; r++) {
        u32 m = 0;
        for (u16 i = 0, v = bits[r]; i < 8; i++, v <<= 1) {
            m = m << 4 | (v & 0x80 ? 15 : 0);
        }
        t[r] = (m & f) | (~m & b);
    }
    hw_tile(tile, t);
}

static u16 letter(u8 c, u8 fg, u8 bg) {
    u16 s;
    if (c < 32 || c > 127) {
        c = ' ';
    }
    c -= 32;
    for (s = 0; s < styles && (style[s].fg != fg || style[s].bg != bg); s++)
        ;
    if (s == styles) {
        if (styles < STYLES) {
            styles++;
        } else {
            s = newest = (newest + 1) % STYLES;
        }
        style[s].fg = fg;
        style[s].bg = bg;
        style[s].have[0] = style[s].have[1] = style[s].have[2] = 0;
    }
    u16 t = TEXT_TILES + s * 96 + c;
    if (!(style[s].have[c >> 5] >> (c & 31) & 1)) {
        style[s].have[c >> 5] |= 1UL << (c & 31);
        pattern(t, game_part(D_FONT) + c * 8, fg, bg);
    }
    return t | line_of(fg, bg) << 13;
}

static bool ours;

static void cell(u8 r, u8 c, u8 ch, u8 fg, u8 bg) {
    if (bar_on && !ours && r >= 22 && r <= 24) {
        return;
    }
    if (r < 27 && c < 40) {
        hw_cell(VRAM_A, r + 1, c, letter(ch, fg, bg));
    }
}

void see_through(u8 r0, u8 c0, u8 r1, u8 c1) {
    for (u8 r = r0; r <= r1; r++) {
        for (u8 c = c0; c <= c1; c++) {
            hw_cell(VRAM_A, r + 1, c, 1535);
        }
    }
}

/* NAGI: ui/window.c, window_clear() */
void clear_cells(u8 r0, u8 c0, u8 r1, u8 c1, u8 bg) {
    u8 fg = bg == 15 ? 0 : 15;
    for (u8 r = r0; r <= r1 && r < 25; r++) {
        for (u8 c = c0; c <= c1 && c < 40; c++) {
            cell(r, c, ' ', fg, bg);
        }
    }
}

/* NAGI: ui/agi_text.c, text_colour() */
void text_color(u8 fg, u8 bg) {
    st.text_fg = fg;
    st.text_bg = bg;
}

static void colours(u8 *fg, u8 *bg) {
    if (text_mode) {
        *fg = st.text_fg & 15;
        *bg = st.text_bg & 15;
    } else if (st.text_bg) {
        *fg = 0;
        *bg = 15;
    } else {
        *fg = st.text_fg & 15;
        *bg = 0;
    }
}

void put_char(char c) {
    u8 fg, bg;
    colours(&fg, &bg);
    if (c == 8) {
        if (col) {
            col--;
        } else if (row > 21) {
            col = 39;
            row--;
        }
        cell(row, col, ' ', fg, bg);
    } else if (c == 13 || c == 10) {
        if (row < 24) {
            row++;
        }
        col = left_edge;
    } else {
        cell(row, col, c, fg, bg);
        if (++col > 39) {
            if (row < 24) {
                row++;
            }
            col = left_edge;
        }
    }
}

void put_line(u8 r, const char *s) {
    ours = true;
    for (u8 c = 0; c < 40; c++) {
        cell(r, c, *s ? *s++ : ' ', 7, 0);
    }
    ours = false;
}

void put_text(const char *s) {
    while (*s) {
        put_char(*s++);
    }
}

static void put_at(u8 r, u8 c, const char *s) {
    row = r;
    col = c;
    put_text(s);
}

void text_reset(void) {
    bar(false);
    styles = newest = 0;
    text_mode = window_open = dialogue = false;
    row = col = left_edge = 0;
    typed = 0;
    line[0] = line_prev[0] = 0;
    cursor_on = false;
    static const u32 none[8] = {0};
    hw_tile(1535, none);

    for (u16 k = 0; k < 8; k++) {
        u32 t[8];
        u8 up = k == 0 || k == 4 || k == 5, down = k == 1 || k == 6 || k == 7,
           left = k == 2 || k == 4 || k == 6, right = k == 3 || k == 5 || k == 7;
        for (u16 y = 0; y < 8; y++) {
            t[y] = 0;
            for (u16 x = 0; x < 8; x++) {
                u8 red = (up && (y == 2 || y == 3) && !(left && x < 2) && !(right && x > 5)) ||
                         (down && (y == 4 || y == 5) && !(left && x < 2) && !(right && x > 5)) ||
                         (left && (x == 2 || x == 3) && !(up && y < 2) && !(down && y > 5)) ||
                         (right && (x == 4 || x == 5) && !(up && y < 2) && !(down && y > 5));
                t[y] = t[y] << 4 | (red ? 4 : 15);
            }
        }
        hw_tile(FRAME + k, t);
    }
    see_through(0, 0, 26, 39);
}

/* NAGI: ui/agi_text.c, cmd_text_screen() */
void text_screen(void) {
    bar(false);
    cursor_hide();
    text_mode = true;
    styles = 0;
    clear_cells(0, 0, 24, 39, st.text_bg & 15);
    row = col = 0;
}

/* NAGI: ui/agi_text.c, cmd_graphics() */
void graphics(void) {
    cursor_hide();
    hint_again();
    text_mode = false;
    styles = 0;
    see_through(0, 0, 24, 39);
    render();
    status_line();
    input_redraw();
}

u16 string_length(const char *s) {
    const char *p = s;
    while (*p) {
        p++;
    }
    return p - s;
}

static char *number(char *end, u16 v) {
    *end = 0;
    do {
        *--end = '0' + v % 10;
    } while (v /= 10);
    return end;
}

static u16 at_col, width, out_w, out_h;
static char *last_space, *limit;

static void new_line(void) {
    out_h++;
    if (at_col > out_w) {
        out_w = at_col;
    }
    at_col = 0;
}

static const char *digits(const char *s, u16 *n) {
    *n = 0;
    while (*s >= '0' && *s <= '9') {
        *n = *n * 10 + *s++ - '0';
    }
    return s;
}

static char newline_char = '\\';

/* NAGI: ui/msg.c, str_wordwrap() */
static char *expand(char *to, const char *s) {
    char num[12];
    u16 n, pad;
    if (!s) {
        return to;
    }
    while (*s && out_h < 25 && to < limit) {
        while (at_col < width && to < limit) {
            if (*s == newline_char) {
                s++;
                if (!*s) {
                    return to;
                }
                *to++ = *s++;
                at_col++;
                continue;
            }
            switch (*s) {
            case 0:
                return to;
            case 10:
                *to++ = *s++;
                new_line();
                last_space = 0;
                break;
            case ' ':
                last_space = to;
                *to++ = *s++;
                at_col++;
                break;
            case '%':
                s++;
                switch (*s++) {
                case 'g':
                    s = digits(s, &n);
                    to = expand(to, logic_text_of(0, n));
                    break;
                case 'm':
                    s = digits(s, &n);
                    to = expand(to, logic_text(n));
                    break;
                case 'o':
                    s = digits(s, &n);
                    to = expand(to, item_name(VAR[n & 255]));
                    break;
                case 's':
                    s = digits(s, &n);
                    if (n < STRINGS) {
                        to = expand(to, st.string[n]);
                    }
                    break;
                case 'w':
                    s = digits(s, &n);
                    if (n && n <= said_total) {
                        to = expand(to, said[n - 1]);
                    }
                    break;
                case 'v': {
                    s = digits(s, &n);
                    char *d = number(num + 11, VAR[n & 255]);
                    if (*s == '|') {
                        s = digits(s + 1, &pad);
                        while (num + 11 - d < (s16)pad && d > num) {
                            *--d = '0';
                        }
                    }
                    to = expand(to, d);
                    break;
                }
                }
                break;
            default:
                *to++ = *s++;
                at_col++;
            }
        }
        if (to >= limit) {
            return to;
        }
        if (!last_space) {
            *to++ = 10;
            new_line();
        } else {
            at_col -= to - last_space;
            new_line();
            *to = 0;
            char *d = last_space, *q = d;
            *d++ = 10;
            while (*q == ' ' || q == last_space) {
                q++;
            }
            while (*q) {
                *d++ = *q++;
                at_col++;
            }
            to = d;
            last_space = 0;
        }
    }
    return to;
}

#define TEXT 1000
static char text[TEXT + 40];

/* NAGI: ui/msg.c, str_wordwrap() */
char *format(char *to, const char *from, u16 w) {
    at_col = out_w = out_h = 0;
    width = w;
    last_space = 0;
    limit = to + TEXT;
    *expand(to, from) = 0;
    new_line();
    return to;
}

bool strings_equal(const char *a, const char *b) {
    while (*a && *a == *b) {
        a++, b++;
    }
    return *a == *b;
}

/* NAGI: ui/msg.c, cmd_close_window() */
void window_close(void) {
    if (window_open) {
        if (text_mode) {
            clear_cells(win_r0, win_c0, win_r1, win_c1, st.text_bg & 15);
        } else {
            see_through(win_r0, win_c0, win_r1, win_c1);
            if (!win_r0) {
                status_line();
            }
            if (win_r1 >= 22) {
                if (bar_on) {
                    bar(false);
                    bar(true);
                }
                input_redraw();
                hint_again();
            }
        }
    }
    window_open = dialogue = false;
}

static u16 edge(bool up, bool down, bool left, bool right) {
    return FRAME + (up ? left ? 4 : right ? 5 : 0 : down ? left ? 6 : right ? 7 : 1 : left ? 2 : 3);
}

static void draw_box(u8 r0, u8 c0, u8 r1, u8 c1) {
    win_r0 = r0;
    win_c0 = c0;
    win_r1 = r1;
    win_c1 = c1;
    for (u8 r = r0; r <= r1; r++) {
        for (u8 c = c0; c <= c1; c++) {
            bool up = r == r0, down = r == r1, left = c == c0, right = c == c1;
            if (up || down || left || right) {
                hw_cell(VRAM_A, r + 1, c, edge(up, down, left, right));
            } else {
                cell(r, c, ' ', 0, 15);
            }
        }
    }
}

static u8 text_row, text_col;

void text_mark(u8 line, char c) {
    cell(text_row + line, text_col, c, 0, 15);
}

s16 text_find(char c) {
    s16 n = 0;
    for (const char *p = text; *p; n++) {
        const char *q = p;
        while (*q == ' ') {
            q++;
        }
        if (q[0] == c && q[1] == '.') {
            return n;
        }
        while (*p && *p != 10) {
            p++;
        }
        if (*p) {
            p++;
        }
    }
    return -1;
}

void text_tile(u8 line, u8 c, u16 v) {
    hw_cell(VRAM_A, text_row + line + 1, text_col + c, v);
}

void text_ring(u8 line, u8 c, u8 h, u8 w, bool on) {
    u8 r0 = text_row + line, c0 = text_col + c, r1 = r0 + h - 1, c1 = c0 + w - 1;
    for (u8 r = r0; r <= r1; r++) {
        for (u8 k = c0; k <= c1; k++) {
            bool up = r == r0, down = r == r1, left = k == c0, right = k == c1;
            if (!(up || down || left || right)) {
                continue;
            }
            if (on) {
                hw_cell(VRAM_A, r + 1, k, edge(up, down, left, right));
            } else {
                cell(r, k, ' ', 0, 15);
            }
        }
    }
}

void text_write(u8 line, u8 c, const char *s, u8 n) {
    for (u8 i = 0; i < n; i++) {
        cell(text_row + line, text_col + c + i, *s ? *s++ : ' ', 0, 15);
    }
}

/* NAGI: ui/msg.c, message_box_draw() */
void message_open(const char *s, u8 w, bool fixed) {
    u8 fg = st.text_fg, bg = st.text_bg, r = row, c = col;
    if (window_open) {
        window_close();
    }
    if (want_width >= 0) {
        w = want_width;
    } else if (!w) {
        w = 30;
    }
    format(text, s, w);
    if (out_h > 20) {
        out_h = 20;
    }
    u16 cols = fixed ? w : out_w;
    s16 top = (want_row < 0 ? ((20 - out_h - 1) >> 1) + 1 : want_row) + st.row_min,
        left = want_col < 0 ? (40 - cols) / 2 : want_col;
    if (left < 1) {
        left = 1;
    }
    if (left + cols > 39) {
        left = 39 - cols;
    }
    if (left < 1) {
        left = 1;
    }
    if (top < 1) {
        top = 1;
    }
    if (top + out_h > 25) {
        top = 25 - out_h;
    }
    draw_box(top - 1, left - 1, top + out_h, left + cols > 39 ? 39 : left + cols);
    st.text_fg = 0;
    st.text_bg = 15;
    row = text_row = top;
    col = left_edge = text_col = left;
    for (const char *p = text; *p && row < top + out_h;) {
        if (*p == 10) {
            row++;
            col = left_edge;
            p++;
        } else {
            if (col <= left + cols) {
                cell(row, col, *p, 0, 15);
            }
            col++;
            p++;
        }
    }
    left_edge = 0;
    st.text_fg = fg;
    st.text_bg = bg;
    row = r;
    col = c;
    window_open = dialogue = true;
}

/* NAGI: ui/msg.c, message_box() */
bool message(const char *s) {
    bool yes = true;
    render();
    message_open(s, 0, false);
    if (flag_test(F_LEAVEWINDOW)) {
        flag_clear(F_LEAVEWINDOW);
        return true;
    }
    if (!VAR[V_WINDOWTIMER]) {
        yes = ask();
    } else {
        u16 t = hw_ticks, n = VAR[V_WINDOWTIMER] * 10;
        press_drop();
        while ((u16)(hw_ticks - t) < n && !(press() & (PAD_A | PAD_B | PAD_C | PAD_START))) {
            hw_wait();
        }
        press_drop();
        VAR[V_WINDOWTIMER] = 0;
    }
    window_close();
    return yes;
}

static void put_number(char *to, const char *a, u16 v, const char *b, u16 w) {
    char n[8];
    while (*a) {
        *to++ = *a++;
    }
    const char *p = number(n + 7, v);
    while (*p) {
        *to++ = *p++;
    }
    while (*b) {
        *to++ = *b++;
    }
    p = number(n + 7, w);
    while (*p) {
        *to++ = *p++;
    }
    *to = 0;
}

/* NAGI: ui/status.c, status_line_write() */
void status_line(void) {
    if (!st.status_on || text_mode) {
        return;
    }
    u8 fg = st.text_fg, bg = st.text_bg, r = row, c = col;
    char t[40];
    clear_cells(st.status_row, 0, st.status_row, 39, 15);
    st.text_fg = 0;
    st.text_bg = 15;
    put_number(t, "Score:", VAR[V_SCORE], " of ", VAR[V_MAXSCORE]);
    put_at(st.status_row, 1, t);
    put_at(st.status_row, 30, flag_test(F_SOUND) ? "Sound:on" : "Sound:off");
    st.text_fg = fg;
    st.text_bg = bg;
    row = r;
    col = c;
}

void cursor_show(void) {
    if (!cursor_on && st.cursor) {
        cursor_on = true;
        put_char(st.cursor);
    }
}

bool cursor_hide(void) {
    bool was = cursor_on;
    if (was) {
        cursor_on = false;
        put_char(8);
    }
    return was;
}

/* NAGI: ui/cmd_input.c, input_redraw() */
void input_redraw(void) {
    if (!st.input_on || text_mode || !typing_shown()) {
        return;
    }
    cursor_hide();
    clear_cells(st.input_row, 0, st.input_row, 39, st.text_bg ? 15 : 0);
    row = st.input_row;
    col = 0;
    put_text(format(text, st.string[0], 40));
    put_text(line);
    cursor_show();
}

/* NAGI: ui/cmd_input.c, input_poll() */
void input_char(char c) {
    u16 most = dialogue ? 36 : 40 - string_length(st.string[0]);
    if (st.cursor) {
        most--;
    }
    if (VAR[V_INPUTLEN] < most) {
        most = VAR[V_INPUTLEN];
    }
    if (most > 40) {
        most = 40;
    }
    if (c == 13) {
        if (typed) {
            memcpy(line_prev, line, sizeof line);
            parse(line);
            typed = 0;
            line[0] = 0;
            input_redraw();
        }
        return;
    }
    cursor_hide();
    if (c == 8) {
        if (typed) {
            line[--typed] = 0;
            put_char(8);
        }
    } else if (c >= 32 && typed < most) {
        line[typed++] = c;
        line[typed] = 0;
        put_char(c);
    }
    cursor_show();
}

/* NAGI: ui/cmd_input.c, cmd_cancel_line() */
void input_cancel(void) {
    while (typed) {
        input_char(8);
    }
}

/* NAGI: ui/cmd_input.c, input_echo() */
void input_echo(void) {
    if (st.input_on) {
        while (line_prev[typed]) {
            u16 t = typed;
            input_char(line_prev[typed]);
            if (typed == t) {
                break;
            }
        }
    }
}

/* NAGI: agi_string.c, string_edit() */
bool edit(char *s, u16 size, u16 shown) {
    u16 n = string_length(s);
    put_text(s);
    picker_keys = true;
    cursor_on = false;
    press_drop();
    if (shown < size) {
        size = shown;
    }
    for (;;) {
        cursor_show();
        u16 k = key_wait();
        cursor_hide();
        if (k == 13 || k == 27) {
            picker_keys = false;
            picker_close();
            return k == 13;
        }
        if (k == 8) {
            if (n) {
                s[--n] = 0;
                put_char(8);
            }
        } else if (k >= 32 && k < 127 && n + 1 < size) {
            s[n++] = k;
            s[n] = 0;
            put_char(k);
        }
    }
}

/* NAGI: ui/status.c, inventory() */
void inventory(void) {
    u8 fg = st.text_fg, bg = st.text_bg;
    u8 which[50];
    u16 n = 0, at = 0;
    cursor_hide();
    for (u16 i = 0; i < items && n < 50; i++) {
        if (item_room[i] == 255) {
            if (i == VAR[V_ITEM]) {
                at = n;
            }
            which[n++] = i;
        }
    }
    st.text_fg = 0;
    st.text_bg = 15;
    text_screen();
    for (press_drop();;) {
        st.text_fg = 0;
        st.text_bg = 15;
        put_at(0, 11, "You are carrying:");
        for (u16 i = 0; i < n; i++) {
            const char *s = item_name(which[i]);
            bool on = i == at && flag_test(F_SELECT);
            st.text_fg = on ? 15 : 0;
            st.text_bg = on ? 0 : 15;
            put_at(2 + i / 2, i & 1 ? 39 - string_length(s) : 1, s);
        }
        st.text_fg = 0;
        st.text_bg = 15;
        if (!n) {
            put_at(2, 16, "nothing");
        }
        put_at(24, 4,
               flag_test(F_SELECT)
                   ? keyed("A or B to choose, START to leave", "Enter to choose, Esc to leave")
                   : keyed("Press a button to go back", "Press Enter to go back"));
        Event e;
        do {
            hw_wait();
            e.data = press();
        } while (!e.data);
        if (!flag_test(F_SELECT)) {
            if (e.data & (PAD_A | PAD_B | PAD_C | PAD_START)) {
                break;
            }
            continue;
        }
        if (e.data & PAD_START) {
            VAR[V_ITEM] = 255;
            break;
        }
        if (e.data & (PAD_A | PAD_B | PAD_C)) {
            VAR[V_ITEM] = n ? which[at] : 255;
            break;
        }
        if (e.data & PAD_UP && at >= 2) {
            at -= 2;
        } else if (e.data & PAD_DOWN && at + 2 < n) {
            at += 2;
        } else if (e.data & PAD_LEFT && at) {
            at--;
        } else if (e.data & PAD_RIGHT && at + 1 < n) {
            at++;
        }
    }
    st.text_fg = fg;
    st.text_bg = bg;
    graphics();
}

#define MENUS 10
#define ITEMS 60

static struct {
    const char *name;
    u8 from, to;
} menu[MENUS];

static struct {
    const char *name;
    u8 ctrl, off;
} item[ITEMS];

static u16 menus, menu_items;
static bool ready;

void menu_reset(void) {
    menus = menu_items = 0;
    ready = false;
}

/* NAGI: ui/menu.c, cmd_set_menu() */
void menu_add(const char *s) {
    if (!ready && menus < MENUS) {
        menu[menus].name = s;
        menu[menus].from = menu[menus].to = menu_items;
        menus++;
    }
}

/* NAGI: ui/menu.c, cmd_set_menu_item() */
void menu_item(const char *s, u8 c) {
    if (!ready && menus && menu_items < ITEMS) {
        item[menu_items].name = s;
        item[menu_items].ctrl = c;
        item[menu_items++].off = 0;
        menu[menus - 1].to = menu_items;
    }
}

/* NAGI: ui/menu.c, cmd_submit_menu() */
void menu_done(void) {
    if (!ready && menus > 1 && menu_items < ITEMS) {
        u16 at = menu[menus - 2].to;
        for (u16 i = menu_items; i > at; i--) {
            item[i] = item[i - 1];
        }
        item[at].name = "Icons or Words";
        item[at].ctrl = CTRL_PLAY;
        item[at].off = 0;
        menu_items++;
        menu[menus - 2].to++;
        menu[menus - 1].from++;
        menu[menus - 1].to++;
    }
    ready = true;
}

/* NAGI: ui/menu.c, menu_item_set() */
void menu_enable(u8 c, bool on) {
    for (u16 i = 0; i < menu_items; i++) {
        if (item[i].ctrl == c) {
            item[i].off = !on;
        }
    }
}

/* NAGI: ui/menu.c, menu_enable_all() */
void menu_enable_all(void) {
    for (u16 i = 0; i < menu_items; i++) {
        item[i].off = 0;
    }
}

/* NAGI: ui/menu.c, menu_input() */
void menu_run(void) {
    static u8 m, k[MENUS];
    u8 x[MENUS], c = 1;
    bool open = false;
    if (!menus || text_mode) {
        return;
    }
    if (window_open) {
        window_close();
    }
    render();
    clear_cells(0, 0, 0, 39, 15);
    for (u16 i = 0; i < menus; i++) {
        x[i] = c;
        c += string_length(menu[i].name) + 1;
    }
    for (press_drop();;) {
        for (u16 i = 0; i < menus; i++) {
            const char *s = menu[i].name;
            for (u16 j = 0; s[j]; j++) {
                cell(0, x[i] + j, s[j], i == m ? 15 : 0, i == m ? 0 : 15);
            }
        }
        u16 from = menu[m].from, n = menu[m].to - from, w = 0;
        for (u16 i = 0; i < n; i++) {
            if (string_length(item[from + i].name) > w) {
                w = string_length(item[from + i].name);
            }
        }
        u8 left = x[m] + w > 38 ? 38 - w : x[m];
        if (k[m] >= n) {
            k[m] = 0;
        }
        if (!open) {
            if (left < 1) {
                left = 1;
            }
            draw_box(1, left - 1, n + 2, left + w);
            open = true;
        }
        for (u16 i = 0; i < n; i++) {
            const char *s = item[from + i].name;
            bool on = i == k[m];
            u8 fg = item[from + i].off ? 7 : 0;
            for (u16 j = 0; j < w; j++) {
                cell(2 + i, left + j, j < string_length(s) ? s[j] : ' ', on ? 15 : fg,
                     on ? fg : 15);
            }
        }
        u16 p;
        do {
            hw_wait();
            p = press();
        } while (!p);
        if (p & (PAD_LEFT | PAD_RIGHT)) {
            see_through(win_r0, win_c0, win_r1, win_c1);
            open = false;
            m = p & PAD_RIGHT ? (m + 1) % menus : (m + menus - 1) % menus;
        } else if (p & PAD_DOWN && n) {
            k[m] = (k[m] + 1) % n;
        } else if (p & PAD_UP && n) {
            k[m] = (k[m] + n - 1) % n;
        } else if (p & (PAD_A | PAD_C)) {
            if (n && !item[from + k[m]].off) {
                control[item[from + k[m]].ctrl] = 1;
                break;
            }
        } else if (p & (PAD_START | PAD_B)) {
            break;
        }
    }
    see_through(win_r0, win_c0, win_r1, win_c1);
    if (st.status_on) {
        status_line();
    } else {
        clear_cells(0, 0, 0, 39, 0);
    }
    window_open = dialogue = false;
}
