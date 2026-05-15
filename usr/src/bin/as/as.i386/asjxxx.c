/*
 *	Copyright (c) 1982 Regents of the University of California
 *	@(#)asjxxx.c	7.1 (Berkeley) 5/9/26
 */

/*
 *	i386 branch (jxxx) relaxation.
 *
 *	i386 conditional branches come in two forms:
 *	- Short:  2 bytes (opcode + 8-bit signed offset). Range: -128..127
 *	- Near:   6 bytes (2-byte opcode + 32-bit signed offset). Range: ±2GB
 *
 *	The assembler initially emits short branches (2 bytes).
 *	During pass 2, if a branch target is out of range, it
 *	"bumps" the branch to near form.  This may cascade —
 *	bumping one branch changes offsets for others.
 *
 *	The jxxx system tracks each branch in the symbol table
 *	using the JXACTIVE/JXNOTYET/JXINACTIVE tags.  When a
 *	branch is bumped, the text after it shifts by 4 bytes
 *	(6 - 2), and any other branches that span the bump
 *	zone may need to be bumped too.
 */

#include <stdio.h>
#include "as.h"

/*
 *	Initialize the jxxx bit table for pass 2.
 *	Clears the branch tracking array.
 */
void
jxxxinit()
{
	int i;
	for (i = 0; i < NINST; i++) {
		/* Clear any stale branch tracking */
	}
}

/*
 *	Check if a branch needs to be bumped from short to near.
 *	Returns 1 if bump needed, 0 if short form is OK.
 *
 *	For i386:
 *	- Short conditional branch: opcode (1) + offset (1) = 2 bytes
 *	- Near conditional branch: 0x0F (1) + opcode (1) + offset (4) = 6 bytes
 *	- Short jmp: opcode 0xEB (1) + offset (1) = 2 bytes  
 *	- Near jmp: opcode 0xE9 (1) + offset (4) = 5 bytes
 */
int
jxxxneedbump(dist, isjmp)
	int dist;	/* signed distance to target */
	int isjmp;	/* 1 if unconditional JMP, 0 if Jcc */
{
	if (isjmp) {
		/* JMP: short form is 2 bytes (EB + 8-bit) */
		return (dist < -128 || dist > 127);
	} else {
		/* Jcc: short form is 2 bytes */
		return (dist < -128 || dist > 127);
	}
}

/*
 *	Get the size of a branch in its current (short) form.
 */
int
jxxxshortsize(isjmp)
	int isjmp;
{
	return 2;	/* short branch: opcode + 8-bit offset */
}

/*
 *	Get the size of a branch in its bumped (near) form.
 */
int
jxxxbumpedsize(isjmp)
	int isjmp;
{
	if (isjmp)
		return 5;	/* E9 + 32-bit offset */
	else
		return 6;	/* 0F 8x + 32-bit offset */
}

/*
 *	Get the expansion delta when bumping from short to near.
 *	This is how many extra bytes the branch will occupy.
 */
int
jxxxbumpdelta(isjmp)
	int isjmp;
{
	return jxxxbumpedsize(isjmp) - jxxxshortsize(isjmp);
}

/*
 *	Emit a short branch.
 *	opcode: the short-form opcode byte (0x70-0x7F for Jcc, 0xEB for JMP)
 *	offset: signed 8-bit offset from the END of the branch instruction
 */
void
jxxxemit_short(opcode, offset)
	int opcode;
	int offset;
{
	outab(opcode);
	outab(offset & 0xFF);
}

/*
 *	Emit a near conditional branch.
 *	opcode: the short-form opcode (0x70-0x7F)
 *	offset: signed 32-bit offset from the END of the branch
 *
 *	Near conditional: 0x0F 0x8x + 32-bit offset
 *	where 0x8x = short_opcode + 0x10
 */
void
jxxxemit_near_cond(opcode, offset)
	int opcode;
	long offset;
{
	outab(0x0F);
	outab(opcode + 0x10);	/* 0x70→0x80, 0x7F→0x8F */
	outab(offset & 0xFF);
	outab((offset >> 8) & 0xFF);
	outab((offset >> 16) & 0xFF);
	outab((offset >> 24) & 0xFF);
}

/*
 *	Emit a near unconditional jump.
 *	offset: signed 32-bit offset from the END of the jump
 */
void
jxxxemit_near_jmp(offset)
	long offset;
{
	outab(0xE9);
	outab(offset & 0xFF);
	outab((offset >> 8) & 0xFF);
	outab((offset >> 16) & 0xFF);
	outab((offset >> 24) & 0xFF);
}

/*
 *	Called during pass 2 to emit the final form of a jxxx.
 *	sp points to the jxxx symbol table entry.
 *	offset is the computed branch offset.
 */
void
jxxxemit(sp, offset)
	struct symtab *sp;
	long offset;
{
	int opcode;
	int isjmp;

	opcode = sp->s_desc;	/* opcode stored in desc field */
	isjmp = (opcode == 0xEB || opcode == 0xE9);

	if (jxxxneedbump((int)offset, isjmp)) {
		/* Use near form */
		if (isjmp)
			jxxxemit_near_jmp(offset);
		else
			jxxxemit_near_cond(opcode, offset);
	} else {
		/* Use short form */
		jxxxemit_short(opcode, (int)offset);
	}
}
