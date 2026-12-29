// AC-E8 and AC-E9: high-pass filter and main filter.

#include "Rig.h"

using namespace polysub;
using namespace polysub::test;

namespace
{
/** Self-oscillation position of R-E9; 2: never. */
double oscillatesFrom(int style, int mode)
{
    if (resolveFilter(style, mode).core == FilterCore::Svf)
        return 2;
    static constexpr double from[numStyles] = { 2, 0.95, 0.70, 0.93, 0.985, 2, 0.80, 0.78, 2 };
    return from[style];
}

/** Response of the filter chain from the filter input, measured with a small sine. */
double measure(Rig& r, double f, bool highpass)
{
    auto phase = std::make_shared<double>(0);
    const double step = f / r.fo();
    auto& t = r.injectInto(
        [phase, step]
        {
            *phase += step;
            return 0.01 * std::sin(2 * std::numbers::pi * *phase);
        });
    r.run(0.12);
    r.clearAudio();
    r.run(std::max(0.08, 12.0 / f));
    return toneLevel(highpass ? t.highpass : t.filter, f, r.fo()) / 0.01;
}
} // namespace

TEST_CASE("AC-E8.1 high-pass responses, resonance and link")
{
    for (const int mode : { 0, 1 })
        for (const double reso : { 0.0, 0.5, 1.0 })
        {
            if (mode == 0 && reso > 0)
                continue;
            Rig r;
            r.set("a.hpf.mode", mode).set("a.hpf.cutoff", 500).set("a.hpf.reso", reso).start();
            r.on(60);
            for (const double x : { 0.25, 0.5, 1.0, 2.0, 4.0 })
            {
                const double ideal = highpassMagnitude(mode == 1, 500, reso, 500 * x);
                CAPTURE(mode, reso, x);
                CHECK(decibels(measure(r, 500 * x, true) / ideal) == Approx(0).margin(0.5));
            }
        }
    // The formulas themselves
    CHECK(highpassMagnitude(false, 500, 0, 500) == Approx(1 / std::sqrt(2.0)));
    CHECK(highpassMagnitude(true, 500, 0, 500) == Approx(0.5));
    CHECK(highpassMagnitude(true, 500, 1, 500) == Approx(5));

    Rig r;
    r.set("a.hpf.mode", 1).set("a.hpf.cutoff", 500).set("a.hpf.link", 1).set("a.flt.envAmt", 2).set("a.flt.cutoff", 1000);
    r.set("a.flt.keyTrack", 0).start();
    r.force(SrcEnv1, 1);
    r.on(60);
    r.run(0.05);
    CHECK(r.voice().fh == Approx(2000).epsilon(0.001));
    CHECK(r.voice().fc == Approx(4000).epsilon(0.001));
}

namespace
{
/** The modes in which the Matrix-12 takes its first section out of the circuit. */
constexpr int shortModes[] = { ModeLP1, ModeLP3, ModeHP1, ModeHP2, ModeHP3, ModeNotch, ModePhase };
bool isShort(int mode)
{
    return std::find(std::begin(shortModes), std::end(shortModes), mode) != std::end(shortModes);
}
} // namespace

TEST_CASE("AC-E9.1 the Matrix-12 resonates with three sections in seven modes")
{
    static constexpr int m12 = static_cast<int>(Style::M12);
    const auto rig = [](int mode, double reso)
    {
        auto r = std::make_unique<Rig>();
        r->set("a.flt.style", m12).set("a.flt.mode", mode).set("a.flt.reso", reso).set("a.flt.cutoff", 1000);
        r->set("a.flt.keyTrack", 0).start();
        r->on(60);
        return r;
    };
    // The formula of R-E9 written out, without the engine's tables: the tap polynomial over (1 + s)^3 + k.
    using C = std::complex<double>;
    const auto ideal = [](int mode, double reso, double f)
    {
        const double k = 4.06 * reso;
        const C s(0, f / 1000), x = 1.0 / (1.0 + s);
        C h = x;
        switch (mode)
        {
            case ModeLP3: h = x * x * x; break;
            case ModeHP1: h = s * x; break;
            case ModeHP2: h = s * s * x * x; break;
            case ModeHP3: h = s * s * s * x * x * x; break;
            case ModeNotch: h = (1.0 + s * s) * x * x; break;
            case ModePhase: h = s * (s * s + 3.0) * x * x * x; break;
            default: break;
        }
        return decibels((1 + 0.15 * k) * std::abs(h / (1.0 + k * x * x * x)));
    };
    for (const int mode : shortModes)
        for (const double reso : { 0.5, 1.0 })
        {
            auto r = rig(mode, reso);
            for (const double f : { 125.0, 500.0, 1000.0, 1400.0, 1732.0, 2500.0, 4000.0 })
            {
                CAPTURE(filterModeLabels()[static_cast<size_t>(mode)], reso, f);
                CHECK(decibels(filterMagnitude(m12, mode, 1000, reso, f))
                      == Approx(ideal(mode, reso, f)).margin(0.001));
                const double found = decibels(measure(*r, f, false));
                if (ideal(mode, reso, f) < -50)
                    CHECK(found < -45);
                else
                    CHECK(found == Approx(ideal(mode, reso, f)).margin(0.5));
            }
        }

    struct Peak
    {
        int mode;
        double reso, height, place;
    };
    for (const auto& wanted :
         { Peak { ModeLP1, 0.5, 0.7, 1150 }, Peak { ModeLP1, 1, 5.0, 1400 }, Peak { ModeHP1, 0.5, 2.4, 1300 },
           Peak { ModeHP1, 1, 8.0, 1430 }, Peak { ModeHP2, 0.5, 0.5, 1390 }, Peak { ModeHP2, 1, 6.3, 1440 } })
    {
        auto r = rig(wanted.mode, wanted.reso);
        double height = -100, place = 0;
        for (double f = 700; f < 2300; f *= 1.03)
            if (const double level = decibels(measure(*r, f, false)); level > height)
            {
                height = level;
                place = f;
            }
        CAPTURE(wanted.mode, wanted.reso);
        CHECK(height - decibels(1 + 0.15 * 4.06 * wanted.reso) == Approx(wanted.height).margin(0.5));
        CHECK(place == Approx(wanted.place).epsilon(0.06));
    }

    // Every other mode and style keeps four sections.
    for (int style = 0; style < numStyles; ++style)
        for (int mode = 0; mode < numFilterModes; ++mode)
            CHECK(resolveFilter(style, mode).threeSections == (style == m12 && isShort(mode)));
}

