// AC-E1 and AC-E15 to AC-E21: timing, voices, glide, key modes, effects, output, variation, macros.

#include "Rig.h"
#include "Patch.h"
#include "Scenarios.h"

#include <complex>
#include <numeric>
#include <set>

using namespace polysub;
using namespace polysub::test;

namespace
{
int newestVoice(Rig& r, int layer = 0)
{
    const auto& voices = r.layer(layer).voices;
    int best = 0;
    for (int v = 1; v < numVoices; ++v)
        if (voices[static_cast<size_t>(v)].startOrder > voices[static_cast<size_t>(best)].startOrder)
            best = v;
    return best;
}
std::vector<int> soundingNotes(Rig& r, int layer = 0, bool heldOnly = true)
{
    std::vector<int> notes;
    for (const auto& v : r.layer(layer).voices)
        if (v.active && (v.keyDown || !heldOnly))
            notes.push_back(v.note);
    std::sort(notes.begin(), notes.end());
    return notes;
}
using Notes = std::vector<int>;
double secondsOf(Rig& r, const std::function<bool()>& reached)
{
    const double begin = r.time;
    while (!reached() && r.time - begin < 20)
        r.step();
    return r.time - begin;
}
} // namespace

// ================================ Timing ================================

TEST_CASE("AC-E1.1 the block size does not change a sample")
{
    const double fs = 48000;
    const int length = static_cast<int>(sanitized ? 2 * fs : 10 * fs);
    std::vector<Event> all;
    Random random;
    random.seed(77, 0, 0);
    const auto pick = [&](int n) { return static_cast<int>(random.next() % static_cast<unsigned>(n)); };
    for (int at = 100; at < length; at += 200 + pick(1500))
    {
        Event e;
        e.offset = at;
        switch (pick(8))
        {
            case 0:
            case 1:
            case 2: e.kind = Event::Kind::NoteOn; e.a = 36 + pick(48); e.b = 1 + pick(127); break;
            case 3:
            case 4: e.kind = Event::Kind::NoteOff; e.a = 36 + pick(48); e.b = pick(128); break;
            case 5: e.kind = Event::Kind::Controller; e.a = std::array { 1, 74, 71, 64, 93 }[static_cast<size_t>(pick(5))]; e.b = pick(128); break;
            case 6: e.kind = Event::Kind::PitchBend; e.a = pick(16384); break;
            default: e.kind = Event::Kind::Parameter; e.a = pick(numParams); e.value = pick(1000) / 999.0; break;
        }
        all.push_back(e);
    }
    const auto render = [&](int blockSize)
    {
        const auto engine = std::make_unique<Engine>();
        engine->loadPatch(bench::eightVoices().patch);
        engine->prepare(fs, {});
        std::vector<float> l(static_cast<size_t>(length)), r(l.size());
        size_t next = 0;
        std::vector<Event> block;
        for (int at = 0; at < length; at += blockSize)
        {
            const int n = std::min(blockSize, length - at);
            block.clear();
            for (; next < all.size() && all[next].offset < at + n; ++next)
            {
                block.push_back(all[next]);
                block.back().offset -= at;
            }
            engine->process(block.data(), static_cast<int>(block.size()), {}, l.data() + at, r.data() + at, n);
        }
        l.insert(l.end(), r.begin(), r.end());
        return l;
    };
    const auto reference = render(64);
    CHECK(peak(reference) > 0.01);
    CHECK(allFinite(reference));
    for (const int size : { 1, 1000, 8192 })
        CHECK(render(size) == reference);
    CHECK(render(64) == reference); // AC-E1.2
}

TEST_CASE("AC-E1.2 two instances render the same samples")
{
    std::vector<float> renders[2];
    for (auto& out : renders)
    {
        const auto scenario = bench::fullLoad(Style::MM);
        Rig r;
        r.patch = scenario.patch;
        r.start();
        for (const auto& e : scenario.notes)
            r.send(e);
        r.run(1);
        out = r.left;
    }
    CHECK(renders[0] == renders[1]);
}

TEST_CASE("AC-N1.6 the kernels for four and for eight voices sound the same")
{
    if (widestGroup() == 4)
        SKIP("this processor has no AVX2");
    for (int style = 0; style < numStyles; ++style)
        for (const int count : { 1, 5, 16 })
            for (const bool everything : { false, true })
            {
                const auto play = [&](int groupSize)
                {
                    auto r = std::make_unique<Rig>();
                    if (everything)
                        r->patch = bench::fullLoad(static_cast<Style>(style)).patch;
                    else
                        r->patch = recipe(style).sound;
                    r->groupSize = groupSize;
                    r->start();
                    for (int i = 0; i < count; ++i)
                        r->on(36 + 3 * i);
                    r->run(0.25);
                    return r;
                };
                const auto four = play(4), eight = play(8), either = play(0);
                std::vector<float> difference(four->left.size());
                for (size_t i = 0; i < difference.size(); ++i)
                    difference[i] = eight->left[i] - four->left[i];
                CAPTURE(style, count, everything);
                // A single plain voice differs by rounding only. Otherwise the fastest filter of a group decides how many
                // steps the solver takes for all of it, and the groups are not the same.
                const double limit = count == 1 && !everything ? -90 : -60;
                CHECK(decibels(rms(difference) / rms(four->left)) < limit);
                // The engine changes between the two while the number of voices changes.
                for (size_t i = 0; i < difference.size(); ++i)
                    difference[i] = either->left[i] - four->left[i];
                CHECK(decibels(rms(difference) / rms(four->left)) < limit);
            }
}

TEST_CASE("AC-E1.3 latency is the group delay of the decimator and the limiter")
{
    for (const int os : { 2, 4 })
    {
        // An impulse in the middle of the oversampled input comes out at the latency.
        Decimator d;
        std::vector<float> out;
        for (int block = 0; block < 8; ++block)
        {
            std::vector<float> in(static_cast<size_t>(2 * 16 * os)), o(32);
            if (block == 1)
                in[0] = in[1] = 1;
            d.process(in.data(), o.data(), 16, os);
            for (size_t i = 0; i < 16; ++i)
                out.push_back(o[2 * i]);
        }
        const auto at = std::max_element(out.begin(), out.end()) - out.begin();
        Rig r(48000, os);
        r.start();
        CHECK(at - 16 + 48 == r.engine->latency());
        // Symmetric around it
        for (std::ptrdiff_t k = 1; k < 12; ++k)
            CHECK(out[static_cast<size_t>(at - k)] == Approx(out[static_cast<size_t>(at + k)]).margin(1e-6));
    }
    Rig r;
    r.start();
    r.on(60);
    r.run(0.1);
    CHECK(r.engine->numSounding() == 1);
    auto s = r.settings;
    s.oversampling = 4;
    r.engine->setSettings(s);
    CHECK(r.engine->numSounding() == 0);
    CHECK(r.engine->latency() == 19 + 48);
    CHECK(Engine::latency(2, 44100) == 16 + 44);
    CHECK(Engine::latency(2, 192000) == 16 + 192);
}

TEST_CASE("AC-E1.3 the decimator meets its pass band and stop band")
{
    for (const double fs : { 44100.0, 48000.0 })
        for (const int os : { 2, 4 })
        {
            const auto gain = [&](double f)
            {
                std::vector<float> x(static_cast<size_t>(os * 16384));
                for (size_t i = 0; i < x.size(); ++i)
                    x[i] = static_cast<float>(std::sin(2 * std::numbers::pi * f / (os * fs) * static_cast<double>(i)));
                const auto y = decimate(x, os);
                return decibels(rms(y, 1000) * std::sqrt(2.0));
            };
            for (const double f : { 100.0, 1000.0, 9000.0, 15000.0, 18000.0 })
                CHECK(gain(f) == Approx(0).margin(0.1));
            for (double f = fs - 18000; f < os * fs / 2; f += 3137)
                CHECK(gain(f) < -90);
        }
}

TEST_CASE("AC-E1.4 parameters are smoothed with 5 ms")
{
    Rig r;
    r.set("a.flt.cutoff", 200).set("a.flt.keyTrack", 0).start();
    r.on(60);
    r.run(0.1);
    r.set("a.flt.cutoff", 5000);
    const double begin = r.time;
    while (r.voice().fc < 200 + 0.632 * 4800)
        r.step();
    CHECK(r.time - begin == Approx(0.005).margin(0.001));
}

// ================================ Voices ================================

TEST_CASE("AC-E15.1 Rotate, Reset and Reassign")
{
    const auto order = [](int mode, const Notes& notes)
    {
        Rig r;
        r.set("a.voice.count", 4).set("a.voice.assign", mode).pos("a.env2.release", 0).start();
        Notes used;
        for (const int note : notes)
        {
            r.on(note);
            r.run(0.05);
            used.push_back(newestVoice(r));
            r.off(note);
            r.run(0.05);
        }
        return used;
    };
    CHECK(order(0, { 60, 61, 62, 63, 64 }) == Notes { 0, 1, 2, 3, 0 });
    CHECK(order(2, { 60, 61, 62, 63, 64 }) == Notes { 0, 0, 0, 0, 0 });
    CHECK(order(1, { 60, 62, 64, 62, 60, 65 }) == Notes { 0, 1, 2, 1, 0, 3 });
}

TEST_CASE("AC-E15.2 stealing takes the oldest note without a click")
{
    Rig r;
    r.set("a.flt.cutoff", 500).set("a.voice.count", 4).set("a.env2.sustain", 0.5).pos("a.env2.attack", 0.6).start();
    for (const int note : { 60, 64, 67, 71 })
    {
        r.on(note);
        r.run(0.3);
    }
    r.clearAudio();
    const double before = r.voice(0).env[1].level;
    r.on(74);
    r.step();
    CHECK(r.voice(0).note == 74);
    CHECK(r.voice(0).env[1].level == Approx(before).margin(0.01));
    r.run(0.1);
    CHECK(largestStep(r.left) < 0.2);
    CHECK(soundingNotes(r) == Notes { 64, 67, 71, 74 });
}

TEST_CASE("AC-E15.3 damping cuts old releases short")
{
    Rig r;
    r.set("a.voice.damp", 1).pos("a.env2.release", envDecayPosition(0, 5)).start();
    for (const int note : { 48, 52, 55 })
        r.on(note);
    r.run(0.2);
    for (const int note : { 48, 52, 55 })
        r.off(note);
    r.run(0.1);
    CHECK(r.engine->numSounding() == 3);
    r.on(72);
    r.run(0.15);
    CHECK(soundingNotes(r, 0, false) == Notes { 72 });
}

TEST_CASE("AC-E15.4 Solo priorities and legato")
{
    const int expected[3] = { 67, 60, 67 };
    for (int priority = 0; priority < 3; ++priority)
    {
        Rig r;
        r.set("a.voice.mono", 1).set("a.voice.priority", priority).start();
        for (const int key : { 60, 64, 67 })
        {
            r.on(key);
            r.run(0.02);
        }
        CHECK(soundingNotes(r) == Notes { expected[priority] });
        if (priority == 0)
        {
            r.off(67);
            r.run(0.02);
            CHECK(soundingNotes(r) == Notes { 64 });
        }
    }
    for (const int legato : { 0, 1 })
    {
        Rig r;
        r.set("a.voice.mono", 1).set("a.voice.legato", legato).set("a.env1.sustain", 0).pos("a.env1.decay", 0.3).start();
        r.on(64);
        r.on(67);
        r.run(0.5);
        r.off(67);
        double top = 0;
        r.run(0.02, [&] { top = std::max(top, r.voice().env[0].level); });
        CHECK(r.voice().note == 64);
        CHECK((top > 0.5) == (legato == 0));
    }
}

TEST_CASE("AC-E15.5 Unison detune and gain")
{
    Rig r;
    r.set("a.voice.mono", 2).set("a.voice.uniVoices", 4).set("a.voice.uniDetune", 10).start();
    r.on(69);
    r.run(0.05);
    CHECK(r.engine->numSounding() == 4);
    const double offsets[4] = { -10, -10 / 3.0, 10 / 3.0, 10 };
    for (int v = 0; v < 4; ++v)
    {
        CHECK(cents(r.voice(v).frequency[0], 440) == Approx(offsets[v]).margin(0.01));
        CHECK(r.voice(v).unisonGain == Approx(0.5));
    }
    Rig one;
    one.set("a.voice.mono", 2).set("a.voice.uniVoices", 4).set("a.voice.count", 1).start();
    one.on(69);
    one.run(0.05);
    CHECK(one.engine->numSounding() == 1);
    CHECK(cents(one.voice().frequency[0], 440) == Approx(0).margin(1e-6));
    CHECK(one.voice().unisonGain == 1);
}

TEST_CASE("AC-E15.6 chord memory")
{
    Chord chord;
    chord.offsets = { 0, 4, 7 };
    chord.size = 3;
    {
        Rig r;
        r.patch.chords[0] = chord;
        r.set("a.voice.chord", 1).start();
        r.on(60);
        r.run(0.05);
        CHECK(soundingNotes(r) == Notes { 60, 64, 67 });
        r.off(60);
        r.run(0.01);
        CHECK(soundingNotes(r).empty());
        r.on(122); // 122 + 7 is out of range
        r.run(0.01);
        CHECK(soundingNotes(r) == Notes { 122, 126 });
    }
    Rig r;
    r.patch.chords[0] = chord;
    r.set("a.voice.chord", 1).set("a.voice.mono", 2).set("a.voice.uniVoices", 6).start();
    r.on(60);
    r.run(0.05);
    CHECK(soundingNotes(r) == Notes { 60, 60, 64, 64, 67, 67 });
}

