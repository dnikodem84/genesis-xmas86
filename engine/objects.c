/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 * Derived from NAGI, Copyright (c) 2001-2017 Nick Sonneveld, Gareth McMullin,
 * Ritchie Swann. See LICENSE.
 */
#include "agi.h"
#define W 160
#define H 168
u8 pic[W * H];
bool pic_visible;
Object objs[OBJECTS];
u16 objects;
static u8 dirty[21][40];
static bool dirty_row[21];

static struct {
    const u8 *cel;
    s16 x, y, w, h;
    u8 pri, loop, on;
} shown[OBJECTS + 1];

static Object extra;
static u8 strip[W * 8];
static bool ego_seen;
static u8 pri_at[H];
static const s8 DX[9] = {0, 0, 1, 1, 1, 0, -1, -1, -1}, DY[9] = {0, -1, -1, 0, 1, 1, 1, 0, -1};

void pic_draw(u8 n) {
    const u8 *p = resource(D_PIC, n);
    u8 *d = pic, *end = pic + sizeof pic;
    if (!p) {
        fail("no picture", n);
    }
    while (d < end) {
        u8 t = *p++;
        u16 k = t & 63;
        if (t < 0x40) {
            do {
                *d++ = *p++;
            } while (k--);
        } else if (t < 0x80) {
            u8 v = *p++;
            do {
                *d++ = v;
            } while (k--);
        } else {
            if (t >= 0xC0) {
                k = k << 8 | *p++;
            }
            k++;
            if ((u32)d & 1) {
                *d = d[-W];
                d++;
                k--;
            }
            for (u16 n = k >> 2; n; n--) {
                *(u32 *)d = *(u32 *)(d - W);
                d += 4;
            }
            for (k &= 3; k; k--) {
                *d = d[-W];
                d++;
            }
        }
    }
    pic_visible = false;
}

void pic_over(u8 n) {
    const u8 *p = ((const u32 *)game_data)[D_OVERLAY] ? resource(D_OVERLAY, n) : 0;
    u8 *d = pic;
    if (!p) {
        return;
    }
    for (;;) {
        d += *(const u16 *)p;
        u16 k = *(const u16 *)(p + 2);
        if (!k) {
            break;
        }
        u8 m = p[4], o = ~m;
        bool one = p[5];
        p += 6;
        if (one) {
            u8 v = *p & m;
            p += 2;
            if (m == 0xFF) {
                memset(d, v, k);
                d += k;
            } else {
                for (; k; k--, d++) {
                    *d = (*d & o) | v;
                }
            }
            continue;
        }
        const u8 *q = p;
        p += (k + 1) & ~1;
        if (m == 0xFF) {
            for (; k; k--) {
                *d++ = *q++;
            }
        } else {
            for (; k; k--, d++) {
                *d = (*d & o) | (*q++ & m);
            }
        }
    }
}

static void mark(s16 x, s16 y, s16 w, s16 h) {
    s16 x1 = x + w - 1, y0 = y - h + 1;
    if (x < 0) {
        x = 0;
    }
    if (x1 > W - 1) {
        x1 = W - 1;
    }
    if (y0 < 0) {
        y0 = 0;
    }
    if (y > H - 1) {
        y = H - 1;
    }
    if (x > x1 || y0 > y) {
        return;
    }
    u16 c0 = x >> 2, c1 = x1 >> 2;
    for (u16 r = y0 >> 3; r <= y >> 3; r++) {
        dirty_row[r] = true;
        for (u16 c = c0; c <= c1; c++) {
            dirty[r][c] = 1;
        }
    }
}

void pic_show(void) {
    mark(0, H - 1, W, H);
    pic_visible = true;
    see_through(st.row_min, 0, st.row_min + 20, 39);
    render();
}

