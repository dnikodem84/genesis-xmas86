/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 */
#include "agi.h"
#define TILE 1424
#define ATTR (1 << 13 | TILE)
#define BAR  23
#define HELD 2001
#define PAL3 (3 << 13)

typedef struct {
    u8 num, val, kind;
} When;

typedef struct {
    u8 x, y, w, h, obj, view, sx, sy;
    When when;
    u8 pad;
    u16 name, act[4], items;
} Spot;

typedef struct {
    When when;
    u8 near;
    u16 label, text;
} Act;

typedef struct {
    When when;
    u8 x, y, pad;
} Via;

typedef struct {
    When when;
    u8 text;
    u16 title, list;
} Ask;

enum {
    WALK,
    LOOK,
    HAND,
    TALK,
    ZIP,
    ITEM,
    MENU,
    BUTTONS
};

bool icons_on, pointing, bar_on;
static u8 icon = LOOK, thing;
static const Spot *under, *aim;
static bool told;
static u8 patience;
static volatile s16 px = 160, py = 100;
static volatile bool live;

static const u8 *base(void) {
    return game_part(D_SPOTS);
}

static const char *words_at(u16 at) {
    return (const char *)base() + at;
}

static u16 room_at(void) {
    return ((const u16 *)base())[VAR[V_ROOM]];
}

bool point_here(void) {
    u16 at = room_at();
    return icons_on && at && !(at & 1);
}

static bool asks_here(void) {
    return icons_on && !kb_used && !text_mode && room_at();
}

static bool active(void) {
    return pointing && st.input_on && !text_mode && !window_open && point_here();
}

static const u8 *picture(u8 i) {
    const u8 *p = game_part(D_ICONS) + BUTTONS * 130;
    return i && i <= *(const u16 *)p ? p + 2 + (i - 1) * 768 : 0;
}

static void load(u16 tile, u8 i, bool cut) {
    const u32 *p = (const u32 *)(picture(i) + (cut ? 384 : 0));
    for (u16 t = 0; t < 12; t++) {
        hw_tile(tile + t, p + t * 8);
    }
}

void point_tick(void) {
    static u8 held;
    if (!live || window_open || text_mode) {
        hw_sprite(0, 0, 0, 5);
        held = 0;
        return;
    }
    if (hw_held & 15) {
        s16 n = held < 6 ? 1 : held < 16 ? 2 : 4, x = px, y = py;
        if (held < 16) {
            held++;
        }
        if (hw_held & PAD_LEFT) {
            x -= n;
        }
        if (hw_held & PAD_RIGHT) {
            x += n;
        }
        if (hw_held & PAD_UP) {
            y -= n;
        }
        if (hw_held & PAD_DOWN) {
            y += n;
        }
        px = x < 0 ? 0 : x > 318 ? 318 : x;
        py = y < 0 ? 0 : y > 199 ? 199 : y;
    } else {
        held = 0;
    }
    s16 y = py + (st.row_min + 1) * 8;
    if (icon == ITEM && picture(thing)) {
        hw_sprite(px - 16, y - 12, 1 << 15 | PAL3 | HELD, 14);
        return;
    }
    const s8 *tip = (const s8 *)game_part(D_ICONS) + BUTTONS * 128 + icon * 2;
    hw_sprite(px - tip[0], y - tip[1], 1 << 15 | (ATTR + icon * 4), 5);
}

static u16 asked_into = 0xFFFF;

static bool holds(const When *w) {
    u8 v = VAR[w->num], room = item_room[w->num & 127];
    switch (w->kind) {
    case 0:
        return v == w->val;
    case 1:
        return v != w->val;
    case 2:
        return v < w->val;
    case 3:
        return v > w->val;
    case 4:
        return flag_test(w->num);
    case 5:
        return !flag_test(w->num);
    case 6:
        return room == 255;
    case 7:
        return room != 255;
    case 8:
        return room == VAR[V_ROOM];
    case 9:
        return room != VAR[V_ROOM];
    case 10:
        return asked_into == w->num;
    case 11:
        return asked_into == 256 + w->num;
    }
    return true;
}

