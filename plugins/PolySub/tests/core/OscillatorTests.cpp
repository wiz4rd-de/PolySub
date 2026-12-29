// AC-E2 to AC-E7: levels, pitch, oscillators, sub, noise, sync and cross-modulation.

#include "Rig.h"

using namespace polysub;
using namespace polysub::test;

namespace
{
double noteHz(double note) { return 440.0 * std::exp2((note - 69.0) / 12.0); }

/** Share of time that the band-limited pulse of the given level is above zero. */
double dutyOf(const std::vector<float>& x, size_t from, double level)
{
    double high = 0;
    for (size_t i = from; i < x.size(); ++i)
        high += static_cast<double>(x[i]);
    return 0.5 * (high / (level * static_cast<double>(x.size() - from)) + 1.0);
}
} // namespace

TEST_CASE("AC-E2.1 level of one note of Init on each side")
{
    Rig r;
    r.start();
    r.on(60);
    r.run(1.0);
    for (const auto* side : { &r.left, &r.right })
    {
        CHECK(decibels(rms(*side, 9600)) == Approx(-23.8).margin(0.2));
        CHECK(decibels(peak(*side)) == Approx(-18.2).margin(0.5));
    }
}

TEST_CASE("AC-E2.2 headroom of one oscillator with three waveforms")
{
    for (int style = 0; style < numStyles; ++style)
    {
        Rig r;
        r.set("a.osc1.style", style).set("a.osc1.pulse", 1).set("a.osc1.tri", 1).set("a.osc1.pw", 0.4);
        r.set("a.flt.style", style).set("a.flt.cutoff", 20000).set("a.flt.reso", 0).start();
        CAPTURE(style);
        r.on(48);
        r.run(1);
        CHECK(decibels(std::max(peak(r.left), peak(r.right))) < -9);
        for (const int key : { 55, 60, 64 })
            r.on(key);
        r.run(1);
        CHECK(allFinite(r.left));
        CHECK(r.engine->takeLimiterGain() == 1.0f);
    }
}

TEST_CASE("AC-E3.1 every pitch term is within 0.2 cents")
{
    struct Term
    {
        std::string id;
        std::vector<double> values;
        double centsPerUnit;
    };
    const int key = GENERATE(21, 60, 108);
    const std::string pc = "p.scale" + std::to_string(key % 12);
    const std::vector<Term> terms { { "a.osc1.feet", { 0, 1, 2, 3, 4 }, 0 },
                                    { "a.osc1.semi", { -12, 0, 12 }, 100 },
                                    { "a.osc1.fine", { -100, 100 }, 1 },
                                    { "a.layer.transpose", { -24, 0, 24 }, 100 },
                                    { "a.layer.detune", { -100, 100 }, 1 },
                                    { "master", { -100, 100 }, 1 },
                                    { pc, { -100, 100 }, 1 } };
    for (const auto& term : terms)
        for (const double value : term.values)
        {
            Rig r;
            r.set("a.voice.count", 1);
            double expected = key * 100.0;
            if (term.id == "a.osc1.feet")
                expected += 1200.0 * (value - 2);
            else
                expected += value * term.centsPerUnit;
            if (term.id == "a.layer.transpose" && (key + value < 0 || key + value > 127))
                continue;
            if (term.id == "master")
                r.settings.masterTune = value;
            else
                r.set(term.id, value);
            r.start();
            r.on(key);
            r.run(0.1);
            const double f = std::min(noteHz(expected / 100.0), 0.45 * r.fo());
            CAPTURE(key, term.id, value, f);
            CHECK(std::abs(cents(r.measureFrequency(0, 0.5), f)) < 0.2);
        }
}

TEST_CASE("AC-E3.2 pitch bend follows its two ranges and the switch")
{
    Rig r;
    r.set("a.bend.up", 7).set("a.bend.down", 12).set("a.osc2.level", 1).set("a.osc2.bendSw", 0).start();
    r.on(60);
    r.bend(16383);
    r.run(0.1);
    CHECK(cents(r.measureFrequency(0, 0.5), noteHz(60)) == Approx(700).margin(1));
    CHECK(cents(r.measureFrequency(1, 0.5), noteHz(60)) == Approx(0).margin(0.2));
    r.bend(0);
    r.run(0.1);
    CHECK(cents(r.measureFrequency(0, 0.5), noteHz(60)) == Approx(-1200).margin(1));
    CHECK(cents(r.measureFrequency(1, 0.5), noteHz(60)) == Approx(0).margin(0.2));
}

