#include "VoiceKernel.h"

#if defined(_MSC_VER) && defined(POLYSUB_HAS_AVX2_KERNEL)
#include <immintrin.h>
#include <intrin.h>
#endif

#define POLYSUB_RENDER_GROUP renderFour
#include "VoiceKernelCode.h"

namespace polysub
{

namespace
{

bool processorHasAvx2()
{
#if !defined(POLYSUB_HAS_AVX2_KERNEL) || POLYSUB_NEON
    return false;
#elif defined(_MSC_VER) && !defined(__clang__)
    int leaf[4];
    __cpuid(leaf, 0);
    if (leaf[0] < 7)
        return false;
    __cpuid(leaf, 1);
    constexpr int fma = 1 << 12, osxsave = 1 << 27;
    if ((leaf[2] & fma) == 0 || (leaf[2] & osxsave) == 0 || (_xgetbv(0) & 6) != 6)
        return false;
    __cpuidex(leaf, 7, 0);
    return (leaf[1] & (1 << 5)) != 0;
#else
    return __builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma");
#endif
}

} // namespace

int widestGroup()
{
    static const int widest = processorHasAvx2() ? 8 : 4;
    return widest;
}

void renderGroup(const KernelParams& params, const KernelGroup& group, float* bus)
{
#if defined(POLYSUB_HAS_AVX2_KERNEL) && !POLYSUB_NEON
    if (group.size == 8)
        return renderEight(params, group, bus);
#endif
    renderFour(params, group, bus);
}

} // namespace polysub