static const Spot *find(void) {
    u16 at = room_at();
    s16 x = px >> 1, y = py;
    if (!at || at & 1 || y > 167) {
        return 0;
    }
    const u16 *p = (const u16 *)(base() + at);
    u16 n = *p++;
    for (const Spot *s = (const Spot *)p; n; n--, s++) {
        if (!holds(&s->when)) {
            continue;
        }
        if (s->obj == 255) {
            if (x >= s->x && x < s->x + s->w && y >= s->y && y < s->y + s->h) {
                return s;
            }
            continue;
        }
        const Object *o = &objs[s->obj];
        if (s->obj < objects && o->flags & O_DRAWN && o->cel &&
            (s->view == 255 || s->view == o->view) && x >= o->x && x < o->x + o->w && y <= o->y &&
            y > o->y - o->h) {
            return s;
        }
    }
    return 0;
}

static char *copy(char *d, const char *s, char *end) {
    while (*s && d < end) {
        *d++ = *s++;
    }
    *d = 0;
    return d;
}

static s16 button(void) {
    s16 y = py + (st.row_min + 1) * 8, x = px - 24;
    return y >= (BAR + 1) * 8 && y < (BAR + 3) * 8 && x >= 0 && x < BUTTONS * 40 && x % 40 < 32
               ? x / 40
               : -1;
}

static s16 over = -1;

static const char *first_label(void) {
    u16 at = under->act[HAND - LOOK];
    if (!at) {
        return 0;
    }
    const u16 *p = (const u16 *)(base() + at);
    u16 m = *p++;
    for (const Act *a = (const Act *)p; m; m--, a++) {
        if (holds(&a->when)) {
            const char *l = words_at(a->label);
            return *l ? l : 0;
        }
    }
    return 0;
}

static bool pronoun(const char *w, u16 n) {
    return n == 2 && w[0] == 'i' && w[1] == 't' ||
           n == 3 && w[0] == 'h' && (w[1] == 'i' && w[2] == 'm' || w[1] == 'e' && w[2] == 'r');
}

static char *with_name(char *d, const char *verb, const char *name, char *e) {
    bool named = false;
    while (*verb && d < e) {
        u16 n = 0;
        while (verb[n] && verb[n] != ' ') {
            n++;
        }
        if (!named && pronoun(verb, n)) {
            d = copy(d, name, e);
            if (n == 3 && verb[1] == 'e' && verb[3] == ' ') {
                d = copy(d, "'s", e);
            }
            named = true;
        } else {
            for (u16 i = 0; i < n && d < e; i++) {
                *d++ = verb[i];
            }
        }
        verb += n;
        while (*verb == ' ' && d < e) {
            *d++ = *verb++;
        }
    }
    static const char SELF[] = "yourself";
    u16 k = 0;
    while (SELF[k] && name[k] == SELF[k]) {
        k++;
    }
    if (!named && !(SELF[k] == 0 && name[k] == 0)) {
        d = copy(d, ": ", e);
        d = copy(d, name, e);
    }
    return d;
}

static void tell(void) {
    static const char *const DO[BUTTONS] = {"Walk",     "Look at ", "Hand: ", "Talk to ",
                                            "Zipper: ", "Use ",     "Menu"},
                             *const TO[BUTTONS] = {"Walk",   "Look",        "Hand", "Talk",
                                                   "Zipper", "Use a thing", "Menu"};
    char t[41], *d = t, *e = t + 40;
    *d++ = ' ';
    if (!pointing)
        ;
    else if (over >= 0) {
        d = copy(d, TO[over], e);
    } else {
        const char *verb = icon == HAND && under ? first_label() : 0;
        if (verb) {
            d = with_name(d, verb, words_at(under->name), e);
            *d = 0;
            put_line(BAR - 1, t);
            told = true;
            return;
        }
        d = copy(d, DO[icon], e);
        if (icon == ITEM) {
            d = copy(d, item_name(thing), e);
            d = copy(d, " on ", e);
        }
        d = copy(d, under ? words_at(under->name) : "...", e);
    }
    *d = 0;
    put_line(BAR - 1, t);
    told = true;
}