TEST_CASE("AC-E3.3 the low range lowers an oscillator by the amount of its style")
{
    for (int style = 0; style < numStyles; ++style)
    {
        const auto st = static_cast<Style>(style);
        const double octaves = st == Style::MM ? 5 : (st == Style::P5 ? 7.5 : 7);
        const double hz = st == Style::MM ? 8.18 : (st == Style::P5 ? 1.45 : 2.04);
        CAPTURE(styleLabels()[static_cast<size_t>(style)]);
        for (const int key : { 24, 60, 96 })
        {
            Rig r;
            r.set("a.osc2.style", style).set("a.osc2.level", 1).set("a.osc2.kbd", 0).set("a.osc2.low", 1).start();
            r.on(key);
            r.run(0.05);
            CHECK(r.measureFrequency(1, 2.0) == Approx(hz).epsilon(0.01));
        }
        for (int osc = 1; osc < 3; ++osc)
        {
            // The style of the oscillator itself counts, not that of its neighbours.
            const auto measure = [&](int low)
            {
                Rig r;
                const auto id = "a.osc" + std::to_string(osc + 1) + ".";
                r.set("a.osc1.style", (style + 1) % numStyles).set(id + "style", style).set(id + "level", 1);
                r.set(id + "low", low).start();
                r.on(72);
                r.run(0.05);
                return r.measureFrequency(osc, 2.0);
            };
            CHECK(cents(measure(0), measure(1)) == Approx(1200 * octaves).margin(0.2));
        }
    }
}

TEST_CASE("AC-E4.1 waveforms have the harmonics of their ideal shapes")
{
    const int wave = GENERATE(0, 1, 2, 3);
    static const char* ids[4] = { "saw", "pulse", "tri", "sine" };
    Rig r;
    r.set("a.osc1.saw", 0).set(std::string("a.osc1.") + ids[wave], 1).start();
    r.on(45); // 110 Hz
    auto& t = r.tap();
    r.run(1.1);
    const auto from = static_cast<size_t>(0.1 * r.fo());
    const double f0 = noteHz(45);
    const double first = toneLevel(t.osc[0], f0, r.fo(), from);
    const double ideal[4] = { 2.0 / std::numbers::pi, 4.0 / std::numbers::pi,
                              8.0 / (std::numbers::pi * std::numbers::pi), 1.0 };
    CAPTURE(ids[wave]);
    CHECK(decibels(first / ideal[wave]) == Approx(0).margin(0.5));
    for (int n = 2; n <= 10; ++n)
    {
        const double level = decibels(toneLevel(t.osc[0], n * f0, r.fo(), from) / first);
        CAPTURE(n);
        const bool odd = n % 2 == 1;
        if (wave == 0)
            CHECK(level == Approx(decibels(1.0 / n)).margin(0.5));
        else if (wave == 1 && odd)
            CHECK(level == Approx(decibels(1.0 / n)).margin(0.5));
        else if (wave == 2 && odd)
            CHECK(level == Approx(decibels(1.0 / (n * n))).margin(0.5));
        else
            CHECK(level < -60);
    }
}

TEST_CASE("AC-E4.2 a sawtooth at note 84 aliases below the limits")
{
    const double fs = GENERATE(48000.0, 96000.0);
    Rig r(fs);
    r.start();
    r.on(84);
    auto& t = r.tap();
    r.run(0.1 + 66000 / fs);
    const auto x = decimate(t.osc[0], 2);
    double where = 0;
    const double level = aliasLevel(x, noteHz(84), fs, 20000, static_cast<size_t>(0.05 * fs), &where);
    CAPTURE(fs, level, where);
    CHECK(level < (fs < 50000 ? -60 : -70));
}

TEST_CASE("AC-E4.3 pulse width reaches the limit of each style")
{
    for (int style = 0; style < numStyles; ++style)
        for (const double pw : { 0.0, 0.5, 1.0 })
        {
            Rig r;
            r.set("a.osc1.saw", 0).set("a.osc1.pulse", 1).set("a.osc1.style", style).set("a.osc1.pw", pw).start();
            r.on(45);
            auto& t = r.tap();
            r.run(1.2);
            const double max = oscStyle(style).pwMax;
            CAPTURE(style, pw);
            // Whole cycles only: 110 of them in the last second.
            const auto from = t.osc[0].size() - static_cast<size_t>(r.fo());
            CHECK(dutyOf(t.osc[0], from, static_cast<double>(oscStyle(style).levels.pulse)) == Approx(0.5 + (max - 0.5) * pw).margin(0.005));
            if (max == 1.0 && pw == 1.0)
                CHECK(decibels(peak(r.left, static_cast<size_t>(1.0 * r.fs))) < -80);
        }
}

