// AC-P3.1 (contents), AC-X2: the factory bank and the signature checks of Appendix A; value texts.

#include "Patch.h"
#include "Rig.h"
#include "Upgrade.h"

using namespace polysub;
using namespace polysub::test;

namespace
{
struct Positions : PositionSource
{
    explicit Positions(const EnginePatch& p) : patch(p) {}
    double position(int i) const override { return patch.positions[static_cast<size_t>(i)]; }
    EnginePatch patch;
};

double valueOf(const Patch& p, const std::string& id)
{
    return Positions(p.sound).value(idOf(id));
}

/** Level of the output without any oscillator, two seconds after a key press. */
double howl(const Patch& p, double reso)
{
    Rig r;
    r.patch = p.sound;
    for (const char* id : { "osc1.level", "osc2.level", "osc3.level", "sub.level", "noise.level" })
        r.set(std::string("a.") + id, 0).set(std::string("b.") + id, 0);
    r.set("a.flt.reso", reso).set("b.flt.reso", reso).set("a.fx1.type", 0).set("a.env2.sustain", 1).start();
    r.on(60);
    auto& t = r.tap();
    r.run(3);
    return decibels(peak(t.filter, t.filter.size() - 48000));
}

double sideBySide(const Patch& p)
{
    Rig r;
    r.patch = p.sound;
    r.start();
    r.on(48);
    r.on(55);
    r.run(3);
    return correlation(r.left, r.right, 4800);
}
} // namespace

TEST_CASE("AC-P3.1 the factory bank holds the sixty-four presets")
{
    const std::vector<std::pair<std::string, std::string>> presets {
        { "Init", "Other" },
        { "J8 Pure", "Brass" },
        { "J6 Pure", "Pad" },
        { "P5 Pure", "Keys" },
        { "OB Pure", "Brass" },
        { "M12 Pure", "Pad" },
        { "CS Pure", "Strings" },
        { "MM Pure", "Bass" },
        { "P6 Pure", "Strings" },
        { "PS Pure", "Organ" },
        { "Juno into OB", "Pad" },
        { "Twin DCO", "Keys" },
        { "Three makers", "Lead" },
        { "Moog ensemble", "Strings" },
        { "Prophet sync delay", "Lead" },
        { "PS resonator pad", "Pad" },
        { "Juno pluck", "Pluck" },
        { "Cross-mod bell", "Bell" },
        { "Polysix arpeggio", "Sequence" },
        { "Ring mod drone", "Effect" },
        { "Solo glide bass", "Bass" },
        { "Shared unison lead", "Lead" },
        { "CS brass swell", "Brass" },
        { "Prophet clav", "Keys" },
        { "Matrix phase pad", "Pad" },
        { "Juno strings", "Strings" },
        { "Juno organ", "Organ" },
        { "Split bass and pad", "Other" },
        { "J8 strings", "Strings" },
        { "J8 poly keys", "Keys" },
        { "Wolf run", "Sequence" },
        { "Six-octave growl", "Effect" },
        { "J6 bass", "Bass" },
        { "J6 stab", "Keys" },
        { "After hours pad", "Pad" },
        { "Sub ocean", "Pad" },
        { "P5 brass", "Brass" },
        { "P5 pulse pad", "Pad" },
        { "Go-getter sync", "Lead" },
        { "Poly-Mod clang", "Bell" },
        { "OB strings", "Strings" },
        { "OB bass", "Bass" },
        { "Leap brass", "Brass" },
        { "Two-pole bloom", "Pad" },
        { "M12 glass keys", "Keys" },
        { "M12 brass", "Brass" },
        { "Expanding stack", "Lead" },
        { "Modulation maze", "Effect" },
        { "CS flute", "Lead" },
        { "CS funky keys", "Keys" },
        { "Neon rain brass", "Brass" },
        { "Pressure choir", "Pad" },
        { "MM strings", "Strings" },
        { "MM brass", "Brass" },
        { "Pastel night", "Lead" },
        { "Triple overdrive", "Bass" },
        { "P6 brass", "Brass" },
        { "P6 phaser keys", "Keys" },
        { "Thyme stab", "Pluck" },
        { "One-oscillator orchestra", "Strings" },
        { "PS strings", "Strings" },
        { "PS wooden keys", "Keys" },
        { "Tokyo sparks", "Pluck" },
        { "Speaking resonators", "Pad" },
    };
    REQUIRE(factoryBank().size() == presets.size());
    for (size_t i = 0; i < presets.size(); ++i)
    {
        const auto& p = factoryBank()[i];
        CHECK(p.name == presets[i].first);
        CHECK(p.category == presets[i].second);
        CHECK(p.author == "PolySub");
        CHECK(p.comment.empty() == (i < 16));
        CHECK(cleanText(p.comment, maxCommentLength) == p.comment);
    }
    CHECK(factoryBank()[0].sound.positions == EnginePatch::init().positions);
    for (const auto& category : categoryLabels()) // something to hear under every chip of the browser
        CHECK(std::any_of(factoryBank().begin(), factoryBank().end(), [&](const Patch& p) { return p.category == category; }));

    const auto value = [](int preset, const char* id) { return valueOf(factoryBank()[static_cast<size_t>(preset)], id); };
    CHECK(value(1, "a.flt.cutoff") == Approx(800));
    CHECK(value(2, "a.env2.sustain") == Approx(0.6));
    CHECK(value(3, "a.osc2.fine") == Approx(8));
    // The times and rates that the ranges of 1.1.0 gave this recipe
    const auto positionIn = [](size_t preset, const std::string& id)
    { return factoryBank()[preset].sound.positions[static_cast<size_t>(findParam(id))]; };
    const auto position = [&](const char* id) { return positionIn(5, id); };
    const auto old = [](double a, double b, double x) { return Approx(a * std::pow(b / a, x)).epsilon(1e-3); };
    CHECK(envAttackTime(4, position("a.env1.attack")) == old(0.001, 20, 0.35));
    CHECK(envDecayTime(4, position("a.env1.decay")) == old(0.001, 20, 0.6));
    CHECK(envDecayTime(4, position("a.env1.release")) == old(0.001, 20, 0.5));
    CHECK(envAttackTime(4, position("a.env2.attack")) == old(0.001, 20, 0.3));
    CHECK(envDecayTime(4, position("a.env2.release")) == old(0.001, 20, 0.5));
    CHECK(lfoRateHz(4, position("a.lfo1.rate")) == old(0.05, 40, 0.75));
    CHECK(lfoRateHz(4, position("a.lfo2.rate")) == old(0.05, 40, 0.75));
    for (const size_t preset : { 9u, 15u }) // PS Pure and PS resonator pad, whose cutoff follows LFO 1
        CHECK(lfoRateHz(8, positionIn(preset, "a.lfo1.rate")) == old(0.1, 100, 0.75));
    for (const char* id : { "a.lfo2.rate", "b.lfo2.rate" }) // the pulse width of CS Pure
        CHECK(lfoRateHz(5, positionIn(6, id)) == old(0.7, 60, 0.1));
    for (const std::string e : { "a.env1.", "a.env2." })
    {
        CHECK(envAttackTime(3, positionIn(4, e + "attack")) == Approx(0.0017)); // 1.6 and 1.2 ms before
        CHECK(envDecayTime(3, positionIn(4, e + "decay")) == old(0.002, 15, 0.55));
        CHECK(envDecayTime(3, positionIn(4, e + "release")) == old(0.002, 15, 0.5));
    }
    CHECK(value(6, "b.layer.detune") == Approx(8));
    CHECK(value(6, "a.layer.detune") == Approx(0));
    CHECK(value(7, "a.osc3.fine") == Approx(-7));
    CHECK(value(9, "a.res.depth") == Approx(0.3));
    CHECK(value(10, "a.env1.style") == 5);
    CHECK(value(13, "a.fx1.type") == static_cast<double>(FxP6Ensemble));
    for (const int preset : { 8, 13 }) // at the speed of the original
        CHECK(fxRateHz(FxP6Ensemble, value(preset, "a.fx1.speed")) == Approx(0.184).epsilon(0.01));
    CHECK(value(14, "a.xmod.envAmt") == Approx(0.4));
    CHECK(value(15, "a.env2.release") == Approx(0.55));
}