static void grounds(void) {
    for (u16 b = 0; b < BUTTONS; b++) {
        for (u16 i = 0; i < 8; i++) {
            hw_cell(VRAM_B, BAR + 1 + (i >> 2), 3 + b * 5 + (i & 3),
                    !bar_on ? 1535 : TILE + BUTTONS * 4 + (b == (pointing ? icon : WALK)));
        }
    }
    told = false;
}

void bar(bool on) {
    static bool made;
    if (on == bar_on) {
        return;
    }
    if (on && !made) {
        u32 t[8];
        made = true;
        for (u16 i = 0; i < BUTTONS * 4; i++) {
            hw_tile(TILE + i, (const u32 *)game_part(D_ICONS) + i * 8);
        }
        for (u16 k = 0; k < 2; k++) {
            for (u16 i = 0; i < 8; i++) {
                t[i] = k ? 0xEEEEEEEE : 0x88888888;
            }
            hw_tile(TILE + BUTTONS * 4 + k, t);
        }
    }
    bar_on = on;
    see_through(BAR - 1, 0, BAR + 1, 39);
    grounds();
    if (on) {
        for (u16 b = 0; b < BUTTONS; b++) {
            for (u16 i = 0; i < 4; i++) {
                hw_cell(VRAM_A, BAR + 1 + (i & 1), 4 + b * 5 + (i >> 1), ATTR + b * 4 + i);
            }
        }
        tell();
    } else if (st.input_on) {
        input_redraw();
    }
}

void point_again(void) {
    told = false;
}

static void turn_to(u8 n) {
    icon = n;
    grounds();
}

void point_off(void) {
    pointing = live = false;
    if (bar_on) {
        grounds();
        tell();
    }
}

void point_on(void) {
    if (icon == ITEM && item_room[thing] != 255) {
        icon = LOOK;
    }
    pointing = true;
    over = -1;
    under = find();
    grounds();
    tell();
}

#define GW 80
#define GH 84

enum {
    STAND = 0x40,
    PASS = 0x80,
    WAY = 7
};

static u8 way[GW * GH];
static bool walking;
static const char *errand;
static u8 stuck;
static s16 last_x, last_y;

static void ground(u8 bold) {
    bool lines = objs->flags & O_BLOCKIGNORE || bold == 2;
    u8 least = (lines ? 1 : bold ? 2 : 3) << 4;
    s16 w = objs->w;
    memset(way, 0, sizeof way);
    for (s16 y = st.horizon + 1; y < 168; y++) {
        u8 bit = y & 1 ? STAND : PASS;
        if (!(y & 1) && !y) {
            continue;
        }
        u8 *d = way + ((y & 1 ? y >> 1 : (y >> 1) - 1) + 1) * GW;
        const u8 *p = pic + y * 160 + 160;
        u16 run = 0;
        for (u16 i = GW; i; i--) {
            d--;
            if (*--p < least) {
                run = 0;
            } else {
                run++;
            }
            if (*--p < least) {
                run = 0;
            } else {
                run++;
            }
            if (run >= w) {
                *d |= bit;
            }
        }
        if (!bold) {
            for (const Object *c = objs + 1; c < objs + objects; c++) {
                if (c->y == y &&
                    (c->flags & (O_DRAWN | O_ANIMATE | O_OBJIGNORE)) == (O_DRAWN | O_ANIMATE)) {
                    for (s16 x = c->x - w < 0 ? 0 : c->x - w; x <= c->x + c->w && x < 160; x++) {
                        if (!(x & 1)) {
                            d[x >> 1] &= ~bit;
                        }
                    }
                }
            }
        }
    }
}