/* NAGI: view/obj_blit.c, obj_blit() */
static bool draw_run(u8 *dst, const u8 *bg, s16 a, s16 b, u8 pri, u8 colour) {
    u8 v = pri << 4 | colour, most = pri << 4 | 15;
    bool seen = false;
    for (dst += a, bg += a; a <= b; a++, dst++, bg++) {
        u8 q = *dst;
        if (q > most) {
            continue;
        }
        if (q < 0x30) {
            const u8 *p = bg;
            u8 c = 0;
            while ((p += W) < pic + W * H) {
                if ((c = *p) >= 0x30) {
                    break;
                }
            }
            if (c > most && c >= 0x30) {
                continue;
            }
        }
        *dst = v;
        seen = true;
    }
    return seen;
}

static const u8 *rows_on(const u8 *p, u16 n) {
    while (n) {
        if (!*p++) {
            n--;
        }
    }
    return p;
}

/* NAGI: view/obj_blit.c, obj_blit() */
static const u8 *cel_row(const Object *o, const u8 *p, u8 *dst, const u8 *bg, s16 left, s16 right,
                         bool *seen) {
    u8 clear = o->cel[2] & 15, t;
    bool mirror = o->cel[2] & 0x80 && (o->cel[2] >> 4 & 7) != o->loop;
    s16 x = mirror ? o->x + o->w - 1 : o->x;
    while ((t = *p++)) {
        s16 n = t & 15, a, b;
        if (mirror) {
            b = x;
            a = x - n + 1;
            x -= n;
        } else {
            a = x;
            b = x + n - 1;
            x += n;
        }
        if (t >> 4 == clear) {
            continue;
        }
        if (a < left) {
            a = left;
        }
        if (b > right) {
            b = right;
        }
        if (a <= b && draw_run(dst, bg, a, b, o->pri, t >> 4)) {
            *seen = true;
        }
    }
    return p;
}

/* NAGI: view/obj_update.c, obj_updated() */
static bool is_updated(const Object *o) {
    return (o->flags & (O_DRAWN | O_UPDATE | O_ANIMATE)) == (O_DRAWN | O_UPDATE | O_ANIMATE);
}

/* NAGI: view/obj_update.c, obj_static() */
static bool is_static(const Object *o) {
    return (o->flags & (O_DRAWN | O_UPDATE | O_ANIMATE)) == (O_DRAWN | O_ANIMATE);
}

/* NAGI: view/obj_base.c, blitlist_build() */
static u16 sort_objects(Object **list, u16 n, bool (*which)(const Object *)) {
    s16 key[OBJECTS];
    u16 from = n;
    for (Object *o = objs; o < objs + objects; o++) {
        if (which(o)) {
            s16 k = o->flags & O_PRIFIXED ? (o->pri - 5) * 12 + 48 : o->y;
            u16 i = n++;
            for (; i > from && key[i - from - 1] > k; i--) {
                list[i] = list[i - 1];
                key[i - from] = key[i - from - 1];
            }
            list[i] = o;
            key[i - from] = k;
        }
    }
    return n;
}

#define D16                                                                                        \
    0, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF
static const u8 DOUBLE[256] = {D16, D16, D16, D16, D16, D16, D16, D16,
                               D16, D16, D16, D16, D16, D16, D16, D16};

