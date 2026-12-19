#!/usr/bin/env node
/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 */
'use strict';

const {spawnSync} = require('child_process');
const crypto = require('crypto');
const fs = require('fs');
const path = require('path');
const zlib = require('zlib');

const {readAgi, readLogic} = require('./pack/agi');
const cart = require('./pack/cart');
const {sign} = require('./pack/card86');
const {makeData} = require('./pack/data');

const CARD_URL = 'https://downloads.scummvm.org/frs/demos/agi/xmascard-dos-en.zip';
const CARD_SHA256 = '212d774e69e66f7539d657d135185bf93122c5007b696404228d7d9bfb60c890';
const CARD_DIR = path.join(__dirname, 'card');
const ENGINE_DIR = path.join(__dirname, 'engine');
const BUILD_DIR = path.join(__dirname, 'build');
const CC = process.env.CC || 'm68k-elf-gcc';
const OBJCOPY = process.env.OBJCOPY || 'm68k-elf-objcopy';
const SOURCES = [
  'agi.c', 'objects.c', 'text.c', 'input.c', 'keyboard.c', 'point.c', 'sound.c', 'save.c', 'hw.c'
];
const DEFINES = [
  '-DHINT_ROOM=13', '-DAGI_VERSION=2272',
  '-DDEMO_PAD={PAD_START, 27}, {PAD_A, 0x3c00}, {PAD_C, 0x4300}', '-DDEMO_HINT=""',
  '-DDEMO_PAGES=1', '-DNO_SAVE', '-DCONTROLS=2'
];
const LARRY_SHA256 = '9b4a91334b4a22d4ee01ee8f49b21f4ec98c96ec83429aa66b310640b7041eb1';
const LARRY_VERSION = 2.917;
const LARRY_RELEASE = 'version 1.00 of 6/1/87, interpreter 2.917';
const LARRY_DEFINES = [
  '-DAGI_VERSION=2917', '-DCONTROLS=1'
];
const CFLAGS = [
  '-std=gnu11', '-m68000', '-O2', '-fomit-frame-pointer', '-ffreestanding', '-fno-builtin',
  '-ffunction-sections', '-fdata-sections', '-Wall', '-Wno-parentheses',
  '-Wno-misleading-indentation', '-Wno-dangling-else'
];
const USAGE = `node build.js [--start card|sierra] [--sign <shop>] [--zip <file>]

  --start card     straight into the card (default)
  --start sierra   with the opening screens and the message
  --sign <shop>    the name in the last scene (default: tandy)
  --zip <file>     the card's zip, instead of fetching it`;

function parseArgs(args) {
  const options = {start: 'card', sign: 'tandy'};
  for (let i = 0; i < args.length; i += 2) {
    const name = /^--(start|sign|zip|larry|out)$/.exec(args[i])?.[1];
    if (!name || args[i + 1] === undefined) {
      throw new Error(USAGE);
    }
    options[name] = args[i + 1];
  }
  if (!['card', 'sierra'].includes(options.start)) {
    throw new Error(USAGE);
  }
  return options;
}

function unzip(zip) {
  let end = zip.length - 22;
  while (end >= 0 && zip.readUInt32LE(end) !== 0x06054b50) {
    end--;
  }
  if (end < 0) {
    throw new Error('not a zip file');
  }
  const files = new Map();
  let entry = zip.readUInt32LE(end + 16);
  for (let left = zip.readUInt16LE(end + 10); left; left--) {
    const method = zip.readUInt16LE(entry + 10);
    const packedSize = zip.readUInt32LE(entry + 20);
    const nameLength = zip.readUInt16LE(entry + 28);
    const local = zip.readUInt32LE(entry + 42);
    const name = path.basename(zip.toString('latin1', entry + 46, entry + 46 + nameLength));
    const start = local + 30 + zip.readUInt16LE(local + 26) + zip.readUInt16LE(local + 28);
    const packed = zip.subarray(start, start + packedSize);
    if (method !== 0 && method !== 8) {
      throw new Error(`${name}: unknown compression method ${method}`);
    }
    files.set(name, method ? zlib.inflateRawSync(packed) : packed);
    entry += 46 + nameLength + zip.readUInt16LE(entry + 30) + zip.readUInt16LE(entry + 32);
  }
  return files;
}

async function fetchCard(zipFile) {
  if (zipFile) {
    return fs.readFileSync(zipFile);
  }
  console.log('fetching ' + CARD_URL);
  const response = await fetch(CARD_URL);
  if (!response.ok) {
    throw new Error(`the server answered ${response.status}`);
  }
  return Buffer.from(await response.arrayBuffer());
}

async function prepareCard(zipFile) {
  if (fs.existsSync(CARD_DIR)) {
    return;
  }
  const zip = await fetchCard(zipFile);
  if (crypto.createHash('sha256').update(zip).digest('hex') !== CARD_SHA256) {
    throw new Error('the zip is not the one this was made for: its SHA-256 differs');
  }
  const files = unzip(zip);
  fs.mkdirSync(CARD_DIR);
  for (const [name, bytes] of files) {
    fs.writeFileSync(path.join(CARD_DIR, name), bytes);
  }
}

