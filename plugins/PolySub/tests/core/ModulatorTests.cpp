// AC-E10 to AC-E14: amplifier, envelopes, LFOs, ramps, tracking generators, lag; AC-M: the matrix.

#include "Patch.h"
#include "Rig.h"

using namespace polysub;
using namespace polysub::test;

namespace
{
using Segment = Envelope::Segment;

/** Gain of the voice without the pan law. */
double gainOf(const Voice& v)
{
    return std::hypot(static_cast<double>(v.last[ChLeft]), static_cast<double>(v.last[ChRight])) / 0.25;
}

double secondsUntil(Rig& r, double limit, const std::function<bool()>& reached)
{
    const double begin = r.time;
    while (!reached() && r.time - begin < limit)
        r.step();
    return r.time - begin;
}
} // namespace

// ================================ Amplifier ================================

TEST_CASE("AC-E10.1 velocity, tremolo, keyboard and pressure act on the level")
{
    const double level = 0.64;
    {
        Rig r;
        r.start();
        r.on(60, 64);
        r.run(0.1);
        CHECK(gainOf(r.voice()) / level == Approx(0.752).margin(0.002));
    }
    for (int style = 0; style < numStyles; ++style)
        for (int wave = 0; wave < 5; ++wave)
        {
            CAPTURE(style, wave);
            Rig r;
            r.pos("a.amp.lfoDepth", std::sqrt(0.5)).set("a.lfo1.style", style).set("a.lfo1.wave", wave);
            r.pos("a.lfo1.rate", lfoRatePosition(style, 10)).start();
            r.on(60);
            r.run(0.1);
            double low = 9, high = 0;
            r.run(0.5,
                  [&]
                  {
                      low = std::min(low, gainOf(r.voice()) / level);
                      high = std::max(high, gainOf(r.voice()) / level);
                  });
            CHECK(low == Approx(0.5).margin(0.01));
            CHECK(high == Approx(1.0).margin(0.01));
        }
    {
        Rig r;
        r.set("a.kbd.levelHigh", 1).start();
        r.on(96);
        r.run(0.1);
        CHECK(decibels(gainOf(r.voice()) / level) == Approx(12).margin(0.1));
    }
    {
        Rig r;
        r.set("a.press.level", 1).start();
        r.on(60);
        r.run(0.1);
        CHECK(decibels(gainOf(r.voice()) / level) == Approx(-12).margin(0.1));
    }
}

TEST_CASE("AC-E10.2 pan law and spread")
{
    for (const double pan : { -1.0, 0.0, 1.0 })
    {
        Rig r;
        r.set("a.amp.pan", pan).start();
        r.on(60);
        r.run(0.1);
        const double g = gainOf(r.voice()) * 0.25;
        CHECK(static_cast<double>(r.voice().last[ChLeft]) / g == Approx(pan < 0 ? 1 : (pan > 0 ? 0 : 0.7071)).margin(0.001));
        CHECK(static_cast<double>(r.voice().last[ChRight]) / g == Approx(pan > 0 ? 1 : (pan < 0 ? 0 : 0.7071)).margin(0.001));
    }
    Rig r;
    r.set("a.amp.spread", 1).start();
    r.on(60);
    r.on(64);
    r.run(0.1);
    const auto position = [&](int v)
    {
        const double angle = std::atan2(static_cast<double>(r.voice(v).last[ChRight]), static_cast<double>(r.voice(v).last[ChLeft]));
        return angle * 4 / std::numbers::pi - 1;
    };
    CHECK(position(0) == Approx(-0.125).margin(0.001));
    CHECK(position(1) == Approx(0.125).margin(0.001));
}

TEST_CASE("AC-E10.3 post-filter sine and the gate contour")
{
    {
        Rig r;
        r.set("a.osc1.level", 0).set("a.flt.cutoff", 20).set("a.amp.sine", 1).start();
        r.on(69);
        r.run(1.6);
        CHECK(strongest(r.left, r.fs, 9600, 65536) == Approx(440).epsilon(0.001));
        for (int n = 2; n < 6; ++n)
            CHECK(decibels(toneLevel(r.left, 440 * n, r.fs, 9600) / toneLevel(r.left, 440, r.fs, 9600)) < -60);
    }
    // On the CS-80 the sine has 1.00 V and the square 0.80 V, peak to peak. The fundamental of a square is 4/pi
    // times its height.
    const auto fundamental = [](int style, bool post, double level)
    {
        Rig r;
        r.set("a.flt.style", style).set("a.osc1.style", style).set("a.flt.cutoff", 20000).set("a.flt.reso", 0);
        r.set("a.osc1.saw", 0).set("a.osc1.pulse", 1).pos("a.osc1.level", post ? 0 : level);
        r.pos("a.amp.sine", post ? level : 0).start();
        r.on(57);
        r.run(1);
        return decibels(toneLevel(r.left, 220, r.fs, 9600));
    };
    const int cs = static_cast<int>(Style::CS);
    for (const double level : { 0.25, 0.5, 1.0 })
        CHECK(fundamental(cs, true, level) - fundamental(cs, false, level)
              == Approx(decibels(1.25 * std::numbers::pi / 4)).margin(0.1));
    for (int style = 0; style < numStyles; ++style)
        CHECK(fundamental(style, true, 1) == Approx(fundamental(cs, true, 1)).margin(0.01));

    Rig r;
    r.set("a.amp.envMode", 1).set("a.env2.attack", 1).start();
    r.on(60);
    std::vector<double> up, down;
    r.run(0.004, [&] { up.push_back(r.voice().contour); });
    r.off(60);
    r.run(0.004, [&] { down.push_back(r.voice().contour); });
    for (size_t i = 0; i < up.size(); ++i)
    {
        const double t = std::min(1.0, static_cast<double>(i + 1) * r.dt() / 0.002);
        CHECK(up[i] == Approx(t).margin(1e-6));
        if (i < 6)
            CHECK(down[i] == Approx(1 - t).margin(1e-6));
    }
}

TEST_CASE("AC-E10.4 start below the base line, delayed notes, free voices")
{
    {
        Rig r;
        r.set("a.env2.init", 0.3).pos("a.env2.attack", 0.6).start();
        r.on(60);
        bool negative = false;
        r.run(0.5,
              [&]
              {
                  if (r.source(SrcEnv2) < 0)
                  {
                      negative = true;
                      if (r.voice().last[ChLeft] != 0)
                          FAIL_CHECK("audible below the base line");
                  }
              });
        CHECK(negative);
        CHECK(peak(r.left) > 0.05);
    }
    {
        Rig r;
        r.set("a.env2.delay", 0.5).set("a.env2.mode", 1).start();
        r.on(60);
        r.run(0.05);
        r.off(60);
        r.run(0.44);
        CHECK(peak(r.left) == 0);
        r.clearAudio();
        r.run(0.1);
        CHECK(peak(r.left) > 0.05);
    }
    Rig r;
    r.start();
    r.on(60);
    r.run(0.2);
    r.off(60);
    double before = 1;
    int stepsBelow = 0;
    while (r.voice().active && r.time < 5)
    {
        r.step();
        if (r.voice().contour < 0.0005 && r.voice().active)
            ++stepsBelow;
        before = r.voice().contour;
    }
    CHECK(stepsBelow == 1);
    CHECK(before == 0);
    r.run(0.01); // the decimator still holds a few samples
    r.clearAudio();
    r.run(0.1);
    CHECK(peak(r.left) == 0);
}

