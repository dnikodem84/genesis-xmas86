/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 */
	.section .boot,"ax"
	.globl	_start, vectors, rom_ram
vectors:
	.long	0x01000000, _start
#ifdef DEBUG_LINK
	.long	p0_mon_vec2, p0_mon_vec3, p0_mon_vec4, p0_mon_vec5, p0_mon_vec6, p0_mon_vec7, p0_mon_vec8, p0_mon_vec9
	.long	p0_mon_vec10, p0_mon_vec11
	.rept	12
	.long	crash
	.endr
	.long	p0_mon_vec24, ignore, ignore, ignore, ignore, ignore, p0_mon_hook, ignore
#else
	.rept	22
	.long	crash
	.endr
	.long	crash, ignore, ignore, ignore, ignore, ignore, vint, ignore
#endif
	.rept	32
	.long	crash
	.endr
	.ascii	"SEGA MEGA DRIVE "
	.ascii	"                "
	.ascii	"AGI INTERPRETER                                 "
	.ascii	"AGI INTERPRETER                                 "
	.ascii	"GM 00000000-00"
	.word	0
	.ascii	"J6              "
	.long	0, 0x001FFFFF, 0x00FF0000, 0x00FFFFFF
rom_ram:	.byte	'R', 'A', 0xF8, 0x20
	.long	0x00200001, 0x0020FFFF
	.ascii	"            "
#ifdef DEBUG_LINK
	.ascii	"P0DK"
	.word	1, 1
	.long	_ramtext
	.word	_ramtext_size
	.long	0x01000FFC, 0, vint, p0_mon_commands
	.ascii	"          "
#else
	.ascii	"                                        "
#endif
	.ascii	"JUE             "
_start:	move.w	#0x2700,%sr
	movea.l	#0x01000000,%sp
	lea	vectors,%a0
	move.l	%a0,%usp
	move.b	0xA10001,%d0
	andi.b	#0x0F,%d0
	beq.s	1f
	move.l	#0x53454741,0xA14000
1:	tst.w	0xC00004
	move.w	#0x0100,0xA11100
	move.w	#0x0100,0xA11200
	move.b	#0x9F,0xC00011
	move.b	#0xBF,0xC00011
	move.b	#0xDF,0xC00011
	move.b	#0xFF,0xC00011
	lea	0xFF0000,%a0
	moveq	#0,%d0
	move.w	#0x3FFF,%d1
2:	move.l	%d0,(%a0)+
	dbra	%d1,2b
	lea	_data_rom,%a0
	lea	_data,%a1
	move.l	#_edata,%d1
3:	cmp.l	%a1,%d1
	bls.s	4f
	move.w	(%a0)+,(%a1)+
	bra.s	3b
4:	jsr	agi_main
	bra.w	_start
vint:	movem.l	%d0-%d1/%a0-%a1,-(%sp)
	jsr	hw_vint
	movem.l	(%sp)+,%d0-%d1/%a0-%a1
ignore:	rte
crash:	move.w	#0x2700,%sr
	movem.l	%d0-%d7/%a0-%a7,crash_regs
	move.l	(%sp),crash_regs+64
	move.l	4(%sp),crash_regs+68
	move.l	8(%sp),crash_regs+72
	move.l	12(%sp),crash_regs+76
	movea.l	#0x01000000,%sp
	jsr	hw_crashed
5:	bra.s	5b
	.section .bss
	.align	2
	.globl	crash_regs
crash_regs:
	.space	80
	.section .rodata
	.align	2
	.globl	game_data
game_data:
	.incbin	"game.dat"
