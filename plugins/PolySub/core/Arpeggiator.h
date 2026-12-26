#pragma once

// Arpeggiator (R-A1, R-A2). It keeps the note list and the step clock and tells the engine which notes
// to start and to end. Step and gate times are exact sample positions; the engine acts on them at the
// next control step.

#include "MathUtil.h"

#include <array>
#include <cstdint>

namespace polysub
{

class Arpeggiator
{
public:
    enum Mode
    {
        Up,
        Down,
        UpDownExclusive,
        UpDownInclusive,
        RandomNote
    };
    struct Settings
    {
        int mode = Up;
        int range = 1;
        double gate = 0.5;         ///< 0.05..1
        double stepSamples = 6000; ///< length of a step at the current tempo or rate
        double stepQuarters = 0;   ///< > 0: locked to the host position
    };
    struct Note
    {
        int key = -1;
        double velocity = 0;
        int layers = 0; ///< bit 0: A, bit 1: B
    };
    /** What happens at one control step. The new note starts before the old one ends. */
    struct Actions
    {
        Note start, end; ///< key -1: nothing
        bool isTied() const { return start.key >= 0 && start.key == end.key; }
    };

    void prepare()
    {
        random.seed(14, 0, 16);
        clear();
        current = {};
        locked = false;
    }

    // ---- Note list ----
    void add(int key, double velocity, int layers)
    {
        remove(key);
        if (count == 0)
            restart = true;
        int at = count++;
        for (; at > 0 && list[static_cast<size_t>(at - 1)].key > key; --at)
            list[static_cast<size_t>(at)] = list[static_cast<size_t>(at - 1)];
        list[static_cast<size_t>(at)] = { key, velocity, layers };
    }
    void remove(int key)
    {
        for (int i = 0; i < count; ++i)
            if (list[static_cast<size_t>(i)].key == key)
            {
                for (int k = i; k + 1 < count; ++k)
                    list[static_cast<size_t>(k)] = list[static_cast<size_t>(k + 1)];
                --count;
                return;
            }
    }
    void clear() { count = 0; }
    int size() const { return count; }
    const Note& entry(int i) const { return list[static_cast<size_t>(i)]; }
    int soundingKey() const { return current.key; }
    /** Place of the sounding note in the pattern, from 0; -1 while nothing sounds. */
    int patternStep() const { return current.key < 0 ? -1 : position - 1; }
    bool contains(int key) const
    {
        for (int i = 0; i < count; ++i)
            if (list[static_cast<size_t>(i)].key == key)
                return true;
        return false;
    }

    /** Ends the sounding note now (arpeggiator off, transport jump, all notes off). */
    Note takeCurrent()
    {
        const Note n = current;
        current = {};
        return n;
    }

    /** The host position jumped: the next step is the first one at or after the new position. */
    void relock() { locked = false; }

    /** One control step that starts at sample `now`. `quarters` is the host position there. */
    Actions advance(double now, double quarters, const Settings& s)
    {
        Actions a;
        bool due = false;
        double at = now;
        if (s.stepQuarters > 0)
        {
            const double index = quarters / s.stepQuarters;
            constexpr double tolerance = 1.0e-6;
            if (!locked)
                lastIndex = std::ceil(index - tolerance) - 1.0;
            locked = true;
            const double reached = std::floor(index + tolerance);
            if (reached > lastIndex)
            {
                due = true;
                at = now - (index - reached) * s.stepSamples;
                lastIndex = reached;
            }
            if (restart)
                position = 0;
        }
        else
        {
            locked = false;
            if (restart)
            {
                due = true;
                position = 0;
            }
            else if (now >= stepStart + s.stepSamples)
            {
                due = true;
                at = stepStart + s.stepSamples;
                if (now - at > s.stepSamples) // the clock was idle
                    at = now;
            }
        }
        restart = false;

        if (due)
        {
            stepStart = at;
            if (count > 0)
            {
                a.start = next(s);
                a.end = current;
                current = a.start;
                gateEnd = s.gate >= 1.0 ? -1.0 : at + s.gate * s.stepSamples;
                lastEnd = at;
                return a;
            }
        }
        if (current.key >= 0 && (gateEnd >= 0 ? now >= gateEnd : due))
        {
            lastEnd = gateEnd >= 0 ? gateEnd : at;
            a.end = takeCurrent();
        }
        return a;
    }

    double stepStart = 0; ///< exact position of the last step (test interface)
    double gateEnd = 0;   ///< exact end of its note, -1: with the next step
    double lastEnd = 0;

    // ---- The pattern (R-A1), also for the drawing of the interface ----
    /** Steps of one cycle; `ascending` is the number of notes times the range. */
    static int cycleLength(int mode, int ascending)
    {
        if (mode == UpDownExclusive)
            return std::max(1, 2 * ascending - 2);
        return mode == UpDownInclusive ? 2 * ascending : ascending;
    }
    /** The place in the ascending order that step i of a cycle plays; for RandomNote the step itself. */
    static int placeOfStep(int mode, int ascending, int i)
    {
        switch (mode)
        {
            case Down: return ascending - 1 - i;
            case UpDownExclusive: return i < ascending ? i : 2 * ascending - 2 - i;
            case UpDownInclusive: return i < ascending ? i : 2 * ascending - 1 - i;
            default: return i;
        }
    }

private:
    Note next(const Settings& s)
    {
        const int ascending = count * s.range;
        const int i = position % cycleLength(s.mode, ascending);
        position = i + 1;
        const int k = s.mode == RandomNote
                          ? std::min(ascending - 1, static_cast<int>(0.5 * (random.u() + 1.0) * ascending))
                          : placeOfStep(s.mode, ascending, i);
        Note n = list[static_cast<size_t>(k % count)];
        n.key += 12 * (k / count);
        return n;
    }

    std::array<Note, 128> list {};
    int count = 0;
    Note current;
    int position = 0;
    bool restart = false; ///< the first key of a new list has arrived
    bool locked = false;
    double lastIndex = 0;
    Random random;
};

} // namespace polysub
