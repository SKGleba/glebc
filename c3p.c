#ifndef __C3P_C__
#define __C3P_C__

/* Custom C-sized Code Processor Machine
op types: (S)ingle, e(X)tended, (D)ouble
op subtypes: (J)ump, u(P)date
NAr:
	C - 12-op-sized context window with ops
	I - next op idx in context
	P - result from last Pop
	A - instr arg (0-11: nC, 12-15: gp)|imm
	L - loop start idx
GPr prefill:
	12: workbuf haddr
	13: 0/(x64: workbuf haddr h2)
	14:	0
	15: -1
opS:
	@0:4 a0
	@4:8 mods
	@12:4 opcode
	@16:4 a1
	 | @16:e a1_imm16 (mod A1IMM)
	@20:12 a1_imm12 (mod PTRA1)
opX:
	@0:4 a0
	@4:6 mods
	@10:2 opcode[4:2]
	@12:4 opcode
	@16:4 a1
	 | @16:12 a1_imm12 (mod A1IMM)
	@20:8 a1_imm8 (mod PTRA1)
	@28:4 a2
opD: (op1 a1 == op2 a0)
	@0:4 op1 a0
	@4:8 op1 mods
	@12:4 op1 opcode
	@16:4 op1 a1
	@16:4 op2 a0
	@20:4 op2 mods[:4]
	@24:4 op2 opcode
	@28:4 op2 a1
*/

//#define C3PM_64BIT // host is a 64bit machine
//#define C3PM_PRINT printf
//#define C3PM_STRICT // disable relaxed args parsing

#ifndef C3P_INHTYPES
	typedef unsigned char uint8_t;
	typedef unsigned short int uint16_t;
	typedef unsigned int uint32_t;
	typedef unsigned long long uint64_t;
	typedef int bool;
	#define true 1
	#define false 0
	#define NULL (void*)0
#endif

#define C3PM_JDCA2RILT (0x00010000 / sizeof(uint32_t)) // host AS start for JDC

enum C3P_MODS {
	C3P_MOD_PTRA0 = 0, // use *c[a0] (for !(!JDC Jops))
	C3P_MOD_JRSET = C3P_MOD_PTRA0, // c[a0] instead of P, I=C\L if cond for !JDC Jops
	C3P_MOD_PTRA1, // use *(c[a1]+a1_imm12)
	C3P_MOD_TIM16 = C3P_MOD_PTRA1, // lsh16 a1_imm16 (for A1IMM)
	C3P_MOD_SWAPA, // swap a0 and a1 (for !(!JDC Jops))
	C3P_MOD_JEQUS = C3P_MOD_SWAPA, // add equ to !JDC Jops comp - !=:=,<:<=,>:>=
	C3P_MOD_NOPCG, // dont update the P reg (for Pops)
	C3P_MOD_JSIGC = C3P_MOD_NOPCG, // signed compare (for JLT/JGT)
	C3P_MOD_JWAIT = C3P_MOD_NOPCG, // wait until cond (for JNE)
	C3P_MOD_JRET0 = C3P_MOD_NOPCG, // c[a0]=c[a1], ret c[a0] (for JDC)
	C3P_MOD_A2IMM = C3P_MOD_NOPCG, // a2 is imm (for Xops)
	C3P_MOD_A1RCR, // a1 uses root_c[a1_imm] (for !Dops)
	C3P_MOD_LPSET = C3P_MOD_A1RCR, // L=I-1 (for Dops)
	C3P_MOD_A1IMM, // a1 is imm, disables PTRA1 (for !Dops)
	C3P_MOD_CTXMV = C3P_MOD_A1IMM, // C=I-1 (for Dops)
	C3P_MOD_ISDOP, // is double op (for !Xops)
	C3P_MOD_EXTND = 7, // is an extewnded op, also xop MSB
};
#define C3P_MOD(_m, _n) ((_m) & (1 << (C3P_MOD##_n)))