void render(void) {
    static Object *list[OBJECTS + 1];
    static const u8 *at[OBJECTS + 1];
    static s16 next[OBJECTS + 1];
    bool ego = false;
    if (!pic_visible) {
        return;
    }
    for (u16 i = 0; i <= objects; i++) {
        Object *o = i < objects ? &objs[i] : &extra;
        bool on = i < objects ? is_updated(o) || is_static(o) : o->flags;
        if (on == shown[i].on &&
            (!on || (o->cel == shown[i].cel && o->x == shown[i].x && o->y == shown[i].y &&
                     o->pri == shown[i].pri && o->loop == shown[i].loop))) {
            continue;
        }
        if (shown[i].on) {
            mark(shown[i].x, shown[i].y, shown[i].w, shown[i].h);
        }
        if ((shown[i].on = on)) {
            mark(o->x, o->y, o->w, o->h);
            shown[i].cel = o->cel;
            shown[i].x = o->x;
            shown[i].y = o->y;
            shown[i].w = o->w;
            shown[i].h = o->h;
            shown[i].pri = o->pri;
            shown[i].loop = o->loop;
            if (!i) {
                ego = true;
            }
        }
    }
    u16 n = sort_objects(list, 0, is_static);
    n = sort_objects(list, n, is_updated);
    if (extra.flags) {
        list[n++] = &extra;
    }
    for (u16 i = 0; i < n; i++) {
        at[i] = list[i]->cel + 3;
        next[i] = list[i]->y - list[i]->h + 1;
    }
    ego_seen = false;
    for (u16 r = 0; r < 21; r++) {
        if (dirty_row[r]) {
            u16 c0 = 0, c1 = 39, y = r * 8;
            u8 *d = dirty[r];
            while (!d[c0]) {
                c0++;
            }
            while (!d[c1]) {
                c1--;
            }
            s16 left = c0 * 4, right = c1 * 4 + 3;
            u16 w = right - left + 1;
            const u8 *bg = pic + y * W;
            if (w == W) {
                memcpy(strip, bg, W * 8);
            } else {
                for (u16 k = 0; k < 8; k++) {
                    memcpy(strip + k * W + left, bg + k * W + left, w);
                }
            }
            for (u16 i = 0; i < n; i++) {
                const Object *o = list[i];
                s16 top = next[i], end = o->y;
                if (top > (s16)y + 7 || end < (s16)y) {
                    continue;
                }
                if (top < (s16)y) {
                    at[i] = rows_on(at[i], y - top);
                    top = y;
                }
                if (end > (s16)y + 7) {
                    end = y + 7;
                }
                bool seen = false;
                if (o->x > right || o->x + o->w <= left) {
                    at[i] = rows_on(at[i], end - top + 1);
                    top = end + 1;
                }
                for (; top <= end; top++) {
                    at[i] =
                        cel_row(o, at[i], strip + (top - y) * W, pic + top * W, left, right, &seen);
                }
                next[i] = top;
                if (o == objs && seen) {
                    ego_seen = true;
                }
            }
            for (u16 c = c0; c <= c1;) {
                if (!d[c]) {
                    c++;
                    continue;
                }
                u16 k = 0;
                while (c + k <= c1 && d[c + k]) {
                    d[c + k++] = 0;
                }
                u8 *q = (u8 *)hw_queue(r * 40 + c, k);
                for (; k; k--, c++) {
                    const u8 *p = strip + c * 4;
                    for (u16 j = 8; j; j--, p += W - 4) {
                        *q++ = DOUBLE[*p++];
                        *q++ = DOUBLE[*p++];
                        *q++ = DOUBLE[*p++];
                        *q++ = DOUBLE[*p++];
                    }
                }
            }
            dirty_row[r] = false;
        }
    }
    if (ego) {
        if (ego_seen) {
            flag_clear(F_EGOHIDDEN);
        } else {
            flag_set(F_EGOHIDDEN);
        }
    }
}

/* NAGI: obj_show.c, obj_show() */
void view_show(u8 n, bool on) {
    if (on) {
        extra.loop = extra.frame = 0;
        set_view(&extra, n);
        extra.x = (159 - extra.w) / 2;
        extra.y = 167;
        extra.pri = 15;
        extra.flags = O_DRAWN | O_PRIFIXED;
        extra.num = 255;
    } else {
        extra.flags = 0;
    }
    render();
}

static void frame_data(Object *o, u8 n) {
    o->frame = n;
    o->cel = o->loop_data + LE(o->loop_data + 1 + n * 2);
    o->w = o->cel[0];
    o->h = o->cel[1];
}