TEST_CASE("AC-E10.5 the filter of the Memorymoog overdrives the amplifier")
{
    struct Harmonics
    {
        double third, highest, level;
    };
    const auto analyse = [](const std::vector<float>& x, double f, double rate)
    {
        const double first = toneLevel(x, f, rate);
        Harmonics h { decibels(toneLevel(x, 3 * f, rate) / first), -200, decibels(first) };
        for (int n = 2; n <= 15; ++n)
            h.highest = std::max(h.highest, decibels(toneLevel(x, n * f, rate) / first));
        return h;
    };
    const auto triangles = [&](int count, double amplitude, double sustain, bool atFilter)
    {
        Rig r;
        r.set("a.flt.style", static_cast<double>(Style::MM)).set("a.flt.cutoff", 20000).set("a.flt.keyTrack", 0);
        r.set("a.env2.sustain", sustain).set("a.env2.decay", 0.01);
        for (int o = 1; o <= 3; ++o)
        {
            const auto osc = "a.osc" + std::to_string(o);
            r.set(osc + ".saw", 0).set(osc + ".tri", 1).set(osc + ".level", o <= count ? amplitude : 0);
        }
        r.start();
        r.on(48);
        r.step();
        for (int o = 1; o < 3; ++o)
            r.voice().dsp.u[VoiceDsp::UsPhase1 + o] = r.voice().dsp.u[VoiceDsp::UsPhase1];
        auto& t = r.tap();
        r.run(0.5);
        r.clearAudio();
        r.run(1);
        return analyse(atFilter ? t.filter : t.voice, 440.0 * std::exp2((48 - 69) / 12.0), r.fo());
    };
    const auto sine = triangles(1, 0.6, 1, false);
    CHECK(sine.highest < -35);
    CHECK(triangles(1, 0.6, 1, true).third == Approx(-19).margin(1));
    CHECK(triangles(1, 1, 1, false).third > -22);
    CHECK(triangles(3, 1, 1, false).third > -13);

    // The overdrive does not depend on the envelope.
    const auto quiet = triangles(1, 1, 0.1, false), loud = triangles(1, 1, 1, false);
    CHECK(quiet.level < loud.level - 15);
    CHECK(quiet.third == Approx(loud.third).margin(0.5));

    // The resonance does not pass through it.
    {
        Rig r;
        r.set("a.flt.style", static_cast<double>(Style::MM)).set("a.flt.cutoff", 500).set("a.flt.reso", 1);
        r.set("a.flt.keyTrack", 0).set("a.osc1.level", 0).start();
        r.on(60);
        auto& t = r.tap();
        r.run(2);
        r.clearAudio();
        r.run(1.5);
        CHECK(analyse(t.filter, strongest(t.filter, r.fo(), 0, 262144), r.fo()).highest < -30);
    }
    {
        Rig r;
        r.set("a.flt.style", static_cast<double>(Style::MM)).set("a.flt.cutoff", 20).set("a.osc1.level", 0);
        r.set("a.amp.sine", 1).start();
        r.on(69);
        auto& t = r.tap();
        r.run(0.5);
        r.clearAudio();
        r.run(1);
        CHECK(analyse(t.voice, 440, r.fo()).highest < -60);
    }
}

TEST_CASE("AC-E10.6 mixer clipping and overdrive of the Memorymoog alias little")
{
    for (const int waves : { +WaveSaw, +WavePulse, WaveSaw | WavePulse | WaveTri })
        for (const int note : { 60, 84, 96, 108 })
            for (const int os : { 2, 4 })
            {
                Rig r(48000, os);
                r.set("a.flt.style", static_cast<double>(Style::MM)).set("a.flt.cutoff", 12000).set("a.flt.reso", 0.65);
                r.set("a.flt.keyTrack", 0);
                for (int o = 1; o <= 3; ++o)
                {
                    const auto osc = "a.osc" + std::to_string(o);
                    r.set(osc + ".saw", (waves & WaveSaw) != 0).set(osc + ".pulse", (waves & WavePulse) != 0);
                    r.set(osc + ".tri", (waves & WaveTri) != 0).set(osc + ".pw", 0.4).set(osc + ".level", 1);
                }
                r.start();
                r.on(note);
                auto& t = r.tap();
                r.run(1.7);
                CAPTURE(waves, note, os);
                CHECK(aliasLevel(decimate(t.voice, os), 440.0 * std::exp2((note - 69) / 12.0), r.fs, 20000, 12000)
                      < (os == 2 ? -50 : -80));
            }
}

TEST_CASE("AC-E10.7 the presets with the filter of the Memorymoog kept their loudness")
{
    // RMS before the overdrive was added, chord of four notes at velocity 127
    const std::pair<const char*, double> before[] = { { "MM Pure", -21.3 }, { "Three makers", -22.2 }, { "Moog ensemble", -18.5 } };
    for (const auto& [name, level] : before)
    {
        const auto& bank = factoryBank();
        const auto found = std::find_if(bank.begin(), bank.end(), [&](const Patch& p) { return p.name == name; });
        REQUIRE(found != bank.end());
        Rig r;
        r.patch = found->sound;
        r.set("p.volume", 0).start();
        for (const int key : { 48, 55, 60, 64 })
            r.on(key, 127);
        r.run(1.5);
        CAPTURE(name);
        CHECK(decibels(rms(r.left)) == Approx(level).margin(1));
    }
}

// ================================ Envelopes ================================

TEST_CASE("AC-E11.1 times of every envelope style")
{
    for (int style = 0; style < numStyles; ++style)
        for (const double x : { 0.0, 0.5, 1.0 })
        {
            CAPTURE(styleLabels()[static_cast<size_t>(style)], x);
            // The envelope alone, at the resolution of the control step.
            const double dt = 16.0 / 48000;
            const double attack = std::max(0.0005, envAttackTime(style, x)), fall = std::max(0.0005, envDecayTime(style, x));
            Envelope e;
            e.start(true);
            const EnvTimes times { 0, attack, fall, fall };
            double t = 0;
            while (e.segment != Segment::Decay)
            {
                e.advance(dt, times, 0, envAttackTarget(style), EnvMode::Normal);
                t += dt;
            }
            CHECK(t == Approx(attack).margin(0.02 * attack + dt));
            Envelope d;
            d.segment = Segment::Decay;
            d.level = 1;
            t = 0;
            while (d.level > std::exp(-1.0))
            {
                d.advance(dt, times, 0, envAttackTarget(style), EnvMode::Normal);
                t += dt;
            }
            CHECK(t == Approx(fall / 5).margin(0.02 * fall / 5 + dt));
            Envelope f;
            f.level = 1;
            f.segment = Segment::Release;
            t = 0;
            while (f.level > std::exp(-1.0))
            {
                f.advance(dt, times, 0, envAttackTarget(style), EnvMode::Normal);
                t += dt;
            }
            CHECK(t == Approx(fall / 5).margin(0.02 * fall / 5 + dt));
        }
    // The table of R-E11 itself, and the same through the engine
    CHECK(envAttackTime(0, 1) == Approx(6));
    CHECK(envDecayTime(0, 0.5) == Approx(std::sqrt(0.001 * 12)));
    CHECK(envAttackTime(1, 0.5) == Approx(0.001 + 0.25 * 2.999));
    CHECK(envDecayTime(1, 1) == Approx(12));
    CHECK(envAttackTime(2, 0.5) == Approx(0.001 * std::pow(30000, std::pow(0.5, 0.73))));
    CHECK(envAttackTime(3, 0) == Approx(0.0017));
    CHECK(envAttackTime(3, 1) == Approx(25));
    CHECK(envDecayTime(3, 0) == Approx(0.006));
    CHECK(envDecayTime(3, 1) == Approx(85));
    CHECK(envAttackTime(4, 1) == Approx(16));
    CHECK(envDecayTime(4, 1) == Approx(90));
    CHECK(envAttackTime(5, 1) == Approx(1));
    CHECK(envDecayTime(5, 0) == Approx(0.01));
    CHECK(envDecayTime(6, 1) == Approx(20));
    CHECK(envAttackTime(7, 1) == Approx(15));
    CHECK(envDecayTime(8, 0) == Approx(0.005));
    for (int style = 0; style < numStyles; ++style)
    {
        Rig r;
        r.set("a.env2.style", style).pos("a.env2.attack", 0.5).start();
        r.on(60);
        const double expected = envAttackTime(style, 0.5);
        const double t = secondsUntil(r, 5, [&] { return r.voice().env[1].segment == Segment::Decay; });
        CHECK(t == Approx(expected).margin(0.02 * expected + r.dt()));
    }
}

TEST_CASE("AC-E11.2 shape of the attack")
{
    for (int style = 0; style < numStyles; ++style)
    {
        Rig r;
        r.set("a.env1.style", style).pos("a.env1.attack", 0.7).start();
        const double time = envAttackTime(style, 0.7), target = envAttackTarget(style);
        r.on(60);
        double worst = 0, middle = -1;
        r.run(time * 0.98,
              [&]
              {
                  const double level = r.voice().env[0].level;
                  worst = std::max(worst, std::abs(level - r.time / time));
                  if (middle < 0 && r.time >= time / 2)
                      middle = level;
              });
        CAPTURE(style);
        if (static_cast<Style>(style) == Style::M12)
            CHECK(worst < 0.01);
        else
            CHECK(middle == Approx(target * (1 - std::sqrt((target - 1) / target))).margin(0.01));
    }
}

