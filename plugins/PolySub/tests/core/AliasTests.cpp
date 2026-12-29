// AC-N1.5: no change makes the aliasing louder without being noticed. The loudest alias of many typical and extreme
// sounds is compared with the values in alias-baseline.txt. A change that improves them, or that makes them worse on
// purpose, writes the file anew with
//     PolySubCoreTests "[write-alias-baseline]"
// so that the difference shows up in the review.

#include "Rig.h"
#include "Styles.h"

#include <cstdio>
#include <fstream>
#include <map>

using namespace polysub;
using namespace polysub::test;

namespace
{
/** Aliases below this level count as inaudible. */
constexpr double inaudible = -90;
constexpr double tolerance = 2;

enum class Signal
{
    Osc1,
    Osc2,
    Filter,
    Output
};

struct Case
{
    std::string name;
    int note;
    Signal signal;
    std::function<void(Rig&)> set;
    double ringFrequency = 0; ///< 0: all partials are multiples of the note
};
using Cases = std::vector<Case>;

double noteHz(double note) { return 440.0 * std::exp2((note - 69.0) / 12.0); }

/** Loudest line in dB that is no multiple of `f0`, relative to the loudest one that is. With a ring frequency the
    allowed lines stand on both sides of the multiples. */
double loudestAlias(const std::vector<float>& x, double f0, double ring, double rate)
{
    const size_t size = 65536;
    const auto m = spectrum(x, 2400, size);
    const double bin = rate / static_cast<double>(size);
    double alias = 0, wanted = 0;
    for (size_t i = 34; static_cast<double>(i) * bin < 20000; ++i)
    {
        const double f = static_cast<double>(i) * bin;
        double distance = 1e9;
        for (const double shift : { -ring, ring })
        {
            const double multiple = (f + shift) / f0;
            distance = std::min(distance, std::abs(multiple - std::round(multiple)) * f0 / bin);
        }
        auto& loudest = distance > 8 ? alias : wanted;
        loudest = std::max(loudest, m[i]);
    }
    return decibels(alias / wanted);
}

double measure(const Case& c, int oversampling, int groupSize = 0)
{
    Rig r(48000, oversampling);
    r.groupSize = groupSize;
    r.set("a.amp.velAmt", 0).set("a.flt.keyTrack", 0);
    c.set(r);
    r.start();
    r.on(c.note);
    auto& t = r.tap();
    r.run(0.3);
    r.clearAudio();
    r.run(1.5);
    const bool output = c.signal == Signal::Output;
    const auto& tapped = c.signal == Signal::Osc1 ? t.osc[0] : (c.signal == Signal::Osc2 ? t.osc[1] : t.filter);
    return loudestAlias(output ? r.left : decimate(tapped, oversampling), noteHz(c.note), c.ringFrequency, r.fs);
}

const char* const waveforms[] = { "saw", "pulse", "tri", "sine" };
void waveform(Rig& r, int oscillator, int wave)
{
    for (int w = 0; w < 4; ++w)
        r.set("a.osc" + std::to_string(oscillator) + "." + waveforms[w], w == wave);
}
std::string label(int style) { return styleLabels()[static_cast<size_t>(style)]; }
bool twoPole(int style)
{
    const auto s = static_cast<Style>(style);
    return s == Style::CS || s == Style::PS || s == Style::OB;
}

Cases oscillators()
{
    Cases list;
    for (int wave = 0; wave < 4; ++wave)
        for (const int note : { 60, 84, 108 })
        {
            const std::string name = waveforms[wave] + std::string(" note ") + std::to_string(note);
            list.push_back({ name, note, Signal::Osc1, [=](Rig& r) {
                                waveform(r, 1, wave);
                                r.set("a.osc1.pw", 0.3);
                            } });
            if (note < 108)
                list.push_back({ "sync " + name, note, Signal::Osc2, [=](Rig& r) {
                                    waveform(r, 2, wave);
                                    r.set("a.osc.sync", 1).set("a.osc2.level", 1).set("a.osc2.semi", 7).set("a.osc2.feet", 3);
                                } });
        }
    return list;
}

Cases crossModulation()
{
    Cases list;
    for (const int source : { 0, 1, 3 })
        for (const int note : { 60, 84 })
        {
            for (const int carrier : { 0, 3 })
                for (const int law : { 0, 1, 2 }) // J8, the other styles, linear
                {
                    const double position = note == 60 && law != 0 ? 1.0 : 0.5, amount = position * position;
                    const double depth = law == 0 ? crossModOctaves(static_cast<int>(Style::J8), amount) : 4 * amount;
                    // Mean frequency over a cycle of the source. Tuned to a multiple of the source, all partials are
                    // multiples of its frequency.
                    double mean = 0;
                    const int points = 20000;
                    for (int i = 0; i < points; ++i)
                    {
                        const double p = (i + 0.5) / points;
                        const double s = source == 0 ? 2 * p - 1
                                         : source == 1 ? (p < 0.5 ? 1.0 : -1.0)
                                                       : -std::cos(2 * std::numbers::pi * p);
                        mean += (law == 2 ? std::max(0.0, 1 + depth * s) : std::exp2(depth * s)) / points;
                    }
                    const double semitones = 12 * std::log2(std::max(1.0, std::round(mean)) / mean);
                    const char* const laws[] = { "J8", "P5", "linear" };
                    list.push_back({ std::string("pitch ") + laws[law] + " " + waveforms[carrier] + " by "
                                         + waveforms[source] + " note " + std::to_string(note),
                                     note, Signal::Osc1, [=](Rig& r) {
                                         waveform(r, 1, carrier);
                                         waveform(r, 2, source);
                                         r.set("a.osc1.style", static_cast<double>(law == 0 ? Style::J8 : Style::P5));
                                         r.set("a.osc1.semi", std::round(semitones));
                                         r.set("a.osc1.fine", 100 * (semitones - std::round(semitones)));
                                         r.set("a.osc2.pw", 0).set("a.xmod.lin", law == 2).set("a.xmod.toOsc1", 1);
                                         r.set("a.xmod.oscAmt", amount);
                                     } });
                }
            list.push_back({ std::string("pulse width by ") + waveforms[source] + " note " + std::to_string(note), note,
                             Signal::Osc1, [=](Rig& r) {
                                 waveform(r, 1, 1);
                                 waveform(r, 2, source);
                                 r.set("a.xmod.toPw1", 1).set("a.xmod.oscAmt", 0.5);
                             } });
        }
    return list;
}

Cases filters(bool driven)
{
    Cases list;
    for (int style = 0; style < numStyles; ++style)
        for (const int note : { 60, 84 })
            list.push_back({ label(style) + (driven ? " three sawtooths note " : " one sawtooth note ") + std::to_string(note),
                             note, Signal::Filter, [=](Rig& r) {
                                 r.set("a.flt.style", style).set("a.flt.mode", twoPole(style) ? ModeLP2 : ModeLP4);
                                 r.set("a.osc2.level", driven).set("a.osc3.level", driven);
                                 r.set("a.flt.cutoff", driven ? 12000 : 20000).set("a.flt.reso", driven ? 0.65 : 0.3);
                             } });
    return list;
}

Cases modulatedFilters()
{
    Cases list;
    for (int style = 0; style < numStyles; ++style)
        list.push_back({ label(style) + " cutoff by sawtooth", 60, Signal::Filter, [=](Rig& r) {
                            r.set("a.flt.style", style).set("a.flt.mode", twoPole(style) ? ModeLP2 : ModeLP4);
                            r.set("a.xmod.toFlt", 1).set("a.xmod.oscAmt", 1).set("a.flt.cutoff", 2000);
                            r.set("a.flt.reso", 0.6);
                        } });
    // Eight voices fill every group of the kernel. In this one the cutoff passes the point where the filter needs its
    // second step in some control steps and not in others.
    for (int style = 0; style < numStyles; ++style)
        list.push_back({ label(style) + " cutoff by sawtooth, eight voices", 72, Signal::Filter, [=](Rig& r) {
                            r.set("a.flt.style", style).set("a.flt.mode", twoPole(style) ? ModeLP2 : ModeLP4);
                            r.set("a.xmod.toFlt", 1).set("a.xmod.oscAmt", 0.3).set("a.flt.cutoff", 6000).set("a.flt.reso", 0.6);
                            r.set("a.voice.mono", 2).set("a.voice.uniVoices", 8).set("a.voice.uniDetune", 0).set("a.voice.variation", 0);
                        } });
    return list;
}

Cases outputs()
{
    Cases list;
    for (const int note : { 60, 84 })
        for (int style = 0; style < numStyles; ++style)
            list.push_back({ label(style) + " complete voice note " + std::to_string(note), note, Signal::Output, [=](Rig& r) {
                                for (const char* o : { "a.osc1.", "a.osc2.", "a.osc3." })
                                    r.set(std::string(o) + "style", style).set(std::string(o) + "level", 1)
                                        .set(std::string(o) + "pulse", 1);
                                r.set("a.flt.style", style).set("a.flt.mode", twoPole(style) ? ModeLP2 : ModeLP4);
                                r.set("a.flt.cutoff", 8000).set("a.flt.reso", 0.5).set("p.volume", -12);
                            } });
    for (const int note : { 60, 84 })
        list.push_back({ "ring modulator note " + std::to_string(note), note, Signal::Output,
                         [](Rig& r) { r.set("a.ring.on", 1).set("a.ring.depth", 1).set("a.ring.speed", 2900); }, 2900 });
    return list;
}

using Group = std::pair<const char*, Cases (*)()>;
const Group groups[] = {
    { "oscillators", oscillators },
    { "cross-modulation", crossModulation },
    { "filters", [] { return filters(false); } },
    { "driven filters", [] { return filters(true); } },
    { "modulated filters", modulatedFilters },
    { "output", outputs },
};

std::string key(const char* group, const Case& c, int oversampling)
{
    return std::string(group) + ": " + c.name + ", " + std::to_string(oversampling) + "x";
}

void compare(size_t index)
{
    std::map<std::string, double> baseline;
    std::ifstream file(POLYSUB_ALIAS_BASELINE);
    REQUIRE(file.good());
    for (std::string line; std::getline(file, line);)
        if (const auto tab = line.find('\t'); tab != std::string::npos)
            baseline[line.substr(0, tab)] = std::stod(line.substr(tab + 1));
    const auto& [name, cases] = groups[index];
    for (const auto& c : cases())
        for (const int oversampling : { 2, 4 })
        {
            const auto k = key(name, c, oversampling);
            CAPTURE(k);
            REQUIRE(baseline.count(k) == 1);
            const double before = baseline[k];
            CAPTURE(before);
            // Every kernel that this processor can run
            for (int size = 4; size <= widestGroup(); size += 4)
            {
                CAPTURE(size);
                CHECK(measure(c, oversampling, size) <= std::max(before + tolerance, inaudible));
            }
        }
}
} // namespace

TEST_CASE("AC-N1.5 the aliasing of the oscillators has not grown") { compare(0); }
TEST_CASE("AC-N1.5 the aliasing of the cross-modulation has not grown") { compare(1); }
TEST_CASE("AC-N1.5 the aliasing of the filters has not grown") { compare(2); }
TEST_CASE("AC-N1.5 the aliasing of the driven filters has not grown") { compare(3); }
TEST_CASE("AC-N1.5 the aliasing of the modulated filters has not grown") { compare(4); }
TEST_CASE("AC-N1.5 the aliasing of complete voices has not grown") { compare(5); }

TEST_CASE("Write the baseline of AC-N1.5", "[.][write-alias-baseline]")
{
    std::ofstream file(POLYSUB_ALIAS_BASELINE);
    file << "# Loudest alias in dB relative to the loudest wanted partial, 48 kHz (AC-N1.5). Written by AliasTests.cpp.\n";
    for (const auto& [name, cases] : groups)
        for (const auto& c : cases())
            for (const int oversampling : { 2, 4 })
            {
                char level[16];
                std::snprintf(level, sizeof level, "%.1f", measure(c, oversampling));
                file << key(name, c, oversampling) << '\t' << level << '\n';
            }
    REQUIRE(file.good());
}