namespace
{
const Patch& sound(const std::string& name)
{
    const auto& bank = factoryBank();
    const auto found = std::find_if(bank.begin(), bank.end(), [&](const Patch& p) { return p.name == name; });
    REQUIRE(found != bank.end());
    return *found;
}

/** Loudest 0.4 s of the stereo output in LUFS (ITU-R BS.1770, momentary; the coefficients are those for 48 kHz). */
double loudest(const Rig& r)
{
    const auto weigh = [](const std::vector<float>& x)
    {
        std::vector<double> y(x.begin(), x.end());
        for (const auto& c : { std::array { 1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585 },
                               std::array { 1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621 } })
        {
            double s1 = 0, s2 = 0;
            for (auto& v : y)
            {
                const double out = c[0] * v + s1;
                s1 = c[1] * v - c[3] * out + s2;
                s2 = c[2] * v - c[4] * out;
                v = out;
            }
        }
        return y;
    };
    const auto left = weigh(r.left), right = weigh(r.right);
    constexpr size_t hop = 4800, window = 4 * hop;
    double most = 0;
    for (size_t from = 0; from + window <= left.size(); from += hop)
    {
        double sum = 0;
        for (size_t i = from; i < from + window; ++i)
            sum += left[i] * left[i] + right[i] * right[i];
        most = std::max(most, sum / static_cast<double>(window));
    }
    return -0.691 + 10 * std::log10(most + 1e-15);
}
} // namespace

TEST_CASE("AC-P3.2 the factory presets are equally loud and stay below the limiter")
{
    const auto& bank = factoryBank();
    for (size_t i = 1; i < bank.size(); ++i) // without Init, which is all defaults
    {
        const auto& p = bank[i];
        CAPTURE(p.name);
        const bool solo = valueOf(p, "a.voice.mono") == 1;
        Rig r;
        r.patch = p.sound;
        r.start();
        for (const int key : solo ? std::vector { 36 } : std::vector { 48, 55, 60, 64 })
            r.on(key, 100);
        r.run(5);
        const double target = solo ? -21 : p.name == "Prophet clav" ? -20.5 : p.name == "Tokyo sparks" ? -22 : -18;
        CHECK(loudest(r) == Approx(target).margin(0.7));

        Rig full;
        full.patch = p.sound;
        full.start();
        for (const int key : { 36, 43, 48, 52, 55, 60, 64, 67 })
            full.on(key, 127);
        full.run(5);
        CHECK(allFinite(full.left));
        CHECK(full.engine->takeLimiterGain() == 1);
    }
}