TEST_CASE("AC-E11.3 Freerun, DADR and reset")
{
    {
        Rig r;
        r.pos("a.env1.attack", 0.5).pos("a.env1.decay", 0.5).set("a.env1.mode", 1).set("a.env2.sustain", 1);
        r.pos("a.env2.release", 1).start();
        r.on(60);
        r.run(0.02);
        CHECK(r.voice().env[0].segment == Segment::Attack);
        r.off(60);
        r.run(0.01);
        CHECK(r.voice().env[0].segment == Segment::Attack);
        secondsUntil(r, 2, [&] { return r.voice().env[0].segment == Segment::Decay; });
        const double decay = secondsUntil(r, 2, [&] { return r.voice().env[0].segment == Segment::Release; });
        CHECK(decay == Approx(envDecayTime(0, 0.5)).margin(2 * r.dt()));
    }
    {
        Rig r;
        r.pos("a.env1.attack", 0.3).pos("a.env1.decay", 0.5).set("a.env1.mode", 2).start();
        r.on(60);
        secondsUntil(r, 2, [&] { return r.voice().env[0].segment == Segment::Decay; });
        const double decay = secondsUntil(r, 2, [&] { return r.voice().env[0].segment == Segment::Release; });
        CHECK(decay == Approx(envDecayTime(0, 0.5)).margin(2 * r.dt()));
        CHECK(r.voice().keyDown);
    }
    for (const bool reset : { true, false })
    {
        Rig r;
        r.set("a.env1.reset", reset).set("a.env1.sustain", 0.8).pos("a.env1.attack", 0.8).set("a.voice.count", 1).start();
        r.on(60);
        r.run(2);
        const double before = r.voice().env[0].level;
        r.on(62);
        r.step();
        if (reset)
            CHECK(r.voice().env[0].level < 0.01);
        else
            CHECK(r.voice().env[0].level == Approx(before).margin(0.01));
    }
}

TEST_CASE("AC-E11.4 triggers: Single, Multi and LFO")
{
    for (const int trigger : { 0, 1 })
    {
        Rig r;
        r.set("a.voice.mono", 1).set("a.env1.trig", trigger).set("a.env1.sustain", 0.2).pos("a.env1.decay", 0.3).start();
        r.on(60);
        r.run(0.5);
        r.on(64);
        r.step();
        CHECK((r.voice().env[0].segment == Segment::Attack || r.voice().env[0].level > 0.5) == (trigger == 1));
    }
    Rig r;
    r.set("a.env1.trig", 2).set("a.env1.sustain", 0).pos("a.env1.decay", 0.1).pos("a.env2.release", 0.9);
    r.pos("a.lfo1.rate", 0.75).start();
    r.on(60);
    int starts = 0, wraps = 0;
    double last = 1;
    const auto count = [&]
    {
        const double level = r.voice().env[0].level;
        starts += level > 0.3 && last <= 0.3 ? 1 : 0;
        last = level;
        wraps += r.layer().layerLfo[0].wrapped ? 1 : 0;
    };
    r.run(1.0, count);
    CHECK(wraps >= 5);
    CHECK(std::abs(starts - wraps) <= 1);
    r.off(60);
    starts = wraps = 0;
    r.run(1.0, count);
    CHECK(wraps >= 5);
    CHECK(starts == 0);
}

TEST_CASE("AC-E11.5 output range, key follow and delay")
{
    {
        Rig r;
        r.set("a.env1.init", 0.3).set("a.env1.amp", 0.8).set("a.env1.sustain", 1).pos("a.env1.attack", 0.5);
        r.pos("a.env1.release", 0.3).pos("a.env2.release", 0.9).start();
        r.on(60);
        r.step();
        double low = r.source(SrcEnv1), high = low;
        CHECK(low == Approx(-0.24).margin(0.02));
        r.run(1, [&] { high = std::max(high, r.source(SrcEnv1)); });
        CHECK(high == Approx(0.8).margin(0.001));
        r.off(60);
        r.run(1);
        CHECK(r.source(SrcEnv1) == Approx(-0.24).margin(0.001));
    }
    for (const double follow : { 0.0, 1.0 })
    {
        Rig r;
        r.set("a.env1.keyFollow", follow).pos("a.env1.attack", 0.6).start();
        r.on(96);
        const double t = secondsUntil(r, 5, [&] { return r.voice().env[0].segment == Segment::Decay; });
        CHECK(t == Approx(envAttackTime(0, 0.6) * (follow > 0 ? 0.5 : 1)).margin(2 * r.dt()));
    }
    Rig r;
    r.set("a.env1.delay", 0.5).start();
    r.on(60);
    const double t = secondsUntil(r, 5, [&] { return r.voice().env[0].level > 0.01; });
    CHECK(t == Approx(0.5).margin(2 * r.dt()));
}

TEST_CASE("AC-E11.6 a style change keeps the level and uses the new times")
{
    Rig r;
    r.pos("a.env1.decay", 0.7).set("a.env1.sustain", 0).start();
    r.on(60);
    r.run(0.05);
    const double before = r.voice().env[0].level;
    r.set("a.env1.style", static_cast<double>(Style::CS));
    r.step();
    const double tau = envDecayTime(static_cast<int>(Style::CS), 0.7) / 5;
    CHECK(r.voice().env[0].level == Approx(before * std::exp(-r.dt() / tau)).epsilon(0.001));
    const double from = r.voice().env[0].level;
    const double t = secondsUntil(r, 10, [&] { return r.voice().env[0].level < from * std::exp(-1.0); });
    CHECK(t == Approx(tau).margin(0.02 * tau + r.dt()));
}

TEST_CASE("AC-E11.7 the longest times of M12 and OB and the limit of modulated times")
{
    // Position 1 of the attack and the release, measured on the voice and on the sound
    struct Longest
    {
        Style style;
        double attack, release;
    };
    for (const auto& row : { Longest { Style::M12, 16, 90 }, Longest { Style::OB, 25, 85 } })
    {
        CAPTURE(styleLabels()[static_cast<size_t>(row.style)]);
        const double tau = row.release / 5;
        Rig r;
        r.set("a.env2.style", static_cast<double>(row.style)).pos("a.env2.attack", 1).pos("a.env2.release", 1);
        r.set("a.flt.envAmt", 0).start();
        r.on(60);
        CHECK(secondsUntil(r, 40, [&] { return r.voice().env[1].segment == Segment::Decay; }) == Approx(row.attack).epsilon(0.02));
        const auto loudness = [&]
        {
            r.clearAudio();
            r.run(0.5);
            return rms(r.left);
        };
        const double full = loudness();
        r.off(60);
        r.run(tau - 0.25);
        CHECK(loudness() / full == Approx(std::exp(-1.0)).epsilon(0.02));
        r.run(4 * tau - 0.5);
        CHECK(loudness() / full == Approx(std::exp(-5.0)).epsilon(0.02)); // -43 dB
        r.clearAudio();
        const double rest = secondsUntil(r, 60, [&] { return !r.voice().active; });
        CHECK(row.release + 0.25 + rest == Approx(tau * std::log(2000.0)).epsilon(0.02));
        r.run(0.01);
        r.clearAudio();
        r.run(0.1);
        CHECK(peak(r.left) == 0);
    }

    // Position 0 of OB, at the resolution of the control step
    {
        Rig r;
        r.set("a.env2.style", static_cast<double>(Style::OB)).pos("a.env2.attack", 0).pos("a.env2.release", 0).start();
        r.on(60);
        const auto& e = r.voice().env[1];
        CHECK(secondsUntil(r, 1, [&] { return e.segment == Segment::Decay; }) == Approx(0.0017).margin(r.dt()));
        r.run(0.1);
        r.off(60);
        const double from = e.level;
        CHECK(secondsUntil(r, 1, [&] { return e.level <= from * std::exp(-1.0); }) == Approx(0.0012).margin(r.dt()));
    }

    // The matrix asks for 16 times the longest time.
    struct Row
    {
        Style style;
        double attack, release;
    };
    for (const auto& row : { Row { Style::M12, 60, 180 }, Row { Style::OB, 60, 170 }, Row { Style::J8, 60, 60 },
                             Row { Style::P5, 60, 60 } })
    {
        CAPTURE(styleLabels()[static_cast<size_t>(row.style)]);
        for (const bool attack : { true, false })
        {
            Rig r;
            r.set("a.env1.style", static_cast<double>(row.style)).pos("a.env1.attack", attack ? 1 : 0).pos("a.env1.release", 1);
            r.set("a.env1.sustain", 1).set("a.mx01.src", SrcVelocity).set("a.mx01.dst", DstEnv1Delay + (attack ? 1 : 3));
            r.set("a.mx01.amt", 1).pos("a.env2.release", 1).start();
            r.on(60);
            const auto& e = r.voice().env[0];
            if (attack)
            {
                const double target = envAttackTarget(static_cast<int>(row.style));
                r.run(row.attack / 4);
                CHECK(e.level == Approx(target > 0 ? target * (1 - std::pow((target - 1) / target, 0.25)) : 0.25).epsilon(0.02));
                continue;
            }
            r.run(0.1);
            r.off(60);
            r.run(4);
            CHECK(e.level == Approx(std::exp(-5 * 4 / row.release)).epsilon(0.005));
        }
    }
}