static u16 cell_of(s16 x, s16 y) {
    static const s8 NX[13] = {0, 0, -1, 1, 0, -1, 1, -1, 1, -2, 2, 0, 0},
                    NY[13] = {0, 1, 0, 0, -1, 1, 1, -1, -1, 0, 0, 2, -2};
    s16 cx = (x + 1) >> 1, cy = y >> 1;
    for (u8 i = 0; i < 13; i++) {
        s16 a = cx + NX[i], b = cy + NY[i];
        if (a >= 0 && a < GW && b >= 0 && b < GH && way[b * GW + a] & WAY) {
            return b * GW + a;
        }
    }
    return cy * GW + cx;
}

static const s8 GX[5] = {0, 0, 1, 0, -1}, GY[5] = {0, -1, 0, 1, 0};

static bool find_way(s16 x, s16 y) {
    static u16 q[512];
    static const s16 BACK[5] = {0, GW, -1, -GW, 1};
    if (x < 0 || x > 158 || y < 1 || y > 167) {
        return false;
    }
    for (u8 bold = 0; bold < 3; bold++) {
        ground(bold);
        u16 in = 0, out = 0, n = (y >> 1) * GW + (x >> 1),
            me = (objs->y >> 1) * GW + ((objs->x + 1) >> 1);
        if (!(way[n] & STAND)) {
            continue;
        }
        way[n] |= 5;
        q[in++] = n;
        bool last = false;
        u16 more = 0;
        while (in != out && (!last || more--)) {
            n = q[out];
            out = (out + 1) & 511;
            u16 col = n % GW;
            if (n == me) {
                last = true;
                more = 40;
            }
            for (u8 d = 1; d < 5; d++) {
                s16 m = n + BACK[d];
                if (m < 0 || m >= GW * GH || (d == 2 && !col) || (d == 4 && col == GW - 1)) {
                    continue;
                }
                u8 v = way[m];
                if ((v & WAY) || !(v & STAND)) {
                    continue;
                }
                if (d == 1 ? !(way[n] & PASS) : d == 3 ? !(v & PASS) : false) {
                    continue;
                }
                way[m] = v | d;
                q[in] = m;
                in = (in + 1) & 511;
                if (in == out) {
                    return false;
                }
            }
        }
        if (way[cell_of(objs->x, objs->y)] & WAY) {
            return true;
        }
    }
    return false;
}

static const Ask *asks(u16 *n) {
    const u16 *p = (const u16 *)(base() + (room_at() & ~1));
    p = (const u16 *)((const Spot *)(p + 1) + *p);
    *n = *p++;
    return (const Ask *)p;
}

static s16 was_at;
static u8 after;
static bool leg, through;
static u8 onward;

static bool set_off(void) {
    if (!aim) {
        return false;
    }
    u16 n;
    const Ask *k = asks(&n);
    const Via *via = (const Via *)(k + n);
    if (via->x && holds(&via->when)) {
        if (!find_way(via->x, via->y)) {
            return false;
        }
        walking = leg = true;
        stuck = 0;
        last_x = -1;
        return true;
    }
    leg = false;
    if (aim->sx) {
        if (!find_way(aim->sx, aim->sy)) {
            return false;
        }
    } else {
        if (aim->obj == 255 || !aim->obj) {
            return false;
        }
        const Object *o = &objs[aim->obj];
        s16 w = objs->w;
        was_at = o->x;
        bool left = objs->x < o->x;
        if (!find_way(left ? o->x - w - 1 : o->x + o->w + 2, o->y) &&
            !find_way(left ? o->x + o->w + 2 : o->x - w - 1, o->y) && !find_way(o->x, o->y + 6)) {
            return false;
        }
    }
    walking = true;
    stuck = 0;
    last_x = -1;
    return true;
}

bool point_far(u8 flag) {
    return errand && !walking && flag == *(const u16 *)base() && set_off();
}

static void walk_end(void) {
    walking = false;
    errand = 0;
    VAR[V_DIR] = 0;
}

void point_stop(void) {
    through = false;
    if (walking) {
        walk_end();
    }
}

