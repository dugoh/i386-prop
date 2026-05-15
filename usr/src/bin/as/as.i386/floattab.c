#include <stdio.h>
/*
 *	Copyright (c) 1982 Regents of the University of California
 *	@(#)floattab.c	7.1 (Berkeley) 5/9/26
 */

/*
 *	IEEE float packing/unpacking descriptor tables.
 *	These tables describe the byte layout, mantissa bits,
 *	exponent bits, and excess values for IEEE 754 formats.
 *
 *	TODO: Fill in actual IEEE 754 packing maps for single,
 *	double, and extended precision.  Currently stubbed out.
 */

#include "as.h"

/*
 *	ty_bigdesc entries for each float type.
 *	Indexed by num_tag (TYPF, TYPD, TYPX).
 *
 *	Field descriptions:
 *	b_upmmap[]: byte x of packed float â byte position in unpacked mantissa
 *	b_pmmap[]:  inverse â byte x in unpacked â byte position in packed
 *	b_upemap[]: byte x of packed float â byte position in unpacked exponent
 *	b_pemap[]:  inverse
 *	b_mlshift:  left shift to normalize mantissa
 *	b_ershift:  right shift for exponent
 *	b_msigbits: number of significant mantissa bits
 *	b_esigbits: number of significant exponent bits
 *	b_eexcess:  exponent excess (bias)
 */

struct ty_bigdesc ty_bigdesc[] = {
	/*
	 *	TYPF: IEEE single precision (4 bytes)
	 *	1 sign, 8 exponent (excess 127), 23 mantissa
	 */
	{
		{NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE},
		{NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE},
		{NOTAKE, NOTAKE},
		{NOTAKE, NOTAKE},
		0, 0,
		24,	/* 23 mantissa + 1 implicit */
		8,
		127,	/* excess 127 */
	},
	/*
	 *	TYPD: IEEE double precision (8 bytes)
	 *	1 sign, 11 exponent (excess 1023), 52 mantissa
	 */
	{
		{NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE},
		{NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE},
		{NOTAKE, NOTAKE},
		{NOTAKE, NOTAKE},
		0, 0,
		53,	/* 52 mantissa + 1 implicit */
		11,
		1023,	/* excess 1023 */
	},
	/*
	 *	TYPX: IEEE extended precision (10 bytes, x87 format)
	 *	1 sign, 15 exponent (excess 16383), 64 mantissa (explicit leading bit)
	 */
	{
		{NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE},
		{NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE, NOTAKE},
		{NOTAKE, NOTAKE},
		{NOTAKE, NOTAKE},
		0, 0,
		64,	/* explicit leading bit */
		15,
		16383,	/* excess 16383 */
	},
};
