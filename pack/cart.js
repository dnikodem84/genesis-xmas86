/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 */
'use strict';

const MB = 1 << 20, kb = n => Math.ceil(n / 1024).toLocaleString('en') + ' KB';
const TARGET = {
  id: 'cart',
  label: 'Target cartridge',
  default: 'auto',
  choices: [
    ['auto', 'Automatic', 'The smallest that the ROM fits.'],
    ['2', '2 MB', 'Saves games. The ROM has to fit 2 MB.'],
    [
      '4', '4 MB',
      'Holds twice as much. It has no save memory, unless it has a save mapper (below).'
    ]
  ]
};
const SAVE = {
  id: 'save',
  label: 'Saved games',
  default: 'auto',
  choices: [
    ['auto', 'Automatic', 'Saves on a 2 MB cartridge, not on a 4 MB one.'],
    ['battery', '2 MB cartridge with save memory', 'The ROM has to fit 2 MB.'],
    [
      'mapper', 'Cartridge with a save mapper',
      'Up to 4 MB. The cartridge switches between ROM and save memory at $A130F1.'
    ],
    ['none', 'No saving', 'For any 2 or 4 MB cartridge. The game never touches save memory.']
  ]
};
const NAME = def => ({
  id: 'name',
  label: 'Name in the ROM',
  default: def,
  text: 48,
  help: 'What a flash cartridge\'s menu or a programmer shows.'
});

function wrong(spec, from) {
  for (const o of spec) {
    const v = from[o.id];
    if (v === undefined)
      continue;
    if (o.choices && !o.choices.some(c => c[0] === v))
      return `${o.label}: one of ${o.choices.map(c => c[0]).join(', ')}`;
    if (!o.choices && (!v.trim() || v.length > o.text || !/^[\x20-\x7e]+$/.test(v)))
      return `${o.label}: plain letters, at most ${o.text}`;
  }
  return '';
}

const target = from => +from.cart || 0,
      limit = from => target(from) === 2 || from.save === 'battery' ? 2 * MB : 4 * MB;

function finish(raw, from) {
  const used = raw.length, asked = from.save || 'auto',
        save = asked !== 'auto'            ? asked :
      used <= 2 * MB && target(from) !== 4 ? 'battery' :
                                             'none';
  if (target(from) === 4 && save === 'battery')
    throw new Error(
        'a 4 MB cartridge has no save memory of that kind. Choose a save mapper, no saving, or the 2 MB cartridge.');
  if (used > limit(from))
    throw new Error(`the ROM would be ${kb(used)}, and the cartridge holds ${kb(limit(from))}.`);
  let size = 1 << 17;
  while (size < used)
    size += 1 << 17;
  const rom = Buffer.concat([raw, Buffer.alloc(size - used, 255)]),
        cart = target(from) || (used <= 2 * MB ? 2 : 4);
  rom.writeUInt32BE(size - 1, 0x1a4);
  if (save === 'none')
    rom.fill(' ', 0x1b0, 0x1bc);
  if (from.name)
    for (const at of [0x120, 0x150])
      rom.write(from.name.padEnd(48), at, 48, 'latin1');
  checksum(rom);
  const words = {
    battery: 'needs a 2 MB cartridge with save memory',
    mapper: `needs a cartridge with a save mapper ($A130F1) and ${cart} MB of ROM`,
    none: `needs a ${cart} MB cartridge; it does not save`
  }[save];
  const why = asked !== 'auto' || save !== 'none' ?
      '' :
      used <= 2 * MB ?
      'It would fit the 2 MB cartridge, which can save.' :
      'It is over 2 MB, so it cannot save on a 2 MB cartridge. A save mapper can save at this size.';
  return {
    rom,
    report: {used, size, cart, save, words, free: (save === 'battery' ? 2 : cart) * MB - used, why}
  };
}

function checksum(rom) {
  let sum = 0;
  for (let i = 0x200; i + 1 < rom.length; i += 2)
    sum = sum + rom.readUInt16BE(i) & 0xffff;
  rom.writeUInt16BE(sum, 0x18e);
}

module.exports = {
  TARGET,
  SAVE,
  NAME,
  wrong,
  limit,
  finish,
  checksum,
  kb
};
