/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 * Derived from NAGI, Copyright (c) 2001-2017 Nick Sonneveld, Gareth McMullin,
 * Ritchie Swann. See LICENSE.
 */
'use strict';

const fs = require('fs');
const path = require('path');
const {readDisk} = require('./disk');

const KINDS = [['logic', 'LOGDIR'], ['pic', 'PICDIR'], ['view', 'VIEWDIR'], ['sound', 'SNDDIR']];
const KEY = Buffer.from('Avis Durgan');

function gameFiles(folder) {
  const files = new Map();
  const add = (name, bytes) => {
    if (files.has(name) && !files.get(name).equals(bytes)) {
      throw new Error(`${name} is there twice and differs`);
    }
    files.set(name, bytes);
  };
  for (const entry of fs.readdirSync(folder, {withFileTypes: true})) {
    if (!entry.isFile()) {
      continue;
    }
    const bytes = fs.readFileSync(path.join(folder, entry.name));
    if (!/\.(img|ima)$/i.test(entry.name)) {
      add(entry.name.toUpperCase(), bytes);
      continue;
    }
    for (const [name, content] of readDisk(bytes)) {
      if (!/\.(COM|BAT|EXE)$/.test(name)) {
        add(name, content);
      }
    }
  }
  return files;
}

function interpreterVersion(files, fallback) {
  const overlay = files.get('AGIDATA.OVL');
  const found = overlay && /Version (\d)\.(\d{3})/.exec(overlay.toString('latin1'));
  return found ? Number(`${found[1]}.${found[2]}`) : fallback;
}

/* NAGI: res/res_dir.c, dir_load(); res/res_vol.c, v2_res_load() v3_res_load() */
function readAgi(folder) {
  const files = gameFiles(folder);
  const combined = !files.has('LOGDIR') && [...files.keys()].find(name => /DIR$/.test(name));
  const prefix = combined ? combined.slice(0, -3) : '';
  const directory = combined && files.get(combined);
  const headerSize = combined ? 7 : 5;
  const game =
      {files, plain: new Set(), notes: [], version: interpreterVersion(files, combined ? 3 : 2)};

  KINDS.forEach(([kind, dirName], index) => {
    const entries = !combined ?
        files.get(dirName) :
        directory.subarray(
            directory.readUInt16LE(index * 2),
            index < 3 ? directory.readUInt16LE(index * 2 + 2) : directory.length);
    if (!entries) {
      throw new Error(`${dirName} is missing: not an AGI game`);
    }
    const resources = new Map();
    let missing = 0;
    let firstMissing;
    const count = Math.min(256, Math.floor(entries.length / 3));
    for (let number = 0; number < count; number++) {
      const [high, middle, low] = entries.subarray(number * 3);
      if (high === 255 && middle === 255) {
        continue;
      }
      const offset = (high & 15) << 16 | middle << 8 | low;
      const volume = files.get(`${prefix}VOL.${high >> 4}`);
      if (!volume || offset + headerSize > volume.length || volume[offset] !== 0x12 ||
          volume[offset + 1] !== 0x34) {
        missing++;
        firstMissing ||= `${kind} ${number}: not at VOL.${high >> 4}:${offset}`;
        continue;
      }
      const size = volume.readUInt16LE(offset + 3);
      const packedSize = combined ? volume.readUInt16LE(offset + 5) : size;
      const start = offset + headerSize;
      const bytes = volume.subarray(start, start + packedSize);
      if (bytes.length < packedSize) {
        throw new Error(`${kind} ${number}: cut short`);
      }
      if (!combined || (packedSize === size && !(volume[offset + 2] & 128))) {
        resources.set(number, bytes);
        continue;
      }
      throw new Error('AGI version 3 is not supported');
    }
    if (kind === 'logic' && !resources.has(0)) {
      throw new Error(firstMissing || 'there is no first script');
    }
    if (missing) {
      game.notes.push(`${missing} of ${missing + resources.size} in ${kind} are not there`);
    }
    game[kind] = resources;
  });

  if (!files.has('WORDS.TOK')) {
    files.set('WORDS.TOK', Buffer.alloc(54));
  }
  if (!files.has('OBJECT')) {
    files.set('OBJECT', Buffer.from([6, 0, 16, 3, 0, 0, 63, 0, 0]));
  }
  return game;
}

/* NAGI: logic/logic_base.c, logic_load(); decrypt.c, decrypt_string() */
function readLogic(bytes, plain = false) {
  const codeEnd = 2 + bytes.readUInt16LE(0);
  const count = bytes[codeEnd];
  const base = codeEnd + 1;
  const textStart = base + 2 + count * 2;
  const decrypted = Buffer.from(bytes);
  if (!plain) {
    for (let i = textStart; i < decrypted.length; i++) {
      decrypted[i] ^= KEY[(i - textStart) % KEY.length];
    }
  }
  const messages = [null];
  for (let i = 1; i <= count; i++) {
    const offset = bytes.readUInt16LE(base + i * 2);
    if (!offset) {
      messages.push(null);
      continue;
    }
    const end = decrypted.indexOf(0, base + offset);
    if (end < 0) {
      throw new Error('a message has no end');
    }
    messages.push(decrypted.toString('latin1', base + offset, end));
  }
  return {code: bytes.subarray(2, codeEnd), messages};
}

module.exports = {
  KEY,
  gameFiles,
  readAgi,
  readLogic
};