void point_walk(void) {
    if (!walking) {
        if (errand && !--patience) {
            errand = 0;
        }
        return;
    }
    if (!st.ego_control || !st.input_on || text_mode || !point_here()) {
        walking = false;
        errand = 0;
        return;
    }
    s16 x = objs->x, y = objs->y;
    u16 n = cell_of(x, y);
    u8 d = way[n] & WAY;
    if (x == last_x && y == last_y) {
        if (++stuck > 20) {
            walk_end();
            flag_set(*(const u16 *)base());
            return;
        }
    } else {
        stuck = 0;
    }
    last_x = x;
    last_y = y;
    s16 dx = n % GW * 2 - x, dy = n / GW * 2 + 1 - y, s = objs->step_size;
    if (d == 5 && !leg && !aim->sx && after) {
        s16 far = objs[aim->obj].x - was_at;
        if (far > 4 || far < -4) {
            after--;
            if (set_off()) {
                return;
            }
        }
    }
    if (d == 5 && leg) {
        u16 k;
        const Ask *a = asks(&k);
        VAR[V_DIR] = 5;
        if (!holds(&((const Via *)(a + k))->when) && !set_off()) {
            walk_end();
        }
        return;
    }
    if (dx > -s && dx < s && dy > -s && dy < s) {
        if (d == 5 || !d) {
            const char *t = errand;
            walk_end();
            if (d == 5 && onward) {
                VAR[V_DIR] = onward;
                through = true;
            } else if (d) {
                say(t);
            }
            return;
        }
        dx = GX[d] * 2;
        dy = GY[d] * 2;
    } else if (d && d < 5 && dx > -2 && dx < 2 && dy > -2 && dy < 2 &&
               (GX[d] ? dy > -s && dy < s : dx > -s && dx < s)) {
        dx = GX[d] * 2;
        dy = GY[d] * 2;
    }
    static const u8 to[9] = {8, 1, 2, 7, 0, 3, 6, 5, 4};
    VAR[V_DIR] = to[(dy <= -s ? 0 : dy >= s ? 6 : 3) + (dx <= -s ? 0 : dx >= s ? 2 : 1)];
}

static s16 choose(const char *title, const char *const *of, u16 n) {
    char t[600], *d = copy(t, title, t + 60);
    u16 at = 0;
    *d++ = 10;
    *d++ = 10;
    for (u16 i = 0; i < n; i++) {
        *d++ = ' ';
        *d++ = ' ';
        d = copy(d, of[i], d + 26);
        *d++ = 10;
    }
    *d = 0;
    message_open(t, 28, true);
    for (;;) {
        text_mark(2 + at, '>');
        u16 b;
        do {
            hw_wait();
            b = press();
        } while (!b);
        text_mark(2 + at, ' ');
        if (b & PAD_UP) {
            at = at ? at - 1 : n - 1;
        } else if (b & PAD_DOWN) {
            at = at + 1 < n ? at + 1 : 0;
        } else if (b & (PAD_A | PAD_C)) {
            window_close();
            return at;
        } else if (b & (PAD_B | PAD_START)) {
            window_close();
            return -1;
        }
    }
}

static u16 slot(u16 k) {
    return k < 10 ? 1664 + k * 12 : k < 16 ? 1454 + (k - 10) * 12 : 1953 + (k - 16) * 12;
}

static volatile bool grid_on;
static u8 grid_at;