TEST_CASE("AC-E15.7 sustain pedal, all notes off, all sound off")
{
    Rig r;
    r.pos("a.env2.release", 0.9).start();
    r.on(60);
    r.run(0.05);
    r.cc(64, 127);
    r.off(60);
    r.on(64);
    r.run(0.05);
    CHECK(soundingNotes(r) == Notes { 60, 64 });
    r.cc(64, 0);
    r.run(0.01);
    CHECK(soundingNotes(r) == Notes { 64 });
    r.cc(64, 127);
    r.run(0.01);
    r.cc(123, 0);
    r.run(0.01);
    CHECK(soundingNotes(r).empty());
    CHECK(r.engine->numSounding() == 2);
    r.cc(120, 0);
    r.step();
    CHECK(r.engine->numSounding() == 0);
}

/** Shared with a long release. */
Rig& shared(Rig& r, int count = 8)
{
    return r.set("a.voice.mono", 3).set("a.voice.count", count).pos("a.env2.release", 0.9);
}
/** Held voices per key, in the order of `keys`. */
std::vector<int> shares(Rig& r, const std::vector<int>& keys, int layer = 0)
{
    std::vector<int> n;
    const auto notes = soundingNotes(r, layer);
    for (const int key : keys)
        n.push_back(static_cast<int>(std::count(notes.begin(), notes.end(), key)));
    return n;
}
using Shares = std::vector<int>;

TEST_CASE("AC-E15.8 Shared deals all voices to the held keys, first come, first served")
{
    const std::vector<int> keys { 60, 52, 67, 57, 71, 48, 64, 55 }; // the oldest is neither lowest nor highest
    {
        Rig r;
        // Without effect: priority, Legato, number of unison voices, chord.
        r.patch.chords[0].offsets = { 0, 4, 7 };
        r.patch.chords[0].size = 3;
        shared(r).set("a.voice.priority", 2).set("a.voice.legato", 1).set("a.voice.uniVoices", 3).set("a.voice.chord", 1).start();
        const Shares expected[8] = { { 8 }, { 4, 4 }, { 3, 3, 2 }, { 2, 2, 2, 2 }, { 2, 2, 2, 1, 1 },
                                     { 2, 2, 1, 1, 1, 1 }, { 2, 1, 1, 1, 1, 1, 1 }, { 1, 1, 1, 1, 1, 1, 1, 1 } };
        for (size_t n = 0; n < 8; ++n)
        {
            r.on(keys[n]);
            r.run(0.02);
            CHECK(shares(r, { keys.begin(), keys.begin() + static_cast<std::ptrdiff_t>(n) + 1 }) == expected[n]);
        }
        // A ninth and a tenth key wait until a voice is free. The ninth comes first.
        r.on(80);
        r.on(40);
        r.run(0.02);
        CHECK(shares(r, keys) == Shares(8, 1));
        CHECK(shares(r, { 80, 40 }) == Shares { 0, 0 });
        r.off(67);
        r.run(0.02);
        CHECK(shares(r, { 67, 80, 40 }) == Shares { 0, 1, 0 });
        r.off(80);
        r.run(0.02);
        CHECK(shares(r, { 80, 40 }) == Shares { 0, 1 });
        for (const int key : keys)
            r.off(key);
        r.run(0.02);
        CHECK(soundingNotes(r) == Notes { 40 }); // one voice: shared again only at the next key press
        r.on(72);
        r.run(0.02);
        CHECK(shares(r, { 40, 72 }) == Shares { 4, 4 });
    }
    {
        Rig r;
        shared(r).start();
        for (const int key : { 60, 64, 67 })
            r.on(key);
        r.run(0.05);
        r.off(60);
        r.run(0.05);
        CHECK(shares(r, { 60, 64, 67 }) == Shares { 0, 3, 2 });
        CHECK(r.engine->numSounding() == 8); // three of them fade
        r.on(72);
        r.run(0.02);
        CHECK(shares(r, { 64, 67, 72 }) == Shares { 3, 3, 2 });
    }
    for (const int count : { 1, 5, 16 })
    {
        Rig r;
        shared(r, count).start();
        r.on(60);
        r.on(64);
        r.run(0.02);
        CHECK(shares(r, { 60, 64 }) == (count == 1 ? Shares { 1, 0 } : Shares { count - count / 2, count / 2 }));
        r.off(60);
        r.run(0.02);
        CHECK(shares(r, { 60, 64 }) == Shares { 0, count == 1 ? 1 : count / 2 });
    }
}

TEST_CASE("AC-E15.8 detune, and envelopes of the held key in Shared")
{
    Rig r;
    shared(r).set("a.voice.uniDetune", 12).set("a.env1.sustain", 0).pos("a.env1.decay", 0.3).start();
    r.on(69);
    r.run(0.5);
    for (int v = 0; v < 8; ++v)
        CHECK(cents(r.voice(v).frequency[0], 440) == Approx(12 * (2.0 * v / 7 - 1)).margin(0.01));
    r.on(57);
    double top[2] {};
    r.run(0.05,
          [&]
          {
              for (int v = 0; v < 8; ++v)
              {
                  double& t = top[r.voice(v).key == 69 ? 0 : 1];
                  t = std::max(t, r.voice(v).env[0].level);
              }
          });
    CHECK(top[0] < 0.1); // keeps sounding without a new start
    CHECK(top[1] > 0.5);
    std::vector<double> offsets[2];
    for (int v = 0; v < 8; ++v)
        offsets[r.voice(v).key == 69 ? 0 : 1].push_back(cents(r.voice(v).frequency[0], r.voice(v).key == 69 ? 440 : 220));
    for (const auto& o : offsets)
    {
        REQUIRE(o.size() == 4);
        for (size_t i = 0; i < 4; ++i)
            CHECK(o[i] == Approx(-12 + 8.0 * static_cast<double>(i)).margin(0.01));
    }
}

TEST_CASE("AC-E15.9 the total level of Shared does not depend on the number of keys")
{
    const std::vector<int> keys { 50, 57, 53, 60, 64, 55, 59, 65 };
    const auto level = [](Rig& r)
    {
        r.run(0.5);
        r.clearAudio();
        r.run(8);
        return decibels(rms(r.left));
    };
    // Free-running oscillators, and the divider, whose voices would be in phase.
    for (const int style : { static_cast<int>(Style::J8), static_cast<int>(Style::PS) })
    {
        CAPTURE(style);
        double lowest = 1000, highest = -1000;
        for (const size_t n : { size_t { 1 }, size_t { 3 }, size_t { 8 } })
        {
            Rig r;
            shared(r).set("a.osc1.style", style).start();
            for (size_t i = 0; i < n; ++i)
                r.on(keys[i]);
            const double now = level(r);
            INFO(n << " keys " << now << " dB");
            lowest = std::min(lowest, now);
            highest = std::max(highest, now);
        }
        CAPTURE(lowest, highest);
        CHECK(highest - lowest < 1.0);
        Rig poly; // as loud as one note in Poly
        poly.set("a.osc1.style", style).start();
        poly.on(57);
        CHECK(level(poly) == Approx(0.5 * (lowest + highest)).margin(1.0));
    }

    // Voices that still release are part of the sum: a new key takes them instead of adding to them.
    Rig r;
    shared(r).pos("a.env2.release", 1).start();
    r.on(50);
    r.on(57);
    const double before = level(r);
    for (int i = 0; i < 6; ++i)
    {
        r.off(i % 2 == 0 ? 50 : 57);
        r.run(0.05);
        r.on(i % 2 == 0 ? 50 : 57);
        CHECK(r.engine->numSounding() == 8);
        r.clearAudio();
        r.run(1);
        CHECK(decibels(rms(r.left)) == Approx(before).margin(2.0));
        CHECK(largestStep(r.left) < 0.2);
    }
}

TEST_CASE("AC-E15.9 all voices of Shared in phase on one key do not clip")
{
    // Three oscillators with sawtooth and pulse, peak in front of the limiter and at the output.
    const auto loudest = [](int mode, const std::vector<int>& keys, double volume)
    {
        Rig r;
        shared(r, 16).set("a.voice.mono", mode).set("a.voice.uniDetune", 0).set("p.volume", volume);
        for (const auto* osc : { "a.osc1.", "a.osc2.", "a.osc3." })
            r.set(osc + std::string("level"), 1).set(osc + std::string("pulse"), 1);
        r.start();
        for (const int key : keys)
            r.on(key);
        r.step();
        for (int v = 0; v < 16; ++v)
            for (const int first : { VoiceDsp::UsPhase1, VoiceDsp::UsHigh1 })
                for (int o = 0; o < 3; ++o)
                    r.voice(v).dsp.u[first + o] = r.voice().dsp.u[first];
        r.run(1);
        CHECK(allFinite(r.left));
        return peak(r.left);
    };
    std::vector<int> chord;
    for (int i = 0; i < 16; ++i)
        chord.push_back(36 + 3 * i);
    const double one = decibels(loudest(3, { 48 }, -24)) + 24, single = decibels(loudest(0, { 48 }, -24)) + 24,
                 poly = decibels(loudest(0, chord, -24)) + 24;
    CAPTURE(one, single, poly);
    CHECK(one == Approx(single + 12).margin(0.5)); // 16 voices at 1/4
    CHECK(one < poly);                             // no louder than a full chord in Poly
    CHECK(loudest(3, { 48 }, 6) < 1.0);
}

TEST_CASE("AC-E15.10 no key of Shared hangs or gets lost")
{
    SECTION("sustain pedal")
    {
        Rig r;
        shared(r, 4).start();
        r.cc(64, 127);
        for (const int key : { 60, 62, 64, 65, 67 })
        {
            r.on(key);
            r.run(0.01);
            r.off(key);
        }
        r.on(72);
        r.run(0.01);
        CHECK(soundingNotes(r) == Notes { 60, 62, 64, 65 });
        r.on(62); // keeps its turn and starts again
        r.run(0.01);
        CHECK(soundingNotes(r) == Notes { 60, 62, 64, 65 });
        r.off(62);
        r.cc(64, 0);
        r.run(0.01);
        CHECK(soundingNotes(r) == Notes { 72 }); // the only key that is down
        r.off(72);
        r.run(0.01);
        CHECK(soundingNotes(r).empty());
    }
    SECTION("number of voices")
    {
        Rig r;
        shared(r).start();
        r.on(60);
        r.on(64);
        r.run(0.05);
        r.set("a.voice.count", 4);
        r.run(0.1);
        CHECK(r.engine->numSounding() == 4);
        r.set("a.voice.count", 12);
        r.run(0.1);
        CHECK(r.engine->numSounding() == 4);
        r.on(67);
        r.run(0.05);
        CHECK(shares(r, { 60, 64, 67 }) == Shares { 4, 4, 4 });
        for (int v = 0; v < 12; ++v)
            CHECK(r.voice(v).unisonGain == Approx(1 / std::sqrt(12.0)));
        r.set("a.voice.count", 2);
        r.run(0.1);
        CHECK(shares(r, { 60, 64, 67 }) == Shares { 2, 0, 0 });
        r.off(60);
        r.run(0.05);
        CHECK(shares(r, { 60, 64, 67 }) == Shares { 0, 1, 1 });
        r.set("a.voice.mono", 0); // every change of the mode releases
        r.run(0.01);
        CHECK(soundingNotes(r).empty());
    }
    SECTION("key modes")
    {
        Rig r;
        shared(r).set("b.voice.mono", 3).set("b.voice.count", 6).set("p.keyMode", 2).set("p.split", 60).start();
        for (const int key : { 72, 48, 76, 52 })
            r.on(key);
        r.run(0.05);
        CHECK(shares(r, { 72, 76, 48 }) == Shares { 4, 4, 0 });
        CHECK(shares(r, { 48, 52, 72 }, 1) == Shares { 3, 3, 0 });
        r.set("p.keyMode", 1);
        r.run(0.05);
        CHECK(r.engine->numSounding() == 0);
        r.on(60);
        r.on(64);
        r.run(0.05);
        CHECK(shares(r, { 60, 64 }) == Shares { 4, 4 });
        CHECK(shares(r, { 60, 64 }, 1) == Shares { 3, 3 });
        r.off(60);
        r.off(64);
        r.run(0.01);
        CHECK(soundingNotes(r).empty());
        CHECK(soundingNotes(r, 1).empty());
    }
    SECTION("arpeggiator")
    {
        for (const int count : { 1, 8 })
            for (const double gate : { 50.0, 100.0 })
            {
                CAPTURE(count, gate);
                Rig r;
                shared(r, count).set("p.arp.on", 1).set("p.arp.sync", 0).set("p.arp.rate", 10).set("p.arp.gate", gate).start();
                for (const int key : { 60, 64, 67 })
                    r.on(key);
                std::vector<int> order;
                r.run(0.99,
                      [&]
                      {
                          const auto notes = soundingNotes(r);
                          if (notes.empty())
                              return;
                          // Every step has all voices.
                          REQUIRE(notes == Notes(static_cast<size_t>(count), notes[0]));
                          if (order.empty() || order.back() != notes[0])
                              order.push_back(notes[0]);
                      });
                CHECK(order == Notes { 60, 64, 67, 60, 64, 67, 60, 64, 67, 60 });
                for (const int key : { 60, 64, 67 })
                    r.off(key);
                r.run(0.2);
                CHECK(soundingNotes(r).empty());
            }
    }
    SECTION("glide")
    {
        Rig r;
        shared(r).set("a.glide.mode", 1).set("a.glide.time", 1).set("a.glide.curve", 2).start();
        r.on(48);
        r.run(0.1);
        r.on(60);
        r.run(0.5);
        for (int v = 0; v < 8; ++v)
            CHECK(r.voice(v).nk == Approx(r.voice(v).key == 48 ? 48.0 : 54.0).margin(0.1));
        r.run(0.6);
        for (int v = 0; v < 8; ++v)
            CHECK(r.voice(v).nk == Approx(r.voice(v).key).margin(1e-6));
    }
    SECTION("random playing")
    {
        Random random;
        random.seed(3, 0, 0);
        Rig r;
        shared(r).start();
        std::set<int> down;
        bool pedal = false;
        for (int i = 0; i < 4000; ++i)
        {
            const int what = static_cast<int>(random.next() % 40), key = 50 + static_cast<int>(random.next() % 20);
            const bool presses = what < 38 && down.count(key) == 0;
            if (what == 39)
                r.set("a.voice.count", 1 + static_cast<int>(random.next() % 16));
            else if (what == 38)
                r.cc(64, (pedal = !pedal) ? 127 : 0);
            else if (presses)
                down.insert(key), r.on(key);
            else
                down.erase(key), r.off(key);
            r.step();
            const auto notes = soundingNotes(r);
            const std::set<int> keys(notes.begin(), notes.end());
            const auto count = static_cast<size_t>(r.layer().value(lp::voiceCount));
            if (presses)
                REQUIRE(notes.size() == count);
            if (pedal)
                continue;
            REQUIRE(std::includes(down.begin(), down.end(), keys.begin(), keys.end()));
            if (presses)
                REQUIRE(keys.size() == std::min(count, down.size()));
        }
        CHECK(allFinite(r.left));
        r.cc(64, 0);
        for (const int key : down)
            r.off(key);
        r.step();
        CHECK(soundingNotes(r).empty());
    }
}