TEST_CASE("AC-P3.3 the further sounds do what they are there for")
{
    Rig r;
    const auto play = [&r](const char* name, std::initializer_list<int> keys, double seconds)
    {
        r.patch = sound(name).sound;
        r.start();
        for (const int key : keys)
            r.on(key, 100);
        r.run(seconds);
    };
    SECTION("the bell is in tune with its key, although cross-modulation raises the mean pitch")
    {
        const int key = GENERATE(48, 60, 72, 84);
        CAPTURE(key);
        r.patch = sound("Cross-mod bell").sound;
        r.set("a.voice.variation", 0).start();
        r.on(key);
        r.run(1.5);
        CHECK(cents(strongest(r.left, r.fs, 4800, 65536), 440 * std::exp2((key - 69) / 12.0)) == Approx(0).margin(3));
    }
    SECTION("the arpeggio plays one note at a time")
    {
        play("Polysix arpeggio", { 48, 52, 55 }, 0);
        std::bitset<128> played;
        size_t most = 0;
        const auto isHeld = [](size_t key) { return key == 48 || key == 52 || key == 55; };
        r.run(1.5,
              [&]
              {
                  std::bitset<128> now; // the keys the arpeggiator adds to the held ones
                  for (size_t key = 0; key < 128; ++key)
                      now[key] = r.engine->pressedKeys()[key] != 0 && !isHeld(key);
                  most = std::max(most, now.count());
                  played |= now;
              });
        CHECK(most == 1);
        CHECK(played.count() == 3); // the same three keys an octave higher
    }
    SECTION("the solo bass has one voice")
    {
        play("Solo glide bass", { 36, 43, 48 }, 0.5);
        CHECK(r.engine->numSounding() == 1);
    }
    SECTION("one key gets all voices of the lead")
    {
        play("Shared unison lead", { 60 }, 0.5);
        CHECK(r.engine->numSounding() == 8);
    }
    SECTION("the split plays the bass below C4 and the pad from C4 upwards")
    {
        play("Split bass and pad", { 36, 60 }, 0.5);
        CHECK(r.engine->layer(0).numSounding() == 1);
        CHECK(r.engine->layer(1).numSounding() == 1);
    }
}

TEST_CASE("AC-P3.4 every original has four sounds of its own")
{
    SECTION("they have its character throughout")
    {
        for (size_t i = 0; i < 36; ++i)
        {
            const auto& p = factoryBank()[28 + i];
            CAPTURE(p.name);
            const Positions all(p.sound);
            CHECK(commonStyle(all, 0) == static_cast<int>(i / 4));
            if (valueOf(p, "p.keyMode") != 0)
                CHECK(commonStyle(all, 1) == static_cast<int>(i / 4));
        }
    }
    SECTION("the sync lead and the end of the Poly-Mod bell are in tune with their key")
    {
        const auto* name = GENERATE("Go-getter sync", "Poly-Mod clang");
        const int key = GENERATE(48, 60, 72);
        CAPTURE(name, key);
        Rig r;
        r.patch = sound(name).sound;
        r.set("a.voice.variation", 0).start();
        r.on(key);
        r.run(3.5);
        const double hz = 440 * std::exp2((key - 69) / 12.0);
        const double partial = strongest(r.left, r.fs, 96000, 65536) / hz;
        CHECK(std::round(partial) >= 1);
        CHECK(1200 * std::log2(partial / std::round(partial)) == Approx(0).margin(3));
    }
    SECTION("one key gets six voices of the stack")
    {
        Rig r;
        r.patch = sound("Expanding stack").sound;
        r.start();
        r.on(60);
        r.run(0.5);
        CHECK(r.engine->numSounding() == 6);
    }
}