/* NAGI: view/view_base.c, obj_cel_set() */
void set_frame(Object *o, u8 n) {
    if (!o->view_data) {
        fail("no view for object", o->num);
    }
    if (n >= o->frames) {
        fail("no such cel in view", o->view);
    }
    frame_data(o, n);
    if (o->x + o->w > W) {
        o->flags |= O_REPOS;
        o->x = W - o->w;
    }
    if (o->y - o->h < -1) {
        o->flags |= O_REPOS;
        o->y = o->h - 1;
        if (o->y <= (s16)st.horizon && !(o->flags & O_HORIZONIGNORE)) {
            o->y = st.horizon + 1;
        }
    }
}

/* NAGI: view/view_base.c, obj_loop_set() */
void set_loop(Object *o, u8 n) {
    if (!o->view_data) {
        fail("no view for object", o->num);
    }
    if (n >= o->loops) {
        n = o->loops - 1;
    }
    o->loop = n;
    o->loop_data = o->view_data + LE(o->view_data + 5 + n * 2);
    o->frames = o->loop_data[0];
    if (o->frame >= o->frames) {
        o->frame = 0;
    }
    set_frame(o, o->frame);
}

/* NAGI: view/view_base.c, obj_view_set() */
void set_view(Object *o, u8 n) {
    const u8 *v = resource(D_VIEW, n);
    if (!v) {
        fail("no view", n);
    }
    o->view_data = v;
    o->view = n;
    o->loops = v[2];
    set_loop(o, o->loop >= o->loops ? 0 : o->loop);
}

/* NAGI: view/obj_proximity.c, obj_chk_contact() */
static bool touches(const Object *o) {
    if (o->flags & O_OBJIGNORE) {
        return false;
    }
    for (const Object *c = objs; c < objs + objects; c++) {
        if ((c->flags & (O_DRAWN | O_ANIMATE)) != (O_DRAWN | O_ANIMATE) || c->flags & O_OBJIGNORE ||
            c->num == o->num || o->x + o->w < c->x || c->x + c->w < o->x) {
            continue;
        }
        if (o->y == c->y || (o->y > c->y && o->y_prev < c->y_prev) ||
            (o->y < c->y && o->y_prev > c->y_prev)) {
            return true;
        }
    }
    return false;
}

/* NAGI: view/obj_picbuff.c, obj_chk_control() */
static bool check_control(Object *o) {
    bool ok = true, water = false, signal = false;
    if (!(o->flags & O_PRIFIXED)) {
        o->pri = pri_at[o->y];
    }
    if (o->pri != 15) {
        const u8 *p = pic + o->y * W + o->x;
        water = true;
        for (u16 n = o->w; n; n--) {
            u8 v = *p++ >> 4;
            if (v == 0) {
                ok = false;
                break;
            }
            if (v != 3) {
                water = false;
                if (v == 1) {
                    if (!(o->flags & O_BLOCKIGNORE)) {
                        ok = false;
                        break;
                    }
                } else if (v == 2) {
                    signal = true;
                }
            }
        }
        if (ok) {
            if (!water) {
                if (o->flags & O_WATER) {
                    ok = false;
                }
            } else if (o->flags & O_LAND) {
                ok = false;
            }
        }
    }
    if (!o->num) {
        if (signal) {
            flag_set(F_EGOSIGNAL);
        } else {
            flag_clear(F_EGOSIGNAL);
        }
        if (water) {
            flag_set(F_EGOWATER);
        } else {
            flag_clear(F_EGOWATER);
        }
    }
    return ok;
}

/* NAGI: view/obj_picbuff.c, obj_chk_walk_area() */
static bool in_walk_area(const Object *o) {
    return o->x >= 0 && o->x + o->w <= W && o->y - o->h >= -1 && o->y < H &&
           (o->flags & O_HORIZONIGNORE || o->y > (s16)st.horizon);
}