TEST_CASE("R-E15 voice count, key modes and bypass end notes as listed in the edge cases")
{
    Rig r;
    r.set("p.keyMode", 1).pos("a.env2.release", 1).pos("b.env2.release", 1).start();
    for (int i = 0; i < 6; ++i)
        r.on(60 + i);
    r.run(0.05);
    CHECK(r.engine->numSounding() == 12);
    r.set("a.voice.count", 4);
    r.run(0.1); // 20 ms release: five time constants per 20 ms, 7.6 to the threshold
    CHECK(r.layer(0).numSounding() == 4);
    CHECK(r.layer(1).numSounding() == 6);
    r.set("p.keyMode", 2);
    r.run(0.02);
    CHECK(r.engine->numSounding() == 0);
    r.on(60);
    r.run(0.05);
    CHECK(r.engine->numSounding() == 1);
    r.set("a.voice.mono", 1);
    r.run(0.05);
    CHECK(soundingNotes(r).empty());
    std::array<float, 64> l, right;
    r.engine->processBypassed(nullptr, 0, l.data(), right.data(), 64);
    CHECK(r.engine->numSounding() == 0);
    CHECK(l[63] == 0);
}

TEST_CASE("AC-E16.1 glide")
{
    const auto glide = [](int curve, double after)
    {
        Rig r;
        r.set("a.voice.mono", 1).set("a.glide.mode", 1).set("a.glide.time", 1).set("a.glide.curve", curve).start();
        r.on(48);
        r.run(0.1);
        r.off(48);
        r.run(0.01);
        r.on(72);
        r.run(after);
        return (r.voice().nk - 48) / 24;
    };
    CHECK(glide(0, 1.0) == Approx(0.5).margin(0.01));
    CHECK(glide(0, 1.99) < 1);
    CHECK(glide(0, 2.01) == Approx(1).margin(1e-6));
    CHECK(glide(2, 0.99) < 1);
    CHECK(glide(2, 1.01) == Approx(1).margin(1e-6));
    CHECK(glide(1, 1.0) == Approx(0.95).margin(0.02));

    Rig legato;
    legato.set("a.voice.mono", 1).set("a.glide.mode", 2).set("a.glide.time", 1).start();
    legato.on(48);
    legato.run(0.1);
    legato.off(48);
    legato.run(0.01);
    legato.on(60);
    legato.run(0.01);
    CHECK(legato.voice().nk == 60);
    legato.on(72);
    legato.run(0.01);
    CHECK(legato.voice().nk < 62);

    Rig steps;
    steps.set("a.voice.mono", 1).set("a.glide.mode", 1).set("a.glide.time", 1).set("a.glide.curve", 2);
    steps.set("a.glide.gliss", 1).start();
    steps.on(48);
    steps.run(0.1);
    steps.on(72);
    int changes = 0;
    double last = 48;
    steps.run(1.1,
              [&]
              {
                  const double st = 69 + 12 * std::log2(steps.voice().frequency[0] / 440);
                  CHECK(st == Approx(std::round(st)).margin(1e-6));
                  changes += st > last + 0.5 ? 1 : 0;
                  last = std::round(st);
              });
    CHECK(changes == 24);
}

TEST_CASE("AC-E17.1 key modes, channels and balance")
{
    const auto sounding = [](int mode, int key, int channel = 1, int channelB = 0)
    {
        Rig r;
        r.set("p.keyMode", mode).set("p.split", 60).set("b.layer.channel", channelB).start();
        r.on(key, 100, channel);
        r.run(0.02);
        return std::array<int, 2> { r.layer(0).numSounding(), r.layer(1).numSounding() };
    };
    using Two = std::array<int, 2>;
    CHECK(sounding(2, 59) == Two { 0, 1 });
    CHECK(sounding(2, 60) == Two { 1, 0 });
    CHECK(sounding(1, 60) == Two { 1, 1 });
    CHECK(sounding(0, 60) == Two { 1, 0 });
    CHECK(sounding(1, 60, 1, 2) == Two { 1, 0 });
    CHECK(sounding(1, 60, 2, 2) == Two { 1, 1 });
    CHECK(sounding(1, 60, 0, 2) == Two { 1, 1 }); // the on-screen keyboard reaches every layer

    const auto level = [](double balance, bool layerA)
    {
        Rig r;
        r.set("p.keyMode", 1).set("p.balance", balance).set(layerA ? "b.osc1.level" : "a.osc1.level", 0).start();
        r.on(60);
        r.run(0.3);
        return peak(r.left);
    };
    CHECK(level(1, true) == Approx(level(0, true)).epsilon(0.001));
    CHECK(decibels(level(1, false)) < -100); // A itself still has the noise floor of its filter
}

// ================================ Effects ================================

namespace
{
/** Feeds one effect chain with a signal. */
struct Chain
{
    explicit Chain(double sampleRate = 48000) : fs(sampleRate) { effects.prepare(fs); }
    void run(double seconds, const std::function<double()>& f, const std::function<void()>& each = {})
    {
        const auto steps = static_cast<int>(seconds * fs / 16);
        for (int s = 0; s < steps; ++s)
        {
            std::array<float, 32> x;
            bool silent = true;
            for (size_t i = 0; i < 16; ++i)
            {
                x[2 * i] = x[2 * i + 1] = static_cast<float>(f());
                if (onRight)
                    x[2 * i + 1] = static_cast<float>(onRight());
                in.push_back(x[2 * i]);
                silent = silent && x[2 * i] == 0 && x[2 * i + 1] == 0;
            }
            effects.processSource(x.data(), 16, p);
            effects.process(x.data(), 16, p, silent);
            for (size_t i = 0; i < 16; ++i)
            {
                left.push_back(x[2 * i]);
                right.push_back(x[2 * i + 1]);
            }
            if (each)
                each();
        }
    }
    std::function<double()> sine(double f, double amplitude = 0.5)
    {
        auto phase = std::make_shared<double>(0);
        return [phase, f, amplitude, rate = fs]
        {
            *phase += f / rate;
            return amplitude * std::sin(2 * std::numbers::pi * *phase);
        };
    }
    double fs;
    LayerEffects effects;
    EffectParams p;
    std::function<double()> onRight; ///< the right input; none: the same as the left one
    std::vector<float> in, left, right;
};
double silence() { return 0; }
} // namespace

TEST_CASE("AC-E18.1 ring modulator")
{
    Chain c;
    c.p.ringOn = true;
    c.p.ringDepth = 1;
    c.p.ringSpeed = 100;
    c.run(1.5, c.sine(1000));
    const double low = toneLevel(c.left, 900, c.fs, 9600), high = toneLevel(c.left, 1100, c.fs, 9600);
    CHECK(low == Approx(0.25).epsilon(0.02));
    CHECK(high == Approx(0.25).epsilon(0.02));
    CHECK(decibels(toneLevel(c.left, 1000, c.fs, 9600) / low) < -40);

    Rig r;
    r.set("a.ring.on", 1).set("a.ring.envDepth", 2).set("a.ring.attack", 0.1).set("a.ring.speed", 100).start();
    r.on(60);
    double top = 0;
    r.run(0.5, [&] { top = std::max(top, r.layer().effects.ringFrequency); });
    CHECK(top == Approx(400).epsilon(0.01));

    // The bottom of the knob: the sound vanishes twice in every cycle of 5 s.
    Rig slow;
    slow.set("a.osc1.saw", 0).set("a.osc1.sine", 1).set("a.ring.on", 1).set("a.ring.depth", 1).pos("a.ring.speed", 0).start();
    slow.on(84);
    slow.run(9);
    const size_t window = 480;
    std::vector<double> nulls;
    double lowest = 1, at = 0;
    for (size_t i = 48000; i + window <= slow.left.size(); i += window)
    {
        const double level = rms(slow.left, i, i + window);
        if (level < 0.005 && level < lowest)
        {
            lowest = level;
            at = static_cast<double>(i) / slow.fs;
        }
        else if (level >= 0.005 && lowest < 1)
        {
            nulls.push_back(at);
            lowest = 1;
        }
    }
    REQUIRE(nulls.size() >= 3);
    for (size_t i = 1; i < nulls.size(); ++i)
        CHECK(nulls[i] - nulls[i - 1] == Approx(2.5).epsilon(0.01));
}

TEST_CASE("AC-E18.2 resonators")
{
    const auto response = [](double f, double depth, double target, bool fromTop)
    {
        Chain c;
        c.p.resOn = true;
        c.p.resMix = 1;
        c.p.resRate = 0.1;
        c.p.resDepth = depth;
        // Only one resonator near the frequency: the others are far away.
        c.p.resF[0] = target;
        c.p.resF[1] = fromTop ? 60 : 12000;
        c.p.resF[2] = fromTop ? 60 : 12000;
        c.run(0.4, c.sine(f));
        return toneLevel(c.left, f, c.fs, 9600) / 0.5;
    };
    const double top = response(1000, 0, 1000, false);
    double best = 0, at = 0;
    for (double f = 940; f < 1060; f += 5)
        if (const double g = response(f, 0, 1000, false); g > best)
        {
            best = g;
            at = f;
        }
    CHECK(at == Approx(1000).epsilon(0.02));
    CHECK(top == Approx(1.31).epsilon(0.03));
    double from = 1000, to = 1000;
    while (response(from, 0, 1000, false) > top / std::sqrt(2.0))
        from -= 4;
    while (response(to, 0, 1000, false) > top / std::sqrt(2.0))
        to += 4;
    CHECK(to - from == Approx(200).epsilon(0.1));

    // The high-pass in front, seen through three resonators at 60 Hz.
    const auto level = [](double sampleRate, double f, double mix, double resonators)
    {
        Chain c(sampleRate);
        c.p.resOn = true;
        c.p.resMix = mix;
        c.p.resDepth = 0;
        c.p.resF[0] = c.p.resF[1] = c.p.resF[2] = resonators;
        c.run(1.2, c.sine(f));
        return decibels(toneLevel(c.left, f, c.fs, static_cast<size_t>(sampleRate * 0.6)) / 0.5);
    };
    using Complex = std::complex<double>;
    for (double sampleRate : { 44100.0, 48000.0, 192000.0 })
        for (double f : { 20.0, 30.0, 48.0, 100.0, 126.0, 200.0, 400.0 })
        {
            const Complex h(0, f / 47.75), b(0, f / 60);
            const Complex highPass = h * h / (h * h + h / 0.337 + 1.0), bandPass = b / 5.0 / (b * b + b / 5.0 + 1.0);
            INFO(sampleRate << " Hz, tone " << f << " Hz");
            const double expected = decibels(std::abs(highPass * bandPass) * 3 * 1.3145);
            CHECK(level(sampleRate, f, 1, 60) == Approx(expected).margin(0.3));
            // It is in front of the other end of the intensity control too.
            CHECK(level(sampleRate, f, 0, 60) == Approx(decibels(std::abs(highPass))).margin(0.3));
        }

    // Off and on again: no jump, and the filters start empty as they do the first time.
    const auto pass = [](Chain& c)
    {
        const auto start = c.left.size();
        c.p.resOn = true;
        c.run(0.2, c.sine(100));
        c.p.resOn = false;
        c.run(0.1, c.sine(100));
        return std::vector<float>(c.left.begin() + static_cast<std::ptrdiff_t>(start), c.left.end());
    };
    {
        Chain c;
        c.p.resMix = 1;
        c.p.resDepth = 0;
        c.p.resF[0] = c.p.resF[1] = c.p.resF[2] = 100;
        c.run(0.01, c.sine(100)); // resonators off
        const auto first = pass(c), second = pass(c);
        CHECK(std::ranges::equal(first, second));
        CHECK(allFinite(first));
        CHECK(std::equal(first.end() - 4000, first.end(), c.in.end() - 4000)); // off: the input
    }
    for (const double mix : { 0.0, 0.5, 1.0 })
        for (const double f : { 30.0, 100.0 })
        {
            Chain tone;
            tone.p.resMix = mix;
            tone.p.resDepth = 0;
            tone.p.resF[0] = tone.p.resF[1] = tone.p.resF[2] = 100;
            const auto x = tone.sine(f);
            tone.p.resOn = false;
            tone.run(0.1025, x);
            for (int k = 0; k < 8; ++k)
            {
                tone.p.resOn = !tone.p.resOn;
                tone.run(0.0525, x);
            }
            float jump = 0;
            for (size_t i = 1; i < tone.left.size(); ++i)
                jump = std::max(jump, std::abs(tone.left[i] - tone.left[i - 1]));
            // The steepest slope of the tone at the largest gain, and what the crossfade of 5 ms adds at most.
            const double gain = std::max(1.0, 1 - mix + 3 * 1.32 * mix);
            INFO("mix " << mix << ", tone " << f << " Hz");
            CHECK(jump < 0.5 * gain * 2 * std::numbers::pi * f / 48000 + 0.5 * (1 + gain) / (0.005 * 48000));
        }

    Rig r;
    r.set("a.res.on", 1).set("a.res.depth", 1).set("a.res.rate", 1).set("a.res.mix", 1).start();
    r.on(60);
    bool moved = false;
    r.run(1,
          [&]
          {
              const auto& f = r.layer().effects.resonatorFrequency;
              const double one = std::log2(f[0] / 300), two = std::log2(f[1] / 1000), three = std::log2(f[2] / 3000);
              CHECK(one == Approx(-two).margin(1e-5));
              CHECK(one == Approx(three).margin(1e-5));
              moved = moved || one > 0.98;
          });
    CHECK(moved);
}