TEST_CASE("AC-E9.10 the phase modes of the Matrix-12 contain the dry signal")
{
    const int m12 = static_cast<int>(Style::M12);
    const auto rig = [](int style, int mode, double reso)
    {
        auto r = std::make_unique<Rig>();
        r->set("a.flt.style", style).set("a.flt.mode", mode).set("a.flt.reso", reso).set("a.flt.cutoff", 1000);
        r->set("a.flt.keyTrack", 0).start();
        r->on(60);
        return r;
    };
    const double notch = 1000 * std::sqrt(3.0);
    using C = std::complex<double>;
    for (const int mode : { ModePhase, ModePhaseLP1 })
    {
        CAPTURE(filterModeLabels()[static_cast<size_t>(mode)]);
        auto r = rig(m12, mode, 0);
        for (const double f : { 125.0, 500.0, 1000.0, 4000.0 })
        {
            const C s(0, f / 1000), x = 1.0 / (1.0 + s);
            const C h = s * (s * s + 3.0) * x * x * x * (mode == ModePhaseLP1 ? x : C(1));
            CAPTURE(f);
            CHECK(decibels(measure(*r, f, false)) == Approx(decibels(std::abs(h))).margin(0.5));
        }
        CHECK(decibels(measure(*r, 125, false)) == Approx(-8.8).margin(0.5));
        CHECK(decibels(measure(*r, notch, false)) < -45);

        // Resonance leaves the notch where it is.
        auto resonant = rig(m12, mode, 0.5);
        double place = 0, least = 100;
        for (double f = 1500; f < 2000; f *= 1.01)
            if (const double level = measure(*resonant, f, false); level < least)
            {
                least = level;
                place = f;
            }
        CHECK(place == Approx(notch).epsilon(0.015));
        CHECK(decibels(measure(*resonant, notch, false)) < -45);
    }

    for (const auto style : { Style::J8, Style::J6, Style::P5, Style::OB, Style::MM, Style::P6 })
    {
        auto r = rig(static_cast<int>(style), ModePhase, 0);
        for (const double f : { 125.0, 500.0, 1000.0, notch, 4000.0 })
        {
            CAPTURE(styleLabels()[static_cast<size_t>(style)], f);
            CHECK(decibels(measure(*r, f, false)) == Approx(0).margin(0.5));
        }
    }
}

TEST_CASE("AC-E9.1 small-signal responses of every style and mode")
{
    const int style = GENERATE(range(0, numStyles));
    for (int mode = 0; mode < numFilterModes; ++mode)
    {
        if (resolveFilter(style, mode).fallback)
            continue;
        for (const double reso : { 0.0, 0.5 })
        {
            Rig r;
            r.set("a.flt.style", style).set("a.flt.mode", mode).set("a.flt.reso", reso).set("a.flt.cutoff", 1000);
            r.set("a.flt.keyTrack", 0).start();
            r.on(60);
            for (int octave = -4; octave <= 3; ++octave)
            {
                const double f = 1000 * std::exp2(octave);
                const double ideal = decibels(filterMagnitude(style, mode, 1000, reso, f));
                const double found = decibels(measure(r, f, false));
                CAPTURE(styleLabels()[static_cast<size_t>(style)], filterModeLabels()[static_cast<size_t>(mode)], reso, f,
                        ideal, found);
                if (ideal < -50)
                    CHECK(found < -45);
                else
                    CHECK(std::abs(found - ideal) <= (f <= r.fo() / 24 ? 0.5 : 1.5));
            }
        }
    }
}

namespace
{
struct Whistle
{
    double level, detune;
};
Whistle whistle(int style, int mode, double reso, double variation = 0)
{
    Rig r;
    r.set("a.osc1.level", 0).set("a.flt.style", style).set("a.flt.mode", mode).set("a.flt.reso", reso);
    r.set("a.flt.cutoff", 1000).set("a.flt.keyTrack", 0).set("a.voice.variation", variation);
    r.start();
    if (variation > 0)
        r.voice().resonanceDeviation = 3.464;
    r.on(60);
    auto& t = r.tap();
    r.run(2.0);
    r.clearAudio();
    r.run(0.75);
    const double f = strongest(t.filter, r.fo(), 0, 65536);
    const double fc = r.voice().fc;
    return { decibels(peak(t.filter)), cents(f, fc) };
}
} // namespace

TEST_CASE("AC-E9.2 self-oscillation starts where it should and is in tune")
{
    for (int style = 0; style < numStyles; ++style)
    {
        const double from = oscillatesFrom(style, ModeLP4);
        CAPTURE(styleLabels()[static_cast<size_t>(style)]);
        if (from > 1)
        {
            CHECK(whistle(style, ModeLP4, 1).level < -80);
            if (static_cast<Style>(style) != Style::CS)
                CHECK(whistle(style, ModeLP4, 1, 100).level < -80);
            continue;
        }
        const auto on = whistle(style, ModeLP4, std::min(1.0, from + 0.03));
        CHECK(on.level > -50);
        CHECK(std::abs(on.detune) < 50);
        const auto full = whistle(style, ModeLP4, 1);
        CHECK(full.level > -50);
        CHECK(std::abs(full.detune) < 50);
        CHECK(whistle(style, ModeLP4, from - 0.05).level < -80);
    }
    CHECK(whistle(static_cast<int>(Style::OB), ModeLP2, 1).level < -80);
    CHECK(whistle(static_cast<int>(Style::OB), ModeLP2, 1, 100).level < -80);
}

TEST_CASE("AC-E9.2 loud input at full resonance stays bounded")
{
    for (int i = 0; i <= numStyles; ++i)
    {
        const int style = i < numStyles ? i : static_cast<int>(Style::OB);
        const int mode = i < numStyles ? ModeLP4 : ModeLP2;
        Rig r;
        r.set("a.flt.style", style).set("a.flt.mode", mode).set("a.flt.reso", 1).set("a.flt.cutoff", 440);
        r.set("a.flt.keyTrack", 0).start();
        r.on(60);
        double phase = 0;
        auto& t = r.injectInto(
            [&]
            {
                phase += 440 / r.fo();
                phase -= std::floor(phase);
                return 3 * (2 * phase - 1);
            });
        r.run(5);
        CAPTURE(style, mode);
        CHECK(allFinite(t.filter));
        CHECK(peak(t.filter) < 15);
    }
}