TEST_CASE("AC-X2.1 the recipes carry their style and pass their signature checks")
{
    for (int s = 0; s < numStyles; ++s)
    {
        const auto& p = recipe(s);
        const Positions all(p.sound);
        const auto e = styleEffects(s);
        CAPTURE(p.name);
        CHECK(commonStyle(all, 0) == s);
        CHECK(characterSummary(p.sound) == "all " + styleLabels()[static_cast<size_t>(s)]);
        CHECK(valueOf(p, "a.ring.on") == (e.ring ? 1 : 0));
        CHECK(valueOf(p, "a.res.on") == (e.resonators ? 1 : 0));
        CHECK(valueOf(p, "a.fx1.type") == e.fx1);
        CHECK(valueOf(p, "a.fx2.type") == e.fx2);
        CHECK(valueOf(p, "a.dly.on") == 0);
    }
    const auto count = [](Style s) { return valueOf(recipe(static_cast<int>(s)), "a.voice.count"); };
    const auto& j8 = recipe(0);
    CHECK(valueOf(j8, "a.osc2.fine") - valueOf(j8, "a.osc1.fine") == Approx(6));
    CHECK(howl(j8, 1) < -80);

    const auto& j6 = recipe(1);
    CHECK(valueOf(j6, "a.osc2.level") == 0);
    CHECK(valueOf(j6, "a.osc3.level") == 0);
    {
        Rig r;
        r.patch = j6.sound;
        r.set("a.voice.variation", 100).start();
        for (int i = 0; i < 6; ++i)
            r.on(60);
        r.on(64);
        r.run(0.1);
        CHECK(cents(r.voice(0).frequency[0], 440 * std::exp2(-0.75)) == Approx(0).margin(1e-6));
    }
    CHECK(sideBySide(j6) < 0.9);
    CHECK(howl(j6, 1) > -50);

    CHECK(count(Style::P5) == 5);
    CHECK(howl(recipe(2), 0.75) > -50);
    CHECK(howl(recipe(2), 0.6) < -80);

    const auto& ob = recipe(3);
    CHECK(resolveFilter(3, static_cast<int>(valueOf(ob, "a.flt.mode"))).core == FilterCore::Svf);
    CHECK((valueOf(ob, "a.noise.level") == 0 || valueOf(ob, "a.noise.color") == 1)); // the OB-Xa has pink noise
    {
        Rig r;
        r.patch = ob.sound;
        r.start();
        for (int i = 0; i < 8; ++i)
            r.on(48 + i);
        r.run(0.3);
        std::vector<double> positions;
        for (int v = 0; v < 8; ++v)
            positions.push_back(static_cast<double>(r.voice(v).last[ChLeft] / r.voice(v).last[ChRight]));
        std::sort(positions.begin(), positions.end());
        for (size_t i = 1; i < 8; ++i)
            CHECK(positions[i] > positions[i - 1] * 1.01);
        double levels[2];
        for (int i = 0; i < 2; ++i)
        {
            Rig one;
            one.patch = ob.sound;
            one.set("a.flt.reso", i == 0 ? 0 : 0.8).start();
            one.on(48);
            one.run(1);
            levels[i] = rms(one.left);
        }
        CHECK(levels[1] > levels[0]);
    }

    CHECK(count(Style::M12) == 12);
    CHECK(envAttackTarget(4) == 0);
    int used = 0;
    for (int n = 0; n < numSlots; ++n)
        used += Positions(recipe(4).sound).choice(lp::mx(n, lp::SlotSrc)) != 0 ? 1 : 0;
    CHECK(used == 4);

    {
        Rig r;
        r.patch = recipe(5).sound;
        r.set("a.voice.variation", 0).set("b.voice.variation", 0).start();
        r.on(60);
        r.run(0.02);
        CHECK(r.layer(0).numSounding() == 1);
        CHECK(r.layer(1).numSounding() == 1);
        CHECK(cents(r.voice(0, 1).frequency[0], r.voice(0, 0).frequency[0]) == Approx(8).margin(0.01));
        const double fc = r.voice().fc, fh = r.voice().fh;
        r.run(0.05);
        CHECK(r.voice().fc / fc == Approx(r.voice().fh / fh).epsilon(0.001));
        CHECK(std::abs(std::log2(r.voice().fc / fc)) > 0.1); // the envelope moves both
        r.on(64);
        r.run(1);
        const double low = r.voice(0).fc, high = r.voice(1).fc;
        r.send({ .kind = Event::Kind::PolyPressure, .a = 64, .b = 127 });
        r.run(0.1);
        CHECK(r.voice(0).fc == Approx(low).epsilon(0.01));
        CHECK(r.voice(1).fc == Approx(2 * high).epsilon(0.02));
    }
    CHECK(howl(recipe(5), 1) < -80);

    CHECK(count(Style::MM) == 6);
    {
        Rig r;
        r.patch = recipe(6).sound;
        r.start();
        r.on(48);
        auto& t = r.tap();
        r.run(3);
        CHECK(peak(t.highpass) > 1.3); // the mixer clips
        CHECK(peak(t.highpass) < 1.6);
        for (int o = 0; o < 3; ++o)
            CHECK(peak(t.osc[o]) > 0.9);
    }

    CHECK(valueOf(recipe(7), "a.osc2.level") + valueOf(recipe(7), "a.osc3.level") == 0);
    CHECK(sideBySide(recipe(7)) < 0.9);
    CHECK(howl(recipe(7), 1) > -50);

    CHECK(count(Style::PS) == 16);
    CHECK(howl(recipe(8), 1) < -80);
}

TEST_CASE("AC-X2.2 the J8 recipe with all characters set to J6")
{
    auto p = recipe(0);
    forAllStyles(0, static_cast<int>(Style::J6), [&](int i, double x) { p.sound.positions[static_cast<size_t>(i)] = x; });
    p.set("a.osc2.level", 0);
    CHECK(howl(p, 1) > -50);
    CHECK(howl(recipe(0), 1) < -80);
    CHECK(valueOf(p, "a.fx1.type") == static_cast<double>(FxJ6Chorus1));
    CHECK(oscStyle(static_cast<int>(valueOf(p, "a.osc1.style"))).spread == 0);
}