TEST_CASE("AC-E18.3 rates and delays of the slot effects")
{
    for (const auto& [type, rates] : { std::pair { static_cast<int>(FxCsChorus), std::array { 0.1, 0.4472, 2.0 } },
                                       std::pair { static_cast<int>(FxCsTremolo), std::array { 0.75, 3.660, 1 / 0.056 } },
                                       std::pair { static_cast<int>(FxP6Ensemble), std::array { 0.028, 0.1833, 1.2 } } })
        for (size_t i = 0; i < 3; ++i)
        {
            Rig r;
            r.set("a.fx1.type", type).set("a.fx1.speed", static_cast<double>(i) * 0.5).start();
            r.on(60);
            r.run(0.05);
            CHECK(r.layer().effects.slots[0].currentRate == Approx(rates[i]).epsilon(0.01));
            CHECK(fxRateHz(type, fxRatePosition(type, 1)) == Approx(1));
            if (type != FxP6Ensemble)
                CHECK(fxRateHz(type, fxRatePosition(type, 2)) == Approx(2));
        }

    struct Expected
    {
        double rate, low, high;
    };
    const double fast = 1.5 / 12;
    const Expected table[numFxTypes] = { {},
                                         { 0.513, 3.3 - 1.9, 3.3 + 1.9 },
                                         { 0.863, 3.3 - 1.9, 3.3 + 1.9 },
                                         { 9.5, 3.1, 3.5 },
                                         { std::sqrt(0.2 * 8), 2.9, 4.7 },
                                         { 1.0, 0.2, 1.8 },
                                         { 0.1833, 5 - 1.5 - fast, 5 + 1.5 + fast },
                                         { std::sqrt(0.1 * 2), 2.5 * 0.9, 2.5 * 1.1 },
                                         { std::sqrt(0.75 / 0.056), 2.5 * (1 - 0.54 / 7), 2.5 * (1 + 0.54 / 7) } };
    for (int type = 1; type < numFxTypes; ++type)
        for (int slot = 0; slot < 2; ++slot)
        {
            Chain c;
            c.p.fxType[slot] = type;
            c.p.fxSpeed[slot] = c.p.fxDepth[slot] = 0.5;
            c.p.fxMix[slot] = 1;
            double low = 1e9, high = 0;
            c.run(std::max(1.0, 2.2 / table[type].rate) * (type == FxP6Ensemble ? 3 : (type >= FxCsChorus ? 10 : 1)), c.sine(300),
                  [&]
                  {
                      const auto& s = c.effects.slots[slot];
                      const int lines = type == FxP6Ensemble ? 3 : 1;
                      for (int l = 0; l < lines; ++l)
                      {
                          low = std::min(low, s.currentDelayMs[l]);
                          high = std::max(high, s.currentDelayMs[l]);
                      }
                  });
            CAPTURE(type, slot);
            CHECK(c.effects.slots[slot].currentRate == Approx(table[type].rate).epsilon(0.01));
            CHECK(low == Approx(table[type].low).epsilon(0.02));
            CHECK(high == Approx(table[type].high).epsilon(0.02));
        }

    for (int type = 1; type < numFxTypes; ++type)
    {
        Chain c;
        c.p.fxType[0] = c.p.fxType[1] = type; // the same effect twice, and mix 0
        c.p.fxSpeed[0] = c.p.fxSpeed[1] = c.p.fxDepth[0] = c.p.fxDepth[1] = 0.7;
        c.p.fxMix[0] = c.p.fxMix[1] = 0;
        c.run(0.3, c.sine(440));
        CHECK(c.left == c.in);
        CHECK(c.right == c.in);
        c.p.fxMix[0] = c.p.fxMix[1] = 1;
        c.run(0.3, c.sine(440));
        CHECK(allFinite(c.left));
        CHECK(c.left != c.in);
    }
}

TEST_CASE("AC-E18.4 chorus makes a mono source wide")
{
    for (const int type : { FxOff, FxJ6Chorus1, FxP6Ensemble })
    {
        Rig r;
        r.set("a.fx1.type", type).start();
        r.on(48);
        r.on(55);
        r.run(3);
        if (type == FxOff)
            CHECK(correlation(r.left, r.right) == Approx(1).margin(1e-6));
        else
            CHECK(correlation(r.left, r.right) < 0.9);
    }
}

TEST_CASE("AC-E18.5 delay repeats, feedback and decay")
{
    Chain c;
    c.p.dlyOn = true;
    c.p.dlySeconds = 0.25;
    c.p.dlyFeedback = 0.5;
    c.p.dlyDecay = 0;
    c.p.dlyMix = 1;
    c.run(0.05, c.sine(500));
    c.run(1.3, silence);
    const auto levelAt = [&](const std::vector<float>& x, int k)
    { return rms(x, static_cast<size_t>(k * 12000), static_cast<size_t>(k * 12000 + 2400)); };
    for (int k = 2; k <= 4; ++k)
        CHECK(decibels(levelAt(c.left, k) / levelAt(c.left, k - 1)) == Approx(-6).margin(0.5));
    // The repeat is the burst, 250 ms later.
    double bestValue = -1;
    int best = 0;
    for (int shift = 11990; shift <= 12010; ++shift)
    {
        double sum = 0;
        for (int i = 0; i < 2400; ++i)
            sum += static_cast<double>(c.in[static_cast<size_t>(i)]) * static_cast<double>(c.left[static_cast<size_t>(i + shift)]);
        if (sum > bestValue)
        {
            bestValue = sum;
            best = shift;
        }
    }
    CHECK(std::abs(best - 12000) <= 1);

    Chain d;
    d.p = c.p;
    d.p.dlyDecay = 1;
    Random random;
    random.seed(1, 1, 1);
    d.run(0.05, [&] { return 0.5 * random.u(); });
    d.run(1.3, silence);
    const auto centroid = [&](int k)
    {
        std::vector<float> part(4096);
        for (size_t i = 0; i < 2400; ++i)
            part[i] = d.left[static_cast<size_t>(k * 12000) + i];
        const auto m = spectrum(part, 0, 4096);
        double sum = 0, weighted = 0;
        for (size_t i = 0; i < m.size(); ++i)
        {
            sum += m[i] * m[i];
            weighted += static_cast<double>(i) * m[i] * m[i];
        }
        return weighted / sum;
    };
    for (int k = 2; k <= 4; ++k) // the first repeat has not been through the loop yet
        CHECK(centroid(k) < centroid(k - 1));
}

TEST_CASE("AC-E18.6 synced delay times")
{
    const double feels[3] = { 1, 2.0 / 3, 1.5 };
    for (int note = 0; note < 3; ++note)
        for (int feel = 0; feel < 3; ++feel)
        {
            Rig r;
            r.set("a.dly.on", 1).set("a.dly.sync", 1).set("a.dly.note", note).set("a.dly.feel", feel).start();
            r.transport = { .hasTempo = true, .bpm = 120 };
            r.on(60);
            r.run(0.2);
            const double expected = 0.5 / (1 << note) * feels[feel] * 48000;
            CHECK(std::abs(r.layer().effects.delay.delaySamples() - expected) <= 1);
        }
    Rig r;
    r.set("a.dly.on", 1).set("a.dly.sync", 1).set("a.dly.note", 0).set("a.dly.feel", 2).start();
    r.transport = { .hasTempo = true, .bpm = 30 };
    r.on(60);
    r.run(0.2);
    CHECK(r.layer().effects.delay.delaySamples() == 3 * 48000);
}

TEST_CASE("AC-E18.7 a new delay time does not bend the repeats")
{
    Chain c;
    c.p.dlyOn = true;
    c.p.dlySeconds = 0.25;
    c.p.dlyFeedback = 0.9;
    c.p.dlyDecay = 0;
    c.p.dlyMix = 1;
    c.run(1, c.sine(1000));
    c.run(0.26, silence); // only repeats from here on
    const size_t from = c.left.size();
    c.p.dlySeconds = 0.3;
    int steps = 0;
    c.run(0.2, silence, [&] { steps += c.effects.delay.delaySamples() != 14400 ? 1 : 0; });
    CHECK(steps * 16 / 48000.0 == Approx(0.05).margin(16 / 48000.0 + 1e-9));
    CHECK(std::abs(cents(strongest(c.left, c.fs, from + 480, 8192), 1000)) < 1);
    CHECK(std::abs(cents(strongest(c.left, c.fs, from, 2048), 1000)) < 5);
}

TEST_CASE("AC-E18.8 the effect chains of the nine styles")
{
    // The action itself is tested with the interface (AC-U3); here the table that it uses.
    for (int s = 0; s < numStyles; ++s)
    {
        const auto e = styleEffects(s);
        const auto style = static_cast<Style>(s);
        CHECK_FALSE(e.ring);
        CHECK(e.resonators == (style == Style::PS));
        CHECK(e.fx1 == (style == Style::J6 ? FxJ6Chorus1 : (style == Style::P6 ? FxP6Ensemble : (style == Style::CS ? FxCsChorus : FxOff))));
        CHECK(e.fx2 == FxOff);
        CHECK_FALSE(e.delay);
    }
}