TEST_CASE("AC-E9.2 three sections never oscillate and stay stable")
{
    for (const int mode : shortModes)
    {
        CAPTURE(filterModeLabels()[static_cast<size_t>(mode)]);
        CHECK(whistle(static_cast<int>(Style::M12), mode, 1, 100).level < -70);
        for (const double cutoff : { 20.0, 1000.0, 20000.0 })
            for (const int os : { 2, 4 })
            {
                CAPTURE(cutoff, os);
                Rig r(48000, os);
                r.set("a.flt.style", static_cast<double>(Style::M12)).set("a.flt.mode", mode).set("a.flt.reso", 1);
                r.set("a.flt.cutoff", cutoff).set("a.flt.keyTrack", 0).set("a.voice.variation", 100);
                // on to the ends, 16 Hz and 30 kHz
                r.set("a.flt.velAmt", cutoff < 100 ? -1 : (cutoff > 10000 ? 1 : 0));
                r.set("a.osc2.level", 0).set("a.xmod.toFlt", 1).set("a.xmod.oscAmt", 1).start();
                r.voice().resonanceDeviation = 3.464;
                r.on(96);
                std::uint32_t random = 1;
                double amplitude = 3;
                auto& t = r.injectInto(
                    [&]
                    {
                        random = random * 1664525u + 1013904223u;
                        return amplitude * (static_cast<double>(random) / 2147483648.0 - 1);
                    });
                r.run(0.3);
                CHECK(peak(t.filter) < 40);
                amplitude = 9;
                r.run(0.3);
                CHECK(allFinite(t.filter));
                amplitude = 0;
                r.run(1.0);
                r.clearAudio();
                r.run(0.1);
                CHECK(decibels(peak(t.filter)) < -70);
            }
    }
}

TEST_CASE("AC-E9.2 the Jupiter-8 never oscillates at any cutoff and rate")
{
    struct Rate
    {
        double fs;
        int os;
    };
    for (const auto [fs, os] : { Rate { 44100, 2 }, Rate { 48000, 4 }, Rate { 192000, 2 } })
        for (const int mode : { ModeLP4, ModeLP2, ModeHP2, ModePhase })
            for (const double cutoff : { 20.0, 1000.0, 20000.0 })
            {
                CAPTURE(fs, os, filterModeLabels()[static_cast<size_t>(mode)], cutoff);
                Rig r(fs, os);
                r.set("a.flt.style", static_cast<double>(Style::J8)).set("a.flt.mode", mode).set("a.flt.reso", 1);
                r.set("a.flt.cutoff", cutoff).set("a.flt.keyTrack", 0).set("a.voice.variation", 100);
                // on to the ends, 16 Hz and 30 kHz
                r.set("a.flt.velAmt", cutoff < 100 ? -1 : (cutoff > 10000 ? 1 : 0));
                r.set("a.osc1.level", 0).set("a.osc2.level", 0).set("a.xmod.toFlt", 1).set("a.xmod.oscAmt", 1).start();
                r.voice().resonanceDeviation = 3.464;
                r.on(96);
                std::uint32_t random = 1;
                double amplitude = 3;
                auto& t = r.injectInto(
                    [&]
                    {
                        random = random * 1664525u + 1013904223u;
                        return amplitude * (static_cast<double>(random) / 2147483648.0 - 1);
                    });
                r.run(0.3);
                CHECK(allFinite(t.filter));
                CHECK(peak(t.filter) < 50);
                CHECK(r.voice().resonance < 4);

                amplitude = 0;
                const auto levelAfter = [&](double seconds)
                {
                    r.run(seconds);
                    r.clearAudio();
                    r.run(0.25);
                    return decibels(peak(t.filter));
                };
                if (cutoff > 100)
                    CHECK(levelAfter(0.75) < -65);
                else
                {
                    const double early = levelAfter(0.05);
                    CHECK(levelAfter(1.0) < early - 2);
                }
            }
}

TEST_CASE("AC-E9.3 every term of the cutoff equation")
{
    const auto fcWith = [](const std::function<void(Rig&)>& before, const std::function<void(Rig&)>& after, int key = 60)
    {
        Rig r;
        r.set("a.flt.cutoff", 640).set("a.flt.keyTrack", 0);
        before(r);
        r.start();
        after(r);
        r.on(key);
        r.run(0.1);
        return std::log2(r.voice().fc / 640);
    };
    const auto none = [](Rig&) {};
    const double tolerance = std::log2(1.001);

    for (const double amount : { -3.0, 2.0 })
        for (const int source : { 0, 1 })
            CHECK(fcWith([&](Rig& r) { r.set("a.flt.envAmt", amount).set("a.flt.envSrc", source); },
                         [&](Rig& r) { r.force(source == 0 ? SrcEnv1 : SrcEnv2, 0.5); })
                  == Approx(amount * 0.5).margin(tolerance));
    for (const double x : { 0.3, 0.8 })
        for (int curve = 0; curve < 4; ++curve)
            CHECK(fcWith([&](Rig& r) { r.pos("a.flt.lfoDepth", x).set("a.flt.lfoCurve", curve); },
                         [&](Rig& r) { r.force(SrcLfo1, 0.5); })
                  == Approx(2.5 * std::pow(x, curveExponent[curve])).margin(tolerance));
    for (const int key : { 36, 84 })
        for (const double track : { 50.0, 150.0 })
            CHECK(fcWith([&](Rig& r) { r.set("a.flt.keyTrack", track); }, none, key)
                  == Approx(track / 100 * (key - 60) / 12).margin(tolerance));
    for (const double v : { -2.0, 3.0 })
        CHECK(fcWith([&](Rig& r) { r.set("a.flt.velAmt", v); }, none) == Approx(v).margin(tolerance));
    for (const int b : { 0, 16383 })
        CHECK(fcWith([&](Rig& r) { r.set("a.bend.flt", 2); }, [&](Rig& r) { r.bend(b); })
              == Approx(b == 0 ? -2 : 2).margin(tolerance));
    for (const int p : { 50, 127 })
        CHECK(fcWith([&](Rig& r) { r.set("a.press.cutoff", 3); },
                     [&](Rig& r) { r.send({ .kind = Event::Kind::ChannelPressure, .a = p }); })
              == Approx(3 * p / 127.0).margin(tolerance));
    for (const int key : { 42, 24 })
        CHECK(fcWith([&](Rig& r) { r.set("a.kbd.brillLow", 0.5).set("a.kbd.brillHigh", -1); }, none, key)
              == Approx(1.5 * (60 - key) / 36.0).margin(tolerance));
    for (const int key : { 78, 108 })
        CHECK(fcWith([&](Rig& r) { r.set("a.kbd.brillLow", 1).set("a.kbd.brillHigh", 0.5); }, none, key)
              == Approx(1.5 * std::min(1.0, (key - 60) / 36.0)).margin(tolerance));
    for (const double a : { -0.4, 0.4 })
        CHECK(fcWith([&](Rig& r) { r.set("a.xmod.envAmt", a).set("a.xmod.toFlt", 1); },
                     [&](Rig& r) { r.force(SrcEnv1, 1); })
              == Approx(5 * a).margin(tolerance));
    for (const double a : { -0.5, 0.5 })
        CHECK(fcWith([&](Rig& r) { r.set("a.mx03.src", SrcVelocity).set("a.mx03.dst", DstCutoff).set("a.mx03.amt", a); },
                     none)
              == Approx(5 * a).margin(tolerance));
    for (const double m : { -1.0, 1.0 })
    {
        CHECK(fcWith([&](Rig& r) { r.set("p.macro1", m); }, none) == Approx(3 * m).margin(tolerance));
        CHECK(fcWith([&](Rig& r) { r.set("p.macro5", m); }, [&](Rig& r) { r.force(SrcEnv1, 0.6); })
              == Approx(3 * m).margin(tolerance));
    }
    // Clamps
    Rig high, low;
    high.set("a.flt.velAmt", 5).start();
    high.on(60);
    high.run(0.05);
    CHECK(high.voice().fc == Approx(30000));
    low.set("a.flt.cutoff", 20).set("a.flt.velAmt", -5).start();
    low.on(60);
    low.run(0.05);
    CHECK(low.voice().fc == Approx(16));
}

