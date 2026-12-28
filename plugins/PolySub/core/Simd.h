#pragma once

// Four-lane SIMD wrapper: SSE2 on x86-64, NEON on arm64 (SPEC.md §9.1). The kernels are written
// against F4 (float), I4 (uint32) and masks held in I4.

#include <cstdint>

#if defined(__aarch64__) || defined(_M_ARM64)
#define POLYSUB_NEON 1
#include <arm_neon.h>
#else
#include <emmintrin.h>
#endif

namespace polysub::simd
{

inline constexpr int lanes = 4;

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

inline F4& operator+=(F4& a, F4 b) { return a = a + b; }
inline F4& operator*=(F4& a, F4 b) { return a = a * b; }
inline F4 clamp(F4 x, F4 lo, F4 hi) { return min(max(x, lo), hi); }

// ---- Approximations -----------------------------------------------------------------------------------

/** 2^x for |x| < 120, relative error below 2e-7. */
inline F4 exp2(F4 x)
{
    // Split into an integer (nearest, by the bias trick) and a remainder in [-0.5, 0.5].
    const F4 biased = x + F4(12582912.0f); // 1.5 * 2^23
    const I4 whole = asInt(biased);
    const F4 r = x - (biased - F4(12582912.0f));
    const F4 poly =
        F4(1.0f)
        + r * (F4(0.693147180f)
               + r * (F4(0.240226507f)
                      + r * (F4(0.0555041087f)
                             + r * (F4(0.00961812911f) + r * (F4(0.00133335581f) + r * F4(0.000154035304f))))));
    return asFloat(asInt(poly) + shl<23>(whole));
}

/** tanh, relative error below 1e-4 (Pade 7/6, limited where it reaches 1). */
inline F4 tanh(F4 x)
{
    const F4 y = clamp(x, F4(-4.97f), F4(4.97f));
    const F4 y2 = y * y;
    const F4 num = y * (F4(135135.0f) + y2 * (F4(17325.0f) + y2 * (F4(378.0f) + y2)));
    const F4 den = F4(135135.0f) + y2 * (F4(62370.0f) + y2 * (F4(3150.0f) + y2 * F4(28.0f)));
    return num / den;
}

/** tan for 0 <= x <= 1.5. */
inline F4 tan(F4 x)
{
    // tan(x) = 2t / (1 - t^2) with t = tan(x/2): the half angle keeps the series short.
    const F4 h = x * F4(0.5f);
    const F4 h2 = h * h;
    const F4 num = h * (F4(945.0f) + h2 * (F4(-105.0f) + h2));
    const F4 den = F4(945.0f) + h2 * (F4(-420.0f) + h2 * F4(15.0f));
    return F4(2.0f) * num * den / (den * den - num * num);
}

/** sin(pi * u) for -1 <= u <= 1. */
inline F4 sinPi(F4 u)
{
    // Fold to [-0.5, 0.5], then an odd polynomial.
    const F4 sign = asFloat(asInt(u) & I4(0x80000000u));
    const F4 a = abs(u);
    const F4 folded = min(a, F4(1.0f) - a);
    const F4 z = folded * folded;
    const F4 s = folded
                 * (F4(3.14159265f)
                    + z * (F4(-5.16771278f) + z * (F4(2.55016404f) + z * (F4(-0.599264529f) + z * F4(0.0821458866f)))));
    return asFloat(asInt(s) ^ asInt(sign));
}

} // namespace polysub::simd
