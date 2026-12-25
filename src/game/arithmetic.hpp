#pragma once
#include <assert.h>
#include <stdint.h>

// A 68000 can only multiply and divide by 16-bit numbers, and the compiler calls
// slow routines for anything wider. Nearly everything in the rules fits, so say so.
// The results are the same on every machine.
namespace cow {
// Both factors must fit in 16 bits.
constexpr int times(int a, int b) {
#ifndef __mc68000__
    assert(a == int16_t(a) && b == int16_t(b));
#else
    // The compiler does not always notice that both factors are short.
    if (!__builtin_is_constant_evaluated() && !__builtin_constant_p(a * b)) {
        asm("muls.w %1,%0" : "+d"(a) : "dm"(int16_t(b)) : "cc");
        return a;
    }
#endif
    return int16_t(a) * int16_t(b);
}
// Divide, rounding towards zero. The divisor and result must fit in 16 bits.
constexpr int over(int n, int divisor) {
#ifdef __mc68000__
    if (!__builtin_is_constant_evaluated() && !__builtin_constant_p(n / divisor)) {
        asm("divs.w %1,%0" : "+d"(n) : "dm"(int16_t(divisor)) : "cc");
        return int16_t(n);
    }
#else
    assert(divisor == int16_t(divisor) && n / divisor == int16_t(n / divisor));
#endif
    return n / divisor;
}
// Any number times one that fits in 16 bits. The result must fit in 32.
constexpr uint32_t product(uint32_t n, uint16_t factor) {
#if defined(__mc68000__) && !defined(__mc68020__)
    if (!__builtin_is_constant_evaluated()) {
        uint32_t low = n, high = n >> 16;
        asm("mulu.w %1,%0" : "+d"(low) : "dm"(factor) : "cc");
        asm("mulu.w %1,%0" : "+d"(high) : "dm"(factor) : "cc");
        return low + (high << 16);
    }
#endif
    return n * factor;
}
// The remainder of any number, by a divisor that fits in 16 bits.
constexpr int remainder(uint32_t n, uint16_t divisor) {
#ifdef __mc68000__
    if (!__builtin_is_constant_evaluated()) {
        // Long division, 16 bits at a time. Each remainder is left in the high word.
        uint32_t part = n >> 16;
        if (part)
            asm("divu.w %1,%0" : "+d"(part) : "dm"(divisor) : "cc");
        part = (part & 0xffff0000) | (n & 0xffff);
        asm("divu.w %1,%0" : "+d"(part) : "dm"(divisor) : "cc");
        return part >> 16;
    }
#endif
    return n % divisor;
}
// Divide any number by one that fits in 16 bits.
constexpr uint32_t quotient(uint32_t n, uint16_t divisor) {
#ifdef __mc68000__
    if (!__builtin_is_constant_evaluated()) {
        uint32_t high = 0, part = n;
        if (n >> 16) {
            high = n >> 16;
            asm("divu.w %1,%0" : "+d"(high) : "dm"(divisor) : "cc");
            part = (high & 0xffff0000) | (n & 0xffff);
        }
        asm("divu.w %1,%0" : "+d"(part) : "dm"(divisor) : "cc");
        return high << 16 | (part & 0xffff);
    }
#endif
    return n / divisor;
}

// Square roots of 64 to 255, in sixteenths.
struct Roots {
    uint8_t of[192]{};
    constexpr Roots() {
        int r = 128;
        for (int i = 0; i < 192; ++i) {
            while (r < 255 && (r + 1) * (r + 1) <= (64 + i) * 256 + 128)
                ++r;
            of[i] = r;
        }
    }
};
inline constexpr Roots roots;

// The integer part of the square root of a number below 4096 * 4096 * 4.
constexpr int root(int n) {
    if (n < 0x10000) {
        // One bit at a time
        uint16_t rest = n, r = 0;
        for (uint16_t bit = 0x4000; bit; bit >>= 2) {
            const uint16_t trial = r + bit;
            r >>= 1;
            if (trial <= rest) {
                rest -= trial;
                r += bit;
            }
        }
        return r;
    }
    // Look up the leading bits, then improve the guess with one step of Newton's
    // method, which never ends up below the root and at most one above it.
    int shift = 1;
    for (int top = n >> 18; top; top >>= 2)
        ++shift;
    const int guess = roots.of[(n >> (2 * shift + 8)) - 64] << shift;
    int r = (guess + over(n, guess)) >> 1;
    if (times(r, r) > n)
        --r;
    return r;
}
} // namespace cow
