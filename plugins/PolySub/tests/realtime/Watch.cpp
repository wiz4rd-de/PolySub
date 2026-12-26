// The detector of AC-N1.2. It replaces functions of the C and C++ libraries in this test program only.

#include "Watch.h"

#include <cstdlib>
#include <new>

#if defined(__linux__) && defined(__GLIBC__)
    #define WATCH_SYSTEM 1
    #include <cstdarg>
    #include <dlfcn.h>
    #include <fcntl.h>
    #include <pthread.h>
    #include <sys/stat.h>
    #include <unistd.h>
#endif

namespace
{
constexpr int maxCalls = 16;
thread_local bool isWatching = false;
thread_local int numCalls = 0;
thread_local const char* calls[maxCalls];

void note(const char* name) noexcept
{
    if (isWatching && numCalls < maxCalls)
        calls[numCalls++] = name;
}
} // namespace

void watch::begin()
{
    numCalls = 0;
    isWatching = true;
}

std::string watch::end()
{
    isWatching = false;
    std::string all;
    for (int i = 0; i < numCalls; ++i)
        all += std::string(i > 0 ? ", " : "") + calls[i];
    return all;
}

bool watch::seesSystemCalls()
{
#if WATCH_SYSTEM
    return true;
#else
    return false;
#endif
}

// ---- C++ ----------------------------------------------------------------------------------------------------------
namespace
{
void* allocate(std::size_t size)
{
    note("new");
    if (void* p = std::malloc(size > 0 ? size : 1))
        return p;
    throw std::bad_alloc();
}
void release(void* p) noexcept
{
    note("delete");
    std::free(p);
}
#if !defined(_WIN32)
void* allocateAligned(std::size_t size, std::align_val_t alignment)
{
    note("new");
    void* p = nullptr;
    const auto boundary = static_cast<std::size_t>(alignment) < sizeof(void*) ? sizeof(void*) : static_cast<std::size_t>(alignment);
    if (posix_memalign(&p, boundary, size > 0 ? size : 1) == 0)
        return p;
    throw std::bad_alloc();
}
#endif
} // namespace

void* operator new(std::size_t size) { return allocate(size); }
void* operator new[](std::size_t size) { return allocate(size); }
void* operator new(std::size_t size, const std::nothrow_t&) noexcept
{
    note("new");
    return std::malloc(size > 0 ? size : 1);
}
void* operator new[](std::size_t size, const std::nothrow_t& tag) noexcept { return operator new(size, tag); }
void operator delete(void* p) noexcept { release(p); }
void operator delete[](void* p) noexcept { release(p); }
void operator delete(void* p, const std::nothrow_t&) noexcept { release(p); }
void operator delete[](void* p, const std::nothrow_t&) noexcept { release(p); }
void operator delete(void* p, std::size_t) noexcept { release(p); }
void operator delete[](void* p, std::size_t) noexcept { release(p); }
#if !defined(_WIN32)
void* operator new(std::size_t size, std::align_val_t a) { return allocateAligned(size, a); }
void* operator new[](std::size_t size, std::align_val_t a) { return allocateAligned(size, a); }
void operator delete(void* p, std::align_val_t) noexcept { release(p); }
void operator delete[](void* p, std::align_val_t) noexcept { release(p); }
void operator delete(void* p, std::size_t, std::align_val_t) noexcept { release(p); }
void operator delete[](void* p, std::size_t, std::align_val_t) noexcept { release(p); }
#endif

// ---- The C library -------------------------------------------------------------------------------------------------
#if WATCH_SYSTEM
extern "C"
{
void* __libc_malloc(std::size_t);
void* __libc_calloc(std::size_t, std::size_t);
void* __libc_realloc(void*, std::size_t);
void __libc_free(void*);

void* malloc(std::size_t size) noexcept
{
    note("malloc");
    return __libc_malloc(size);
}
void* calloc(std::size_t n, std::size_t size) noexcept
{
    note("calloc");
    return __libc_calloc(n, size);
}
void* realloc(void* p, std::size_t size) noexcept
{
    note("realloc");
    return __libc_realloc(p, size);
}
void free(void* p) noexcept
{
    if (p != nullptr)
        note("free");
    __libc_free(p);
}
}

namespace
{
template <typename Function>
Function next(const char* name)
{
    return reinterpret_cast<Function>(dlsym(RTLD_NEXT, name));
}
} // namespace

    #define WATCHED(result, name, parameters, arguments)                         \
        extern "C" result name parameters                                        \
        {                                                                        \
            note(#name);                                                         \
            static const auto original = next<result(*) parameters>(#name);      \
            return original arguments;                                           \
        }

WATCHED(int, pthread_rwlock_rdlock, (pthread_rwlock_t * l) noexcept, (l))
WATCHED(int, pthread_rwlock_wrlock, (pthread_rwlock_t * l) noexcept, (l))
WATCHED(int, pthread_cond_wait, (pthread_cond_t * c, pthread_mutex_t* m), (c, m))
WATCHED(int, pthread_cond_signal, (pthread_cond_t * c) noexcept, (c))
WATCHED(int, pthread_cond_broadcast, (pthread_cond_t * c) noexcept, (c))
WATCHED(ssize_t, read, (int f, void* data, std::size_t size), (f, data, size))
WATCHED(ssize_t, write, (int f, const void* data, std::size_t size), (f, data, size))
WATCHED(int, close, (int f), (f))
WATCHED(int, usleep, (useconds_t t), (t))
WATCHED(int, nanosleep, (const timespec* t, timespec* rest), (t, rest))

// dlsym itself can lock a mutex, so this one finds its original beforehand.
namespace
{
using MutexFunction = int (*)(pthread_mutex_t*);
MutexFunction originalLock = nullptr;
__attribute__((constructor)) void findOriginals() { originalLock = next<MutexFunction>("pthread_mutex_lock"); }
} // namespace
extern "C" int pthread_mutex_lock(pthread_mutex_t* m) noexcept
{
    note("pthread_mutex_lock");
    if (originalLock == nullptr)
        findOriginals();
    return originalLock(m);
}
extern "C" int open(const char* path, int flags, ...)
{
    note("open");
    va_list list;
    va_start(list, flags);
    const auto mode = static_cast<mode_t>(va_arg(list, int));
    va_end(list);
    static const auto original = next<int (*)(const char*, int, ...)>("open");
    return original(path, flags, mode);
}
#endif
