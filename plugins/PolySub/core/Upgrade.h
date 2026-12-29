#pragma once

// Sounds saved by older versions. Where a later version changed the range of a time, a rate or a speed (after format
// version 1, PolySub 1.1.0) or what an LFO does to the pulse width (after format version 2, PolySub 1.2.0), the stored
// positions are converted so that the sound stays the same as far as possible.

#include "Format.h"

#include <functional>

namespace polysub
{

/** Format of the presets and of the plugin state. */
inline constexpr int formatVersion = 3;

/** The parameter whose choice decides what a position of `index` means (a style, or the type of an
    effect), or -1. */
int lawParam(int index);

/** The position that gives today what the position `x` gave in format version 1. `lawChoice` is the index
    chosen in lawParam(index). Positions whose law has not changed come back as they are. */
double positionFromVersion1(int index, double x, int lawChoice);

/** Up to format version 2 an LFO moved the pulse width to both sides of the set width in every style. For the styles
    in which it only widens the pulse now, this calls `set(index, position)` for the width and the depth that give the
    same sweep. Sweeps that crossed the square, and those of an LFO whose level is modulated, have no such setting;
    their positions stay. */
void upgradePulseWidths(const PositionSource& all, const std::function<void(int, double)>& set);

} // namespace polysub