// 0-invalid, 1-15 base ops, 32+ extended ops
enum C3P_OPS {
	C3P_OP_INVALID = 0,
	// start of J-ops
	C3P_OP_JDC, // C=c[a1]|reset+c[a1] & I=a0
	C3P_OP_RET = C3P_OP_JDC, // JRET0: c[a0] = c[a1], exit with status c[a0]
	C3P_OP_JNE, // I=a0 if c[a1] != P
	C3P_OP_JLT, // I=a0 if c[a1] < P
	C3P_OP_JGT, // I=a0 if c[a1] > P
	C3P_OP__JOPSEND = C3P_OP_JGT,
	// start of P-ops
	C3P_OP_MOV, // c[a0] = c[a1] 		| P = c[a0]
	C3P_OP_ADD, // c[a0] += c[a1]		| P = c[a0]
	C3P_OP_SUB, // c[a0] -= c[a1] 		| P = c[a0]
	C3P_OP_MOD, // c[a0] %= c[a1] 		| P = c[a0]
	C3P_OP_MUL, // c[a0] *= c[a1] 		| P = c[a0]
	C3P_OP_DIV, // c[a0] /= c[a1] 		| P = c[a0]
	C3P_OP_AND, // c[a0] &= c[a1] 		| P = c[a0]
	C3P_OP_OR, // c[a0] |= c[a1] 		| P = c[a0]
	C3P_OP_XOR, // c[a0] ^= c[a1] 		| P = c[a0]
	C3P_OP_LSH, // c[a0] <<= c[a1] 		| P = c[a0]
	C3P_OP_RSH, // c[a0] >>= c[a1] 		| P = c[a0]
	// start of extended ops
	C3P_OP_MOV8 = 32, // c[a0] = c[a1] (8b, pos=c[a2]::b(A<<2)&3)
	C3P_OP__XOPSTART = C3P_OP_MOV8,
	C3P_OP_MOV16, // c[a0] = c[a1] (16b, half=c[a2]::b(A<<1)&1)
	C3P_OP_MOV32, // c[a0] = c[a1] (32b, +ctx=c[a2]::b(A<<2)&3)
	C3P_OP_MOV64, // c[a0] = c[a1] (64b, +ctx=c[a2]::b(A<<2)&3)
	C3P_OP_MOVXX, // c[a0]+x <= c[a1]+x (x = [0 => c[a2]+1 * 32b])
	C3P_OP_MOVX0, // c[a0]+x <= c[a1] (^)
	C3P_OP_MOV0X, // c[a0] <= c[a1]+x (^)
	C3P_OP_SET128, // c[a0] <= c[a1] (128b, ?set32=c[a2]::b(A<<1)&1)
	C3P_OP_HOSTX, // c[a0] = &c[a1](*(c[a1]+x+1)..) (x++=c[a2]::b(A<<1)&1)
};

enum C3P_MRETS {
	C3PMR_OK = 0,
	C3PMR_EBADARG,
	C3PMR_EBADOP,
	C3PMR_EBAD2OP,
	C3PMR_EBADMOD,
	C3PMR_EZDIV,
	C3PMR_EUNKOPC,
	C3PMR_EBADJDCD,
	C3PMR_EUNUSE,
	C3PMR_ETIMEOUT,
};

#define C3P_ROOT_SIZE 0x1A
struct c3p_root_s {
	union {
		uint32_t d[C3P_ROOT_SIZE];
		struct {
			union {
				void *reset;
				uint64_t reset64;
			};
			union {
				void *work;
				uint64_t work64;
			};
			uint32_t num; // total number of ops from reset
			uint32_t pos; // current context offset from reset
			union {
				uint32_t *optr;
				uint64_t optr64;
			};
#ifdef C3PM_64BIT
			uint32_t h[2]; // a0/a1 high halfs
#else
			uint32_t reservedA[2];
#endif
			int ret;
			uint32_t l; // loop start idx
			union {
				uint32_t *c; // 12-op-sized context window with ops
				uint64_t c64;
			};
			uint32_t i; // current op idx in context
			uint32_t p; // result from last Pop
			
