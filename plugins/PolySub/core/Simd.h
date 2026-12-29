#pragma once

// SIMD wrapper (SPEC.md §9.1). F4 (float) and I4 (uint32, also masks) have four lanes: SSE2 on x86-64, NEON on arm64.
// F8 and I8 have eight and exist only where VoiceKernelAvx2.cpp includes this file. The voice kernel is written against
// Floats and Ints, the widest pair of its translation unit.
//
// Everything that is compiled for both instruction sets lies in the inline namespace POLYSUB_ISA. Without it the linker
// would merge the two versions of an inline function, and AVX2 code could end up on a processor that has none.

#include <cstdint>

#if defined(__aarch64__) || defined(_M_ARM64)
#define POLYSUB_NEON 1
#include <arm_neon.h>
#else
#include <emmintrin.h>
#endif

#if defined(POLYSUB_KERNEL_AVX2)
#define POLYSUB_ISA avx2
#include <immintrin.h>
#else
#define POLYSUB_ISA baseline
#endif

namespace polysub
{
inline namespace POLYSUB_ISA
{
namespace simd
{

#if POLYSUB_NEON

struct I4
{
    uint32x4_t v;
    I4() = default;
    I4(uint32x4_t x) : v(x) {}
    explicit I4(std::uint32_t x) : v(vdupq_n_u32(x)) {}
    static I4 load(const std::uint32_t* p) { return vld1q_u32(p); }
    void store(std::uint32_t* p) const { vst1q_u32(p, v); }
};
struct F4
{
    float32x4_t v;
    F4() = default;
    F4(float32x4_t x) : v(x) {}
    F4(float x) : v(vdupq_n_f32(x)) {}
    static F4 load(const float* p) { return vld1q_f32(p); }
    void store(float* p) const { vst1q_f32(p, v); }
};

inline F4 operator+(F4 a, F4 b) { return vaddq_f32(a.v, b.v); }
inline F4 operator-(F4 a, F4 b) { return vsubq_f32(a.v, b.v); }
inline F4 operator*(F4 a, F4 b) { return vmulq_f32(a.v, b.v); }
inline F4 operator/(F4 a, F4 b) { return vdivq_f32(a.v, b.v); }
inline F4 min(F4 a, F4 b) { return vminq_f32(a.v, b.v); }
inline F4 max(F4 a, F4 b) { return vmaxq_f32(a.v, b.v); }
inline F4 abs(F4 a) { return vabsq_f32(a.v); }
inline I4 operator<(F4 a, F4 b) { return vcltq_f32(a.v, b.v); }

inline I4 operator+(I4 a, I4 b) { return vaddq_u32(a.v, b.v); }
inline I4 operator-(I4 a, I4 b) { return vsubq_u32(a.v, b.v); }
inline I4 operator&(I4 a, I4 b) { return vandq_u32(a.v, b.v); }
inline I4 operator|(I4 a, I4 b) { return vorrq_u32(a.v, b.v); }
inline I4 operator^(I4 a, I4 b) { return veorq_u32(a.v, b.v); }
template <int S>
inline I4 shl(I4 a) { return vshlq_n_u32(a.v, S); }
template <int S>
inline I4 shr(I4 a) { return vshrq_n_u32(a.v, S); }
/** Unsigned comparison. */
inline I4 lessU(I4 a, I4 b) { return vcltq_u32(a.v, b.v); }
inline F4 toFloatSigned(I4 a) { return vcvtq_f32_s32(vreinterpretq_s32_u32(a.v)); }
/** Truncation; valid for 0 <= a < 2^31 and negative values down to -2^31. */
inline I4 toIntTrunc(F4 a) { return vreinterpretq_u32_s32(vcvtq_s32_f32(a.v)); }
inline F4 asFloat(I4 a) { return vreinterpretq_f32_u32(a.v); }
inline I4 asInt(F4 a) { return vreinterpretq_u32_f32(a.v); }
inline F4 select(I4 mask, F4 a, F4 b) { return vbslq_f32(mask.v, a.v, b.v); }
/** Sign bits of the four lanes. */
inline int moveMask(I4 m)
{
    static constexpr std::int32_t shifts[4] = { 0, 1, 2, 3 };
    return static_cast<int>(vaddvq_u32(vshlq_u32(vshrq_n_u32(m.v, 31), vld1q_s32(shifts))));
}
inline float sum(F4 a) { return vaddvq_f32(a.v); }
/** The four vectors as rows become columns. */
inline void transpose(F4& a, F4& b, F4& c, F4& d)
{
    const float32x4x2_t ab = vtrnq_f32(a.v, b.v), cd = vtrnq_f32(c.v, d.v);
    a = vcombine_f32(vget_low_f32(ab.val[0]), vget_low_f32(cd.val[0]));
    b = vcombine_f32(vget_low_f32(ab.val[1]), vget_low_f32(cd.val[1]));
    c = vcombine_f32(vget_high_f32(ab.val[0]), vget_high_f32(cd.val[0]));
    d = vcombine_f32(vget_high_f32(ab.val[1]), vget_high_f32(cd.val[1]));
}

#else

struct I4
{
    __m128i v;
    I4() = default;
    I4(__m128i x) : v(x) {}
    explicit I4(std::uint32_t x) : v(_mm_set1_epi32(static_cast<int>(x))) {}
    static I4 load(const std::uint32_t* p) { return _mm_loadu_si128(reinterpret_cast<const __m128i*>(p)); }
    void store(std::uint32_t* p) const { _mm_storeu_si128(reinterpret_cast<__m128i*>(p), v); }
};
struct F4
{
    __m128 v;
    F4() = default;
    F4(__m128 x) : v(x) {}
    F4(float x) : v(_mm_set1_ps(x)) {}
    static F4 load(const float* p) { return _mm_loadu_ps(p); }
    void store(float* p) const { _mm_storeu_ps(p, v); }
};

inline F4 operator+(F4 a, F4 b) { return _mm_add_ps(a.v, b.v); }
inline F4 operator-(F4 a, F4 b) { return _mm_sub_ps(a.v, b.v); }
inline F4 operator*(F4 a, F4 b) { return _mm_mul_ps(a.v, b.v); }
inline F4 operator/(F4 a, F4 b) { return _mm_div_ps(a.v, b.v); }
inline F4 min(F4 a, F4 b) { return _mm_min_ps(a.v, b.v); }
inline F4 max(F4 a, F4 b) { return _mm_max_ps(a.v, b.v); }
inline F4 abs(F4 a) { return _mm_and_ps(a.v, _mm_castsi128_ps(_mm_set1_epi32(0x7fffffff))); }
inline I4 operator<(F4 a, F4 b) { return _mm_castps_si128(_mm_cmplt_ps(a.v, b.v)); }

inline I4 operator+(I4 a, I4 b) { return _mm_add_epi32(a.v, b.v); }
inline I4 operator-(I4 a, I4 b) { return _mm_sub_epi32(a.v, b.v); }
inline I4 operator&(I4 a, I4 b) { return _mm_and_si128(a.v, b.v); }
inline I4 operator|(I4 a, I4 b) { return _mm_or_si128(a.v, b.v); }
inline I4 operator^(I4 a, I4 b) { return _mm_xor_si128(a.v, b.v); }
template <int S>
inline I4 shl(I4 a) { return _mm_slli_epi32(a.v, S); }
template <int S>
inline I4 shr(I4 a) { return _mm_srli_epi32(a.v, S); }
/** Unsigned comparison. */
inline I4 lessU(I4 a, I4 b)
{
    const __m128i bias = _mm_set1_epi32(static_cast<int>(0x80000000u));
    return _mm_cmplt_epi32(_mm_xor_si128(a.v, bias), _mm_xor_si128(b.v, bias));
}
inline F4 toFloatSigned(I4 a) { return _mm_cvtepi32_ps(a.v); }
/** Truncation; valid for 0 <= a < 2^31 and negative values down to -2^31. */
inline I4 toIntTrunc(F4 a) { return _mm_cvttps_epi32(a.v); }
inline F4 asFloat(I4 a) { return _mm_castsi128_ps(a.v); }
inline I4 asInt(F4 a) { return _mm_castps_si128(a.v); }
inline F4 select(I4 mask, F4 a, F4 b)
{
    const __m128 m = _mm_castsi128_ps(mask.v);
    return _mm_or_ps(_mm_and_ps(m, a.v), _mm_andnot_ps(m, b.v));
}
/** Sign bits of the four lanes. */
inline int moveMask(I4 m) { return _mm_movemask_ps(_mm_castsi128_ps(m.v)); }
inline float sum(F4 a)
{
    const __m128 high = _mm_movehl_ps(a.v, a.v);
    const __m128 pair = _mm_add_ps(a.v, high);
    return _mm_cvtss_f32(_mm_add_ss(pair, _mm_shuffle_ps(pair, pair, 1)));
}
/** The four vectors as rows become columns. */
inline void transpose(F4& a, F4& b, F4& c, F4& d) { _MM_TRANSPOSE4_PS(a.v, b.v, c.v, d.v); }

#endif

#if defined(POLYSUB_KERNEL_AVX2)

struct I8
{
    __m256i v;
    I8() = default;
    I8(__m256i x) : v(x) {}
    explicit I8(std::uint32_t x) : v(_mm256_set1_epi32(static_cast<int>(x))) {}
    static I8 load(const std::uint32_t* p) { return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p)); }
    void store(std::uint32_t* p) const { _mm256_storeu_si256(reinterpret_cast<__m256i*>(p), v); }
};
struct F8
{
    __m256 v;
    F8() = default;
    F8(__m256 x) : v(x) {}
    F8(float x) : v(_mm256_set1_ps(x)) {}
    static F8 load(const float* p) { return _mm256_loadu_ps(p); }
    void store(float* p) const { _mm256_storeu_ps(p, v); }
};

inline F8 operator+(F8 a, F8 b) { return _mm256_add_ps(a.v, b.v); }
inline F8 operator-(F8 a, F8 b) { return _mm256_sub_ps(a.v, b.v); }
inline F8 operator*(F8 a, F8 b) { return _mm256_mul_ps(a.v, b.v); }
/** Relative error below 2e-7, for divisors between 1e-37 and 1e37. The divider of the processors this is meant for
    takes as long for eight lanes as for four twice, the estimate with one correction a third of that. */
inline F8 operator/(F8 a, F8 b)
{
    const __m256 inverse = _mm256_rcp_ps(b.v);
    const __m256 q = _mm256_mul_ps(a.v, inverse);
    return _mm256_fmadd_ps(_mm256_fnmadd_ps(q, b.v, a.v), inverse, q);
}
inline F8 min(F8 a, F8 b) { return _mm256_min_ps(a.v, b.v); }
inline F8 max(F8 a, F8 b) { return _mm256_max_ps(a.v, b.v); }
inline F8 abs(F8 a) { return _mm256_and_ps(a.v, _mm256_castsi256_ps(_mm256_set1_epi32(0x7fffffff))); }
inline I8 operator<(F8 a, F8 b) { return _mm256_castps_si256(_mm256_cmp_ps(a.v, b.v, _CMP_LT_OQ)); }

inline I8 operator+(I8 a, I8 b) { return _mm256_add_epi32(a.v, b.v); }
inline I8 operator-(I8 a, I8 b) { return _mm256_sub_epi32(a.v, b.v); }
inline I8 operator&(I8 a, I8 b) { return _mm256_and_si256(a.v, b.v); }
inline I8 operator|(I8 a, I8 b) { return _mm256_or_si256(a.v, b.v); }
inline I8 operator^(I8 a, I8 b) { return _mm256_xor_si256(a.v, b.v); }
template <int S>
inline I8 shl(I8 a) { return _mm256_slli_epi32(a.v, S); }
template <int S>
inline I8 shr(I8 a) { return _mm256_srli_epi32(a.v, S); }
inline I8 lessU(I8 a, I8 b)
{
    const __m256i bias = _mm256_set1_epi32(static_cast<int>(0x80000000u));
    return _mm256_cmpgt_epi32(_mm256_xor_si256(b.v, bias), _mm256_xor_si256(a.v, bias));
}
inline F8 toFloatSigned(I8 a) { return _mm256_cvtepi32_ps(a.v); }
inline I8 toIntTrunc(F8 a) { return _mm256_cvttps_epi32(a.v); }
inline F8 asFloat(I8 a) { return _mm256_castsi256_ps(a.v); }
inline I8 asInt(F8 a) { return _mm256_castps_si256(a.v); }
inline F8 select(I8 mask, F8 a, F8 b) { return _mm256_blendv_ps(b.v, a.v, _mm256_castsi256_ps(mask.v)); }
inline int moveMask(I8 m) { return _mm256_movemask_ps(_mm256_castsi256_ps(m.v)); }
inline float sum(F8 a)
{
    return sum(F4(_mm_add_ps(_mm256_castps256_ps128(a.v), _mm256_extractf128_ps(a.v, 1))));
}

using Floats = F8;
using Ints = I8;
inline constexpr int lanes = 8;

/** Moves four values of each voice into lanes; `row(l)` points to those of voice l. */
template <typename Row>
void loadColumns(const Row& row, Floats* out)
{
    const auto pair = [&](int l) { return _mm256_insertf128_ps(_mm256_castps128_ps256(_mm_loadu_ps(row(l))), _mm_loadu_ps(row(l + 4)), 1); };
    const __m256 a = pair(0), b = pair(1), c = pair(2), d = pair(3);
    const __m256 abLow = _mm256_unpacklo_ps(a, b), abHigh = _mm256_unpackhi_ps(a, b);
    const __m256 cdLow = _mm256_unpacklo_ps(c, d), cdHigh = _mm256_unpackhi_ps(c, d);
    out[0] = _mm256_shuffle_ps(abLow, cdLow, 0x44);
    out[1] = _mm256_shuffle_ps(abLow, cdLow, 0xee);
    out[2] = _mm256_shuffle_ps(abHigh, cdHigh, 0x44);
    out[3] = _mm256_shuffle_ps(abHigh, cdHigh, 0xee);
}
/** The way back. */
template <typename Row>
void storeColumns(const Floats* in, const Row& row)
{
    const __m256 abLow = _mm256_unpacklo_ps(in[0].v, in[1].v), abHigh = _mm256_unpackhi_ps(in[0].v, in[1].v);
    const __m256 cdLow = _mm256_unpacklo_ps(in[2].v, in[3].v), cdHigh = _mm256_unpackhi_ps(in[2].v, in[3].v);
    const __m256 rows[4] = { _mm256_shuffle_ps(abLow, cdLow, 0x44), _mm256_shuffle_ps(abLow, cdLow, 0xee),
                             _mm256_shuffle_ps(abHigh, cdHigh, 0x44), _mm256_shuffle_ps(abHigh, cdHigh, 0xee) };
    for (int l = 0; l < 4; ++l)
    {
        _mm_storeu_ps(row(l), _mm256_castps256_ps128(rows[l]));
        _mm_storeu_ps(row(l + 4), _mm256_extractf128_ps(rows[l], 1));
    }
}

#else

using Floats = F4;
using Ints = I4;
inline constexpr int lanes = 4;

/** Moves four values of each voice into lanes; `row(l)` points to those of voice l. */
template <typename Row>
void loadColumns(const Row& row, Floats* out)
{
    for (int l = 0; l < 4; ++l)
        out[l] = F4::load(row(l));
    transpose(out[0], out[1], out[2], out[3]);
}
/** The way back. */
template <typename Row>
void storeColumns(const Floats* in, const Row& row)
{
    F4 rows[4] = { in[0], in[1], in[2], in[3] };
    transpose(rows[0], rows[1], rows[2], rows[3]);
    for (int l = 0; l < 4; ++l)
        rows[l].store(row(l));
}

#endif

/** Four numbers, without a detour through the memory. */
inline F4 four(float a, float b, float c, float d)
{
#if POLYSUB_NEON
    const float values[4] = { a, b, c, d };
    return vld1q_f32(values);
#else
    return _mm_setr_ps(a, b, c, d);
#endif
}
inline F4& operator+=(F4& a, F4 b) { return a = a + b; }
#if defined(POLYSUB_KERNEL_AVX2)
inline Floats& operator+=(Floats& a, Floats b) { return a = a + b; }
#endif
inline Floats& operator*=(Floats& a, Floats b) { return a = a * b; }
inline Floats clamp(Floats x, Floats lo, Floats hi) { return min(max(x, lo), hi); }

// ---- Approximations -----------------------------------------------------------------------------------

/** 2^x for |x| < 120, relative error below 2e-7. `Floats` is any of the vectors: F4 also exists where the lanes are
    those of F8. */
template <typename Floats>
Floats exp2(Floats x)
{
    // Split into an integer (nearest, by the bias trick) and a remainder in [-0.5, 0.5].
    const Floats biased = x + Floats(12582912.0f); // 1.5 * 2^23
    const auto whole = asInt(biased);
    const Floats r = x - (biased - Floats(12582912.0f));
    const Floats poly =
        Floats(1.0f)
        + r * (Floats(0.693147180f)
               + r * (Floats(0.240226507f)
                      + r * (Floats(0.0555041087f)
                             + r * (Floats(0.00961812911f) + r * (Floats(0.00133335581f) + r * Floats(0.000154035304f))))));
    return asFloat(asInt(poly) + shl<23>(whole));
}

/** tanh, relative error below 1e-4 (Pade 7/6, limited where it reaches 1). */
inline Floats tanh(Floats x)
{
    const Floats y = clamp(x, Floats(-4.97f), Floats(4.97f));
    const Floats y2 = y * y;
    const Floats num = y * (Floats(135135.0f) + y2 * (Floats(17325.0f) + y2 * (Floats(378.0f) + y2)));
    const Floats den = Floats(135135.0f) + y2 * (Floats(62370.0f) + y2 * (Floats(3150.0f) + y2 * Floats(28.0f)));
    return num / den;
}

/** tan for 0 <= x <= 1.5. */
template <typename Floats>
Floats tan(Floats x)
{
    // tan(x) = 2t / (1 - t^2) with t = tan(x/2): the half angle keeps the series short.
    const Floats h = x * Floats(0.5f);
    const Floats h2 = h * h;
    const Floats num = h * (Floats(945.0f) + h2 * (Floats(-105.0f) + h2));
    const Floats den = Floats(945.0f) + h2 * (Floats(-420.0f) + h2 * Floats(15.0f));
    return Floats(2.0f) * num * den / (den * den - num * num);
}

/** sin(pi * u) for -1 <= u <= 1. */
inline Floats sinPi(Floats u)
{
    // Fold to [-0.5, 0.5], then an odd polynomial.
    const Floats sign = asFloat(asInt(u) & Ints(0x80000000u));
    const Floats a = abs(u);
    const Floats folded = min(a, Floats(1.0f) - a);
    const Floats z = folded * folded;
    const Floats s = folded
                 * (Floats(3.14159265f)
                    + z * (Floats(-5.16771278f) + z * (Floats(2.55016404f) + z * (Floats(-0.599264529f) + z * Floats(0.0821458866f)))));
    return asFloat(asInt(s) ^ asInt(sign));
}

} // namespace simd
} // namespace POLYSUB_ISA
} // namespace polysub