TEST_CASE("AC-E4.4 pulse-width modulation and the sum of two waveforms")
{
    // An LFO moves the width around the set one. In J8, J6 and P6 it only widens the pulse from there, at once
    // whatever the LFO delay is.
    for (int style = 0; style < numStyles; ++style)
        for (const int source : { 1, 2 })
            for (const bool pushesUp : { false, true }) // a waveform of 0 to 2 in the LFO's own style
            {
                const bool widens = oscStyle(style).lfoWidens;
                CHECK(widens == (style == 0 || style == 1 || style == 7));
                const std::string lfo = "a.lfo" + std::to_string(source) + ".";
                Rig r;
                r.set("a.osc1.saw", 0).set("a.osc1.pulse", 1).set("a.osc1.style", style).set("a.osc1.pwmSrc", source);
                r.set("a.osc1.pw", widens ? 0 : 0.5).set("a.osc1.pwmDepth", widens ? 1 : 0.5).pos(lfo + "rate", 0.9);
                if (pushesUp)
                    r.set(lfo + "style", static_cast<int>(Style::MM)).set(lfo + "wave", 4);
                if (widens)
                    r.pos(lfo + "delay", 1);
                r.start();
                r.on(60);
                double low = 1, high = 0;
                r.run(1.0,
                      [&]
                      {
                          const double duty = static_cast<double>(r.voice().last[ChDuty1]);
                          low = std::min(low, duty);
                          high = std::max(high, duty);
                      });
                CAPTURE(style, source, pushesUp);
                const double max = oscStyle(style).pwMax;
                CHECK(low == Approx(!widens && pushesUp ? 0.5 * (0.5 + max) : 0.5).margin(0.005));
                CHECK(high == Approx(!widens && pushesUp ? 0.5 + 1.5 * (max - 0.5) : max).margin(0.005));
                CHECK(low > 0.5 - 1.0e-6);
            }
    // Waveforms add up, each at its own level: together they are exactly the sum of what each one gives alone.
    const std::array<std::string, 4> names { "saw", "pulse", "tri", "sine" };
    const auto oscillator = [&](int style, unsigned waveforms)
    {
        Rig r;
        r.set("a.osc1.style", style).set("a.osc1.pw", 0.3);
        for (size_t w = 0; w < names.size(); ++w)
            r.set("a.osc1." + names[w], (waveforms >> w) & 1u);
        r.start();
        r.on(57);
        auto& t = r.tap();
        r.run(0.1);
        return t.osc[0];
    };
    for (int style = 0; style < numStyles; ++style)
    {
        std::array<std::vector<float>, 4> alone;
        for (size_t w = 0; w < names.size(); ++w)
            alone[w] = oscillator(style, 1u << w);
        for (unsigned waveforms = 1; waveforms < 16; ++waveforms)
        {
            const auto together = oscillator(style, waveforms);
            float error = 0;
            for (size_t i = 0; i < together.size(); ++i)
            {
                float sum = 0;
                for (size_t w = 0; w < names.size(); ++w)
                    sum += ((waveforms >> w) & 1u) != 0 ? alone[w][i] : 0.0f;
                error = std::max(error, std::abs(together[i] - sum));
            }
            CAPTURE(style, waveforms);
            CHECK(peak(together) > 0.9 * static_cast<double>(std::min(1.0f, oscStyle(style).levels.pulse)));
            CHECK(error < 1.0e-4f);
        }
    }
    // The same at the output: a triangle has the power of a sawtooth and is in quadrature with it.
    const auto output = [](int triangle)
    {
        Rig r;
        r.set("a.osc1.tri", triangle).set("a.osc1.level", 0.05).set("a.flt.cutoff", 20000).start();
        r.on(45);
        r.run(1);
        return decibels(rms(r.left, 9600));
    };
    CHECK(output(1) - output(0) == Approx(3.0).margin(0.2));
}

TEST_CASE("AC-E5.1 spread and drift follow the style and the generator")
{
    for (int style = 0; style < numStyles - 1; ++style) // PS has values per pitch class, see AC-E5.3
    {
        Rig r;
        r.set("a.voice.variation", 100).set("a.osc2.level", 1).set("a.osc3.level", 1);
        for (const char* o : { "1", "2", "3" })
            r.set(std::string("a.osc") + o + ".style", style);
        r.start();
        for (int v = 0; v < 4; ++v)
            r.on(60);
        r.on(64);
        const auto& data = oscStyle(style);
        for (int o = 0; o < 3; ++o)
        {
            Random g;
            g.seed(0, 0, 0);
            double expected = 0;
            for (int i = 0; i <= o; ++i)
                expected = g.g();
            CHECK(data.spread * r.voice(0).spread[o] == Approx(data.spread * expected).margin(0.01));
        }
        r.run(5.0,
              [&]
              {
                  for (int o = 0; o < 3; ++o)
                  {
                      const double fi = noteHz(60);
                      const double ideal = fi / (1 + data.tauUs * 1e-6 * fi);
                      const double deviation = cents(r.voice(0).frequency[o], ideal);
                      const double drift = deviation - data.spread * r.voice(0).spread[o];
                      if (std::abs(drift) > data.drift + 0.01)
                          FAIL_CHECK("style " << style << " drift " << drift);
                      if (style == static_cast<int>(Style::J6) && std::abs(deviation) > 1e-6)
                          FAIL_CHECK("J6 deviates by " << deviation);
                  }
              });
    }
}

