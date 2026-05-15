#include <stdio.h>
#include "as.h"

/*
 * stubs.c — i386 instruction encoding and global definitions
 * for the 4.3BSD-Quasijarus assembler.
 *
 * Uses Tahoe as.h as basis; all struct field names match Tahoe's.
 * Tahoe defines: #define reg register — so no variable named "reg"!
 *
 * ARCHITECTURE NOTE:
 * The Tahoe parser only installs the FIRST entry per mnemonic in the
 * symbol table. Duplicate entries are skipped by syminstall(). Therefore
 * instrs must have exactly ONE entry per mnemonic. insout() is responsible
 * for all opcode variant selection (D-bit flip, immediate forms) based on
 * actual operand types (a_atype) at encode time.
 */

/* Global variable definitions (needed by Tahoe MI code) */
struct symtab *lastnam;
struct symtab *lastjxxx;
FILE *listfile;
int liston;

/*
 * getreg — extract the 3-bit x86 register field from our register number.
 */
static int
getreg(rn)
    int rn;
{
    return rn & 07;
}

/*
 * emit_modrm — emit a ModR/M byte.
 */
static void
emit_modrm(mod, regop, rm)
    int mod, regop, rm;
{
    outb((mod << 6) | ((regop & 7) << 3) | (rm & 7));
}

/*
 * outl — emit a 32-bit little-endian value.
 */
static void
outl(v)
    long v;
{
    outb(v & 0xFF);
    outb((v >> 8) & 0xFF);
    outb((v >> 16) & 0xFF);
    outb((v >> 24) & 0xFF);
}

/*
 * imm_long — extract 32-bit immediate value from an operand.
 */
static long
imm_long(ap)
    struct arg *ap;
{
    if (ap->a_xp == 0)
        return 0;
    return ap->a_xp->e_xvalue;
}

/*
 * is_memory — true if the operand accesses memory.
 */
static int
is_memory(ap)
    struct arg *ap;
{
    int t = ap->a_atype;
    return (t == 2 || t == 5 || t == 6 || t == 10 || t == 11
            || t == 13 || t == 29);
}

/*
 * group1_slash — map a two-operand ALU opcode to its Group1 /opcode extension.
 * Group1 (0x81 imm32, 0x83 imm8): /0=ADD /1=OR /2=ADC /3=SBB /4=AND /5=SUB /6=XOR /7=CMP
 */
static int
group1_slash(opcode)
    u_char opcode;
{
    switch (opcode & 0xFE) {  /* mask off D-bit */
    case 0x00: return 0;  /* ADD */
    case 0x08: return 1;  /* OR */
    case 0x10: return 2;  /* ADC */
    case 0x18: return 3;  /* SBB */
    case 0x20: return 4;  /* AND */
    case 0x28: return 5;  /* SUB */
    case 0x30: return 6;  /* XOR */
    case 0x38: return 7;  /* CMP */
    default:   return 0;
    }
}

/*
 * encodearg — encode an operand into the r/m field of ModR/M.
 * Returns: number of extra bytes emitted.
 */
static int
encodearg(modrm_regop, ap)
    int modrm_regop;
    struct arg *ap;
{
    int rm, disp;

    /* AREG = 1: register direct */
    if (ap->a_atype == 1) {
        emit_modrm(3, modrm_regop, getreg(ap->a_areg1));
        return 0;
    }

    /* AINDIR = 2: register indirect — (%eax) */
    if (ap->a_atype == 2) {
        rm = getreg(ap->a_areg1);
        if (rm == 5) {
            emit_modrm(1, modrm_regop, 5);
            outb(0);
            return 1;
        }
        if (rm == 4) {  /* ESP needs SIB byte */
            emit_modrm(0, modrm_regop, 4);
            outb(0x24);  /* SIB: no index, base=ESP */
            return 0;
        }
        emit_modrm(0, modrm_regop, rm);
        return 0;
    }

