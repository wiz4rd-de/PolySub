#pragma once

#include <string>

/** Counts what the current thread does while it is being watched and must not do on the audio thread:
    memory from the heap everywhere; on Linux also locks, waiting and file access. */
namespace watch
{
void begin();
/** The names of the calls since begin(), or "". */
std::string end();
/** Whether locks and files are seen on this system. */
bool seesSystemCalls();
} // namespace watch