TEST_CASE("AC-E5.2 octaves of the divider style keep their phase relation")
{
    for (const auto style : { Style::PS, Style::J8 })
    {
        Rig r;
        r.set("a.voice.variation", 100).set("a.osc1.style", static_cast<double>(style)).start();
        r.on(48);
        r.on(60);
        r.run(0.1);
        const auto relation = [&]
        {
            const double low = r.voice(0).dsp.u[VoiceDsp::UsPhase1] / 4294967296.0;
            const double high = r.voice(1).dsp.u[VoiceDsp::UsPhase1] / 4294967296.0;
            return 2 * low - high;
        };
        const double before = relation();
        double worst = 0;
        r.run(sanitized ? 3.0 : 10.0,
              [&]
              {
                  double change = relation() - before;
                  change -= std::round(change);
                  worst = std::max(worst, std::abs(change));
              });
        if (style == Style::PS)
            CHECK(worst < 0.001);
        else
            CHECK(worst > 0.01);
    }
}

TEST_CASE("AC-E5.3 three oscillators with three styles")
{
    Rig r;
    r.set("a.voice.variation", 100).set("a.osc1.style", 1).set("a.osc2.style", 3).set("a.osc3.style", 8);
    r.set("a.osc2.level", 1).set("a.osc3.level", 1).start();
    r.on(60);
    r.on(72);
    r.run(0.02);
    const double f = noteHz(60);
    CHECK(cents(r.voice(0).frequency[0], f) == Approx(0).margin(1e-6));
    const auto& ob = oscStyle(3);
    const double own = cents(r.voice(0).frequency[1], f / (1 + ob.tauUs * 1e-6 * f));
    CHECK(own == Approx(ob.spread * r.voice(0).spread[1] + ob.drift * r.voice(0).drift[1]).margin(0.01));
    const auto& ps = oscStyle(8);
    const double shared = ps.spread * r.layer().classSpread[0] + ps.drift * r.layer().classDrift[0];
    CHECK(cents(r.voice(0).frequency[2], f) == Approx(shared).margin(0.01));
    CHECK(cents(r.voice(1).frequency[2], 2 * f) == Approx(shared).margin(0.01));

    r.set("a.osc.sync", 1).set("a.osc2.semi", 7);
    r.run(0.1);
    auto& t = r.tap(0);
    r.run(1.0);
    // One period of oscillator 1 later the synced oscillator is at the same point of its wave.
    const double period = r.fo() / r.voice(0).frequency[0];
    std::vector<float> now, later;
    for (size_t i = 0; i < 48000; ++i)
    {
        const double at = static_cast<double>(i) + period;
        const auto k = static_cast<size_t>(at);
        const auto part = static_cast<float>(at - static_cast<double>(k));
        now.push_back(t.osc[1][i]);
        later.push_back(t.osc[1][k] + part * (t.osc[1][k + 1] - t.osc[1][k]));
    }
    CHECK(correlation(now, later) > 0.99);
}

TEST_CASE("AC-E5.4 a style change leaves the phase alone")
{
    Rig r;
    r.set("a.voice.variation", 100).start();
    r.on(60);
    r.run(0.1);
    double last = r.voice().dsp.u[VoiceDsp::UsPhase1] / 4294967296.0;
    int style = 0;
    r.run(0.5,
          [&]
          {
              const double now = r.voice().dsp.u[VoiceDsp::UsPhase1] / 4294967296.0;
              const double advance = noteHz(60) * r.dt();
              double change = now - last - advance;
              change -= std::round(change);
              if (std::abs(change) > noteHz(60) / r.fo())
                  FAIL_CHECK("phase jumped by " << change);
              last = now;
              style = (style + 1) % numStyles;
              r.set("a.osc1.style", style);
          });
}

