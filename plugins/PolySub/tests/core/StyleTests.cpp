// AC-D1.2, AC-X1 and AC-N: laws of the parameters, combinations of styles, robustness, performance rules.

#include "Rig.h"
#include "Scenarios.h"

using namespace polysub;
using namespace polysub::test;

TEST_CASE("AC-D1.2 every law at the positions 0, 0.5 and 1")
{
    int checked = 0;
    for (const auto& p : paramTable())
    {
        const double a = p.a, b = p.b;
        double expected[3] {};
        switch (p.law)
        {
            case Law::Lin: expected[0] = a; expected[1] = (a + b) / 2; expected[2] = b; break;
            case Law::Exp: expected[0] = a; expected[1] = std::sqrt(a * b); expected[2] = b; break;
            case Law::Pow: expected[0] = a; expected[1] = a + (b - a) * std::pow(0.5, p.p); expected[2] = b; break;
            case Law::Bip: expected[0] = -b; expected[1] = 0; expected[2] = b; break;
            case Law::Gain: expected[0] = 0; expected[1] = 0.25; expected[2] = 1; break;
            case Law::Int: expected[0] = a; expected[1] = std::round((a + b) / 2); expected[2] = b; break;
            case Law::Choice: expected[2] = static_cast<double>(p.labels->size()) - 1; expected[1] = std::round(expected[2] / 2); break;
            case Law::Switch: expected[1] = -1; expected[2] = 1; break;
            case Law::Depth:
            case Law::Position: expected[1] = 0.5; expected[2] = 1; break;
        }
        for (int i = 0; i < 3; ++i)
        {
            if (p.isDiscrete() && i == 1)
                continue; // the middle of a discrete range may lie between two values
            CAPTURE(p.id, i);
            CHECK(p.valueAt(0.5 * i) == Approx(expected[i]).epsilon(1e-4).margin(1e-9));
            ++checked;
        }
        // Values and positions are inverse to each other.
        for (const double x : { 0.0, 0.123, 0.5, 0.77, 1.0 })
            if (!p.isDiscrete())
                CHECK(p.positionOf(p.valueAt(x)) == Approx(x).margin(1e-9));
        for (int i = 0; i < p.numSteps(); ++i)
            CHECK(p.indexAt(p.positionOfIndex(i)) == i);
    }
    CHECK(checked > 1600);
    // Spot checks against the text of §4
    const auto value = [](const char* id, double x) { return paramInfo(idOf(id)).valueAt(x); };
    CHECK(value("a.flt.cutoff", 0) == Approx(20).epsilon(1e-4));
    CHECK(value("a.flt.cutoff", 0.5) == Approx(632.5).epsilon(1e-4));
    CHECK(value("b.flt.cutoff", 1) == Approx(20000).epsilon(1e-4));
    CHECK(value("a.osc1.fine", 0.75) == Approx(25));
    CHECK(value("a.osc.envDepth", 1) == Approx(36));
    CHECK(value("a.flt.envAmt", 0) == Approx(-10));
    CHECK(value("a.env3.delay", 0.5) == Approx(1.25));
    CHECK(value("a.vib.rate", 0.5) == Approx(std::sqrt(2)));
    CHECK(value("a.vib.rise", 0.5) == Approx(0.75));
    CHECK(value("a.voice.uniDetune", 1) == Approx(50));
    CHECK(value("a.glide.time", 0.2) == Approx(0.2));
    CHECK(value("a.ramp2.time", 1) == Approx(30));
    CHECK(value("a.ring.speed", 0) == Approx(0.2));
    CHECK(value("a.ring.speed", 1) == Approx(3000));
    CHECK(value("a.ring.decay", 0.5) == Approx(0.01 + 4.99 / 4));
    CHECK(value("a.res.f2", 0) == Approx(60));
    CHECK(value("a.dly.time", 1) == Approx(2000));
    CHECK(value("a.dly.feedback", 1) == Approx(95));
    CHECK(value("p.volume", 0) == Approx(-24));
    CHECK(value("p.tempo", 1) == Approx(300));
    CHECK(value("p.arp.rate", 0) == Approx(0.4));
    CHECK(value("p.arp.rate", 1) == Approx(50));
    CHECK(value("p.arp.gate", 0) == Approx(5));
}

namespace
{
/** The conditions of AC-X1.1 for one patch. `minimum`: RMS that must be exceeded while the chord is held. */
void checkChord(Rig& r, double hold = 0.5)
{
    r.start();
    for (const int key : { 48, 60, 67 })
        r.on(key);
    r.run(hold);
    const double level = std::max(rms(r.left), rms(r.right));
    CHECK(decibels(level) > -40);
    for (const int key : { 48, 60, 67 })
        r.off(key);
    r.run(0.1);
    CHECK(allFinite(r.left));
    CHECK(allFinite(r.right));
    CHECK(peak(r.left) <= 1);
    CHECK(peak(r.right) <= 1);
    while (r.engine->numSounding() > 0 && r.time < 20.5)
        r.run(0.1);
    CHECK(r.engine->numSounding() == 0);
}
} // namespace

TEST_CASE("AC-X1.1 all 729 combinations of oscillator, filter and envelope styles")
{
    const int osc = GENERATE(range(0, numStyles)); // one section per oscillator style
    for (int i = 0; i < numStyles * numStyles; i += sanitized ? 7 : 1)
    {
        const int flt = i / numStyles, env = i % numStyles;
        Rig r;
        for (int n = 1; n <= 3; ++n)
            r.set("a.osc" + std::to_string(n) + ".style", osc);
        for (int n = 1; n <= 5; ++n)
        {
            r.set("a.env" + std::to_string(n) + ".style", env);
            r.set("a.lfo" + std::to_string(n) + ".style", osc);
        }
        r.set("a.flt.style", flt).set("a.osc2.level", 1).set("a.voice.variation", 50);
        CAPTURE(osc, flt, env);
        checkChord(r);
    }
}

