/*	macdefs.h — i386 PCC machine definitions	*/

#ifndef _MACDEFS_
#define _MACDEFS_

#define makecc(val,i)	lastcon = (lastcon<<8)|((val<<24)>>24);		

/*
 * Stack frame layout.
 * ARGINIT: offset of first argument from frame pointer (in bits).
 * AUTOINIT: initial offset for automatic variables.
 * Arguments are above FP (positive offsets), autos/temps below (negative).
 */
#define ARGINIT		(7*SZINT)	/* ret(4)+FP(4)+EBX(4)+subl16(16)=28 bytes from SP to arg1 */
#define AUTOINIT	SZINT		/* skip saved EBX (4 bytes), temp at -8(%ebp) */

/*
 * Storage space requirements (in bits).
 */
#define SZCHAR		8
#define SZSHORT		16
#define SZINT		32
#define SZLONG		32
#define SZPOINT		32

#define SZFLOAT		32
#define SZDOUBLE	64

/*
 * Alignment constraints (in bits).
 */
#define ALCHAR		8
#define ALSHORT		16
#define ALINT		32
#define ALLONG		32
#define ALPOINT		32
#define ALSTACK		32
#define ALSTRUCT	8

#define ALFLOAT		32
#define ALDOUBLE	32

/*
 * Format strings for printing constants.
 */
#define ACONFMT	"$0x%lx"
#define CONFMT	"%ld"
#define LABFMT	"LLB%d"

typedef	long	CONSZ;
typedef	unsigned long	U_CONSZ;
typedef	long	OFFSZ;

#define CCTRANS(x) x

/*
 * i386 Register Model
 *
 *  0: EAX — scratch (caller-save), return value
 *  1: EDX — scratch (caller-save), high word of mul/div
 *  2: ECX — scratch (caller-save), shift count
 *  3: EBX — saved (callee-save)
 *  4: ESI — saved (callee-save)
 *  5: EDI — saved (callee-save)
 *  6: EBP — frame pointer (not allocatable)
 *  7: ESP — stack pointer (not allocatable)
 *
 * MINRVAR/MAXRVAR define the range available for register variables.
 * We expose 3 scratch + 3 saved = 6 allocatable registers.
 */
#define MINRVAR		0
#define MAXRVAR		5
#define STKREG		7	/* ESP */

/*
 * Register set size (for rstatus[] array).
 * 8 integer registers + 8 x87 stack slots.
 */
#define REGSZ		16

/*
 * Stack grows downward.
 */
#define BACKAUTO
#define BACKTEMP

/*
 * i386 is little-endian — bytes run right to left within a word.
 */
#define RTOLBYTES

/*
 * The assembler handles string/data initializations.
 */
#define ASSTRINGS
#define STABDOT
#define LCOMM

/*
 * Single-precision is available; double is the default.
 */
#define SPRECC

/*
 * Enums are stored as full ints.
 */
#define ENUMSIZE(high,low) INT

/*
 * Support for address-of OREG (leal).
 */
#define ADDROREG

/*
 * Fixups at symbol definition / argument time.
 */
#define FIXDEF(p)	if (!nerrors) outstab(p); else
#define FIXARG(p)	if (!nerrors) fixarg(p); else
#define FIXSTRUCT(p,q)	if (!nerrors) outstruct(p,q); else

#ifndef ncopy
#define	ncopy(q, p)	((q)->in = (p)->in)
#endif

#define aobeg()
#define aocode(p)
#define aoend()

#define	PRTDCON		/* machine-specific prtdcon() */
extern	prtdcon();

#endif