// ================================ LFOs ================================

/** Table of R-E12; the silent part and the fade-in are fractions of the delay time, the fade-in of P6 takes 0.15 s. */
struct LfoRange
{
    double low, high, delay, silent = 0.25, fade = 0.75;
    double silence(double td) const { return silent * td; }
    double fadeIn(double td) const { return fade > 0 ? fade * td : std::min(0.15, td); }
};
static constexpr LfoRange lfoTable[numStyles] = { { 0.03362, 30, 4, 1, 1 }, { 0.3, 20, 2, 1, 0.5 }, { 0.04, 20, 5 },
                                                  { 0.1, 20, 5 },           { 1.0 / 30, 25, 5 },    { 0.2, 200, 5 },
                                                  { 0.1, 100, 5 },          { 0.033, 50, 8, 1, 0 }, { 0.1, 200, 5 } };

/** Top of the sawtooths and the square that start at 0 (P5, OB, MM); 0: they swing between -1 and +1. */
static constexpr double highestOfRising[numStyles] = { 0, 0, 2, 1, 0, 0, 2, 0, 0 };

TEST_CASE("AC-E12.1 rate and delay of every LFO style")
{
    for (int style = 0; style < numStyles; ++style)
    {
        CAPTURE(styleLabels()[static_cast<size_t>(style)]);
        const auto& row = lfoTable[style];
        CHECK(lfoDelaySeconds(style, 1) == Approx(row.delay));
        for (const double x : { 0.0, 0.5, 1.0 })
        {
            const double ideal = row.low * std::pow(row.high / row.low, x);
            Rig r;
            r.set("a.lfo1.style", style).pos("a.lfo1.rate", x).pos("a.flt.lfoDepth", 0.5).start();
            r.step();
            const double from = r.layer().layerLfo[0].phase;
            const double begin = r.time;
            int wraps = 0;
            r.run(std::max(0.5, 0.2 / ideal), [&] { wraps += r.layer().layerLfo[0].wrapped ? 1 : 0; });
            const double f = (wraps + r.layer().layerLfo[0].phase - from) / (r.time - begin);
            CHECK(f == Approx(ideal).epsilon(0.01));
        }
        Rig r;
        r.set("a.lfo1.style", style).pos("a.lfo1.delay", 0.5).pos("a.flt.lfoDepth", 0.5).start();
        CHECK(r.layer().layerLfo[0].gain == 1);
        r.on(60);
        const double td = row.delay * 0.25;
        r.run(1.1 * (row.silence(td) + row.fadeIn(td)),
              [&]
              {
                  const double ideal = std::clamp((r.time - row.silence(td)) / row.fadeIn(td), 0.0, 1.0);
                  if (std::abs(r.layer().layerLfo[0].gain - ideal) > 0.005)
                      FAIL_CHECK("gain " << r.layer().layerLfo[0].gain << " instead of " << ideal);
              });
    }
}

TEST_CASE("AC-E12.2 waveforms, random values, sampling and lag")
{
    for (int style = 0; style < numStyles; ++style)
        for (int wave = 0; wave < 5; ++wave)
        {
            const double highest = wave < 2 ? 0 : highestOfRising[style];
            Rig r;
            r.set("a.lfo1.style", style).set("a.lfo1.wave", wave).pos("a.flt.lfoDepth", 0.5);
            r.pos("a.lfo1.rate", lfoRatePosition(style, 2)).start();
            r.run(2,
                  [&]
                  {
                      const auto& l = r.layer().layerLfo[0];
                      const double p = l.phase;
                      const double ideal[5] = { p < 0.25 ? 4 * p : (p < 0.75 ? 2 - 4 * p : 4 * p - 4),
                                                std::sin(2 * std::numbers::pi * p), 2 * p - 1, 1 - 2 * p,
                                                p < 0.5 ? 1.0 : -1.0 };
                      const double expected = highest > 0 ? highest * (ideal[wave] + 1) / 2 : ideal[wave];
                      // A jump is spread over the control step on each side of it.
                      const double cycles = 2 * r.dt() * (1 + 1e-6);
                      const auto isNear = [&](double at) { return std::abs(p - at - std::round(p - at)) < cycles; };
                      const bool jumps = wave >= 2 && (isNear(0) || (wave == 4 && isNear(0.5)));
                      const double top = highest > 0 ? highest : 1, bottom = highest > 0 ? 0 : -1;
                      if (jumps ? l.wave < bottom || l.wave > top : std::abs(l.wave - expected) > 0.02)
                          FAIL_CHECK("style " << style << " wave " << wave << " at " << p);
                  });
        }
    {
        Rig r;
        r.set("a.lfo1.wave", 5).pos("a.flt.lfoDepth", 0.5).start();
        double last = r.layer().layerLfo[0].held;
        int changes = 0;
        r.run(3,
              [&]
              {
                  const auto& l = r.layer().layerLfo[0];
                  if (l.wave != last)
                  {
                      ++changes;
                      CHECK(l.wrapped);
                  }
                  last = l.wave;
              });
        CHECK(changes > 5);
    }
    {
        Rig r;
        r.set("a.lfo1.wave", 7).set("a.lfo1.sampleSrc", SrcWheel).pos("a.flt.lfoDepth", 0.5).start();
        r.on(60);
        r.cc(1, 100);
        r.run(0.5);
        CHECK(r.source(SrcLfo1) == Approx(100 / 127.0));
    }
    Rig r;
    r.set("a.lfo1.wave", 4).set("a.lfo1.lag", 1).pos("a.lfo1.rate", 0.5).pos("a.flt.lfoDepth", 0.5).start();
    const double f = lfoRateHz(0, 0.5);
    r.run(1.0 / f);
    secondsUntil(r, 3 / f, [&] { return r.layer().layerLfo[0].wrapped; });
    const double from = r.layer().layerLfo[0].wave;
    const double t = secondsUntil(r, 1 / f, [&] { return 1 - r.layer().layerLfo[0].wave < (1 - from) * std::exp(-1.0); });
    CHECK(t == Approx(0.1 / f).epsilon(0.1));
}

TEST_CASE("AC-E12.8 fast LFOs are in tune and alias little")
{
    constexpr int ps = static_cast<int>(Style::PS);
    for (const double fs : { 44100.0, 48000.0 })
        for (const double rate : { 97.3, 143.9, 191.3, 199.3, 200.0 })
            for (int wave = 0; wave < 5; ++wave)
            {
                CAPTURE(fs, rate, wave);
                Rig r(fs);
                r.set("a.lfo1.style", ps).set("a.lfo1.wave", wave).pos("a.lfo1.rate", lfoRatePosition(ps, rate));
                r.set("a.osc1.saw", 0).set("a.osc1.sine", 1).set("a.flt.cutoff", 20000).set("a.flt.reso", 0);
                r.pos("a.osc.lfoDepth", 0.4).start(); // 77 cents
                r.on(88);
                r.tap();
                r.run(0.2);
                r.clearAudio();

                // The LFO as the kernel sees it: straight lines from control step to control step
                std::vector<float> lfo;
                const auto& l = r.layer().layerLfo[0];
                const double begin = r.time, phase = l.phase;
                double before = r.source(SrcLfo1);
                int wraps = 0;
                r.run(1.6,
                      [&]
                      {
                          const double now = r.source(SrcLfo1);
                          for (int i = 1; i <= 16; ++i)
                              lfo.push_back(static_cast<float>(before + (now - before) * i / 16.0));
                          before = now;
                          wraps += l.wrapped ? 1 : 0;
                      });
                CHECK((wraps + l.phase - phase) / (r.time - begin) == Approx(rate).epsilon(0.001));
                CHECK(aliasLevel(lfo, rate, fs, 20000, 0) < (wave < 2 ? -40 : -30));

                // The sound: a carrier near note 88 with side lines at whole multiples of the rate
                const auto sound = decimate(r.tap().osc[0], 2);
                const auto lines = spectrum(sound, 1000, 65536);
                const double bin = fs / 65536;
                const auto carrier = static_cast<size_t>(
                    std::max_element(lines.begin(), lines.end()) - lines.begin());
                double worst = 0;
                for (size_t i = 16; static_cast<double>(i) * bin < 20000; ++i)
                {
                    const double steps = (static_cast<double>(i) - static_cast<double>(carrier)) * bin / rate;
                    const double image = (static_cast<double>(i) + static_cast<double>(carrier)) * bin / rate;
                    const double distance = std::min(std::abs(steps - std::round(steps)), std::abs(image - std::round(image)));
                    if (distance * rate / bin > 9)
                        worst = std::max(worst, lines[i]);
                }
                CHECK(decibels(worst / lines[carrier]) < -60);
            }
}