TEST_CASE("AC-X1.2 500 patches with independent styles in both layers")
{
    const int part = GENERATE(range(0, 5));
    Random random;
    random.seed(4711, 0, static_cast<std::uint32_t>(part));
    const auto pick = [&](int n) { return static_cast<int>(random.next() % static_cast<unsigned>(n)); };
    for (int i = 0; i < (sanitized ? 10 : 100); ++i)
    {
        Rig r;
        r.set("p.keyMode", 1);
        for (const std::string l : { "a.", "b." })
        {
            for (int n = 1; n <= 3; ++n)
                r.set(l + "osc" + std::to_string(n) + ".style", pick(numStyles));
            for (int n = 1; n <= 5; ++n)
            {
                r.set(l + "env" + std::to_string(n) + ".style", pick(numStyles));
                r.set(l + "lfo" + std::to_string(n) + ".style", pick(numStyles));
            }
            r.set(l + "flt.style", pick(numStyles)).set(l + "flt.mode", pick(numFilterModes)).set(l + "flt.cutoff", 500);
            r.set(l + "fx1.type", pick(numFxTypes)).set(l + "fx2.type", pick(numFxTypes)).set(l + "osc2.level", 1);
        }
        CAPTURE(part, i);
        checkChord(r);
    }
}

TEST_CASE("AC-X1.3 every filter style with every mode at high resonance")
{
    for (int style = 0; style < numStyles; ++style)
        for (int mode = 0; mode < numFilterModes; ++mode)
        {
            Rig r;
            r.set("a.flt.style", style).set("a.flt.mode", mode).set("a.flt.reso", 0.9).set("a.flt.cutoff", 500);
            CAPTURE(style, mode);
            checkChord(r);
        }
}

TEST_CASE("AC-N1.3 skipping what is not heard does not change a sample")
{
    std::vector<float> renders[2];
    for (int all = 0; all < 2; ++all)
    {
        Rig r;
        r.set("a.voice.variation", 100).set("a.osc3.saw", 1).pos("a.flt.lfoDepth", 0.4).set("a.amp.spread", 1);
        r.set("a.lfo3.wave", 5).set("a.noise.level", 0).start();
        for (int l = 0; l < 2; ++l)
            r.layer(l).computeEverything = all == 1;
        for (int i = 0; i < 6; ++i)
        {
            r.on(40 + 7 * i);
            r.run(0.13);
            if (i % 2 == 1)
                r.off(40 + 7 * i);
        }
        // Blocks that are needed later continue from where they were.
        r.set("a.osc2.level", 0.5);
        r.run(0.3);
        renders[all] = r.left;
        renders[all].insert(renders[all].end(), r.right.begin(), r.right.end());
    }
    // Oscillator 2 starts from the state in which it was left out; only what was heard before is equal.
    const size_t before = static_cast<size_t>(6 * 0.13 * 48000) / 16 * 16;
    renders[0].resize(before);
    renders[1].resize(before);
    CHECK(renders[0] == renders[1]);
}

TEST_CASE("AC-N6.1 random values every block for 60 s")
{
    const int part = GENERATE(range(0, 6)); // 10 s each
    const double seconds = sanitized ? 3 : 10; // the CS-80 part stays quiet for the first two
    Rig r;
    r.patch = bench::fullLoad(static_cast<Style>(part)).patch;
    r.start();
    for (int i = 0; i < 16; ++i)
        r.on(30 + 5 * i);
    Random random;
    random.seed(99, 0, static_cast<std::uint32_t>(part));
    std::array<float, 256> left, right;
    double top = 0;
    bool finite = true;
    int busyBlocks = 0;
    for (int block = 0; block < seconds * 48000 / 256; ++block)
    {
        for (int k = 0; k < 40; ++k)
        {
            const int i = static_cast<int>(random.next() % numParams);
            r.engine->setParameter(i, (random.next() % 5) / 4.0);
        }
        std::vector<Event> events;
        if (r.engine->numSounding() < 24) // mode changes end notes, so they are played again
            for (int i = 0; i < 16; ++i)
                events.push_back({ .kind = Event::Kind::NoteOn, .channel = 0, .a = 30 + 5 * i, .b = 100 });
        r.engine->process(events.data(), static_cast<int>(events.size()), {}, left.data(), right.data(), 256);
        double blockPeak = 0;
        for (size_t i = 0; i < 256; ++i)
        {
            finite = finite && std::isfinite(left[i]) && std::isfinite(right[i]);
            blockPeak = std::max({ blockPeak, static_cast<double>(std::abs(left[i])), static_cast<double>(std::abs(right[i])) });
        }
        top = std::max(top, blockPeak);
        busyBlocks += r.engine->numSounding() > 0 ? 1 : 0;
    }
    CHECK(finite);
    CHECK(top <= 1);
    CHECK(top > 0.05);
    CHECK(busyBlocks > seconds * 48000 / 256 / 2); // the test did play something
}

TEST_CASE("AC-E19 silence is exactly zero after the tails and effects are skipped")
{
    Rig r;
    r.set("a.dly.on", 1).set("a.dly.feedback", 50).set("a.fx1.type", FxP6Ensemble).set("a.res.on", 1).start();
    r.on(60);
    r.run(0.2);
    r.off(60);
    r.run(20);
    CHECK(r.layer().isSilent());
    r.clearAudio();
    r.run(0.1);
    CHECK(peak(r.left) == 0);
    CHECK(peak(r.right) == 0);
}
