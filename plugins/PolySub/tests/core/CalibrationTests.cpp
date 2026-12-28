// Values that the service manuals set or check on the instrument, measured at the output of the engine
// (SPEC.md, Appendix D.2). Where the manual gives a tolerance, the test uses it.

#include "Rig.h"
#include "Styles.h"

using namespace polysub;
using namespace polysub::test;

namespace
{
double index(Style style)
{
    return static_cast<double>(style);
}

/** Share of the cycle in which the pulse of Oscillator 1 is high. */
double dutyAtFullWidth(Style style, double pw, int key)
{
    Rig r;
    r.set("a.osc1.style", index(style))
        .set("a.osc1.saw", 0)
        .set("a.osc1.pulse", 1)
        .set("a.osc1.pw", pw)
        .start();
    r.on(key);
    auto& t = r.tap();
    r.run(5);
    double sum = 0;
    for (const float x : t.osc[0])
        sum += static_cast<double>(x);
    return 0.5 + 0.5 * sum / static_cast<double>(t.osc[0].size());
}

double secondsUntilDecay(Rig& r, size_t envelope, double limit)
{
    const double begin = r.time;
    while (r.voice().env[envelope].segment != Envelope::Segment::Decay && r.time - begin < limit)
        r.step();
    return r.time - begin;
}

/** Cycles until the ringing after a rising edge has fallen to a tenth of its first swing. */
double cyclesToATenth(const std::vector<float>& x, size_t edge, size_t end)
{
    std::vector<double> turns;
    for (size_t i = edge + 1; i + 1 < std::min(end, x.size()); ++i)
        if ((x[i] > x[i - 1]) != (x[i + 1] > x[i]))
            turns.push_back(static_cast<double>(x[i]));
    if (turns.size() < 3)
        return 0;
    // What the filter gives out before the edge has passed its delay is not the ringing.
    double largest = 0;
    for (size_t i = 1; i < turns.size(); ++i)
        largest = std::max(largest, std::abs(turns[i] - turns[i - 1]));
    while (std::abs(turns[1] - turns[0]) < 0.1 * largest)
        turns.erase(turns.begin());
    const double first = std::abs(turns[1] - turns[0]);
    double before = 1;
    for (size_t i = 1; i + 1 < turns.size(); ++i)
    {
        const double swing = std::abs(turns[i + 1] - turns[i]) / first;
        if (swing < 0.1)
            return 0.5 * (static_cast<double>(i) - 1 + std::log(before / 0.1) / std::log(before / swing));
        before = swing;
    }
    return 1.0e9;
}
} // namespace

TEST_CASE(
    "AC-E3.4 the Jupiter-8 moves its oscillators by three octaves from the envelope and one from the LFO")
{
    const double played = 440 * std::exp2(-33 / 12.0);
    {
        Rig r;
        r.set("a.osc1.style", index(Style::J8)).pos("a.osc.envDepth", 1).set("a.env1.sustain", 1).start();
        r.on(36);
        r.run(0.5);
        CHECK(cents(r.measureFrequency(0, 0.5), played) == Approx(3600).margin(5));
    }
    {
        // A square wave of 1 Hz: half a second up, half a second down
        Rig r;
        r.set("a.osc1.style", index(Style::J8)).set("a.lfo1.style", index(Style::J8)).set("a.lfo1.wave", 4);
        r.pos("a.lfo1.rate", lfoRatePosition(static_cast<int>(Style::J8), 1)).set("a.lfo1.retrig", 2);
        r.pos("a.osc.lfoDepth", 1).start();
        r.on(36);
        r.run(0.1);
        CHECK(cents(r.measureFrequency(0, 0.3), played) == Approx(1200).margin(5));
        r.run(0.2);
        CHECK(cents(r.measureFrequency(0, 0.3), played) == Approx(-1200).margin(5));
    }
}