TEST_CASE("AC-E5.5 levels of the waveforms")
{
    static const std::array<std::string, 4> names { "saw", "pulse", "tri", "sine" };
    const int m12 = static_cast<int>(Style::M12), ob = static_cast<int>(Style::OB);
    const auto patch = [&](Rig& r, int oscillator, int style, unsigned waveforms)
    {
        const auto id = "a.osc" + std::to_string(oscillator) + ".";
        r.set(id + "style", style).set(id + "level", 1);
        for (size_t w = 0; w < names.size(); ++w)
            r.set(id + names[w], (waveforms >> w) & 1u);
    };

    // Matrix-12: about 36, 19 and 56 mV peak to peak of sawtooth, pulse and triangle at the filter.
    // OB-Xa: 10 V of sawtooth, 7.6 to 7.8 V of pulse behind its divider.
    const std::array<double, 4> millivolts { 35.7, 18.6, 56.3, 35.7 }, volts { 10, 7.7, 10, 10 };
    const auto ratio = [&](int style, size_t w)
    { return style == m12 ? millivolts[w] / millivolts[0] : style == ob ? volts[w] / volts[0] : 1.0; };
    for (size_t w = 0; w < names.size(); ++w)
    {
        double first = 0;
        for (int style = 0; style < numStyles; ++style)
        {
            Rig r;
            patch(r, 1, style, 1u << w);
            r.set("a.osc1.level", 0.05).set("a.flt.cutoff", 20000).start();
            r.on(45);
            r.run(1);
            const double output = decibels(rms(r.left, 9600));
            first = style == 0 ? output : first;
            CAPTURE(names[w], style);
            CHECK(output - first == Approx(decibels(ratio(style, w))).margin(0.1));
        }
    }

    // The band-limiting corrections have the same levels, also at the resets of hard sync and with moving edges.
    const auto oscillator = [&](int style, unsigned waveforms)
    {
        Rig r;
        patch(r, 2, style, waveforms);
        r.set("a.osc.sync", 1).set("a.osc2.semi", 7).set("a.osc2.pw", 0).set("a.osc2.pwmSrc", 0).start();
        r.on(84);
        auto& t = r.tap();
        r.run(0.2);
        return t.osc[1];
    };
    for (size_t w = 0; w < names.size(); ++w)
    {
        const auto full = oscillator(0, 1u << w);
        CHECK(peak(full) > 0.9);
        for (const int style : { ob, m12 })
        {
            const auto scaled = oscillator(style, 1u << w);
            const auto level = static_cast<float>(ratio(style, w));
            float error = 0;
            for (size_t i = 0; i < full.size(); ++i)
                error = std::max(error, std::abs(scaled[i] - level * full[i]));
            CAPTURE(names[w], style);
            CHECK(error < 0.01f);
        }
    }

    // Cross-modulation takes the waveforms in front of the levels: the modulated oscillator stays the same.
    const auto modulated = [&](int style, unsigned waveforms, int linear)
    {
        Rig r;
        patch(r, 2, style, waveforms);
        r.set("a.osc2.semi", 5).set("a.osc2.pw", 0).set("a.osc.sync", linear);
        r.set("a.xmod.oscAmt", 0.5).set("a.xmod.toOsc1", 1).set("a.xmod.lin", linear).start();
        r.on(60);
        auto& t = r.tap();
        r.run(0.2);
        return t.osc[0];
    };
    for (const int linear : { 0, 1 })
        for (unsigned waveforms = 1; waveforms < 16; ++waveforms)
        {
            CAPTURE(waveforms, linear);
            const auto plain = modulated(0, waveforms, linear);
            CHECK(modulated(m12, waveforms, linear) == plain);
            CHECK(modulated(ob, waveforms, linear) == plain);
        }
}

TEST_CASE("AC-E6.1 the sub-oscillator is divided from oscillator 1")
{
    for (const int two : { 0, 1 })
    {
        Rig r;
        r.set("a.osc1.level", 0).set("a.sub.level", 1).set("a.sub.oct", two).start();
        r.on(69);
        auto& t = r.tap();
        r.run(1.1);
        const double f1 = r.voice().frequency[0];
        const double fsub = f1 / (two ? 4 : 2);
        const double found = strongest(t.mixer, r.fo(), 9600, 65536);
        CHECK(found == Approx(fsub).epsilon(0.001));
        // Edges of the sub fall on the wraps of oscillator 1's sawtooth.
        std::vector<double> wraps, edges;
        for (size_t i = 9601; i < 30000; ++i)
        {
            const auto cross = [i](const std::vector<float>& x)
            { return static_cast<double>(i) - static_cast<double>(x[i] / (x[i] - x[i - 1])); };
            if (t.osc[0][i] < 0 && t.osc[0][i - 1] > 0)
                wraps.push_back(cross(t.osc[0]));
            if ((t.mixer[i] < 0) != (t.mixer[i - 1] < 0))
                edges.push_back(cross(t.mixer));
        }
        REQUIRE(edges.size() > 10);
        for (const double e : edges)
        {
            double nearest = 1e9;
            for (const double w : wraps)
                nearest = std::min(nearest, std::abs(w - e));
            CHECK(nearest < 1.0);
        }
    }
}

