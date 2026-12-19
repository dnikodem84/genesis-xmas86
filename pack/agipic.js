/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 * Derived from NAGI, Copyright (c) 2001-2017 Nick Sonneveld, Gareth McMullin,
 * Ritchie Swann. See LICENSE.
 */
'use strict';

const W = 160, H = 168;
/* NAGI: picture/pic_render.c */
const DISC = [
  [0x8000], [0xe000, 0xe000, 0xe000], [0x7000, 0xf800, 0xf800, 0xf800, 0x7000],
  [0x3800, 0x7c00, 0xfe00, 0xfe00, 0xfe00, 0x7c00, 0x3800],
  [0x1c00, 0x7f00, 0xff80, 0xff80, 0xff80, 0xff80, 0xff80, 0x7f00, 0x1c00],
  [0x0e00, 0x3f80, 0x7fc0, 0x7fc0, 0xffe0, 0xffe0, 0xffe0, 0x7fc0, 0x7fc0, 0x3f80, 0x1f00, 0x0e00],
  [
    0x0f80, 0x3fe0, 0x7ff0, 0x7ff0, 0xfff8, 0xfff8, 0xfff8, 0xfff8, 0xfff8, 0x7ff0, 0x7ff0, 0x3fe0,
    0x0f80
  ],
  [
    0x07c0, 0x1ff0, 0x3ff8, 0x7ffc, 0x7ffc, 0xfffe, 0xfffe, 0xfffe, 0xfffe, 0xfffe, 0x7ffc, 0x7ffc,
    0x3ff8, 0x1ff0, 0x07c0
  ]
];
const DISCS = DISC.flat(), DISC_AT = [0, 1, 4, 9, 16, 25, 37, 50];

/* NAGI: picture/pic_render.c, render_pic() */
function drawPic(b, buf, touched) {
  const s = buf || new Uint8Array(W * H).fill(0x4f);
  let p = 0, colour = -1, pri = -1, pen = 0;
  const more = () => p < b.length && b[p] < 0xf0;
  const coord = max => Math.min(b[p++], max);
  const plot = (x, y) => {
    const i = y * W + x;
    if (touched)
      touched[i] |= (colour >= 0 ? 0x0f : 0) | (pri >= 0 ? 0xf0 : 0);
    if (colour >= 0)
      s[i] = s[i] & 0xf0 | colour;
    if (pri >= 0)
      s[i] = s[i] & 0x0f | pri << 4;
  };
  /* NAGI: picture/pic_render.c, draw_line() */
  const line = (x0, y0, x1, y1) => {
    const dx = Math.abs(x1 - x0), dy = Math.abs(y1 - y0), sx = x1 < x0 ? -1 : 1,
          sy = y1 < y0 ? -1 : 1, n = Math.max(dx, dy);
    let ex = dx >= dy ? 0 : n >> 1, ey = dx >= dy ? n >> 1 : 0;
    if (dx === 0)
      ex = 0;
    if (dy === 0)
      ey = 0;
    plot(x0, y0);
    for (let i = 0; i < n; i++) {
      ey += dy;
      if (ey >= n) {
        ey -= n;
        y0 += sy;
      }
      ex += dx;
      if (ex >= n) {
        ex -= n;
        x0 += sx;
      }
      plot(x0, y0);
    }
  };
  /* NAGI: picture/sbuf_util.c, sbuff_picfill() */
  const fill = (x, y) => {
    const mask = colour >= 0 ? 0x0f : 0xf0, want = 0x4f & mask;
    if (colour < 0 && pri < 0 || (colour >= 0 ? colour === 15 : pri === 4))
      return;
    const todo = [y * W + x];
    while (todo.length) {
      const i = todo.pop();
      if ((s[i] & mask) !== want)
        continue;
      const cx = i % W;
      plot(cx, (i - cx) / W);
      if (cx > 0)
        todo.push(i - 1);
      if (cx < W - 1)
        todo.push(i + 1);
      if (i >= W)
        todo.push(i - W);
      if (i < W * (H - 1))
        todo.push(i + W);
    }
  };
  /* NAGI: picture/pic_render.c, plot_with_pen() */
  const splat = (x, y, texture) => {
    const r = pen & 7, left = Math.min(Math.max(x * 2 - r, 0), 320 - 2 * r) >> 1,
          top = Math.min(Math.max(y - r, 0), 167 - 2 * r);
    let t = texture | 1, at = DISC_AT[r];
    for (let j = 0; j <= 2 * r; j++) {
      const row = DISCS[at++];
      for (let k = 0; k <= r; k++) {
        if (!(pen & 0x10) && !(row & 0x8000 >> k * 2))
          continue;
        if (pen & 0x20) {
          t = t & 1 ? t >> 1 ^ 0xb8 : t >> 1;
          if ((t & 3) !== 2)
            continue;
        }

        const i = (top + j) * W + left + k;
        if (i < W * H)
          plot(i % W, i / W | 0);
      }
    }
  };
  while (p < b.length && b[p] !== 0xff) {
    const op = b[p++];
    if (op === 0xf0)
      colour = b[p++] & 15;
    else if (op === 0xf1)
      colour = -1;
    else if (op === 0xf2)
      pri = b[p++] & 15;
    else if (op === 0xf3)
      pri = -1;
    else if (op === 0xf4 || op === 0xf5) {
      if (!more())
        continue;
      let x = coord(159);
      if (!more())
        continue;
      let y = coord(167);
      plot(x, y);
      for (let vertical = op === 0xf4; more(); vertical = !vertical) {
        const v = coord(vertical ? 167 : 159);
        if (vertical) {
          line(x, y, x, v);
          y = v;
        } else {
          line(x, y, v, y);
          x = v;
        }
      }
    } else if (op === 0xf6 || op === 0xf7) {
      if (!more())
        continue;
      let x = coord(159);
      if (!more())
        continue;
      let y = coord(167);
      plot(x, y);
      while (more()) {
        let nx, ny;
        if (op === 0xf6) {
          nx = coord(159);
          if (!more())
            break;
          ny = coord(167);
        } else {
          const v = b[p++], dx = v >> 4 & 7, dy = v & 7;
          nx = x + (v & 0x80 ? -dx : dx) & 255;
          ny = y + (v & 8 ? -dy : dy) & 255;
          nx = Math.min(nx, 159);
          ny = Math.min(ny, 167);
        }
        line(x, y, nx, ny);
        x = nx;
        y = ny;
      }
    } else if (op === 0xf8) {
      while (more()) {
        const x = coord(159);
        if (!more())
          break;
        fill(x, coord(167));
      }
    } else if (op === 0xf9)
      pen = b[p++];
    else if (op === 0xfa) {
      while (more()) {
        let t = 0;
        if (pen & 0x20) {
          t = b[p++];
          if (!more())
            break;
        }
        const x = coord(159);
        if (!more())
          break;
        splat(x, coord(167), t);
      }
    }
  }
  return s;
}

module.exports = {
  drawPic,
  W,
  H
};
