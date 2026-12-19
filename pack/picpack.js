/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 */
'use strict';

const W = 160;

function packPic(s) {
  const o = [];
  let i = 0, lit = [];
  const flush = () => {
    while (lit.length) {
      const k = lit.splice(0, 64);
      o.push(k.length - 1, ...k);
    }
  };
  while (i < s.length) {
    let a = 0, r = 1;
    while (i >= W && i + a < s.length && a < 16384 && s[i + a] === s[i + a - W])
      a++;
    while (i + r < s.length && r < 64 && s[i + r] === s[i])
      r++;
    if (a >= 2 && a >= r) {
      flush();
      if (a > 64)
        o.push(0xc0 | a - 1 >> 8, a - 1 & 255);
      else
        o.push(0x80 | a - 1);
      i += a;
    } else if (r >= 3) {
      flush();
      o.push(0x40 | r - 1, s[i]);
      i += r;
    } else
      lit.push(s[i++]);
  }
  flush();
  return Buffer.from(o);
}

function unpackPic(b) {
  const s = new Uint8Array(W * 168);
  let i = 0, p = 0;
  while (i < s.length) {
    const t = b[p++];
    let n = t & 63;
    if (t < 0x40)
      for (n++; n; n--)
        s[i++] = b[p++];
    else if (t < 0x80) {
      const v = b[p++];
      for (n++; n; n--)
        s[i++] = v;
    } else {
      if (t >= 0xc0)
        n = n << 8 | b[p++];
      for (n++; n; n--, i++)
        s[i] = s[i - W];
    }
  }
  return s;
}

module.exports = {
  packPic,
  unpackPic
};