TEST_CASE("AC-E6.2 noise level and colour")
{
    const int pink = GENERATE(0, 1);
    Rig r;
    r.set("a.osc1.level", 0).set("a.noise.level", 1).set("a.noise.color", pink).start();
    r.on(60);
    auto& t = r.tap();
    r.run(sanitized ? 3 : 12);
    CHECK(decibels(rms(t.mixer) / 0.4) == Approx(0).margin(0.5));
    if (pink == 0 || sanitized)
        return;
    std::vector<double> power(32768);
    const std::vector<float> host = decimate(t.mixer, 2);
    for (size_t at = 0; at + 65536 < host.size(); at += 32768)
    {
        const auto m = spectrum(host, at, 65536);
        for (size_t i = 0; i < m.size(); ++i)
            power[i] += m[i] * m[i];
    }
    const auto octave = [&](double f)
    {
        double sum = 0;
        int n = 0;
        for (auto i = static_cast<size_t>(f / std::sqrt(2.0) * 65536 / 48000);
             static_cast<double>(i) * 48000 / 65536 < f * std::sqrt(2.0); ++i, ++n)
            sum += power[i];
        return 10 * std::log10(sum / n);
    };
    double last = octave(100);
    for (double f = 200; f <= 10000; f *= 2)
    {
        const double now = octave(f);
        CAPTURE(f);
        CHECK(now - last == Approx(-3).margin(0.5));
        last = now;
    }
}

TEST_CASE("AC-E6.6 with a constant sum the oscillators share the level of one")
{
    const auto levels = [](bool constant, std::array<double, 3> set, int silent, double modulation)
    {
        Rig r;
        for (int o = 0; o < 3; ++o)
        {
            const auto id = "a.osc" + std::to_string(o + 1) + ".";
            r.set(id + "level", set[static_cast<size_t>(o)]).set(id + "saw", o != silent);
        }
        r.set("a.osc.constantSum", constant).set("a.sub.level", 1).set("a.noise.level", 1);
        r.set("a.mx01.src", SrcVelocity).set("a.mx01.dst", DstOsc2Level).set("a.mx01.amt", modulation).start();
        r.on(60, 127);
        r.run(0.1);
        const auto& last = r.voice().last;
        CHECK(static_cast<double>(last[ChSub]) == Approx(1));
        CHECK(static_cast<double>(last[ChNoise]) == Approx(1));
        return std::array<double, 3> { static_cast<double>(last[ChLevel1]), static_cast<double>(last[ChLevel2]),
                                       static_cast<double>(last[ChLevel3]) };
    };
    const auto check = [](const std::array<double, 3>& is, const std::array<double, 3>& expected)
    {
        for (size_t o = 0; o < 3; ++o)
        {
            CAPTURE(o);
            CHECK(is[o] == Approx(expected[o]).margin(1e-4));
        }
    };
    const double third = 1.0 / 3;
    check(levels(false, { 1, 1, 1 }, -1, 0), { 1, 1, 1 });
    check(levels(true, { 1, 1, 1 }, -1, 0), { third, third, third });
    check(levels(true, { 1, 1, 0 }, -1, 0), { 0.5, 0.5, 0 });
    check(levels(true, { 1, 0.25, 0 }, -1, 0), { 0.8, 0.2, 0 });
    check(levels(true, { 0.5, 0.25, 0 }, -1, 0), { 0.5, 0.25, 0 }); // below the level of one nothing changes
    check(levels(true, { 1, 0, 0 }, -1, 1), { 0.5, 0.5, 0 });       // the modulated level counts
    const auto silent = levels(true, { 1, 1, 1 }, 2, 0);            // no waveform on: takes no share
    CHECK(silent[0] == Approx(0.5).margin(1e-4));
    CHECK(silent[1] == Approx(0.5).margin(1e-4));
}

