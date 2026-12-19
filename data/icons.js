/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 */
'use strict';

const PICS = {
  walk: [
    [8, 8],
    [
      '......KKKK', '.....KWWWWK', '.....KWWWWK', '.....KWWWWK', '......KKKK', '....KKWWWKK',
      '...KWWWWWWWK', '..KWKWWWWKWWK', '..KWKWWWWK.KWK', '...K.KWWWK..K', '.....KWWWWK',
      '....KWWKKWWK', '...KWWK..KWWK', '..KWWK...KWWK', '.KWWWK...KWWWK', '.KKKK.....KKKK'
    ]
  ],
  look: [
    [8, 8],
    [
      '', '', '.....KKKKKK', '...KKWWWWWWKK', '..KWWWKKKKWWWK', '.KWWWKbbbbKWWWK',
      'KWWWKbbKKbbKWWWK', 'KWWWKbbKKbbKWWWK', '.KWWWKbbbbKWWWK', '..KWWWKKKKWWWK', '...KKWWWWWWKK',
      '.....KKKKKK'
    ]
  ],
  hand: [
    [5, 0],
    [
      '....KK', '...KWWK', '...KWWK', '...KWWK', '...KWWKKK', '...KWWKWWKKK', '...KWWKWWKWWKK',
      '.KKKWWKWWKWWKWK', 'KWWKWWWWWWWWKWK', 'KWWKWWWWWWWWWWK', '.KWWWWWWWWWWWWK', '..KWWWWWWWWWWWK',
      '..KWWWWWWWWWWK', '...KWWWWWWWWWK', '....KbbbbbbbK', '....KKKKKKKKK'
    ]
  ],
  talk: [
    [4, 13],
    [
      '', '..KKKKKKKKKKKK', '.KWWWWWWWWWWWWK', 'KWWWWWWWWWWWWWWK', 'KWWKKWWKKWWKKWWK',
      'KWWKKWWKKWWKKWWK', 'KWWWWWWWWWWWWWWK', '.KWWWWWWWWWWWWK', '..KKKWWWKKKKKK', '....KWWK',
      '....KWK', '....KK', '....K', '....K'
    ]
  ],
  zip: [
    [8, 8],
    [
      'bbbK........Kbbb', 'bbbbK......Kbbbb', 'bbbbyK....Kybbbb', 'bbbbKyK..KyKbbbb',
      'bbbbbKyKKyKbbbbb', 'bbbbbbKyyKbbbbbb', 'bbbbbbKyyKbbbbbb', 'bbbbbbKWWKbbbbbb',
      'bbbbbbKWWKbbbbbb', 'bbbbbbKWWKbbbbbb', 'bbbbbbbKKbbbbbbb', 'bbbbbbbyKbbbbbbb',
      'bbbbbbbKybbbbbbb', 'bbbbbbbyKbbbbbbb', 'bbbbbbbKybbbbbbb'
    ]
  ],
  item: [
    [8, 8],
    [
      '', '.....KKKKKK', '....KoKKKKoK', '....KoK..KoK', '.KKKKKKKKKKKKKK', 'KooooooooooooooK',
      'KooooooooooooooK', 'KoooooKyyKoooooK', 'KKKKKKKyyKKKKKKK', 'KoooooKKKKoooooK',
      'KooooooooooooooK', 'KooooooooooooooK', 'KooooooooooooooK', '.KKKKKKKKKKKKKK'
    ]
  ],
  menu: [
    [8, 8],
    [
      '', 'KKKKKKKKKKKKKKKK', 'KWWWWWWWWWWWWWWK', 'KWKKKKKKKKKKKKWK', 'KWWWWWWWWWWWWWWK',
      'KWKKKKKKKKKWWWWK', 'KWWWWWWWWWWWWWWK', 'KWrrrrrrrrrrrrWK', 'KWrrrrrrrrrrrrWK',
      'KWWWWWWWWWWWWWWK', 'KWKKKKKKKWWWWWWK', 'KWWWWWWWWWWWWWWK', 'KWKKKKKKKKKKWWWK',
      'KWWWWWWWWWWWWWWK', 'KKKKKKKKKKKKKKKK'
    ]
  ],
};
const INK = {
  '.': '0',
  K: '8',
  W: 'f',
  b: '9',
  y: 'e',
  o: '6',
  r: '4'
};
exports.ICONS = Object.values(PICS).map(
    ([tip, rows]) => ({
      tip,
      rows: Array.from(
          {length: 16}, (_, y) => (rows[y] || '').padEnd(16, '.').replace(/./g, c => INK[c]))
    }));