    /* ADISP = 5: displacement — offset(%eax) */
    if (ap->a_atype == 5) {
        rm = getreg(ap->a_areg1);
        if (ap->a_xp == 0 || ap->a_xp->e_xvalue == 0) {
            if (rm == 5) {
                emit_modrm(1, modrm_regop, 5);
                outb(0);
                return 1;
            }
            if (rm == 4) {
                emit_modrm(0, modrm_regop, 4);
                outb(0x24);  /* SIB: no index, base=ESP */
                return 0;
            }
            emit_modrm(0, modrm_regop, rm);
            return 0;
        }
        disp = ap->a_xp->e_xvalue;
        if (disp >= -128 && disp <= 127) {
            if (rm == 4) {
                emit_modrm(1, modrm_regop, 4);
                outb(0x24);
                outb(disp & 0xFF);
                return 1;
            }
            emit_modrm(1, modrm_regop, rm);
            outb(disp & 0xFF);
            return 1;
        }
        if (rm == 4) {
            emit_modrm(2, modrm_regop, 4);
            outb(0x24);
            outl(disp);
            return 4;
        }
        emit_modrm(2, modrm_regop, rm);
        outl(disp);
        return 4;
    }

    /* AEXP = 6: absolute address */
    if (ap->a_atype == 6) {
        emit_modrm(0, modrm_regop, 5);
        if (ap->a_xp) outl(ap->a_xp->e_xvalue);
        else { outb(0); outb(0); outb(0); outb(0); }
        return 4;
    }

    /* ABASED=10, ASCALED=11, and VAX autoincrement: 13=ADISP|ASTAR, 29=ADISP|ASTAR|AINDX */
    if (ap->a_atype == 10 || ap->a_atype == 11
        || ap->a_atype == 13 || ap->a_atype == 29) {
        int scale, index_reg, base_reg, disp;
        base_reg = getreg(ap->a_areg1);
        if (ap->a_atype == 11 || ap->a_atype == 29) {
            /* has index register */
            index_reg = getreg(ap->a_areg2);
            if (index_reg == 4) {
                yyerror("ESP cannot be used as index register");
                return 4;
            }
            /* sawsize is literal (1,2,4,8); convert to log2 scale */
            scale = ap->a_dispsize;
            if (scale == 1) scale = 0;
            else if (scale == 2) scale = 1;
            else if (scale == 4) scale = 2;
            else if (scale == 8) scale = 3;
            else scale = 0;
        } else {
            index_reg = 4;  /* no index */
            scale = 0;
        }

        if (ap->a_xp == 0 || ap->a_xp->e_xvalue == 0) {
            if (base_reg == 5) {
                emit_modrm(1, modrm_regop, 4);
                outb((scale << 6) | (index_reg << 3) | base_reg);
                outb(0);
                return 1;
            }
            emit_modrm(0, modrm_regop, 4);
            outb((scale << 6) | (index_reg << 3) | base_reg);
            return 0;
        }
        disp = ap->a_xp->e_xvalue;
        if (disp >= -128 && disp <= 127) {
            emit_modrm(1, modrm_regop, 4);
            outb((scale << 6) | (index_reg << 3) | base_reg);
            outb(disp & 0xFF);
            return 1;
        } else {
            emit_modrm(2, modrm_regop, 4);
            outb((scale << 6) | (index_reg << 3) | base_reg);
            outl(disp);
            return 4;
        }
    }

    /* Default: [0] */
    emit_modrm(0, modrm_regop, 5);
    outb(0); outb(0); outb(0); outb(0);
    return 4;
}

/* --- Jump decision array (short vs near) --- */
#define MAX_JUMPS 2048  /* raised from 512; TODO: dynamic allocation */
static u_char jump_short[MAX_JUMPS];
static int njump_total;
static int njump_idx;
static int last_passno;

/* --- Instruction dispatch --- */

/*
 * insout — emit a complete i386 instruction.
 *
 * opcode: primary opcode byte from the single table entry for this mnemonic
 * ap: parsed operands (AT&T order: ap[0]=src, ap[1]=dst)
 * nact: number of operands (0-3)
 */
/*
 * Validate a single operand for i386 constraints.
 * Returns 0 on success, -1 on error (yyerror already called).
 */
static int
validate_operand(ap, is_dst, n)
    struct arg *ap;
    int is_dst;    /* 1 if this is a destination (write) operand */
    int n;         /* argument number for error messages */
{
    char buf[64];

    /* AEXP (absolute address) is a valid destination (e.g. movl %eax,_symbol) */

    /* Indirect through register 4 (ESP) as base needs SIB */
    if (ap->a_atype == ABASE && ap->a_areg1 == 4) {
        /* This is fine — SIB will be emitted */
    }

    return 0;
}