TEST_CASE("AC-E12.9 pulse-width modulation at the speeds of the CS-80")
{
    for (const auto& [x, hz] : { std::pair { 0.5, 6.32 }, { 1.0, 200.0 } })
    {
        CAPTURE(x);
        Rig r;
        r.set("a.lfo2.style", static_cast<double>(Style::CS)).set("a.lfo2.wave", 1).pos("a.lfo2.rate", x);
        r.set("a.osc1.saw", 0).set("a.osc1.pulse", 1).set("a.osc1.pw", 0.3).set("a.osc1.fine", 1200 * std::log2(1000 / 440.0) - 1400);
        r.set("a.osc1.pwmSrc", 2).set("a.osc1.pwmDepth", 0.2).set("a.flt.cutoff", 20000).start();
        r.on(83);
        r.run(3.2);
        const size_t size = 131072;
        const auto lines = spectrum(r.left, 9600, size);
        const double bin = r.fs / static_cast<double>(size);
        const auto carrier = static_cast<size_t>(std::lround(1000 / bin));
        CHECK(lines[carrier] > 0.01);
        size_t side = carrier + 6; // beyond the window's own width
        for (size_t i = side; static_cast<double>(i) * bin < 1500; ++i)
            if (lines[i] > lines[side])
                side = i;
        CHECK(decibels(lines[side] / lines[carrier]) > -30);
        CHECK(std::abs(static_cast<double>(side - carrier) * bin - hz) < std::max(0.01 * hz, bin));
    }
}

TEST_CASE("AC-E12.3 scope and retrigger")
{
    const auto phases = [](int scope, int retrigger)
    {
        Rig r;
        r.set("a.lfo1.scope", scope).set("a.lfo1.retrig", retrigger).set("a.lfo1.phase", 0.25);
        r.pos("a.flt.lfoDepth", 0.5).pos("a.lfo1.rate", 0.7).start();
        r.run(0.03);
        r.on(60);
        r.step();
        const auto phase = [&](int v)
        { return scope == 1 ? r.layer().layerLfo[0].phase : r.voice(v).lfo[0].phase; };
        const double atStart = phase(0);
        r.run(0.1 - r.dt());
        r.on(64);
        r.step();
        return std::array<double, 3> { atStart, phase(0), phase(1) };
    };
    const double dt = 16.0 / 48000;
    const double advance = 0.1 * lfoRateHz(0, 0.7), small = 1.01 * dt * lfoRateHz(0, 0.7);
    // Layer scope: one phase for both voices
    auto p = phases(1, 0);
    CHECK(p[0] == Approx((0.03 + dt) * lfoRateHz(0, 0.7)).margin(small));
    CHECK(p[1] == p[2]);
    p = phases(1, 1);
    CHECK(p[0] == Approx(0.25).margin(small));
    CHECK(p[1] == Approx(0.25 + advance).margin(small));
    p = phases(1, 2);
    CHECK(p[1] == Approx(0.25).margin(small));
    // Voice scope
    p = phases(0, 0);
    CHECK(p[2] - p[1] == Approx(1 / 16.0 - advance).margin(small)); // voice 1 was free while voice 0 ran
    p = phases(0, 1);
    CHECK(p[0] == Approx(0.25).margin(small));
    CHECK(p[1] == Approx(0.25 + advance).margin(small));
    CHECK(p[2] == Approx(0.25).margin(small));
    p = phases(0, 2);
    CHECK(p[1] == Approx(0.25 + advance).margin(small));
    CHECK(p[2] == Approx(0.25).margin(small));
}

TEST_CASE("AC-E12.4 synced LFOs")
{
    for (int style = 0; style < numStyles; ++style)
    {
        Rig r;
        r.set("a.lfo1.style", style).set("a.lfo1.sync", 1).set("a.lfo1.div", 8).pos("a.flt.lfoDepth", 0.5).start();
        r.run(0.4);
        CHECK(r.layer().layerLfo[0].phase == Approx(0.8).margin(0.001));
    }
    {
        Rig r;
        r.set("a.lfo1.sync", 1).set("a.lfo1.div", 8).pos("a.flt.lfoDepth", 0.5).start();
        r.transport = { .hasTempo = true, .bpm = 100, .playing = true, .ppq = 3.37 };
        r.run(2.0,
              [&]
              {
                  const double ideal = r.transport.ppq - std::floor(r.transport.ppq);
                  double error = r.layer().layerLfo[0].phase - ideal;
                  error -= std::round(error);
                  if (std::abs(error) > 1e-6)
                      FAIL_CHECK("phase off by " << error);
              });
    }
    Rig r;
    r.set("a.lfo1.sync", 1).set("a.lfo1.div", 8).set("a.lfo1.retrig", 2).set("a.lfo1.phase", 0.5);
    r.pos("a.flt.lfoDepth", 0.5).start();
    r.transport = { .hasTempo = true, .bpm = 120, .playing = true, .ppq = 1.2 };
    for (const int key : { 60, 62 })
    {
        r.on(key);
        r.step();
        CHECK(r.layer().layerLfo[0].phase == Approx(0.5).margin(2 * r.dt() + 1e-9));
        r.run(0.1);
        CHECK(r.layer().layerLfo[0].phase == Approx(0.7).margin(0.001));
    }
}

TEST_CASE("AC-E12.5 vibrato from the wheel rises linearly")
{
    Rig r;
    r.pos("a.vib.wheel", std::cbrt(100.0 / 1200)).set("a.vib.rise", 1).set("a.vib.wave", 2).set("a.vib.rate", 20);
    r.set("a.osc2.level", 1).set("a.osc2.lfoSw", 0).start();
    r.on(60);
    r.run(0.2);
    r.cc(1, 127);
    const double begin = r.time;
    r.run(1.5,
          [&]
          {
              const double depth = std::abs(cents(r.voice().frequency[0], r.voice().frequency[1]));
              const double ideal = 100 * std::min(1.0, (r.time - begin) / 1.0);
              if (std::abs(depth - ideal) > 0.5)
                  FAIL_CHECK("depth " << depth << " instead of " << ideal);
          });
    CHECK(cents(r.voice().frequency[1], 440 * std::exp2(-9 / 12.0)) == Approx(0).margin(0.01));
}

TEST_CASE("AC-E12.6 the longest LFO delay is heard as silence and fade-in")
{
    for (int style = 0; style < numStyles; ++style)
    {
        CAPTURE(styleLabels()[static_cast<size_t>(style)]);
        const auto& row = lfoTable[style];
        const double silence = row.silence(row.delay), fade = row.fadeIn(row.delay);
        Rig r;
        r.set("a.lfo1.style", style).pos("a.lfo1.delay", 1).pos("a.lfo1.rate", lfoRatePosition(style, 10));
        r.set("a.lfo1.wave", 4).pos("a.amp.lfoDepth", 1).set("a.amp.envMode", 1).start();
        r.on(96);
        r.run(silence + fade + 0.5);
        // The square swings the level between (1 - g)/2 and (1 + g)/2, so the contrast within one cycle is g.
        const auto block = static_cast<size_t>(0.01 * r.fs);
        std::vector<double> level;
        for (size_t at = 0; at + block <= r.left.size(); at += block)
            level.push_back(rms(r.left, at, at + block));
        double begins = -1, full = -1;
        for (size_t i = 5; i + 10 <= level.size(); ++i) // the first blocks hold the attack of the gate
        {
            const auto first = level.begin() + static_cast<std::ptrdiff_t>(i);
            const auto [low, high] = std::minmax_element(first, first + 10);
            const double g = (*high - *low) / (*high + *low);
            const double time = 0.01 * static_cast<double>(i + 5);
            if (begins < 0 && g > 0.03)
                begins = time;
            if (full < 0 && g > 0.97)
                full = time;
        }
        CHECK(begins == Approx(silence + 0.03 * fade).margin(0.1));
        CHECK(full == Approx(silence + 0.97 * fade).margin(0.1));
    }
}