TEST_CASE("R-U4 value texts and typed values")
{
    Positions all(EnginePatch::init());
    const auto text = [&](const char* id, double x) { return valueText(idOf(id), x, all); };
    const auto choose = [&](const char* id, double v)
    { all.patch.positions[static_cast<size_t>(idOf(id))] = paramInfo(idOf(id)).positionOf(v); };
    CHECK(text("a.env1.attack", 0.5) == "77.5 ms");
    CHECK(text("a.env1.attack", 1) == "6.00 s");
    choose("a.env1.style", 5);
    CHECK(text("a.env1.attack", 0.5) == "31.6 ms");
    CHECK(text("a.flt.cutoff", 0.5) == "632 Hz");
    CHECK(text("a.flt.cutoff", 1) == "20.0 kHz");
    CHECK(text("a.osc.lfoDepth", 0.5) == "1.50 st");
    CHECK(text("a.osc.lfoDepth", 0.3) == "32.4 cents");
    choose("a.osc.lfoCurve", 2);
    CHECK(text("a.osc.lfoDepth", 0.5) == "3.00 st");
    CHECK(text("a.osc1.fine", 0.75) == "+25.0 cents");
    CHECK(text("a.osc1.fine", 0.5) == "0.00 cents");
    CHECK(text("p.split", 60 / 127.0) == "C4");
    CHECK(text("a.fx1.speed", 0.5) == "50.0 %");
    choose("a.fx1.type", FxCsChorus);
    CHECK(text("a.fx1.speed", 0.5) == "0.45 Hz");
    choose("a.fx1.type", FxCsTremolo);
    CHECK(text("a.fx1.speed", 1) == "17.9 Hz");
    choose("a.fx1.type", FxCsChorus);
    CHECK(text("a.osc1.feet", 0.5) == "8\xe2\x80\xb2");
    CHECK(text("a.lfo1.delay", 0) == "0.00 ms");
    CHECK(text("a.lfo1.delay", 1) == "4.00 s silent");
    choose("a.lfo1.style", static_cast<double>(Style::OB));
    CHECK(text("a.lfo1.delay", 1) == "5.00 s to full");

    const auto parse = [&](const char* id, const char* typed) { return parseValue(idOf(id), typed, all); };
    CHECK(paramInfo(idOf("a.flt.cutoff")).valueAt(*parse("a.flt.cutoff", "440 Hz")) == Approx(440));
    CHECK(paramInfo(idOf("a.flt.cutoff")).valueAt(*parse("a.flt.cutoff", "1,5 kHz")) == Approx(1500));
    CHECK_FALSE(parse("a.flt.cutoff", "loud").has_value());
    CHECK_FALSE(parse("a.flt.cutoff", "3 dB").has_value());
    CHECK(fxRateHz(FxCsChorus, *parse("a.fx1.speed", "2 Hz")) == Approx(2));
    CHECK(*parse("a.osc.lfoDepth", "3 st") == Approx(0.5));
    CHECK(lfoDelaySeconds(static_cast<int>(Style::OB), *parse("a.lfo1.delay", "2 s")) == Approx(2));
    CHECK(lfoDelaySeconds(static_cast<int>(Style::OB), *parse("a.lfo1.delay", "300 ms to full")) == Approx(0.3));
    CHECK_FALSE(parse("a.env1.attack", "2 s silent").has_value());
    CHECK(paramInfo(idOf("p.split")).valueAt(*parse("p.split", "F#3")) == 54);
    CHECK(valueText(idOf("a.flt.mode"), paramInfo(idOf("a.flt.mode")).positionOfIndex(3), all) == "Low-pass 24 dB/oct");
    CHECK(paramInfo(idOf("a.flt.mode")).indexAt(*parse("a.flt.mode", "high-pass 18 + low-pass 6 dB/oct")) == 12);
    CHECK(paramInfo(idOf("a.flt.mode")).indexAt(*parse("a.flt.mode", "BP2")) == 7); // the short names of the preset files as well
    // Every text that the interface shows can be typed again.
    for (int i = 0; i < numParams; ++i)
        for (const double x : { 0.0, 0.2, 0.5, 0.8, 1.0 })
        {
            all.patch.positions[static_cast<size_t>(i)] = x;
            const auto shown = valueText(i, x, all);
            const auto back = parseValue(i, shown, all);
            CAPTURE(paramInfo(i).id, x, shown);
            REQUIRE(back.has_value());
            CHECK(valueText(i, *back, all) == shown);
            all.patch.positions[static_cast<size_t>(i)] = paramInfo(i).defaultPosition;
        }
}

TEST_CASE("AC-P1.1 reading preset files")
{
    Patch p;
    const char* text = R"({"format": "polysub-patch", "version": 1, "meta": {"name": "  Caf\u00e9 \ud83c\udfb9 ", "category": "Pad"},
        "params": {"a.no.such": 3, "a.flt.cutoff": 90000, "a.flt.mode": "LP9", "a.osc1.saw": false, "a.osc1.feet": 4,
                   "a.flt.reso": 0.25, "p.keyMode": "Split"}, "chord": {"a": [7, 0, 3, 3, 40], "b": "x"}, "more": [1, {}]})";
    REQUIRE(readPreset(text, p) == PresetResult::Loaded);
    CHECK(p.name == "Caf\xc3\xa9 \xf0\x9f\x8e\xb9");
    CHECK(p.category == "Pad");
    CHECK(p.author.empty());
    CHECK(valueOf(p, "a.flt.cutoff") == Approx(20000));
    CHECK(valueOf(p, "a.flt.mode") == 3); // LP4
    CHECK(writePreset(p).find("\"a.flt.mode\": \"LP4\"") != std::string::npos); // the short name, not the one on the screen
    CHECK(valueOf(p, "a.osc1.saw") == 0);
    CHECK(valueOf(p, "a.osc1.feet") == 2);
    CHECK(valueOf(p, "a.flt.reso") == Approx(0.25));
    CHECK(valueOf(p, "p.keyMode") == 2);
    CHECK(p.sound.chords[0] == makeChord({ 0, 3, 7 }));
    CHECK(p.sound.chords[1] == Chord {});

    CHECK(valueOf(p, "a.fx1.j6Motion") == 0); // not in files of 1.1.0
    CHECK(valueOf(p, "a.hpf.j6Step") == 0);
    CHECK(valueOf(p, "a.fx1.p6Output") == 0);
    CHECK(valueOf(p, "a.osc.constantSum") == 0);

    const auto before = p.sound.positions;
    const auto read = [&p](const char* t) { return readPreset(t, p); };
    CHECK(read("") == PresetResult::NotAPreset);
    CHECK(read("{") == PresetResult::NotAPreset);
    CHECK(read("[1, 2,]") == PresetResult::NotAPreset);
    CHECK(read(R"({"format": "other", "version": 1})") == PresetResult::NotAPreset);
    CHECK(read(R"({"format": "polysub-patch"})") == PresetResult::NotAPreset);
    CHECK(read(R"({"format": "polysub-patch", "version": 4})") == PresetResult::Newer);
    CHECK(read("{\"format\": \"polysub-patch\", \"version\": 1, \"x\": \"\xff\"}") == PresetResult::NotAPreset);
    CHECK(p.sound.positions == before);
}

