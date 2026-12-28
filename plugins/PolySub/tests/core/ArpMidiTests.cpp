// AC-A: arpeggiator and tempo; AC-C: the MIDI rules that live in the engine.

#include "Rig.h"

#include <map>
#include <set>

using namespace polysub;
using namespace polysub::test;

namespace
{
using Notes = std::vector<int>;

struct ArpNote
{
    int key = -1;
    double start = 0, end = -1; ///< exact sample positions
};

/** Records the notes that the arpeggiator plays on layer A. */
struct Recorder
{
    explicit Recorder(Rig& rig) : r(rig) {}
    void run(double seconds)
    {
        r.run(seconds, [this] { look(); });
    }
    void look()
    {
        const auto& arp = r.engine->arpeggiator();
        std::uint64_t newest = last;
        int key = -1;
        for (const auto& v : r.layer().voices)
            if (v.active && v.startOrder > newest)
            {
                newest = v.startOrder;
                key = v.key;
            }
        if (key >= 0)
        {
            last = newest;
            if (!notes.empty() && notes.back().end < 0)
                notes.back().end = arp.lastEnd;
            notes.push_back({ key, arp.stepStart, -1 });
        }
        else if (!notes.empty() && notes.back().end < 0)
        {
            bool down = false;
            for (const auto& v : r.layer().voices)
                down = down || (v.active && v.keyDown);
            if (!down)
                notes.back().end = arp.lastEnd;
        }
    }
    Notes keys() const
    {
        Notes k;
        for (const auto& n : notes)
            k.push_back(n.key);
        return k;
    }
    Rig& r;
    std::vector<ArpNote> notes;
    std::uint64_t last = 0;
};

int soundsDown(Rig& r)
{
    int n = 0;
    for (const auto& v : r.layer().voices)
        n += v.active && v.keyDown ? 1 : 0;
    return n;
}

Rig& arpeggio(Rig& r, double stepSeconds)
{
    return r.set("p.arp.on", 1).set("p.arp.sync", 0).set("p.arp.rate", 1 / stepSeconds).set("a.voice.count", 16).pos(
        "a.env2.release", 0);
}
} // namespace

TEST_CASE("AC-A1.1 the five modes")
{
    const Notes expected[4] = { { 60, 64, 67, 72, 76, 79 },
                                { 79, 76, 72, 67, 64, 60 },
                                { 60, 64, 67, 72, 76, 79, 76, 72, 67, 64 },
                                { 60, 64, 67, 72, 76, 79, 79, 76, 72, 67, 64, 60 } };
    for (int mode = 0; mode < 4; ++mode)
    {
        Rig r;
        arpeggio(r, 0.02).set("p.arp.mode", mode).set("p.arp.range", 2).start();
        for (const int key : { 60, 64, 67 })
            r.on(key);
        Recorder rec(r);
        rec.run(0.02 * static_cast<double>(2 * expected[mode].size()) + 0.01);
        auto twice = expected[mode];
        twice.insert(twice.end(), expected[mode].begin(), expected[mode].end());
        auto played = rec.keys();
        played.resize(twice.size());
        CAPTURE(mode);
        CHECK(played == twice);
    }
    Rig r;
    arpeggio(r, 0.02).set("p.arp.mode", 4).set("p.arp.range", 2).start();
    for (const int key : { 60, 64, 67 })
        r.on(key);
    Recorder rec(r);
    rec.run(12.0);
    REQUIRE(rec.notes.size() >= 600);
    std::map<int, int> counts;
    for (size_t i = 0; i < 600; ++i)
        ++counts[rec.notes[i].key];
    CHECK(counts.size() == 6);
    for (const auto& [key, n] : counts)
    {
        CHECK(std::set<int> { 60, 64, 67, 72, 76, 79 }.count(key) == 1);
        CHECK(n >= 50);
        CHECK(n <= 150);
    }
}