TEST_CASE("AC-E9.4 modes that a style does not offer fall back")
{
    const int cs = static_cast<int>(Style::CS), ps = static_cast<int>(Style::PS);
    const auto same = [](int style, int mode, int as)
    {
        Rig r;
        r.set("a.flt.style", style).set("a.flt.mode", mode).set("a.flt.reso", 0.5).set("a.flt.cutoff", 1000);
        r.set("a.flt.keyTrack", 0).start();
        r.on(60);
        CAPTURE(style, mode);
        for (const double f : { 250.0, 1000.0, 4000.0 })
        {
            const double ideal = decibels(filterMagnitude(style, as, 1000, 0.5, f));
            const double found = decibels(measure(r, f, false));
            if (ideal < -50)
                CHECK(found < -45);
            else
                CHECK(found == Approx(ideal).margin(0.5));
        }
        CHECK(static_cast<int>(r.engine->values().now[static_cast<size_t>(idOf("a.flt.mode"))]) == mode);
    };
    same(cs, ModeLP4, ModeLP2);
    same(cs, ModeHP3, ModeHP2);
    same(cs, ModeBP4, ModeBP2);
    same(cs, ModePhase, ModeNotch);
    for (int mode = 0; mode < numFilterModes; ++mode)
        same(ps, mode, ModeLP2);
}

TEST_CASE("AC-E9.7 the modes a style lists")
{
    using Modes = std::vector<int>;
    const auto of = [](Style style) { return filterModes(static_cast<int>(style)); };
    CHECK(of(Style::J8).original == Modes { ModeLP2, ModeLP4 });
    CHECK(of(Style::OB).original == Modes { ModeLP2, ModeLP4 });
    for (const auto style : { Style::J6, Style::P5, Style::MM, Style::P6 })
        CHECK(of(style).original == Modes { ModeLP4 });
    CHECK(of(Style::M12).original.size() == numFilterModes);
    CHECK(of(Style::CS).original == Modes { ModeLP2 });
    CHECK(of(Style::CS).extended == Modes { ModeHP2, ModeBP2, ModeNotch });
    CHECK(of(Style::PS).original == Modes { ModeLP2 });
    CHECK(of(Style::PS).extended.empty());

    // Together they are exactly what the engine plays without a fallback.
    for (int style = 0; style < numStyles; ++style)
    {
        const auto [original, extended] = filterModes(style);
        for (int mode = 0; mode < numFilterModes; ++mode)
        {
            CAPTURE(style, mode);
            const auto listed = std::count(original.begin(), original.end(), mode) + std::count(extended.begin(), extended.end(), mode);
            CHECK(listed == (resolveFilter(style, mode).fallback ? 0 : 1));
        }
    }
}

TEST_CASE("AC-E9.5 a change of the filter core fades, other changes do not")
{
    for (const bool toCs : { true, false })
    {
        Rig r;
        r.set("a.flt.cutoff", 500).start();
        r.on(60);
        r.run(0.5);
        auto& t = r.tap();
        r.run(0.1);
        const double usual = largestStep(t.filter);
        r.clearAudio();
        r.set("a.flt.style", static_cast<double>(toCs ? Style::CS : Style::P5));
        std::vector<double> levels;
        r.run(0.03, [&] { levels.push_back(peak(t.voice, t.voice.size() - 1)); });
        CHECK(largestStep(r.left) < 0.05);
        const auto smallest = static_cast<size_t>(std::min_element(levels.begin(), levels.end()) - levels.begin());
        if (toCs)
        {
            CHECK(levels[smallest] < 1e-4);
            // Back at full level 10 ms plus one control step after the change.
            const auto done = static_cast<size_t>(std::ceil(0.010 / r.dt())) + 1;
            Rig direct;
            direct.set("a.flt.cutoff", 500).set("a.flt.style", static_cast<double>(Style::CS)).start();
            direct.on(60);
            direct.run(0.5);
            CHECK(static_cast<double>(r.voice().last[ChLeft])
                  == Approx(static_cast<double>(direct.voice().last[ChLeft])).epsilon(0.001));
            CHECK(smallest < done);
        }
        else
        {
            CHECK(static_cast<double>(r.voice().last[ChLeft]) > 0.05);
            CHECK(largestStep(t.filter) < 1.5 * usual); // the state was kept
        }
    }
}

