/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 */
'use strict';

const {KEY, readLogic} = require('./agi');
const {drawPic} = require('./agipic');
const {packPic} = require('./picpack');
const {makeSpots, icons} = require('./spots');
const {COMMAND_SIZE, TEST_SIZE} = require('./commands');
const font = require('../data/font');

const ANY_WORD = 1;
const REST_OF_LINE = 9999;
const ASSIGNN = 3;
const CALL = 22;
const OVERLAY_PIC = 28;
const PRINT_AT = [151, 152];
const VERBS =
    ('look get use open close talk give buy sit stand drink read push pull knock wear remove kiss ' +
     'play enter exit pay show put turn call ask eat sleep dance hit break unlock climb')
        .split(' ');

function be16(values) {
  const bytes = Buffer.alloc(values.length * 2);
  values.forEach((value, i) => bytes.writeUInt16BE(value, i * 2));
  return bytes;
}

/* NAGI: ui/parse.c, word_find() */
function words(tokens) {
  const found = [];
  let pos = 0;
  for (let i = 0; i < 26; i++) {
    const offset = tokens.readUInt16BE(i * 2);
    if (offset && (!pos || offset < pos)) {
      pos = offset;
    }
  }
  let word = '';
  while (pos + 3 <= tokens.length) {
    word = word.slice(0, tokens[pos++]);
    let byte;
    do {
      byte = tokens[pos++];
      if (byte === undefined) {
        return found;
      }
      word += String.fromCharCode(byte & 127 ^ 127);
    } while (!(byte & 128));
    if (pos + 2 > tokens.length) {
      break;
    }
    found.push({id: tokens.readUInt16BE(pos), word});
    pos += 2;
  }
  return found;
}

/* NAGI: logic/logic_execute.c, logic_execute() execute_if() */
function scan(code, version = 2.917) {
  const said = [];
  const calls = [];
  const assigned = new Map();
  const overlayVars = new Set();
  let pos = 0;

  const scanCondition = () => {
    for (;;) {
      const test = code[pos++];
      if (test === 0xff) {
        pos += 2;
        return;
      }
      if (test >= 0xfc) {
        continue;
      }
      if (test === 14) {
        const count = code[pos++];
        said.push(Array.from({length: count}, (_, i) => code.readUInt16LE(pos + i * 2)));
        pos += count * 2;
      } else {
        pos += TEST_SIZE[test];
      }
    }
  };

  while (pos < code.length) {
    const command = code[pos++];
    if (command === 0xff) {
      scanCondition();
      continue;
    }
    if (command === 0xfe) {
      pos += 2;
      continue;
    }
    if (command === ASSIGNN) {
      const values = assigned.get(code[pos]) || new Set();
      assigned.set(code[pos], values.add(code[pos + 1]));
    } else if (command === CALL) {
      calls.push(code[pos]);
    } else if (command === OVERLAY_PIC) {
      overlayVars.add(code[pos]);
    }
    pos += version < 2.4 && PRINT_AT.includes(command) ? 3 : COMMAND_SIZE[command];
  }
  const overlays = [...overlayVars].flatMap(v => assigned.has(v) ? [...assigned.get(v)] : [-1]);
  return {said, calls, overlays};
}

function overlay(bytes) {
  const touched = new Uint8Array(160 * 168);
  const pixels = drawPic(bytes, null, touched);
  const out = [];
  const push16 = value => out.push(value >> 8, value & 255);
  const sameRun = start => {
    let end = start;
    while (end < touched.length && touched[end] === touched[start] &&
           pixels[end] === pixels[start]) {
      end++;
    }
    return end;
  };

  let last = 0;
  let pos = 0;
  while (pos < touched.length) {
    if (!touched[pos]) {
      pos++;
      continue;
    }
    let end = sameRun(pos);
    const repeated = end - pos >= 8;
    while (!repeated && end < touched.length && touched[end] === touched[pos]) {
      const next = sameRun(end);
      if (next - end >= 8) {
        break;
      }
      end = next;
    }
    push16(pos - last);
    push16(end - pos);
    if (repeated) {
      out.push(touched[pos], 1, pixels[pos], 0);
    } else {
      out.push(touched[pos], 0, ...pixels.subarray(pos, end));
      if (out.length & 1) {
        out.push(0);
      }
    }
    pos = last = end;
  }
  push16(0);
  push16(0);
  return out.length > 64000 ? null : Buffer.from(out);
}

function packLogic(number, code, messages) {
  const count = messages.length - 1;
  const table = [];
  const texts = [];
  let offset = (3 + count) * 2 + code.length;
  for (const message of messages.slice(1)) {
    if (message === null) {
      table.push(0);
      continue;
    }
    const text = Buffer.from(message + '\0', 'latin1');
    table.push(offset);
    texts.push(text);
    offset += text.length;
  }
  if (offset > 65535) {
    throw new Error(`script ${number} is too long`);
  }
  return Buffer.concat([be16([code.length, count, 0, ...table]), code, ...texts]);
}

function wordNames(allWords) {
  const names = new Map();
  const score = word => {
    if (VERBS.includes(word)) {
      return 100 - VERBS.indexOf(word);
    }
    return word.length > 2 && word.length < 12 ? 20 - word.length : 0;
  };
  for (const {id, word} of allWords) {
    const current = names.get(id);
    if (!current || score(word) > score(current)) {
      names.set(id, word);
    }
  }
  return names;
}