TEST_CASE("AC-A1.2 gate length")
{
    for (const double gate : { 50.0, 100.0 })
    {
        Rig r;
        arpeggio(r, 1).set("p.arp.sync", 1).set("p.arp.div", 11).set("p.arp.gate", gate).set("p.tempo", 120).start();
        r.on(60);
        r.on(64);
        Recorder rec(r);
        rec.run(1.05);
        REQUIRE(rec.notes.size() >= 4);
        for (size_t i = 0; i < 3; ++i)
        {
            const auto& n = rec.notes[i];
            if (gate < 100)
                CHECK(std::abs(n.end - n.start - 0.125 * 48000) <= 1);
            else
                CHECK(std::abs(n.end - rec.notes[i + 1].start) <= 1e-6);
        }
    }
    // At 100 % the new note starts first, so Solo hears a legato.
    Rig r;
    arpeggio(r, 0.05).set("p.arp.gate", 100).set("a.voice.mono", 1).set("a.voice.legato", 1).set("a.env1.sustain", 0);
    r.pos("a.env1.decay", 0.2).start();
    r.on(60);
    r.on(64);
    r.run(0.06);
    double top = 0;
    r.run(0.3, [&] { top = std::max(top, r.voice().env[0].level); });
    CHECK(top < 0.1);
}

TEST_CASE("AC-A1.3 switching, hold and latch")
{
    {
        Rig r;
        arpeggio(r, 0.05).set("p.arp.on", 0).start();
        r.on(60);
        r.on(64);
        r.run(0.1);
        CHECK(r.engine->numSounding() == 2);
        r.set("p.arp.on", 1);
        Recorder rec(r);
        rec.last = r.voice(1).startOrder;
        rec.run(0.21);
        CHECK(rec.keys() == Notes { 60, 64, 60, 64, 60 });
        int down = 0;
        for (const auto& v : r.layer().voices)
            down += v.active && v.keyDown ? 1 : 0;
        CHECK(down <= 1);

        r.cc(64, 127); // the pedal keeps the keys in the list ...
        r.off(60);
        r.off(64);
        rec.notes.clear();
        rec.run(0.2);
        REQUIRE(rec.notes.size() == 4);
        for (size_t i = 0; i < 3; ++i) // ... but does not hold the arpeggiator's notes
            CHECK(rec.notes[i].end - rec.notes[i].start == Approx(0.025 * 48000).margin(1));
        r.cc(64, 0);
        r.run(0.06);
        rec.notes.clear();
        rec.run(0.2);
        CHECK(rec.notes.empty());
    }
    Rig r;
    arpeggio(r, 0.05).set("p.arp.latch", 1).start();
    Recorder rec(r);
    r.on(60);
    r.on(64);
    rec.run(0.08);
    r.off(60);
    r.off(64);
    rec.notes.clear();
    rec.run(0.2);
    CHECK(rec.notes.size() == 4);
    r.on(72); // a new list
    rec.run(0.06);
    rec.notes.clear();
    rec.run(0.15);
    CHECK(rec.keys() == Notes { 72, 72, 72 });
    r.set("p.arp.on", 0);
    r.run(0.03);
    CHECK(r.engine->numSounding() == 0);
    r.run(0.2);
    CHECK(r.engine->numSounding() == 0);
}

TEST_CASE("AC-A2.1 the division list and the host grid")
{
    for (int division = 0; division < 17; ++division)
    {
        Rig r;
        arpeggio(r, 1).set("p.arp.sync", 1).set("p.arp.div", division).start();
        r.transport = { .hasTempo = true, .bpm = 120 };
        r.on(60);
        const double expected = divisionQuarters[division] * 0.5 * 48000;
        r.step();
        const auto& arp = r.engine->arpeggiator();
        const double first = arp.stepStart;
        while (arp.stepStart == first && r.time < 20)
            r.step();
        CAPTURE(division);
        CHECK(std::abs(arp.stepStart - first - expected) <= 1);
    }
    Rig r;
    arpeggio(r, 1).set("p.arp.sync", 1).set("p.arp.div", 12).start(); // 1/8T
    r.transport = { .hasTempo = true, .bpm = 97, .playing = true, .ppq = 0.1 };
    r.on(60);
    Recorder rec(r);
    const double samplesPerQuarter = 48000 * 60 / 97.0;
    rec.run(2);
    REQUIRE(rec.notes.size() > 8);
    for (const auto& n : rec.notes)
    {
        const double steps = (0.1 + n.start / samplesPerQuarter) * 3;
        CHECK(std::abs(steps - std::round(steps)) * samplesPerQuarter / 3 <= 1);
    }
    // A jump ends the sounding note.
    while (soundsDown(r) == 0)
        r.step();
    r.transport.ppq += 5.13;
    r.step();
    CHECK(soundsDown(r) == 0);
}