			uint32_t a[4]; // instr arg a0, a1|a1_imm16, a2, a1_imm12|a1_imm8
			uint32_t g[4]; // GPr
		};
	};
};
_Static_assert(sizeof(struct c3p_root_s) == (C3P_ROOT_SIZE * sizeof(uint32_t)), "c3p_root_s size mismatch");


// ^ H | v C


#ifdef C3PM_64BIT
    #define uptr_t uint64_t
#else
    #define uptr_t uint32_t
#endif

#ifdef C3PM_PRINT
static const char *c3pm_opcodes[] = {
    "INVALID0",
    "JDC", "JNE", "JLT", "JGT", 
    "MOV", "ADD", "SUB", "MOD", "MUL", "DIV", "AND", "OR", "XOR", "LSH", "RSH",
    "MOV8", "MOV16", "MOV32", "MOV64", "MOVXX", "MOV0X", "MOVX0", "SET128","HOSTX"
};
static void c3pm_dstate(int step, struct c3p_root_s *r, uint32_t t, uint32_t o, uint32_t volatile *ca0, uint32_t volatile *ca1, uint32_t volatile *ca2, unsigned int cycles, unsigned int timeout) {
    C3PM_PRINT("c3pm_dstate(%d, %p, %d, %d/%d):\n", step, r, r->ret, cycles, timeout);
    C3PM_PRINT(" reset=%p/%d, num=%08X, pos=%08X, work=%p\n", r->reset, r->l, r->num, r->pos, r->work);
    if (step > 0) {
        C3PM_PRINT(" c=%p, i=%08X, p=%08X, a={%X, %X, %X, %X}\n", r->c, r->i, r->p, r->a[0], r->a[1], r->a[2], r->a[3]);
        C3PM_PRINT(" optr=%p, op=%08X, o=%08X(%s)\n", r->optr, *(r->optr), o, c3pm_opcodes[o < 16 ? o : (o - 16)]);
        C3PM_PRINT(" t=%08X, ca0=%p(0x%08X), ca1=%p(0x%08X), ca2=%p(0x%08X)\n", t, ca0, *ca0, ca1, *ca1, ca2, *ca2);
    }
    for (int i = 0; i < 0xC; i += 4)
        C3PM_PRINT(" %d={%08X, %08X, %08X, %08X}\n", i, r->c[i], r->c[i+1], r->c[i+2], r->c[i+3]);
    C3PM_PRINT(" g={%08X, %08X, %08X, %08X}\n", r->g[0], r->g[1], r->g[2], r->g[3]);
}
#else
#define c3pm_dstate(...)
#endif