TEST_CASE("AC-E12.7 the pitch only goes up with the sawtooths and the square of P5, OB and MM")
{
    const double played = 440 * std::exp2(-9 / 12.0);
    const auto setUp = [](Rig& r, int style, int wave)
    {
        r.set("a.lfo1.style", style).set("a.lfo1.wave", wave).pos("a.lfo1.rate", lfoRatePosition(style, 2));
        r.pos("a.osc.lfoDepth", std::cbrt(100.0 / 1200)).set("a.lfo1.retrig", 2);
    };
    struct Reach
    {
        double low = 1e9, high = -1e9;
    };
    const auto reach = [&](Rig& r, double seconds)
    {
        Reach found;
        r.run(seconds,
              [&]
              {
                  const double c = cents(r.voice().frequency[0], played);
                  found = { std::min(found.low, c), std::max(found.high, c) };
              });
        return found;
    };
    for (int style = 0; style < numStyles; ++style)
        for (int wave = 0; wave < 5; ++wave)
        {
            CAPTURE(style, wave);
            const double top = wave < 2 ? 0 : highestOfRising[style];
            {
                Rig r;
                setUp(r, style, wave);
                r.start();
                r.on(60);
                r.run(0.01);
                const auto swing = reach(r, 1);
                CHECK(swing.low == Approx(top > 0 ? 0 : -100).margin(3));
                CHECK(swing.high == Approx(top > 0 ? 100 * top : 100).margin(3));
            }
            if (wave == 4) // the oscillator itself, in the two halves of the square
            {
                Rig r;
                setUp(r, style, wave);
                r.start();
                r.on(60);
                r.run(0.05);
                CHECK(cents(r.measureFrequency(0, 0.1), played)
                      == Approx(top > 0 ? 100 * top : 100).margin(1));
                r.run(0.15);
                CHECK(cents(r.measureFrequency(0, 0.1), played) == Approx(top > 0 ? 0 : -100).margin(1));
            }
            if (top == 0)
                continue;
            {
                Rig r;
                setUp(r, style, wave);
                r.set("a.lfo1.amp", 0.5).set("a.lfo1.lag", 1).start();
                r.on(60);
                const auto swing = reach(r, 2);
                CHECK(swing.low >= -0.01);
                CHECK(swing.high <= 50 * top + 0.01);
                CHECK(swing.high > 25 * top);
            }
            {
                Rig r;
                setUp(r, style, wave);
                r.pos("a.lfo1.delay", 1).start();
                r.on(60);
                const auto silent = reach(r, 0.24 * lfoDelaySeconds(style, 1));
                CHECK(std::abs(silent.low) < 0.01);
                CHECK(std::abs(silent.high) < 0.01);
            }
            if (wave == 2)
            {
                Rig r;
                setUp(r, style, wave);
                r.start();
                r.on(60);
                r.run(0.002);
                CHECK(cents(r.voice().frequency[0], played) == Approx(0).margin(2));
            }
        }
}

// ================================ Ramps, tracking, lag ================================

TEST_CASE("AC-E13.1 ramps")
{
    Rig r;
    r.set("a.ramp1.time", 1).set("a.ramp2.time", 1).set("a.ramp2.trig", 0).set("a.voice.mono", 1);
    r.set("a.mx01.src", SrcRamp1).set("a.mx01.dst", DstPan).set("a.mx01.amt", 0.1);
    r.set("a.mx02.src", SrcRamp2).set("a.mx02.dst", DstPan).set("a.mx02.amt", 0.1).start();
    r.on(60);
    r.run(0.5);
    CHECK(r.source(SrcRamp1) == Approx(0.5).margin(0.001));
    r.on(62); // legato
    r.run(0.25);
    CHECK(r.source(SrcRamp1) == Approx(0.25).margin(0.001));
    CHECK(r.source(SrcRamp2) == Approx(0.75).margin(0.001));
    r.run(0.76);
    CHECK(r.source(SrcRamp1) == 1);
    CHECK(r.source(SrcRamp2) == 1);
}

TEST_CASE("AC-E13.2 tracking generators")
{
    const auto track = [](int source, double value)
    {
        Rig r;
        r.set("a.trk1.src", source).set("a.trk1.p1", 0).set("a.trk1.p2", 1).set("a.trk1.p3", 0).set("a.trk1.p4", 1);
        r.set("a.trk1.p5", 0).set("a.mx01.src", SrcTrack1).set("a.mx01.dst", DstPan).set("a.mx01.amt", 0.1).start();
        r.force(source, value);
        r.on(60);
        r.run(0.05);
        return r.source(SrcTrack1);
    };
    for (int i = 0; i <= 16; ++i)
    {
        const double u = i / 16.0;
        const double ideal = 1 - std::abs(1 - std::fmod(4 * u, 2.0));
        CHECK(track(SrcVelocity, u) == Approx(ideal).margin(1e-9));
        CHECK(track(SrcLfo2, 2 * u - 1) == Approx(ideal).margin(1e-9));
        CHECK(track(SrcEnv3, u) == Approx(ideal).margin(1e-9));
    }
    CHECK(track(SrcBend, 0) == Approx(0).margin(1e-9));
    CHECK(track(SrcEnv3, 0.5) == Approx(0).margin(1e-9));

    // The whole range of a sawtooth reaches the generator in every LFO style: directly, lagged and sampled.
    for (int style = 0; style < numStyles; ++style)
        for (int path = 0; path < 3; ++path)
        {
            CAPTURE(style, path);
            Rig r;
            for (int p = 1; p <= 5; ++p)
                r.set("a.trk1.p" + std::to_string(p), (p - 1) / 4.0);
            r.set("a.lfo2.style", style).set("a.lfo2.wave", 2).pos("a.lfo2.rate", lfoRatePosition(style, 1));
            r.set("a.lfo3.style", style).set("a.lfo3.wave", 7).set("a.lfo3.sampleSrc", SrcLfo2).pos("a.lfo3.rate", 1);
            r.set("a.lag.src", SrcLfo2).set("a.lag.rate", 0);
            r.set("a.trk1.src", path == 0 ? SrcLfo2 : (path == 1 ? SrcLag : SrcLfo3));
            r.set("a.mx01.src", SrcTrack1).set("a.mx01.dst", DstPan).set("a.mx01.amt", 0.1).start();
            r.on(60);
            r.run(0.1);
            double worst = 0;
            r.run(0.85, // before the sawtooth falls
                  [&]
                  {
                      // The sample keeps -1 to +1; a rising sawtooth fills the upper half of that.
                      const double phase = r.layer().layerLfo[1].phase;
                      const double ideal =
                          path == 2 && highestOfRising[style] > 0 ? 0.5 + 0.5 * phase : phase;
                      worst = std::max(worst, std::abs(r.source(SrcTrack1) - ideal));
                  });
            CHECK(worst < (path == 2 ? 0.06 : 0.01));
        }
}

TEST_CASE("AC-E13.3 lag modes")
{
    for (const int mode : { 0, 1, 2 })
        for (const int size : { 127, 32 })
        {
            Rig r;
            r.set("a.lag.src", SrcWheel).set("a.lag.mode", mode).set("a.lag.rate", std::log(1000.0) / std::log(30000.0));
            r.set("a.mx01.src", SrcLag).set("a.mx01.dst", DstPan).set("a.mx01.amt", 0.1).start();
            r.on(60);
            r.run(0.1);
            r.cc(1, size);
            r.step();
            const double goal = size / 127.0;
            const double begin = r.time;
            CAPTURE(mode, size);
            if (mode == 1)
            {
                r.run(1.0 / 3);
                CHECK(r.source(SrcLag) / goal == Approx(0.632).margin(0.005));
                continue;
            }
            const double full = mode == 0 ? goal : 1.0;
            r.run(full / 2);
            CHECK(r.source(SrcLag) == Approx(goal / 2).margin(0.005));
            const double t = secondsUntil(r, 3, [&] { return r.source(SrcLag) >= goal; }) + r.time * 0;
            CHECK(r.time - begin == Approx(full).margin(0.003));
            CHECK(t > 0);
        }
}