TEST_CASE("AC-E9.5 the sections keep their state when the Matrix-12 switches the first one")
{
    for (const double reso : { 0.0, 0.8 })
    {
        Rig r;
        r.set("a.flt.style", static_cast<double>(Style::M12)).set("a.flt.mode", ModeLP4).set("a.flt.reso", reso);
        r.set("a.flt.cutoff", 800).start();
        r.on(60);
        r.run(0.5);
        auto& t = r.tap();
        r.run(0.1);
        const double usual = largestStep(t.filter);
        // Both modes take the output of the fourth section, so nothing may jump, at any moment of the cycle.
        for (int i = 0; i < 40; ++i)
        {
            r.set("a.flt.mode", i % 2 == 0 ? ModeLP3 : ModeLP4);
            r.run(0.0113);
        }
        CAPTURE(reso);
        CHECK(largestStep(t.filter) < 2 * usual);
    }
}

TEST_CASE("AC-E9.6 resonance and level, saturation of the ladder")
{
    const auto level = [](int mode, double reso)
    {
        Rig r;
        r.set("a.flt.style", static_cast<double>(Style::OB)).set("a.flt.mode", mode).set("a.flt.reso", reso);
        r.set("a.flt.cutoff", 2000).set("a.flt.keyTrack", 0).start();
        r.on(45);
        auto& t = r.tap();
        r.run(1);
        return rms(t.filter, 20000);
    };
    CHECK(level(ModeLP2, 0.8) > level(ModeLP2, 0));
    CHECK(level(ModeLP4, 0.8) < level(ModeLP4, 0));

    const auto distortion = [](double amplitude)
    {
        Rig r;
        r.set("a.flt.style", static_cast<double>(Style::MM)).set("a.flt.cutoff", 5000).set("a.flt.keyTrack", 0).start();
        r.on(60);
        double phase = 0;
        auto& t = r.injectInto(
            [&]
            {
                phase += 110 / r.fo();
                return amplitude * std::sin(2 * std::numbers::pi * phase);
            });
        r.run(1.1);
        double sum = 0;
        for (int n = 2; n <= 20; ++n)
            sum += std::pow(toneLevel(t.filter, 110 * n, r.fo(), 9600), 2);
        return std::sqrt(sum) / toneLevel(t.filter, 110, r.fo(), 9600);
    };
    CHECK(distortion(3) > 0.05);
    CHECK(distortion(0.05) < 0.005);
}

namespace
{
/** Loudest alias component at the filter output, relative to the fundamental, for oscillators of one pitch. */
double filterAlias(int style, int mode, int note, double cutoff, double reso, int oscillators, int oversampling,
                   bool severalWaves = false)
{
    Rig r(48000, oversampling);
    r.set("a.flt.style", style).set("a.flt.mode", mode).set("a.flt.cutoff", cutoff).set("a.flt.reso", reso);
    r.set("a.flt.keyTrack", 0);
    for (int n = 1; n <= oscillators; ++n)
    {
        const auto osc = "a.osc" + std::to_string(n);
        r.set(osc + ".level", 1).set(osc + ".pw", 0.4);
        r.set(osc + ".pulse", severalWaves).set(osc + ".tri", severalWaves);
    }
    r.start();
    r.on(note);
    auto& t = r.tap();
    r.run(1.7);
    return aliasLevel(decimate(t.filter, oversampling), 440.0 * std::exp2((note - 69) / 12.0), r.fs, 20000, 12000);
}
} // namespace

TEST_CASE("AC-E9.8 the saturation of the four-pole filters and the clipping alias below the limits")
{
    constexpr std::pair<Style, int> filters[] = {
        { Style::J8, ModeLP4 }, { Style::J6, ModeLP4 },  { Style::P5, ModeLP4 }, { Style::OB, ModeLP4 },
        { Style::OB, ModeLP2 }, { Style::M12, ModeLP4 }, { Style::MM, ModeLP4 }, { Style::P6, ModeLP4 }
    };
    for (const auto& [style, mode] : filters)
        for (const int note : { 60, 84, 96 })
        {
            const int s = static_cast<int>(style);
            CAPTURE(styleLabels()[static_cast<size_t>(s)], mode, note);
            for (const double cutoff : { 2000.0, 20000.0 })
            {
                CAPTURE(cutoff);
                CHECK(filterAlias(s, mode, note, cutoff, 0.3, 1, 2) < -60);
                CHECK(filterAlias(s, mode, note, cutoff, 0.3, 1, 4) < -85);
            }
            for (const bool severalWaves : { false, true })
            {
                CAPTURE(severalWaves);
                CHECK(filterAlias(s, mode, note, 12000, 0.65, 3, 2, severalWaves) < -45);
                CHECK(filterAlias(s, mode, note, 12000, 0.65, 3, 4, severalWaves) < -75);
            }
        }
}

TEST_CASE("AC-E9.8 the band limit of the four-pole filters leaves the hearing range alone")
{
    const double fs = GENERATE(44100.0, 48000.0, 96000.0, 192000.0);
    for (const int os : { 2, 4 })
    {
        // The high-pass mode at the lowest cutoff passes everything else as it is.
        Rig r(fs, os);
        r.set("a.flt.style", static_cast<double>(Style::M12)).set("a.flt.mode", ModeHP1).set("a.flt.cutoff", 20);
        r.set("a.flt.keyTrack", 0).start();
        r.on(60);
        for (const double f : { 500.0, 2000.0, 8000.0, 14000.0, 18000.0, 19900.0 })
        {
            CAPTURE(fs, os, f);
            CHECK(decibels(measure(r, f, false)) == Approx(0).margin(0.1));
        }
        CHECK(decibels(measure(r, 34000, false)) < -55);
    }
}

