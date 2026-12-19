/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 */
'use strict';

function readDisk(d) {
  if (d.readUInt16LE(11) !== 512 && d[510] === 0x55 && d[511] === 0xaa &&
      [1, 4, 6, 14].includes(d[0x1c2]))
    d = d.subarray(d.readUInt32LE(0x1c6) * 512);
  const bps = d.readUInt16LE(11), spc = d[13], res = d.readUInt16LE(14), nf = d[16],
        nr = d.readUInt16LE(17), spf = d.readUInt16LE(22);
  if (bps !== 512 || !spc || !nf || !nr || !spf)
    throw new Error('not a FAT12 or FAT16 disk image');
  const fat = res * bps, root = fat + nf * spf * bps, data = root + nr * 32, files = new Map();
  const sectors = d.readUInt16LE(19) || d.readUInt32LE(32),
        fat16 = (sectors - data / bps) / spc >= 4085;
  const next = c => {
    if (fat16) {
      const v = d.readUInt16LE(fat + c * 2);
      return v >= 0xfff0 ? 0 : v;
    }
    const v = next12(c);
    return v >= 0xff0 ? 0 : v;
  };
  const next12 = c => {
    const v = d.readUInt16LE(fat + (c * 3 >> 1));
    return c & 1 ? v >> 4 : v & 0xfff;
  };
  for (let i = 0; i < nr; i++) {
    const e = d.subarray(root + i * 32, root + i * 32 + 32);
    if (e[0] === 0)
      break;
    if (e[0] === 0xe5 || e[11] & 0x18)
      continue;
    const ext = e.toString('latin1', 8, 11).trim();
    const name = e.toString('latin1', 0, 8).trim() + (ext ? '.' + ext : '');
    const size = e.readUInt32LE(28), out = [];
    let c = e.readUInt16LE(26), got = 0;
    while (c >= 2 && got < size) {
      const at = data + (c - 2) * spc * bps;
      out.push(d.subarray(at, at + spc * bps));
      got += spc * bps;
      c = next(c);
    }
    if (got < size)
      throw new Error(`${name}: its chain of clusters is too short`);
    files.set(name.toUpperCase(), Buffer.concat(out).subarray(0, size));
  }
  return files;
}

module.exports = {readDisk};