TEST_CASE("AC-P1.2 presets of format version 1 keep their times and rates")
{
    // What the ranges of version 1.1.0 gave at a position. The ranges may have changed since, the sound not.
    const auto old = [](double a, double b, double x) { return a * std::pow(b / a, x); };
    struct Row
    {
        const char* id;
        const char* law; ///< parameter that carries the style or the effect type
        const char* choice;
        double a, b;
        std::function<double(int, double)> now;
    };
    const Row rows[] = {
        { "a.env1.attack", "a.env1.style", "M12", 0.001, 20, envAttackTime },
        { "b.env5.decay", "b.env5.style", "M12", 0.001, 20, envDecayTime },
        { "a.env2.release", "a.env2.style", "M12", 0.001, 20, envDecayTime },
        { "a.env1.attack", "a.env1.style", "OB", 0.001, 10, envAttackTime },
        { "a.env3.release", "a.env3.style", "OB", 0.002, 15, envDecayTime },
        { "a.env1.attack", "a.env1.style", "J8", 0.001, 6, envAttackTime },
        { "a.lfo1.rate", "a.lfo1.style", "M12", 0.05, 40, lfoRateHz },
        { "b.lfo2.rate", "b.lfo2.style", "CS", 0.7, 60, lfoRateHz },
        { "a.lfo1.rate", "a.lfo1.style", "PS", 0.1, 100, lfoRateHz },
        { "a.fx1.speed", "a.fx1.type", "P6 Ensemble", 0.3, 1.2, fxRateHz },
        { "b.fx2.speed", "b.fx2.type", "J6 Chorus I", 0.513 / 2, 0.513 * 2, fxRateHz },
    };
    for (const auto& row : rows)
        for (const double x : { 0.3, 0.5, 0.8 })
        {
            INFO(row.id << " with " << row.choice << " at " << x);
            const auto text = "{\"format\": \"polysub-patch\", \"version\": 1, \"params\": {\"" + std::string(row.id)
                              + "\": " + std::to_string(x) + ", \"" + row.law + "\": \"" + row.choice + "\"}}";
            Patch p;
            REQUIRE(readPreset(text, p) == PresetResult::Loaded);
            const auto position = p.sound.positions[static_cast<size_t>(findParam(row.id))];
            CHECK(row.now(p.choice(findParam(row.law)), position) == Approx(old(row.a, row.b, x)).epsilon(1e-6));
            // The number of a file of today is taken as it is.
            const auto today = text.substr(0, text.find("1, ")) + std::to_string(formatVersion) + text.substr(text.find("1, ") + 1);
            REQUIRE(readPreset(today, p) == PresetResult::Loaded);
            CHECK(p.sound.positions[static_cast<size_t>(findParam(row.id))] == Approx(x));
        }

    // The ends of the old ranges. What today's range cannot reach goes to its end.
    struct End
    {
        Style style;
        const char* id;
        const char* law;
        double from, value;
        double (*now)(int, double);
    };
    for (const auto& end : { End { Style::M12, "a.env2.attack", "a.env2.style", 0, 0.001, envAttackTime },
                             End { Style::M12, "a.env2.attack", "a.env2.style", 1, 16, envAttackTime },
                             End { Style::M12, "a.env2.decay", "a.env2.style", 1, 20, envDecayTime },
                             End { Style::M12, "b.env1.release", "b.env1.style", 1, 20, envDecayTime },
                             End { Style::M12, "a.lfo3.rate", "a.lfo3.style", 0, 0.05, lfoRateHz },
                             End { Style::M12, "a.lfo3.rate", "a.lfo3.style", 1, 25, lfoRateHz },
                             End { Style::CS, "a.lfo2.rate", "a.lfo2.style", 0, 0.7, lfoRateHz },
                             End { Style::CS, "a.lfo2.rate", "a.lfo2.style", 1, 60, lfoRateHz },
                             End { Style::PS, "b.lfo5.rate", "b.lfo5.style", 0, 0.1, lfoRateHz },
                             End { Style::PS, "b.lfo5.rate", "b.lfo5.style", 1, 100, lfoRateHz },
                             End { Style::OB, "a.env2.attack", "a.env2.style", 0, 0.0017, envAttackTime },
                             End { Style::OB, "a.env2.attack", "a.env2.style", 1, 10, envAttackTime },
                             End { Style::OB, "a.env2.decay", "a.env2.style", 0, 0.006, envDecayTime },
                             End { Style::OB, "b.env1.release", "b.env1.style", 0, 0.006, envDecayTime },
                             End { Style::OB, "b.env1.release", "b.env1.style", 1, 15, envDecayTime } })
    {
        INFO(styleLabels()[static_cast<size_t>(end.style)] << " " << end.id << " from " << end.from);
        Patch p;
        const auto text = "{\"format\": \"polysub-patch\", \"version\": 1, \"params\": {\"" + std::string(end.law)
                          + "\": \"" + styleLabels()[static_cast<size_t>(end.style)] + "\", \"" + end.id
                          + "\": " + std::to_string(end.from) + "}}";
        REQUIRE(readPreset(text, p) == PresetResult::Loaded);
        CHECK(end.now(static_cast<int>(end.style), p.sound.positions[static_cast<size_t>(findParam(end.id))])
              == Approx(end.value).epsilon(1e-6));
    }

    // These store their value, so a file needs no conversion.
    Patch p;
    REQUIRE(readPreset(R"({"format": "polysub-patch", "version": 1, "params": {"a.ring.speed": 40, "p.arp.rate": 3}})", p)
            == PresetResult::Loaded);
    CHECK(valueOf(p, "a.ring.speed") == Approx(40));
    CHECK(valueOf(p, "p.arp.rate") == Approx(3));

    // What the engine makes of an old file: the LFO at 0.1 * 1000^0.75 = 17.78 Hz and at 0.7 * (60 / 0.7)^0.75 = 19.72 Hz
    for (const auto& [style, hz] : { std::pair { "PS", 17.783 }, { "CS", 19.719 } })
    {
        CAPTURE(style);
        const auto text = R"({"format": "polysub-patch", "version": 1, "params": {"a.lfo1.style": ")" + std::string(style)
                          + R"(", "a.lfo1.rate": 0.75}})";
        REQUIRE(readPreset(text, p) == PresetResult::Loaded);
        Rig r;
        r.patch = p.sound;
        r.pos("a.flt.lfoDepth", 0.5).start();
        int cycles = 0;
        double first = 0, last = 0;
        r.run(4,
              [&]
              {
                  if (!r.layer().layerLfo[0].wrapped)
                      return;
                  last = r.time;
                  if (cycles++ == 0)
                      first = r.time;
              });
        CHECK((cycles - 1) / (last - first) == Approx(hz).epsilon(1e-3));
    }
    // The ring modulator of an old file, heard as the distance of its two tones from the note
    REQUIRE(readPreset(R"({"format": "polysub-patch", "version": 1, "params": {"a.ring.on": true, "a.ring.depth": 1,
                           "a.ring.speed": 38.73, "a.osc1.saw": false, "a.osc1.sine": true}})", p)
            == PresetResult::Loaded);
    Rig r;
    r.patch = p.sound;
    r.set("a.voice.variation", 0).start();
    r.on(81);
    r.run(1.6);
    CHECK(std::abs(std::abs(strongest(r.left, r.fs, 9600, 65536) - 880) - 38.73) < 0.05);

    // R-P1a: another circuit stands behind the speed of the CS effects, so its position stays.
    for (const char* type : { "CS Chorus", "CS Tremolo" })
    {
        Patch kept;
        REQUIRE(readPreset("{\"format\": \"polysub-patch\", \"version\": 1, \"params\": {\"a.fx1.speed\": 0.8, \"a.fx1.type\": \""
                               + std::string(type) + "\"}}",
                           kept)
                == PresetResult::Loaded);
        CHECK(kept.sound.positions[static_cast<size_t>(findParam("a.fx1.speed"))] == 0.8);
    }
}

