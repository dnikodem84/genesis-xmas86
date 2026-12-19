/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 * Derived from NAGI, Copyright (c) 2001-2017 Nick Sonneveld, Gareth McMullin,
 * Ritchie Swann. See LICENSE.
 */
'use strict';

/* NAGI: logic/cmd_table.c */
const COMMAND_SIZE = [
  0, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1,
  1, 1, 1, 0, 1, 1, 3, 3, 3, 3, 2, 2, 2, 2, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 2, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 3, 1, 1, 1, 2, 1, 2, 2, 1, 1, 2, 2, 5, 5, 3, 1, 1, 2, 2, 1, 1, 4, 0, 1,
  1, 1, 2, 2, 2, 1, 2, 0, 1, 1, 3, 3, 3, 0, 0, 1, 2, 1, 3, 0, 0, 2, 5, 2, 1, 2, 0, 0, 3, 7, 7,
  0, 0, 0, 0, 0, 1, 3, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 3, 3, 0, 3, 4, 4, 1, 5,
  2, 1, 2, 0, 1, 1, 0, 1, 0, 0, 2, 2, 2, 2, 0, 1, 0, 0, 0, 1, 1, 0, 1, 0, 4, 2, 0, 0
];
const TEST_SIZE = [0, 2, 2, 2, 2, 2, 2, 1, 1, 1, 2, 5, 1, 0, 0, 2, 5, 5, 5, 0];

module.exports = {
  COMMAND_SIZE,
  TEST_SIZE
};