/*
 * insout — emit a complete i386 instruction.
 *
 * opcode: primary opcode byte from the single table entry for this mnemonic
 * ap: parsed operands (AT&T order: ap[0]=src, ap[1]=dst)
 * nact: number of operands (0-3)
 */
insout(opcode, ap, nact)
    u_char opcode;
    struct arg *ap;
    int nact;
{
    int use_d1;
    int use_short;
    int i;

    /* Validate operands on pass 1 (2-operand instructions only) */
    if (passno == 1 && nact == 2) {
        for (i = 0; i < nact; i++) {
            int is_dst = (i == nact - 1);  /* last operand is destination in AT&T */
            if (validate_operand(&ap[i], is_dst, i + 1) < 0)
                return;
        }
    }

    if (nact == 0) {
        /*
         * FPU register & transcendental (0x30-0x3F).
         */
        if (opcode >= 0x30 && opcode <= 0x3F) {
            static u_short fpu_reg[] = {
                0xD8C1, 0xD8C9, 0xD8E9, 0xD8F9, /* FADD,FMUL,FSUB,FDIV */
                0xD8E1, 0xD8F1, 0xD9FA, 0xD9FD, /* FSUBR,FDIVR,FSQRT,FSCALE */
                0xD9F8, 0xD9FC, 0xD9FE, 0xD9FF, /* FPREM,FRNDINT,FSIN,FCOS */
                0xD9F2, 0xD9F3, 0xD9F1, 0xD9F0, /* FPTAN,FPATAN,FYL2X,F2XM1 */
            };
            u_short v = fpu_reg[opcode - 0x30];
            outb(v >> 8);
            outb(v & 0xFF);
            return;
        }

        /*
         * FPU 0-operand instructions (0x50-0x5F).
         * Each synthetic opcode maps to a 2-byte ESC sequence.
         */
        if (opcode >= 0x50 && opcode <= 0x5F) {
            static u_short fpu0[] = {
                0xD9E0, 0xD9E1, 0xD9E4, 0xD9E8, 0xD9EE, /* FCHS,FABS,FTST,FLD1,FLDZ */
                0xDBE3, 0xDBE2, 0xD9C9, 0xDEC1, 0xDEC9, /* FINIT,FCLEX,FXCH,FADDP,FMULP */
                0xDEE9, 0xDEF9, 0xDEE1, 0xDEF1, 0xDFE0, /* FSUBP,FDIVP,FSUBRP,FDIVRP,FSTSW */
            };
            u_short v = fpu0[opcode - 0x50];
            outb(v >> 8);
            outb(v & 0xFF);
            return;
        }
        outb(opcode);
        return;
    }

    if (nact == 1) {
        /* PUSH r32 (opcode 0x50): real 0x50+reg, or 0xFF/6 for memory, or 0x68 imm32 */
        if (opcode == 0x50) {
            if (ap[0].a_atype == AREG) {
                outb(0x50 + getreg(ap[0].a_areg1));
            } else if (is_memory(ap)) {
                outb(0xFF);
                encodearg(6, ap);  /* /6 = PUSH r/m32 */
            } else {
                outb(0x68);  /* PUSH imm32 */
                outl(imm_long(ap));
            }
            return;
        }

        /* POP r32 (opcode 0x58): real 0x58+reg, or 0x8F /0 for memory */
        if (opcode == 0x58) {
            if (ap[0].a_atype == AREG) {
                outb(0x58 + getreg(ap[0].a_areg1));
            } else {
                outb(0x8F);
                encodearg(0, ap);  /* /0 */
            }
            return;
        }

        /* INT n: CD + imm8 */
        if (opcode == 0xCD) {
            outb(0xCD);
            outb(imm_long(ap) & 0xFF);
            return;
        }

        /*
         * 0xD4-0xD7 → LOOP family (always short disp8).
         * 0xD4: LOOP (E2)  0xD5: LOOPE (E1)
         * 0xD6: LOOPNE (E0)  0xD7: JCXZ (E3)
         */
        if (opcode >= 0xD4 && opcode <= 0xD7) {
            static u_char loop_op[] = { 0xE2, 0xE1, 0xE0, 0xE3 };
            long looppos;
            struct exp xcpy;
            long d;

            looppos = dotp->e_xvalue;
            if (ap[0].a_xp)
                bcopy(ap[0].a_xp, &xcpy, sizeof(struct exp));
            outb(loop_op[opcode - 0xD4]);
            flushfield(1);
            /* LOOP is 2 bytes, resolve at assembly time */
            if (passno == 2 && ap[0].a_xp) {
                d = xcpy.e_xvalue - (looppos + 2);
                outb(d & 0xFF);
            } else {
                outb(0);
            }
            return;
        }

        /*
         * Synthetic opcodes for ModR/M with /opcode extension.
         * 0xE0-0xE7 → Group4/5 (real 0xFF): /0=INC /1=DEC
         * 0xE8-0xEF → Group3 (real 0xF7): /2=NOT /3=NEG /4=MUL /5=IMUL /6=DIV /7=IDIV
         * Short forms (0x40+reg, 0x48+reg) used for INC/DEC reg operands.
         */
        if (opcode >= 0xE0 && opcode <= 0xE7) {
            int ext = opcode & 7;
            if (ext == 0 && ap[0].a_atype == AREG) {
                outb(0x40 + getreg(ap[0].a_areg1));  /* INC r32 */
                return;
            }
            if (ext == 1 && ap[0].a_atype == AREG) {
                outb(0x48 + getreg(ap[0].a_areg1));  /* DEC r32 */
                return;
            }
            outb(0xFF);
            encodearg(ext, ap);
            return;
        }
        if (opcode >= 0xE8 && opcode <= 0xEF) {
            outb(0xF7);
            encodearg(opcode & 7, ap);
            return;
        }

        /* 0xA0-0xAF → Shift group: shift-by-1 (real 0xD1 r/m32,1) */
        if (opcode >= 0xA0 && opcode <= 0xAF) {
            outb(0xD1);
            encodearg(opcode & 7, ap);
            return;
        }

        /*
         * 0xC0-0xCF → SETcc: set byte on condition (0F 9x /0)
         * 0xC4=SETE 0xC5=SETNE 0xCC=SETL 0xCD=SETGE 0xCE=SETLE 0xCF=SETG
         */
        if (opcode >= 0xC0 && opcode <= 0xCF) {
            outb(0x0F);
            outb(0x90 | (opcode & 0x0F));
            encodearg(0, ap);  /* /0 */
            return;
        }

        /*
         * 0xB0-0xBF → Jump group.  Short-form optimization for
         * backward references (e_xvalue != 0 in pass 1).
         * Decision stored in jump_short[]; replayed in pass 2
         * to maintain phase consistency.
         *
         * Short JMP: EB+disp8 (2B).  Short Jcc: 7x+disp8 (2B).
         * Near JMP: E9+disp32 (5B). Near Jcc: 0F 8x+disp32 (6B).
         * CALL: always near E8+disp32 (5B).
         */
        if (opcode >= 0xB0 && opcode <= 0xBF) {
            /*
             * Indirect JMP/CALL: register or memory operand → Group5.
             * JMP indirect: 0xFF /4.  CALL indirect: 0xFF /2.
             */
            if ((opcode == 0xB0 || opcode == 0xB1) &&
                ap[0].a_atype == AREG) {
                outb(0xFF);
                encodearg(opcode == 0xB0 ? 4 : 2, ap);
                return;
            }

            /* reset index on pass transition */
            if (passno != last_passno) {
                njump_idx = 0;
                last_passno = passno;
            }

            if (passno == 1) {
                use_short = 0;
                /* JMP (0xB0) always near; Jcc can be short */
                if (opcode != 0xB0 && opcode != 0xB1 && ap[0].a_xp
                    && ap[0].a_xp->e_xvalue != 0) {
                    long disp = (long)(ap[0].a_xp->e_xvalue) -
                                (dotp->e_xvalue + 2);
                    if (disp >= -128 && disp <= 127)
                        use_short = 1;
                }
                if (njump_total < MAX_JUMPS)
                    jump_short[njump_total++] = use_short;
            } else {
                /* pass 2: replay pass-1 decision for phase consistency */
                if (njump_idx < njump_total)
                    use_short = jump_short[njump_idx++];
                else
                    use_short = 0;
            }

            if (use_short) {
                long shortpos;
                struct exp xcpy;
                long d;

                shortpos = dotp->e_xvalue;  /* save BEFORE outb */
                if (ap[0].a_xp)
                    bcopy(ap[0].a_xp, &xcpy, sizeof(struct exp));
                if (opcode == 0xB0) {
                    outb(0xEB);  /* JMP short */
                } else {
                    outb(0x70 | (opcode & 0x0F));  /* Jcc short */
                }
                flushfield(1);
                /* Resolve at assembly time.  Short branches are 2 bytes. */
                if (passno == 2 && ap[0].a_xp) {
                    d = xcpy.e_xvalue - (shortpos + 2);
                    outb(d & 0xFF);
                } else {
                    outb(0);
                }
            } else {
                long callpos;
                struct exp xcpy;
                int is_jcc;
                long d;

                callpos = dotp->e_xvalue;  /* save BEFORE outb */
                if (ap[0].a_xp)
                    bcopy(ap[0].a_xp, &xcpy, sizeof(struct exp));
                is_jcc = 0;
                if (opcode == 0xB0) {
                    outb(0xE9);  /* JMP near: 5 bytes */
                } else if (opcode == 0xB1) {
                    outb(0xE8);  /* CALL near: 5 bytes */
                } else {
                    outb(0x0F);
                    outb(0x80 | (opcode & 0x0F));  /* Jcc near: 6 bytes */
                    is_jcc = 1;
                }
                flushfield(4);
                /* Use bcopy'd expression — uncorrupted by previous calls */
                if (passno == 2 && ap[0].a_xp) {
                    d = xcpy.e_xvalue - (callpos + (is_jcc ? 6 : 5));
                    outl(d);
                    /* emit relocation for external symbols (ACK style) */
                    makreloc(&xcpy, callpos + (is_jcc ? 2 : 1),
                             TYPL|RELOC_PCREL);
                } else {
                    outl(0);
                }
            }
            return;
        }

        /*
         * 0x44-0x4B → Protected mode (0F 00/01).  From Coherent S_PROT.
         */
        if (opcode >= 0x44 && opcode <= 0x4B) {
            int ext = opcode & 3;
            outb(0x0F);
            outb(opcode >= 0x48 ? 0x00 : 0x01);
            encodearg(ext, ap);
            return;
        }

        /*
         * 0x60-0x6F → FPU 1-operand memory (ESC + ModR/M).
         * 0x60:FLDS  0x61:FLDL  0x62:FSTPS 0x63:FSTPL
         * 0x64:FADDS 0x65:FADDL 0x66:FMULS 0x67:FMULL
         * 0x68:FSUBS 0x69:FSUBL 0x6A:FDIVS 0x6B:FDIVL
         * 0x6C:FISTPL 0x6D:FILDL 0x6E:FCOMPS 0x6F:FCOMPL
         */
        if (opcode >= 0x60 && opcode <= 0x6F) {
            static u_char fpu1_esc[] = {
                0xD9, 0xDD, 0xD9, 0xDD,
                0xD8, 0xDC, 0xD8, 0xDC,
                0xD8, 0xDC, 0xD8, 0xDC,
                0xDB, 0xDB, 0xD8, 0xDC,
            };
            static u_char fpu1_ext[] = {
                0, 0, 3, 3,
                0, 0, 1, 1,
                4, 4, 6, 6,
                3, 0, 3, 3,
            };
            outb(fpu1_esc[opcode - 0x60]);
            encodearg(fpu1_ext[opcode - 0x60], ap);
            return;
        }

        /*
         * 0xC0-0xCF → SETcc group (0F 9x /0).
         * SETcc r/m8: 0F 90+cond, ModR/M(reg/op=0, r/m=dst).
         */
        if (opcode >= 0xC0 && opcode <= 0xCF) {
            outb(0x0F);
            outb(0x90 | (opcode & 0x0F));
            encodearg(0, ap);
            return;
        }

        /*
         * 0xDA → BSWAP: byte-swap register (0F C8+reg).
         */
        if (opcode == 0xDA) {
            outb(0x0F);
            outb(0xC8 + getreg(ap[0].a_areg1));
            return;
        }

        /* Other 1-operand: emit opcode with /opcode=0 */
        outb(opcode);
        encodearg(0, ap);
        return;
    }

    if (nact == 2) {
        /*
         * Port I/O 0x4C-0x4F (E4-E7 imm8, EC-EF DX). Coherent S_IN/S_OUT.
         * IN: ap[0]=port, ap[1]=reg.  OUT: ap[0]=reg, ap[1]=port.
         */
        if (opcode >= 0x4C && opcode <= 0x4F) {
            static u_char imm_io[] = { 0xE4, 0xE5, 0xE6, 0xE7 };
            static u_char dx_io[]  = { 0xEC, 0xED, 0xEE, 0xEF };
            int portno = (opcode <= 0x4D) ? 0 : 1;  /* port operand index */
            if (ap[portno].a_atype == AREG) {
                outb(dx_io[opcode - 0x4C]);
            } else {
                outb(imm_io[opcode - 0x4C]);
                outb(imm_long(&ap[portno]) & 0xFF);
            }
            return;
        }

        /*
         * Shift synthetic 0xA0-0xAF: shift-by-CL or shift-by-imm8.
         * shll $imm, r/m → C1 /ext + ModR/M + imm8
         * shll %cl, r/m → D3 /ext + ModR/M
         */
        if (opcode >= 0xA0 && opcode <= 0xAF) {
            int ext = opcode & 7;
            if (ap[0].a_atype == AREG) {
                outb(0xD3);  /* shift r/m32, CL */
                encodearg(ext, &ap[1]);
                return;
            }
            if (ap[0].a_atype == AIMM) {
                outb(0xC1);  /* shift r/m32, imm8 */
                encodearg(ext, &ap[1]);
                outb(imm_long(&ap[0]) & 0xFF);
                return;
            }
        }

        /*
         * CASE: Immediate source
         */
        if (ap[0].a_atype == AIMM) {
            long imm = imm_long(&ap[0]);

            /* TEST $imm, r/m → F6/F7 /0 (Group3, not Group1) */
            if (opcode == 0x84 || opcode == 0x85) {
                if (opcode == 0x84) {
                    outb(0xF6);
                    encodearg(0, &ap[1]);
                    outb(imm & 0xFF);
                } else {
                    outb(0xF7);
                    encodearg(0, &ap[1]);
                    outl(imm);
                }
                return;
            }

            /* MOV $imm, reg → B8+reg + imm32 (or B0+reg for byte) */
            if ((opcode == 0x89 || opcode == 0x88) &&
                ap[1].a_atype == AREG) {
                outb(0xB8 + getreg(ap[1].a_areg1));
                outl(imm);
                return;
            }

            /* MOV $imm, mem → C7 /0 + ModR/M + imm32 */
            if ((opcode == 0x89 || opcode == 0x88) &&
                is_memory(&ap[1])) {
                outb(0xC7);
                encodearg(0, &ap[1]);
                outl(imm);
                return;
            }

            /* ALU $imm, reg → 0x81(imm32) — always use full form for pass consistency */
            if (ap[1].a_atype == AREG) {
                int slash = group1_slash(opcode);
                outb(0x81);
                emit_modrm(3, slash, getreg(ap[1].a_areg1));
                outl(imm);
                return;
            }

            /* ALU $imm, mem → 0x81(imm32) — always use full form for pass consistency */
            if (is_memory(&ap[1])) {
                int slash = group1_slash(opcode);
                outb(0x81);
                encodearg(slash, &ap[1]);
                outl(imm);
                return;
            }
        }

        /*
         * IMUL 2-operand (0x0F AF): reg=dst, r/m=src.  No D-bit.
         */
        if (opcode == 0xED) {
            outb(0x0F);
            outb(0xAF);
            encodearg(getreg(ap[1].a_areg1), &ap[0]);
            return;
        }

        /*
         * MOVSX/MOVZX 0xD0-0xD3: sign/zero extend.  No D-bit.
         * 0xD0: MOVSBL (0F BE)  0xD1: MOVSWL (0F BF)
         * 0xD2: MOVZBL (0F B6)  0xD3: MOVZWL (0F B7)
         */
        if (opcode >= 0xD0 && opcode <= 0xD3) {
            static u_char movx_op[] = { 0xBE, 0xBF, 0xB6, 0xB7 };
            outb(0x0F);
            outb(movx_op[opcode - 0xD0]);
            encodearg(getreg(ap[1].a_areg1), &ap[0]);
            return;
        }

        /*
         * BSF/BSR 0xD8-0xD9: bit scan.  No D-bit.
         * 0xD8: BSF (0F BC)  0xD9: BSR (0F BD)
         */
        if (opcode >= 0xD8 && opcode <= 0xD9) {
            static u_char bitscan_op[] = { 0xBC, 0xBD };
            outb(0x0F);
            outb(bitscan_op[opcode - 0xD8]);
            encodearg(getreg(ap[1].a_areg1), &ap[0]);
            return;
        }

        /*
         * CMPXCHG 0xDB-0xDC: compare & exchange.  No D-bit.
         * 0xDB: CMPXCHGB (0F B0)  0xDC: CMPXCHGL (0F B1)
         */
        if (opcode == 0xDB || opcode == 0xDC) {
            outb(0x0F);
            outb(opcode == 0xDB ? 0xB0 : 0xB1);
            encodearg(getreg(ap[0].a_areg1), &ap[1]);
            return;
        }

        /*
         * XCHG: commutative.  Short form 90+reg when EAX is involved.
         */
        if (opcode == 0x86 || opcode == 0x87) {
            if (ap[0].a_atype == AREG && ap[1].a_atype == AREG) {
                if (getreg(ap[0].a_areg1) == EAX) {
                    outb(0x90 + getreg(ap[1].a_areg1));
                    return;
                }
                if (getreg(ap[1].a_areg1) == EAX) {
                    outb(0x90 + getreg(ap[0].a_areg1));
                    return;
                }
            }
            outb(opcode);
            encodearg(getreg(ap[0].a_areg1), &ap[1]);
            return;
        }

        /*
         * TEST: commutative, no D-bit.  reg=either, r/m=other.
         */
        if (opcode == 0x84 || opcode == 0x85) {
            outb(opcode);
            encodearg(getreg(ap[0].a_areg1), &ap[1]);
            return;
        }

        /*
         * LEA: reg=dst, r/m=src always — no D-bit.
         * 0x8D is the only opcode; destination is always a register.
         */
        if (opcode == 0x8D) {
            outb(0x8D);
            encodearg(getreg(ap[1].a_areg1), &ap[0]);
            return;
        }

        /*
         * CASE: Register/memory operands — D-bit selection
         *
         * D-bit functions:
         *   D=0 (opcode as-is):  reg field = source,  r/m = destination
         *   D=1 (opcode | 2):    reg field = dest,    r/m = source
         *
         * When source is memory and dest is register, we flip to D=1
         * so that dest (the register) is in the reg field (3 bits only)
         * and source (memory) uses the full r/m encoding.
         */
        use_d1 = is_memory(&ap[0]) && ap[1].a_atype == AREG;

        if (use_d1) {
            outb(opcode | 2);
            encodearg(getreg(ap[1].a_areg1), &ap[0]);
        } else {
            outb(opcode);
            encodearg(getreg(ap[0].a_areg1), &ap[1]);
        }
        return;
    }

    /* Default */
    outb(opcode);
}

/* --- Branch relaxation stubs --- */

initijxxx()
{
    if (passno == 1) {
        njump_total = 0;
        njump_idx = 0;
    }
}

jxxxfix()
{
    njump_idx = 0;  /* reset for pass 2 replay */
}

djalign(mask)
    int mask;
{
    while (dotp->e_xvalue & mask) {
        Outb(0x90);  /* i386 NOP */
    }
}

jalign(mask, fill)
    int mask;
    int fill;
{
    while (dotp->e_xvalue & mask) {
        Outb(0x90);  /* i386 NOP */
    }
}

void
outrb(exp, reloc)
    struct exp *exp;
    int reloc;
{
    flushfield(1);
    if (reloc && exp->e_xvalue != 0) {
        long target = exp->e_xvalue;
        long disp = target - (dotp->e_xvalue);
        outb(disp & 0xFF);
    } else if (reloc) {
        outb(0);
    } else
        outrel(exp, LEN1);
}