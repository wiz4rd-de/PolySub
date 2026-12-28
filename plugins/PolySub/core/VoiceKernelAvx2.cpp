// The voice kernel for eight voices at a time. Only this file is compiled for AVX2 and FMA (see CMakeLists.txt), and
// widestGroup() decides at run time whether it is used.

#if defined(__AVX2__)

#define POLYSUB_KERNEL_AVX2 1
#define POLYSUB_RENDER_GROUP renderEight
#include "VoiceKernelCode.h"

#endif
