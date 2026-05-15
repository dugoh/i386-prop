/*
 *	Copyright (c) 1982 Regents of the University of California
 *	@(#)ascode.c	7.1 (Berkeley) 5/9/26
 */

/*
 *	i386 instruction encoding engine.
 *
 *	Emits i386 machine code: opcode bytes, ModR/M bytes,
 *	SIB bytes, displacement, immediate data, and prefix bytes.
 *
 *	Based on the instruction format:
 *	[prefixes] [opcode] [ModR/M] [SIB] [displacement] [immediate]
 */

#include <stdio.h>
#include "as.h"
/* asexpr.h not needed by ascode */

/*
 *	Emit a single byte.
 */
void
outab(val)
	int val;
{
	outb(val);
}

/*
 *	Emit a word (16 bits, little-endian).
 */
void
outrw(exp, reloc)
	struct exp *exp;
	int reloc;
{
	flushfield(2);
	if (reloc)
		outrel(exp, LEN2 + PCREL);
	else
		outrel(exp, LEN2);
}

/*
 *	Emit a long (32 bits, little-endian).
 */
void
outrl(exp, reloc)
	struct exp *exp;
	int reloc;
{
	flushfield(4);
	if (reloc)
		outrel(exp, LEN4 + PCREL);
	else
		outrel(exp, LEN4);
}

/*
 *	Emit a ModR/M byte.
 */
void
outmodrm(mod, regfield, rm)
	int mod, regfield, rm;
{
	outab((mod << 6) | ((regfield & 7) << 3) | (rm & 7));
}

/*
 *	Emit a SIB byte (Scale-Index-Base).
 */
void
outsib(scale, index, base)
	int scale, index, base;
{
	outab((scale << 6) | ((index & 7) << 3) | (base & 7));
}

/*
 *	Emit an operand size override prefix (0x66).
 */
void
outpref66()
{
	outab(0x66);
}

/*
 *	Emit an address size override prefix (0x67).
 */
void
outpref67()
{
	outab(0x67);
}

/*
 *	Emit the LOCK prefix (0xF0).
 */
void
outlock()
{
	outab(0xF0);
}

/*
 *	Emit a REP/REPE prefix (0xF3).
 */
void
outrep()
{
	outab(0xF3);
}

/*
 *	Emit a REPNE prefix (0xF2).
 */
void
outrepne()
{
	outab(0xF2);
}

/*
 *	Emit a segment override prefix.
 */
void
outseg(seg)
	int seg;
{
	static unsigned char segbytes[] = {0x26, 0x2E, 0x36, 0x3E, 0x64, 0x65};
	outab(segbytes[seg & 7]);
}

/*
 *	Encode a register into the 3-bit reg field.
 */
int
encodereg(regno)
	int regno;
{
	return regno & 7;
}

/*
 *	Determine displacement size from an expression.
 */
int
dispsize(exp)
	struct exp *exp;
{
	if (exp->e_xtype == E_ACON) {
		long val = exp->e_xvalue;
		if (val >= -128 && val <= 127)
			return 1;
	}
	return 4;  /* i386: 32-bit displacement */
}

/*
 *	Emit displacement for a ModR/M addressing mode.
 */
int
outdisp(exp, size)
	struct exp *exp;
	int size;
{
	if (size == 0)
		size = dispsize(exp);

	if (size == 1) {
		outrb(exp, 0);
		return 1;
	} else {
		outrl(exp, 0);
		return 4;  /* i386: 32-bit displacement */
	}
}

/* outrel/outrb provided by Tahoe assyms.o */
/*
 *	Instruction opcode emission with prefix handling.
 */
void
emitopcode(eopcode, popcode)
	int eopcode, popcode;
{
	if (eopcode & 0x08) outlock();
	if (eopcode & 0x10) outrepne();
	if (eopcode & 0x20) outrep();
	if (eopcode & 0x01) outpref66();
	if (eopcode & 0x02) outpref67();
	if (eopcode == ESCD) outab(0x0F);
	outab(popcode);
}
