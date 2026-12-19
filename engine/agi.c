/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 * Derived from NAGI, Copyright (c) 2001-2017 Nick Sonneveld, Gareth McMullin,
 * Ritchie Swann. See LICENSE.
 */
#include "agi.h"
#include "commands.h"

State st;
u8 control[256], item_room[128];
u16 items;
const char *said[10];
u16 said_num[10], said_total;
static char parsed[44];
static u8 current_logic;
static const u8 *pc;
static u32 loaded[8];
static u16 scan[256];
static bool clock_stopped;

static struct {
    u8 n, count, extra[40][7];
} shown_pic;

static u16 seed = 0x1234;
static char buffer[1040];

const u8 *game_part(u16 part) {
    return (const u8 *)game_data + game_data[part];
}

const u8 *resource(u16 kind, u8 n) {
    u32 at = ((const u32 *)game_part(kind))[n];
    return at ? (const u8 *)game_data + at : 0;
}

#ifdef REPLAY
static u16 turn_began;
#define hw_blanks turn_began
#endif
u16 random_number(void) {
    seed ^= hw_blanks;
    u16 b = (seed ^ seed >> 2 ^ seed >> 3 ^ seed >> 5) & 1;
    for (u16 i = 0; i < 7; i++) {
        b = (seed ^ seed >> 2 ^ seed >> 3 ^ seed >> 5) & 1;
        seed = seed >> 1 | b << 15;
    }
    if (!seed) {
        seed = 1;
    }
    return seed >> 1;
}
#ifdef REPLAY
#undef hw_blanks
#endif

const char *volatile fail_what;
volatile u16 fail_n, fail_logic;

void fail(const char *what, u16 n) {
    char t[60], *p = t;
    fail_what = what;
    fail_n = n;
    fail_logic = current_logic;
    while (*what) {
        *p++ = *what++;
    }
    *p++ = ' ';
    if (n >= 100) {
        *p++ = '0' + n / 100 % 10;
    }
    if (n >= 10) {
        *p++ = '0' + n / 10 % 10;
    }
    *p++ = '0' + n % 10;
    *p = 0;
    text_mode = true;
    st.text_fg = 15;
    st.text_bg = 4;
    row = 1;
    col = 0;
    put_text("Stopped: ");
    put_text(t);
    for (;;) {
        hw_wait();
    }
}

/* NAGI: sys/time.c */
void clock_tick(void) {
    static u8 part;
    if (clock_stopped || ++part < 20) {
        return;
    }
    part = 0;
    if (++VAR[V_SECONDS] > 59) {
        VAR[V_SECONDS] = 0;
        if (++VAR[V_MINUTES] > 59) {
            VAR[V_MINUTES] = 0;
            if (++VAR[V_HOURS] > 23) {
                VAR[V_HOURS] = 0;
                VAR[V_DAYS]++;
            }
        }
    }
}

const char *logic_text_of(u8 l, u16 n) {
    const u16 *p = (const u16 *)resource(D_LOGIC, l);
    return !p || n > p[1] || !p[2 + n] ? 0 : (const char *)p + p[2 + n];
}

const char *logic_text(u16 n) {
    return logic_text_of(current_logic, n);
}

static const u8 *code_of(u8 l) {
    const u16 *p = (const u16 *)resource(D_LOGIC, l);
    if (!p) {
        fail("no logic", l);
    }
    return (const u8 *)(p + 3 + p[1]);
}

static const u8 *object_file(void) {
    return game_part(D_OBJECT);
}

const char *item_name(u8 n) {
    const u8 *o = object_file();
    return n < items ? (const char *)o + 3 + LE(o + 3 + n * 3) : "?";
}