#define c3p_xorswap(_a, _b, _it, _ot) { _a = _ot (_it _a ^ _it _b); _b = _ot (_it _b ^ _it _a); _a = _ot (_it _a ^ _it _b); } // heh
static int c3pm(unsigned int num, void *work, void *reset, unsigned int timeout) {
#ifndef C3PM_STRICT
        if (!reset)
            reset = work;
    #ifndef C3PM_64BIT
        if (!reset) {
            reset = (void *)num;
            num = 0xC;
        }
    #endif
#endif
    if (!reset)
        return -C3PMR_EBADARG;

    struct c3p_root_s r;
    r.reset64 = (uint64_t)((uptr_t)reset);
    r.num = num;
    r.work64 = (uint64_t)((uptr_t)work);

    r.c64 = (uint64_t)((uptr_t)reset);
    r.i = 0;
    r.p = 0;
    r.l = 0;
    r.ret = C3PMR_OK;
    r.pos = 0;
    r.g[1] = r.g[2] = 0;
    *(uptr_t *)r.g = (uptr_t)work;
    r.g[3] = -1;
    unsigned int cycles = 0;
    c3pm_dstate(0, &r, 0, 0, NULL, NULL, NULL, cycles, timeout);
    while ((r.pos + r.i) < r.num) {
        r.ret = -C3PMR_EBADOP;
        r.optr64 = (uint64_t)((uptr_t)&r.c[r.i]);
        uint32_t op = *r.optr;
        int o = ((op >> 12) & 0b1111);
        if (!o && !((op >> 10) & 0b11))
            break;
        r.i++;

        r.ret = -C3PMR_EBADMOD;
        int m = (op >> 4) & 0xFF;
        bool isx = !!C3P_MOD(m, _EXTND);
        bool is2 = isx ? false : !!C3P_MOD(m, _ISDOP);
        bool a1i = is2 ? false : !!C3P_MOD(m, _A1IMM);
        r.a[0] = op & 0b1111;
        r.a[1] = (op >> 16) & 0xFFFF;
        r.a[2] = (op >> 28) & 0b1111;
        r.a[3] = (a1i || is2) ? 0 : (op >> 20) & 0xFFF;
        if (isx) {
            r.a[1] &= 0xFFF;
            r.a[3] = (r.a[3] & 0x80) ? -(r.a[3] & 0x7F) : (r.a[3] & 0x7F);
            o |= (((op >> 10) & 0b11) << 4);
        } else if (!o) { 
            r.ret = -C3PMR_EBADOP; 
            break; 
        } else
            r.a[3] = (r.a[3] & 0x800) ? -(r.a[3] & 0x7FF) : (r.a[3] & 0x7FF);
        if (!a1i) {
            if (r.a[3] && !C3P_MOD(m, _PTRA1) && isx)
                break;
            r.a[1] &= 0b1111;
        } else if (C3P_MOD(m, _TIM16))
            r.a[1] <<= 16;

        if (is2) {
            if (C3P_MOD(m, _CTXMV)) {
                r.i -= !!r.i;
                r.c = &r.c[r.i];
                r.pos += r.i;
                r.i = 0;
                r.l = 0;
            } else if (C3P_MOD(m, _LPSET))
                r.l = r.i - (1 * !!r.i);
        }

        uint32_t volatile *ca0, *ca1, *ca2;
        uint32_t t = 0;
l_C3Pm_pdop:
        ca0 = (r.a[0] >= 12) ? &r.g[r.a[0] - 12] : &r.c[r.a[0]];
        if (!is2 && C3P_MOD(m, _A1RCR))
            ca1 = &r.d[(r.a[1] >= C3P_ROOT_SIZE) ? (C3P_ROOT_SIZE - 1) : r.a[1]];
        else
            ca1 = a1i ? &r.a[1] : ((r.a[1] >= 12) ? &r.g[r.a[1] - 12] : &r.c[r.a[1]]);
        if (isx && !C3P_MOD(m, _A2IMM))
            ca2 = (r.a[2] >= 12) ? &r.g[r.a[2] - 12] : &r.c[r.a[2]];
        else
            ca2 = &r.a[2];
        if (C3P_MOD(m, _PTRA0)) {
            if ((o > C3P_OP__JOPSEND) || (o == C3P_OP_JDC))
#ifdef C3PM_64BIT
                ca0 = (uint32_t volatile *)(((uint64_t)r.h[0] << 32) | (uint64_t)*ca0);
#else
                ca0 = (uint32_t volatile *)(*ca0);
#endif
        } else if (o <= C3P_OP__JOPSEND)
            ca0 = &r.a[0];
        if (!a1i && C3P_MOD(m, _PTRA1))
#ifdef C3PM_64BIT
            ca1 = (uint32_t volatile *)((((uint64_t)r.h[1] << 32) | (uint64_t)*ca1) + (int)r.a[3]);
#else
            ca1 = (uint32_t volatile *)((uint32_t)*ca1 + (int)r.a[3]);
#endif
        if (C3P_MOD(m, _SWAPA) && ((o > C3P_OP__JOPSEND) || (o == C3P_OP_JDC)))
            c3p_xorswap(ca0, ca1, (uptr_t), (uint32_t volatile *));

        r.ret = C3PMR_OK;
        if (!isx && (o > C3P_OP__JOPSEND)) 
            t = *ca1;
        c3pm_dstate(1, &r, t, o, ca0, ca1, ca2, cycles, timeout);
        switch (o) {
            case C3P_OP_JDC:
                t = *ca1;
                if (C3P_MOD(m, _JRET0)) {
                    *ca0 = *ca1;
                    r.ret = *ca0;
                } else { // warn: absolute _host_ addr jump if > JDCA2RILT
                    if (t < C3PM_JDCA2RILT) {
                        if (t > r.num) { r.ret = -C3PMR_EBADJDCD; break; }
                        r.pos = t;
                        r.c = (uint32_t *)((uptr_t)r.reset + (t * sizeof(uint32_t)));
                    } else { // we break the convention here, TODO
                        r.pos = 0;
                        r.c = (uint32_t *)(*(uptr_t *)ca1);
                    }
                    r.i = *ca0;
                }
            break; case C3P_OP_JNE:
                do {
                    t = *ca1;
                    uint32_t p = C3P_MOD(m, _JRSET) ? *ca0 : r.p;
                    if (C3P_MOD(m, _JEQUS)) {
                        if (t == p) {
                            r.i = C3P_MOD(m, _JRSET) ? r.l : *ca0;
                            break;
                        }
                    } else if (t != p) {
                        r.i = C3P_MOD(m, _JRSET) ? r.l : *ca0;
                        break;
                    }
                } while (C3P_MOD(m, _JWAIT));
            break; case C3P_OP_JLT: {
                t = *ca1;
                uint32_t p = C3P_MOD(m, _JRSET) ? *ca0 : r.p;
                if (C3P_MOD(m, _JSIGC)) {
                    if ((int)t < (int)p)
                        r.i = C3P_MOD(m, _JRSET) ? r.l : *ca0;
                    else if (C3P_MOD(m, _JEQUS) && ((int)t <= (int)p))
                        r.i = C3P_MOD(m, _JRSET) ? r.l : *ca0;
                } else {
                    if (t < p)
                        r.i = C3P_MOD(m, _JRSET) ? r.l : *ca0;
                    else if (C3P_MOD(m, _JEQUS) && (t <= p))
                        r.i = C3P_MOD(m, _JRSET) ? r.l : *ca0;
                }
            } break; case C3P_OP_JGT: {
                t = *ca1;
                uint32_t p = C3P_MOD(m, _JRSET) ? *ca0 : r.p;
                if (C3P_MOD(m, _JSIGC)) {
                    if ((int)t > (int)p)
                        r.i = C3P_MOD(m, _JRSET) ? r.l : *ca0;
                    else if (C3P_MOD(m, _JEQUS) && ((int)t >= (int)p))
                        r.i = C3P_MOD(m, _JRSET) ? r.l : *ca0;
                } else {
                    if (t > p)
                        r.i = C3P_MOD(m, _JRSET) ? r.l : *ca0;
                    else if (C3P_MOD(m, _JEQUS) && (t >= p))
                        r.i = C3P_MOD(m, _JRSET) ? r.l : *ca0;
                }
            } break;
            case C3P_OP_MOV:
            break; case C3P_OP_ADD:
                t += *ca0;
            break; case C3P_OP_SUB:
                t = *ca0 - t;
            break; case C3P_OP_MOD:
                t = *ca0 % t;
            break; case C3P_OP_MUL:
                t *= *ca0;
            break; case C3P_OP_DIV:
                if (t)
                    t = *ca0 / t;
                else
                    r.ret = -C3PMR_EZDIV;
            break; case C3P_OP_AND:
                t = *ca0 & t;
            break; case C3P_OP_OR:
                t |= *ca0;
            break; case C3P_OP_XOR:
                t ^= *ca0;
            break; case C3P_OP_LSH:
                t = *ca0 << (t % 32);
            break; case C3P_OP_RSH:
                t = *ca0 >> (t % 32);
                break;
            case C3P_OP_MOV8:
                *(uint8_t volatile *)((uptr_t)ca0 + (*ca2 & 3))
                    = *(uint8_t volatile *)((uptr_t)ca1 + ((*ca2 >> 2) & 3));
            break; case C3P_OP_MOV16:
                *(uint16_t volatile *)((uptr_t)ca0 + ((*ca2 & 1) * 2))
                    = *(uint16_t volatile *)((uptr_t)ca1 + (((*ca2 >> 1) & 1) * 2));
            break; case C3P_OP_MOV32:
            case C3P_OP_MOV64:
                if (t = ((*ca2 >> 2) & 3), t)
                    ca1 = (uint32_t volatile *)((uptr_t)*ca1 + ((t == 3) ? (uptr_t)r.work : ((t == 2) ? (uptr_t)&r : (uptr_t)r.c)));
                if (t = (*ca2 & 3), t)
                    ca0 = (uint32_t volatile *)((uptr_t)*ca0 + ((t == 3) ? (uptr_t)r.work : ((t == 2) ? (uptr_t)&r : (uptr_t)r.c)));
                if (o == C3P_OP_MOV32)
                    *ca0 = *ca1;
                else
                    *(uint64_t volatile *)ca0 = *(uint64_t volatile *)ca1;
            break; case C3P_OP_MOVXX:
            case C3P_OP_MOVX0:
            case C3P_OP_MOV0X:
                t = *ca2 + 1;
                for (int x = 0; x < t; x++)
                    *(uint32_t volatile *)((uptr_t)ca0 + ((o != C3P_OP_MOV0X) * (x * 4))) 
                        = *(uint32_t volatile *)((uptr_t)ca1 + ((o != C3P_OP_MOVX0) * (x * 4)));
            break; case C3P_OP_SET128:
                for (int x = 0; x < 4; x++) {
                    if (*ca2 & (1 << x))
                        ca0[x] = ca1[x];
                }
            break; case C3P_OP_HOSTX:
                {
                    t = 1;
                    uptr_t xargs[4];
                    for (int x = 0; x < 4; x++)
                        xargs[x] = (*ca2 & (1 << x)) ? *(uptr_t volatile *)((t++ * sizeof(uptr_t)) + (uptr_t)ca1) : 0;
                    *ca0 = ((uint32_t (*)())ca1)(xargs[0], xargs[1], xargs[2], xargs[3]);
                }
                break;
            default:
                r.ret = -C3PMR_EUNKOPC;
                break;
        }
        if ((r.ret != C3PMR_OK) || ((o == C3P_OP_JDC) && C3P_MOD(m, _JRET0))) {
            c3pm_dstate(2, &r, t, o, ca0, ca1, ca2, cycles, timeout);
            break;
        }
        if ((o > C3P_OP__JOPSEND) && (o < C3P_OP__XOPSTART)) {
            *ca0 = t;
            if (!(C3P_MOD(m, _NOPCG)))
                r.p = t;
        }
        if (is2) {
            c3pm_dstate(3, &r, t, o, ca0, ca1, ca2, cycles, timeout);
            o = (op >> 24) & 0b1111;
            if (!o) { r.ret = -C3PMR_EBAD2OP; break; }
            m = (op >> 20) & 0b1111;
            r.a[0] = (op >> 16) & 0b1111;
            r.a[1] = (op >> 28) & 0b1111;
            r.a[2] = 0;
            r.a[3] = 0;
            is2 = isx = a1i = false;
            goto l_C3Pm_pdop;
        }

        c3pm_dstate(4, &r, t, o, ca0, ca1, ca2, cycles, timeout);
        cycles++;
        if (timeout && cycles >= timeout) {
            r.ret = -C3PMR_ETIMEOUT;
            break;
        }
    }
    c3pm_dstate(-1, &r, 0, 0, NULL, NULL, NULL, cycles, timeout);
    return r.ret;
}

#undef uptr_t

#endif // __C3P_C__