TEST_CASE("AC-P1.2 a preset of 1.1.0 keeps its voice mode")
{
    const char* names[] = { "Poly", "Solo", "Unison" };
    for (int mode = 0; mode < 3; ++mode)
    {
        Patch p;
        const auto text = R"({"format": "polysub-patch", "version": 1, "params": {"a.voice.mono": ")" + std::string(names[mode])
                          + "\"}}";
        REQUIRE(readPreset(text, p) == PresetResult::Loaded);
        CHECK(valueOf(p, "a.voice.mono") == mode);
    }
}

TEST_CASE("AC-F13.1 a written preset gives every position within 1e-6")
{
    Random random;
    random.seed(5, 0, 0);
    for (int round = 0; round < 40; ++round)
    {
        Patch p, q;
        for (int i = 0; i < numParams; ++i)
        {
            const auto x = static_cast<double>(random.next() % 1048577) / 1048576.0;
            p.sound.positions[static_cast<size_t>(i)] = paramInfo(i).hosted(round % 4 == 0 ? x * x * x * x * x : x);
        }
        p.name = "Quote \" and \\ and \xe2\x82\xac";
        p.sound.chords[1] = makeChord({ 1, 2, 24 });
        REQUIRE(readPreset(writePreset(p), q) == PresetResult::Loaded);
        CHECK(q.name == p.name);
        CHECK(q.sound.chords == p.sound.chords);
        double worst = 0;
        for (size_t i = 0; i < static_cast<size_t>(numParams); ++i)
            worst = std::max(worst, std::abs(q.sound.positions[i] - p.sound.positions[i]));
        CHECK(worst <= 1.0e-6);
    }
}

TEST_CASE("AC-D1.3 texts of a patch and file names")
{
    CHECK(cleanText(std::string(33, 'x'), 32) == std::string(32, 'x'));
    std::string accents;
    for (int i = 0; i < 40; ++i)
        accents += "\xc3\xa9";
    CHECK(cleanText(accents, 32).size() == 64);
    CHECK(cleanText("  a\nb  ", 32) == "a b");
    CHECK(cleanText("   ", 32).empty());
    CHECK(presetFileName("A/B: \"C\"?") == "A_B_ _C__.polysub");
    CHECK(presetFileName("Dots.. .") == "Dots.polysub");
    CHECK(presetFileName("con") == "_con.polysub");
    CHECK(presetFileName("Lpt1") == "_Lpt1.polysub");
    CHECK(presetFileName("COM0") == "COM0.polysub");
    CHECK(presetFileName("...") == "_.polysub");
}