TEST_CASE("AC-E9.9 the Juno whistles as loud as its pulse wave")
{
    const auto level = [](bool whistles)
    {
        Rig r;
        r.set("a.flt.style", static_cast<double>(Style::J6)).set("a.flt.mode", ModeLP4).set("a.flt.keyTrack", 0);
        r.set("a.osc1.style", static_cast<double>(Style::J6)).set("a.osc1.saw", 0).set("a.osc1.pulse", 1);
        r.set("a.osc1.pw", 0).set("a.osc1.level", whistles ? 0 : 1);
        r.set("a.flt.reso", whistles ? 1 : 0).set("a.flt.cutoff", whistles ? 1000 : 20000).start();
        r.on(60);
        auto& t = r.tap();
        r.run(2);
        r.clearAudio();
        r.run(0.5);
        // The middle of the pulse's flat parts: the band limit adds a ripple at the edges.
        const auto flat = [whistles](std::vector<float> x)
        {
            if (whistles)
                return decibels(peak(x));
            for (auto& v : x)
                v = std::abs(v);
            const auto middle = x.begin() + static_cast<std::ptrdiff_t>(x.size() / 2);
            std::nth_element(x.begin(), middle, x.end());
            return decibels(*middle);
        };
        return std::pair { flat(t.filter), flat(t.voice) };
    };
    const auto pulse = level(false), whistle = level(true);
    CAPTURE(pulse.first, whistle.first, pulse.second, whistle.second);
    CHECK(std::abs(whistle.first - pulse.first) < 1);
    CHECK(std::abs(whistle.second - pulse.second) < 1);
}

TEST_CASE("AC-E9.9 J8 and J6 saturate at their own levels")
{
    const auto gain = [](Style style, double amplitude, double f)
    {
        const int s = static_cast<int>(style);
        const double reso = std::pow(3.0 / filterStyle(s).kMax, 1 / filterStyle(s).kPow); // k = 3
        Rig r;
        r.set("a.flt.style", s).set("a.flt.mode", ModeLP4).set("a.flt.reso", reso).set("a.flt.cutoff", 1000);
        r.set("a.flt.keyTrack", 0).start();
        r.on(60);
        double phase = 0;
        auto& t = r.injectInto(
            [&]
            {
                phase += f / r.fo();
                return amplitude * std::sin(2 * std::numbers::pi * phase);
            });
        r.run(0.2);
        r.clearAudio();
        r.run(0.4);
        return decibels(toneLevel(t.filter, f, r.fo()) / amplitude);
    };
    CHECK(gain(Style::J8, 1, 1000) == Approx(-3.0).margin(0.5));
    CHECK(gain(Style::J8, 2, 1000) == Approx(-7.0).margin(0.5));
    CHECK(gain(Style::J8, 1, 125) == Approx(-9.0).margin(0.5));
    CHECK(gain(Style::J6, 1, 1000) == Approx(-1.5).margin(0.5));
    CHECK(gain(Style::J6, 2, 1000) == Approx(-6.0).margin(0.5));
    CHECK(gain(Style::J6, 1, 125) == Approx(-6.0).margin(0.5));
}