function run(command, args, directory) {
  const result = spawnSync(command, args, {cwd: directory, stdio: 'inherit'});
  if (result.error) {
    throw new Error(`cannot run ${command}: ${result.error.message}`);
  }
  if (result.status) {
    throw new Error(`${command} failed`);
  }
}

function compile(directory, defines) {
  const objects = ['boot.o', ...SOURCES.map(file => file.replace('.c', '.o'))];
  run(CC, [
    '-m68000', '-c', path.join(ENGINE_DIR, 'boot.S'), '-o', 'boot.o', '-I', directory, ...defines
  ], directory);
  for (const file of SOURCES) {
    const object = file.replace('.c', '.o');
    run(CC, [
      ...CFLAGS, '-I' + directory, ...defines, '-c', path.join(ENGINE_DIR, file), '-o', object
    ], directory);
  }
  run(CC, [
    '-m68000', '-T', path.join(ENGINE_DIR, 'rom.ld'), '-nostdlib', ...objects, '-lgcc', '-o',
    'game.elf', '-Wl,--gc-sections,--no-warn-rwx-segments'
  ], directory);
  run(OBJCOPY, ['-O', 'binary', 'game.elf', 'raw.bin'], directory);
  return fs.readFileSync(path.join(directory, 'raw.bin'));
}

function shown(file) {
  const relative = path.relative(process.cwd(), file);
  return relative.startsWith('..') ? file : relative;
}

function fingerprint(game) {
  const hash = crypto.createHash('sha256');
  for (const kind of ['logic', 'pic', 'view', 'sound']) {
    for (const [number, bytes] of [...game[kind]].sort((a, b) => a[0] - b[0])) {
      hash.update(`${kind} ${number} ${bytes.length}\n`).update(bytes);
    }
  }
  for (const name of ['WORDS.TOK', 'OBJECT']) {
    hash.update(game.files.get(name));
  }
  return hash.digest('hex');
}

function readLarry(folder) {
  let game;
  try {
    game = readAgi(folder);
  } catch (error) {
    throw new Error(`${folder}: no Leisure Suit Larry 1 found (${error.message})`);
  }
  const messages = readLogic(game.logic.get(0)).messages.filter(Boolean).join('\n');
  if (!/Leisure Suit Larry/.test(messages) || !/Land of the Lounge Lizards/.test(messages)) {
    throw new Error(`${folder}: this is not Leisure Suit Larry in the Land of the Lounge Lizards`);
  }
  const release = /Ver\s+(\S+)\s+(\S+)/.exec(messages);
  const found = (release ? `version ${release[1]} of ${release[2]}` : 'an unknown version') +
      (game.files.has('AGIDATA.OVL') ? `, interpreter ${game.version.toFixed(3)}` : '');
  if (game.files.has('AGIDATA.OVL') && game.version !== LARRY_VERSION ||
      !LARRY_RELEASE.startsWith(found)) {
    throw new Error(`${folder}: Leisure Suit Larry 1, ${found}; only ${LARRY_RELEASE} can be built`);
  }
  if (fingerprint(game) !== LARRY_SHA256) {
    throw new Error(`${folder}: Leisure Suit Larry 1, ${found}, but its files differ from those ` +
                    'of that release: changed, damaged or missing');
  }
  game.version = LARRY_VERSION;
  return game;
}

function buildLarry(options) {
  const game = readLarry(options.larry);
  const directory = path.join(BUILD_DIR, 'larry1');
  fs.mkdirSync(directory, {recursive: true});
  const places = require('./data/larry1-spots');
  fs.writeFileSync(path.join(directory, 'game.dat'), makeData(game, {places, pad: true}).data);
  const {rom, report} = cart.finish(compile(directory, LARRY_DEFINES), {});
  const out = path.resolve(options.out || path.join(__dirname, 'rom', 'larry1.bin'));
  fs.mkdirSync(path.dirname(out), {recursive: true});
  fs.writeFileSync(out, rom);
  console.log(`${shown(out)}: ${rom.length / 1024} KB, ${report.words}`);
}

async function main() {
  const options = parseArgs(process.argv.slice(2));
  if (options.larry) {
    buildLarry(options);
    return;
  }
  await prepareCard(options.zip);
  const card = readAgi(CARD_DIR);
  sign(card, options.sign);

  fs.mkdirSync(BUILD_DIR, {recursive: true});
  fs.writeFileSync(path.join(BUILD_DIR, 'game.dat'), makeData(card).data);
  const defines = options.start === 'card' ? [...DEFINES, '-DSKIP_ROOM=13'] : DEFINES;
  const {rom} =
      cart.finish(compile(BUILD_DIR, defines), {save: 'none', name: 'A COMPUTER CHRISTMAS 1986'});

  const name = options.start === 'card' ? 'christmas86.bin' : 'christmas86-message.bin';
  const out = path.resolve(options.out || path.join(BUILD_DIR, name));
  fs.writeFileSync(out, rom);
  console.log(`${shown(out)}: ${rom.length / 1024} KB`);
}

main().catch(error => {
  console.error(error.message);
  process.exit(1);
});