TEST_CASE("AC-A2.2 own tempo and free rate")
{
    {
        Rig r;
        arpeggio(r, 1).set("p.arp.sync", 1).set("p.arp.div", 8).set("p.tempo", 90).start();
        r.on(60);
        Recorder rec(r);
        rec.run(1.5);
        REQUIRE(rec.notes.size() >= 3);
        CHECK(std::abs(rec.notes[1].start - rec.notes[0].start - 48000 * 60 / 90.0) <= 1);
    }
    Rig r;
    arpeggio(r, 0.125).start();
    r.on(60);
    Recorder rec(r);
    rec.run(0.6);
    REQUIRE(rec.notes.size() >= 4);
    for (size_t i = 1; i < rec.notes.size(); ++i)
        CHECK(std::abs(rec.notes[i].start - rec.notes[i - 1].start - 6000) <= 1);

    // The lowest rate, that of the Polysix: 0.4 steps per second
    Rig slow;
    arpeggio(slow, 0.125).pos("p.arp.rate", 0).start();
    slow.on(60);
    Recorder steps(slow);
    steps.run(5.1);
    REQUIRE(steps.notes.size() == 3);
    for (size_t i = 1; i < 3; ++i)
        CHECK(std::abs(steps.notes[i].start - steps.notes[i - 1].start - 120000) <= 1);
}

TEST_CASE("AC-C2.1 the default CC map and how values are mapped")
{
    Rig r;
    r.settings.ccMap[20] = static_cast<std::int16_t>(idOf("a.osc1.style"));
    r.settings.ccMap[21] = static_cast<std::int16_t>(idOf("a.osc.sync"));
    r.settings.ccMap[22] = static_cast<std::int16_t>(idOf("a.osc1.semi"));
    r.set("a.flt.cutoff", 100).start();
    const std::pair<int, const char*> defaults[] = { { 7, "p.volume" },       { 74, "a.flt.cutoff" }, { 71, "a.flt.reso" },
                                                     { 73, "a.env2.attack" }, { 72, "a.env2.release" }, { 5, "a.glide.time" },
                                                     { 93, "a.fx1.mix" },     { 94, "a.dly.mix" } };
    const auto map = EngineSettings::defaultCcMap();
    CHECK(std::count_if(map.begin(), map.end(), [](auto v) { return v >= 0; }) == 8);
    for (const auto& [number, id] : defaults)
        CHECK(map[static_cast<size_t>(number)] == idOf(id));
    r.cc(74, 127);
    r.step();
    CHECK(r.engine->position(idOf("a.flt.cutoff")) == 1);
    REQUIRE(r.engine->numNotifications() == 1);
    CHECK(r.engine->notifications()[0].a == idOf("a.flt.cutoff"));

    const auto valueOf = [&](const char* id) { return r.engine->values().now[static_cast<size_t>(idOf(id))]; };
    std::map<int, int> counts;
    for (int n = 0; n < 128; ++n)
    {
        r.cc(20, n);
        r.cc(21, n);
        r.cc(22, n);
        r.step();
        CHECK(static_cast<int>(valueOf("a.osc1.style")) == n * 9 / 128);
        CHECK(static_cast<int>(valueOf("a.osc1.semi")) == n * 25 / 128 - 12);
        CHECK(static_cast<int>(valueOf("a.osc.sync")) == (n >= 64 ? 1 : 0));
        ++counts[static_cast<int>(valueOf("a.osc1.style"))];
    }
    CHECK(counts.size() == 9);
    for (const auto& c : counts)
        CHECK((c.second == 14 || c.second == 15));
    // Loading a patch leaves the map alone.
    r.engine->loadPatch(EnginePatch::init());
    r.run(0.05);
    r.cc(74, 0);
    r.step();
    CHECK(r.engine->position(idOf("a.flt.cutoff")) == 0);
}