TEST_CASE("AC-E6.4 only the Juno as Oscillator 1 has louder noise")
{
    const int pink = GENERATE(0, 1);
    for (int style = 0; style < numStyles; ++style)
        for (const int oscillator : { 1, 2 })
        {
            Rig r;
            r.set("a.osc" + std::to_string(oscillator) + ".style", style);
            r.set("a.osc1.level", 0).set("a.noise.level", 1).set("a.noise.color", pink).start();
            r.on(60);
            auto& t = r.tap();
            r.run(sanitized ? 3 : 6);
            CAPTURE(pink, style, oscillator);
            const bool louder = oscillator == 1 && static_cast<Style>(style) == Style::J6;
            CHECK(decibels(rms(t.mixer) / 0.4) == Approx(louder ? 4.8 : 0).margin(0.5));
        }
}

TEST_CASE("AC-E6.3 the mixer adds without a limit")
{
    Rig r;
    for (const char* o : { "1", "2", "3" })
        r.set(std::string("a.osc") + o + ".saw", 0).set(std::string("a.osc") + o + ".sine", 1).set(
            std::string("a.osc") + o + ".level", 1);
    r.start();
    r.on(60);
    r.step();
    for (int o = 1; o < 3; ++o)
        r.voice().dsp.u[VoiceDsp::UsPhase1 + o] = r.voice().dsp.u[VoiceDsp::UsPhase1];
    auto& t = r.tap();
    r.run(1.0);
    CHECK(peak(t.mixer, static_cast<size_t>(0.5 * r.fo())) == Approx(3.0).margin(0.1));
    CHECK(paramInfo(idOf("a.osc1.level")).valueAt(0.5) == Approx(0.25));
    r.pos("a.osc1.level", 0.5).set("a.osc2.level", 0).set("a.osc3.level", 0);
    r.run(0.2);
    r.clearAudio();
    r.run(0.2);
    CHECK(peak(t.mixer) == Approx(0.25).margin(0.005));
}

TEST_CASE("AC-E6.3 the mixer of the MM filter clips the oscillators, not the noise")
{
    const auto mixer = [](int triangles, double noise)
    {
        Rig r;
        r.set("a.flt.style", static_cast<double>(Style::MM)).set("a.noise.level", noise);
        for (int o = 1; o <= 3; ++o)
        {
            const auto osc = "a.osc" + std::to_string(o);
            r.set(osc + ".saw", 0).set(osc + ".tri", 1).set(osc + ".level", o <= triangles ? 1 : 0);
        }
        r.start();
        r.on(48);
        r.step();
        for (int o = 1; o < 3; ++o)
            r.voice().dsp.u[VoiceDsp::UsPhase1 + o] = r.voice().dsp.u[VoiceDsp::UsPhase1];
        auto& t = r.tap();
        r.run(1.0);
        return std::vector<float>(t.mixer.begin() + static_cast<std::ptrdiff_t>(0.5 * r.fo()), t.mixer.end());
    };
    CHECK(peak(mixer(3, 0)) == Approx(1.35).margin(0.05));
    CHECK(peak(mixer(1, 0)) == Approx(1.0).margin(0.02));
    // White noise with an RMS of 0.4 reaches sqrt(3) times that.
    CHECK(peak(mixer(0, 1)) == Approx(0.693).margin(0.02));
    CHECK(peak(mixer(3, 1)) == Approx(1.35 + 0.693).margin(0.07));
}

TEST_CASE("AC-E7.1 hard sync is periodic and band-limited")
{
    Rig r;
    r.set("a.osc.sync", 1).set("a.osc2.level", 1).set("a.osc2.semi", 7).start();
    r.on(72);
    auto& t = r.tap();
    r.run(1.6);
    double where = 0;
    const double level = aliasLevel(decimate(t.osc[1], 2), noteHz(72), r.fs, 20000, 4800, &where);
    CAPTURE(where);
    CHECK(level < -60);
}

TEST_CASE("AC-E7.2 envelope amount, invert and no self-modulation")
{
    Rig r;
    r.set("a.xmod.envAmt", 0.25).set("a.xmod.toOsc1", 1).set("a.osc2.level", 1).start();
    r.force(SrcEnv1, 1);
    r.on(60);
    r.run(0.1);
    CHECK(cents(r.measureFrequency(0, 0.3), noteHz(60)) == Approx(1200).margin(5));
    r.set("a.xmod.invert", 1);
    r.run(0.1);
    CHECK(cents(r.measureFrequency(0, 0.3), noteHz(60)) == Approx(-1200).margin(5));

    Rig self;
    self.set("a.xmod.src", 0).set("a.xmod.toOsc2", 1).set("a.xmod.oscAmt", 1).set("a.osc2.level", 1).start();
    self.on(60);
    self.run(0.1);
    CHECK(cents(self.measureFrequency(1, 0.3), noteHz(60)) == Approx(0).margin(0.2));
}