/* NAGI: view/obj_picbuff.c, obj_pos_shuffle() */
void shuffle(Object *o) {
    u16 dir = 0, count = 1, size = 1;
    if (o->y <= (s16)st.horizon && !(o->flags & O_HORIZONIGNORE)) {
        o->y = st.horizon + 1;
    }
    for (u16 tries = 0; !in_walk_area(o) || touches(o) || !check_control(o);) {
        if (++tries > 30000) {
            return;
        }
        switch (dir) {
        case 0:
            o->x--;
            break;
        case 1:
            o->y++;
            break;
        case 2:
            o->x++;
            break;
        default:
            o->y--;
        }
        if (!--count) {
            dir = (dir + 1) & 3;
            if (!(dir & 1)) {
                size++;
            }
            count = size;
        }
    }
}

/* NAGI: view/obj_block.c, block_chk_pos() */
u16 block_at(s16 x, s16 y) {
    return (s16)st.block_x1 < x && (s16)st.block_x2 > x && (s16)st.block_y1 < y &&
           (s16)st.block_y2 > y;
}

/* NAGI: view/obj_motion.c, move16ed() */
static u8 direction_to(s16 dx, s16 dy, s16 step) {
    static const u8 way[9] = {8, 1, 2, 7, 0, 3, 6, 5, 4};
    return way[(dy <= -step ? 0 : dy >= step ? 6 : 3) + (dx <= -step ? 0 : dx >= step ? 2 : 1)];
}

/* NAGI: view/obj_motion.c, obj_move_stop() */
static void move_stop(Object *o) {
    o->step_size = o->move_step;
    flag_set(o->move_flag);
    o->motion = MT_NORMAL;
    if (o == objs) {
        st.ego_control = 1;
        VAR[V_DIR] = 0;
    }
}

/* NAGI: view/obj_motion.c, obj_move_update() */
void move_update(Object *o) {
    o->dir = direction_to(o->move_x - o->x, o->move_y - o->y, o->step_size);
    if (o == objs) {
        VAR[V_DIR] = o->dir;
    }
    if (!o->dir) {
        move_stop(o);
    }
}

/* NAGI: view/obj_motion.c, obj_wander_update() */
static void wander(Object *o) {
    if (o->wander_count-- <= 0 || o->flags & O_MOTIONLESS) {
        o->dir = random_number() % 9;
        if (o == objs) {
            VAR[V_DIR] = o->dir;
        }
        do {
            o->wander_count = random_number() % 51;
        } while (o->wander_count < 6);
    }
}

static s16 absolute(s16 v) {
    return v < 0 ? -v : v;
}

/* NAGI: view/obj_motion.c, obj_follow_update() */
static void follow(Object *o) {
    s16 ex = objs->x + objs->w / 2, x = o->x + o->w / 2;
    u8 d = direction_to(ex - x, objs->y - o->y, o->follow_step);
    if (!d) {
        o->dir = 0;
        o->motion = MT_NORMAL;
        flag_set(o->follow_flag);
        return;
    }
    if (o->follow_count != 255 && o->flags & O_MOTIONLESS) {
        do {
            o->dir = random_number() % 9;
        } while (!o->dir);
        s16 far = ((absolute(o->y - objs->y) + absolute(x - ex)) >> 1) + 1;
        if (far <= o->step_size) {
            o->follow_count = o->step_size;
        } else {
            u16 k = 0;
            do {
                o->follow_count = random_number() % far;
            } while (o->follow_count < o->step_size && ++k < 100);
        }
        return;
    }
    if (o->follow_count == 255) {
        o->follow_count = 0;
    }
    if (o->follow_count) {
        o->follow_count = o->follow_count > o->step_size ? o->follow_count - o->step_size : 0;
    } else {
        o->dir = d;
    }
}