TEST_CASE("AC-C3.1 soft takeover")
{
    Rig r;
    r.settings.softTakeover = true;
    r.settings.ccMap[20] = static_cast<std::int16_t>(idOf("a.flt.reso"));
    r.pos("a.flt.reso", 0.8).start();
    const auto position = [&] { return r.engine->position(idOf("a.flt.reso")); };
    const auto send = [&](int value)
    {
        r.cc(20, value);
        r.step();
    };
    send(20);
    CHECK(position() == Approx(0.8).margin(1e-6));
    send(40);
    CHECK(position() == Approx(0.8).margin(1e-6));
    send(105);
    CHECK(position() == Approx(105 / 127.0));
    send(110);
    CHECK(position() == Approx(110 / 127.0));
    r.pos("a.flt.reso", 0.2); // changed by something else: the controller has to pass again
    r.step();
    send(100);
    CHECK(position() == Approx(0.2).margin(1e-6));
    send(10);
    CHECK(position() == Approx(10 / 127.0));
}

TEST_CASE("AC-C4.1 bend, polyphonic pressure and release velocity")
{
    Rig r;
    r.pos("a.env2.release", 1).start();
    r.on(60);
    r.on(64);
    for (const auto& [value, bend] : { std::pair { 0, -1.0 }, std::pair { 8192, 0.0 }, std::pair { 16383, 1.0 } })
    {
        r.bend(value);
        r.step();
        CHECK(r.source(SrcBend) == bend);
    }
    r.send({ .kind = Event::Kind::PolyPressure, .a = 60, .b = 127 });
    r.step();
    CHECK(r.source(SrcPressure, 0) == 1);
    CHECK(r.source(SrcPressure, 1) == 0);
    r.send({ .kind = Event::Kind::ChannelPressure, .a = 64 });
    r.step();
    CHECK(r.source(SrcPressure, 0) == 1);
    CHECK(r.source(SrcPressure, 1) == Approx(64 / 127.0));
    CHECK(r.source(SrcReleaseVelocity, 0) == 0);
    r.off(60, 100);
    r.on(64, 0); // a note-on with velocity 0 is a key-up with 64
    r.step();
    CHECK(r.source(SrcReleaseVelocity, 0) == Approx(0.787).margin(0.001));
    CHECK(r.source(SrcReleaseVelocity, 1) == Approx(64 / 127.0));
}

TEST_CASE("AC-C5.1 velocity curves")
{
    const double expected[3] = { 0.710, 0.504, 0.254 };
    for (int curve = 0; curve < 3; ++curve)
    {
        Rig r;
        r.settings.velocityCurve = curve;
        r.start();
        r.on(60, 64);
        r.step();
        CHECK(r.source(SrcVelocity) == Approx(expected[curve]).margin(0.002));
    }
}

TEST_CASE("R-C1 reserved controllers and reset")
{
    int reserved = 0;
    for (int n = 0; n < 128; ++n)
        reserved += isReservedController(n) ? 1 : 0;
    CHECK(reserved == 14); // 0, 1, 4, 11, 32, 64, 120 to 127
    Rig r;
    r.start();
    r.on(60);
    r.cc(1, 127);
    r.cc(4, 127);
    r.cc(11, 127);
    r.bend(0);
    r.send({ .kind = Event::Kind::ChannelPressure, .a = 127 });
    r.step();
    CHECK(r.source(SrcWheel) == 1);
    CHECK(r.source(SrcPedal2) == 1);
    r.cc(121, 0);
    r.step();
    for (const int s : { SrcWheel, SrcPedal1, SrcPedal2, SrcBend, SrcPressure })
        CHECK(r.source(s) == 0);
}

TEST_CASE("F-2 loading a patch fades, frees everything and then plays the new one")
{
    Rig r;
    r.set("a.dly.on", 1).set("a.dly.mix", 1).pos("a.env2.release", 1).set("a.flt.cutoff", 300).start();
    r.on(60);
    r.run(0.6);
    r.clearAudio();
    auto next = EnginePatch::init();
    next.positions[static_cast<size_t>(idOf("a.osc1.feet"))] = 1;
    r.engine->loadPatch(next);
    r.run(0.05);
    CHECK(largestStep(r.left) < 0.02);
    CHECK(peak(r.left, static_cast<size_t>(0.010 * 48000)) == 0);
    CHECK(r.engine->numSounding() == 0);
    CHECK(r.engine->position(idOf("a.osc1.feet")) == 1);
    r.on(60);
    r.run(0.1);
    CHECK(peak(r.left) > 0.05);
}
