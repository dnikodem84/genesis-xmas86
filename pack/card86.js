/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 */
'use strict';

const SHOPS = [
  'Tandy', 'CSS', 'Ingram', 'ABCO', 'Beamscope', 'Electronic Boutique', 'Micro D', 'Softsel',
  'Softkat', 'Apex', 'Navarre', 'Babbages', 'Egghead', 'Lieberman', 'First Software', 'Compucentre',
  'Silicon Valley', 'Sierra'
];
const id = t => t.toLowerCase().replace(/ /g, '-');

function sign(g, name) {
  const n = SHOPS.findIndex(s => id(s) === id(name)) + 1, b = Buffer.from(g.logic.get(0)),
        at = b.indexOf(Buffer.from([3, 56, 11]));
  if (!n)
    throw new Error(`no such sign: ${name}; there are ${SHOPS.map(id).join(', ')}`);
  if (at < 0 || b.indexOf(Buffer.from([3, 56, 11]), at + 1) >= 0)
    throw new Error('the place of the shop\'s number was not found');
  b[at + 2] = n;
  g.logic.set(0, b);
}

module.exports = {
  SHOPS,
  sign,
  id
};