TEST_CASE("AC-E14.1 the order of the slots does not matter")
{
    std::vector<float> renders[2];
    for (int reversed = 0; reversed < 2; ++reversed)
    {
        Rig r;
        for (int n = 0; n < numSlots; ++n)
        {
            const int slot = reversed ? numSlots - 1 - n : n;
            r.setPosition(lp::mx(slot, lp::SlotSrc), paramInfo(lp::mx(slot, lp::SlotSrc)).positionOfIndex(1 + n));
            r.setPosition(lp::mx(slot, lp::SlotDst), paramInfo(lp::mx(slot, lp::SlotDst)).positionOfIndex(1 + 2 * n));
            r.setPosition(lp::mx(slot, lp::SlotAmt), n % 2 == 0 ? 0.55 : 0.46);
        }
        r.start();
        r.on(60);
        r.on(67);
        r.run(1);
        renders[reversed] = r.left;
    }
    for (size_t i = 0; i < renders[0].size(); ++i)
        renders[0][i] -= renders[1][i];
    CHECK(decibels(peak(renders[0])) < -80);
}

// ================================ Matrix ================================

TEST_CASE("AC-M1.1 every source moves the cutoff over its range")
{
    struct Drive
    {
        int source;
        double low, high;
        std::function<void(Rig&, bool)> to; ///< false: lowest, true: highest value
    };
    const auto controller = [](int number)
    { return [number](Rig& r, bool top) { r.cc(number, top ? 127 : 0); }; };
    const auto envelope = [](int n)
    {
        return [n](Rig& r, bool top)
        {
            const std::string e = "a.env" + std::to_string(n) + ".";
            r.set(e + "init", 1).set(e + "sustain", top ? 1 : 0).pos(e + "decay", 0.1);
        };
    };
    const auto lfo = [](int n)
    {
        return [n](Rig& r, bool top)
        {
            const std::string l = "a.lfo" + std::to_string(n) + ".";
            r.set(l + "wave", 4).pos(l + "rate", 0).set(l + "retrig", 2).set(l + "phase", top ? 0 : 0.6);
            r.run(0.05); // the start phase is a smoothed parameter
        };
    };
    const auto ramp = [](int n)
    { return [n](Rig& r, bool top) { r.set("a.ramp" + std::to_string(n) + ".time", top ? 0.001 : 30); }; };
    const auto track = [](int n)
    {
        return [n](Rig& r, bool top)
        {
            const std::string t = "a.trk" + std::to_string(n) + ".p";
            for (int p = 1; p <= 5; ++p)
                r.set(t + std::to_string(p), top ? 1 : 0);
        };
    };
    const std::vector<Drive> drives {
        { SrcKey, -1, 1, [](Rig& r, bool top) { r.on(top ? 120 : 0); } },
        { SrcLag, -1, 1, [](Rig& r, bool top) { r.set("a.lag.rate", 0); r.on(top ? 120 : 0); } },
        { SrcVelocity, 0, 1, [](Rig& r, bool top) { r.on(60, top ? 127 : 1); } },
        { SrcReleaseVelocity, 0, 1,
          [](Rig& r, bool top)
          {
              r.on(60);
              r.pos("a.env2.release", 1);
              r.step();
              r.off(60, top ? 127 : 0);
          } },
        { SrcPressure, 0, 1, [](Rig& r, bool top) { r.send({ .kind = Event::Kind::ChannelPressure, .a = top ? 127 : 0 }); } },
        { SrcTrack1, 0, 1, track(1) },
        { SrcTrack2, 0, 1, track(2) },
        { SrcTrack3, 0, 1, track(3) },
        { SrcRamp1, 0, 1, ramp(1) },
        { SrcRamp2, 0, 1, ramp(2) },
        { SrcRamp3, 0, 1, ramp(3) },
        { SrcRamp4, 0, 1, ramp(4) },
        { SrcEnv1, -1, 1, envelope(1) },
        { SrcEnv2, -1, 1, envelope(2) },
        { SrcEnv3, -1, 1, envelope(3) },
        { SrcEnv4, -1, 1, envelope(4) },
        { SrcEnv5, -1, 1, envelope(5) },
        { SrcLfo1, -1, 1, lfo(1) },
        { SrcLfo2, -1, 1, lfo(2) },
        { SrcLfo3, -1, 1, lfo(3) },
        { SrcLfo4, -1, 1, lfo(4) },
        { SrcLfo5, -1, 1, lfo(5) },
        { SrcVibrato, -1, 1,
          [](Rig& r, bool top)
          {
              r.set("a.vib.wave", 2).set("a.vib.rate", 0.1);
              r.run(top ? 1 : 6);
          } },
        { SrcBend, -1, 1, [](Rig& r, bool top) { r.bend(top ? 16383 : 0); } },
        { SrcWheel, 0, 1, controller(1) },
        { SrcPedal1, 0, 1, controller(4) },
        { SrcPedal2, 0, 1, controller(11) }
    };
    REQUIRE(drives.size() == 27);
    for (const auto& d : drives)
        for (const bool top : { false, true })
        {
            Rig r;
            r.set("a.flt.cutoff", 632).set("a.flt.keyTrack", 0).set("a.mx01.src", d.source).set("a.mx01.dst", DstCutoff);
            r.set("a.mx01.amt", 1).start();
            r.run(0.01);
            d.to(r, top);
            if (r.voice().startOrder == 0 && d.source != SrcKey && d.source != SrcLag && d.source != SrcVelocity)
                r.on(60);
            r.run(0.06);
            double expected = 632 * std::exp2(5 * (top ? d.high : d.low));
            if (d.source == SrcVelocity && !top)
                expected = 632 * std::exp2(5 / 127.0);
            expected = std::clamp(expected, 16.0, 30000.0);
            CAPTURE(sourceLabels()[static_cast<size_t>(d.source)], top, r.voice().fc, expected);
            CHECK(r.voice().fc == Approx(expected).epsilon(0.01));
        }
}