TEST_CASE("AC-E4.5 widest pulse of the Jupiter-8 and of the Juno")
{
    const double narrow = (1 - dutyAtFullWidth(Style::J8, 1, 60)) / (440 * std::exp2(-9 / 12.0));
    CHECK(narrow == Approx(30.0e-6).epsilon(0.05));
    CHECK(dutyAtFullWidth(Style::J6, 0, 60) == Approx(0.5).margin(0.005));
    CHECK(dutyAtFullWidth(Style::J6, 1, 60) == Approx(0.95).margin(0.005));
}

TEST_CASE("AC-E9.16 the PS filter rings for about five cycles at full peak")
{
    for (const double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (const int os : { 2, 4 })
            for (const bool loud : { false, true })
            {
                CAPTURE(fs, os, loud);
                const double fc = 5000;
                Rig r(fs, os);
                r.set("a.osc1.style", index(Style::PS)).set("a.osc1.saw", 0).set("a.osc1.pulse", 1);
                r.set("a.osc1.level", loud ? 1 : 0)
                    .set("a.flt.style", index(Style::PS))
                    .set("a.flt.mode", ModeLP2);
                r.set("a.flt.reso", 1).set("a.flt.cutoff", fc).set("a.flt.keyTrack", 0).start();
                r.on(53); // F3, as in the service notes
                r.run(0.5);
                auto& t = r.tap();
                constexpr size_t rest = 100; // samples before the small step
                size_t sample = 0;
                if (!loud)
                    r.injectInto([&] { return sample++ < rest ? 0.0 : 0.02; });
                r.clearAudio();
                r.run(0.02);
                size_t edge = rest;
                if (loud)
                {
                    edge = 1;
                    while (edge < t.mixer.size() && !(t.mixer[edge - 1] < 0 && t.mixer[edge] >= 0))
                        ++edge;
                }
                const auto end =
                    edge + static_cast<size_t>(0.45 * r.fo() / 174.6); // the next edge is not reached
                const double cycles = cyclesToATenth(t.filter, edge, end);
                CAPTURE(cycles);
                CHECK(cycles == Approx(loud ? 4.0 : 4.9).margin(0.5));
            }
}

TEST_CASE("AC-E9.15 the Polysix filter whistles over the range of its adjustment")
{
    const auto whistle = [](double position)
    {
        Rig r(48000, 4);
        r.set("a.osc1.level", 0).set("a.flt.style", index(Style::P6)).set("a.flt.mode", ModeLP4);
        r.set("a.flt.reso", 1).pos("a.flt.cutoff", position).set("a.flt.keyTrack", 0).start();
        r.on(60);
        auto& t = r.tap();
        r.run(3);
        r.clearAudio();
        r.run(3);
        return std::pair { strongest(t.filter, r.fo(), 0, 1u << 19), peak(t.filter) };
    };
    const auto low = whistle(0), middle = whistle(std::log(523.0 / 20) / std::log(1000.0)), high = whistle(1);
    CAPTURE(low.first, middle.first, high.first, low.second, middle.second, high.second);
    CHECK(low.first > 10);
    CHECK(low.first < 25);
    CHECK(std::abs(cents(middle.first, 523)) < 10);
    CHECK(high.first > 19000);
    CHECK(high.first < 24000);
    // 300 mV, where the sawtooth has 1 V: 0.3 times its peak of 1
    for (const auto& w : { low, middle, high })
        CHECK(w.second > 0.3);
}

TEST_CASE("AC-E11.8 attack times of the calibration and the longest delay")
{
    // CS-80: the control voltage runs from 10 V (short) to 0 V (long); set at 8 V and 3 V, for both envelopes
    for (const size_t envelope : { size_t { 0 }, size_t { 1 } })
        for (const auto& [volts, seconds] : { std::pair { 8.0, 0.004 }, { 3.0, 0.125 } })
        {
            CAPTURE(envelope, volts);
            const std::string name = "a.env" + std::to_string(envelope + 1);
            Rig r;
            r.set(name + ".style", index(Style::CS)).pos(name + ".attack", 1 - volts / 10).start();
            r.on(60);
            CHECK(secondsUntilDecay(r, envelope, 1) == Approx(seconds).margin(0.05 * seconds + r.dt()));
        }
    {
        Rig r;
        r.set("a.env2.style", index(Style::J8)).pos("a.env2.attack", 1).start();
        r.on(60);
        CHECK(secondsUntilDecay(r, 1, 10) == Approx(6).epsilon(0.02));
    }
    {
        // General envelope generator of the PS-3200 and PS-3300: 9 to 11 s
        Rig r;
        r.pos("a.env2.delay", 1).start();
        r.on(60);
        r.run(9);
        CHECK(peak(r.left) == 0);
        r.run(2);
        CHECK(peak(r.left) > 0.05);
    }
}

TEST_CASE("AC-E18.16 ring modulator at the settings of the CS-80")
{
    for (const double period : { 0.150, 0.005 }) // seconds, ± 5 %
    {
        CAPTURE(period);
        Rig r;
        r.set("a.osc1.saw", 0).set("a.osc1.sine", 1).set("a.ring.on", 1).set("a.ring.depth", 1);
        r.set("a.ring.speed", 1 / period).start();
        r.on(84);
        r.run(6);
        // A multiplication: nothing is left of the tone, two lines stand beside it.
        const double tone = 440 * std::exp2(15 / 12.0);
        const double line = strongest(r.left, r.fs, 4800, 1u << 18);
        CHECK(std::abs(line - tone) == Approx(1 / period).epsilon(0.05));
        CHECK(decibels(toneLevel(r.left, tone, r.fs, 48000) / toneLevel(r.left, line, r.fs, 48000)) < -40);
    }
    Rig r;
    r.set("a.ring.on", 1).set("a.ring.envDepth", 2).set("a.ring.attack", 0.031).start();
    r.on(60);
    const double begin = r.time;
    double top = 0, at = 0;
    r.run(0.2,
          [&]
          {
              if (r.layer().effects.ringFrequency > top)
              {
                  top = r.layer().effects.ringFrequency;
                  at = r.time - begin;
              }
          });
    CHECK(at == Approx(0.031).margin(0.05 * 0.031 + r.dt()));
}

TEST_CASE("AC-E6.5 the noise of the Juno fills the height of its pulse")
{
    // At the filter: the height that the noise keeps to for 99 % of the time and its peak to peak value; the
    // height of the flat parts of the pulse, without the overshoot of the band limit at its edges
    const auto heights = [](bool noise)
    {
        Rig r;
        r.set("a.osc1.style", index(Style::J6)).set("a.flt.style", index(Style::J6)).set("a.flt.cutoff", 20000);
        r.set("a.flt.keyTrack", 0).set("a.osc1.saw", 0).set("a.osc1.pulse", 1).set("a.osc1.pw", 0);
        r.set("a.osc1.level", noise ? 0 : 1).set("a.noise.level", noise ? 1 : 0).start();
        r.on(60);
        auto& t = r.tap();
        r.run(1);
        r.clearAudio();
        r.run(4);
        auto x = t.filter;
        std::sort(x.begin(), x.end());
        const auto at = [&](double share) { return static_cast<double>(x[static_cast<size_t>(share * static_cast<double>(x.size() - 1))]); };
        return noise ? std::pair { at(0.995) - at(0.005), at(1) - at(0) } : std::pair { at(0.75) - at(0.25), at(1) - at(0) };
    };
    const auto noise = heights(true), pulse = heights(false);
    CAPTURE(noise.first, noise.second, pulse.first, pulse.second);
    CHECK(decibels(noise.first / pulse.first) == Approx(0).margin(0.5));
    CHECK(noise.second > pulse.second); // single peaks go beyond the mark
}
