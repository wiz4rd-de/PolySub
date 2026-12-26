#pragma once

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <numbers>

#if defined(__aarch64__) || defined(_M_ARM64)
#if defined(_MSC_VER)
#include <intrin.h>
#endif
#else
#include <xmmintrin.h>
#endif

namespace polysub
{

/** 2^x, relative error below 1e-10 in the range the engine uses. */
inline double fastExp2(double x)
{
    x = std::clamp(x, -1000.0, 1000.0);
    const double whole = std::floor(x + 0.5);
    const double r = (x - whole) * std::numbers::ln2;
    const double p =
        1.0
        + r * (1.0
               + r * (1.0 / 2
                      + r * (1.0 / 6
                             + r * (1.0 / 24
                                    + r * (1.0 / 120
                                           + r * (1.0 / 720 + r * (1.0 / 5040 + r * (1.0 / 40320 + r / 362880))))))));
    const auto bits = static_cast<std::uint64_t>(static_cast<std::int64_t>(whole) + 1023) << 52;
    return p * std::bit_cast<double>(bits);
}
/** e^x */
inline double fastExp(double x) { return fastExp2(x * (1.0 / std::numbers::ln2)); }

/** xorshift32 of R-E20. */
struct Random
{
    std::uint32_t state = 1;

    void seed(std::uint32_t stream, std::uint32_t layer, std::uint32_t voice)
    {
        state = 0x9E3779B9u * (1u + 4096u * stream + 64u * layer + voice);
        if (state == 0)
            state = 1;
        for (int i = 0; i < 16; ++i)
            next();
    }
    std::uint32_t next()
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }
    /** One draw in [-1, 1). */
    double u() { return static_cast<double>(next()) / 2147483648.0 - 1.0; }
    /** Unit variance, from four draws. */
    double g()
    {
        double s = 0;
        for (int i = 0; i < 4; ++i)
            s += u();
        return 0.866 * s;
    }
};

/** Flush-to-zero while the engine runs; restores the caller's mode. */
class ScopedFlushDenormals
{
public:
#if defined(_MSC_VER) && defined(_M_ARM64)
    ScopedFlushDenormals() : saved(static_cast<std::uint64_t>(_ReadStatusReg(ARM64_FPCR)))
    {
        _WriteStatusReg(ARM64_FPCR, static_cast<__int64>(saved | (1ull << 24)));
    }
    ~ScopedFlushDenormals() { _WriteStatusReg(ARM64_FPCR, static_cast<__int64>(saved)); }

private:
    std::uint64_t saved;
#elif defined(__aarch64__)
    ScopedFlushDenormals()
    {
        asm volatile("mrs %0, fpcr" : "=r"(saved));
        const std::uint64_t flushed = saved | (1ull << 24);
        asm volatile("msr fpcr, %0" : : "r"(flushed));
    }
    ~ScopedFlushDenormals() { asm volatile("msr fpcr, %0" : : "r"(saved)); }

private:
    std::uint64_t saved = 0;
#else
    ScopedFlushDenormals() : saved(_mm_getcsr()) { _mm_setcsr(saved | 0x8040u); }
    ~ScopedFlushDenormals() { _mm_setcsr(saved); }

private:
    unsigned int saved;
#endif

public:
    ScopedFlushDenormals(const ScopedFlushDenormals&) = delete;
    ScopedFlushDenormals& operator=(const ScopedFlushDenormals&) = delete;
};

} // namespace polysub