TEST_CASE("AC-E18.9 filters of the slot effects")
{
    // The low-passes on the Juno-60 chorus board: two four-pole filters and one pole.
    const auto section = [](double f, double feedback, double ground)
    {
        const double cutoff = 1 / (2 * std::numbers::pi * 22e3 * std::sqrt(feedback * ground)),
                     r = f * f / cutoff / cutoff;
        return -10 * std::log10((1 - r) * (1 - r) + 4 * r * ground / feedback);
    };
    const auto original = [&](double f)
    {
        const double r = f * 2 * std::numbers::pi * 10e3 * 2.2e-9;
        return 2 * (section(f, 820e-12, 680e-12) + section(f, 1.8e-9, 270e-12)) - 10 * std::log10(1 + r * r);
    };
    // What the effect adds to the left side of a sine, sweep included.
    const auto wet = [](double rate, int type, double f, double depth)
    {
        Chain c(rate);
        c.p.fxType[0] = type;
        c.p.fxSpeed[0] = 0.5;
        c.p.fxDepth[0] = depth;
        c.run(2.5, c.sine(f));
        for (size_t i = 0; i < c.left.size(); ++i)
            c.left[i] -= c.in[i];
        return c.left;
    };
    const auto level = [&](double rate, int type, double f)
    {
        // From 0.1 s on, whole sweeps of Chorus I and II.
        const double seconds = type == FxJ6Chorus1 ? 1 / 0.513 : 2 / 0.863;
        return decibels(rms(wet(rate, type, f, 0.5), static_cast<size_t>(0.1 * rate),
                            static_cast<size_t>((0.1 + seconds) * rate)) /
                        (0.5 / std::numbers::sqrt2));
    };
    const double gain = decibels(1.12);
    for (const double rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (const int type : { FxJ6Chorus1, FxJ6Chorus2, FxJ6Chorus12 })
        {
            for (const double f :
                 { 1000.0, 3000.0, 5000.0, 7000.0, 8000.0, 10000.0, 12000.0, 14000.0, 15000.0 })
            {
                CAPTURE(rate, type, f);
                CHECK(level(rate, type, f) - gain == Approx(original(f)).margin(2));
            }
            CAPTURE(rate, type);
            CHECK(level(rate, type, 10000) - gain == Approx(-11).margin(2));
            CHECK(level(rate, type, 15000) - gain == Approx(-36).margin(2));
        }

    // While the delay changes at a constant speed v, the interpolation puts images at multiples of v·fs
    // around the tone. From 0.35 to 0.8 s the triangle of Chorus II falls.
    const double v = 4 * 3.8e-3 * 0.863;
    for (const double rate : { 44100.0, 48000.0 })
        for (const double f : { 3000.0, 6000.0, 10000.0, 14000.0, 17000.0, 20000.0 })
        {
            const auto x = wet(rate, FxJ6Chorus2, f, 1);
            for (const int image : { -3, -2, -1, 1, 2, 3 })
            {
                CAPTURE(rate, f, image);
                const double at = f * (1 + v) + image * v * rate;
                if (at > 0 && at < rate / 2)
                    CHECK(decibels(toneLevel(x, at, rate, static_cast<size_t>(0.35 * rate),
                                             static_cast<size_t>(0.8 * rate)) /
                                   0.5) < -33);
            }
        }

    CHECK(level(96000, FxP6Chorus, 9000) - decibels(0.5) == Approx(-3).margin(0.2));
}

TEST_CASE("AC-E18.11 P6 Ensemble: three delayed lines, no dry signal")
{
    const auto ensemble = [](double depth, double rate = 48000)
    {
        Chain c(rate);
        c.p.fxType[0] = FxP6Ensemble;
        c.p.fxSpeed[0] = 0.5;
        c.p.fxDepth[0] = depth;
        c.p.fxMix[0] = 1;
        return c;
    };
    // One click every `period` samples from the second one on; the first period lets the effect fade in.
    const auto clicks = [](int period) { return [period, i = 0]() mutable { return i++ % period == 0 && i > period; }; };

    // 0.3 s apart the lines have moved on. Their clicks are about 0.1 ms wide.
    int apart = 0;
    for (const double mix : { 1.0, 0.5 })
    {
        auto c = ensemble(1);
        c.p.fxMix[0] = mix;
        c.run(12, clicks(14400));
        for (size_t start = 14400; start + 960 < c.in.size(); start += 14400)
        {
            CAPTURE(mix, start);
            REQUIRE(c.in[start] == 1);
            CHECK(c.left[start] == Approx(1 - mix).margin(1e-6));
            CHECK(c.right[start] == Approx(1 - mix).margin(1e-6));
            float early = 0;
            for (size_t i = 1; i < 60; ++i) // the shortest delay is 1.5 ms
                early = std::max({ early, std::abs(c.left[start + i]), std::abs(c.right[start + i]) });
            CHECK(early < 1e-5);

            // Every click has an area of its own in the mono sum, unless two of them overlap.
            std::vector<double> areas;
            double area = 0;
            int gap = 1000;
            for (size_t i = 60; i < 480; ++i)
            {
                const double x = 0.5 * (c.left[start + i] + c.right[start + i]);
                if (std::abs(x) > 1e-4 * mix)
                {
                    if (gap > 8)
                        areas.push_back(0);
                    gap = 0;
                }
                else
                    ++gap;
                area += x;
                if (!areas.empty())
                    areas.back() += x;
            }
            CHECK(area == Approx(1.5 * 1.14 * mix).epsilon(0.03));
            if (areas.size() == 3)
            {
                ++apart;
                for (const double a : areas)
                    CHECK(a == Approx(0.5 * 1.14 * mix).epsilon(0.02));
            }
        }
    }
    CHECK(apart > 20);

    // The rates, from the arrival of the stronger click on the left, 50 times per second.
    {
        auto c = ensemble(0.5);
        c.run(60, clicks(960));
        std::vector<double> delays;
        for (size_t start = 960; start + 960 < c.in.size(); start += 960)
        {
            const auto from = c.left.begin() + static_cast<std::ptrdiff_t>(start);
            delays.push_back(static_cast<double>(std::max_element(from, from + 960) - from) / 48.0);
        }
        const double mean = std::accumulate(delays.begin(), delays.end(), 0.0) / static_cast<double>(delays.size());
        const auto strongest = [&](double from, double to)
        {
            double best = 0, at = 0;
            for (double f = from; f < to; f += 0.001)
            {
                std::complex<double> sum;
                for (size_t i = 0; i < delays.size(); ++i)
                {
                    const double t = static_cast<double>(i) / static_cast<double>(delays.size());
                    sum += (delays[i] - mean) * (1 - std::cos(2 * std::numbers::pi * t))
                           * std::polar(1.0, -2 * std::numbers::pi * f * static_cast<double>(i) * 0.02);
                }
                if (std::abs(sum) > best)
                {
                    best = std::abs(sum);
                    at = f;
                }
            }
            return std::pair { at, best };
        };
        const auto slow = strongest(0.05, 1), fast = strongest(2, 8);
        CHECK(mean == Approx(5).epsilon(0.05));
        CHECK(slow.first == Approx(0.184).epsilon(0.03));
        CHECK(fast.first == Approx(3.8).epsilon(0.03));
        CHECK(slow.second / fast.second == Approx(12).epsilon(0.1));
    }

    // Loudness: x + 0.7·(w1 + 0.5·w2) had 2.1 dB more power than x.
    {
        auto c = ensemble(0.5);
        std::vector<std::function<double()>> sines;
        for (int i = 0; i < 12; ++i)
            sines.push_back(c.sine(200 * std::pow(2, i / 6.0) + i, 0.05));
        c.run(22, [&] { return std::accumulate(sines.begin(), sines.end(), 0.0, [](double x, auto& f) { return x + f(); }); });
        CHECK(decibels(rms(c.left) / rms(c.in)) == Approx(2.1).margin(1));
        CHECK(decibels(rms(c.right) / rms(c.in)) == Approx(2.1).margin(1));
    }

    // The chain falls asleep only when the click has gone through both slots.
    for (int moment = 1; moment <= 12; ++moment)
    {
        auto c = ensemble(1);
        c.p.fxType[1] = FxP6Ensemble;
        c.p.fxSpeed[1] = 0.5;
        c.p.fxDepth[1] = c.p.fxMix[1] = 1;
        c.run(moment * 0.5, [] { return 1e-7; }); // not silent, so the chain stays awake and the LFOs move on
        const size_t start = c.in.size();
        c.run(16 / c.fs, [i = 0]() mutable { return i++ == 15 ? 1.0 : 0.0; });
        c.run(0.1, silence);
        double sum = 0;
        for (size_t i = start; i < c.left.size(); ++i)
            sum += 0.5 * (c.left[i] + c.right[i]);
        CAPTURE(moment);
        CHECK(sum == Approx(1.5 * 1.14 * 1.5 * 1.14).epsilon(0.05));
    }

    // Images of the interpolation: all that lies outside the sweep of the tone.
    for (const double rate : { 44100.0, 48000.0 })
        for (const double f : { 3000.0, 6000.0, 10000.0, 14000.0, 17000.0 })
        {
            auto c = ensemble(1, rate);
            c.run(2, c.sine(f));
            constexpr size_t size = 65536;
            const auto m = spectrum(c.left, static_cast<size_t>(0.1 * rate), size);
            const double sweep = 2 * std::numbers::pi * (3e-3 * 0.183 + 0.25e-3 * 3.79) * f + 50;
            double outside = 0;
            for (size_t i = 1; i < m.size(); ++i)
                if (std::abs(static_cast<double>(i) * rate / size - f) > sweep)
                    outside += m[i] * m[i];
            CAPTURE(rate, f);
            // The window spreads a sine over bins with 1.5 times its power.
            CHECK(10 * std::log10(outside / 1.5 / 0.25) < -35);
        }
}

TEST_CASE("AC-E18.12 P6 Chorus and P6 Phase: delay, mix and no feedback")
{
    const auto effect = [](int type, double depth, double rate = 48000)
    {
        Chain c(rate);
        c.p.fxType[0] = type;
        c.p.fxSpeed[0] = 0.5;
        c.p.fxDepth[0] = depth;
        c.p.fxMix[0] = 1;
        return c;
    };
    // One click every 20 ms from the second one on; the first period lets the effect fade in.
    constexpr size_t period = 960;
    const auto clicks = []
    { return [i = size_t { 0 }]() mutable { return i++ % period == 0 && i > period; }; };
    const auto area = [](const std::vector<float>& x, size_t from, size_t to)
    {
        return std::accumulate(x.begin() + static_cast<std::ptrdiff_t>(from),
                               x.begin() + static_cast<std::ptrdiff_t>(to), 0.0);
    };

    {
        auto c = effect(FxP6Chorus, 1);
        c.run(10, clicks());
        double low = 1e9, high = 0;
        for (size_t start = 2 * period; start + period <= c.in.size(); start += period)
        {
            CAPTURE(start);
            REQUIRE(c.in[start] == 1);
            CHECK(c.left[start] == Approx(1).margin(1e-4));
            CHECK(c.right[start] == Approx(1).margin(1e-4));
            CHECK(area(c.left, start + 1, start + period) == Approx(0.5).epsilon(0.02));
            CHECK(area(c.right, start + 1, start + period) == Approx(-0.5).epsilon(0.02));
            const auto from = c.left.begin() + static_cast<std::ptrdiff_t>(start);
            const double ms = static_cast<double>(std::max_element(from + 1, from + period) - from) / 48.0;
            low = std::min(low, ms);
            high = std::max(high, ms);
        }
        CHECK(low == Approx(2.0).margin(0.1));
        CHECK(high == Approx(5.6).margin(0.1));

        auto s = effect(FxP6Chorus, 1);
        std::vector<std::function<double()>> sines;
        for (int i = 0; i < 12; ++i)
            sines.push_back(s.sine(200 * std::pow(2, i / 6.0) + i, 0.05));
        s.run(20,
              [&] {
                  return std::accumulate(sines.begin(), sines.end(), 0.0,
                                         [](double x, auto& f) { return x + f(); });
              });
        CHECK(decibels(rms(s.left) / rms(s.in)) == Approx(1).margin(0.5));
        CHECK(decibels(rms(s.right) / rms(s.in)) == Approx(1).margin(0.5));
    }

    {
        auto c = effect(FxP6Phase, 0);
        c.run(0.2, clicks());
        CHECK(c.left == c.right);
        for (size_t start = 2 * period; start + period <= c.in.size(); start += period)
        {
            CAPTURE(start);
            CHECK(c.left[start] == Approx(1).margin(1e-4));
            CHECK(area(c.left, start + 40, start + 72) == Approx(1).epsilon(0.02)); // 1 ms
            float late = 0;
            for (size_t i = 85; i < period; ++i) // a second round would arrive after 2 ms
                late = std::max(late, std::abs(c.left[start + i]));
            CHECK(late < 1e-4);
        }
        // The low-pass delays by another sqrt(2)/(2*pi*9 kHz).
        const double delay = 1e-3 + std::numbers::sqrt2 / (2 * std::numbers::pi * 9000);
        const auto gain = [&](double f)
        {
            auto s = effect(FxP6Phase, 0);
            s.run(1, s.sine(f));
            return decibels(toneLevel(s.left, f, s.fs, 9600) / 0.5);
        };
        CHECK(gain(1 / delay) == Approx(6.02).margin(0.2));
        CHECK(gain(0.5 / delay) < gain(1 / delay) - 40);
    }

    // Images of the interpolation: all that lies outside the sweep of the tone.
    for (const int type : { FxP6Chorus, FxP6Phase })
        for (const double rate : { 44100.0, 48000.0 })
            for (const double f : { 3000.0, 6000.0, 10000.0, 14000.0, 17000.0 })
            {
                auto c = effect(type, 1, rate);
                double low = 1e9, high = 0;
                c.run(2, c.sine(f),
                      [&]
                      {
                          low = std::min(low, c.effects.slots[0].currentDelayMs[0]);
                          high = std::max(high, c.effects.slots[0].currentDelayMs[0]);
                      });
                constexpr size_t size = 65536;
                const auto m = spectrum(c.left, static_cast<size_t>(0.1 * rate), size);
                const double lfo = fxRateHz(type, 0.5),
                             sweep = 2 * (high - low) * 1e-3 * lfo * f + 50 + 40 * lfo;
                double outside = 0;
                for (size_t i = 1; i < m.size(); ++i)
                    if (std::abs(static_cast<double>(i) * rate / size - f) > sweep)
                        outside += m[i] * m[i];
                CAPTURE(type, rate, f);
                // The window spreads a sine over bins with 1.5 times its power.
                CHECK(10 * std::log10(outside / 1.5 / 0.25) < -30);
            }
}

TEST_CASE("AC-E18.15 CS Chorus and CS Tremolo: two taps, two LFOs and the crossfade between them")
{
    const auto effect = [](int type, double speed, double depth, double rate = 48000)
    {
        Chain c(rate);
        c.p.fxType[0] = type;
        c.p.fxSpeed[0] = speed;
        c.p.fxDepth[0] = depth;
        c.p.fxMix[0] = 1;
        return c;
    };
    const auto level = [](int type) { return type == FxCsChorus ? 0.8 : 0.37; };
    constexpr double second = 0.58 / 0.65, ratio = 0.5 / 0.056;
    // One soft click of 0.5 ms every 20 ms from the second one on; the first period lets the effect fade in.
    constexpr size_t period = 960;
    const auto clicks = []
    {
        return [i = size_t { 0 }]() mutable
        {
            const size_t at = i++;
            return at >= period && at % period < 24
                       ? 0.5 - 0.5 * std::cos(2 * std::numbers::pi * static_cast<double>(at % period) / 24)
                       : 0.0;
        };
    };

    for (const auto& [type, swing, fast] : { std::tuple { static_cast<int>(FxCsChorus), 0.7, 2.0 },
                                             std::tuple { static_cast<int>(FxCsTremolo), 0.54, 1 / 0.056 } })
    {
        CAPTURE(type);
        // One tap alone: at depth 0 the second one follows the first one after exactly 120 samples.
        auto still = effect(type, 1, 0);
        still.run(0.1, clicks());
        CHECK(still.left == still.right);
        CHECK(still.left[2 * period + 12] == Approx(level(type)).epsilon(1e-4));
        std::vector<double> tap(period - 120);
        for (size_t i = 0; i < tap.size(); ++i)
            tap[i] = still.left[2 * period + 120 + i] - (i < 120 ? 0 : second * tap[i - 120]);
        for (size_t i = 480; i < tap.size(); ++i)
            CHECK(std::abs(tap[i]) < 0.01 * level(type));
        const auto tapAt = [&](double at)
        {
            if (at < 1 || at + 3 > static_cast<double>(tap.size()))
                return 0.0;
            const auto n = static_cast<size_t>(at);
            const double t = at - static_cast<double>(n), a = tap[n - 1], b = tap[n], c = tap[n + 1], d = tap[n + 2];
            return b + t * (0.5 * (c - a) + t * (a - 2.5 * b + 2 * c - 0.5 * d + t * (0.5 * (d - a) + 1.5 * (b - c))));
        };

        // The delay of every click and the gains of both taps on both sides that explain the output best.
        auto c = effect(type, 1, 1);
        c.run(30, clicks());
        std::vector<double> delays, gains[4]; // left 1 and 2, right 1 and 2
        double rest = 0, all = 0, apart = 0;
        for (size_t start = 2 * period; start + period <= c.in.size(); start += period)
        {
            double best = 1e9, found[7] {};
            const auto attempt = [&](double delay, double later)
            {
                double aa = 0, ab = 0, bb = 0, xx = 0, a[2] {}, b[2] {};
                for (size_t i = 60; i < 480; ++i)
                {
                    const auto at = static_cast<double>(i);
                    const double one = tapAt(at - delay), two = second * tapAt(at - later);
                    const double x[2] = { c.left[start + i], c.right[start + i] };
                    aa += one * one;
                    ab += one * two;
                    bb += two * two;
                    for (int side = 0; side < 2; ++side)
                    {
                        a[side] += one * x[side];
                        b[side] += two * x[side];
                        xx += x[side] * x[side];
                    }
                }
                double g[4], error = xx;
                for (int side = 0; side < 2; ++side)
                {
                    const double det = aa * bb - ab * ab;
                    g[2 * side] = (a[side] * bb - b[side] * ab) / det;
                    g[2 * side + 1] = (b[side] * aa - a[side] * ab) / det;
                    error -= g[2 * side] * a[side] + g[2 * side + 1] * b[side];
                }
                if (error < best)
                {
                    best = error;
                    std::copy(std::begin(g), std::end(g), found);
                    found[4] = delay;
                    found[5] = later;
                    found[6] = xx;
                }
            };
            for (double delay = 90; delay < 150; delay += 3)
                attempt(delay, 2 * delay);
            for (const double step : { 1.0, 1.0, 0.3, 0.1 })
                for (const bool first : { true, false })
                    for (const auto [one, two] = std::pair { found[4], found[5] }; const int k : { -3, -2, -1, 1, 2, 3 })
                        attempt(one + (first ? k * step : 0), two + (first ? 0 : k * step));
            apart = std::max(apart, std::abs(found[5] - 2 * found[4]) / 48);
            for (size_t k = 0; k < 4; ++k)
                gains[k].push_back(found[k]);
            delays.push_back(found[4] / 48);
            rest += best;
            all += found[6];
        }
        CHECK(rest / all < 0.01); // nothing but two taps
        // The second one is twice as late as the first, apart from what the delay moves between the two.
        CHECK(apart < 0.03 + 0.003 * 2 * std::numbers::pi * fast * (1 + 1 / ratio) * 5 * swing / 7);

        // Rate and amplitude of the strongest swing in a series of 50 values per second.
        const auto strongest = [](const std::vector<double>& x, double from, double to)
        {
            const double n = static_cast<double>(x.size()), mean = std::accumulate(x.begin(), x.end(), 0.0) / n;
            double best = 0, at = 0;
            for (double f = from; f < to; f += 0.001)
            {
                std::complex<double> sum;
                for (size_t i = 0; i < x.size(); ++i)
                    sum += (x[i] - mean) * (1 - std::cos(2 * std::numbers::pi * static_cast<double>(i) / n))
                           * std::polar(2 / n, -2 * std::numbers::pi * f * static_cast<double>(i) * 0.02);
                if (std::abs(sum) > best)
                {
                    best = std::abs(sum);
                    at = f;
                }
            }
            return std::pair { at, best };
        };
        const double slow = fast / ratio;
        const auto isSwing = [&](const std::vector<double>& x, double f, double amount)
        {
            const auto [at, size] = strongest(x, 0.9 * f, 1.1 * f);
            CHECK(at == Approx(f).epsilon(0.01));
            CHECK(size == Approx(amount).epsilon(0.03));
        };
        isSwing(gains[0], fast, swing); // tap 1 left: 1 + A
        isSwing(gains[1], slow, swing); // tap 2 left: 1 + B
        isSwing(gains[2], slow, swing); // tap 1 right: 1 - B
        isSwing(gains[3], fast, swing); // tap 2 right: 1 - A
        isSwing(delays, fast, 2.5 * swing / 7);
        isSwing(delays, slow, 2.5 * swing / 7);
        for (const auto& g : gains)
            CHECK(std::accumulate(g.begin(), g.end(), 0.0) / static_cast<double>(g.size()) == Approx(1).epsilon(0.03));
        // They cross: what one side gains, the other one loses. Tap 2 arrives later, by about 2.5 ms.
        double fastSum = 0, slowSum = 0;
        for (size_t i = 0; i < delays.size(); ++i)
        {
            fastSum += std::pow(gains[0][i] + gains[3][i] - 2, 2);
            slowSum += std::pow(gains[1][i] + gains[2][i] - 2, 2);
        }
        CHECK(std::sqrt(fastSum / static_cast<double>(delays.size())) < 0.03 + 0.003 * 2 * std::numbers::pi * fast * swing);
        CHECK(std::sqrt(slowSum / static_cast<double>(delays.size())) < 0.08);

        // Filters of a tap: the parts of the boards OE1 and OE2.
        const auto original = [](double f)
        {
            using Complex = std::complex<double>;
            const auto s = [f](double ohms, double farads) { return Complex(0, 2 * std::numbers::pi * f * ohms * farads); };
            const Complex low = 1.0 + s(20e3, 680e-12) + s(10e3, 1.8e-9) * s(10e3, 680e-12);
            const double in = 1 / (1 / 10e3 + 1 / (68e3 + 1 / (1 / 10e3 + 1 / 100e3))), out = 1 / (1 / 27e3 + 1 / 100e3);
            const Complex high1 = s(10e3, 0.1e-6), high2 = s(in, 0.01e-6);
            return std::abs(high1 / (1.0 + high1) * high2 / (1.0 + high2) / (1.0 + s(out, 0.015e-6)) / low / low);
        };
        for (const double rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            auto r = effect(type, 0.5, 0, rate);
            const auto at = static_cast<size_t>(0.1 * rate);
            r.run(0.2, [i = size_t { 0 }, at]() mutable { return i++ == at; });
            for (const double f : { 50.0, 100.0, 160.0, 400.0, 800.0, 1200.0, 2000.0, 4000.0, 8000.0, 10000.0 })
            {
                std::complex<double> sum = -level(type); // without the dry signal
                for (size_t i = at; i < r.left.size(); ++i)
                    sum += static_cast<double>(r.left[i])
                           * std::polar(1.0, -2 * std::numbers::pi * f * static_cast<double>(i - at) / rate);
                const auto comb = 1.0 + second * std::polar(1.0, -2 * std::numbers::pi * f * 0.0025);
                CAPTURE(rate, f);
                CHECK(decibels(std::abs(sum / comb) / level(type) / 1.4)
                      == Approx(decibels(original(f) / original(1000))).margin(1.5));
            }
        }

        // Loudness as in version 1.1.0.
        auto loud = effect(type, 0.5, 0.5);
        std::vector<std::function<double()>> sines;
        for (int i = 0; i < 12; ++i)
            sines.push_back(loud.sine(200 * std::pow(2, i / 6.0) + i, 0.05));
        loud.run(22, [&] { return std::accumulate(sines.begin(), sines.end(), 0.0, [](double x, auto& f) { return x + f(); }); });
        for (const auto& side : { loud.left, loud.right })
            CHECK(decibels(rms(side) / rms(loud.in)) == Approx(type == FxCsChorus ? 2.4 : -4.7).margin(1));

        // The chain falls asleep only when the click has gone through both slots.
        for (int moment = 1; moment <= 6; ++moment)
        {
            std::vector<float> ends[2];
            for (const bool awake : { false, true })
            {
                auto two = effect(type, 0.5, 1);
                two.p.fxType[1] = type;
                two.p.fxSpeed[1] = 0.5;
                two.p.fxDepth[1] = two.p.fxMix[1] = 1;
                two.run(moment * 0.7, [] { return 1e-9; });
                const auto start = static_cast<std::ptrdiff_t>(two.in.size());
                two.run(16 / two.fs, [i = 0]() mutable { return i++ == 15 ? 1.0 : 0.0; });
                two.run(0.1, [awake] { return awake ? 1e-9 : 0.0; });
                ends[awake].assign(two.left.begin() + start, two.left.end());
            }
            double worst = 0;
            for (size_t i = 0; i < ends[0].size(); ++i)
                worst = std::max(worst, static_cast<double>(std::abs(ends[0][i] - ends[1][i])));
            CAPTURE(moment);
            CHECK(worst < 1e-5);
        }

        // Images of the interpolation: all that lies outside the sweep of the tone.
        for (const double rate : { 44100.0, 48000.0 })
            for (const double f : { 3000.0, 6000.0, 10000.0, 14000.0, 17000.0 })
            {
                auto s = effect(type, 1, 1, rate);
                s.run(2, s.sine(f));
                constexpr size_t size = 65536;
                const auto m = spectrum(s.left, static_cast<size_t>(0.1 * rate), size);
                const double sweep = 2 * std::numbers::pi * 5e-3 * 2 * swing / 7 * fast * f + 50 + 40 * fast;
                double outside = 0;
                for (size_t i = 1; i < m.size(); ++i)
                    if (std::abs(static_cast<double>(i) * rate / size - f) > sweep)
                        outside += m[i] * m[i];
                CAPTURE(rate, f);
                // The window spreads a sine over bins with 1.5 times its power.
                CHECK(10 * std::log10(outside / 1.5 / 0.25) < -45);
            }
    }
}

TEST_CASE("AC-E18.10 J6 Chorus I+II moves both channels apart or together")
{
    const auto start = [](Chain& c, int slot, int type, bool together)
    {
        c.p.fxType[slot] = type;
        c.p.fxSpeed[slot] = 0.5;
        c.p.fxDepth[slot] = 1;
        c.p.fxTogether[slot] = together;
    };
    for (int slot = 0; slot < 2; ++slot)
        for (const bool together : { false, true })
        {
            Chain c;
            start(c, slot, FxJ6Chorus12, together);
            double low = 1e9, high = 0, apart = 0, wrong = 0;
            c.run(1, c.sine(300),
                  [&]
                  {
                      const auto* ms = c.effects.slots[slot].currentDelayMs;
                      low = std::min(low, ms[1]);
                      high = std::max(high, ms[1]);
                      apart = std::max(apart, std::abs(ms[0] - ms[1]));
                      wrong = std::max(wrong, together ? std::abs(ms[0] - ms[1]) : std::abs(ms[0] + ms[1] - 6.6));
                  });
            CAPTURE(slot, together);
            CHECK(c.effects.slots[slot].currentRate == Approx(9.5).epsilon(0.01));
            CHECK(low == Approx(2.9).epsilon(0.02));
            CHECK(high == Approx(3.7).epsilon(0.02));
            CHECK(wrong < 1e-9);
            CHECK((c.left == c.right) == together);
            if (!together)
                CHECK(apart == Approx(0.8).epsilon(0.02));
        }

    for (int type = 1; type < numFxTypes; ++type)
        if (type != FxJ6Chorus12)
        {
            Chain apart, together;
            start(apart, 0, type, false);
            start(together, 0, type, true);
            apart.run(0.5, apart.sine(300));
            together.run(0.5, together.sine(300));
            CAPTURE(type);
            CHECK(apart.left == together.left);
            CHECK(apart.right == together.right);
        }

    // Switched while it sounds: no step of the right line is larger than those of the modulation and the glide.
    Chain c;
    start(c, 0, FxJ6Chorus12, false);
    double last = 0, largest = 0;
    const auto watch = [&]
    {
        const double now = c.effects.slots[0].currentDelayMs[1];
        largest = std::max(largest, last > 0 ? std::abs(now - last) : 0.0);
        last = now;
    };
    const auto tone = c.sine(300);
    for (const double seconds : { 0.513, 0.2, 0.231, 0.2, 0.217 })
    {
        c.run(seconds, tone, watch);
        c.p.fxTogether[0] = !c.p.fxTogether[0];
    }
    const double step = 16 / 48000.0;
    CHECK(largest < step * (0.4 * 2 * std::numbers::pi * 9.5 + 0.8 / 0.05));
    CHECK(c.effects.slots[0].currentDelayMs[0] + c.effects.slots[0].currentDelayMs[1] == Approx(6.6).margin(1e-9));

    Rig r; // the parameter of each layer and slot reaches its slot
    r.set("p.keyMode", 1);
    for (const auto* id : { "a.fx1", "a.fx2", "b.fx1", "b.fx2" })
        r.set(std::string(id) + ".type", FxJ6Chorus12);
    r.set("a.fx2.j6Motion", 1).set("b.fx1.j6Motion", 1).start();
    r.on(60);
    r.run(0.03);
    const auto isTogether = [&r](size_t layer, int slot)
    {
        const auto* ms = r.engine->layer(static_cast<int>(layer)).effects.slots[slot].currentDelayMs;
        return std::abs(ms[0] - ms[1]) < 1e-9;
    };
    CHECK_FALSE(isTogether(0, 0));
    CHECK(isTogether(0, 1));
    CHECK(isTogether(1, 0));
    CHECK_FALSE(isTogether(1, 1));
}

TEST_CASE("AC-E18.14 the P6 effects in mono")
{
    const auto effect = [](int type, bool mono, double rate = 48000, int slot = 0)
    {
        Chain c(rate);
        c.p.fxType[slot] = type;
        c.p.fxSpeed[slot] = 0.5;
        c.p.fxDepth[slot] = 1;
        c.p.fxMono[slot] = mono;
        return c;
    };
    constexpr std::array<int, 3> p6 { FxP6Chorus, FxP6Phase, FxP6Ensemble };
    const auto largest = [](const std::vector<float>& a, const std::function<double(size_t)>& b)
    {
        double most = 0;
        for (size_t i = 0; i < a.size(); ++i)
            most = std::max(most, std::abs(a[i] - b(i)));
        return most;
    };

    // Different tones on both sides
    for (const auto type : p6)
        for (int slot = 0; slot < 2; ++slot)
            for (const double mix : { 1.0, 0.5 })
            {
                auto mono = effect(type, true, 48000, slot), stereo = effect(type, false, 48000, slot),
                     centre = effect(type, false, 48000, slot);
                for (auto* c : { &mono, &stereo, &centre })
                    c->p.fxMix[slot] = mix;
                mono.onRight = mono.sine(470);
                mono.run(1, mono.sine(300));
                stereo.onRight = stereo.sine(470);
                stereo.run(1, stereo.sine(300));
                centre.run(1, [a = centre.sine(300), b = centre.sine(470)] { return 0.5 * (a() + b()); });
                CAPTURE(type, slot, mix);
                CHECK(peak(mono.left) > 0.4);
                CHECK(mono.left == mono.right);
                CHECK(stereo.left != stereo.right);
                if (type == FxP6Chorus)
                    CHECK(largest(mono.left, [&](size_t i) { return centre.left[i]; }) < 1e-6);
                else
                    CHECK(largest(mono.left,
                                  [&](size_t i) { return 0.5 * (stereo.left[i] + stereo.right[i]); }) < 1e-6);
            }

    for (int type = 1; type < numFxTypes; ++type)
        if (std::find(p6.begin(), p6.end(), type) == p6.end())
        {
            auto off = effect(type, false), on = effect(type, true);
            off.run(0.5, off.sine(300));
            on.run(0.5, on.sine(300));
            CAPTURE(type);
            CHECK(off.left == on.left);
            CHECK(off.right == on.right);
        }

    // The delayed click of the chorus has the sign of the dry one.
    {
        auto c = effect(FxP6Chorus, true);
        c.run(0.1, [i = 0]() mutable { return i++ == 960 ? 1.0 : 0.0; });
        CHECK(c.left[960] == Approx(1).margin(1e-4));
        for (const auto* side : { &c.left, &c.right })
            CHECK(std::accumulate(side->begin() + 961, side->end(), 0.0) == Approx(0.5).epsilon(0.02));
    }

    // Loudness of a side, mono against stereo
    for (const auto type : p6)
    {
        double level[2] {};
        for (const bool mono : { false, true })
        {
            auto c = effect(type, mono);
            std::vector<std::function<double()>> sines;
            for (int i = 0; i < 12; ++i)
                sines.push_back(c.sine(200 * std::pow(2, i / 6.0) + i, 0.05));
            c.run(20,
                  [&] {
                      return std::accumulate(sines.begin(), sines.end(), 0.0,
                                             [](double x, auto& f) { return x + f(); });
                  });
            level[mono] =
                decibels(std::sqrt(0.5 * (rms(c.left) * rms(c.left) + rms(c.right) * rms(c.right))));
        }
        CAPTURE(type, level[0], level[1]);
        if (type == FxP6Ensemble)
            CHECK(level[1] - level[0] == Approx(-2.2).margin(0.5));
        else
            CHECK(level[1] - level[0] == Approx(0).margin(0.3));
    }

    // Switched while a loud bass sounds: every click would be a jump of the third difference.
    const auto bend = [](const std::vector<float>& x)
    {
        double most = 0;
        for (size_t i = 963; i < x.size(); ++i)
            most = std::max(most,
                            std::abs(static_cast<double>(x[i]) - 3.0 * x[i - 1] + 3.0 * x[i - 2] - x[i - 3]));
        return most;
    };
    for (const auto type : p6)
    {
        auto stereo = effect(type, false), mono = effect(type, true);
        for (auto* each : { &stereo, &mono })
            each->onRight = each->sine(50, 0.7);
        stereo.run(0.45, stereo.sine(50, 1));
        mono.run(0.45, mono.sine(50, 1));
        double hard =
            0; // for comparison: cut from one to the other, at two places a quarter of a period apart
        for (const std::ptrdiff_t at : { 5000, 5240 })
        {
            auto cut = stereo.right;
            std::copy(mono.right.begin() + at, mono.right.end(), cut.begin() + at);
            hard = std::max(hard, bend(cut));
        }
        CHECK(hard > 0.1);

        // The second row switches back during the crossfade, which turns its slope around.
        for (const auto& [moments, most] :
             { std::pair { std::vector { 0.113, 0.063, 0.071, 0.067, 0.1 }, 1e-4 },
               { std::vector { 0.113, 0.02, 0.013, 0.031, 0.1 }, 1e-3 } })
        {
            auto c = effect(type, false);
            c.onRight = c.sine(50, 0.7);
            const auto tone = c.sine(50, 1);
            for (const double seconds : moments)
            {
                c.run(seconds, tone);
                c.p.fxMono[0] = !c.p.fxMono[0];
            }
            CAPTURE(type, most, bend(stereo.right), bend(c.left), bend(c.right), hard);
            CHECK(bend(c.left) < most);
            CHECK(bend(c.right) < most);
        }
    }

    // Images of the interpolation: all that lies outside the sweep of the tone.
    for (const auto type : p6)
        for (const double rate : { 44100.0, 48000.0 })
            for (const double f : { 3000.0, 6000.0, 10000.0, 14000.0, 17000.0 })
            {
                auto c = effect(type, true, rate);
                double low = 1e9, high = 0;
                c.run(2, c.sine(f),
                      [&]
                      {
                          low = std::min(low, c.effects.slots[0].currentDelayMs[0]);
                          high = std::max(high, c.effects.slots[0].currentDelayMs[0]);
                      });
                constexpr size_t size = 65536;
                const auto m = spectrum(c.left, static_cast<size_t>(0.1 * rate), size);
                const double lfo = fxRateHz(type, 0.5),
                             sweep = type == FxP6Ensemble
                                         ? 2 * std::numbers::pi * (3e-3 * 0.183 + 0.25e-3 * 3.79) * f + 50
                                         : 2 * (high - low) * 1e-3 * lfo * f + 50 + 40 * lfo;
                double outside = 0;
                for (size_t i = 1; i < m.size(); ++i)
                    if (std::abs(static_cast<double>(i) * rate / size - f) > sweep)
                        outside += m[i] * m[i];
                CAPTURE(type, rate, f);
                // The window spreads a sine over bins with 1.5 times its power.
                CHECK(10 * std::log10(outside / 1.5 / 0.25) < (type == FxP6Ensemble ? -35 : -30));
            }

    // The parameter of each layer and slot reaches its slot. In Layer both layers play the same sound.
    for (const auto* id : { "a.fx1", "a.fx2", "b.fx1", "b.fx2" })
        for (const auto* chosen : { "a.fx1", "a.fx2", "b.fx1", "b.fx2" })
        {
            Rig r;
            r.set("p.keyMode", 1)
                .set(std::string(id) + ".type", FxP6Chorus)
                .set(std::string(chosen) + ".p6Output", 1)
                .start();
            r.on(60);
            r.run(0.3);
            CAPTURE(id, chosen);
            CHECK(peak(r.left) > 0.01);
            CHECK((r.left == r.right) == (std::string(id) == chosen));
        }
}

TEST_CASE("AC-E18.13 the Juno high-pass on the sum of the voices")
{
    // The parts of the Juno-60: 22, 10 and 4.7 nF into 470 and 33 kOhm.
    CHECK(j6HighpassCutoff(0) == 0);
    CHECK(j6HighpassCutoff(1) == Approx(235).epsilon(0.005));
    CHECK(j6HighpassCutoff(2) == Approx(516).epsilon(0.005));
    CHECK(j6HighpassCutoff(3) == Approx(1098).epsilon(0.005));
    for (const double rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (const auto& [step, cutoff] : { std::pair { 0, 0.0 }, { 1, 234.6 }, { 2, 516.2 }, { 3, 1098.2 } })
            for (const double f : { 50.0, 150.0, 300.0, 600.0, 1200.0, 4000.0, 15000.0 })
            {
                Chain c(rate);
                c.p.j6HighpassStep = step;
                c.run(0.2, c.sine(f));
                CAPTURE(rate, step, f);
                if (step == 0)
                    CHECK(c.left == c.in);
                else
                {
                    const auto from = static_cast<size_t>(0.1 * rate);
                    const double level = toneLevel(c.left, f, rate, from) / toneLevel(c.in, f, rate, from);
                    CHECK(decibels(level) == Approx(-10 * std::log10(1 + cutoff * cutoff / (f * f))).margin(0.1));
                }
                CHECK(c.left == c.right);
            }

    // It stands behind the amplifier: a chord with the high-pass is the same chord filtered afterwards, its attacks,
    // its releases and the end of the voices included.
    const auto chord = [](int step, int layer)
    {
        Rig r;
        r.set("p.keyMode", 1).set("p.balance", layer == 0 ? 1 : -1).set("p.volume", -12);
        for (const auto* scope : { "a", "b" })
            r.set(std::string(scope) + ".env2.release", 0.02).set(std::string(scope) + ".amp.spread", 0.5);
        r.set("a.hpf.j6Step", step).start();
        for (const int key : { 36, 43, 52 })
            r.on(key);
        r.run(0.3);
        r.off(36);
        r.run(0.1);
        r.off(43);
        r.off(52);
        r.run(0.3);
        return std::pair { r.left, r.right };
    };
    const auto plain = chord(0, 0);
    REQUIRE(peak(plain.first) > 0.05);
    REQUIRE(plain.first != plain.second);
    for (int step = 1; step <= 3; ++step)
    {
        // It runs at the oversampled rate, in front of the decimator, so the reference does as well: the samples in
        // between come from a windowed sinc.
        auto expected = plain;
        const double g = std::tan(std::numbers::pi * j6HighpassCutoff(step) / 96000);
        for (auto* side : { &expected.first, &expected.second })
        {
            const auto original = *side;
            const auto at = [&](std::ptrdiff_t k)
            { return k < 0 || k >= std::ssize(original) ? 0.0 : static_cast<double>(original[static_cast<size_t>(k)]); };
            double x1 = 0, y1 = 0;
            const auto filter = [&](double x)
            {
                y1 = (x - x1 + (1 - g) * y1) / (1 + g);
                x1 = x;
                return y1;
            };
            for (std::ptrdiff_t k = 0; k < std::ssize(original); ++k)
            {
                (*side)[static_cast<size_t>(k)] = static_cast<float>(filter(at(k)));
                double between = 0;
                for (int j = 0; j < 64; ++j)
                {
                    const double t = std::numbers::pi * (j + 0.5), window = std::cos(t / 129);
                    between += (at(k - j) + at(k + 1 + j)) * (j % 2 == 0 ? 1 : -1) / t * window * window;
                }
                filter(between);
            }
        }
        const auto got = chord(step, 0);
        const auto apart = [](const std::vector<float>& a, const std::vector<float>& b)
        {
            double most = 0;
            for (size_t i = 0; i < a.size(); ++i)
                most = std::max(most, static_cast<double>(std::abs(a[i] - b[i])));
            return most;
        };
        CAPTURE(step);
        CHECK(apart(got.first, expected.first) < 1e-5);
        CHECK(apart(got.second, expected.second) < 1e-5);
        CHECK(apart(got.first, plain.first) > 0.01);
    }
    CHECK(chord(3, 1) == chord(0, 1)); // the other layer has its own

    // In front of the effects: a ring modulator moves a bass that has already lost its level.
    double bass[2];
    for (const int step : { 0, 3 })
    {
        Chain c;
        c.p.j6HighpassStep = step;
        c.p.ringOn = true;
        c.p.ringDepth = 1;
        c.p.ringSpeed = 2000;
        c.run(0.4, c.sine(100));
        bass[step == 0 ? 0 : 1] = decibels(toneLevel(c.left, 2100, c.fs, 9600));
    }
    CHECK(bass[1] - bass[0] == Approx(-20.8).margin(0.2));
}

TEST_CASE("AC-E18.13 the Juno high-pass is switched without a click")
{
    // Every change at eight places of a loud bass, also in the middle of the last change. What a click adds is above
    // the bass: the third difference turns the tone itself into almost nothing.
    const auto roughness = [](const std::vector<float>& x)
    {
        double most = 0;
        for (size_t i = 3; i < x.size(); ++i)
            most = std::max(most, std::abs(static_cast<double>(x[i]) - 3.0 * x[i - 1] + 3.0 * x[i - 2] - x[i - 3]));
        return most;
    };
    for (const double wait : { 0.1, 0.008 })
        for (int place = 0; place < 8; ++place)
        {
            Chain c;
            const auto bass = c.sine(50, 1.0);
            c.run(0.1 + place / 400.0, bass);
            for (const int step : { 1, 0, 2, 0, 3, 0, 1, 2, 1, 3, 2, 3, 0 })
            {
                c.p.j6HighpassStep = step;
                c.run(wait, bass);
            }
            CAPTURE(wait, place);
            CHECK(roughness(c.left) < (wait > 0.02 ? 1e-3 : 4e-3)); // a hard switch: above 1
            c.run(0.03, bass);
            CHECK(std::equal(c.left.end() - 480, c.left.end(), c.in.end() - 480)); // off again: untouched
        }
}

// ================================ Output, variation, macros ================================

TEST_CASE("AC-E19.1 limiter, volume and mono")
{
    Rig loud;
    loud.patch = bench::fullLoad(Style::OB).patch;
    loud.set("p.volume", 6).start();
    for (int i = 0; i < 16; ++i)
        loud.on(36 + 2 * i);
    loud.run(1);
    CHECK(peak(loud.left) <= Approx(0.966).epsilon(1e-6));
    CHECK(peak(loud.left) > 0.9);
    CHECK(peak(loud.right) <= Approx(0.966).epsilon(1e-6));
    CHECK(loud.engine->takeLimiterGain() < 0.7f);

    Rig full, half;
    full.start();
    half.set("p.volume", -6).start();
    full.on(60);
    half.on(60);
    full.run(0.3);
    half.run(0.3);
    CHECK(peak(half.left) / peak(full.left) == Approx(std::pow(10, -0.3)).epsilon(0.001));

    const auto engine = std::make_unique<Engine>();
    Rig stereo;
    stereo.set("a.amp.pan", 0.5).start();
    engine->loadPatch(stereo.patch);
    engine->prepare(48000, stereo.settings);
    stereo.on(60);
    std::array<float, 16> mono;
    engine->process(stereo.events.data(), 1, {}, mono.data(), nullptr, 16);
    stereo.step();
    for (int k = 0; k < 100; ++k)
    {
        engine->process(nullptr, 0, {}, mono.data(), nullptr, 16);
        stereo.step();
        const size_t at = stereo.left.size() - 1;
        CHECK(mono[15] == Approx(0.5f * (stereo.left[at] + stereo.right[at])).margin(1e-7));
    }
}

TEST_CASE("AC-E19.2 the limiter only delays below its ceiling and does not cut peaks off")
{
    const double fs = GENERATE(44100.0, 48000.0, 192000.0);
    CAPTURE(fs);
    Limiter limiter;
    limiter.prepare(fs);
    const auto delay = static_cast<size_t>(Limiter::latency(fs));
    const auto step = static_cast<size_t>(Engine::stepSize(fs));
    // The right channel is quieter: it has to follow the gain of the left one.
    const auto render = [&](double level, double seconds)
    {
        const size_t n = static_cast<size_t>(seconds * fs) / step * step;
        std::vector<float> in(2 * n);
        for (size_t i = 0; i < n; ++i)
        {
            const double phase = 2 * std::numbers::pi * 997.0 * static_cast<double>(i) / fs;
            in[2 * i] = static_cast<float>(level * std::sin(phase));
            in[2 * i + 1] = 0.25f * in[2 * i];
        }
        auto out = in;
        for (size_t i = 0; i < n; i += step)
            limiter.process(out.data() + 2 * i, static_cast<int>(step));
        return std::pair { in, out };
    };
    const auto isDelayed = [&](const auto& pair, size_t from)
    {
        const auto& [in, out] = pair;
        for (size_t i = from; i < out.size(); ++i)
            if (out[i] != in[i - 2 * delay])
                return false;
        return true;
    };

    CHECK(isDelayed(render(0.96, 0.1), 2 * delay));
    CHECK(limiter.takeLowestGain() == 1.0f);

    // 8 and 16 dB too loud, from one sample to the next
    const double level = GENERATE(2.5, 6.1);
    CAPTURE(level);
    const auto loud = render(level, 1.0).second;
    CHECK(peak(loud) <= Approx(0.966).epsilon(1e-6));
    CHECK(limiter.takeLowestGain() == Approx(0.966 / level).epsilon(0.001));
    std::vector<float> left(loud.size() / 2);
    bool together = true;
    for (size_t i = 0; i < left.size(); ++i)
    {
        left[i] = loud[2 * i];
        together = together && std::abs(loud[2 * i + 1] - 0.25f * left[i]) < 1.0e-6f;
    }
    CHECK(together);
    // A clamp at the same level would leave a third harmonic of about -14 dB.
    const auto settled = static_cast<size_t>(0.5 * fs);
    const double tone = toneLevel(left, 997, fs, settled);
    CHECK(tone > 0.94);
    for (const int harmonic : { 2, 3, 5, 7 })
        CHECK(decibels(toneLevel(left, 997 * harmonic, fs, settled) / tone) < -60);

    // Back to a pure delay once the peaks are over
    render(0.5, 3);
    limiter.takeLowestGain();
    CHECK(isDelayed(render(0.5, 0.1), 2 * delay));
    CHECK(limiter.takeLowestGain() == 1.0f);
}

TEST_CASE("AC-E20.1 variation and its generator")
{
    {
        Rig r;
        r.set("a.voice.mono", 2).set("a.voice.uniVoices", 2).set("a.voice.uniDetune", 0).start();
        r.layer().noiseOff = true;
        r.on(60);
        r.step();
        auto& a = r.tap(0);
        auto& b = r.tap(1);
        r.voice(1).dsp = r.voice(0).dsp;
        r.voice(1).last = r.voice(0).last;
        r.run(0.5);
        CHECK(a.voice == b.voice);
        CHECK(peak(a.voice) > 0.05);
    }
    // Reference implementation of the generator, written from the text of R-E20.
    const auto reference = [](std::uint32_t stream, std::uint32_t layer, std::uint32_t voice, int count)
    {
        std::uint64_t seed = 0x9E3779B9ull * (1ull + 4096ull * stream + 64ull * layer + voice);
        auto x = static_cast<std::uint32_t>(seed & 0xFFFFFFFFull);
        if (x == 0)
            x = 1;
        const auto draw = [&x]
        {
            x ^= x << 13;
            x ^= x >> 17;
            x ^= x << 5;
            return x / 2147483648.0 - 1.0;
        };
        for (int i = 0; i < 16; ++i)
            draw();
        std::vector<double> g;
        for (int i = 0; i < count; ++i)
        {
            double sum = 0;
            for (int k = 0; k < 4; ++k)
                sum += draw();
            g.push_back(0.866 * sum);
        }
        return g;
    };
    Rig r;
    r.set("a.voice.variation", 100).start();
    for (int l = 0; l < 2; ++l)
        for (int j = 0; j < numVoices; ++j)
        {
            const auto g = reference(0, static_cast<std::uint32_t>(l), static_cast<std::uint32_t>(j), 7);
            const auto& v = r.voice(j, l);
            for (size_t o = 0; o < 3; ++o)
                CHECK(v.spread[o] == Approx(g[o]).margin(1e-12));
            CHECK(v.cutoffDeviation == Approx(20 * g[3]).margin(1e-12));
            CHECK(v.resonanceDeviation == Approx(g[4]).margin(1e-12));
            CHECK(v.timeDeviation == Approx(g[5]).margin(1e-12));
            CHECK(v.levelDeviation == Approx(g[6]).margin(1e-12));
        }
}

TEST_CASE("AC-E21.1 the eight macros")
{
    for (const double m : { -1.0, 1.0 })
    {
        const auto with = [m](int macro, const std::function<double(Rig&)>& read, const std::function<void(Rig&)>& prepare = {})
        {
            Rig r;
            r.set("a.flt.cutoff", 1000).set("a.flt.keyTrack", 0).set("a.flt.reso", 0.5);
            r.set("a.osc2.level", 1).set("a.osc3.level", 1).set("a.voice.variation", 50);
            r.set("a.fx1.mix", 0.5).set("a.fx2.mix", 0.5).set("a.dly.mix", 0.5);
            if (prepare)
                prepare(r);
            const auto before = r.patch.positions;
            r.start();
            if (macro > 0)
                r.set("p.macro" + std::to_string(macro), m);
            r.run(0.1);
            r.on(60);
            const double value = read(r);
            for (int i = 0; i < numParams; ++i)
                if (isLayerParam(i) && r.engine->position(i) != paramInfo(i).hosted(before[static_cast<size_t>(i)]))
                    FAIL("a macro moved " << paramInfo(i).id);
            return value;
        };
        const auto fc = [](Rig& r) { r.force(SrcEnv1, 0.5); r.run(0.05); return r.voice().fc; };
        CHECK(with(1, fc) / with(0, fc) == Approx(std::exp2(3 * m)).epsilon(0.001));
        CHECK(with(5, fc) / with(0, fc) == Approx(std::exp2(2.5 * m)).epsilon(0.001));
        const auto k = [](Rig& r) { r.run(0.05); return r.voice().resonance; };
        const auto plain = [](Rig& r) { r.set("a.voice.variation", 0); };
        CHECK(with(2, k, plain) == Approx(m > 0 ? 3.6 : 0).margin(1e-6));
        const auto attack = [](Rig& r)
        { return secondsOf(r, [&] { return r.voice().env[0].segment == Envelope::Segment::Decay; }); };
        const auto slowAttack = [](Rig& r) { r.pos("a.env1.attack", 0.6); };
        CHECK(with(3, attack, slowAttack) / with(0, attack, slowAttack) == Approx(std::exp2(3 * m)).epsilon(0.02));
        const auto fall = [](Rig& r)
        {
            r.run(0.1);
            r.off(60);
            r.step();
            const double from = r.voice().env[1].level;
            r.run(0.01);
            return -0.01 / std::log(r.voice().env[1].level / from);
        };
        const auto slowFall = [](Rig& r) { r.pos("a.env2.release", 0.7); };
        CHECK(with(4, fall, slowFall) / with(0, fall, slowFall) == Approx(std::exp2(3 * m)).epsilon(0.02));
        const auto second = [](Rig& r) { r.run(0.05); return cents(r.voice().frequency[1], r.voice().frequency[0]); };
        const auto third = [](Rig& r) { r.run(0.05); return cents(r.voice().frequency[2], r.voice().frequency[0]); };
        CHECK(with(6, second, plain) == Approx(25 * m).margin(0.01));
        CHECK(with(6, third, plain) == Approx(-25 * m).margin(0.01));
        const auto spread = [](Rig& r) { r.run(0.05); return r.voice().fc / 1000; };
        CHECK(std::log2(with(7, spread)) == Approx((m > 0 ? 2 : 0) * std::log2(with(0, spread))).margin(1e-6));
        const auto mix = [](Rig& r)
        {
            r.run(0.3);
            return correlation(r.left, r.right, 4800);
        };
        const auto chorus = [](Rig& r) { r.set("a.fx1.type", FxJ6Chorus1); };
        if (m < 0)
            CHECK(with(8, mix, chorus) == Approx(1).margin(1e-6)); // no effect left
        else
            CHECK(with(8, mix, chorus) < with(0, mix, chorus));
    }
}
