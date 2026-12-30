#pragma once

// Sounds saved by version 1.1.0 and older (format version 1). Where a later version changed the range of a
// time, a rate or a speed, the stored position is converted so that the time or rate stays the same.

#include "Params.h"

namespace polysub
{

/** Format of the presets and of the plugin state. */
inline constexpr int formatVersion = 2;

/** The parameter whose choice decides what a position of `index` means (a style, or the type of an
    effect), or -1. */
int lawParam(int index);

/** The position that gives today what the position `x` gave in format version 1. `lawChoice` is the index
    chosen in lawParam(index). Positions whose law has not changed come back as they are. */
double positionFromVersion1(int index, double x, int lawChoice);

} // namespace polysub