TEST_CASE("AC-P1.3 the pulse-width modulation of files up to version 2")
{
    struct Row
    {
        const char *style, *source, *lfoStyle, *wave;
        double width, depth, level;
        double newWidth, newDepth;
        const char* more = "";
    };
    const Row rows[] = {
        { "J6", "LFO 1", "J6", "Triangle", 0.5, 0.4, 1, 0.1, 0.8 },
        { "J8", "LFO 2", "J8", "Sine", 0.5, 0.5, 1, 0, 1 },
        { "P6", "LFO 1", "P6", "Triangle", 0.3, 0.4, 0.5, 0.1, 0.8 },
        { "J6", "LFO 1", "MM", "Square", 0.2, 0.3, 1, 0.2, 0.6 },  // 0 to 2
        { "J6", "LFO 1", "OB", "Square", 0.2, 0.3, 1, 0.2, 0.3 },  // 0 to 1
        { "J6", "LFO 1", "J6", "Triangle", 0, 0.5, 1, 0, 0.5 },    // crossed the square
        { "J6", "LFO 1", "J6", "Triangle", 0.8, 0.6, 1, 0.8, 0.6 }, // reached the limit
        { "J6", "Env 1", "J6", "Triangle", 0.5, 0.4, 1, 0.5, 0.4 },
        { "J6", "Off", "J6", "Triangle", 0.5, 0.4, 1, 0.5, 0.4 },
        { "P5", "LFO 1", "P5", "Triangle", 0.5, 0.4, 1, 0.5, 0.4 },
        { "J6", "LFO 1", "J6", "Triangle", 0.5, 0.4, 0.2, 0.5, 0.4,
          R"(, "b.mx03.src": "Mod wheel", "b.mx03.dst": "LFO 1 Amp", "b.mx03.amt": 0.5)" },
    };
    for (const auto& row : rows)
    {
        INFO(row.style << " from " << row.source << ", " << row.lfoStyle << " " << row.wave << ", " << row.width << " " << row.depth);
        const auto number = [](double x) { return std::to_string(x); };
        const std::string lfo = std::string("b.lfo") + (std::string(row.source) == "LFO 2" ? "2" : "1") + ".";
        const auto file = [&](int version)
        {
            return "{\"format\": \"polysub-patch\", \"version\": " + std::to_string(version) + ", \"params\": {\"b.osc2.style\": \"" + row.style
                   + "\", \"b.osc2.pwmSrc\": \"" + row.source + "\", \"b.osc2.pw\": " + number(row.width) + ", \"b.osc2.pwmDepth\": "
                   + number(row.depth) + ", \"" + lfo + "style\": \"" + row.lfoStyle + "\", \"" + lfo + "wave\": \"" + row.wave + "\", \""
                   + lfo + "amp\": " + number(row.level) + row.more + "}}";
        };
        Patch p;
        for (const int version : { 1, 2 })
        {
            REQUIRE(readPreset(file(version), p) == PresetResult::Loaded);
            CHECK(valueOf(p, "b.osc2.pw") == Approx(row.newWidth).margin(1e-6));
            CHECK(valueOf(p, "b.osc2.pwmDepth") == Approx(row.newDepth).margin(1e-6));
        }
        REQUIRE(readPreset(file(3), p) == PresetResult::Loaded);
        CHECK(valueOf(p, "b.osc2.pw") == Approx(row.width).margin(1e-6));
        CHECK(valueOf(p, "b.osc2.pwmDepth") == Approx(row.depth).margin(1e-6));
    }
}

TEST_CASE("AC-F2.3 a preset in one layer is as loud as it is alone")
{
    // What reaches the output of a layer: its own level and that of the patch, in dB.
    const auto loudness = [](const EnginePatch& p, int layer)
    { return 20 * std::log10(Positions(p).value(layerParam(layer, lp::layerLevel))) + Positions(p).value(patchParam(pp::volume)); };
    for (const auto& preset : factoryBank())
        for (const double volume : { -14.0, 0.0, 5.0 })
            for (const int layer : { 0, 1 })
            {
                CAPTURE(preset.name, volume, layer);
                Rig r;
                r.set("p.keyMode", 1).set("p.volume", volume).set("a.layer.level", 0.5).set("b.layer.level", 0.5);
                Patch p;
                p.sound = r.patch;
                p.sound.chords[static_cast<size_t>(1 - layer)] = makeChord({ 0, 7 });
                const auto before = p.sound;
                placeInLayer(p.sound, preset.sound, layer);
                CHECK(loudness(p.sound, layer) == Approx(loudness(preset.sound, 0)).margin(1e-3));
                CHECK(loudness(p.sound, 1 - layer) == Approx(loudness(before, 1 - layer)).margin(1e-3));
                CHECK(p.sound.chords[static_cast<size_t>(1 - layer)] == before.chords[static_cast<size_t>(1 - layer)]);
                for (int i = 0; i < numParams; ++i)
                {
                    const auto at = static_cast<size_t>(i);
                    if (localOf(i) == lp::layerLevel && layerOf(i) < 2)
                        continue;
                    if (layerOf(i) == layer)
                        CHECK(p.sound.positions[at] == preset.sound.positions[static_cast<size_t>(layerParam(0, localOf(i)))]);
                    else if (i != patchParam(pp::volume))
                        CHECK(p.sound.positions[at] == before.positions[at]);
                }
            }
}