/* NAGI: view/obj_motion.c, objs_dir_calc() */
void directions(void) {
    for (Object *o = objs; o < objs + objects; o++) {
        if (is_updated(o) && o->step_count == 1) {
            if (o->motion == MT_WANDER) {
                wander(o);
            } else if (o->motion == MT_FOLLOW) {
                follow(o);
            } else if (o->motion == MT_MOVE) {
                move_update(o);
            }
            if (!st.block) {
                o->flags &= ~O_BLOCK;
            } else if (!(o->flags & O_BLOCKIGNORE) && o->dir) {
                if (block_at(o->x, o->y) ==
                    block_at(o->x + o->step_size * DX[o->dir], o->y + o->step_size * DY[o->dir])) {
                    o->flags &= ~O_BLOCK;
                } else {
                    o->flags |= O_BLOCK;
                    o->dir = 0;
                    if (o == objs) {
                        VAR[V_DIR] = 0;
                    }
                }
            }
        }
    }
}

/* NAGI: view/obj_motion.c, objs_step_update() */
static void step_objects(void) {
    VAR[V_OBJBORDER] = VAR[V_OBJECT] = VAR[V_BORDER] = 0;
    for (Object *o = objs; o < objs + objects; o++) {
        if (is_updated(o)) {
            if (o->step_count > 1) {
                o->step_count--;
                continue;
            }
            o->step_count = o->step_time;
            u8 edge = 0;
            s16 x = o->x, y = o->y;
            if (!(o->flags & O_REPOS)) {
                o->x += o->step_size * DX[o->dir];
                o->y += o->step_size * DY[o->dir];
            }
            if (o->x < 0) {
                o->x = 0;
                edge = 4;
            } else if (o->x + o->w > W) {
                o->x = W - o->w;
                edge = 2;
            }
            if (o->y - o->h < -1) {
                o->y = o->h - 1;
                edge = 1;
            } else if (o->y > H - 1) {
                o->y = H - 1;
                edge = 3;
            } else if (!(o->flags & O_HORIZONIGNORE) && (s16)st.horizon >= o->y) {
                o->y = st.horizon + 1;
                edge = 1;
            }
            if (touches(o) || !check_control(o)) {
                o->x = x;
                o->y = y;
                edge = 0;
                shuffle(o);
            }
            if (edge) {
                if (!o->num) {
                    VAR[V_BORDER] = edge;
                } else {
                    VAR[V_OBJECT] = o->num;
                    VAR[V_OBJBORDER] = edge;
                }
                if (o->motion == MT_MOVE) {
                    move_stop(o);
                }
            }
            o->flags &= ~O_REPOS;
        }
    }
}

/* NAGI: view/obj_picbuff.c, obj_cel_update() */
static void cycle(Object *o) {
    if (o->flags & O_SKIPUPDATE) {
        o->flags &= ~O_SKIPUPDATE;
        return;
    }
    u8 c = o->frame, last = o->frames - 1;
    bool done = false;
    switch (o->cycle) {
    case CY_NORMAL:
        c = c >= last ? 0 : c + 1;
        break;
    case CY_END:
        if (c < last) {
            c++;
        }
        done = c >= last;
        break;
    case CY_REVEND:
        if (c) {
            c--;
        }
        done = !c;
        break;
    case CY_REVERSE:
        c = c ? c - 1 : last;
        break;
    }
    if (done) {
        flag_set(o->loop_flag);
        o->flags &= ~O_CYCLE;
        o->dir = 0;
        o->cycle = CY_NORMAL;
    }
    set_frame(o, c);
}

/* NAGI: view/obj_base.c, objtable_update() */
void update(void) {
    static const u8 loops_of_3[9] = {4, 4, 0, 0, 0, 4, 1, 1, 1},
                    loops_of_4[9] = {4, 3, 0, 0, 0, 2, 1, 1, 1};
    bool any = false;
    for (Object *o = objs; o < objs + objects; o++) {
        if (is_updated(o)) {
            u8 l = 4;
            any = true;
            if (!(o->flags & O_LOOPFIXED)) {
                if (o->loops == 2 || o->loops == 3) {
                    l = loops_of_3[o->dir];
                } else if (o->loops == 4) {
                    l = loops_of_4[o->dir];
                }
            }
            if (o->step_count == 1 && l != 4 && l != o->loop) {
                set_loop(o, l);
            }
            if (o->flags & O_CYCLE && o->cycle_count && !--o->cycle_count) {
                cycle(o);
                o->cycle_count = o->cycle_time;
            }
        }
    }
    if (any) {
        step_objects();
        for (Object *o = objs; o < objs + objects; o++) {
            if (is_updated(o) && o->step_count == o->step_time) {
                if (o->x == o->x_prev && o->y == o->y_prev) {
                    o->flags |= O_MOTIONLESS;
                } else {
                    o->x_prev = o->x;
                    o->y_prev = o->y;
                    o->flags &= ~O_MOTIONLESS;
                }
            }
        }
        objs->flags &= ~(O_LAND | O_WATER);
    }
    render();
}