static s16 grid(const u8 *which, u16 n) {
    u16 down = (n + 5) / 6, across = (n + down - 1) / down, w = across * 5 + 1, name = 2 + down * 4;
    if (w < 26) {
        w = 26;
    }
    u16 left = (w - across * 5 - 1) / 2;
    char t[48], *d = copy(t, "What do you want to use?", t + 30);
    for (u16 i = 0; i < name; i++) {
        *d++ = 10;
    }
    *d = 0;
    message_open(t, w, true);
    grid_at = 0;
    for (u16 k = 0; k < n; k++) {
        if (which[k] == thing) {
            grid_at = k;
        }
        load(slot(k), which[k], false);
        for (u16 i = 0; i < 12; i++) {
            text_tile(2 + k / across * 4 + i % 3, left + k % across * 5 + 1 + i / 3,
                      PAL3 | (slot(k) + i));
        }
    }
    grid_on = true;
    for (;;) {
        u16 r = 1 + grid_at / across * 4, c = left + grid_at % across * 5;
        const char *s = item_name(which[grid_at]);
        u16 m = (w - string_length(s)) / 2;
        text_write(name, 0, "", m);
        text_write(name, m, s, w - m);
        text_ring(r, c, 5, 6, true);
        u16 b;
        do {
            hw_wait();
            b = press();
        } while (!b);
        text_ring(r, c, 5, 6, false);
        if (b & PAD_LEFT) {
            grid_at = grid_at ? grid_at - 1 : n - 1;
        } else if (b & PAD_RIGHT) {
            grid_at = grid_at + 1 < n ? grid_at + 1 : 0;
        } else if (b & PAD_UP) {
            if (grid_at >= across) {
                grid_at -= across;
            } else {
                grid_at += (down - 1) * across;
                if (grid_at >= n) {
                    grid_at -= across;
                }
            }
        } else if (b & PAD_DOWN) {
            grid_at = grid_at + across < n ? grid_at + across : grid_at % across;
        } else if (b & (PAD_A | PAD_C | PAD_B | PAD_START)) {
            grid_on = false;
            window_close();
            return b & (PAD_A | PAD_C) ? grid_at : -1;
        }
    }
}

static void take(void) {
    const char *of[20];
    u8 which[20];
    u16 n = 0;
    for (u16 i = 1; i < items && n < 20; i++) {
        if (item_room[i] == 255) {
            of[n] = item_name(i);
            which[n++] = i;
        }
    }
    s16 k = !n                       ? -1
            : picture(1) && !kb_used ? grid(which, n)
                                     : choose("What do you want to use?", of, n < 18 ? n : 18);
    if (k >= 0) {
        thing = which[k];
        if (picture(thing)) {
            load(HELD, thing, true);
        }
    }
    turn_to(k < 0 ? LOOK : ITEM);
}

static const Ask *asked_last;

void point_room(void) {
    if (through || walking) {
        VAR[V_DIR] = objs->dir = 0;
    }
    through = false;
    asked_last = 0;
    walking = false;
    errand = 0;
    point_off();
}

static const Ask *ask_of(u8 kind) {
    u16 n;
    const Ask *a = asks(&n);
    for (; n; n--, a++) {
        if (a->text == kind && holds(&a->when)) {
            return a;
        }
    }
    return 0;
}

static u16 choices(const Ask *a, const char **of, const Act **todo) {
    const u16 *p = (const u16 *)(base() + a->list);
    u16 m = *p++, n = 0;
    for (const Act *c = (const Act *)p; m && n < 12; m--, c++) {
        if (holds(&c->when)) {
            of[n] = words_at(c->label);
            todo[n++] = c;
        }
    }
    return n;
}

bool point_ask(char *to, u16 size, u16 into, bool menu) {
    if (!asks_here()) {
        return false;
    }
    asked_into = into;
    const Ask *a = ask_of(menu ? 2 : to != 0);
    asked_into = 0xFFFF;
    if (!a) {
        if (!to && !menu) {
            asked_last = 0;
        }
        return false;
    }
    if (!to && !menu) {
        if (a == asked_last) {
            return false;
        }
        asked_last = a;
    }
    const char *of[12];
    const Act *todo[12];
    asked_into = into;
    u16 n = choices(a, of, todo);
    asked_into = 0xFFFF;
    s16 k = n ? choose(words_at(a->title), of, n) : -1;
    if (k < 0) {
        return menu;
    }
    const char *t = words_at(todo[k]->text);
    if (!to) {
        say(t);
        return true;
    }
    if (*t == '~') {
        return false;
    }
    for (u16 i = 1; i < size && *t; i++) {
        *to++ = *t++;
    }
    *to = 0;
    return true;
}

static volatile u8 marking;

