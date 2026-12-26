#pragma once

#include <juce_core/juce_core.h>

#include <array>
#include <atomic>
#include <cstdint>

/** Hands whole blocks of data to the audio thread; only the newest one counts. The reader never locks,
    waits or allocates: three slots change owners through one atomic word. Writers share a lock. */
template <typename T>
class Mailbox
{
public:
    void post(const T& value, std::uint32_t order = 0)
    {
        const juce::ScopedLock lock(writers);
        slots[back] = { value, order };
        back = middle.exchange(back | fresh, std::memory_order_acq_rel) & indexMask;
    }

    /** Audio thread (or while no audio runs). Null when nothing new has arrived. */
    const T* take() noexcept
    {
        if ((middle.load(std::memory_order_relaxed) & fresh) == 0)
            return nullptr;
        front = middle.exchange(front, std::memory_order_acq_rel) & indexMask;
        return &slots[front].value;
    }
    /** The order number of the block that take() returned last. */
    std::uint32_t takenOrder() const noexcept { return slots[front].order; }

private:
    struct Slot
    {
        T value {};
        std::uint32_t order = 0;
    };
    static constexpr unsigned fresh = 4, indexMask = 3;

    std::array<Slot, 3> slots;
    std::atomic<unsigned> middle { 1 };
    unsigned back = 0, front = 2;
    juce::CriticalSection writers;
};
