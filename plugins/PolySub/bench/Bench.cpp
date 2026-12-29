// polysub_bench: the benchmarks of SPEC.md §9.1. Prints render time divided by audio time, the best of
// three runs. With --check the exit code is 1 when a limit is exceeded.
//
//   polysub_bench [--check] [--seconds 20] [--runs 3]

#include "Scenarios.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string_view>

using namespace polysub;

namespace
{
constexpr double sampleRate = 48000;
constexpr int blockSize = 256;

double loadOf(const bench::Scenario& scenario, double seconds)
{
    const auto engine = std::make_unique<Engine>();
    engine->loadPatch(scenario.patch);
    engine->prepare(sampleRate, {});
    std::vector<float> left(blockSize), right(blockSize);
    const Transport transport;
    engine->process(scenario.notes.data(), static_cast<int>(scenario.notes.size()), transport, left.data(),
                    right.data(), blockSize);
    const auto render = [&](double length)
    {
        const int blocks = static_cast<int>(length * sampleRate / blockSize);
        for (int i = 0; i < blocks; ++i)
            engine->process(nullptr, 0, transport, left.data(), right.data(), blockSize);
        return blocks * static_cast<double>(blockSize) / sampleRate;
    };
    render(2.0);
    const auto start = std::chrono::steady_clock::now();
    const double audio = render(seconds);
    const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;
    return 100.0 * elapsed.count() / audio;
}
} // namespace

int main(int argc, char** argv)
{
    bool check = false;
    double seconds = 20;
    int runs = 3;
    for (int i = 1; i < argc; ++i)
    {
        const std::string_view arg = argv[i];
        if (arg == "--check")
            check = true;
        else if (arg == "--seconds" && i + 1 < argc)
            seconds = std::atof(argv[++i]);
        else if (arg == "--runs" && i + 1 < argc)
            runs = std::atoi(argv[++i]);
        else
        {
            std::printf("usage: polysub_bench [--check] [--seconds 20] [--runs 3]\n");
            return 2;
        }
    }

    bool passed = true;
    const auto run = [&](const char* name, const char* style, const bench::Scenario& scenario, double limit)
    {
        double best = 1.0e9;
        for (int i = 0; i < runs; ++i)
            best = std::min(best, loadOf(scenario, seconds));
        const bool good = best <= limit;
        passed = passed && good;
        std::printf("%-13s %-4s %6.2f %%   limit %4.1f %%   %s\n", name, style, best, limit, good ? "ok" : "TOO HIGH");
        std::fflush(stdout);
    };
    std::printf("PolySub benchmarks: %.0f Hz, oversampling 2x, block %d, %.0f s, best of %d\n", sampleRate, blockSize,
                seconds, runs);
    std::printf("%d voices are computed at a time (%s)\n", widestGroup(), widestGroup() == 8 ? "AVX2" : "no AVX2");
    for (int s = 0; s < numStyles; ++s)
        run("Full load", styleLabels()[static_cast<size_t>(s)].c_str(), bench::fullLoad(static_cast<Style>(s)), 33.0);
    run("Eight voices", "", bench::eightVoices(), 8.0);
    run("Idle", "", bench::idle(), 1.0);
    return check && !passed ? 1 : 0;
}