bool point_key(void) {
    if (!asks_here()) {
        return false;
    }
    const Ask *a = ask_of(3);
    const char *of[12];
    const Act *todo[12];
    s8 line[12];
    u16 n = a ? choices(a, of, todo) : 0, shown = 0, at = 0;
    if (!n) {
        return false;
    }
    for (u16 i = 0; i < n; i++) {
        const char *t = words_at(todo[i]->text);
        line[i] = window_open && *t != '~' ? text_find(*t) : -1;
        shown += line[i] >= 0;
    }
    if (shown && shown + 1 >= n) {
        n = shown;
        press_drop();
        marking = 1;
        for (;;) {
            text_mark(line[at], '>');
            u16 b;
            do {
                hw_wait();
                b = press();
            } while (!b);
            text_mark(line[at], ' ');
            if (b & PAD_UP) {
                at = at ? at - 1 : n - 1;
            } else if (b & PAD_DOWN) {
                at = at + 1 < n ? at + 1 : 0;
            } else if (b & (PAD_A | PAD_C | PAD_B | PAD_START)) {
                marking = 0;
                if (b & (PAD_B | PAD_START)) {
                    return false;
                }
                break;
            }
        }
    } else {
        s16 k = choose(words_at(a->title), of, n);
        if (k < 0) {
            return false;
        }
        at = k;
    }
    const char *t = words_at(todo[at]->text);
    if (*t == '~') {
        return false;
    }
    key_put(*t);
    return true;
}

static void next(void) {
    if (icon == ZIP) {
        take();
    } else {
        turn_to(icon == ITEM ? LOOK : icon + 1);
    }
}

static void act(void) {
    if (!under) {
        return;
    }
    u16 at =
        icon == ITEM ? ((const u16 *)(base() + under->items))[thing & 31] : under->act[icon - LOOK];
    const char *of[12];
    const Act *todo[12];
    u16 n = 0;
    if (!at) {
        return;
    }
    const u16 *p = (const u16 *)(base() + at);
    u16 m = *p++;
    for (const Act *a = (const Act *)p; m && n < 12; m--, a++) {
        if (holds(&a->when)) {
            of[n] = words_at(a->label);
            todo[n++] = a;
        }
    }
    if (!n) {
        return;
    }
    s16 k = n == 1 ? 0 : choose(words_at(under->name), of, n);
    if (k >= 0) {
        aim = under;
        after = 4;
        onward = todo[k]->near > 250 && todo[k]->near < 255 ? (todo[k]->near - 251) * 2 + 1 : 0;
        errand = words_at(todo[k]->text);
        patience = 6;
        if (!todo[k]->near || flag_test(todo[k]->near) || !set_off()) {
            say(errand);
        }
    }
    told = false;
}

bool point_event(u16 p) {
    if (st.input_on && !window_open && point_ask(0, 0, 0xFFFF, false)) {
        return true;
    }
    live = active();
    if (!live) {
        if (pointing && !point_here()) {
            point_off();
        }
        return false;
    }
    if (icon == ITEM && item_room[thing] != 255) {
        turn_to(LOOK);
    }
    const Spot *was = under;
    s16 b = over;
    under = find();
    over = button();
    if (!told || under != was || over != b) {
        tell();
    }
    if (walking && p & (PAD_A | PAD_B)) {
        walk_end();
    }
    if (p & PAD_A && over >= 0) {
        if (over == WALK) {
            point_off();
        } else if (over == ITEM) {
            take();
        } else if (over == MENU) {
            key_put(27);
        } else {
            turn_to(over);
        }
    } else if (p & PAD_A) {
        act();
    } else if (p & PAD_B) {
        point_off();
    } else if (p & PAD_C) {
        next();
    } else if (p & (PAD_X | PAD_Y | PAD_Z)) {
        take();
    } else if (p & PAD_START) {
        return false;
    }
    live = active();
    return true;
}

void point_choose(bool must) {
    static const char *const OF[2] = {"Icons: point at things", "Words: pick or type them"};
    s16 k;
    do {
        k = choose("How do you want to play?", OF, 2);
    } while (must && k < 0);
    if (k >= 0) {
        icons_on = !k;
    }
    point_off();
    text_mode = false;
}