function packPhrases(rooms, sentences, names) {
  const isWild = id => id === ANY_WORD || id === REST_OF_LINE;
  const text = ids => ids.map(id => isWild(id) ? '~' : names.get(id) || '?').join(' ');
  const rank = ids => {
    const index = VERBS.indexOf(names.get(ids[0]));
    return index < 0 ? 99 : index;
  };
  const offered = id => isWild(id) || names.has(id);

  const directory = Buffer.alloc(1024);
  const lists = [directory];
  let offset = directory.length;
  for (const room of rooms) {
    const phrases = sentences(room)
                        .filter(ids => ids[0] !== REST_OF_LINE && ids.every(offered))
                        .sort((a, b) => rank(a) - rank(b) || (text(a) < text(b) ? -1 : 1));
    const list = be16([phrases.length, ...phrases.flatMap(ids => [ids.length, ...ids])]);
    directory.writeUInt32BE(offset, room * 4);
    lists.push(list);
    offset += list.length;
  }
  return Buffer.concat(lists);
}

function packNames(names) {
  const ids = [...names.keys()].sort((a, b) => a - b);
  const table = [ids.length];
  const texts = [];
  let offset = 2 + ids.length * 4;
  for (const id of ids) {
    const text = Buffer.from(names.get(id) + '\0', 'latin1');
    table.push(id, offset);
    texts.push(text);
    offset += text.length;
  }
  return Buffer.concat([be16(table), ...texts]);
}

/* NAGI: objects.c, object_file_load() */
function decryptObjects(bytes) {
  let objects = Buffer.from(bytes);
  if (objects.readUInt16LE(0) > objects.length) {
    objects = objects.map((value, i) => value ^ KEY[i % KEY.length]);
  }
  return Buffer.concat([Buffer.from(objects), Buffer.alloc(1)]);
}

class Image {
  constructor(headCount) {
    this.parts = [];
    this.length = headCount * 4;
    this.headCount = headCount;
  }

  put(bytes) {
    const offset = this.length;
    const padded = Buffer.concat([bytes, Buffer.alloc(-bytes.length & 3)]);
    this.parts.push(padded);
    this.length += padded.length;
    return offset;
  }

  directory(resources) {
    const table = Buffer.alloc(1024);
    for (const [number, bytes] of resources) {
      table.writeUInt32BE(this.put(bytes), number * 4);
    }
    return table;
  }

  finish(heads) {
    const head = Buffer.alloc(this.headCount * 4);
    heads.forEach((value, i) => head.writeUInt32BE(value, i * 4));
    return Buffer.concat([head, ...this.parts]);
  }
}

function makeData(game, {places, pad = true} = {}) {
  const image = new Image(13);
  const scans = new Map();
  const logics = new Map();
  for (const [number, bytes] of game.logic) {
    const {code, messages: read} = readLogic(bytes, game.plain.has('logic' + number));
    const words = pad && places?.padTexts?.[number];
    const messages =
        words ? read.map(m => m && words.reduce((t, [from, to]) => t.replace(from, to), m)) : read;
    scans.set(number, scan(code, game.version));
    logics.set(number, packLogic(number, code, messages));
  }
  const pictures = new Map([...game.pic].map(([number, bytes]) => [number, drawPic(bytes)]));
  const packedPictures = [...pictures].map(([number, pixels]) => [number, packPic(pixels)]);

  const directories = [
    image.directory(logics), image.directory(packedPictures), image.directory(game.view),
    image.directory(game.sound)
  ];

  const called = room => {
    const seen = new Set();
    const visit = number => {
      if (!seen.has(number) && scans.has(number)) {
        seen.add(number);
        scans.get(number).calls.forEach(visit);
      }
    };
    visit(room);
    visit(0);
    return [...seen];
  };
  const sentences = room => {
    const unique = new Map();
    for (const number of called(room)) {
      for (const ids of scans.get(number).said) {
        if (ids.length) {
          unique.set(ids.join(), ids);
        }
      }
    }
    return [...unique.values()];
  };

  const objects = decryptObjects(game.files.get('OBJECT'));
  const tokens = game.files.get('WORDS.TOK');
  const allWords = words(tokens);
  const names = wordNames(allWords);
  const spots = makeSpots(places, {heard: sentences, all: allWords, pics: pictures});

  const overlays = new Set([...scans.values()].flatMap(({overlays}) => overlays));
  const overlayPictures = [...game.pic]
                              .filter(([number]) => overlays.has(-1) || overlays.has(number))
                              .map(([number, bytes]) => [number, overlay(bytes)])
                              .filter(([, bytes]) => bytes);

  const heads = [
    ...directories.map(table => image.put(table)), image.put(objects), objects.length,
    image.put(Buffer.concat([tokens, Buffer.alloc(8)])), image.put(font),
    image.put(packPhrases(game.logic.keys(), sentences, names)), image.put(packNames(names)),
    image.put(spots.data), image.put(icons(places, game.view)), overlays.size ? image.directory(overlayPictures) : 0
  ];
  return {data: image.finish(heads), words: allWords, scans, name: names, spots};
}

module.exports = {
  makeData,
  words
};