/* NAGI: view/obj_drawerase.c, obj_draw() */
void draw(Object *o) {
    if (!o->cel) {
        fail("nothing to draw for object", o->num);
    }
    if (o->flags & O_DRAWN) {
        return;
    }
    o->flags |= O_UPDATE;
    shuffle(o);
    o->x_prev = o->x;
    o->y_prev = o->y;
    o->flags |= O_DRAWN;
    o->flags &= ~O_SKIPUPDATE;
}

/* NAGI: picture/pic_add.c, add_to_pic() */
void pic_add(const u8 *a) {
    static Object o;
    bool seen;
    memset(&o, 0, sizeof o);
    o.num = 254;
    o.view_data = 0;
    o.loop = a[1];
    set_view(&o, a[0]);
    set_loop(&o, a[1]);
    set_frame(&o, a[2]);
    o.x = o.x_prev = a[3];
    o.y = o.y_prev = a[4];
    o.flags = O_OBJIGNORE | O_HORIZONIGNORE | O_PRIFIXED;
    o.pri = 15;
    shuffle(&o);
    o.pri = a[5] & 15 ? a[5] & 15 : pri_at[o.y];
    const u8 *p = o.cel + 3;
    for (s16 y = o.y - o.h + 1; y <= o.y; y++) {
        p = cel_row(&o, p, pic + y * W, pic + y * W, 0, W - 1, &seen);
    }
    if (a[6] < 4) {
        s16 h = 0, y = o.y;
        do {
            h++;
        } while (y-- > 0 && pri_at[y] == pri_at[o.y]);
        if (h > o.h) {
            h = o.h;
        }
        u8 line = a[6] << 4, *q = pic + o.y * W + o.x;
        for (s16 i = 0; i < o.w; i++) {
            q[i] = (q[i] & 15) | line;
            if (h > 1) {
                u8 *t = q - (h - 1) * W + i;
                *t = (*t & 15) | line;
            }
        }
        for (s16 i = 1; i < h; i++) {
            u8 *t = q - i * W;
            *t = (*t & 15) | line;
            t += o.w - 1;
            *t = (*t & 15) | line;
        }
    }
    if (pic_visible) {
        s16 top = o.y - o.h + 1;
        see_through(st.row_min + (top < 0 ? 0 : top >> 3), o.x >> 2, st.row_min + (o.y >> 3),
                    (o.x + o.w - 1) >> 2);
        mark(o.x, o.y, o.w, o.h);
    }
}

/* NAGI: view/obj_picbuff.c, table_init() */
void objects_reset(void) {
    for (u16 y = 0; y < H; y++) {
        pri_at[y] = y < 48 ? 4 : y / 12 + 1;
    }
    memset(objs, 0, sizeof objs);
    for (u16 i = 0; i < OBJECTS; i++) {
        objs[i].num = i;
    }
    extra.flags = 0;
}

/* NAGI: new_room.c, new_room() */
void objects_room(void) {
    for (Object *o = objs; o < objs + objects; o++) {
        o->flags = (o->flags & ~(O_ANIMATE | O_DRAWN)) | O_UPDATE;
        o->cel = o->view_data = 0;
        o->step_time = o->step_count = o->cycle_count = o->cycle_time = o->step_size = 1;
    }
}