TEST_CASE("AC-E7.3 linear modulation and modulation of the filter")
{
    {
        Rig r;
        r.set("a.xmod.lin", 1).set("a.xmod.oscAmt", 1).set("a.xmod.toOsc1", 1).set("a.osc2.level", 1).start();
        r.on(60);
        r.step();
        auto& t = r.tap();
        t.probe.forceSource = true;
        t.probe.forcedSource = 0.5f;
        r.run(0.1);
        const double from = r.voice().dsp.u[VoiceDsp::UsPhase1] / 4294967296.0;
        r.run(1.0);
        const double span = 3000 * r.dt();
        const double part = r.voice().dsp.u[VoiceDsp::UsPhase1] / 4294967296.0 - from;
        const double expected = 3 * noteHz(60) * span;
        const double measured = part + std::round(expected - part);
        CHECK(measured / expected == Approx(1).epsilon(0.001));
    }
    {
        Rig r;
        r.set("a.xmod.oscAmt", 0.2).set("a.xmod.toFlt", 1).set("a.osc2.level", 1).set("a.flt.cutoff", 1000);
        r.start();
        r.on(60);
        r.step();
        auto& t = r.tap();
        t.probe.forceSource = true;
        t.probe.forcedSource = 1;
        r.run(0.1);
        CHECK(r.voice().fc / 2000 == Approx(1).epsilon(0.001));
    }
}

TEST_CASE("AC-E7.4 depth of the exponential modulation in every style")
{
    // The source stands still at +1 or -1, as the slow square wave of the calibration does for half a cycle.
    const auto semitones = [](int destination, int style, double position, bool invert, float source)
    {
        Rig r;
        const auto id = "a.osc" + std::to_string(destination) + ".";
        r.set(id + "style", style).set(id + "saw", 0).set(id + "sine", 1).set(id + "level", 1);
        r.set("a.xmod.src", 1).set("a.xmod.toOsc" + std::to_string(destination), 1);
        r.pos("a.xmod.oscAmt", position).set("a.xmod.invert", invert).start();
        const int key = source < 0 || invert ? 96 : 36;
        r.on(key);
        r.step();
        auto& t = r.tap();
        t.probe.forceSource = true;
        t.probe.forcedSource = source;
        r.run(0.1);
        r.clearAudio();
        r.run(1.5);
        const auto& x = t.osc[destination - 1];
        return 12 * std::log2(strongest(x, r.fo(), 0, 1u << 17) / noteHz(key));
    };
    for (int style = 0; style < numStyles; ++style)
        for (const int destination : { 1, 2 })
        {
            CAPTURE(style, destination);
            const bool j8 = static_cast<Style>(style) == Style::J8;
            CHECK(semitones(destination, style, 0.5, false, 1) == Approx(j8 ? 36 : 12).margin(0.1));
            CHECK(semitones(destination, style, 1, false, 1) == Approx(j8 ? 72 : 48).margin(0.1));
            CHECK(semitones(destination, style, 0.5, false, -1) == Approx(j8 ? -36 : -12).margin(0.1));
            CHECK(semitones(destination, style, 0.5, true, 1) == Approx(j8 ? -36 : -12).margin(0.1));
        }
}

TEST_CASE("AC-E7.5 deep modulation of the pitch is free of loud aliasing")
{
    const int oversampling = GENERATE(2, 4);
    const std::string source = GENERATE("saw", "pulse"), carrier = GENERATE("saw", "sine");
    CAPTURE(oversampling, source, carrier);
    // Three octaves up and down. The mean of the frequency over a cycle of the source, relative to the pitch
    const double mean = source == "saw" ? (8 - 0.125) / (6 * std::numbers::ln2) : 0.5 * (8 + 0.125);
    // Tuned to a multiple of the source, all partials are multiples of its frequency.
    const double semitones = 12 * std::log2(std::round(mean) / mean);
    Rig r(48000, oversampling);
    r.set("a.osc1.style", static_cast<double>(Style::J8)).set("a.osc1.saw", 0).set("a.osc2.saw", 0);
    r.set("a.osc1." + carrier, 1).set("a.osc2." + source, 1).set("a.osc2.pw", 0);
    r.set("a.osc1.semi", std::round(semitones)).set("a.osc1.fine", 100 * (semitones - std::round(semitones)));
    r.set("a.xmod.toOsc1", 1).pos("a.xmod.oscAmt", 0.5).start();
    r.on(60);
    auto& t = r.tap();
    r.run(1.6);
    double where = 0;
    const double level = aliasLevel(decimate(t.osc[0], oversampling), noteHz(60), r.fs, 20000, 4800, &where);
    CAPTURE(where);
    CHECK(level < (oversampling == 2 ? -65 : -80));
}