TEST_CASE("AC-E9.11 the Jupiter-8 rings as long as its calibration asks for")
{
    for (const double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (const int os : { 2, 4 })
            for (const double fc : { 200.0, 1000.0, 4000.0 })
            {
                Rig r(fs, os);
                r.set("a.osc1.level", 0).set("a.flt.style", static_cast<double>(Style::J8)).set("a.flt.mode", ModeLP4);
                r.set("a.flt.reso", 1).set("a.flt.cutoff", fc).set("a.flt.keyTrack", 0).start();
                r.on(60);
                r.run(0.05);
                double left = 0.25 * r.fo() / fc; // samples of the click
                auto& t = r.injectInto([&] { return left-- > 0 ? 0.05 : 0.0; });
                r.clearAudio();
                r.run(30 / fc);

                std::vector<double> peaks { 0 }; // of the half cycles
                for (size_t i = 1; i < t.filter.size(); ++i)
                {
                    if ((t.filter[i] > 0) != (t.filter[i - 1] > 0))
                        peaks.push_back(0);
                    peaks.back() = std::max(peaks.back(), static_cast<double>(std::abs(t.filter[i])));
                }
                const auto first = std::max_element(peaks.begin(), peaks.end());
                const auto below = std::find_if(first, peaks.end(), [&](double p) { return p < *first / 4; });
                CAPTURE(fs, os, fc);
                REQUIRE(below != peaks.end());
                const double part = std::log(*(below - 1) / (*first / 4)) / std::log(*(below - 1) / *below);
                const double cycles = (static_cast<double>(below - 1 - first) + part) / 2;
                CAPTURE(cycles);
                CHECK(cycles > 7);
                CHECK(cycles < 9);
            }
}

namespace
{
constexpr std::pair<Style, int> clippingFilters[] = { { Style::P5, ModeLP4 },
                                                      { Style::OB, ModeLP4 },
                                                      { Style::OB, ModeLP2 } };
struct Distortion
{
    double level;  ///< of the fundamental
    double total;  ///< of the harmonics, relative to it
    int strongest; ///< number of the strongest harmonic
    double mean, peak;
};
/** What leaves the filter for a sine of `amplitude` at its input, or of its self-oscillation without one. */
Distortion distortionOf(Style style, int mode, double amplitude, double f, double cutoff, double reso)
{
    Rig r;
    r.set("a.osc1.level", 0).set("a.flt.style", static_cast<double>(style)).set("a.flt.mode", mode);
    r.set("a.flt.reso", reso).set("a.flt.cutoff", cutoff).set("a.flt.keyTrack", 0).start();
    r.on(60);
    double phase = 0;
    auto& t = r.tap();
    if (amplitude > 0)
        r.injectInto(
            [&]
            {
                phase += f / r.fo();
                return amplitude * std::sin(2 * std::numbers::pi * phase);
            });
    r.run(2);
    r.clearAudio();
    r.run(1);
    if (amplitude <= 0)
        f = strongest(t.filter, r.fo(), 0, 65536);

    const double fundamental = toneLevel(t.filter, f, r.fo());
    double sum = 0, most = 0;
    int number = 0;
    for (int n = 2; n <= 20; ++n)
    {
        const double harmonic = toneLevel(t.filter, n * f, r.fo()) / fundamental;
        sum += harmonic * harmonic;
        if (harmonic > most)
        {
            most = harmonic;
            number = n;
        }
    }
    double mean = 0;
    for (const float x : t.filter)
        mean += static_cast<double>(x) / static_cast<double>(t.filter.size());
    return { fundamental, std::sqrt(sum), number, mean, peak(t.filter) };
}
} // namespace

TEST_CASE("AC-E9.12 P5 and OB distort like the CEM3320 and clip")
{
    constexpr double clip = 3.0;
    for (const auto& [style, mode] : clippingFilters)
    {
        CAPTURE(styleLabels()[static_cast<size_t>(style)], mode);
        {
            const auto passed = distortionOf(style, mode, clip / std::numbers::sqrt2, 220, 4000, 0);
            CAPTURE(passed.total, passed.mean);
            CHECK(decibels(passed.level / clip) == Approx(-3).margin(0.2));
            CHECK(passed.total > 0.0005);
            CHECK(passed.total < 0.003);
            CHECK(passed.strongest == 2);
            CHECK(std::abs(passed.mean) < 0.001);
        }
        {
            // At the cutoff the four-pole filter is 12 dB down, the two-pole filter 6 dB.
            const auto rejected = distortionOf(style, mode, mode == ModeLP4 ? 2 * clip : clip, 1000, 1000, 0);
            CAPTURE(rejected.total, rejected.mean, rejected.level);
            CHECK(decibels(rejected.level / clip) > -8);
            CHECK(decibels(rejected.level / clip) < -6);
            CHECK(rejected.total < 0.01);
            if (mode == ModeLP4)
                CHECK(rejected.strongest == 2);
            CHECK(std::abs(rejected.mean) < 0.001);
        }
        const auto loud = distortionOf(style, mode, 2 * clip, 220, 4000, 0);
        CHECK(loud.total > 0.15);
        CHECK(loud.peak < 1.05 * clip);
        CHECK(std::abs(loud.mean) < 0.001);
        CHECK(distortionOf(style, mode, 10 * clip, 220, 4000, 0).peak < 1.05 * clip);
    }

    constexpr std::pair<Style, double> whistles[] = { { Style::P5, 0.8 }, { Style::P5, 1.0 }, { Style::OB, 1.0 } };
    for (const auto& [style, reso] : whistles)
    {
        const auto tone = distortionOf(style, ModeLP4, 0, 0, 1000, reso);
        CAPTURE(styleLabels()[static_cast<size_t>(style)], reso, tone.level, tone.total, tone.mean);
        CHECK(tone.level > 0.3);
        CHECK(tone.total > 0.002);
        CHECK(tone.total < 0.015);
        CHECK(tone.strongest == 2);
        CHECK(std::abs(tone.mean) < 0.001);
    }
}

TEST_CASE("AC-E9.12 the asymmetry of P5 and OB does not thump when the cutoff moves")
{
    for (const auto& [style, mode] : clippingFilters)
        for (const double reso : { 0.0, 0.7 })
        {
            Rig r;
            r.set("a.flt.style", static_cast<double>(style)).set("a.flt.mode", mode).set("a.flt.reso", reso);
            r.set("a.flt.cutoff", 100).set("a.flt.keyTrack", 0).start();
            r.on(60);
            double phase = 0;
            auto& t = r.injectInto(
                [&]
                {
                    phase += 440 / r.fo();
                    return 1.5 * std::sin(2 * std::numbers::pi * phase);
                });
            r.run(1);
            r.clearAudio();
            double moved = 0;
            r.run(0.4,
                  [&]
                  {
                      moved = std::min(1.0, moved + r.dt() / 0.1);
                      r.set("a.flt.cutoff", 100 * std::pow(100.0, moved));
                  });
            // Four one-pole low-passes at 15 Hz
            const double a = 1 - std::exp(-2 * std::numbers::pi * 15 / r.fo());
            std::array<double, 4> low {};
            double slow = 0;
            for (const float x : t.filter)
            {
                double value = x;
                for (auto& s : low)
                    value = s += a * (value - s);
                slow = std::max(slow, std::abs(value));
            }
            CAPTURE(styleLabels()[static_cast<size_t>(style)], mode, reso);
            CHECK(decibels(slow / peak(t.filter)) < -45);
        }
}

TEST_CASE("AC-E9.13 the Polysix whistles at 80 % with 0.3 times the sawtooth")
{
    // Peaks at the filter and behind the amplifier, of the tone alone or of a sawtooth through the open filter
    const auto levels = [](double reso, double cutoff, bool saw)
    {
        Rig r;
        r.set("a.flt.style", static_cast<double>(Style::P6)).set("a.flt.mode", ModeLP4).set("a.flt.keyTrack", 0);
        r.set("a.osc1.style", static_cast<double>(Style::P6)).set("a.osc1.level", saw ? 1 : 0);
        r.set("a.flt.reso", reso).set("a.flt.cutoff", cutoff).start();
        r.on(48);
        auto& t = r.tap();
        r.run(2);
        r.clearAudio();
        r.run(0.5);
        // From the RMS, which leaves out the ripple of the band limit at the edges of the sawtooth
        const double crest = saw ? std::sqrt(3.0) : std::sqrt(2.0);
        return std::pair { crest * rms(t.filter), crest * rms(t.voice) };
    };
    const auto saw = levels(0, 20000, true);
    // The adjustment asks for 300 mV +-20 mV beside a sawtooth of 1 V.
    for (const double cutoff : { 250.0, 523.0, 1000.0, 4000.0 })
    {
        const auto tone = levels(0.8, cutoff, false);
        CAPTURE(cutoff);
        CHECK(tone.first / saw.first == Approx(0.3).margin(0.02));
        CHECK(tone.second / saw.second == Approx(0.3).margin(0.02));
    }

    // Above, the level rises in ever smaller steps and stays below the sawtooth.
    double last = levels(0.8, 1000, false).first, lastStep = 1;
    for (const double reso : { 0.85, 0.9, 0.95, 1.0 })
    {
        const double now = levels(reso, 1000, false).first;
        CAPTURE(reso, last, now);
        CHECK(now > last + 0.05);
        CHECK(now - last < lastStep);
        CHECK(now < saw.first);
        lastStep = now - last;
        last = now;
    }

    for (const double reso : { 0.8, 0.85, 0.9, 0.95, 1.0 })
    {
        CAPTURE(reso);
        CHECK(std::abs(whistle(static_cast<int>(Style::P6), ModeLP4, reso).detune) < 20);
    }
}

TEST_CASE("AC-E9.13 the Polysix stays clean and bounded at full resonance")
{
    const auto rig = [](int oversampling, double cutoff)
    {
        auto r = std::make_unique<Rig>(48000, oversampling);
        r->set("a.flt.style", static_cast<double>(Style::P6)).set("a.flt.mode", ModeLP4).set("a.flt.keyTrack", 0);
        r->set("a.flt.reso", 1).set("a.flt.cutoff", cutoff);
        return r;
    };
    // Everything that is no overtone of the tone, against the tone
    for (const int oversampling : { 2, 4 })
    {
        auto r = rig(oversampling, 8000);
        r->set("a.osc1.level", 0).start();
        r->on(60);
        auto& t = r->tap();
        r->run(1);
        r->clearAudio();
        r->run(0.8);
        const double rate = r->fo();
        const size_t size = 65536;
        const auto m = spectrum(t.filter, 0, size);
        const double bin = rate / static_cast<double>(size), tone = strongest(t.filter, rate, 0, size);
        double strongestOther = 0, level = 0;
        for (size_t i = 40; static_cast<double>(i) * bin < 20000; ++i)
        {
            const double f = static_cast<double>(i) * bin;
            level = std::max(level, m[i]);
            if (std::abs(f - std::round(f / tone) * tone) > 12 * bin)
                strongestOther = std::max(strongestOther, m[i]);
        }
        CAPTURE(oversampling, tone);
        CHECK(decibels(strongestOther / level) < (oversampling == 2 ? -55 : -80));
    }
    // The cutoff at the end of its range, 30 kHz
    for (const int oversampling : { 2, 4 })
        for (const double level : { 0.0, 1.0 })
        {
            auto r = rig(oversampling, 20000);
            r->set("a.flt.velAmt", 1).set("a.osc1.level", level).start();
            r->on(72);
            auto& t = r->tap();
            r->run(1);
            CAPTURE(oversampling, level);
            CHECK(allFinite(t.filter));
            CHECK(peak(t.filter) < 4);
        }
}

namespace
{
constexpr int obStyle = static_cast<int>(Style::OB);
void setTwoPole(Rig& r, int mode, double reso, double cutoff)
{
    r.set("a.flt.style", obStyle).set("a.flt.mode", mode).set("a.flt.reso", reso).set("a.flt.cutoff", cutoff);
    r.set("a.flt.keyTrack", 0);
}
} // namespace

TEST_CASE("AC-E9.14 the two-pole filter of the OB-Xa rings long at full resonance")
{
    for (const double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (const int os : { 2, 4 })
            for (const double fc : { 200.0, 1000.0, 4000.0 })
            {
                Rig r(fs, os);
                setTwoPole(r, ModeLP2, 1, fc);
                r.set("a.osc1.level", 0).start();
                r.on(60);
                r.run(0.05);
                double cycle = 0;
                auto& t = r.injectInto(
                    [&]
                    {
                        const double x = cycle < 1 ? 0.01 * std::sin(2 * std::numbers::pi * cycle) : 0.0;
                        cycle += fc / r.fo();
                        return x;
                    });
                r.clearAudio();
                r.run(40 / fc);
                const double most = peak(t.filter);
                size_t top = 0, last = 0;
                for (size_t i = 0; i < t.filter.size(); ++i)
                {
                    const double x = std::abs(t.filter[i]);
                    if (x == most)
                        top = i;
                    if (x > most / 4)
                        last = i;
                }
                const double cycles = static_cast<double>(last - top) * fc / r.fo();
                CAPTURE(fs, os, fc, cycles);
                CHECK(cycles > 19);
                CHECK(cycles < 23);
            }

    for (const double reso : { 0.3, 0.5 })
    {
        Rig r;
        setTwoPole(r, ModeLP2, reso, 1000);
        r.start();
        r.on(60);
        CAPTURE(reso);
        CHECK(decibels(measure(r, 1000, false)) == Approx(decibels(0.5 * std::pow(24.0, reso))).margin(0.3));
    }
}

TEST_CASE("AC-E9.14 the two-pole filter of the OB-Xa never oscillates at any cutoff and rate")
{
    struct Rate
    {
        double fs;
        int os;
    };
    for (const auto [fs, os] : { Rate { 44100, 2 }, Rate { 48000, 4 }, Rate { 192000, 2 } })
        for (const int mode : { ModeLP2, ModeHP2, ModeBP2, ModeNotch })
            for (const double cutoff : { 20.0, 1000.0, 20000.0 })
            {
                CAPTURE(fs, os, filterModeLabels()[static_cast<size_t>(mode)], cutoff);
                Rig r(fs, os);
                setTwoPole(r, mode, 1, cutoff);
                // on to the ends, 16 Hz and 30 kHz
                r.set("a.flt.velAmt", cutoff < 100 ? -1 : (cutoff > 10000 ? 1 : 0)).set("a.voice.variation", 100);
                r.set("a.osc1.level", 0).set("a.osc2.level", 0).set("a.xmod.toFlt", 1).set("a.xmod.oscAmt", 1).start();
                r.voice().resonanceDeviation = 3.464;
                r.on(96);
                std::uint32_t random = 1;
                double amplitude = 3;
                auto& t = r.injectInto(
                    [&]
                    {
                        random = random * 1664525u + 1013904223u;
                        return amplitude * (static_cast<double>(random) / 2147483648.0 - 1);
                    });
                r.run(0.3);
                amplitude = 9;
                r.run(0.3);
                CHECK(allFinite(t.filter));
                CHECK(peak(t.filter) < 4);
                CHECK(r.voice().resonance > 50);

                amplitude = 0;
                const auto levelAfter = [&](double seconds)
                {
                    r.run(seconds);
                    r.clearAudio();
                    r.run(0.25);
                    return decibels(peak(t.filter));
                };
                if (cutoff > 100)
                    CHECK(levelAfter(0.75) < -65);
                else
                {
                    const double early = levelAfter(0.05);
                    CHECK(levelAfter(0.35) < early - 15);
                }
            }
}

TEST_CASE("AC-E9.14 distortion and level of the two-pole filter of the OB-Xa at full resonance")
{
    const auto tone = distortionOf(Style::OB, ModeLP2, 0.2, 1000, 1000, 1);
    CAPTURE(tone.level, tone.total);
    CHECK(decibels(tone.level / 3) == Approx(-6).margin(1));
    CHECK(tone.total > 0.002);
    CHECK(tone.total < 0.01);

    const auto bandpass = [](double reso)
    {
        Rig r;
        setTwoPole(r, ModeBP2, reso, 262);
        r.start();
        r.on(60);
        auto& t = r.tap();
        r.run(1);
        return decibels(rms(t.filter, 48000));
    };
    CHECK(bandpass(1) > bandpass(0) - 12);
}