TEST_CASE("AC-M2.1 every destination moves by its full scale")
{
    // Reads the quantity that a destination changes, with and without a slot of +0.5 from Velocity.
    const auto read = [](int destination, double amount) -> double
    {
        Rig r;
        const int env = (destination - DstEnv1Delay) / 5, envField = (destination - DstEnv1Delay) % 5;
        const int lfo = (destination - DstLfo1Rate) / 2, lfoField = (destination - DstLfo1Rate) % 2;
        r.set("a.mx01.src", SrcVelocity).set("a.mx01.dst", destination).set("a.mx01.amt", amount);
        r.set("a.amp.velAmt", 0).set("a.flt.cutoff", 632).set("a.flt.keyTrack", 0).set("a.hpf.mode", 1);
        r.set("a.hpf.cutoff", 500).set("a.voice.count", 1);
        for (const char* o : { "a.osc1.", "a.osc2.", "a.osc3." })
            r.set(std::string(o) + "level", 0.25).set(std::string(o) + "pulse", 1).set(std::string(o) + "feet", 1);
        r.set("a.sub.level", 0.25).set("a.noise.level", 0.25).set("a.xmod.toFlt", 1).set("a.xmod.oscAmt", 0.25);
        r.set("a.flt.reso", 0.25).set("a.lag.src", SrcWheel).set("a.lag.mode", 0).set("a.lag.rate", 0.3);
        r.set("a.mx02.src", SrcLag).set("a.mx02.dst", DstPan).set("a.mx02.amt", 0.0001);
        if (destination >= DstEnv1Delay && destination < DstLfo1Rate)
        {
            const std::string e = "a.env" + std::to_string(env + 1) + ".";
            r.set("a.mx03.src", SrcEnv1 + env).set("a.mx03.dst", DstPan).set("a.mx03.amt", 0.0001);
            r.set(e + "amp", 0.25).set(e + "delay", envField == 0 ? 0.2 : 0).set(e + "sustain", envField == 4 ? 1 : 0);
            r.pos(e + "attack", envField == 1 ? 0.6 : 0).pos(e + "decay", 0.6).pos(e + "release", 0.6);
        }
        if (destination >= DstLfo1Rate)
        {
            const std::string l = "a.lfo" + std::to_string(lfo + 1) + ".";
            r.set("a.mx03.src", SrcLfo1 + lfo).set("a.mx03.dst", DstPan).set("a.mx03.amt", 0.0001);
            r.set(l + "amp", 0.25).set(l + "wave", lfoField == 0 ? 2 : 4).pos(l + "rate", lfoField == 0 ? 0.5 : 0);
        }
        r.start();
        r.on(60);
        if (destination >= DstEnv1Delay && destination < DstLfo1Rate && envField < 4)
        {
            const auto& e = r.voice().env[env];
            if (envField == 0)
                return secondsUntil(r, 5, [&] { return e.segment > Segment::Delay; });
            if (envField == 1)
            {
                r.step();
                return secondsUntil(r, 5, [&] { return e.segment > Segment::Attack; }) + r.dt();
            }
            secondsUntil(r, 1, [&] { return e.segment == Segment::Decay; });
            if (envField == 3)
            {
                r.off(60);
                r.step();
            }
            r.step();
            const double from = e.level;
            r.run(0.02);
            return -0.02 / std::log(e.level / from); // time constant
        }
        r.run(0.1);
        const auto& v = r.voice();
        const auto channel = [&](int c) { return static_cast<double>(v.last[static_cast<size_t>(c)]); };
        if (destination >= DstLfo1Rate)
        {
            auto& l = r.layer().layerLfo[static_cast<size_t>(lfo)];
            if (lfoField == 1)
                return r.source(SrcLfo1 + lfo);
            const double from = l.phase;
            r.run(0.02);
            return (l.phase - from) / 0.02;
        }
        switch (destination)
        {
            case DstPitch:
            case DstOsc1Pitch: return 12 * std::log2(v.frequency[0]);
            case DstOsc2Pitch: return 12 * std::log2(v.frequency[1]);
            case DstOsc3Pitch: return 12 * std::log2(v.frequency[2]);
            case DstOsc1Pw:
            case DstOsc2Pw:
            case DstOsc3Pw: return channel(ChDuty1 + destination - DstOsc1Pw);
            case DstOsc1Level:
            case DstOsc2Level:
            case DstOsc3Level: return channel(ChLevel1 + destination - DstOsc1Level);
            case DstSubLevel: return channel(ChSub);
            case DstNoiseLevel: return channel(ChNoise);
            case DstXmod: return channel(ChXmod);
            case DstHpf: return std::log2(v.fh);
            case DstCutoff: return std::log2(v.fc);
            case DstResonance: return v.resonance;
            case DstAmp: return gainOf(v);
            case DstPan: return std::atan2(channel(ChRight), channel(ChLeft)) * 4 / std::numbers::pi;
            case DstLagRate:
            {
                r.cc(1, 127);
                r.run(0.005);
                return r.source(SrcLag) / 0.005;
            }
            case DstEnv1Delay + 4:
            case DstEnv1Delay + 9:
            case DstEnv1Delay + 14:
            case DstEnv1Delay + 19:
            case DstEnv1Delay + 24: return r.source(SrcEnv1 + env);
            default: FAIL("no reading for " << destination); return 0;
        }
    };
    for (int d = 1; d < numDestinations; ++d)
    {
        const double amount = d == DstPitch || d == DstOsc1Pitch || d == DstOsc2Pitch || d == DstOsc3Pitch ? 0.5 : 0.5;
        const double before = read(d, 0), after = read(d, amount);
        CAPTURE(destinationLabels()[static_cast<size_t>(d)], before, after);
        const bool isTime = d >= DstEnv1Delay && d < DstLfo1Rate && (d - DstEnv1Delay) % 5 < 4;
        if (isTime)
            CHECK(after / before == Approx(4).epsilon(0.02)); // time read in control steps
        else if (d >= DstLfo1Rate && (d - DstLfo1Rate) % 2 == 0)
            CHECK(after / before == Approx(4).epsilon(0.005));
        else if (d <= DstOsc3Pitch)
            CHECK(after - before == Approx(30).epsilon(0.005));
        else if (d <= DstOsc3Pw)
            CHECK(after - before == Approx(0.5 * (oscStyle(0).pwMax - 0.5)).epsilon(0.005));
        else if (d == DstHpf || d == DstCutoff)
            CHECK(after - before == Approx(2.5).epsilon(0.005));
        else if (d == DstResonance)
            CHECK(after - before == Approx(3.6 * 0.5).epsilon(0.005));
        else if (d == DstAmp)
            CHECK(after / before == Approx(1.5).epsilon(0.005));
        else if (d == DstLagRate)
            CHECK(before / after == Approx(std::sqrt(30000)).epsilon(0.02));
        else
            CHECK(after - before == Approx(0.5).epsilon(0.005));
    }
}

TEST_CASE("AC-M3.1 depth laws and their curves")
{
    const double fractions[4] = { 0.5, 0.35355, 0.25, 0.125 };
    struct Depth
    {
        const char *depth, *curve;
        double full;
    };
    const Depth depths[] = { { "a.osc.lfoDepth", "a.osc.lfoCurve", 1200 }, { "a.flt.lfoDepth", "a.flt.lfoCurve", 5 },
                             { "a.amp.lfoDepth", "a.amp.lfoCurve", 1 },    { "a.vib.depth", "a.vib.curve", 1200 },
                             { "a.vib.wheel", "a.vib.curve", 1200 },       { "a.vib.press", "a.vib.curve", 1200 } };
    for (const auto& d : depths)
        for (int curve = 0; curve < 4; ++curve)
            for (const double x : { 0.0, 0.5, 1.0 })
            {
                Rig r;
                r.set("a.vib.wheel", 0).pos(d.depth, x).set("a.flt.cutoff", 632).set("a.flt.keyTrack", 0).start();
                r.set(d.curve, curve);
                r.force(SrcLfo1, std::string(d.depth) == "a.amp.lfoDepth" ? -1 : 1);
                r.force(SrcVibrato, 1);
                r.cc(1, 127);
                r.send({ .kind = Event::Kind::ChannelPressure, .a = 127 });
                r.on(60);
                r.run(0.05);
                const double expected = d.full * (x == 0 ? 0 : (x == 1 ? 1 : fractions[curve]));
                double found = 0;
                if (d.full == 1200)
                    found = cents(r.voice().frequency[0], 440 * std::exp2(-0.75));
                else if (d.full == 5)
                    found = std::log2(r.voice().fc / 632);
                else
                    found = 1 - gainOf(r.voice()) / 0.64;
                CAPTURE(d.depth, curve, x);
                CHECK(found == Approx(expected).epsilon(0.005).margin(1e-4));
                CHECK(r.engine->position(idOf(d.depth)) == x);
            }
}

TEST_CASE("AC-M3.2 sign and curve of a slot, slots add")
{
    Rig r;
    r.set("a.mx01.src", SrcVelocity).set("a.mx01.dst", DstCutoff).set("a.mx01.amt", -0.5).set("a.mx01.curve", 2);
    r.set("a.flt.cutoff", 2000).start();
    r.on(60);
    r.run(0.05);
    CHECK(r.voice().sums[DstCutoff] == Approx(-0.25));
    r.set("a.mx02.src", SrcVelocity).set("a.mx02.dst", DstCutoff).set("a.mx02.amt", 0.4);
    r.run(0.1);
    CHECK(r.voice().sums[DstCutoff] == Approx(0.15));
}

TEST_CASE("AC-M3.3 automation and controllers address the position")
{
    for (int curve = 0; curve < 4; ++curve)
    {
        Rig r;
        r.set("a.osc.lfoCurve", curve);
        r.settings.ccMap[20] = static_cast<std::int16_t>(idOf("a.osc.lfoDepth"));
        r.start();
        r.pos("a.osc.lfoDepth", 0.3);
        r.force(SrcLfo1, 1);
        r.on(60);
        r.run(0.1);
        CHECK(cents(r.voice().frequency[0], 440 * std::exp2(-0.75))
              == Approx(1200 * std::pow(0.3, curveExponent[curve])).epsilon(0.001));
        r.cc(20, 64);
        r.run(0.1);
        CHECK(r.engine->position(idOf("a.osc.lfoDepth")) == Approx(64 / 127.0));
    }
}