static char to_lower(char c) {
    return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

static bool contains(const char *s, char c) {
    while (*s) {
        if (*s++ == c) {
            return true;
        }
    }
    return false;
}

/* NAGI: ui/parse.c, parse(), parse_read(), word_find() */
void parse(const char *s) {
    char *d = parsed;
    const u8 *tok = game_part(D_WORDS);
    while (*s) {
        if (contains(" ,.?!();:[]{}", *s) || contains("'`-\"", *s)) {
            s++;
            continue;
        }
        do {
            if (contains(" ,.?!();:[]{}", *s)) {
                *d++ = ' ';
                break;
            }
            if (!contains("'`-\"", *s)) {
                *d++ = *s;
            }
        } while (*++s && d < parsed + 42);
        if (d >= parsed + 42) {
            break;
        }
    }
    if (d > parsed && d[-1] == ' ') {
        d--;
    }
    *d = 0;
    said_total = 0;
    for (char *p = parsed; *p && said_total < 10;) {
        u16 num = 0xFFFF;
        char *next = 0, *start = p, c = to_lower(*p);
        const u8 *w;
        if (c >= 'a' && c <= 'z') {
            if ((p[1] == ' ' || !p[1]) && (c == 'a' || c == 'i')) {
                num = 0;
                next = p + 1;
                if (*next) {
                    next++;
                }
            }
            w = tok + (c - 'a') * 2;
            u16 at = w[0] << 8 | w[1];
            if (at) {
                u16 have = 0;
                char *q = p;
                w = tok + at;
                for (;;) {
                    if (*w < have || (w > tok + at && !*w)) {
                        break;
                    }
                    if (*w++ == have) {
                        while ((*w & 127) == (to_lower(*q) ^ 127)) {
                            q++;
                            have++;
                            if (*w & 128) {
                                if (!*q || *q == ' ') {
                                    num = w[1] << 8 | w[2];
                                    next = q;
                                    if (*q) {
                                        next++;
                                    }
                                }
                                break;
                            }
                            w++;
                        }
                    }
                    if (!*q) {
                        break;
                    }
                    while (!(*w & 128)) {
                        w++;
                    }
                    w += 3;
                }
            }
        }
        if (!next) {
            for (next = p; *next && *next != ' '; next++)
                ;
            if (*next) {
                next++;
            }
            num = 0xFFFF;
        }
        p = next;
        if (*p || (p > parsed && p[-1] == ' ')) {
            p[-1] = 0;
        }
        if (num == 0xFFFF) {
            said[said_total++] = start;
            VAR[V_BADWORD] = said_total;
            break;
        }
        if (num) {
            said[said_total] = start;
            said_num[said_total++] = num;
        }
    }
    if (said_total) {
        flag_set(F_COMMAND);
    }
}

/* NAGI: logic/logic_eval.c, cmd_said() */
static bool said_test(void) {
    u16 left = *pc++, have = said_total, i = 0;
    if (have && !flag_test(F_ACCEPTED) && flag_test(F_COMMAND)) {
        while (left) {
            u16 n = LE(pc);
            pc += 2;
            left--;
            if (n == 9999) {
                pc += left * 2;
                left = have = 0;
                break;
            }
            if (!have) {
                have++;
                break;
            }
            if (n != 1 && n != said_num[i]) {
                break;
            }
            i++;
            have--;
        }
    }
    pc += left * 2;
    if (left | have) {
        return false;
    }
    flag_set(F_ACCEPTED);
    return true;
}

/* NAGI: ui/cmd_input.c, input_poll() */
static bool handle(Event e) {
    if (e.type == EV_DIR) {
        if (e.data) {
            point_stop();
        }
        VAR[V_DIR] = e.data;
        if (st.ego_control) {
            objs->motion = MT_NORMAL;
        }
        return true;
    }
    if (e.type != EV_KEY) {
        return false;
    }
    for (u16 i = 0; i < KEYS && st.keys[i].key; i++) {
        if (st.keys[i].key == e.data) {
            control[st.keys[i].num] = 1;
            return true;
        }
    }
    VAR[V_KEY] = e.data;
    if (st.input_on) {
        input_char(e.data);
    }
    return true;
}

/* NAGI: logic/logic_eval.c, cmd_have_key() */
static bool have_key(void) {
    if (VAR[V_KEY]) {
        return true;
    }
    hw_wait();
    Event e = event();
    if (e.type == EV_KEY) {
        VAR[V_KEY] = e.data;
    }
    return VAR[V_KEY] != 0;
}

static const u8 TEST_SIZE[20] = {0, 2, 2, 2, 2, 2, 2, 1, 1, 1, 2, 5, 1, 0, 0, 2, 5, 5, 5, 0};

/* NAGI: logic/logic_eval.c, is_obj_inside() */
static bool in_box(s16 a, s16 b, s16 y) {
    const u8 *p = pc;
    pc += 4;
    return a >= p[0] && y >= p[1] && b <= p[2] && y <= p[3];
}

/* NAGI: agi_string.c, agi_string_clean() */
static char next_clean_char(const char **s) {
    while (**s && contains(" \t.,;:'!-", **s)) {
        (*s)++;
    }
    return **s ? to_lower(*(*s)++) : 0;
}

/* NAGI: logic/logic_eval.c */
static bool evaluate(u8 op) {
    u8 a, b;
    const Object *o;
    if (current_logic && (op == TEST_EQUAL_N || op == TEST_LESS_N || op == TEST_GREATER_N) &&
        *pc == V_KEY && !st.input_on) {
        picker_wanted = true;
    }
    switch (op) {
    case TEST_EQUAL_N:
        a = *pc++;
        b = *pc++;
        return VAR[a] == b;
    case TEST_EQUAL_V:
        a = *pc++;
        b = *pc++;
        return VAR[a] == VAR[b];
    case TEST_LESS_N:
        a = *pc++;
        b = *pc++;
        return VAR[a] < b;
    case TEST_LESS_V:
        a = *pc++;
        b = *pc++;
        return VAR[a] < VAR[b];
    case TEST_GREATER_N:
        a = *pc++;
        b = *pc++;
        return VAR[a] > b;
    case TEST_GREATER_V:
        a = *pc++;
        b = *pc++;
        return VAR[a] > VAR[b];
    case TEST_ISSET:
        return flag_test(*pc++);
    case TEST_ISSET_V:
        return flag_test(VAR[*pc++]);
    case TEST_HAS:
        return item_room[*pc++ & 127] == 255;
    case TEST_OBJ_IN_ROOM:
        a = *pc++;
        b = *pc++;
        return item_room[a & 127] == VAR[b];
    case TEST_POSN:
        o = &objs[*pc++];
        return in_box(o->x, o->x, o->y);
    case TEST_CONTROLLER:
        a = *pc++;
        if (current_logic) {
            picker_key(a);
        }
        return control[a];
    case TEST_HAVE_KEY:
        return have_key();
    case TEST_SAID:
        return said_test();
    case TEST_COMPARE_STRINGS: {
        const char *p = st.string[*pc++], *q = st.string[*pc++];
        char c;
        do {
            c = next_clean_char(&p);
            if (c != next_clean_char(&q)) {
                return false;
            }
        } while (c);
        return true;
    }
    case TEST_OBJ_IN_BOX:
        o = &objs[*pc++];
        return in_box(o->x, o->x + o->w - 1, o->y);
    case TEST_CENTER_POSN:
        o = &objs[*pc++];
        return in_box(o->x + o->w / 2, o->x + o->w / 2, o->y);
    case TEST_RIGHT_POSN:
        o = &objs[*pc++];
        return in_box(o->x + o->w - 1, o->x + o->w - 1, o->y);
    }
    fail("no test", op);
    return false;
}

static void skip_test(u8 op) {
    if (op == TEST_SAID) {
        pc += *pc * 2 + 1;
    } else if (op < 20) {
        pc += TEST_SIZE[op];
    }
}

/* NAGI: logic/logic_execute.c, execute_if(), skip_true_or(), skip_false_and() */
static void condition(void) {
    bool no = false, any = false;
    u8 op;
    for (;;) {
        switch (op = *pc++) {
        case TEST_END:
            pc += 2;
            return;
        case TEST_NOT:
            no = !no;
            break;
        case TEST_OR:
            if (!any) {
                any = true;
                break;
            }
            goto wrong;
        default:
            if (evaluate(op) != no) {
                if (any) {
                    any = false;
                    while ((op = *pc++) != TEST_OR) {
                        if (op < TEST_OR) {
                            skip_test(op);
                        }
                    }
                }
            } else if (!any) {
                goto wrong;
            }
            no = false;
        }
    }
wrong:
    while ((op = *pc++) != TEST_END) {
        if (op < TEST_OR) {
            skip_test(op);
        }
    }
    pc += 2 + LE(pc);
}

static void leave(void) {
#ifdef PACK
    __asm__ volatile("move.w #0x2700,%sr\n\tmovea.l 4.w,%a0\n\tjmp (%a0)");
#endif
}

/* NAGI: state_io.c, cmd_restart_game() */
static void restart(void) {
#ifdef SKIP_ROOM
    hw_dark = true;
#endif
    const u8 *o = object_file();
    sound_stop();
    memset(VAR, 0, 256);
    memset(st.flag, 0, 32);
    memset(control, 0, 256);
    items = LE(o) / 3;
    objects = o[2] + 1;
    if (objects > OBJECTS) {
        objects = OBJECTS;
    }
    if (items > 128) {
        items = 128;
    }
    for (u16 i = 0; i < items; i++) {
        item_room[i] = o[3 + i * 3 + 2];
    }
    objects_reset();
    memset(loaded, 0, sizeof loaded);
    loaded[0] = 1;
    scan[0] = 0;
    VAR[V_MONITOR] = 3;
    VAR[V_SOUNDTYPE] = 3;
    VAR[V_INPUTLEN] = 41;
    VAR[V_FREEMEM] = 10;
    flag_set(F_NEWROOM);
    flag_set(F_NOISE);
    st.ego_control = 1;
    st.block = 0;
}

/* NAGI: new_room.c, new_room() */
static void new_room(u8 n) {
    sound_stop();
    hw_take();
    picker_room();
    if (window_open) {
        window_close();
    }
    objects_room();
    loaded[0] = 1;
    for (u16 i = 1; i < 8; i++) {
        loaded[i] = 0;
    }
    st.ego_control = 1;
    st.block = 0;
    st.horizon = 36;
    shown_pic.count = 0;
    VAR[V_OLDROOM] = VAR[V_ROOM];
    VAR[V_ROOM] = n;
    VAR[V_OBJBORDER] = VAR[V_OBJECT] = 0;
    VAR[V_EGOVIEW] = objs->view;
    VAR[V_FREEMEM] = 10;
    loaded[n >> 5] |= 1UL << (n & 31);
    scan[n] = 0;
    switch (VAR[V_BORDER]) {
    case 1:
        objs->y = 167;
        break;
    case 2:
        objs->x = 0;
        break;
    case 3:
        objs->y = 37;
        break;
    case 4:
        objs->x = 160 - objs->w;
        break;
    }
    VAR[V_BORDER] = 0;
    flag_set(F_NEWROOM);
    memset(control, 0, 256);
    status_line();
    input_redraw();
}

/* NAGI: ui/msg.c, cmd_display() */
static void display(u8 r, u8 c, u8 n) {
    bool on = cursor_hide();
    u8 r0 = row, c0 = col;
    row = r;
    col = c;
    put_text(format(buffer, logic_text(n), 40));
    row = r0;
    col = c0;
    if (on) {
        cursor_show();
    }
}

/* NAGI: ui/msg.c, print_at() */
static void print_at(u8 n) {
    want_row = *pc++;
    want_col = *pc++;
    want_width = AGI_VERSION < 2400 ? 0 : *pc++;
    if (!want_width) {
        want_width = 30;
    }
    message(logic_text(n));
    want_row = want_col = want_width = -1;
}

static void copy_string(char *d, const char *s, u16 n) {
    if (!s) {
        s = "";
    }
    while (--n && *s) {
        *d++ = *s++;
    }
    *d = 0;
}

/* NAGI: agi_string.c, cmd_get_num() */
static void number_in(u8 text, u8 v) {
    char t[4] = "";
    u16 n = 0;
    cursor_hide();
    u8 r0 = row, c0 = col;
    clear_cells(st.input_row, 0, st.input_row, 39, 0);
    row = st.input_row;
    col = 0;
    put_text(format(buffer, logic_text(text), 40));
    picker_numbers();
    if (!point_ask(t, 4, 256 + v, false)) {
        edit(t, 4, 4);
    }
    for (const char *p = t; *p >= '0' && *p <= '9'; p++) {
        n = n * 10 + *p - '0';
    }
    row = r0;
    col = c0;
    clear_cells(st.input_row, 0, st.input_row, 39, 0);
    input_redraw();
    VAR[v] = n;
}

/* NAGI: agi_string.c, cmd_get_string() */
static void string_in(u8 s) {
    u8 m = *pc++, r = *pc++, c = *pc++;
    u16 n = *pc++ + 1;
    u8 r0 = row, c0 = col;
    if (n > 40) {
        n = 40;
    }
    st.string[s][0] = 0;
    cursor_hide();
    if (r < 25) {
        row = r;
        col = c;
    }
    put_text(format(buffer, logic_text(m), 40));
    if (!point_ask(st.string[s], n, s, false)) {
        edit(st.string[s], 40, n);
    }
    row = r0;
    col = c0;
}

/* NAGI: view/obj_motion_cmd.c, cmd_move_obj() */
static void move_to(Object *o, s16 x, s16 y, u8 step, u8 f) {
    o->motion = MT_MOVE;
    o->move_x = x;
    o->move_y = y;
    o->move_step = o->step_size;
    if (step) {
        o->step_size = step;
    }
    o->move_flag = f;
    flag_clear(f);
    o->flags |= O_UPDATE;
    if (o == objs) {
        st.ego_control = 0;
    }
    move_update(o);
}

/* NAGI: view/obj_position.c, cmd_reposition() */
static void reposition(Object *o, s8 dx, s8 dy) {
    o->flags |= O_REPOS;
    if (dx < 0 && o->x < -dx) {
        o->x = 0;
    } else {
        o->x += dx;
    }
    if (dy < 0 && o->y < -dy) {
        o->y = 0;
    } else {
        o->y += dy;
    }
    shuffle(o);
}

void state_parts(void) {
    save_part(&st, sizeof st);
    save_part(objs, objects * sizeof(Object));
    save_part(item_room, sizeof item_room);
    save_part(&shown_pic, sizeof shown_pic);
    save_part(loaded, sizeof loaded);
    save_part(scan, sizeof scan);
}

/* NAGI: state_io.c, state_reload() */
static void restored(void) {
    sound_stop();
    memset(control, 0, 256);
    VAR[V_MONITOR] = 3;
    VAR[V_SOUNDTYPE] = 3;
    VAR[V_FREEMEM] = 10;
    flag_set(F_NOISE);
    flag_set(F_RESTORE);
    menu_enable_all();
    for (Object *o = objs; o < objs + objects; o++) {
        if (o->view_data) {
            u8 l = o->loop, f = o->frame;
            s16 x = o->x, y = o->y;
            u16 fl = o->flags;
            o->loop = o->frame = 0;
            set_view(o, o->view);
            set_loop(o, l);
            set_frame(o, f < o->frames ? f : 0);
            o->x = x;
            o->y = y;
            o->flags = fl;
        }
    }
    if (shown_pic.n) {
        pic_draw(shown_pic.n);
        for (u16 i = 0; i < shown_pic.count; i++) {
            pic_add(shown_pic.extra[i]);
        }
    }
    text_reset();
    pic_show();
    status_line();
    input_redraw();
}

static u16 depth;
static bool call_logic(u8 n);

/* NAGI: logic/logic_execute.c, logic_execute() */
static bool run_code(void) {
    u8 a, b, c;
    Object *o;
#define NEXT_OBJECT() (o = &objs[*pc < objects ? *pc : 0], pc++)
    for (;;) {
        u8 op = *pc++;
        switch (op) {
        case CMD_RETURN:
            return true;
        case CODE_IF:
            condition();
            break;
        case CODE_GOTO:
            pc += (s16)LE(pc) + 2;
            break;
        /* NAGI: logic/arithmetic.c */
        case CMD_INCREMENT:
            a = *pc++;
            if (VAR[a] < 255) {
                VAR[a]++;
            }
            break;
        case CMD_DECREMENT:
            a = *pc++;
            if (VAR[a]) {
                VAR[a]--;
            }
            break;
        case CMD_ASSIGNN:
            a = *pc++;
            b = *pc++;
            VAR[a] = b;
            break;
        case CMD_ASSIGNV:
            a = *pc++;
            b = *pc++;
            VAR[a] = VAR[b];
            break;
        case CMD_ADDN:
            a = *pc++;
            b = *pc++;
            VAR[a] += b;
            break;
        case CMD_ADDV:
            a = *pc++;
            b = *pc++;
            VAR[a] += VAR[b];
            break;
        case CMD_SUBN:
            a = *pc++;
            b = *pc++;
            VAR[a] -= b;
            break;
        case CMD_SUBV:
            a = *pc++;
            b = *pc++;
            VAR[a] -= VAR[b];
            break;
        case CMD_LINDIRECTV:
            a = *pc++;
            b = *pc++;
            VAR[VAR[a]] = VAR[b];
            break;
        case CMD_RINDIRECT:
            a = *pc++;
            b = *pc++;
            VAR[a] = VAR[VAR[b]];
            break;
        case CMD_LINDIRECTN:
            a = *pc++;
            b = *pc++;
            VAR[VAR[a]] = b;
            break;
        /* NAGI: flags.c */
        case CMD_SET:
            a = *pc++;
            if (!point_far(a)) {
                flag_set(a);
            }
            break;
        case CMD_RESET:
            flag_clear(*pc++);
            break;
        case CMD_TOGGLE:
            a = *pc++;
            if (flag_test(a)) {
                flag_clear(a);
            } else {
                flag_set(a);
            }
            break;
        case CMD_SET_V:
            flag_set(VAR[*pc++]);
            break;
        case CMD_RESET_V:
            flag_clear(VAR[*pc++]);
            break;
        case CMD_TOGGLE_V:
            a = *pc++;
            a = VAR[a];
            if (flag_test(a)) {
                flag_clear(a);
            } else {
                flag_set(a);
            }
            break;
        /* NAGI: new_room.c */
        case CMD_NEW_ROOM:
            new_room(*pc++);
            return false;
        case CMD_NEW_ROOM_V:
            new_room(VAR[*pc++]);
            return false;
        /* NAGI: logic/logic_base.c */
        case CMD_LOAD_LOGICS:
        case CMD_LOAD_LOGICS_V:
            a = *pc++;
            if (op == CMD_LOAD_LOGICS_V) {
                a = VAR[a];
            }
            if (!(loaded[a >> 5] >> (a & 31) & 1)) {
                loaded[a >> 5] |= 1UL << (a & 31);
                scan[a] = 0;
            }
            break;
        case CMD_CALL:
            if (!call_logic(*pc++)) {
                return false;
            }
            break;
        case CMD_CALL_V:
            if (!call_logic(VAR[*pc++])) {
                return false;
            }
            break;
        /* NAGI: picture/pic_res.c */
        case CMD_LOAD_PIC:
        case CMD_DISCARD_PIC:
        case CMD_LOAD_VIEW:
        case CMD_LOAD_VIEW_V:
        case CMD_DISCARD_VIEW:
        case CMD_LOAD_SOUND:
        case CMD_SCRIPT_SIZE:
        case CMD_LOG:
        case CMD_DISCARD_VIEW_V:
        case CMD_SET_SIMPLE:
        case CMD_SET_PRI_BASE:
        case CMD_DISCARD_SOUND:
            pc++;
            break;
        case CMD_DRAW_PIC:
            a = *pc++;
            pic_draw(VAR[a]);
            shown_pic.n = VAR[a];
            shown_pic.count = 0;
            break;
        case CMD_SHOW_PIC:
            if (window_open) {
                window_close();
            }
            flag_clear(F_LEAVEWINDOW);
            pic_show();
            break;
        case CMD_OVERLAY_PIC:
            a = *pc++;
            pic_over(VAR[a]);
            break;
        /* NAGI: picture/pic_add.c */
        case CMD_SHOW_PRI:
            break;
        /* NAGI: view/obj_base.c */
        case CMD_ANIMATE_OBJ:
            NEXT_OBJECT();
            if (!(o->flags & O_ANIMATE)) {
                o->flags = O_UPDATE | O_CYCLE | O_ANIMATE;
                o->motion = MT_NORMAL;
                o->cycle = CY_NORMAL;
                o->dir = 0;
            }
            break;
        case CMD_UNANIMATE_ALL:
            for (o = objs; o < objs + objects; o++) {
                o->flags &= ~(O_ANIMATE | O_DRAWN);
            }
            break;
        /* NAGI: view/obj_drawerase.c */
        case CMD_DRAW:
            NEXT_OBJECT();
            draw(o);
            break;
        case CMD_ERASE:
            NEXT_OBJECT();
            o->flags &= ~O_DRAWN;
            break;
        /* NAGI: view/obj_position.c */
        case CMD_POSITION:
            NEXT_OBJECT();
            o->x = o->x_prev = *pc++;
            o->y = o->y_prev = *pc++;
            break;
        case CMD_POSITION_V:
            NEXT_OBJECT();
            o->x = o->x_prev = VAR[*pc++];
            o->y = o->y_prev = VAR[*pc++];
            break;
        case CMD_GET_POSN:
            NEXT_OBJECT();
            VAR[*pc++] = o->x;
            VAR[*pc++] = o->y;
            break;
        case CMD_REPOSITION:
            NEXT_OBJECT();
            a = *pc++;
            b = *pc++;
            reposition(o, VAR[a], VAR[b]);
            break;
        /* NAGI: view/view_base.c */
        case CMD_SET_VIEW:
            NEXT_OBJECT();
            set_view(o, *pc++);
            break;
        case CMD_SET_VIEW_V:
            NEXT_OBJECT();
            set_view(o, VAR[*pc++]);
            break;
        case CMD_SET_LOOP:
            NEXT_OBJECT();
            set_loop(o, *pc++);
            break;
        case CMD_SET_LOOP_V:
            NEXT_OBJECT();
            set_loop(o, VAR[*pc++]);
            break;
        /* NAGI: view/obj_loop.c */
        case CMD_FIX_LOOP:
            NEXT_OBJECT();
            o->flags |= O_LOOPFIXED;
            break;
        case CMD_RELEASE_LOOP:
            NEXT_OBJECT();
            o->flags &= ~O_LOOPFIXED;
            break;
        /* NAGI: view/view_base.c */
        case CMD_SET_CEL:
            NEXT_OBJECT();
            set_frame(o, *pc++);
            o->flags &= ~O_SKIPUPDATE;
            break;
        case CMD_SET_CEL_V:
            NEXT_OBJECT();
            set_frame(o, VAR[*pc++]);
            o->flags &= ~O_SKIPUPDATE;
            break;
        case CMD_LAST_CEL:
            NEXT_OBJECT();
            VAR[*pc++] = o->frames - 1;
            break;
        case CMD_CURRENT_CEL:
            NEXT_OBJECT();
#ifdef LUCKY_ROOM
            if (VAR[V_ROOM] == LUCKY_ROOM && o->num >= 2 && o->num <= 4) {
                set_frame(o, LUCKY_CEL);
            }
#endif
            VAR[*pc++] = o->frame;
            break;
        case CMD_CURRENT_LOOP:
            NEXT_OBJECT();
            VAR[*pc++] = o->loop;
            break;
        case CMD_CURRENT_VIEW:
            NEXT_OBJECT();
            VAR[*pc++] = o->view;
            break;
        case CMD_NUMBER_OF_LOOPS:
            NEXT_OBJECT();
            VAR[*pc++] = o->loops;
            break;
        /* NAGI: view/obj_priority.c */
        case CMD_SET_PRIORITY:
            NEXT_OBJECT();
            o->flags |= O_PRIFIXED;
            o->pri = *pc++;
            break;
        case CMD_SET_PRIORITY_V:
            NEXT_OBJECT();
            o->flags |= O_PRIFIXED;
            o->pri = VAR[*pc++];
            break;
        case CMD_RELEASE_PRIORITY:
            NEXT_OBJECT();
            o->flags &= ~O_PRIFIXED;
            break;
        case CMD_GET_PRIORITY:
            NEXT_OBJECT();
            VAR[*pc++] = o->pri;
            break;
        /* NAGI: view/obj_update.c */
        case CMD_STOP_UPDATE:
            NEXT_OBJECT();
            o->flags &= ~O_UPDATE;
            break;
        case CMD_START_UPDATE:
            NEXT_OBJECT();
            o->flags |= O_UPDATE;
            break;
        case CMD_FORCE_UPDATE:
            pc++;
            render();
            break;
        /* NAGI: view/obj_position.c */
        case CMD_IGNORE_HORIZON:
            NEXT_OBJECT();
            o->flags |= O_HORIZONIGNORE;
            break;
        case CMD_OBSERVE_HORIZON:
            NEXT_OBJECT();
            o->flags &= ~O_HORIZONIGNORE;
            break;
        case CMD_SET_HORIZON:
            st.horizon = *pc++;
            break;
        case CMD_OBJECT_ON_WATER:
            NEXT_OBJECT();
            o->flags |= O_WATER;
            break;
        case CMD_OBJECT_ON_LAND:
            NEXT_OBJECT();
            o->flags |= O_LAND;
            break;
        case CMD_OBJECT_ON_ANYTHING:
            NEXT_OBJECT();
            o->flags &= ~(O_LAND | O_WATER);
            break;
        /* NAGI: view/obj_proximity.c */
        case CMD_IGNORE_OBJS:
            NEXT_OBJECT();
            o->flags |= O_OBJIGNORE;
            break;
        case CMD_OBSERVE_OBJS:
            NEXT_OBJECT();
            o->flags &= ~O_OBJIGNORE;
            break;
        case 69: {
            NEXT_OBJECT();
            const Object *q = o;
            NEXT_OBJECT();
            a = *pc++;
            if (!(q->flags & o->flags & O_DRAWN)) {
                VAR[a] = 255;
                break;
            }
            s16 dy = q->y - o->y, dx = q->x + q->w / 2 - o->x - o->w / 2;
            if (dy < 0) {
                dy = -dy;
            }
            if (dx < 0) {
                dx = -dx;
            }
            VAR[a] = dx + dy > 254 ? 254 : dx + dy;
            break;
        }
        /* NAGI: view/obj_cycle.c */
        case CMD_STOP_CYCLING:
            NEXT_OBJECT();
            o->flags &= ~O_CYCLE;
            break;
        case CMD_START_CYCLING:
            NEXT_OBJECT();
            o->flags |= O_CYCLE;
            break;
        case CMD_NORMAL_CYCLE:
            NEXT_OBJECT();
            o->cycle = CY_NORMAL;
            o->flags |= O_CYCLE;
            break;
        case CMD_END_OF_LOOP:
        case CMD_REVERSE_LOOP:
            NEXT_OBJECT();
            o->cycle = op == CMD_END_OF_LOOP ? CY_END : CY_REVEND;
            o->flags |= O_UPDATE | O_CYCLE | O_SKIPUPDATE;
            flag_clear(o->loop_flag = *pc++);
            break;
        case CMD_REVERSE_CYCLE:
            NEXT_OBJECT();
            o->cycle = CY_REVERSE;
            o->flags |= O_CYCLE;
            break;
        case CMD_CYCLE_TIME:
            NEXT_OBJECT();
            o->cycle_time = o->cycle_count = VAR[*pc++];
            break;
        /* NAGI: view/obj_motion_cmd.c */
        case CMD_STOP_MOTION:
            NEXT_OBJECT();
            o->dir = 0;
            o->motion = MT_NORMAL;
            if (o == objs) {
                VAR[V_DIR] = 0;
                st.ego_control = 0;
            }
            break;
        case CMD_START_MOTION:
            NEXT_OBJECT();
            o->motion = MT_NORMAL;
            if (o == objs) {
                VAR[V_DIR] = 0;
                st.ego_control = 1;
            }
            break;
        case CMD_STEP_SIZE:
            NEXT_OBJECT();
            o->step_size = VAR[*pc++];
            break;
        case CMD_STEP_TIME:
            NEXT_OBJECT();
            o->step_time = o->step_count = VAR[*pc++];
            break;
        case CMD_MOVE_OBJ:
            NEXT_OBJECT();
            pc += 4;
            move_to(o, pc[-4], pc[-3], pc[-2], pc[-1]);
            break;
        case CMD_MOVE_OBJ_V:
            NEXT_OBJECT();
            pc += 4;
            move_to(o, VAR[pc[-4]], VAR[pc[-3]], VAR[pc[-2]], pc[-1]);
            break;
        case CMD_FOLLOW_EGO:
            NEXT_OBJECT();
            a = *pc++;
            b = *pc++;
            o->motion = MT_FOLLOW;
            o->follow_step = a <= o->step_size ? o->step_size : a;
            o->follow_flag = b;
            flag_clear(b);
            o->follow_count = 255;
            o->flags |= O_UPDATE;
            break;
        case CMD_WANDER:
            NEXT_OBJECT();
            if (o == objs) {
                st.ego_control = 0;
            }
            o->motion = MT_WANDER;
            o->flags |= O_UPDATE;
            break;
        case CMD_NORMAL_MOTION:
            NEXT_OBJECT();
            o->motion = MT_NORMAL;
            break;
        case CMD_SET_DIR:
            NEXT_OBJECT();
            o->dir = VAR[*pc++];
            break;
        case CMD_GET_DIR:
            NEXT_OBJECT();
            VAR[*pc++] = o->dir;
            break;
        /* NAGI: view/obj_block.c */
        case CMD_IGNORE_BLOCKS:
            NEXT_OBJECT();
            o->flags |= O_BLOCKIGNORE;
            break;
        case CMD_OBSERVE_BLOCKS:
            NEXT_OBJECT();
            o->flags &= ~O_BLOCKIGNORE;
            break;
        case CMD_BLOCK:
            st.block = 1;
            st.block_x1 = *pc++;
            st.block_y1 = *pc++;
            st.block_x2 = *pc++;
            st.block_y2 = *pc++;
            break;
        case CMD_UNBLOCK:
            st.block = 0;
            break;
        /* NAGI: objects.c */
        case CMD_GET:
            item_room[*pc++ & 127] = 255;
            break;
        case CMD_GET_V:
            item_room[VAR[*pc++] & 127] = 255;
            break;
        case CMD_DROP:
            item_room[*pc++ & 127] = 0;
            break;
        case CMD_PUT:
            a = *pc++;
            b = *pc++;
            item_room[a & 127] = VAR[b];
            break;
        case CMD_PUT_V:
            a = *pc++;
            b = *pc++;
            item_room[VAR[a] & 127] = VAR[b];
            break;
        case CMD_GET_ROOM_V:
            a = *pc++;
            b = *pc++;
            VAR[b] = item_room[VAR[a] & 127];
            break;
        /* NAGI: sound/sound_base.c */
        case CMD_SOUND:
            a = *pc++;
            b = *pc++;
            sound_play(a, b);
            break;
        case CMD_STOP_SOUND:
            sound_stop();
            break;
        /* NAGI: ui/msg.c */
        case CMD_PRINT:
            message(logic_text(*pc++));
            break;
        case CMD_PRINT_V:
            message(logic_text(VAR[*pc++]));
            break;
        case CMD_DISPLAY:
            a = *pc++;
            b = *pc++;
            c = *pc++;
            display(a, b, c);
            break;
        case CMD_DISPLAY_V:
            a = *pc++;
            b = *pc++;
            c = *pc++;
            display(VAR[a], VAR[b], VAR[c]);
            break;
        /* NAGI: ui/agi_text.c */
        case CMD_CLEAR_LINES:
            a = *pc++;
            b = *pc++;
            c = *pc++;
            if (b < a) {
                b = a;
            }
            clear_cells(a, 0, b, 39, text_mode ? 0 : c ? 15 : 0);
            break;
        case CMD_TEXT_SCREEN:
            text_screen();
            break;
        case CMD_GRAPHICS:
            graphics();
            break;
        case 108: {
            const char *s = logic_text(*pc++);
            st.cursor = s ? *s : 0;
            break;
        }
        case CMD_SET_TEXT_ATTRIBUTE:
            a = *pc++;
            b = *pc++;
            text_color(a, b);
            break;
        /* NAGI: cmd_misc.c */
        case CMD_SHAKE_SCREEN:
            a = *pc++;
            for (a *= 8; a; a--) {
                hw_shake(a & 1 ? 4 : -4);
                hw_wait();
                hw_wait();
            }
            hw_shake(0);
            break;
        /* NAGI: ui/agi_text.c */
        case CMD_CONFIGURE_SCREEN:
            st.row_min = *pc++;
            st.input_row = *pc++;
            st.status_row = *pc++;
            break;
        /* NAGI: ui/status.c */
        case CMD_STATUS_LINE_ON:
            st.status_on = 1;
            status_line();
            break;
        case CMD_STATUS_LINE_OFF:
            st.status_on = 0;
            if (!text_mode) {
                clear_cells(st.status_row, 0, st.status_row, 39, 0);
            }
            break;
        /* NAGI: agi_string.c */
        case CMD_SET_STRING:
            a = *pc++;
            b = *pc++;
            if (a < STRINGS) {
                copy_string(st.string[a], logic_text(b), 40);
            }
            break;
        case CMD_GET_STRING:
            a = *pc++;
            string_in(a < STRINGS ? a : 0);
            break;
        case CMD_WORD_TO_STRING:
            a = *pc++;
            b = *pc++;
            if (a < STRINGS) {
                copy_string(st.string[a], b < said_total ? said[b] : "", 40);
            }
            break;
        /* NAGI: ui/parse.c */
        case CMD_PARSE:
            a = *pc++;
            flag_clear(F_COMMAND);
            flag_clear(F_ACCEPTED);
            if (a < 12) {
                parse(st.string[a]);
            }
            break;
        /* NAGI: agi_string.c */
        case CMD_GET_NUM:
            a = *pc++;
            b = *pc++;
            number_in(a, b);
            break;
        /* NAGI: ui/cmd_input.c */
        case CMD_PREVENT_INPUT:
            st.input_on = 0;
            cursor_hide();
            if (!text_mode) {
                clear_cells(st.input_row, 0, st.input_row, 39, 0);
            }
            break;
        case CMD_ACCEPT_INPUT:
            st.input_on = 1;
            input_redraw();
            break;
        case 121: {
            u16 k = LE(pc), i;
            pc += 2;
            a = *pc++;
            for (i = 0; i < KEYS && st.keys[i].key && st.keys[i].key != k; i++)
                ;
            if (i < KEYS) {
                st.keys[i].key = k;
                st.keys[i].num = a;
            }
            break;
        }
        /* NAGI: picture/pic_add.c */
        case CMD_ADD_TO_PIC:
        case 123: {
            u8 v[7];
            for (u16 i = 0; i < 7; i++) {
                v[i] = op == CMD_ADD_TO_PIC ? *pc++ : VAR[*pc++];
            }
            pic_add(v);
            if (shown_pic.count < 40) {
                memcpy(shown_pic.extra[shown_pic.count++], v, 7);
            }
            break;
        }
        /* NAGI: ui/status.c */
        case CMD_STATUS:
            inventory();
            break;
        /* NAGI: state_io.c */
        case CMD_SAVE_GAME:
            clock_stopped = true;
            save_game();
            clock_stopped = false;
            break;
        case 126: {
            clock_stopped = true;
            bool yes = restore_game();
            if (yes) {
                restored();
            }
            clock_stopped = false;
            if (yes) {
                return false;
            }
            break;
        }
        case CMD_INIT_DISK:
        case CMD_INIT_JOY:
        case CMD_TOGGLE_MONITOR:
        case CMD_TRACE_ON:
        case CMD_OPEN_DIALOGUE:
        case CMD_CLOSE_DIALOGUE:
        case CMD_HOLD_KEY:
        case CMD_HIDE_MOUSE:
        case CMD_SHOW_MOUSE:
        case CMD_RELEASE_KEY:
        case CMD_ADJ_EGO_MOVE_TO_XY:
        case CMD_PUSH_SCRIPT:
        case CMD_POP_SCRIPT:
            break;
        case CMD_RESTART_GAME:
            if (flag_test(F_AUTORESTART) ||
                message(keyed(
                    "Press B to restart\nthe game.\n\nPress START to continue\nthis game.",
                    "Press ENTER to restart\nthe game.\n\nPress ESC to continue\nthis game."))) {
                bool s = flag_test(F_SOUND);
                input_cancel();
                restart();
                flag_set(F_RESTART);
                if (s) {
                    flag_set(F_SOUND);
                }
                menu_enable_all();
                return false;
            }
            break;
        /* NAGI: obj_show.c */
        case CMD_SHOW_OBJ:
        case 162: {
            a = *pc++;
            if (op == CMD_SHOW_OBJ_V) {
                a = VAR[a];
            }
            const u8 *v = resource(D_VIEW, a);
            if (v) {
                view_show(a, true);
                message(LE(v + 3) ? (const char *)v + LE(v + 3) : "");
                view_show(a, false);
            }
            break;
        }
        /* NAGI: sys/rand.c */
        case CMD_RANDOM:
            a = *pc++;
            b = *pc++;
            c = *pc++;
            VAR[c] = b > a ? random_number() % (b - a + 1) + a : a;
            break;
        /* NAGI: view/obj_motion_cmd.c */
        case CMD_PROGRAM_CONTROL:
            st.ego_control = 0;
            break;
        case CMD_PLAYER_CONTROL:
            st.ego_control = 1;
            objs->motion = MT_NORMAL;
            break;
        case CMD_OBJ_STATUS_V:
            pc++;
            break;
        /* NAGI: ui/events.c */
        case CMD_QUIT:
            a = *pc++;
            if (a == 1 || message(keyed("Press B to quit.\nPress START to keep playing.",
                                        "Press ENTER to quit.\nPress ESC to keep playing."))) {
                sound_stop();
                leave();
                restart();
                flag_set(F_SOUND);
                menu_enable_all();
                text_reset();
                return false;
            }
            break;
        case CMD_SHOW_MEM:
            break;
        /* NAGI: base.c */
        case CMD_PAUSE:
            clock_stopped = true;
            sound_stop();
            message(keyed("      Game paused.\nPress B to continue.",
                          "      Game paused.\nPress ENTER to continue."));
            clock_stopped = false;
            break;
        /* NAGI: ui/cmd_input.c */
        case CMD_ECHO_LINE:
            input_echo();
            break;
        case CMD_CANCEL_LINE:
            input_cancel();
            break;
        /* NAGI: cmd_misc.c */
        case CMD_VERSION:
            message("AGI on the Mega Drive.");
            break;
        /* NAGI: agi_string.c */
        case CMD_SET_GAME_ID:
            pc++;
            break;
        /* NAGI: logic/logic_base.c */
        case CMD_SET_SCAN_START:
            scan[current_logic] = pc - code_of(current_logic);
            break;
        case CMD_RESET_SCAN_START:
            scan[current_logic] = 0;
            break;
        /* NAGI: view/obj_position.c */
        case CMD_REPOSITION_TO:
            NEXT_OBJECT();
            o->x = *pc++;
            o->y = *pc++;
            o->flags |= O_REPOS;
            shuffle(o);
            break;
        case CMD_REPOSITION_TO_V:
            NEXT_OBJECT();
            o->x = VAR[*pc++];
            o->y = VAR[*pc++];
            o->flags |= O_REPOS;
            shuffle(o);
            break;
        /* NAGI: trace.c */
        case CMD_TRACE_INFO:
            pc += 3;
            break;
        /* NAGI: ui/msg.c */
        case CMD_PRINT_AT:
            print_at(*pc++);
            break;
        case CMD_PRINT_AT_V:
            print_at(VAR[*pc++]);
            break;
        /* NAGI: ui/agi_text.c */
        case CMD_CLEAR_TEXT_RECT:
            pc += 5;
            clear_cells(pc[-5], pc[-4], pc[-3], pc[-2], text_mode ? 0 : pc[-1] ? 15 : 0);
            break;
        /* NAGI: picture/pic_res.c */
        case CMD_SET_UPPER_LEFT:
            pc += 2;
            break;
        /* NAGI: ui/menu.c */
        case CMD_SET_MENU:
            menu_add(logic_text(*pc++));
            break;
        case CMD_SET_MENU_ITEM:
            a = *pc++;
            b = *pc++;
            menu_item(logic_text(a), b);
            break;
        case CMD_SUBMIT_MENU:
            menu_done();
            break;
        case CMD_ENABLE_ITEM:
            menu_enable(*pc++, true);
            break;
        case CMD_DISABLE_ITEM:
            menu_enable(*pc++, false);
            break;
        case 161: {
            bool on = cursor_hide();
            menu_run();
            if (control[CTRL_PLAY]) {
                control[CTRL_PLAY] = 0;
                point_choose(false);
            }
            if (on) {
                cursor_show();
            }
        } break;
        /* NAGI: logic/arithmetic.c */
        case CMD_MULT_N:
            a = *pc++;
            b = *pc++;
            VAR[a] *= b;
            break;
        case CMD_MULT_V:
            a = *pc++;
            b = *pc++;
            VAR[a] *= VAR[b];
            break;
        case CMD_DIV_N:
            a = *pc++;
            b = *pc++;
            if (b) {
                VAR[a] /= b;
            }
            break;
        case CMD_DIV_V:
            a = *pc++;
            b = *pc++;
            if (VAR[b]) {
                VAR[a] /= VAR[b];
            }
            break;
        /* NAGI: ui/msg.c */
        case CMD_CLOSE_WINDOW:
            window_close();
            break;
        case CMD_ALLOW_MENU:
            pc++;
            break;
        case CMD_FENCE_MOUSE:
            pc += 4;
            break;
        case CMD_MOUSE_POSN:
            pc += 2;
            break;
        default:
            fail("no command", op);
        }
    }
}

/* NAGI: logic/logic_base.c, logic_call() */
static bool call_logic(u8 n) {
    const u8 *back = pc;
    u8 was = current_logic;
    bool here = loaded[n >> 5] >> (n & 31) & 1;
    if (++depth > 20) {
        fail("scripts too deep", n);
    }
    if (!here) {
        scan[n] = 0;
    }
    current_logic = n;
    pc = code_of(n) + scan[n];
    bool ok = run_code();
    if (ok && !here) {
        scan[n] = 0;
    }
    current_logic = was;
    pc = back;
    depth--;
    return ok;
}

extern volatile u16 asked;
volatile u8 test_room;
volatile u16 turn_worst, turns;

void agi_main(void) {
    hw_start();
    memset(&st, 0, sizeof st);
    st.input_row = 23;
    st.status_row = 21;
    st.row_min = 1;
    st.text_fg = 15;
    restart();
    flag_set(F_SOUND);
    menu_reset();
    text_reset();
#if CONTROLS == 0
    point_choose(true);
#else
    icons_on = CONTROLS != 2;
#endif
    for (u16 last = hw_ticks;;) {
        memset(control, 0, 256);
        flag_clear(F_COMMAND);
        flag_clear(F_ACCEPTED);
        VAR[V_KEY] = VAR[V_BADWORD] = 0;
        do {
            hw_wait();
            while (!flag_test(F_COMMAND)) {
                if (!handle(event())) {
                    break;
                }
            }
        } while ((u16)(hw_ticks - last) < VAR[V_DELAY]);
        last = hw_ticks;
        u16 began = hw_blanks, windows = asked;
#ifdef REPLAY
        turn_began = began;
#endif
#if CONTROLS == 3
        static bool keyboard;
        if (kb_there != keyboard) {
            keyboard = kb_there;
            icons_on = !keyboard;
        }
#endif
        point_walk();
        if (!st.ego_control) {
            VAR[V_DIR] = objs->dir;
        } else {
            objs->dir = VAR[V_DIR];
        }
        if (test_room) {
            new_room(test_room);
            test_room = 0;
        }
        directions();
        u8 score = VAR[V_SCORE];
        bool sound = flag_test(F_SOUND);
        while (depth = 0, !call_logic(0)) {
            VAR[V_BADWORD] = VAR[V_OBJBORDER] = VAR[V_OBJECT] = 0;
            flag_clear(F_COMMAND);
            score = VAR[V_SCORE];
        }
        picker_turn();
        objs->dir = VAR[V_DIR];
        if (score != VAR[V_SCORE] || sound != flag_test(F_SOUND)) {
            status_line();
        }
        VAR[V_OBJBORDER] = VAR[V_OBJECT] = 0;
        flag_clear(F_NEWROOM);
        flag_clear(F_RESTART);
        flag_clear(F_RESTORE);
        if (!text_mode) {
            update();
        }
        began = hw_blanks - began;
        turns++;
        if (windows == asked && began > turn_worst) {
            turn_worst = began;
        }
    }
}
