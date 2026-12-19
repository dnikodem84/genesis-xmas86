/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 */
'use strict';

const {ICONS} = require('../data/icons');

function parser(all) {
  const ids = new Map(all.map(w => [w.word, w.id]));
  return t => {
    const w = t.toLowerCase().replace(/['`\-"]/g, '').split(/[ ,.?!();:[\]{}]+/).filter(Boolean),
          out = [];
    for (let i = 0; i < w.length;) {
      let n = w.length - i;
      while (n && !ids.has(w.slice(i, i + n).join(' ')))
        n--;
      if (!n) {
        if (w[i] === 'a' || w[i] === 'i') {
          i++;
          continue;
        }
        return null;
      }
      const id = ids.get(w.slice(i, i + n).join(' '));
      if (id)
        out.push(id);
      i += n;
    }
    return out;
  };
}

const matches = (p, s) => {
  for (let i = 0; i < p.length; i++) {
    if (p[i] === 9999)
      return true;
    if (i >= s.length || p[i] !== 1 && p[i] !== s[i])
      return false;
  }
  return p.length === s.length;
};

function makeSpots(defs, {heard, all, pics}) {
  const parse = parser(all), out = [Buffer.alloc(512)], made = new Map(), used = new Map();
  let at = 512;
  const add = b => {
    const a = at;
    if (b.length & 1)
      b = Buffer.concat([b, Buffer.alloc(1)]);
    out.push(b);
    at += b.length;
    if (at > 65535)
      throw Error('too many places');
    return a;
  };
  const once = b => {
    const k = b.toString('hex');
    if (!made.has(k))
      made.set(k, add(b));
    return made.get(k);
  };
  const text = s => once(Buffer.from(s + '\0', 'latin1')), be16 = (...a) => {
    const b = Buffer.alloc(a.length * 2);
    a.forEach((v, i) => b.writeUInt16BE(v, i * 2));
    return b;
  };
  const wrong = [], told = new Set();
  const KIND = {
    v: {'=': 0, '!': 1, '<': 2, '>': 3},
    f: 4,
    '!f': 5,
    has: 6,
    '!has': 7,
    here: 8,
    '!here': 9,
    into: 10,
    num: 11
  };
  const when = w => {
    if (!w)
      return [0, 0, 255];
    let m = /^v(\d+)([=!<>])(\d+)$/.exec(w);
    if (m)
      return [+m[1], +m[3], KIND.v[m[2]]];
    m = /^(!?(?:f|has|here)|into|num)(\d+)$/.exec(w);
    if (!m)
      throw Error('when? ' + w);
    return [+m[2], 0, KIND[m[1]]];
  };
  if (defs)
    for (const [room, def] of Object.entries(defs.rooms)) {
      const asked = heard(+room), spots = def.spots || def, asks = def.asks || [];
      used.set(+room, new Set());
      const knows = s => {
        if (s.endsWith('~'))
          return true;
        const p = parse(s), hit = p && asked.filter(q => matches(q, p));
        if (!hit || !hit.length)
          return false;
        hit.forEach(q => used.get(+room).add(q.join()));
        return s.length < 37;
      };
      const flagNo = n => typeof n === 'string' ? +n.slice(1) : n || 0;

      const list = (what, of, near = 0, free) => {
        const l = (typeof what === 'string' ? [['', what]] : what).filter(Boolean);
        for (const [, s] of l)
          if (!free && !knows(s))
            wrong.push(`room ${room}, ${of}: "${s}" ${
                parse(s) ? 'is not listened for' : 'has a word that the game does not know'}`);
        if (l.length > 12)
          wrong.push(`room ${room}, ${of}: too many choices`);
        return l.length ? once(Buffer.concat([
          be16(l.length), ...l.map(([label, s, w, n]) => Buffer.concat([
            Buffer.from([...when(w), flagNo(n ?? near)]), be16(text(label), text(s))
          ]))
        ])) :
                          0;
      };
      const first = (...s) => s.find(knows), exactly = s => {
        const p = parse(s);
        return p && asked.some(q => q.length === p.length && q.every((v, i) => v === p[i])) &&
            knows(s);
      };
      const pic = pics.get(+room), w = 7;
      const block = spots.map(p => {
        if (p.stand && pic) {
          const x = p.stand[0] & ~1, y = p.stand[1] | 1;
          for (let i = 0; i < w; i++)
            if (pic[y * 160 + x + i] >> 4 < 3) {
              wrong.push(`room ${room}, ${p.name}: he cannot stand at ${x},${y}`);
              break;
            }
        }
        const n = p.is, acts = [
          p.look || first('look ' + n, 'look in ' + n), p.hand || first('get ' + n, 'use ' + n),
          p.talk || first('talk ' + n), p.zip || first('pee on ' + n)
        ];
        const items = [];
        for (const [i, [word, self]] of Object.entries(defs.items))
          items[i] = p.obj === 0 ?
              list(
                  (p.with || {})[i] || self.filter(([, s]) => {
                    const ok = knows(s);
                    if (ok)
                      told.add(s);
                    return ok;
                  }),
                  p.name) :
              list(
                  (p.with || {})[i] ||
                      (p.who ? [`give ${word} ${n}`, `give ${n} ${word}`] : [`use ${word} ${n}`])
                          .find(exactly) ||
                      first(
                          ...(p.who ? [`give ${word} ${n}`] : []), `use ${word}`, `give ${word}`,
                          `look ${word}`) ||
                      [],
                  p.name, (p.with || {})[i] ? p.near : 0);
        const b = Buffer.from([
          ...(p.at || [0, 0, 0, 0]), p.obj ?? 255, p.view ?? 255, ...(p.stand || [0, 0]),
          ...when(p.when), 0
        ]);
        return Buffer.concat([
          b,
          be16(
              text(p.name), ...acts.map((a, i) => {
                if (!a) {
                  wrong.push(`room ${room}, ${p.name}: nothing for icon ${i}`);
                  return 0;
                }
                return list(a, p.name, i ? p.near : 0);
              }),
              once(be16(...Array.from({length: 32}, (_, i) => items[i] || 0))))
        ]);
      });
      const questions = asks.map(a => Buffer.concat([
        Buffer.from(
            [...when(a.when),
             a.key      ? 3 :
                 a.menu ? 2 :
                          +!!a.text]),
        be16(text(a.title), list(a.list, a.title, 0, a.text || a.key))
      ]));
      out[0].writeUInt16BE(
          add(Buffer.concat([
            be16(block.length), ...block, be16(asks.length), ...questions,
            Buffer.from([...when(def.via && def.via[0]), ...(def.via ? def.via[1] : [0, 0]), 0])
          ])) |
              (def.icons === false ? 1 : 0),
          room * 2);
    }
  if (defs)
    for (const [i, [, self]] of Object.entries(defs.items))
      for (const [, s] of self)
        if (!told.has(s))
          wrong.push(`thing ${i}: "${s}" is not listened for anywhere`);
  if (wrong.length)
    throw Error(wrong.join('\n'));
  if (defs)
    out[0].writeUInt16BE(defs.far, 0);
  return {data: Buffer.concat(out), used};
}

const PICTURE_W = 32, PICTURE_H = 24, FRAME = 4;

function firstCel(view) {
  const loop = view.readUInt16LE(5), at = loop + view.readUInt16LE(loop + 1), w = view[at],
        h = view[at + 1], clear = view[at + 2] & 15, px = new Uint8Array(w * h).fill(clear);
  let p = at + 3;
  for (let y = 0; y < h; y++) {
    for (let x = 0, q; (q = view[p++]);) {
      for (let n = q & 15; n; n--, x++) {
        if (x < w) {
          px[y * w + x] = q >> 4;
        }
      }
    }
  }
  return {w, h, px, clear};
}

function shrink({w, h, px, clear}) {
  const out = new Uint8Array(PICTURE_W * PICTURE_H).fill(FRAME), ground = px[w + 1],
        sourceW = (w - 2) * 2, sourceH = h - 2, innerW = PICTURE_W - 2, innerH = PICTURE_H - 2;
  const at = (x, y) => {
    const v = px[(y + 1) * w + (x >> 1) + 1];
    return v === clear ? ground : v;
  };
  for (let y = 0; y < innerH; y++) {
    for (let x = 0; x < innerW; x++) {
      const x0 = x * sourceW / innerW, x1 = (x + 1) * sourceW / innerW, y0 = y * sourceH / innerH,
            y1 = (y + 1) * sourceH / innerH, weight = new Float64Array(16);
      for (let b = Math.floor(y0); b < y1; b++) {
        for (let a = Math.floor(x0); a < x1; a++) {
          const part =
              (Math.min(a + 1, x1) - Math.max(a, x0)) * (Math.min(b + 1, y1) - Math.max(b, y0));
          if (part > 0) {
            weight[at(a, b)] += part;
          }
        }
      }
      weight[ground] /= 2;
      let best = 0;
      for (let i = 1; i < 16; i++) {
        if (weight[i] > weight[best]) {
          best = i;
        }
      }
      out[(y + 1) * PICTURE_W + x + 1] = best;
    }
  }
  return out;
}

function framed(rows) {
  const out = new Uint8Array(PICTURE_W * PICTURE_H).fill(FRAME);
  rows.forEach((row, y) => [...row].forEach((c, x) => {
    out[(y + 1) * PICTURE_W + x + 1] = parseInt(c, 16);
  }));
  return out;
}

function cutOut(card) {
  const ground = card[PICTURE_W + 1], out = Uint8Array.from(card, v => v === 0 ? 3 : v),
        gone = new Uint8Array(card.length), todo = [];
  for (let i = 0; i < card.length; i++) {
    const x = i % PICTURE_W, y = i / PICTURE_W | 0;
    if (!x || !y || x === PICTURE_W - 1 || y === PICTURE_H - 1) {
      gone[i] = 1;
      todo.push(i);
    }
  }
  while (todo.length) {
    const i = todo.pop(), x = i % PICTURE_W;
    for (const j
             of [x ? i - 1 : -1, x < PICTURE_W - 1 ? i + 1 : -1, i - PICTURE_W, i + PICTURE_W]) {
      if (j >= 0 && j < card.length && !gone[j] && card[j] === ground) {
        gone[j] = 1;
        todo.push(j);
      }
    }
  }
  return out.map((v, i) => gone[i] ? 0 : v);
}

function tiles(pixels) {
  const b = Buffer.alloc(PICTURE_W * PICTURE_H / 2);
  for (let t = 0; t < 12; t++) {
    for (let y = 0; y < 8; y++) {
      for (let x = 0; x < 4; x++) {
        const at = ((t % 3) * 8 + y) * PICTURE_W + (t / 3 | 0) * 8 + x * 2;
        b[t * 32 + y * 4 + x] = pixels[at] << 4 | pixels[at + 1];
      }
    }
  }
  return b;
}

function itemPictures(defs, views) {
  const of = defs && defs.pictures, cards = [];
  if (of) {
    for (const [i, view] of Object.entries(of.views)) {
      cards[i] = shrink(firstCel(views.get(view)));
    }
    for (const [i, rows] of Object.entries(of.drawn)) {
      cards[i] = framed(rows);
    }
  }
  const count = Buffer.alloc(2);
  count.writeUInt16BE(cards.length ? cards.length - 1 : 0);
  return Buffer.concat([
    count,
    ...cards.slice(1).map(
        card => card ? Buffer.concat([tiles(card.map(v => v === 0 ? 3 : v)), tiles(cutOut(card))]) :
                       Buffer.alloc(PICTURE_W * PICTURE_H))
  ]);
}

const icons = (defs, views) => Buffer.concat([
  ...ICONS.map(({rows}) => {
    const b = Buffer.alloc(128);
    for (let t = 0; t < 4; t++)
      for (let y = 0; y < 8; y++)
        for (let x = 0; x < 4; x++) {
          const r = rows[t % 2 * 8 + y], c = (t >> 1) * 8 + x * 2;
          b[t * 32 + y * 4 + x] = parseInt(r[c], 16) << 4 | parseInt(r[c + 1], 16);
        }
    return b;
  }),
  Buffer.from(ICONS.flatMap(i => i.tip)), itemPictures(defs, views)
]);
module.exports = {
  makeSpots,
  icons,
  itemPictures
};
