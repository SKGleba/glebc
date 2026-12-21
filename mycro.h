#ifndef __MYCRO_H__
#define __MYCRO_H__

/*
 Generic macros/utils shared across multiple projects
*/

// atrocious, but i love it
#define p8 *(uint8_t*)
#define p16 *(uint16_t*)
#define p32 *(uint32_t*)
#define p64 *(uint64_t*)
#define v8p *(volatile uint8_t*)
#define v16p *(volatile uint16_t*)
#define v32p *(volatile uint32_t*)
#define v64p *(volatile uint64_t*)

// bit manip
#define BITF(_n) (~(-1 << (_n)))
#define BITFL(_n) (BITF((_n) + 1))
#define BITN(_n) (1 << (_n))
#define BITNVAL(_n, _val) ((_val) << (_n))
#define BITNVALM(_n, _val, _mask) (((_val) & (_mask)) << (_n))
#define XBITN(_v, _n) (((_v) >> (_n)) & 1)
#define XBITNVALM(_v, _n, _mask) (((_v) >> (_n)) & (_mask))
#define BSWAP16(x) ((((uint32_t)x << 8) & 0xff00) | (((uint32_t)x >> 8) & 0x00ff))
#define BSWAP24(x) ((((uint32_t)x << 16) & 0xff0000) | (((uint32_t)x >> 8) & 0x00ff00) | (((uint32_t)x >> 24) & 0x0000ff))
#define BSWAP32(x) ((((uint32_t)x << 24) & 0xff000000) | (((uint32_t)x << 8) & 0x00ff0000) | (((uint32_t)x >> 8) & 0x0000ff00) | (((uint32_t)x >> 24) & 0x000000ff))

/*
 enum-based bitfield mgr
 e.g.u:
  enum MYFIELD {
    MYF_A = 0, // 1 bit
    MYF_B, // 4 bits
    MYF_B__L = MYF_B + 3, // last bit of MYF_B
    MYF_C
  };
  int b = LENUM_GET(MYF_B, f);
  b =..
  f &= ~LENUM_MASK(MYF_B);
  f |= LENUM_PUT(MYF_B, b);
*/
#define LENUM_MASK(_s) ((1 << (1 + (_s##__L) - (_s))) - 1)
#define LENUM_PUT(_s, _v) (((_v) & LENUM_MASK(_s)) << (_s))
#define LENUM_GET(_s, _f) (((_f) >> (_s)) & LENUM_MASK(_s))
#define BENUM_MASK BITN
#define BENUM_PUT(_s, _v) BITNVALM((_s), (_v), 1)
#define BENUM_GET XBITN

/* 
 macro selector based on argc
 e.g.u:
  #define _hexdump(addr, length) debug_printRange((uint32_t)addr, length, 1, ' ')
  #define _hexdump_addr(addr, length, show_addr) debug_printRange((uint32_t)addr, length, show_addr, ' ')
  #define _hexdump_full(addr, length, show_addr, delim) debug_printRange((uint32_t)addr, length, show_addr, delim)
  #define hexdump(...) FUN_VAR4(__VA_ARGS__, _hexdump_full, _hexdump_addr, _hexdump)(__VA_ARGS__)
 Then hexdump() will call the appropriate submacro.
*/
#define FUN_VAR2(_1, _2, _fun, ...) _fun
#define FUN_VAR3(_1, _2, _3, _fun, ...) _fun
#define FUN_VAR4(_1, _2, _3, _4, _fun, ...) _fun
#define FUN_VAR5(_1, _2, _3, _4, _5, _fun, ...) _fun

// e.g.u: xorswap(ca0, ca1, (uptr_t), (uint32_t volatile *))
#define xorswap(_a, _b, _it, _ot) { _a = _ot (_it _a ^ _it _b); _b = _ot (_it _b ^ _it _a); _a = _ot (_it _a ^ _it _b); } // heh

// misc
#define ARRAYSIZE(x) ((sizeof(x) / sizeof(0 [x])) / ((size_t)(!(sizeof(x) % sizeof(0 [x])))))
#define CONCAT44(high, low) ((((uint64_t)high) << 32) | ((uint64_t)low))
#define CONCAT22(high, low) ((((uint32_t)high) << 16) | ((uint32_t)low))
#define CONCAT11(high, low) ((((uint16_t)high) << 8) | ((uint16_t)low))

#endif // __MYCRO_H__