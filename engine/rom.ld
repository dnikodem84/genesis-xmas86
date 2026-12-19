/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 */
OUTPUT_FORMAT("elf32-m68k") OUTPUT_ARCH(m68k) ENTRY(_start)
MEMORY { rom (rx) : ORIGIN = 0, LENGTH = 4M  ram (rwx) : ORIGIN = 0xFF0000, LENGTH = 64K }
SECTIONS
{
	.text : { KEEP(*(.boot)) *(.text .text.*) . = ALIGN(4); *(.rodata .rodata.*) . = ALIGN(4); } > rom
	_data_rom = LOADADDR(.data);
	.data : { _data = .; _ramtext = .; *(.ramtext) _eramtext = .; *(.data .data.* .ramcode) . = ALIGN(2); _edata = .; } > ram AT > rom
	_ramtext_size = _eramtext - _ramtext;
	.bss (NOLOAD) : { *(.bss .bss.* COMMON) . = ALIGN(4); _ebss = .; } > ram
	_stack_room = 0x1000000 - _ebss;
	_stack_low = _ebss;
	ASSERT(_stack_room >= 0x1000, "Too little work RAM is left for the stack.")
	/DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
